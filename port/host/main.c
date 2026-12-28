#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "draw_lines.h"
#include "movie.h"
#include "verify.h"
#include "window.h"

#define PICTURE_WIDTH 512u
#define PICTURE_HEIGHT 480u
#define PICTURE_SIZE (PICTURE_WIDTH * PICTURE_HEIGHT * 4u)

static GameHost game;

static uint8_t *read_rom(const char *path, size_t *size) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    *size = (size_t)ftell(file);
    rewind(file);
    uint8_t *rom = malloc(*size);
    if (rom && fread(rom, 1u, *size, file) != *size) {
        free(rom);
        rom = NULL;
    }
    fclose(file);
    return rom;
}

static bool save_picture(Snes *snes, const char *path) {
    static uint8_t pixels[PICTURE_SIZE];
    uint8_t header[54] = { 'B', 'M' };
    uint32_t fields[] = { 54u + PICTURE_SIZE, 0u, 54u, 40u, PICTURE_WIDTH, (uint32_t)-(int32_t)PICTURE_HEIGHT, 0x00200001u };
    snes_setPixels(snes, pixels);
    memcpy(&header[2], fields, sizeof(fields));
    FILE *file = fopen(path, "wb");
    if (!file) {
        return false;
    }
    bool ok = fwrite(header, 1u, sizeof(header), file) == sizeof(header) && fwrite(pixels, 1u, PICTURE_SIZE, file) == PICTURE_SIZE;
    return fclose(file) == 0 && ok;
}

static bool replay_tape(const char *path) {
    static Movie tape;
    FILE *file = fopen(path, "r");
    if (!file) {
        return true;
    }
    fclose(file);
    if (!movie_open(&tape, path)) {
        return false;
    }
    fprintf(stderr, "replaying %s\n", path);
    draw_lines = false;
    bool ok = true;
    while (ok && movie_next(&tape) && movie_matches(&tape, game.state.wram)) {
        movie_poke(&tape, game.state.wram);
        game.chips->input1->currentState = tape.buttons;
        ok = game_host_frame(&game, tape.timing);
    }
    fclose(tape.file);
    draw_lines = true;
    return ok && !tape.failed;
}

static int play_movie(const uint8_t *rom, size_t rom_size, const char *movie_path, bool verify, const char *picture, Recorder *recorder) {
    static Movie movie;
    RomHost original = { 0 };
    const uint8_t *ram = game.state.wram;
    uint32_t frame = 0u;
    original.check_sound = true;
    if (!movie_open(&movie, movie_path) ||
        (verify && !rom_host_open(&original, rom, rom_size, rom))) {
        return 1;
    }
    bool ok = !verify || same_frame(&original, &game, frame);
    while (ok && movie_next(&movie) && movie_matches(&movie, game.state.wram)) {
        frame++;
        draw_lines = picture && movie.left < 2u;
        movie_poke(&movie, game.state.wram);
        game.chips->input1->currentState = movie.buttons;
        recorder_add(recorder, movie.buttons, movie.timing);
        if (verify) {
            movie_poke(&movie, original.console->ram);
            original.console->input1->currentState = movie.buttons;
            ok = rom_host_frame(&original, movie.timing);
            game.sound.command_limit = original.commands_answered;
        }
        ok = game_host_frame(&game, movie.timing) && ok && (!verify || same_frame(&original, &game, frame));
    }
    if (picture) {
        ok = save_picture(game.chips, picture) && ok;
    }
    ok = ok && !movie.failed;
    printf("%s %u frames: mode %02X %02X %02X level %02X checkpoint %02X play %02X %02X %02X %02X\n",
           ok ? (verify ? "VERIFIED" : "PLAYED") : "STOPPED after", (unsigned)frame,
           (unsigned)ram[WRAM_GAME_MODE], (unsigned)ram[WRAM_GAME_SUBMODE], (unsigned)ram[WRAM_GAME_MODE_STEP],
           (unsigned)ram[WRAM_LEVEL_ID], (unsigned)ram[WRAM_CHECKPOINT], (unsigned)ram[WRAM_PLAY_STATE],
           (unsigned)ram[WRAM_PLAY_SUBSTATE], (unsigned)ram[WRAM_PLAY_STEP], (unsigned)ram[WRAM_PLAY_SUBSTEP]);
    return ok ? 0 : 1;
}

static int play_original(const uint8_t *rom, size_t rom_size, const char *movie_path, const char *facts_path, const char *other_path) {
    static Movie movie;
    RomHost original = { 0 };
    RomHost other = { 0 };
    size_t other_size = 0u;
    uint8_t *other_rom = other_path ? read_rom(other_path, &other_size) : NULL;
    uint32_t frame = 0u;
    draw_lines = false;
    original.facts = facts_path ? facts_open(facts_path) : NULL;
    if ((facts_path && !original.facts) || (other_path && !other_rom) || !movie_open(&movie, movie_path) ||
        !rom_host_open(&original, rom, rom_size, rom) || (other_rom && !rom_host_open(&other, other_rom, other_size, rom))) {
        return 1;
    }
    bool ok = !other_rom || same_screen(&original, &other, frame);
    while (ok && movie_next(&movie) && movie_matches(&movie, original.console->ram)) {
        frame++;
        movie_poke(&movie, original.console->ram);
        original.console->input1->currentState = movie.buttons;
        ok = rom_host_frame(&original, movie.timing);
        if (other_rom) {
            movie_poke(&movie, other.console->ram);
            other.console->input1->currentState = movie.buttons;
            ok = rom_host_frame(&other, movie.timing) && ok && same_screen(&original, &other, frame);
        }
    }
    ok = (!original.facts || facts_close(original.facts)) && ok && !movie.failed;
    const uint8_t *ram = original.console->ram;
    printf("%s %u frames: mode %02X %02X %02X level %02X checkpoint %02X\n", ok ? (other_rom ? "MATCHED" : "PLAYED") : "STOPPED after",
           (unsigned)frame, (unsigned)ram[WRAM_GAME_MODE], (unsigned)ram[WRAM_GAME_SUBMODE], (unsigned)ram[WRAM_GAME_MODE_STEP],
           (unsigned)ram[WRAM_LEVEL_ID], (unsigned)ram[WRAM_CHECKPOINT]);
    return ok ? 0 : 1;
}

int main(int argc, char **argv) {
    const char *movie = NULL;
    const char *picture = NULL;
    const char *tape = NULL;
    static Recorder recorder;
    const char *facts = NULL;
    const char *other = NULL;
    bool original = false;
    bool verify = false;
    bool mute = false;
    size_t rom_size = 0u;
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--verify") == 0) {
            verify = true;
        } else if (strcmp(argv[i], "--mute") == 0) {
            mute = true;
        } else if (strcmp(argv[i], "--movie") == 0 && i + 1 < argc) {
            movie = argv[++i];
        } else if (strcmp(argv[i], "--picture") == 0 && i + 1 < argc) {
            picture = argv[++i];
        } else if (strcmp(argv[i], "--original") == 0) {
            original = true;
        } else if (strcmp(argv[i], "--facts") == 0 && i + 1 < argc) {
            facts = argv[++i];
        } else if (strcmp(argv[i], "--against") == 0 && i + 1 < argc) {
            other = argv[++i];
        } else if (strcmp(argv[i], "--record") == 0 && i + 1 < argc) {
            tape = argv[++i];
        }
    }
    uint8_t *rom = argc > 1 ? read_rom(argv[1], &rom_size) : NULL;
    original = original || facts || other;
    if (!rom || (tape && verify) || (original && (!movie || tape || verify))) {
        fprintf(stderr, "usage: mmx ROM [--mute] [--record FILE]\n       mmx ROM --movie FILE [--verify | --record FILE] [--picture FILE.bmp]\n"
                        "       mmx ROM --movie FILE --original [--facts FILE] [--against OTHER_ROM]\n");
        return 2;
    }
    if (original) {
        return play_original(rom, rom_size, movie, facts, other);
    }
    if (!game_host_open(&game, rom, rom_size) || (tape && (!replay_tape(tape) || !recorder_open(&recorder, tape)))) {
        return 1;
    }
    int result = movie ? play_movie(rom, rom_size, movie, verify, picture, &recorder) : play_window(&game, &recorder, mute);
    game_host_close(&game);
    if (!recorder_close(&recorder)) {
        fprintf(stderr, "cannot finish %s\n", tape);
        return 1;
    }
    return result;
}
