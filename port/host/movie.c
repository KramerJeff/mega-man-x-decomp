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
    if (strcmp(names, "none") == 0) {
        return true;
    }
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

static bool start_buttons(Movie *movie, FrameKind kind, char *names, uint32_t frames) {
    movie->random = false;
    movie->left = frames;
    movie->timing.kind = kind;
    return parse_buttons(names, &movie->buttons);
}

static bool parse_line(Movie *movie, const char *text) {
    char names[64] = "none";
    uint32_t first = 0u;
    uint32_t second = 0u;
    if (sscanf(text, " wait %u", &first) == 1) {
        return start_buttons(movie, FRAME_PLAYED, names, first);
    }
    if (sscanf(text, " press %63s %u", names, &first) == 2) {
        return start_buttons(movie, FRAME_PLAYED, names, first);
    }
    if (sscanf(text, " lag %63s %u", names, &first) == 2) {
        return start_buttons(movie, FRAME_LAGGED, names, first);
    }
    if (sscanf(text, " drop %63s %u", names, &first) == 2) {
        return start_buttons(movie, FRAME_DROPPED, names, first);
    }
    if (sscanf(text, " cut %u", &first) == 1) {
        movie->timing.cut = first;
        return true;
    }
    if (sscanf(text, " expect %x %x", &first, &second) == 2) {
        return add_byte(movie->expected, &movie->expected_count, first, second);
    }
    if (sscanf(text, " random %u %u", &first, &second) == 2) {
        movie->random = true;
        movie->timing.kind = FRAME_PLAYED;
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
    movie->expected_count = 0u;
    movie->timing.cut = 0u;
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

bool movie_matches(Movie *movie, const uint8_t *wram) {
    for (uint32_t i = 0u; i < movie->expected_count; i++) {
        const HeldByte *byte = &movie->expected[i];
        if (wram[byte->address] != byte->value) {
            fprintf(stderr, "movie line %u: $%05X expected=$%02X actual=$%02X\n", (unsigned)movie->line, (unsigned)byte->address,
                    (unsigned)byte->value, (unsigned)wram[byte->address]);
            movie->failed = true;
        }
    }
    return !movie->failed;
}

void movie_poke(const Movie *movie, uint8_t *wram) {
    for (uint32_t i = 0u; i < movie->once_count; i++) {
        wram[movie->once[i].address] = movie->once[i].value;
    }
    for (uint32_t i = 0u; i < movie->held_count; i++) {
        wram[movie->held[i].address] = movie->held[i].value;
    }
}

static void write_buttons(FILE *file, uint16_t buttons) {
    const char *before = "";
    for (uint32_t i = 0u; i < BUTTON_COUNT; i++) {
        if (buttons & (1u << i)) {
            fprintf(file, "%s%s", before, button_names[i]);
            before = "+";
        }
    }
    if (buttons == 0u) {
        fputs("none", file);
    }
}

static void write_run(Recorder *recorder) {
    if (recorder->count == 0u) {
        return;
    }
    static const char *const kinds[] = { "press ", "lag ", "drop " };
    if (recorder->buttons == 0u && recorder->kind == FRAME_PLAYED) {
        fputs("wait", recorder->file);
    } else {
        fputs(kinds[recorder->kind], recorder->file);
        write_buttons(recorder->file, recorder->buttons);
    }
    fprintf(recorder->file, " %u\n", (unsigned)recorder->count);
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

void recorder_add(Recorder *recorder, uint16_t buttons, FrameTiming timing) {
    if (!recorder->file) {
        return;
    }
    if (buttons != recorder->buttons || timing.kind != recorder->kind || timing.cut != 0u) {
        write_run(recorder);
        recorder->buttons = buttons;
        recorder->kind = timing.kind;
    }
    if (timing.cut != 0u) {
        fprintf(recorder->file, "cut %u\n", (unsigned)timing.cut);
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
