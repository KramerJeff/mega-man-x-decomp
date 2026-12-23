#include "sound_check.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define CODE_START 0x02C0u
#define CODE_MAIN_LOOP 0x02F9u
#define CODE_TICK 0x0308u
#define CODE_COMMAND 0x048Au
#define CHIP_DATA 0xF3u
#define FIRST_PORT 0xF4u
#define TIMER_COUNT 0xFDu
#define ANSWER_PORT 0xF6u
#define COMMANDS_DONE 0xB2u

typedef struct {
    const char *name;
    size_t offset;
    uint16_t low;
    uint16_t high;
} Field;

#define BYTE_FIELD(member, address) { #member, offsetof(SoundDriver, member), address, 0u }
#define WORD_FIELD(member, address) { #member, offsetof(SoundDriver, member), address, address + 1u }
#define VOICE_BYTE(member, address) { #member, offsetof(SoundVoice, member), address, 0u }
#define VOICE_WORD(member, low, high) { #member, offsetof(SoundVoice, member), low, high }

static const Field driver_fields[] = {
    BYTE_FIELD(waiting_ticks, 0xB1u), BYTE_FIELD(commands_done, 0xB2u), BYTE_FIELD(echo_preset, 0xB5u),
    BYTE_FIELD(echo_delay_end, 0xB6u), BYTE_FIELD(echo_delay, 0xB7u), BYTE_FIELD(master_right, 0xB8u),
    BYTE_FIELD(master_left, 0xB9u), BYTE_FIELD(echo_right, 0xBAu), BYTE_FIELD(echo_left, 0xBBu),
    BYTE_FIELD(effects_key_on, 0xC0u), BYTE_FIELD(effects_key_off, 0xC1u), BYTE_FIELD(effects_echo, 0xC2u),
    BYTE_FIELD(effects_active, 0xC3u), BYTE_FIELD(music_key_on, 0xC8u), BYTE_FIELD(music_key_off, 0xC9u),
    BYTE_FIELD(music_echo, 0xCAu), BYTE_FIELD(music_restore, 0xCBu), WORD_FIELD(music_tempo, 0xCCu),
    WORD_FIELD(tempo_change, 0xCEu), BYTE_FIELD(song_volume, 0xD0u), BYTE_FIELD(song_transpose, 0xD1u),
    WORD_FIELD(pitch_change, 0xD2u), BYTE_FIELD(fade, 0xD4u), WORD_FIELD(fade_step, 0xD5u),
    WORD_FIELD(fade_position, 0xD7u), BYTE_FIELD(level_move, 0xD9u), BYTE_FIELD(level_target, 0xDAu),
    WORD_FIELD(level_step, 0xDBu), WORD_FIELD(level, 0xDDu),
};

static const Field voice_fields[] = {
    VOICE_WORD(track, 0x00u, 0x08u), VOICE_BYTE(flags, 0x10u), VOICE_BYTE(gate_part, 0x18u), VOICE_WORD(gate, 0x20u, 0x28u),
    VOICE_BYTE(loops[0], 0x30u), VOICE_BYTE(loops[1], 0x38u), VOICE_BYTE(loops[2], 0x40u), VOICE_BYTE(loops[3], 0x48u),
    VOICE_BYTE(motion, 0x100u), VOICE_BYTE(vibrato_depth, 0x108u), VOICE_BYTE(tremolo_depth, 0x110u),
    VOICE_BYTE(wave_speed, 0x118u), VOICE_BYTE(wave_phase, 0x120u), VOICE_BYTE(slide_speed, 0x128u),
    VOICE_WORD(pitch, 0x138u, 0x130u), VOICE_WORD(target_pitch, 0x148u, 0x140u), VOICE_WORD(length, 0x208u, 0x210u),
    VOICE_BYTE(transpose, 0x218u), VOICE_BYTE(tuning, 0x220u), VOICE_BYTE(volume, 0x228u), VOICE_BYTE(pan, 0x230u),
    VOICE_WORD(instrument, 0x238u, 0x240u), VOICE_BYTE(release, 0x248u),
};

static const Field music_fields[] = { VOICE_BYTE(instrument_number, 0x250u) };
static const Field effect_fields[] = { VOICE_BYTE(priority, 0x250u), VOICE_WORD(tempo, 0x258u, 0x260u) };

static void report(SoundCheck *check, const char *group, unsigned index, const char *name, unsigned expected, unsigned actual) {
    if (!check->failed) {
        fprintf(stderr, "sound driver differs at pass %u:\n", (unsigned)check->passes);
    }
    check->failed = true;
    fprintf(stderr, "  %s %u %s expected=$%04X actual=$%04X\n", group, index, name, expected, actual);
}

static void compare_fields(SoundCheck *check, const char *group, unsigned index, const Field *fields, size_t count, const void *actual, uint16_t base) {
    const uint8_t *ram = check->apu->ram;
    for (size_t i = 0u; i < count; i++) {
        const uint8_t *at = (const uint8_t *)actual + fields[i].offset;
        unsigned expected = ram[base + fields[i].low];
        unsigned value = *at;
        if (fields[i].high != 0u) {
            uint16_t word;
            memcpy(&word, at, sizeof(word));
            expected |= (unsigned)ram[base + fields[i].high] << 8;
            value = word;
        }
        if (expected != value) {
            report(check, group, index, fields[i].name, expected, value);
        }
    }
}

#define COUNT(table) (sizeof(table) / sizeof((table)[0]))

static bool silent_pitch(const SoundDriver *d, const ChipWrite *e, const ChipWrite *a) {
    unsigned channel = e->reg >> 4;
    bool covered = (d->effects_active & 1u << channel) != 0u;
    return e->reg == a->reg && (e->reg & 0x0Eu) == 2u && !covered && d->music[channel].instrument == 0u;
}

static void compare_drivers(SoundCheck *check) {
    const SoundDriver *d = &check->driver;
    const uint8_t *ram = check->apu->ram;
    unsigned flags = (d->voices_played ? 0x80u : 0u) | (d->paused ? 0x40u : 0u) | (d->mono ? 0x20u : 0u);
    if (flags != ram[0xB0]) {
        report(check, "driver", 0u, "flags", ram[0xB0], flags);
    }
    compare_fields(check, "driver", 0u, driver_fields, COUNT(driver_fields), d, 0u);
    for (unsigned i = 0u; i < SOUND_VOICES; i++) {
        compare_fields(check, "music voice", i, voice_fields, COUNT(voice_fields), &d->music[i], (uint16_t)i);
        compare_fields(check, "music voice", i, music_fields, COUNT(music_fields), &d->music[i], (uint16_t)i);
        compare_fields(check, "effect voice", i, voice_fields, COUNT(voice_fields), &d->effects[i], (uint16_t)(0x50u + i));
        compare_fields(check, "effect voice", i, effect_fields, COUNT(effect_fields), &d->effects[i], (uint16_t)(0x50u + i));
    }
    for (unsigned i = 2u; i < 4u; i++) {
        if (d->out[i] != check->apu->outPorts[i]) {
            report(check, "port", i, "answer", check->apu->outPorts[i], d->out[i]);
        }
    }
    uint32_t most = check->original.count > check->port.count ? check->original.count : check->port.count;
    for (uint32_t i = 0u; i < most && i < SOUND_CHECK_WRITES; i++) {
        const ChipWrite *e = &check->original.writes[i];
        const ChipWrite *a = &check->port.writes[i];
        unsigned expected = i < check->original.count ? (unsigned)(e->reg << 8 | e->value) : 0xFFFFu;
        unsigned actual = i < check->port.count ? (unsigned)(a->reg << 8 | a->value) : 0xFFFFu;
        if (expected != actual && !silent_pitch(d, e, a)) {
            report(check, "chip write", i, "register and value", expected, actual);
            break;
        }
    }
    if (most > SOUND_CHECK_WRITES) {
        report(check, "chip write", most, "too many", 0u, 0u);
    }
    check->chip_writes += check->original.count;
}

static void log_write(ChipLog *log, uint8_t reg, uint8_t value) {
    if (log->count < SOUND_CHECK_WRITES) {
        log->writes[log->count] = (ChipWrite){ reg, value };
    }
    log->count++;
}

static void write_port_log(void *chip, uint8_t reg, uint8_t value) {
    log_write(&((SoundCheck *)chip)->port, reg, value);
}

static uint8_t read_chip(void *chip, uint8_t reg) {
    return dsp_read(((SoundCheck *)chip)->apu->dsp, reg);
}

static void start_watching(SoundCheck *check) {
    SoundDriver *d = &check->driver;
    memset(d, 0, sizeof(*d));
    d->ram = check->apu->ram;
    d->chip = check;
    d->write_chip = write_port_log;
    d->read_chip = read_chip;
    check->original.count = 0u;
    check->port.count = 0u;
    check->ticks_read = 0u;
    check->watching = true;
    sound_driver_start(d);
}

static void end_pass(SoundCheck *check) {
    SoundDriver *d = &check->driver;
    if (check->passes > 0u) {
        d->new_ticks = check->ticks_read;
        sound_driver_run_tick(d);
    }
    if (!check->failed && (check->ticks_read != 0u || check->commands != check->commands_compared)) {
        compare_drivers(check);
        check->commands_compared = check->commands;
    }
    if (check->tick_start != 0u) {
        uint32_t took = check->apu->cycles - check->tick_start;
        check->longest_tick = took > check->longest_tick ? took : check->longest_tick;
        check->tick_start = 0u;
    }
    check->original.count = 0u;
    check->port.count = 0u;
    check->ticks_read = 0u;
    check->passes++;
}

static uint8_t watch_read(void *mem, uint16_t address) {
    SoundCheck *check = (SoundCheck *)mem;
    Apu *apu = check->apu;
    SoundDriver *d = &check->driver;
    uint8_t value = apu_spcRead(apu, address);
    bool fetch = apu->spc->pc == (uint16_t)(address + 1u);
    if (fetch && address == CODE_START) {
        check->passes = 0u;
        start_watching(check);
    }
    if (!check->watching) {
        return value;
    }
    if (fetch && address == CODE_MAIN_LOOP) {
        end_pass(check);
    } else if (fetch && address == CODE_TICK) {
        check->ticks++;
        check->late_ticks += apu->ram[0xB1] > 0u;
        check->tick_start = apu->cycles;
    } else if (fetch && address == CODE_COMMAND) {
        memcpy(d->in, apu->inPorts, sizeof(d->in));
        d->in[0] = apu->spc->a;
        check->commands++;
        log_command(&check->command_log, d->in);
        sound_driver_read_ports(d);
    } else if (d->receiver != SOUND_RUNNING && address == (d->receiver == SOUND_WAIT_FIRST_BYTE ? FIRST_PORT : FIRST_PORT + 1u)) {
        memcpy(d->in, apu->inPorts, sizeof(d->in));
        sound_driver_read_ports(d);
    } else if (address == TIMER_COUNT) {
        check->ticks_read = value;
    }
    return value;
}

static void watch_write(void *mem, uint16_t address, uint8_t value) {
    SoundCheck *check = (SoundCheck *)mem;
    if (check->watching && address == CHIP_DATA) {
        log_write(&check->original, check->apu->dspAdr, value);
    }
    if (check->watching && address == ANSWER_PORT && value == check->apu->ram[COMMANDS_DONE]) {
        check->answered = check->commands;
    }
    apu_spcWrite(check->apu, address, value);
}

static void watch_idle(void *mem, bool waiting) {
    apu_spcIdle(((SoundCheck *)mem)->apu, waiting);
}

void sound_check_attach(SoundCheck *check, Apu *apu) {
    memset(check, 0, sizeof(*check));
    check->apu = apu;
    apu->spc->mem = check;
    apu->spc->read = watch_read;
    apu->spc->write = watch_write;
    apu->spc->idle = watch_idle;
}
