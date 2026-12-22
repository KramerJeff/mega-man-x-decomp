#define PAUSE_MENU 0x1EC8u
#define PASSWORD_DIGITS 0x1E60u
#define SAVED_PASSWORD 0xFFCBu

static void press_pads(uint8_t *wram, uint32_t *seed) {
    static const uint8_t buttons[] = { 0x01u, 0x02u, 0x04u, 0x08u, 0x10u, 0x20u, 0x40u, 0x80u };
    uint16_t held = wram[WRAM_PAD1_HELD] | (uint16_t)(wram[WRAM_PAD1_HELD + 1u] << 8);
    uint16_t next = sweep_chance(seed, 3u) ? held : 0u;
    if (sweep_chance(seed, 2u)) {
        next |= (uint16_t)(buttons[sweep_next(seed) % 8u] << (sweep_chance(seed, 4u) ? 0u : 8u));
    }
    uint16_t pressed = (uint16_t)((next ^ held) & next);
    wram[WRAM_PAD1_PREV] = (uint8_t)held;
    wram[WRAM_PAD1_PREV + 1u] = (uint8_t)(held >> 8);
    wram[WRAM_PAD1_HELD] = (uint8_t)next;
    wram[WRAM_PAD1_HELD + 1u] = (uint8_t)(next >> 8);
    wram[WRAM_PAD1_PRESSED] = (uint8_t)pressed;
    wram[WRAM_PAD1_PRESSED + 1u] = (uint8_t)(pressed >> 8);
}

static void menu_world(uint8_t *wram, uint32_t *seed) {
    loading_world(wram, seed);
    press_pads(wram, seed);
    wram[0x0040u] = sweep_chance(seed, 2u) ? 0x03u : 0x00u;
    wram[0x0050u] = sweep_chance(seed, 2u) ? 0x03u : 0x00u;
}

static void password_world(uint8_t *wram, uint32_t *seed) {
    menu_world(wram, seed);
    if (wram[0xFF84u] == 0x02u && sweep_chance(seed, 3u)) {
        wram[0xFF85u] = 0x01u;
    }
    if (sweep_chance(seed, 60u)) {
        memcpy(&wram[PASSWORD_DIGITS], &wram[SAVED_PASSWORD], 12u);
    }
}

static void random_progress(MmxState *in, uint32_t *seed) {
    for (uint32_t i = 0; i < 18u; i++) {
        in->wram[WRAM_WEAPON_ENERGY + i] = (uint8_t)(sweep_next(seed) & (sweep_chance(seed, 2u) ? 0x5Fu : 0x1Fu));
    }
    for (uint32_t i = 0; i < 4u; i++) {
        in->wram[WRAM_SUB_TANKS + i] = (uint8_t)(sweep_chance(seed, 3u) ? 0u : 0x80u | (sweep_chance(seed, 4u) ? 0u : sweep_next(seed) & 0x0Fu));
    }
    in->wram[WRAM_UPGRADE_FLAGS] = (uint8_t)sweep_next(seed);
    in->wram[WRAM_HEART_TANK_FLAGS] = (uint8_t)sweep_next(seed);
    in->wram[WRAM_LIVES] = (uint8_t)(sweep_next(seed) % 10u);
    in->wram[WRAM_PLAYER_WEAPON] = (uint8_t)((sweep_next(seed) % 9u) * 2u);
    in->wram[WRAM_LEVEL_ID] = (uint8_t)(sweep_next(seed) % 13u);
    in->wram[WRAM_MAX_HEALTH] = (uint8_t)(0x10u + (sweep_next(seed) % 9u) * 2u);
    in->wram[WRAM_PLAYER_HEALTH] = (uint8_t)((sweep_chance(seed, 8u) ? 0x80u : 0u) |
        (sweep_chance(seed, 6u) ? in->wram[WRAM_MAX_HEALTH] : 1u + sweep_next(seed) % in->wram[WRAM_MAX_HEALTH]));
}

static bool test_pause_menu(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const EnemyRun scene = { .type = 0x01u, .dp = 0x0E68u };
    static MmxState in;
    static TaskRun run;
    char name[64];
    uint32_t seed = 0x9A05E001u;
    bool ok = true;
    video_noise = true;
    for (uint32_t i = 0; ok && i < 3000u; i++) {
        uint8_t state = i % 10u == 0u ? 0u : i % 10u == 1u ? 6u : i % 10u == 2u ? 2u : 4u;
        run_setup(&in, rom, rom_size, &scene, &seed);
        randomize_camera(&in, &seed);
        random_progress(&in, &seed);
        in.dp = 0x0000u;
        in.db = sweep_chance(&seed, 2u) ? 0x06u : 0x86u;
        in.m8 = sweep_chance(&seed, 2u);
        in.x8 = sweep_chance(&seed, 2u);
        in.wram[WRAM_CURRENT_TASK] = 0x00u;
        noise_words(in.wram, 0x00B4u, 0x00D1u, &seed);
        noise_words(in.wram, WRAM_HDMA_CHANNEL_TABLE, 0x0AD2u, &seed);
        noise_words(in.wram, PAUSE_MENU + 4u, PAUSE_MENU + 0x24u, &seed);
        noise_words(in.wram, 0x1B600u, 0x1C100u, &seed);
        menu_world(in.wram, &seed);
        uint32_t row = sweep_next(&seed) % 14u;
        in.wram[PAUSE_MENU + 1u] = state;
        in.wram[PAUSE_MENU + 2u] = (uint8_t)(sweep_chance(&seed, 4u) ? 0x02u : 0x00u);
        in.wram[PAUSE_MENU + 0x0Au] = (uint8_t)row;
        if (in.wram[PAUSE_MENU + 2u] != 0u) {
            in.wram[PAUSE_MENU + 0x0Au] = (uint8_t)(0x0Au + row % 4u);
            in.wram[WRAM_SUB_TANKS + row % 4u] = (uint8_t)(0x81u + sweep_next(&seed) % 3u);
            in.wram[PAUSE_MENU + 0x10u] = (uint8_t)(1u + sweep_next(&seed) % 2u);
            in.wram[PAUSE_MENU + 0x11u] = (uint8_t)(1u + sweep_next(&seed) % 2u);
        }
        in.wram[PAUSE_MENU + 0x21u] = (uint8_t)sweep_chance(&seed, 2u);
        in.wram[WRAM_PLAYER_PAD_DATA + 5u] = (uint8_t)(1u << (sweep_next(&seed) % 8u));
        for (uint32_t part = 0x1928u; part < 0x19A8u; part += 0x20u) {
            in.wram[part + OBJ_STATE] = (uint8_t)(state == 0u || sweep_chance(&seed, 2u));
        }
        for (uint32_t item = 0x1628u; item < 0x1928u; item += 0x30u) {
            in.wram[item] = (uint8_t)sweep_chance(&seed, 2u);
            in.wram[item + OBJ_TYPE] = (uint8_t)(sweep_next(&seed) % 6u);
            in.wram[item + 0x28u] = (uint8_t)sweep_next(&seed);
        }
        snprintf(name, sizeof(name), "pause_menu_frame %u state %u row %u", (unsigned)i, (unsigned)state, (unsigned)row);
        ok = verify_task(snes, name, 0x00C424u, false, &in, pause_menu_frame, menu_world, seed, REG_DP | REG_DB, &run) &&
            (i % 50u != 0u || verify_engine(snes, "pause_menu_state_reset", 0x00C41Bu, false, &in, pause_menu_state_reset, REG_DP | REG_DB));
    }
    video_noise = false;
    return ok;
}

static bool test_menu_screens(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const RoutineEntry screens[] = {
        { "option_mode_screen", 0x00EA07u, option_mode_screen },
        { "password_entry_screen", 0x00EE85u, password_entry_screen },
        { "password_display_screen", 0x00EFBEu, password_display_screen },
    };
    static MmxState in;
    static TaskRun run;
    char name[64];
    uint32_t seed = 0x0B710001u;
    unsigned longest = 0u;
    bool ok = true;
    video_noise = true;
    for (uint32_t i = 0; ok && i < 60u; i++) {
        task_state(&in, rom, rom_size, 0x00u, &seed);
        noise_words(in.wram, 0x0BA8u, 0x1F00u, &seed);
        random_progress(&in, &seed);
        in.wram[WRAM_INTRO_STAGE_DONE] = 0x10u;
        in.dp = 0x1E48u;
        password_encode(&in);
        in.dp = 0x0000u;
        memset(&in.wram[0x1E48u], 0, 0x18u);
        for (uint32_t button = 0; button < 6u; button++) {
            in.wram[WRAM_BUTTON_CONFIG + button] = (uint8_t)(0x80u >> ((button + i) % 8u));
        }
        if (sweep_chance(&seed, 3u)) {
            in.wram[WRAM_BUTTON_CONFIG + sweep_next(&seed) % 6u] = 0x00u;
        }
        in.wram[0xFFCAu] = sweep_chance(&seed, 2u) ? 0xF7u : 0xF8u;
        in.m8 = true;
        in.x8 = true;
        snprintf(name, sizeof(name), "%s %u", screens[i % 3u].name, (unsigned)i);
        ok = verify_task(snes, name, screens[i % 3u].addr, false, &in, screens[i % 3u].fn, password_world, seed, REG_DP | REG_DB, &run);
        longest = run.pauses > longest ? run.pauses : longest;
    }
    video_noise = false;
    if (ok && longest < 100u) {
        fprintf(stderr, "FAIL menu screens: longest visit was only %u pauses\n", longest);
        ok = false;
    }
    return ok;
}
