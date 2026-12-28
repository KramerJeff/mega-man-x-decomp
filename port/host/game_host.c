#include "game_host.h"

#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define SAMPLES_PER_FRAME 534
#define APU_CYCLES_PER_SAMPLE 32

ChipTime chip_time(const Snes *snes) {
    ChipTime time = { snes->hPos, snes->vPos, snes->frames, snes->apuCatchupCycles, snes->inVblank };
    return time;
}

void run_sound_chip(Snes *snes) {
    run_sound_cycles(snes->apu, SAMPLES_PER_FRAME * APU_CYCLES_PER_SAMPLE);
    snes->apuCatchupCycles = 0.0;
}

void set_chip_time(Snes *snes, const ChipTime *time) {
    snes->hPos = time->h;
    snes->vPos = time->v;
    snes->frames = time->frames;
    snes->apuCatchupCycles = time->apu_cycles;
    snes->inVblank = time->vblank;
    snes->inIrq = false;
    snes->cpu->irqWanted = false;
    snes->cpu->nmiWanted = false;
}

Snes *open_console(const uint8_t *rom, size_t rom_size) {
    static const ChipTime first = { 10u, 226u, 0u, 0.0, true };
    Snes *snes = snes_init();
    if (snes && !snes_loadRom(snes, rom, (int)rom_size)) {
        snes_free(snes);
        return NULL;
    }
    if (snes) {
        snes_reset(snes, true);
        snes_setPixelFormat(snes, pixelFormatXRGB);
        set_chip_time(snes, &first);
    }
    return snes;
}

static uint8_t read_sound_port(void *ctx, uint8_t port) {
    SoundHost *sound = &((GameHost *)ctx)->sound;
    sound_host_run(sound, APU_CYCLES_PER_READ);
    sound->command_limit = NO_COMMAND_LIMIT;
    return sound->driver.out[port];
}

static void write_sound_port(void *ctx, uint8_t port, uint8_t value) {
    ((GameHost *)ctx)->sound.driver.in[port] = value;
}

static uint8_t read_register(void *ctx, const MmxState *s, uint16_t reg) {
    Snes *chips = ((GameHost *)ctx)->chips;
    (void)s;
    if (reg == HW_HVBJOY) {
        snes_cpuIdle(chips, false);
    }
    return snes_read(chips, reg);
}

static void run_dma(Snes *chips, MmxState *s) {
    ChipTime time = chip_time(chips);
    memcpy(chips->ram, s->wram, MMX_WRAM_SIZE);
    while (chips->dma->dmaState != 0) {
        snes_cpuIdle(chips, false);
        set_chip_time(chips, &time);
    }
    memcpy(s->wram, chips->ram, MMX_WRAM_SIZE);
}

static void write_register(void *ctx, MmxState *s, uint16_t reg, uint8_t value) {
    Snes *chips = ((GameHost *)ctx)->chips;
    snes_write(chips, reg, value);
    if (reg == HW_MDMAEN) {
        run_dma(chips, s);
    }
}

static void __stdcall task_entry(void *param) {
    GameHost *host = (GameHost *)param;
    if (!task_run(&host->state)) {
        fprintf(stderr, "no C task at $%04X\n",
                (unsigned)mmx_wram_r16(&host->state, WRAM_TASK_START_ADDR + host->state.wram[WRAM_CURRENT_TASK]));
        host->failed = true;
    }
    for (;;) {
        SwitchToFiber(host->failed ? host->main : host->scheduler);
    }
}

static void start_task(void *ctx, MmxState *s, uint8_t slot) {
    GameHost *host = (GameHost *)ctx;
    void **task = &host->running[slot >> 4];
    (void)s;
    host->scheduler = GetCurrentFiber();
    if (*task && *task != host->scheduler) {
        DeleteFiber(*task);
    }
    *task = CreateFiber(0, task_entry, host);
    SwitchToFiber(*task);
}

static void resume_task(void *ctx, MmxState *s, uint8_t slot) {
    GameHost *host = (GameHost *)ctx;
    (void)s;
    host->scheduler = GetCurrentFiber();
    SwitchToFiber(host->running[slot >> 4]);
}

static void pause_task(void *ctx, MmxState *s) {
    GameHost *host = (GameHost *)ctx;
    if (host->cut) {
        host->cut = false;
        mmx_wram_w8(s, WRAM_GAME_RUN_FLAG, 0u);
    }
    SwitchToFiber(host->scheduler);
}

static bool wait_frame(void *ctx, MmxState *s) {
    (void)s;
    SwitchToFiber(((GameHost *)ctx)->main);
    return true;
}

static bool frame_over(void *ctx, MmxState *s) {
    GameHost *host = (GameHost *)ctx;
    (void)s;
    host->cut = host->checks_left != 0u && --host->checks_left == 0u;
    return host->cut;
}

static void __stdcall game_entry(void *param) {
    GameHost *host = (GameHost *)param;
    reset_init(&host->state);
    host->failed = true;
    for (;;) {
        SwitchToFiber(host->main);
    }
}

bool game_host_open(GameHost *host, const uint8_t *rom, size_t rom_size) {
    memset(host, 0, sizeof(*host));
    host->chips = open_console(rom, rom_size);
    if (!host->chips) {
        return false;
    }
    sound_host_open(&host->sound, host->chips->apu);
    host->apu = (MmxApu){ host, read_sound_port, write_sound_port };
    host->bus = (MmxBus){ host, read_register, write_register };
    host->tasks = (MmxTaskHost){ host, start_task, resume_task, pause_task, wait_frame, frame_over };
    host->state.rom = rom;
    host->state.rom_size = rom_size;
    host->state.apu = &host->apu;
    host->state.bus = &host->bus;
    host->state.tasks = &host->tasks;
    host->state.m8 = true;
    host->state.x8 = true;
    host->main = ConvertThreadToFiber(NULL);
    host->game = CreateFiber(0, game_entry, host);
    SwitchToFiber(host->game);
    return !host->failed;
}

bool game_host_frame(GameHost *host, FrameTiming timing) {
    Snes *chips = host->chips;
    Cpu *cpu = chips->cpu;
    memcpy(chips->ram, host->state.wram, MMX_WRAM_SIZE);
    while (!cpu->nmiWanted) {
        snes_cpuIdle(chips, false);
        if (cpu->irqWanted) {
            irq_handler(&host->state);
            memcpy(chips->ram, host->state.wram, MMX_WRAM_SIZE);
        }
    }
    run_sound_chip(chips);
    ChipTime time = chip_time(chips);
    cpu->nmiWanted = false;
    chips->autoJoyTimer = 0u;
    if (timing.kind == FRAME_LAGGED) {
        mmx_wram_w8(&host->state, WRAM_GAME_RUN_FLAG, 0xFFu);
    }
    nmi_handler(&host->state);
    if (timing.kind == FRAME_PLAYED) {
        host->checks_left = timing.cut;
        SwitchToFiber(host->game);
    } else {
        mmx_wram_w8(&host->state, WRAM_GAME_RUN_FLAG, 0u);
    }
    set_chip_time(chips, &time);
    return !host->failed;
}

void game_host_close(GameHost *host) {
    for (unsigned slot = 0u; slot < TASK_SLOTS; slot++) {
        if (host->running[slot]) {
            DeleteFiber(host->running[slot]);
        }
    }
    DeleteFiber(host->game);
    ConvertFiberToThread();
    snes_free(host->chips);
}
