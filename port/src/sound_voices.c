#include "mmx_sound_driver.h"

#define NOTE_LENGTHS_TRIPLET 0x0896u
#define NOTE_LENGTHS 0x089Du
#define NOTE_LENGTHS_DOTTED 0x08A4u
#define NOTE_OCTAVES 0x08ABu
#define VOLUME_CURVE 0x0C51u
#define PAN_CURVE 0x0C62u
#define PITCH_TABLE 0x0D6Bu
#define EFFECT_VOLUME_FACTOR 0x1C01u
#define INSTRUMENTS 0x47ACu

#define INSTRUMENT_SIZE 6u
#define PAN_LEVELS 0x14u
#define PAN_CENTRE 0x80u
#define SEMITONES 12u
#define HIGHEST_NOTE 0x60u
#define LOWEST_STRAIGHT_NOTE 0x13u
#define HIGHEST_STRAIGHT_NOTE 0x34u
#define LATE_LENGTH 0xC1u

#define CHIP_VOLUME_LEFT 0u
#define CHIP_PITCH_LOW 2u
#define CHIP_PITCH_HIGH 3u
#define CHIP_SAMPLE 4u
#define CHIP_ENVELOPE 5u
#define CHIP_GAIN 7u
#define RELEASE_GAIN 0x9Eu

#define FLAG_OCTAVE 0x07u
#define FLAG_HIGH_OCTAVES 0x08u
#define FLAG_DOTTED 0x10u
#define FLAG_TRIPLET 0x20u
#define FLAG_SLUR 0x40u
#define FLAG_SLURRING 0x80u

#define MOTION_SLIDING 0x01u
#define MOTION_RISING 0x02u
#define MOTION_RESTART_WAVE 0x10u
#define MOTION_WAVE_STEP 0x40u
#define MOTION_WAVE_FALLING 0x40u
#define MOTION_WAVE_BELOW 0x80u

#define FIRST_NOTE 0x20u

typedef struct {
    SoundDriver *d;
    SoundVoice *v;
    unsigned channel;
    uint8_t bit;
    bool effect;
    bool covered;
} Playing;

static uint8_t scale(uint8_t value, uint8_t factor) {
    return (uint8_t)((value * factor) >> 8);
}

static uint8_t read_curve(const SoundDriver *d, uint16_t table, uint16_t position) {
    uint16_t at = (uint16_t)(table + (position >> 8));
    uint8_t low = d->ram[at];
    uint8_t rise = (uint8_t)(d->ram[at + 1u] - low);
    return (uint8_t)(low + scale(rise, (uint8_t)position));
}

static uint8_t volume_curve(const SoundDriver *d, uint16_t volume) {
    return read_curve(d, VOLUME_CURVE, volume >> 3);
}

static uint8_t level_curve(const SoundDriver *d, uint16_t level) {
    return read_curve(d, VOLUME_CURVE, level >> 4);
}

static uint8_t byte_volume_curve(const SoundDriver *d, uint8_t volume) {
    return volume_curve(d, (uint16_t)(volume << 8 | 0xFFu));
}

void sound_write_voice(SoundDriver *d, unsigned channel, uint8_t reg, uint8_t value) {
    d->write_chip(d->chip, (uint8_t)(channel << 4 | reg), value);
}

static void stop_envelope(SoundDriver *d, unsigned channel) {
    sound_write_voice(d, channel, CHIP_ENVELOPE, 0u);
}

void sound_release_voice(SoundDriver *d, unsigned channel) {
    sound_write_voice(d, channel, CHIP_GAIN, RELEASE_GAIN);
    stop_envelope(d, channel);
}

void sound_load_instrument(SoundDriver *d, SoundVoice *v, unsigned channel, uint8_t number) {
    v->instrument = (uint16_t)(INSTRUMENTS + number * INSTRUMENT_SIZE);
    for (uint8_t i = 0u; i < 4u; i++) {
        sound_write_voice(d, channel, (uint8_t)(CHIP_SAMPLE + i), d->ram[(uint16_t)(v->instrument + i)]);
    }
}

void sound_restore_music_voice(SoundDriver *d, unsigned channel) {
    if (d->music[channel].instrument_number != 0u) {
        d->music_restore |= (uint8_t)(1u << channel);
    }
}

void sound_end_effect(SoundDriver *d, unsigned channel) {
    d->effects[channel].priority = 0u;
    sound_release_voice(d, channel);
    d->effects_key_off |= (uint8_t)(1u << channel);
    sound_restore_music_voice(d, channel);
}

static uint8_t wave_height(const SoundVoice *v) {
    return (v->motion & MOTION_WAVE_FALLING) != 0u ? (uint8_t)~v->wave_phase : v->wave_phase;
}

static uint16_t add_vibrato(const SoundVoice *v) {
    if (v->vibrato_depth == 0u) {
        return v->pitch;
    }
    uint16_t range = (uint16_t)((uint8_t)(v->vibrato_depth << 1) * SEMITONES);
    uint16_t bend = (uint16_t)((range * wave_height(v)) >> 8);
    return (uint16_t)((v->motion & MOTION_WAVE_BELOW) != 0u ? v->pitch - bend : v->pitch + bend);
}

static uint16_t stretch_pitch(uint16_t pitch) {
    uint8_t note = (uint8_t)(pitch >> 8);
    if (note >= HIGHEST_STRAIGHT_NOTE) {
        return (uint16_t)(pitch + (note - HIGHEST_STRAIGHT_NOTE));
    }
    if (note < LOWEST_STRAIGHT_NOTE) {
        return (uint16_t)(pitch - 0x100u + (uint8_t)((note - LOWEST_STRAIGHT_NOTE) << 1));
    }
    return pitch;
}

static uint16_t read_pitch(const SoundDriver *d, uint8_t entry) {
    uint16_t at = (uint16_t)(PITCH_TABLE + entry);
    return (uint16_t)(d->ram[at] | d->ram[at + 1u] << 8);
}

static uint16_t note_frequency(const SoundDriver *d, uint16_t pitch) {
    uint8_t twice = (uint8_t)((pitch >> 8) << 1);
    uint8_t octave = (uint8_t)(twice / (2u * SEMITONES));
    uint8_t entry = (uint8_t)(twice % (2u * SEMITONES));
    uint16_t low = read_pitch(d, entry);
    uint8_t gap = (uint8_t)(read_pitch(d, (uint8_t)(entry + 2u)) - low);
    uint16_t frequency = (uint16_t)((low + scale(gap, (uint8_t)pitch)) << 1);
    uint8_t shift = (uint8_t)(8u - octave);
    return shift < 16u ? (uint16_t)(frequency >> shift) : 0u;
}

static void write_pitch(const Playing *p) {
    SoundDriver *d = p->d;
    const SoundVoice *v = p->v;
    uint16_t pitch = add_vibrato(v);
    if (!p->effect) {
        pitch = (uint16_t)(pitch + d->pitch_change);
    }
    uint16_t frequency = note_frequency(d, stretch_pitch((uint16_t)(pitch - 0x100u)));
    uint8_t whole = d->ram[(uint16_t)(v->instrument + 4u)];
    uint8_t part = d->ram[(uint16_t)(v->instrument + 5u)];
    uint16_t rate = (uint16_t)(frequency * whole + ((uint32_t)frequency * part >> 8));
    sound_write_voice(d, p->channel, CHIP_PITCH_LOW, (uint8_t)(rate & 0xF0u));
    sound_write_voice(d, p->channel, CHIP_PITCH_HIGH, (uint8_t)(rate >> 8));
}

static void write_volume(const Playing *p) {
    SoundDriver *d = p->d;
    const SoundVoice *v = p->v;
    uint8_t volume = volume_curve(d, (uint16_t)(0x7E81u - v->tremolo_depth * (uint8_t)~wave_height(v)));
    if (!p->effect) {
        volume = scale(volume, d->song_volume);
        if ((d->fade & 1u) != 0u) {
            uint16_t position = (d->fade & 0x80u) != 0u ? d->fade_position : (uint16_t)~d->fade_position;
            volume = scale(volume, level_curve(d, position));
        }
        volume = scale(volume, level_curve(d, d->level));
    }
    volume = scale(volume, v->volume);
    uint16_t position = (uint16_t)((d->mono ? PAN_CENTRE : v->pan) * PAN_LEVELS);
    for (uint8_t side = 2u; side-- > 0u;) {
        sound_write_voice(d, p->channel, (uint8_t)(CHIP_VOLUME_LEFT + side), scale(volume, read_curve(d, PAN_CURVE, position)));
        position = (uint16_t)((PAN_LEVELS << 8) - position);
    }
}

static void slide_pitch(SoundVoice *v) {
    uint8_t step = (uint8_t)(v->slide_speed << 1);
    bool arrived;
    if ((v->motion & MOTION_RISING) != 0u) {
        uint16_t next = (uint16_t)(v->pitch + step);
        arrived = next >= v->target_pitch;
        v->pitch = next;
    } else {
        arrived = v->pitch < step || (uint16_t)(v->pitch - step) < v->target_pitch;
        v->pitch = (uint16_t)(v->pitch - step);
    }
    if (arrived) {
        v->motion--;
        v->pitch = v->target_pitch;
    }
}

static void move_voice(const Playing *p) {
    SoundVoice *v = p->v;
    uint16_t phase = (uint16_t)(v->wave_phase + v->wave_speed);
    v->wave_phase = (uint8_t)phase;
    if (phase > 0xFFu) {
        v->motion = (uint8_t)(v->motion + MOTION_WAVE_STEP);
    }
    bool sliding = (v->motion & MOTION_SLIDING) != 0u;
    if (sliding) {
        slide_pitch(v);
    }
    if (p->covered) {
        return;
    }
    if ((v->motion & MOTION_SLIDING) != 0u || v->vibrato_depth != 0u || (!p->effect && p->d->pitch_change != 0u)) {
        write_pitch(p);
    }
    write_volume(p);
}

static uint8_t next_byte(const Playing *p) {
    return p->d->ram[p->v->track++];
}

static void jump_track(const Playing *p) {
    uint8_t high = next_byte(p);
    uint8_t low = next_byte(p);
    p->v->track = (uint16_t)(high << 8 | low);
}

static void set_note_flags(SoundVoice *v, uint8_t flags) {
    v->flags = (uint8_t)((v->flags & (uint8_t)~(FLAG_SLUR | FLAG_TRIPLET | FLAG_HIGH_OCTAVES)) | flags);
}

static void repeat_track(const Playing *p, uint8_t *left, uint8_t count) {
    bool last = *left == 1u;
    *left = *left == 0u ? count : (uint8_t)(*left - 1u);
    if (last) {
        p->v->track = (uint16_t)(p->v->track + 2u);
    } else {
        jump_track(p);
    }
}

static void leave_repeat(const Playing *p, uint8_t *left, uint8_t flags) {
    if (*left != 1u) {
        p->v->track = (uint16_t)(p->v->track + 2u);
        return;
    }
    *left = 0u;
    set_note_flags(p->v, flags);
    jump_track(p);
}

static void end_track(const Playing *p) {
    SoundDriver *d = p->d;
    if (p->effect) {
        d->effects_active &= (uint8_t)~p->bit;
        d->effects_echo &= (uint8_t)~p->bit;
        sound_end_effect(d, p->channel);
        return;
    }
    p->v->track = 0u;
    p->v->instrument_number = 0u;
    if (!p->covered) {
        sound_release_voice(d, p->channel);
        d->music_key_off |= p->bit;
    }
}

static void set_tempo(const Playing *p, uint8_t high) {
    uint16_t tempo = (uint16_t)(high << 8 | next_byte(p));
    if (p->effect) {
        p->v->tempo = tempo;
    } else {
        p->d->music_tempo = tempo;
    }
}

static void set_volume(const Playing *p, uint8_t volume) {
    volume = byte_volume_curve(p->d, volume);
    if (!p->effect) {
        volume = scale(volume, byte_volume_curve(p->d, p->d->ram[EFFECT_VOLUME_FACTOR]));
    }
    p->v->volume = volume;
}

static void set_instrument(const Playing *p, uint8_t number) {
    if (!p->effect) {
        p->v->instrument_number = (uint8_t)(number + 1u);
        if (p->covered) {
            return;
        }
    }
    sound_load_instrument(p->d, p->v, p->channel, number);
}

static void set_wave(const Playing *p, uint8_t setting) {
    SoundVoice *v = p->v;
    uint8_t value = next_byte(p);
    switch (setting) {
    case 0u:
        v->vibrato_depth = value;
        break;
    case 1u:
        v->tremolo_depth = value;
        break;
    case 2u:
        v->wave_speed = value;
        break;
    case 3u:
        v->motion = (uint8_t)((v->motion & (uint8_t)~MOTION_RESTART_WAVE) | value << 4 | value >> 4);
        break;
    default:
        break;
    }
}

static void set_echo(const Playing *p, bool on) {
    uint8_t *echo = p->effect ? &p->d->effects_echo : &p->d->music_echo;
    *echo = (uint8_t)((*echo & (uint8_t)~p->bit) | (on ? p->bit : 0u));
}

static bool run_track_command(const Playing *p, uint8_t command) {
    SoundDriver *d = p->d;
    SoundVoice *v = p->v;
    switch (command) {
    case 0x00u:
        v->flags ^= FLAG_TRIPLET;
        return true;
    case 0x01u:
        v->flags ^= FLAG_SLUR;
        return true;
    case 0x02u:
        v->flags |= FLAG_DOTTED;
        return true;
    case 0x03u:
        v->flags ^= FLAG_HIGH_OCTAVES;
        return true;
    default:
        break;
    }
    uint8_t value = next_byte(p);
    uint8_t *loop = &v->loops[(command - 0x0Eu) % SOUND_LOOPS];
    switch (command) {
    case 0x04u:
        set_note_flags(v, value);
        break;
    case 0x05u:
        set_tempo(p, value);
        break;
    case 0x06u:
        v->gate_part = value;
        break;
    case 0x07u:
        set_volume(p, value);
        break;
    case 0x08u:
        set_instrument(p, value);
        break;
    case 0x09u:
        v->flags = (uint8_t)((v->flags & (uint8_t)~FLAG_OCTAVE) | value);
        break;
    case 0x0Au:
        if (!p->effect) {
            d->song_transpose = value;
        }
        break;
    case 0x0Bu:
        v->transpose = value;
        break;
    case 0x0Cu:
        v->tuning = value;
        break;
    case 0x0Du:
        v->slide_speed = value;
        break;
    case 0x0Eu:
    case 0x0Fu:
    case 0x10u:
    case 0x11u:
        repeat_track(p, loop, value);
        break;
    case 0x12u:
    case 0x13u:
    case 0x14u:
    case 0x15u:
        leave_repeat(p, loop, value);
        break;
    case 0x16u:
        v->track = (uint16_t)(value << 8 | d->ram[v->track]);
        break;
    case 0x17u:
        end_track(p);
        return false;
    case 0x18u:
        v->pan = (uint8_t)(value + PAN_CENTRE);
        break;
    case 0x19u:
        if (!p->effect) {
            d->song_volume = byte_volume_curve(d, value);
        }
        break;
    case 0x1Au:
        set_wave(p, value);
        break;
    case 0x1Bu: {
        uint8_t offset = (uint8_t)(next_byte(p) * 10u);
        if (offset != d->echo_preset) {
            d->echo_preset = offset;
            sound_use_echo_preset(d, offset);
        }
        break;
    }
    case 0x1Cu:
        set_echo(p, (value & 1u) != 0u);
        break;
    case 0x1Du:
        v->release = (uint8_t)(value | 0xA0u);
        break;
    default:
        break;
    }
    return true;
}

static uint8_t note_length(const Playing *p, uint8_t length) {
    SoundVoice *v = p->v;
    uint16_t table = NOTE_LENGTHS;
    if ((v->flags & FLAG_DOTTED) != 0u) {
        v->flags &= (uint8_t)~FLAG_DOTTED;
        table = NOTE_LENGTHS_DOTTED;
    } else if ((v->flags & FLAG_TRIPLET) != 0u) {
        table = NOTE_LENGTHS_TRIPLET;
    }
    return p->d->ram[table + length - 1u];
}

static void set_note_pitch(const Playing *p, uint8_t note) {
    SoundVoice *v = p->v;
    note = (uint8_t)(note + p->d->ram[NOTE_OCTAVES + (v->flags & (FLAG_OCTAVE | FLAG_HIGH_OCTAVES))] + v->transpose);
    if (!p->effect) {
        note = (uint8_t)(note + p->d->song_transpose);
    }
    uint16_t pitch = (uint16_t)((note << 8) + (int8_t)v->tuning);
    if (pitch >> 8 > HIGHEST_NOTE) {
        pitch = (uint16_t)(HIGHEST_NOTE << 8 | (pitch & 0xFFu));
    }
    uint8_t from = (uint8_t)(v->target_pitch >> 8);
    uint8_t to = (uint8_t)(pitch >> 8);
    v->motion &= (uint8_t)~MOTION_SLIDING;
    if (v->slide_speed != 0u && from != 0u && from != to) {
        v->motion = (uint8_t)((v->motion & (uint8_t)~MOTION_RISING) | MOTION_SLIDING | (from < to ? MOTION_RISING : 0u));
        v->pitch = v->target_pitch;
    } else {
        v->pitch = pitch;
    }
    v->target_pitch = pitch;
}

static void strike_note(const Playing *p) {
    SoundDriver *d = p->d;
    SoundVoice *v = p->v;
    if ((v->motion & MOTION_RESTART_WAVE) != 0u) {
        v->motion &= (uint8_t)~(MOTION_WAVE_FALLING | MOTION_WAVE_BELOW);
        v->wave_phase = 0u;
    }
    if (p->covered) {
        return;
    }
    if (p->effect) {
        d->effects_key_on |= p->bit;
        d->effects_key_off |= p->bit;
    } else {
        d->music_key_on |= p->bit;
        d->music_key_off |= p->bit;
    }
    sound_release_voice(d, p->channel);
}

static void play_note(const Playing *p, uint8_t code) {
    SoundVoice *v = p->v;
    v->length = (uint16_t)(v->length + (note_length(p, code >> 5) << 8));
    uint8_t note = code & 0x1Fu;
    if (note == 0u) {
        return;
    }
    set_note_pitch(p, note);
    if ((v->flags & FLAG_SLURRING) == 0u) {
        strike_note(p);
    }
    if (!p->covered) {
        write_pitch(p);
        write_volume(p);
    }
    bool slur = (v->flags & FLAG_SLUR) != 0u;
    v->flags = (uint8_t)((v->flags & (uint8_t)~FLAG_SLURRING) | (slur ? FLAG_SLURRING : 0u));
    v->gate = slur ? 0u : (uint16_t)((uint32_t)v->length * v->gate_part >> 8);
}

static bool note_goes_on(const Playing *p, uint16_t tempo) {
    SoundVoice *v = p->v;
    if (v->length == 0u) {
        return false;
    }
    move_voice(p);
    if (v->gate != 0u) {
        bool over = v->gate <= tempo;
        if (over && !p->covered) {
            stop_envelope(p->d, p->channel);
        }
        v->gate = over ? 0u : (uint16_t)(v->gate - tempo);
    }
    bool over = v->length <= tempo;
    v->length = (uint16_t)(v->length - tempo);
    return !over && v->length >> 8 < LATE_LENGTH;
}

void sound_play_voice(SoundDriver *d, unsigned channel, bool effect, bool covered, uint16_t tempo) {
    Playing p = { d, effect ? &d->effects[channel] : &d->music[channel], channel, (uint8_t)(1u << channel), effect, covered };
    if (note_goes_on(&p, tempo)) {
        return;
    }
    for (;;) {
        uint8_t code = next_byte(&p);
        if (code >= FIRST_NOTE) {
            play_note(&p, code);
            return;
        }
        if (!run_track_command(&p, code)) {
            return;
        }
    }
}
