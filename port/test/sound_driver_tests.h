#include "sound_check.h"

#define SOUND_FRAME_CYCLES (534 * 32)
#define LAST_SOUND_EFFECT 0xB0u
#define EMPTY_SOUND_BLOCKS 0x31u

typedef struct {
    Snes *console;
    MmxApu port;
    MmxState state;
    SoundCheck check;
    unsigned frames;
} SoundRun;

static SoundRun sound_run;

static void run_sound(unsigned frames) {
    apu_runCycles(sound_run.console->apu, (int)frames * SOUND_FRAME_CYCLES);
    sound_run.frames += frames;
}

static void wait_for_driver(void) {
    Apu *apu = sound_run.console->apu;
    do {
        apu_runCycles(apu, 1000);
    } while (apu->inPorts[0] != 0u);
}

static void send_upload(uint8_t upload, uint8_t command) {
    MmxState *s = &sound_run.state;
    wait_for_driver();
    s->wram[WRAM_APU_HANDSHAKE] = sound_run.console->apu->outPorts[2];
    s->a = upload;
    s->y = command;
    apu_upload(s);
    run_sound(1u);
}

static void send_command(uint8_t command, uint8_t p1, uint8_t p2, uint8_t p3) {
    uint8_t *ports = sound_run.console->apu->inPorts;
    wait_for_driver();
    ports[1] = p1;
    ports[2] = p2;
    ports[3] = p3;
    ports[0] = command;
    run_sound(1u);
}

static bool start_sound_run(const uint8_t *rom, size_t rom_size) {
    memset(&sound_run, 0, sizeof(sound_run));
    sound_run.console = snes_init();
    if (!sound_run.console || !snes_loadRom(sound_run.console, rom, (int)rom_size)) {
        return false;
    }
    snes_reset(sound_run.console, true);
    sound_run.port = (MmxApu){ sound_run.console->apu, real_apu_read, real_apu_write };
    init_state(&sound_run.state, rom, rom_size);
    sound_run.state.db = 0x06u;
    sound_run.state.apu = &sound_run.port;
    sound_check_attach(&sound_run.check, sound_run.console->apu);
    for (uint8_t upload = 0u; upload < 3u; upload++) {
        send_upload(upload, 0xF9u);
    }
    return true;
}

static bool end_sound_run(const char *name) {
    const SoundCheck *check = &sound_run.check;
    bool ok = !check->failed && check->watching && check->ticks > sound_run.frames && check->chip_writes > check->ticks;
    printf("%s: %u ticks, %u commands, %u chip writes, longest tick %u cycles, %u late\n", name, (unsigned)check->ticks,
           (unsigned)check->commands, (unsigned)check->chip_writes, (unsigned)check->longest_tick, (unsigned)check->late_ticks);
    if (!ok) {
        fprintf(stderr, "FAIL %s\n", name);
    }
    snes_free(sound_run.console);
    return ok;
}

static void play_song(uint8_t song) {
    MmxState *s = &sound_run.state;
    if (song >= 0x30u) {
        send_upload(song, 0xFAu);
        return;
    }
    wait_for_driver();
    s->wram[WRAM_APU_HANDSHAKE] = sound_run.console->apu->outPorts[2];
    s->a = song;
    apu_play_song(s);
    run_sound(1u);
}

static bool test_sound_driver_songs(Snes *snes, const uint8_t *rom, size_t rom_size) {
    (void)snes;
    if (!start_sound_run(rom, rom_size)) {
        return false;
    }
    for (uint8_t song = 0x10u; song < 0x40u && !sound_run.check.failed; song++) {
        play_song(song);
        run_sound(song < EMPTY_SOUND_BLOCKS ? 1800u : 10u);
        if (sound_run.check.failed) {
            fprintf(stderr, "in song $%02X\n", (unsigned)song);
        }
    }
    return end_sound_run("sound driver songs");
}

static bool test_sound_driver_effects(Snes *snes, const uint8_t *rom, size_t rom_size) {
    (void)snes;
    if (!start_sound_run(rom, rom_size)) {
        return false;
    }
    for (unsigned set = 0x40u; set <= 0x48u; set++) {
        send_upload((uint8_t)set, 0xF9u);
    }
    for (unsigned effect = 1u; effect <= LAST_SOUND_EFFECT && !sound_run.check.failed; effect++) {
        send_command((uint8_t)effect, (uint8_t)(effect * 37u), 0u, 0u);
        run_sound(120u);
        send_command(0xF1u, 0u, 0u, 0u);
        if (sound_run.check.failed) {
            fprintf(stderr, "in sound effect $%02X\n", effect);
        }
    }
    return end_sound_run("sound driver effects");
}

static bool test_sound_driver_mixed(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const uint8_t commands[] = { 0xF0u, 0xF1u, 0xF2u, 0xF3u, 0xF4u, 0xF5u, 0xF6u, 0xF7u, 0xF8u, 0xFBu, 0xFCu, 0xFDu, 0xFEu, 0xFFu,
        0xF4u, 0xF5u, 0xFEu, 0xFBu };
    uint32_t seed = 0x50D50001u;
    (void)snes;
    if (!start_sound_run(rom, rom_size)) {
        return false;
    }
    for (unsigned turn = 0u; turn < 160u && !sound_run.check.failed; turn++) {
        uint8_t song = (uint8_t)(0x10u + turn % 32u);
        play_song(song);
        for (unsigned i = 0u; i < 24u && !sound_run.check.failed; i++) {
            uint32_t random = sweep_next(&seed);
            uint8_t p1 = (uint8_t)sweep_next(&seed);
            uint8_t command = (random & 3u) == 0u ? commands[(random >> 4) % sizeof(commands)] : (uint8_t)(1u + (random >> 4) % 0xEFu);
            bool full = (random & 0x3000u) == 0u;
            send_command(command, p1, 0u, full ? 0u : (uint8_t)((random >> 16) & 0x1Fu));
            run_sound((random >> 24) % 24u);
            if (sound_run.check.failed) {
                fprintf(stderr, "after command $%02X in song $%02X\n", (unsigned)command, (unsigned)song);
            }
        }
    }
    return end_sound_run("sound driver mixed");
}

#define LOUDNESS_FRAMES 60u
#define LOUDNESS_PARTS 20u
#define SAMPLES_IN_FRAME 534u

static SoundHost played_host;

static uint8_t port_driver_read(void *ctx, uint8_t port) {
    sound_host_run((SoundHost *)ctx, 16);
    return ((SoundHost *)ctx)->driver.out[port];
}

static void port_driver_write(void *ctx, uint8_t port, uint8_t value) {
    ((SoundHost *)ctx)->driver.in[port] = value;
}

static uint64_t frame_loudness(const Dsp *dsp) {
    uint64_t total = 0u;
    for (unsigned i = 1u; i <= SAMPLES_IN_FRAME; i++) {
        unsigned at = (dsp->sampleOffset - i) & 0x3FFu;
        total += (uint64_t)(abs(dsp->sampleBuffer[at * 2u]) + abs(dsp->sampleBuffer[at * 2u + 1u]));
    }
    return total;
}

static void measure_song(Apu *apu, SoundHost *host, uint8_t song, uint64_t *loudness) {
    MmxState *s = &sound_run.state;
    MmxApu port = { apu, real_apu_read, real_apu_write };
    if (host) {
        port = (MmxApu){ host, port_driver_read, port_driver_write };
    }
    s->apu = &port;
    s->wram[WRAM_APU_HANDSHAKE] = 1u;
    for (uint8_t upload = 0u; upload < 3u; upload++) {
        s->a = upload;
        s->y = 0xF9u;
        apu_upload(s);
    }
    s->a = song;
    apu_play_song(s);
    for (unsigned part = 0u; part < LOUDNESS_PARTS; part++) {
        loudness[part] = 0u;
        for (unsigned frame = 0u; frame < LOUDNESS_FRAMES; frame++) {
            if (host) {
                sound_host_run(host, SOUND_FRAME_CYCLES);
            } else {
                apu_runCycles(apu, SOUND_FRAME_CYCLES);
            }
            loudness[part] += frame_loudness(apu->dsp);
        }
    }
}

static bool test_sound_host(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const uint8_t songs[] = { 0x10u, 0x14u, 0x1Au, 0x20u, 0x28u };
    bool ok = true;
    uint64_t worst = 0u;
    (void)snes;
    for (size_t i = 0u; i < sizeof(songs) && ok; i++) {
        uint64_t expected[LOUDNESS_PARTS];
        uint64_t actual[LOUDNESS_PARTS];
        if (!start_sound_run(rom, rom_size)) {
            return false;
        }
        apu_reset(sound_run.console->apu);
        measure_song(sound_run.console->apu, NULL, songs[i], expected);
        apu_reset(sound_run.console->apu);
        sound_host_open(&played_host, sound_run.console->apu);
        measure_song(sound_run.console->apu, &played_host, songs[i], actual);
        uint64_t total = 0u;
        uint64_t apart = 0u;
        for (unsigned part = 0u; part < LOUDNESS_PARTS; part++) {
            total += expected[part];
            apart += expected[part] > actual[part] ? expected[part] - actual[part] : actual[part] - expected[part];
        }
        uint64_t percent = total ? apart * 100u / total : 100u;
        worst = percent > worst ? percent : worst;
        ok = total != 0u && percent < 10u;
        snes_free(sound_run.console);
    }
    printf("sound host: loudness at most %u%% apart\n", (unsigned)worst);
    if (!ok) {
        fprintf(stderr, "FAIL sound host\n");
    }
    return ok;
}
