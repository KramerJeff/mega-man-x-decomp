#include "mmx_scene.h"

#define SECRET_FLAGS_BYTE 0x1F7Cu

static const uint8_t checkpoint_counts[] = { 4u, 3u, 3u, 3u, 3u, 3u, 3u, 3u, 3u, 5u, 4u, 6u, 1u };

static void game_pads(uint8_t *wram, uint32_t *seed, uint32_t start_chance) {
    uint8_t before[2] = { wram[WRAM_PAD1_HELD], wram[WRAM_PAD1_HELD_HI] };
    if (sweep_chance(seed, 6u)) {
        wram[WRAM_PAD1_HELD] = (uint8_t)(sweep_next(seed) & sweep_next(seed) & 0xF0u);
        uint8_t held = (uint8_t)(sweep_next(seed) & (sweep_chance(seed, 2u) ? 0xC1u : 0xCFu));
        held = (held & 0x03u) == 0x03u ? (uint8_t)(held & ~0x02u) : held;
        held = (held & 0x0Cu) == 0x0Cu ? (uint8_t)(held & ~0x08u) : held;
        wram[WRAM_PAD1_HELD_HI] = held;
    }
    wram[WRAM_PAD1_HELD_HI] = (uint8_t)((wram[WRAM_PAD1_HELD_HI] & 0xEFu) | (sweep_chance(seed, start_chance) ? 0x10u : 0u));
    wram[WRAM_PAD1_PRESSED] = (uint8_t)(wram[WRAM_PAD1_HELD] & ~before[0]);
    wram[WRAM_PAD1_PRESSED_HI] = (uint8_t)(wram[WRAM_PAD1_HELD_HI] & ~before[1]);
}

static void game_world(uint8_t *wram, uint32_t *seed) {
    uint8_t pads[4] = { wram[WRAM_PAD1_HELD], wram[WRAM_PAD1_HELD_HI], wram[WRAM_PAD1_PRESSED], wram[WRAM_PAD1_PRESSED_HI] };
    uint8_t player_pads[2] = { wram[WRAM_PLAYER_PAD_DATA], wram[WRAM_PLAYER_PAD_DATA + 1u] };
    scene_world(wram, seed);
    wram[WRAM_PAD1_HELD] = pads[0];
    wram[WRAM_PAD1_HELD_HI] = pads[1];
    wram[WRAM_PAD1_PRESSED] = pads[2];
    wram[WRAM_PAD1_PRESSED_HI] = pads[3];
    wram[WRAM_PLAYER_PAD_DATA] = player_pads[0];
    wram[WRAM_PLAYER_PAD_DATA + 1u] = player_pads[1];
    wram[WRAM_FRAME_COUNTER_LOADING]++;
    wram[0x0070u] = 0x00u;
    wram[0x00A5u] = 0x00u;
    wram[0x00A6u] = 0x00u;
}

static void title_world(uint8_t *wram, uint32_t *seed) {
    game_world(wram, seed);
    game_pads(wram, seed, 1500u);
    if (wram[WRAM_GAME_MODE] == 0x02u && wram[WRAM_GAME_SUBMODE] == 0x02u && sweep_chance(seed, 40u)) {
        wram[WRAM_PAD1_HELD_HI] |= 0x10u;
        wram[WRAM_PAD1_PRESSED_HI] |= 0x10u;
    }
}

static void title_menu_world(uint8_t *wram, uint32_t *seed) {
    game_world(wram, seed);
    game_pads(wram, seed, 25u);
    if (wram[WRAM_GAME_MODE] == 0x02u) {
        if (sweep_chance(seed, 60u)) {
            wram[0x003Bu] = 0x02u;
        }
        wram[0x0070u] = sweep_chance(seed, 3u) ? 0x03u : 0x00u;
    }
}

static void demo_world(uint8_t *wram, uint32_t *seed) {
    game_world(wram, seed);
    for (uint32_t pad = WRAM_PAD1_HELD; pad < WRAM_PAD1_HELD + 6u; pad++) {
        wram[pad] = 0u;
    }
    wram[WRAM_PAD1_HELD] = wram[WRAM_GAME_SUBMODE] == 0x02u ? 0x40u : 0x00u;
    if (wram[WRAM_GAME_SUBMODE] == 0x04u) {
        for (uint32_t i = 0; i < 8u; i++) {
            wram[0x10000u + sweep_next(seed) % 0x800u] = (uint8_t)sweep_next(seed);
        }
        if (wram[WRAM_GAME_MODE_STEP] == 0x16u && wram[0x00D8u] != 0u) {
            wram[0x00D8u] = 0x00u;
        }
        return;
    }
    if (wram[WRAM_GAME_SUBMODE] != 0x06u || wram[0x003Bu] == 0x00u) {
        return;
    }
    wram[WRAM_TASK_STATE + 0x30u] = sweep_chance(seed, 2u) ? 0x03u : 0x00u;
    wram[WRAM_TASK_STATE + 0x40u] = sweep_chance(seed, 2u) ? 0x03u : 0x00u;
    wram[WRAM_TASK_STATE + 0x50u] = sweep_chance(seed, 2u) ? 0x03u : 0x00u;
    if (sweep_chance(seed, 700u)) {
        wram[WRAM_PLAYER_HEALTH] = 0u;
    }
    if (sweep_chance(seed, 900u)) {
        wram[WRAM_STAGE_EXIT] = 0x80u;
    }
    if (sweep_chance(seed, 900u)) {
        wram[WRAM_DEMO_STATE] = 0x04u;
    }
    if (sweep_chance(seed, 300u)) {
        wram[WRAM_PAUSE_REQUEST] = sweep_chance(seed, 4u) ? 0x01u : 0x80u;
    }
    if (sweep_chance(seed, 300u)) {
        wram[WRAM_PLAYER_PAD_DATA + 5u] |= 0x10u;
    }
    if (wram[0x003Bu] == 0x04u && sweep_chance(seed, 60u)) {
        wram[0x1F0Bu] = 0x01u;
    }
}

static void quiet_title_world(uint8_t *wram, uint32_t *seed) {
    game_world(wram, seed);
    for (uint32_t pad = WRAM_PAD1_HELD; pad < WRAM_PAD1_HELD + 6u; pad++) {
        wram[pad] = 0u;
    }
}

static void stage_world(uint8_t *wram, uint32_t *seed) {
    game_world(wram, seed);
    game_pads(wram, seed, 300u);
    if (sweep_chance(seed, 900u)) {
        wram[WRAM_PLAYER_HEALTH] = 0u;
    }
    if (wram[WRAM_PLAY_STEP] == 0x06u && sweep_chance(seed, 60u)) {
        wram[0x1F0Bu] = 0x01u;
    }
    if (sweep_chance(seed, 1200u)) {
        wram[WRAM_STAGE_EXIT] = sweep_chance(seed, 2u) ? 0x80u : 0x01u;
    }
    if (wram[WRAM_STAGE_EXIT] != 0u && sweep_chance(seed, 60u)) {
        wram[WRAM_STAGE_EXIT] = 0x80u;
    }
    if (sweep_chance(seed, 200u)) {
        wram[0x1F30u] = 0x01u;
    }
    if (sweep_chance(seed, 6000u)) {
        wram[WRAM_PAUSE_REQUEST] = 0x81u;
    }
    if (sweep_chance(seed, 6000u)) {
        wram[WRAM_ENDING_FLAG] = 0x80u;
    }
    if (wram[WRAM_PLAY_SUBSTATE] == 0x04u && wram[WRAM_PLAY_STEP] == 0u && wram[WRAM_PLAY_SUBSTEP] == 0u) {
        wram[WRAM_CHECKPOINT] = (uint8_t)(sweep_next(seed) % checkpoint_counts[wram[WRAM_LEVEL_ID]]);
    }
}

typedef struct {
    RoutineEntry routine;
    TaskWorld world;
    uint32_t seed;
    uint32_t runs;
    unsigned pauses;
    void (*prepare)(MmxState *in, uint32_t i, uint32_t *seed);
} GameRun;

static bool run_game(Snes *snes, const uint8_t *rom, size_t rom_size, const GameRun *game) {
    static MmxState in;
    static TaskRun run;
    char name[64];
    uint32_t seed = game->seed;
    bool ok = true;
    video_noise = true;
    for (uint32_t i = 0; ok && i < game->runs; i++) {
        task_state(&in, rom, rom_size, 0x00u, &seed);
        random_progress(&in, &seed);
        mmx_wram_w16(&in, WRAM_PRNG, (uint16_t)(sweep_next(&seed) | 1u));
        for (uint16_t button = 0u; button < 0x17u; button++) {
            in.wram[WRAM_BUTTON_CONFIG + button] = mmx_rom_r8(&in, 0x86u, (uint16_t)(0xEE20u + button));
        }
        in.dp = 0x0000u;
        in.m8 = true;
        in.x8 = true;
        game->prepare(&in, i, &seed);
        snprintf(name, sizeof(name), "%s %u", game->routine.name, (unsigned)i);
        pause_limit = game->pauses;
        ok = verify_task(snes, name, game->routine.addr, false, &in, game->routine.fn, game->world, seed, REG_DP | REG_DB, &run);
        pause_limit = 0u;
        seed += 0x9E3779B9u;
    }
    video_noise = false;
    return ok;
}

static void prepare_title(MmxState *in, uint32_t i, uint32_t *seed) {
    (void)seed;
    in->wram[WRAM_DEMO_INDEX] = (uint8_t)(i & 1u);
}

static void prepare_attract(MmxState *in, uint32_t i, uint32_t *seed) {
    (void)seed;
    in->wram[WRAM_DEMO_INDEX] = (uint8_t)(i & 1u);
    in->wram[0x1F82u] = (uint8_t)((i >> 1) & 1u);
}

static void prepare_intro(MmxState *in, uint32_t i, uint32_t *seed) {
    in->wram[WRAM_LEVEL_ID] = (uint8_t)(i % 11u);
    in->wram[WRAM_PLAY_STATE] = 0x02u;
    in->wram[WRAM_PLAY_SUBSTATE] = 0x02u;
    if (!sweep_chance(seed, 4u)) {
        memset(&in->wram[WRAM_WEAPON_ENERGY], 0, 18u);
    }
}

static void own_all_weapons(MmxState *in) {
    for (uint32_t weapon = 0u; weapon < 8u; weapon++) {
        in->wram[WRAM_WEAPON_ENERGY + 1u + weapon * 2u] = 0x5Cu;
    }
}

static void prepare_stage(MmxState *in, uint32_t i, uint32_t *seed) {
    in->wram[WRAM_LEVEL_ID] = (uint8_t)(i % 13u);
    in->wram[WRAM_PLAY_STATE] = 0x02u;
    in->wram[WRAM_PLAY_SUBSTATE] = 0x02u;
    in->wram[WRAM_PLAY_STEP] = 0x16u;
    in->wram[WRAM_LIVES] = (uint8_t)(sweep_next(seed) % 2u);
    in->wram[WRAM_INTRO_STAGE_DONE] = i % 13u != 0u;
    in->wram[WRAM_COPY_CHECK_DAMAGE_COUNT] = sweep_chance(seed, 8u) ? 0x80u : 0u;
    in->wram[WRAM_BOSS_INTRO_SKIPPED] = i % 13u == 0u || i % 13u >= 9u ? 0x16u : 0x00u;
    if (i % 13u >= 9u) {
        own_all_weapons(in);
        in->wram[WRAM_SIGMA_PROGRESS] = (uint8_t)(i % 13u - 9u);
        in->wram[SECRET_FLAGS_BYTE] = 0x40u;
    }
}

static void prepare_clear(MmxState *in, uint32_t i, uint32_t *seed) {
    prepare_stage(in, 1u + i % 8u, seed);
    in->wram[WRAM_PLAY_SUBSTATE] = 0x04u;
    in->wram[WRAM_PLAY_STEP] = 0x0Au;
    if (i % 4u != 0u) {
        own_all_weapons(in);
    }
    in->wram[WRAM_SIGMA_PROGRESS] = i % 4u == 1u ? 0x04u : 0x00u;
    in->wram[SECRET_FLAGS_BYTE] = i % 4u == 2u ? 0x40u : 0x00u;
    in->wram[WRAM_BOSS_INTRO_SKIPPED] = i % 4u == 3u ? 0x16u : 0x00u;
}

static void prepare_return_to_title(MmxState *in, uint32_t i, uint32_t *seed) {
    prepare_stage(in, 1u + i, seed);
    in->wram[WRAM_PLAY_SUBSTATE] = 0x04u;
    in->wram[WRAM_PLAY_STEP] = 0x0Au;
    in->wram[WRAM_PLAY_SUBSTEP] = 0x08u;
    in->wram[0x00D7u] = 0x05u;
}

static void prepare_new_game(MmxState *in, uint32_t i, uint32_t *seed) {
    (void)i;
    (void)seed;
    in->wram[WRAM_PLAY_STATE] = 0x02u;
}

static bool test_title_loop(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const GameRun title = { { "main_task_loop", 0x008C4Eu, main_task_loop }, title_world, 0x71717E01u, 8u, 2500u, prepare_title };
    static const GameRun menu = { { "title_menu", 0x008C4Eu, main_task_loop }, title_menu_world, 0x71717E07u, 30u, 300u, prepare_title };
    return run_game(snes, rom, rom_size, &title) && run_game(snes, rom, rom_size, &menu);
}

static bool test_demos(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const GameRun attract = { { "game_mode_attract", 0x008C4Eu, main_task_loop }, demo_world, 0x71717E02u, 8u, 3500u, prepare_attract };
    return run_game(snes, rom, rom_size, &attract);
}

static bool test_boss_intros(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const GameRun intro = { { "play_loop_intro", 0x0094D9u, play_loop }, quiet_title_world, 0x71717E03u, 22u, 900u, prepare_intro };
    static const GameRun new_game = { { "play_loop_start", 0x0094D1u, play_loop_start }, stage_world, 0x71717E04u, 4u, 900u, prepare_new_game };
    return run_game(snes, rom, rom_size, &intro) && run_game(snes, rom, rom_size, &new_game);
}

static bool test_stage_play(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const GameRun stage = { { "play_loop_stage", 0x0094D9u, play_loop }, stage_world, 0x71717E05u, 26u, 1200u, prepare_stage };
    return run_game(snes, rom, rom_size, &stage);
}

static bool test_stage_clear(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const GameRun clear = { { "play_loop_clear", 0x0094D9u, play_loop }, stage_world, 0x71717E06u, 16u, 1500u, prepare_clear };
    static const GameRun title = { { "stage_clear_return_to_title", 0x0094D9u, play_loop }, stage_world, 0x71717E08u, 2u, 100u, prepare_return_to_title };
    return run_game(snes, rom, rom_size, &clear) && run_game(snes, rom, rom_size, &title);
}

static void boot_world(uint8_t *wram, uint32_t *seed) {
    game_world(wram, seed);
    wram[WRAM_PAD1_HELD] = sweep_chance(seed, 400u) ? 0x80u : 0x00u;
    wram[WRAM_PAD1_HELD_HI] = sweep_chance(seed, 400u) ? 0x10u : 0x0Fu;
}

static void prepare_boot(MmxState *in, uint32_t i, uint32_t *seed) {
    (void)seed;
    in->wram[WRAM_LEVEL_ID] = 0x00u;
    in->wram[WRAM_SOUND_DRIVER_LOADED] = 0x01u;
    for (uint16_t at = 0u; i % 2u == 0u && at < 0x20u; at++) {
        in->wram[0xFFA0u + at] = mmx_rom_r8(in, 0x80u, (uint16_t)(0xFFC0u + at));
    }
}

static void prepare_first_boot(MmxState *in, uint32_t i, uint32_t *seed) {
    (void)i;
    (void)seed;
    in->wram[WRAM_LEVEL_ID] = 0x00u;
}

static bool test_pal_stage_clear(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static MmxState in;
    uint32_t seed = 0x71717E0Cu;
    task_state(&in, rom, rom_size, 0x00u, &seed);
    in.wram[WRAM_STAGE_EXIT] = 0x80u;
    in.dp = 0x0000u;
    in.m8 = true;
    in.x8 = true;
    in.sp = 0x02FFu;
    return verify_restart(snes, "stage_clear_wait_pal", 0x809B70u, &in, stage_clear_wait);
}

static bool test_boot(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const GameRun boot = { { "boot_task", 0x00852Cu, boot_task }, boot_world, 0x71717E09u, 40u, 700u, prepare_boot };
    static const GameRun first = { { "boot_task_upload", 0x00852Cu, boot_task }, boot_world, 0x71717E0Au, 1u, 700u, prepare_first_boot };
    static const GameRun pal = { { "boot_task_pal", 0x00852Cu, boot_task }, boot_world, 0x71717E0Bu, 1u, 400u, prepare_boot };
    const SoundChip *chip = rom_chip;
    bool ok = run_game(snes, rom, rom_size, &boot);
    rom_chip = NULL;
    ok = ok && run_game(snes, rom, rom_size, &first);
    rom_chip = chip;
    snes->palTiming = true;
    video->palTiming = true;
    ok = ok && run_game(snes, rom, rom_size, &pal) && test_pal_stage_clear(snes, rom, rom_size);
    snes->palTiming = false;
    video->palTiming = false;
    return ok;
}
