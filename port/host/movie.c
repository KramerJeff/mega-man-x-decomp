#include "movie.h"

#include <string.h>

static const char *const button_names[] = { "b", "y", "select", "start", "up", "down", "left", "right", "a", "x", "l", "r" };

#define BUTTON_COUNT (sizeof(button_names) / sizeof(button_names[0]))
#define BUTTON_START 0x0008u
#define BUTTON_SELECT 0x0004u
#define BUTTON_UP 0x0010u
#define BUTTON_DOWN 0x0020u
#define BUTTON_LEFT 0x0040u
#define BUTTON_RIGHT 0x0080u

bool movie_open(Movie *movie, const char *path) {
    memset(movie, 0, sizeof(*movie));
    movie->file = fopen(path, "r");
    if (!movie->file) {
        fprintf(stderr, "cannot open %s\n", path);
    }
    return movie->file != NULL;
}

static bool parse_buttons(char *names, uint16_t *buttons) {
    *buttons = 0u;
    for (char *name = strtok(names, "+"); name; name = strtok(NULL, "+")) {
        uint32_t i = 0u;
        while (i < BUTTON_COUNT && strcmp(name, button_names[i]) != 0) {
            i++;
        }
        if (i == BUTTON_COUNT) {
            return false;
        }
        *buttons |= (uint16_t)(1u << i);
    }
    return true;
}

static bool add_byte(HeldByte *list, uint32_t *count, uint32_t address, uint32_t value) {
    if (*count == MAX_HELD_BYTES || address >= 0x20000u || value > 0xFFu) {
        return false;
    }
    list[*count].address = address;
    list[*count].value = (uint8_t)value;
    (*count)++;
    return true;
}

static bool parse_line(Movie *movie, const char *text) {
    char names[64] = "";
    uint32_t first = 0u;
    uint32_t second = 0u;
    if (sscanf(text, " wait %u", &first) == 1) {
        movie->random = false;
        movie->buttons = 0u;
        movie->left = first;
        return true;
    }
    if (sscanf(text, " press %63s %u", names, &first) == 2) {
        movie->random = false;
        movie->left = first;
        return parse_buttons(names, &movie->buttons);
    }
    if (sscanf(text, " random %u %u", &first, &second) == 2) {
        movie->random = true;
        movie->change = 0u;
        movie->left = first;
        movie->seed = second * 0x9E3779B9u + 1u;
        return true;
    }
    if (sscanf(text, " poke %x %x", &first, &second) == 2) {
        return add_byte(movie->once, &movie->once_count, first, second);
    }
    if (sscanf(text, " hold %x %x", &first, &second) == 2) {
        return add_byte(movie->held, &movie->held_count, first, second);
    }
    if (strncmp(text, "release", 7u) == 0) {
        movie->held_count = 0u;
        return true;
    }
    return false;
}

static uint32_t next_random(Movie *movie) {
    movie->seed = movie->seed * 1664525u + 1013904223u;
    return movie->seed >> 12;
}

static void pick_buttons(Movie *movie) {
    if (movie->change != 0u) {
        movie->change--;
        return;
    }
    uint16_t buttons = (uint16_t)(next_random(movie) & 0x0FFFu & ~(BUTTON_START | BUTTON_SELECT));
    buttons |= next_random(movie) % 3u != 0u ? BUTTON_RIGHT : 0u;
    if (next_random(movie) % (movie->paused ? 3u : 120u) == 0u) {
        buttons |= BUTTON_START;
        movie->paused = !movie->paused;
    }
    buttons &= (buttons & BUTTON_RIGHT) ? (uint16_t)~BUTTON_LEFT : 0xFFFFu;
    buttons &= (buttons & BUTTON_UP) ? (uint16_t)~BUTTON_DOWN : 0xFFFFu;
    movie->buttons = buttons;
    movie->change = next_random(movie) % 24u;
}

bool movie_next(Movie *movie) {
    char text[256];
    movie->once_count = 0u;
    while (movie->left == 0u) {
        if (!fgets(text, sizeof(text), movie->file)) {
            return false;
        }
        movie->line++;
        if (text[strspn(text, " \t\r\n")] != '\0' && !parse_line(movie, text)) {
            fprintf(stderr, "movie line %u is wrong: %s\n", (unsigned)movie->line, text);
            movie->failed = true;
            return false;
        }
    }
    movie->left--;
    if (movie->random) {
        pick_buttons(movie);
    }
    return true;
}

void movie_poke(const Movie *movie, uint8_t *wram) {
    for (uint32_t i = 0u; i < movie->once_count; i++) {
        wram[movie->once[i].address] = movie->once[i].value;
    }
    for (uint32_t i = 0u; i < movie->held_count; i++) {
        wram[movie->held[i].address] = movie->held[i].value;
    }
}

static void write_run(Recorder *recorder) {
    if (recorder->count == 0u) {
        return;
    }
    if (recorder->buttons == 0u) {
        fprintf(recorder->file, "wait %u\n", (unsigned)recorder->count);
    } else {
        const char *before = "press ";
        for (uint32_t i = 0u; i < BUTTON_COUNT; i++) {
            if (recorder->buttons & (1u << i)) {
                fprintf(recorder->file, "%s%s", before, button_names[i]);
                before = "+";
            }
        }
        fprintf(recorder->file, " %u\n", (unsigned)recorder->count);
    }
    fflush(recorder->file);
    recorder->count = 0u;
}

bool recorder_open(Recorder *recorder, const char *path) {
    memset(recorder, 0, sizeof(*recorder));
    recorder->file = fopen(path, "a");
    if (!recorder->file) {
        fprintf(stderr, "cannot write %s\n", path);
    }
    return recorder->file != NULL;
}

void recorder_add(Recorder *recorder, uint16_t buttons) {
    if (!recorder->file) {
        return;
    }
    if (buttons != recorder->buttons) {
        write_run(recorder);
        recorder->buttons = buttons;
    }
    recorder->count++;
}

bool recorder_close(Recorder *recorder) {
    if (!recorder->file) {
        return true;
    }
    write_run(recorder);
    bool ok = !ferror(recorder->file);
    ok = fclose(recorder->file) == 0 && ok;
    recorder->file = NULL;
    return ok;
}
