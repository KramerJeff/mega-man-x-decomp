#ifndef MMX_SOUND_DRIVER_H
#define MMX_SOUND_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

#define SOUND_VOICES 8u
#define SOUND_LOOPS 4u
#define SOUND_SAMPLES_PER_TICK 256u
#define CHIP_ENVELOPE 5u
#define CHIP_GAIN 7u
#define PAN_CENTRE 0x80u

typedef struct {
    uint16_t track;
    uint8_t loops[SOUND_LOOPS];
    uint8_t flags;
    uint8_t gate_part;
    uint16_t gate;
    uint16_t length;
    uint16_t pitch;
    uint16_t target_pitch;
    uint8_t motion;
    uint8_t vibrato_depth;
    uint8_t tremolo_depth;
    uint8_t wave_speed;
    uint8_t wave_phase;
    uint8_t slide_speed;
    uint8_t transpose;
    uint8_t tuning;
    uint8_t volume;
    uint8_t pan;
    uint16_t instrument;
    uint8_t release;
    uint8_t instrument_number;
    uint8_t priority;
    uint16_t tempo;
} SoundVoice;

typedef enum {
    SOUND_RUNNING,
    SOUND_WAIT_FIRST_BLOCK,
    SOUND_WAIT_FIRST_BYTE,
    SOUND_RECEIVE_BYTES
} SoundReceiver;

typedef struct {
    uint8_t *ram;
    void *chip;
    void (*write_chip)(void *chip, uint8_t reg, uint8_t value);
    uint8_t (*read_chip)(void *chip, uint8_t reg);
    uint8_t in[4];
    uint8_t out[4];
    uint8_t new_ticks;
    uint8_t waiting_ticks;
    uint8_t commands_done;
    uint8_t last_command;
    SoundReceiver receiver;
    bool started;
    uint16_t receive_address;
    uint8_t receive_counter;
    bool voices_played;
    bool paused;
    bool mono;
    uint8_t echo_preset;
    uint8_t echo_delay_end;
    uint8_t echo_delay;
    uint8_t master_left;
    uint8_t master_right;
    uint8_t echo_left;
    uint8_t echo_right;
    uint8_t effects_active;
    uint8_t effects_key_on;
    uint8_t effects_key_off;
    uint8_t effects_echo;
    uint8_t music_key_on;
    uint8_t music_key_off;
    uint8_t music_echo;
    uint8_t music_restore;
    uint16_t music_tempo;
    uint16_t tempo_change;
    uint8_t song_volume;
    uint8_t song_transpose;
    uint16_t pitch_change;
    uint8_t fade;
    uint16_t fade_step;
    uint16_t fade_position;
    uint8_t level_move;
    uint8_t level_target;
    uint16_t level_step;
    uint16_t level;
    SoundVoice music[SOUND_VOICES];
    SoundVoice effects[SOUND_VOICES];
} SoundDriver;

void sound_driver_reset(SoundDriver *d);
void sound_driver_start(SoundDriver *d);
void sound_driver_poll(SoundDriver *d);
void sound_driver_read_ports(SoundDriver *d);
void sound_driver_run_tick(SoundDriver *d);

void sound_write_voice(SoundDriver *d, unsigned channel, uint8_t reg, uint8_t value);
void sound_release_voice(SoundDriver *d, unsigned channel);
void sound_load_instrument(SoundDriver *d, SoundVoice *v, unsigned channel, uint8_t number);
void sound_use_echo_preset(SoundDriver *d, uint8_t offset);
void sound_restore_music_voice(SoundDriver *d, unsigned channel);
void sound_end_effect(SoundDriver *d, unsigned channel);
void sound_play_voice(SoundDriver *d, unsigned channel, bool effect, bool covered, uint16_t tempo);

#endif
