#ifndef MMX_MOVIE_H
#define MMX_MOVIE_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "frame_timing.h"

#define MAX_HELD_BYTES 32u

typedef struct {
    uint32_t address;
    uint8_t value;
} HeldByte;

typedef struct {
    FILE *file;
    uint32_t line;
    uint32_t left;
    uint32_t seed;
    uint32_t change;
    bool random;
    bool paused;
    bool failed;
    uint16_t buttons;
    HeldByte held[MAX_HELD_BYTES];
    uint32_t held_count;
    HeldByte once[MAX_HELD_BYTES];
    uint32_t once_count;
    HeldByte expected[MAX_HELD_BYTES];
    uint32_t expected_count;
    FrameTiming timing;
} Movie;

typedef struct {
    FILE *file;
    uint16_t buttons;
    FrameKind kind;
    uint32_t count;
} Recorder;

bool movie_open(Movie *movie, const char *path);
bool movie_next(Movie *movie);
bool movie_matches(Movie *movie, const uint8_t *wram);
void movie_poke(const Movie *movie, uint8_t *wram);
bool recorder_open(Recorder *recorder, const char *path);
void recorder_add(Recorder *recorder, uint16_t buttons, FrameTiming timing);
bool recorder_close(Recorder *recorder);

#endif
