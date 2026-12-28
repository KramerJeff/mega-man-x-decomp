#ifndef MMX_VERIFY_H
#define MMX_VERIFY_H

#include "facts.h"
#include "frame_timing.h"
#include "game_host.h"
#include "sound_check.h"

typedef struct {
    Snes *console;
    bool held;
    uint16_t wait_pc;
    Facts *facts;
    bool check_sound;
    uint32_t commands_answered;
    bool port_read;
    SoundCheck sound;
} RomHost;

bool rom_host_open(RomHost *rom_host, const uint8_t *rom, size_t rom_size, const uint8_t *original);
bool rom_host_frame(RomHost *rom_host, FrameTiming timing);
bool same_screen(const RomHost *first, const RomHost *second, uint32_t frame);
bool same_frame(const RomHost *rom_host, GameHost *host, uint32_t frame);

#endif
