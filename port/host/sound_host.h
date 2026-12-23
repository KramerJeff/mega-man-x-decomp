#ifndef MMX_SOUND_HOST_H
#define MMX_SOUND_HOST_H

#include "apu.h"
#include "mmx_sound_driver.h"

#define COMMAND_HISTORY 64u
#define NO_COMMAND_LIMIT UINT32_MAX

typedef struct {
    uint32_t count;
    uint32_t hashes[COMMAND_HISTORY];
} CommandLog;

typedef struct {
    SoundDriver driver;
    Apu *chip;
    uint32_t tick_cycles;
    uint32_t command_limit;
    CommandLog commands;
} SoundHost;

void log_command(CommandLog *log, const uint8_t *ports);
bool same_commands(const CommandLog *a, const CommandLog *b);
void sound_host_open(SoundHost *sound, Apu *chip);
void sound_host_run(SoundHost *sound, int cycles);

int run_sound_cycles(Apu *apu, int cycles);

#endif
