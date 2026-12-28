#ifndef MMX_GAME_HOST_H
#define MMX_GAME_HOST_H

#include "frame_timing.h"
#include "mmx_routines.h"
#include "snes.h"
#include "sound_host.h"

#define TASK_SLOTS 7u
#define APU_CYCLES_PER_READ 16

typedef struct {
    MmxState state;
    MmxApu apu;
    MmxBus bus;
    MmxTaskHost tasks;
    Snes *chips;
    SoundHost sound;
    void *main;
    void *game;
    void *scheduler;
    void *running[TASK_SLOTS];
    uint32_t checks_left;
    bool cut;
    bool failed;
} GameHost;

typedef struct {
    uint16_t h;
    uint16_t v;
    uint32_t frames;
    double apu_cycles;
    bool vblank;
} ChipTime;

ChipTime chip_time(const Snes *snes);
void run_sound_chip(Snes *snes);
void set_chip_time(Snes *snes, const ChipTime *time);
Snes *open_console(const uint8_t *rom, size_t rom_size);

bool game_host_open(GameHost *host, const uint8_t *rom, size_t rom_size);
bool game_host_frame(GameHost *host, FrameTiming timing);
void game_host_close(GameHost *host);

#endif
