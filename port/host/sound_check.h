#ifndef MMX_SOUND_CHECK_H
#define MMX_SOUND_CHECK_H

#include "apu.h"
#include "sound_host.h"

#define SOUND_CHECK_WRITES 1024u

typedef struct {
    uint8_t reg;
    uint8_t value;
} ChipWrite;

typedef struct {
    ChipWrite writes[SOUND_CHECK_WRITES];
    uint32_t count;
} ChipLog;

typedef struct {
    SoundDriver driver;
    Apu *apu;
    ChipLog original;
    ChipLog port;
    uint8_t ticks_read;
    uint32_t tick_start;
    uint32_t longest_tick;
    uint32_t passes;
    uint32_t ticks;
    uint32_t commands;
    uint32_t commands_compared;
    uint32_t answered;
    CommandLog command_log;
    uint32_t chip_writes;
    uint32_t late_ticks;
    bool watching;
    bool failed;
} SoundCheck;

void sound_check_attach(SoundCheck *check, Apu *apu);

#endif
