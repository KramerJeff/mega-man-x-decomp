#ifndef MMX_VERIFY_H
#define MMX_VERIFY_H

#include "game_host.h"

typedef struct {
    Snes *console;
    bool held;
} RomHost;

bool rom_host_open(RomHost *rom_host, const uint8_t *rom, size_t rom_size);
bool rom_host_frame(RomHost *rom_host);
bool same_frame(const RomHost *rom_host, GameHost *host, uint32_t frame);

#endif
