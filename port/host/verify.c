#include "verify.h"

#include <stdio.h>
#include <string.h>

#define ROM_WAIT_FRAME 0x80A1u
#define ROM_CRASHED 0x8097u
#define ROM_WAIT_BRANCH 0x80A4u
#define ROM_FRAME_OVER_CHECK 0x8121u
#define WAIT_CODE_BYTES 8u
#define DMA_START 0x420Bu
#define MAX_OPCODES 50000000u
#define SOUND_PORTS 0x2140u
#define MAX_REPORTED 24u
#define SOUND_DATA_START 0x02C0u
#define ECHO_BUFFER_START 0xE800u
#define UNTRACKED_SCRATCH 0x000Fu
#define UNTRACKED_SCRATCH_COPY 0x1B70Fu

static bool at_bank_0(const Cpu *cpu, uint16_t pc) {
    return (cpu->k & 0x7Fu) == 0u && cpu->pc == pc;
}

static uint8_t read_console(void *mem, uint32_t address) {
    RomHost *rom_host = (RomHost *)mem;
    Apu *apu = rom_host->console->apu;
    if (rom_host->held && (address & 0x40FFFCu) == SOUND_PORTS) {
        apu_runCycles(apu, APU_CYCLES_PER_READ);
        if (!rom_host->port_read) {
            rom_host->port_read = true;
            rom_host->commands_answered = rom_host->sound.answered;
        }
        return apu->outPorts[address & 3u];
    }
    if (rom_host->facts) {
        facts_read(rom_host->facts, address);
    }
    return snes_cpuRead(rom_host->console, address);
}

static void write_console(void *mem, uint32_t address, uint8_t value) {
    RomHost *rom_host = (RomHost *)mem;
    if (rom_host->held) {
        rom_host->console->apuCatchupCycles = 0.0;
    }
    if (rom_host->facts && (address & 0x40FFFFu) == DMA_START) {
        facts_dma(rom_host->facts, rom_host->console->dma, value);
    }
    snes_cpuWrite(rom_host->console, address, value);
}

static void idle_console(void *mem, bool waiting) {
    snes_cpuIdle(((RomHost *)mem)->console, waiting);
}

static void run_opcode(RomHost *rom_host) {
    Cpu *cpu = rom_host->console->cpu;
    if (rom_host->facts && !cpu->intWanted && !cpu->resetWanted) {
        facts_op(rom_host->facts, cpu, rom_host->console->ram);
    }
    cpu_runOpcode(cpu);
}

static uint16_t rom_pc(const RomHost *rom_host, uint16_t original) {
    return (uint16_t)(rom_host->wait_pc - ROM_WAIT_FRAME + original);
}

static bool run_until_idle(RomHost *rom_host, FrameTiming timing) {
    Snes *console = rom_host->console;
    Cpu *cpu = console->cpu;
    ChipTime time = chip_time(console);
    ChipTime held = time;
    held.apu_cycles = 0.0;
    rom_host->held = true;
    console->apuCatchupCycles = 0.0;
    uint32_t checks_left = timing.cut;
    bool cut = false;
    if (timing.kind == FRAME_LAGGED) {
        console->ram[WRAM_GAME_RUN_FLAG] = 0xFFu;
    }
    for (uint32_t i = 0u; i < MAX_OPCODES; i++) {
        if (checks_left != 0u && at_bank_0(cpu, rom_pc(rom_host, ROM_FRAME_OVER_CHECK)) && --checks_left == 0u) {
            console->ram[WRAM_GAME_RUN_FLAG] = 0xFFu;
            cut = true;
        }
        run_opcode(rom_host);
        cpu->intWanted = false;
        set_chip_time(console, &held);
        if (at_bank_0(cpu, rom_pc(rom_host, ROM_CRASHED))) {
            fprintf(stderr, "the ROM crashed\n");
            return false;
        }
        bool waiting = at_bank_0(cpu, rom_host->wait_pc) || at_bank_0(cpu, rom_pc(rom_host, ROM_WAIT_BRANCH));
        if (waiting && (cut || timing.kind != FRAME_PLAYED)) {
            console->ram[WRAM_GAME_RUN_FLAG] = 0u;
        }
        if (at_bank_0(cpu, rom_host->wait_pc) && console->ram[WRAM_GAME_RUN_FLAG] == 0u) {
            set_chip_time(console, &time);
            rom_host->held = false;
            return true;
        }
    }
    fprintf(stderr, "the ROM hangs at $%02X:%04X\n", (unsigned)cpu->k, (unsigned)cpu->pc);
    return false;
}

static uint16_t find_wait(const uint8_t *rom, const uint8_t *original) {
    const uint8_t *code = &original[ROM_WAIT_FRAME - 0x8000u];
    return memcmp(&rom[ROM_WAIT_FRAME - 0x8000u], code, WAIT_CODE_BYTES) == 0 ? ROM_WAIT_FRAME : ROM_WAIT_FRAME + 1u;
}

bool rom_host_open(RomHost *rom_host, const uint8_t *rom, size_t rom_size, const uint8_t *original) {
    rom_host->console = open_console(rom, rom_size);
    if (!rom_host->console) {
        return false;
    }
    if (rom_host->check_sound) {
        sound_check_attach(&rom_host->sound, rom_host->console->apu);
    }
    rom_host->wait_pc = find_wait(rom, original);
    Cpu *cpu = rom_host->console->cpu;
    cpu->mem = rom_host;
    cpu->read = read_console;
    cpu->write = write_console;
    cpu->idle = idle_console;
    return run_until_idle(rom_host, (FrameTiming){ FRAME_PLAYED, 0u });
}

bool rom_host_frame(RomHost *rom_host, FrameTiming timing) {
    Snes *console = rom_host->console;
    while (!console->cpu->nmiWanted) {
        run_opcode(rom_host);
    }
    console->autoJoyTimer = 0u;
    while (!console->cpu->intWanted) {
        run_opcode(rom_host);
    }
    run_sound_chip(console);
    rom_host->commands_answered = rom_host->sound.answered;
    rom_host->port_read = false;
    return run_until_idle(rom_host, timing);
}

static bool compared_byte(uint32_t at) {
    bool stack = at >= 0x0100u && at < 0x0300u;
    bool saved_sp = at >= 0x0030u && at < 0x00A0u && ((at & 0x0Fu) == 4u || (at & 0x0Fu) == 5u);
    return !stack && !saved_sp && at != UNTRACKED_SCRATCH && at != UNTRACKED_SCRATCH_COPY;
}

static bool same_bytes(const char *what, const void *expected, const void *actual, size_t size, bool work_ram) {
    const uint8_t *e = (const uint8_t *)expected;
    const uint8_t *a = (const uint8_t *)actual;
    uint32_t wrong = 0u;
    if (memcmp(e, a, size) == 0) {
        return true;
    }
    for (uint32_t i = 0u; i < size; i++) {
        if (e[i] != a[i] && (!work_ram || compared_byte(i)) && wrong++ < MAX_REPORTED) {
            fprintf(stderr, "%s $%05X expected=$%02X actual=$%02X\n", what, (unsigned)i, (unsigned)e[i], (unsigned)a[i]);
        }
    }
    return wrong == 0u;
}

static bool same_video(const Ppu *e, const Ppu *a) {
    bool same = same_bytes("VRAM", e->vram, a->vram, sizeof(e->vram), false);
    same = same_bytes("CGRAM", e->cgram, a->cgram, sizeof(e->cgram), false) && same;
    same = same_bytes("OAM", e->oam, a->oam, sizeof(e->oam), false) && same;
    same = same_bytes("high OAM", e->highOam, a->highOam, sizeof(e->highOam), false) && same;
    return same;
}

bool same_screen(const RomHost *first, const RomHost *second, uint32_t frame) {
    const Ppu *e = first->console->ppu;
    const Ppu *a = second->console->ppu;
    bool same = same_video(e, a);
    same = same_bytes("sound RAM", first->console->apu->ram, second->console->apu->ram, sizeof(first->console->apu->ram), false) && same;
    if (!same) {
        fprintf(stderr, "DIFFERENT at frame %u\n", (unsigned)frame);
    }
    return same;
}

static void copy_saved_stacks(const RomHost *rom_host, GameHost *host) {
    uint32_t saved = rom_host->console->cpu->dp + WRAM_TASK_STATE + 4u;
    for (uint32_t slot = 0u; slot < TASK_SLOTS; slot++, saved += 0x10u) {
        memcpy(&host->state.wram[saved], &rom_host->console->ram[saved], 2u);
    }
}

static bool same_sound(const SoundCheck *original, const SoundHost *sound) {
    if (!same_commands(&original->command_log, &sound->commands)) {
        fprintf(stderr, "sound commands expected=%u actual=%u\n", (unsigned)original->command_log.count, (unsigned)sound->commands.count);
        return false;
    }
    return !original->failed;
}

bool same_frame(const RomHost *rom_host, GameHost *host, uint32_t frame) {
    const Cpu *cpu = rom_host->console->cpu;
    copy_saved_stacks(rom_host, host);
    const Ppu *e = rom_host->console->ppu;
    const Ppu *a = host->chips->ppu;
    bool same = same_bytes("WRAM", rom_host->console->ram, host->state.wram, MMX_WRAM_SIZE, true);
    same = same_video(e, a) && same;
    same = same_bytes("sound RAM", &rom_host->console->apu->ram[SOUND_DATA_START], &host->chips->apu->ram[SOUND_DATA_START],
                      ECHO_BUFFER_START - SOUND_DATA_START, false) && same;
    same = same_sound(&rom_host->sound, &host->sound) && same;
    if (cpu->dp != host->state.dp || cpu->db != host->state.db) {
        fprintf(stderr, "D and DB expected=$%04X $%02X actual=$%04X $%02X\n", (unsigned)cpu->dp, (unsigned)cpu->db,
                (unsigned)host->state.dp, (unsigned)host->state.db);
        same = false;
    }
    if (!same) {
        fprintf(stderr, "DIFFERENT at frame %u\n", (unsigned)frame);
    }
    return same;
}
