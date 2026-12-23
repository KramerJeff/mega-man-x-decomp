#include "mmx_sound_driver.h"

#include <string.h>

#define ECHO_FILTERS 0x0B1Du
#define ECHO_PRESETS 0x0D90u
#define SONG 0x0DB0u
#define EFFECT_COUNT 0x1C00u
#define EFFECT_TABLE 0x1C02u
#define SAMPLE_DIRECTORY_PAGE 0x47u

#define CHIP_ECHO_FEEDBACK 0x0Du
#define CHIP_FILTER 0x0Fu
#define CHIP_MASTER_LEFT 0x0Cu
#define CHIP_MASTER_RIGHT 0x1Cu
#define CHIP_ECHO_LEFT 0x2Cu
#define CHIP_PITCH_MODULATION 0x2Du
#define CHIP_ECHO_RIGHT 0x3Cu
#define CHIP_NOISE_VOICES 0x3Du
#define CHIP_KEY_ON 0x4Cu
#define CHIP_ECHO_VOICES 0x4Du
#define CHIP_KEY_OFF 0x5Cu
#define CHIP_DIRECTORY 0x5Du
#define CHIP_FLAGS 0x6Cu
#define CHIP_ECHO_PAGE 0x6Du
#define CHIP_ECHO_DELAY 0x7Du
#define CHIP_ENVELOPE 5u
#define CHIP_GAIN 7u
#define ECHO_WRITES_OFF 0x20u

#define FIRST_COMMAND 0xF0u
#define COMMAND_STOP_ALL 0xF0u
#define COMMAND_STOP_EFFECTS 0xF1u
#define COMMAND_STOP_MUSIC 0xF2u
#define COMMAND_PAUSE 0xF3u
#define COMMAND_RESUME 0xF4u
#define COMMAND_FADE_IN 0xF5u
#define COMMAND_FADE_OUT 0xF6u
#define COMMAND_STEREO 0xF7u
#define COMMAND_MONO 0xF8u
#define COMMAND_RECEIVE 0xF9u
#define COMMAND_RECEIVE_SONG 0xFAu
#define COMMAND_RESTART_SONG 0xFBu
#define COMMAND_TEMPO 0xFCu
#define COMMAND_PITCH 0xFDu
#define COMMAND_RAISE_LEVEL 0xFEu
#define COMMAND_LOWER_LEVEL 0xFFu

#define FIRST_BLOCK 0xCCu
#define MOVE_UP 0xFFu
#define MOVE_DOWN 0x01u
#define TRACK_END 0x17u
#define PAN_CENTRE 0x80u
#define NEW_VOICE_MOTION 0x10u
#define NEW_VOICE_RELEASE 0xB8u

static void write_chip(SoundDriver *d, uint8_t reg, uint8_t value) {
    d->write_chip(d->chip, reg, value);
}

static uint16_t read_big_endian(const SoundDriver *d, uint16_t at) {
    return (uint16_t)(d->ram[at] << 8 | d->ram[(uint16_t)(at + 1u)]);
}

static uint16_t signed_change(uint8_t value, uint16_t (*size)(uint8_t)) {
    return (value & 0x80u) != 0u ? (uint16_t)-size((uint8_t)-value) : size(value);
}

static uint16_t tempo_change_size(uint8_t value) {
    return (uint16_t)(value * 3u + (value * 0x69u >> 8));
}

static uint16_t pitch_change_size(uint8_t value) {
    return (uint16_t)(value << 4);
}

static void load_volumes(SoundDriver *d, uint8_t offset) {
    const uint8_t *preset = &d->ram[ECHO_PRESETS + offset];
    if (d->mono) {
        d->master_left = d->master_right = preset[0];
        d->echo_left = d->echo_right = preset[3];
    } else {
        d->master_left = preset[1];
        d->master_right = preset[2];
        d->echo_left = preset[4];
        d->echo_right = preset[5];
    }
}

static void write_echo_filter(SoundDriver *d, uint8_t filter) {
    for (uint8_t i = 0u; i < 8u; i++) {
        write_chip(d, (uint8_t)(CHIP_FILTER + (i << 4)), d->ram[ECHO_FILTERS + (uint8_t)(filter * 8u) + i]);
    }
}

void sound_use_echo_preset(SoundDriver *d, uint8_t offset) {
    const uint8_t *preset = &d->ram[ECHO_PRESETS + offset];
    load_volumes(d, offset);
    write_chip(d, CHIP_ECHO_VOICES, 0u);
    write_chip(d, CHIP_ECHO_RIGHT, 0u);
    write_chip(d, CHIP_ECHO_LEFT, 0u);
    write_chip(d, CHIP_FLAGS, ECHO_WRITES_OFF);
    write_chip(d, CHIP_ECHO_PAGE, preset[6]);
    uint8_t old_delay = d->read_chip(d->chip, CHIP_ECHO_DELAY) & 0x0Fu;
    int wait = -(old_delay + 2);
    if ((d->echo_delay & 0x80u) != 0u) {
        wait += (int8_t)d->echo_delay;
        wait = wait < -0x20 ? -0x20 : wait;
    }
    d->echo_delay = (uint8_t)wait;
    write_chip(d, CHIP_ECHO_DELAY, preset[7]);
    d->echo_delay_end = (uint8_t)(preset[7] << 1);
    write_chip(d, CHIP_ECHO_FEEDBACK, preset[8]);
    write_echo_filter(d, preset[9]);
}

static void silence_music(SoundDriver *d) {
    for (unsigned channel = SOUND_VOICES; channel-- > 0u;) {
        uint8_t bit = (uint8_t)(1u << channel);
        if ((d->effects_active & bit) == 0u) {
            sound_release_voice(d, channel);
            d->music_key_off |= bit;
        }
    }
    d->music_key_on = 0u;
    d->music_restore = 0u;
}

static void stop_music(SoundDriver *d) {
    silence_music(d);
    d->music_echo = 0u;
    memset(d->music, 0, sizeof(d->music));
}

static void stop_effects(SoundDriver *d) {
    for (unsigned channel = SOUND_VOICES; channel-- > 0u;) {
        if ((d->effects_active & 1u << channel) != 0u) {
            sound_end_effect(d, channel);
        }
    }
    d->effects_active = 0u;
    d->effects_key_on = 0u;
    d->effects_echo = 0u;
}

static void resume_music(SoundDriver *d) {
    d->paused = false;
    d->music_key_on = 0u;
    for (unsigned channel = SOUND_VOICES; channel-- > 0u;) {
        if ((d->effects_active & 1u << channel) == 0u) {
            sound_restore_music_voice(d, channel);
        }
    }
}

static void start_voice(SoundVoice *v, uint16_t track, uint8_t pan) {
    v->track = track;
    v->motion = NEW_VOICE_MOTION;
    v->release = NEW_VOICE_RELEASE;
    v->pan = pan;
}

static void end_fade(SoundDriver *d) {
    d->fade = 0u;
    d->fade_step = 0u;
    d->fade_position = 0u;
}

static void start_music(SoundDriver *d, uint16_t tracks) {
    stop_music(d);
    d->tempo_change = 0u;
    d->song_transpose = 0u;
    d->pitch_change = 0u;
    d->song_volume = 0xFFu;
    end_fade(d);
    for (unsigned channel = SOUND_VOICES; channel-- > 0u; tracks = (uint16_t)(tracks + 2u)) {
        uint16_t track = read_big_endian(d, tracks);
        if (d->ram[track] != TRACK_END) {
            start_voice(&d->music[channel], track, PAN_CENTRE);
        }
    }
}

static void start_effect(SoundDriver *d, uint16_t effect) {
    uint8_t priority = d->ram[effect];
    uint16_t tracks = (uint16_t)(effect + 1u);
    for (unsigned channel = SOUND_VOICES; channel-- > 0u; tracks = (uint16_t)(tracks + 2u)) {
        uint8_t bit = (uint8_t)(1u << channel);
        SoundVoice *v = &d->effects[channel];
        uint16_t track = read_big_endian(d, tracks);
        if (d->ram[track] == TRACK_END || priority < v->priority) {
            continue;
        }
        d->effects_active |= bit;
        d->effects_echo &= (uint8_t)~bit;
        d->music_key_on &= (uint8_t)~bit;
        memset(v, 0, sizeof(*v));
        sound_release_voice(d, channel);
        v->priority = priority;
        start_voice(v, track, (uint8_t)(d->in[1] + PAN_CENTRE));
    }
}

static void play_sound(SoundDriver *d, uint8_t number) {
    uint8_t count = d->ram[EFFECT_COUNT];
    if (count != 0u) {
        number = (uint8_t)(number % count);
    }
    uint16_t sound = read_big_endian(d, (uint16_t)(EFFECT_TABLE + number * 2u));
    if (sound == 0u) {
        return;
    }
    if (d->ram[sound] == 0u) {
        start_music(d, (uint16_t)(sound + 1u));
    } else {
        start_effect(d, sound);
    }
}

static uint16_t move_step(const SoundDriver *d) {
    return (uint16_t)(d->in[3] << 8 | d->in[2]);
}

static void start_fade(SoundDriver *d, uint8_t direction) {
    uint16_t step = move_step(d);
    if (direction == d->fade) {
        return;
    }
    if (step == 0u) {
        end_fade(d);
        return;
    }
    d->fade_position = d->fade == 0u ? 0u : (uint16_t)~d->fade_position;
    d->fade_step = step;
    d->fade = direction;
}

static void move_level(SoundDriver *d, uint8_t direction) {
    d->level_step = move_step(d);
    if (d->level_step == 0u) {
        d->level = 0xFFFFu;
        d->level_move = 0u;
        return;
    }
    d->level_target = d->in[1];
    d->level_move = direction;
}

static void start_receiving(SoundDriver *d) {
    stop_music(d);
    stop_effects(d);
    d->out[0] = 0xAAu;
    d->out[1] = 0xBBu;
    d->receiver = SOUND_WAIT_FIRST_BLOCK;
}

static void run_command(SoundDriver *d, uint8_t command) {
    switch (command) {
    case COMMAND_STOP_ALL:
        stop_music(d);
        stop_effects(d);
        break;
    case COMMAND_STOP_EFFECTS:
        stop_effects(d);
        break;
    case COMMAND_STOP_MUSIC:
        stop_music(d);
        break;
    case COMMAND_PAUSE:
        d->paused = true;
        silence_music(d);
        break;
    case COMMAND_RESUME:
        resume_music(d);
        break;
    case COMMAND_FADE_IN:
        start_fade(d, MOVE_UP);
        break;
    case COMMAND_FADE_OUT:
        start_fade(d, MOVE_DOWN);
        break;
    case COMMAND_STEREO:
    case COMMAND_MONO:
        d->mono = command == COMMAND_MONO;
        load_volumes(d, d->echo_preset);
        break;
    case COMMAND_RECEIVE:
    case COMMAND_RECEIVE_SONG:
        start_receiving(d);
        break;
    case COMMAND_RESTART_SONG:
        start_music(d, SONG);
        break;
    case COMMAND_TEMPO:
        d->tempo_change = signed_change(d->in[1], tempo_change_size);
        break;
    case COMMAND_PITCH:
        d->pitch_change = signed_change(d->in[1], pitch_change_size);
        break;
    case COMMAND_RAISE_LEVEL:
        move_level(d, MOVE_UP);
        break;
    case COMMAND_LOWER_LEVEL:
        move_level(d, MOVE_DOWN);
        break;
    default:
        play_sound(d, command);
        break;
    }
}

static void answer_command(SoundDriver *d) {
    memset(d->in, 0, sizeof(d->in));
    d->out[2] = d->commands_done;
    d->out[3] = d->last_command;
}

static void finish_receiving(SoundDriver *d) {
    d->receiver = SOUND_RUNNING;
    if (!d->started) {
        sound_driver_start(d);
        return;
    }
    d->commands_done = 1u;
    d->waiting_ticks = 0u;
    d->new_ticks = 0u;
    if (d->last_command == COMMAND_RECEIVE_SONG) {
        start_music(d, SONG);
    }
    answer_command(d);
}

static void receive_block(SoundDriver *d) {
    bool more = d->in[1] != 0u;
    d->receive_address = (uint16_t)(d->in[3] << 8 | d->in[2]);
    d->out[0] = d->in[0];
    if (more) {
        d->receiver = SOUND_WAIT_FIRST_BYTE;
    } else {
        finish_receiving(d);
    }
}

static void receive(SoundDriver *d) {
    switch (d->receiver) {
    case SOUND_WAIT_FIRST_BLOCK:
        if (d->in[0] == FIRST_BLOCK) {
            receive_block(d);
        }
        break;
    case SOUND_WAIT_FIRST_BYTE:
        if (d->in[0] == 0u) {
            d->receive_counter = 0u;
            d->receiver = SOUND_RECEIVE_BYTES;
        }
        break;
    case SOUND_RECEIVE_BYTES:
        if (d->in[0] == d->receive_counter) {
            d->ram[d->receive_address++] = d->in[1];
            d->out[0] = d->receive_counter++;
        } else if (((d->receive_counter - d->in[0]) & 0x80) != 0) {
            receive_block(d);
        }
        break;
    default:
        break;
    }
}

void sound_driver_read_ports(SoundDriver *d) {
    if (d->receiver != SOUND_RUNNING) {
        receive(d);
        return;
    }
    uint8_t command = d->in[0];
    if (command == 0u) {
        return;
    }
    d->commands_done++;
    d->last_command = command;
    run_command(d, command);
    if (d->receiver == SOUND_RUNNING) {
        answer_command(d);
    }
}

static void write_echo_volume(SoundDriver *d) {
    if (d->echo_delay == d->echo_delay_end) {
        write_chip(d, CHIP_ECHO_VOICES, (uint8_t)((d->music_echo & (uint8_t)~d->effects_active) | d->effects_echo));
        write_chip(d, CHIP_ECHO_LEFT, d->echo_left);
        write_chip(d, CHIP_ECHO_RIGHT, d->echo_right);
        return;
    }
    if ((d->echo_delay & 0x80u) == 0u) {
        write_chip(d, CHIP_FLAGS, 0u);
        write_chip(d, CHIP_ECHO_VOICES, 0xFFu);
    }
    d->echo_delay++;
}

static void start_envelope(SoundDriver *d, const SoundVoice *v, unsigned channel) {
    sound_write_voice(d, channel, CHIP_GAIN, v->release);
    sound_write_voice(d, channel, CHIP_ENVELOPE, d->ram[(uint16_t)(v->instrument + 1u)]);
}

static void strike_voices(SoundDriver *d) {
    uint8_t key_on = d->music_key_on | d->effects_key_on;
    write_echo_volume(d);
    write_chip(d, CHIP_MASTER_LEFT, d->master_left);
    write_chip(d, CHIP_MASTER_RIGHT, d->master_right);
    for (unsigned channel = SOUND_VOICES; channel-- > 0u;) {
        uint8_t bit = (uint8_t)(1u << channel);
        SoundVoice *music = &d->music[channel];
        if ((d->effects_key_on & bit) != 0u) {
            start_envelope(d, &d->effects[channel], channel);
        } else if ((d->music_restore & bit) != 0u) {
            sound_load_instrument(d, music, channel, (uint8_t)(music->instrument_number - 1u));
        } else if ((d->music_key_on & bit) != 0u) {
            start_envelope(d, music, channel);
        }
    }
    d->effects_key_on = 0u;
    d->music_restore = 0u;
    d->music_key_on = 0u;
    write_chip(d, CHIP_KEY_OFF, 0u);
    write_chip(d, CHIP_KEY_ON, key_on);
}

static void move_fade(SoundDriver *d) {
    uint32_t position = (uint32_t)d->fade_position + d->fade_step;
    if (position > 0xFFFFu) {
        d->fade = (d->fade & 0x80u) != 0u ? 0u : d->fade;
        d->fade_step = 0u;
        position = 0xFFFFu;
    }
    d->fade_position = (uint16_t)position;
}

static void step_level(SoundDriver *d) {
    if ((d->level_move & 1u) == 0u) {
        return;
    }
    bool up = d->level_move == MOVE_UP;
    int32_t level = up ? d->level + d->level_step : d->level - d->level_step;
    uint8_t high = (uint8_t)(level >> 8);
    bool arrived = level < 0 || level > 0xFFFF || (up ? high >= d->level_target : high < d->level_target);
    if (arrived) {
        d->level_move = 0u;
        high = d->level_target;
    }
    d->level = (uint16_t)(high << 8 | (level & 0xFF));
}

static void play_music(SoundDriver *d) {
    uint8_t covered = d->effects_active;
    uint16_t tempo = (uint16_t)(d->music_tempo + d->tempo_change);
    for (unsigned channel = SOUND_VOICES; channel-- > 0u;) {
        if (d->music[channel].track != 0u) {
            sound_play_voice(d, channel, false, (covered & 1u << channel) != 0u, tempo);
        }
    }
    move_fade(d);
    step_level(d);
}

static void play_effects(SoundDriver *d) {
    for (unsigned channel = SOUND_VOICES; channel-- > 0u;) {
        if ((d->effects_active & 1u << channel) != 0u) {
            sound_play_voice(d, channel, true, false, d->effects[channel].tempo);
        }
    }
}

static void play_voices(SoundDriver *d) {
    if (!d->paused) {
        play_music(d);
    }
    play_effects(d);
    uint8_t key_off = d->effects_key_off | d->music_key_off;
    d->effects_key_off = 0u;
    d->music_key_off = 0u;
    write_chip(d, CHIP_KEY_OFF, key_off);
}

void sound_driver_run_tick(SoundDriver *d) {
    d->waiting_ticks = (uint8_t)(d->waiting_ticks + d->new_ticks);
    d->new_ticks = 0u;
    if (d->waiting_ticks == 0u) {
        return;
    }
    d->waiting_ticks--;
    d->voices_played = !d->voices_played;
    if (d->voices_played) {
        play_voices(d);
    } else {
        strike_voices(d);
    }
}

void sound_driver_poll(SoundDriver *d) {
    sound_driver_read_ports(d);
    if (d->receiver == SOUND_RUNNING) {
        sound_driver_run_tick(d);
    }
}

void sound_driver_start(SoundDriver *d) {
    d->started = true;
    write_chip(d, CHIP_DIRECTORY, SAMPLE_DIRECTORY_PAGE);
    write_chip(d, CHIP_NOISE_VOICES, 0u);
    write_chip(d, CHIP_PITCH_MODULATION, 0u);
    sound_use_echo_preset(d, 0u);
    memset(d->in, 0, sizeof(d->in));
    d->commands_done = 1u;
    d->out[2] = 1u;
    d->out[3] = 0u;
    d->level = 0xFFFFu;
}

void sound_driver_reset(SoundDriver *d) {
    SoundDriver fresh = { .ram = d->ram, .chip = d->chip, .write_chip = d->write_chip, .read_chip = d->read_chip,
                          .out = { 0xAAu, 0xBBu, 0u, 0u }, .receiver = SOUND_WAIT_FIRST_BLOCK };
    *d = fresh;
}
