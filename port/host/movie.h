#ifndef MMX_MOVIE_H
#define MMX_MOVIE_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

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
} Movie;

bool movie_open(Movie *movie, const char *path);
bool movie_next(Movie *movie);
void movie_poke(const Movie *movie, uint8_t *wram);

#endif
