static bool verify_engine(Snes *snes, const char *name, uint32_t addr, bool is_long, const MmxState *in, void (*fn)(MmxState *), unsigned reg_mask) {
    static MmxState expected;
    static MmxState actual;
    if (!run_rom_routine(snes, in, addr, is_long, &expected)) {
        fprintf(stderr, "FAIL %s: no return\n", name);
        return false;
    }
    actual = *in;
    fn(&actual);
    expected.wram[0x0Fu] = actual.wram[0x0Fu];
    return compare_states(name, &expected, &actual, reg_mask, in->sp);
}

static bool compare_sound_ram(const char *name, const Apu *expected, const Apu *actual) {
    for (uint32_t i = 0x02C0u; i < 0x10000u; i++) {
        if (expected->ram[i] != actual->ram[i]) {
            fprintf(stderr, "FAIL %s: sound RAM[$%04X] expected=$%02X actual=$%02X\n",
                    name, (unsigned)i, (unsigned)expected->ram[i], (unsigned)actual->ram[i]);
            return false;
        }
    }
    return true;
}

static bool verify_upload(Snes *snes, Snes *host, const SoundChip *chip, const char *name, uint32_t addr, const MmxState *start, void (*fn)(MmxState *)) {
    static MmxState in;
    MmxApu port = { host->apu, real_apu_read, real_apu_write };
    in = *start;
    in.apu = &port;
    rom_chip = chip;
    if (chip) {
        load_chip(host->apu, chip);
    } else {
        apu_reset(host->apu);
    }
    bool ok = verify_engine(snes, name, addr, addr == 0x0087A2u, &in, fn, REG_ALL);
    rom_chip = &booted_chip;
    return ok && compare_sound_ram(name, snes->apu, host->apu);
}

static bool test_upload_counter_wrap(Snes *snes, Snes *host, const uint8_t *rom, size_t rom_size) {
    static MmxState in;
    uint8_t *patched = (uint8_t *)malloc(rom_size);
    if (!patched) {
        return false;
    }
    memcpy(patched, rom, rom_size);
    static const uint8_t entry[] = { 0x00u, 0x70u, 0x83u };
    memcpy(&patched[0x48009u], entry, sizeof(entry));
    uint8_t *stream = &patched[0x67000u];
    memset(stream, 0x5Au, 0x110u);
    static const uint8_t first[] = { 0xFDu, 0x00u, 0x00u, 0xC3u };
    static const uint8_t second[] = { 0x02u, 0x00u, 0x00u, 0xC5u, 0x11u, 0x22u, 0x00u, 0x00u, 0xC0u, 0x02u };
    memcpy(stream, first, sizeof(first));
    memcpy(stream + sizeof(first) + 0xFDu, second, sizeof(second));
    uint8_t *saved = snes->cart->rom;
    snes->cart->rom = patched;
    init_state(&in, patched, rom_size);
    in.db = 0x06u;
    in.a = 0x0003u;
    in.y = 0x00F9u;
    bool ok = verify_upload(snes, host, &booted_chip, "apu_upload counter wrap", 0x0086C6u, &in, apu_upload);
    if (host->apu->ram[0xC500] != 0x11u || host->apu->ram[0xC501] != 0x22u) {
        fprintf(stderr, "FAIL apu_upload counter wrap: second block missing\n");
        ok = false;
    }
    snes->cart->rom = saved;
    free(patched);
    return ok;
}

static bool test_sound_upload(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static MmxState in;
    Snes *host = snes_init();
    if (!host || !snes_loadRom(host, rom, (int)rom_size)) {
        return false;
    }
    snes_reset(host, true);
    bool ok = true;
    char name[64];
    uint32_t seed = 0x50AD0001u;

    init_state(&in, rom, rom_size);
    in.db = 0x06u;
    ok = verify_upload(snes, host, NULL, "apu_upload driver", 0x0086C6u, &in, apu_upload) && ok;
    in.a = 0x0040u;
    in.y = 0x12F9u;
    in.x8 = false;
    ok = verify_upload(snes, host, &booted_chip, "apu_upload wide index", 0x0086C6u, &in, apu_upload) && ok;

    for (uint32_t song = 0x10u; song < 0x30u; song++) {
        init_state(&in, rom, rom_size);
        in.db = (song & 1u) ? 0x86u : 0x06u;
        for (uint32_t i = 0; i < 0x20u; i++) {
            in.wram[WRAM_APU_QUEUE + i] = (uint8_t)sweep_next(&seed);
        }
        in.wram[WRAM_APU_QUEUE_WRITE] = 0x06u;
        in.wram[WRAM_APU_QUEUE_READ] = 0x02u;
        in.a = (uint16_t)(0x5A00u | song);
        in.x = 0x0042u;
        in.y = 0x0017u;
        snprintf(name, sizeof(name), "apu_play_song %02X", (unsigned)song);
        ok = verify_upload(snes, host, &booted_chip, name, 0x0087B0u, &in, apu_play_song) && ok;
        in.dp = 0x0E68u;
        in.m8 = (song & 2u) != 0u;
        in.x8 = (song & 4u) != 0u;
        in.c = (song & 8u) != 0u;
        snprintf(name, sizeof(name), "apu_play_song_long %02X", (unsigned)song);
        ok = verify_upload(snes, host, &booted_chip, name, 0x0087A2u, &in, apu_play_song_long) && ok;
    }

    ok = test_upload_counter_wrap(snes, host, rom, rom_size) && ok;

    unsigned restarts = 0;
    for (uint32_t song = 0; song < 0x100u; song++) {
        uint8_t record = rom[0x3006Bu + song];
        if (rom[0x3007Bu + record] != 0u) {
            continue;
        }
        init_state(&in, rom, rom_size);
        in.db = 0x06u;
        in.a = (uint16_t)song;
        in.x = 0x0033u;
        in.wram[WRAM_APU_LOADED_SONG] = 0x33u;
        ok = verify_upload(snes, host, &booted_chip, "apu_play_song restart", 0x0087B0u, &in, apu_play_song) && ok;
        in.wram[WRAM_APU_LOADED_SONG] = 0x10u;
        ok = verify_upload(snes, host, &booted_chip, "apu_play_song other loaded", 0x0087B0u, &in, apu_play_song) && ok;
        restarts++;
    }
    if (restarts == 0u) {
        fprintf(stderr, "FAIL apu_play_song: no zero record found\n");
        ok = false;
    }

    static const uint8_t commands[] = { 0x01u, 0x88u, 0xEFu, 0xF0u, 0xF6u, 0xFDu, 0xFEu, 0xFFu };
    for (uint32_t i = 0; i < 4u * sizeof(commands); i++) {
        static MmxState expected;
        MmxApu port = { host->apu, real_apu_read, real_apu_write };
        init_state(&in, rom, rom_size);
        in.db = 0x06u;
        in.apu = &port;
        in.wram[WRAM_APU_QUEUE_READ] = (uint8_t)((i * 6u) & 0x1Eu);
        in.wram[WRAM_APU_QUEUE_WRITE] = (uint8_t)(i % 9u == 0u ? in.wram[WRAM_APU_QUEUE_READ] : (in.wram[WRAM_APU_QUEUE_READ] + 2u) & 0x1Eu);
        in.wram[WRAM_APU_QUEUE + in.wram[WRAM_APU_QUEUE_READ]] = commands[i % sizeof(commands)];
        in.wram[WRAM_APU_QUEUE + 1u + in.wram[WRAM_APU_QUEUE_READ]] = (uint8_t)sweep_next(&seed);
        in.wram[WRAM_APU_HANDSHAKE] = i % 7u == 0u ? 0x05u : 0x01u;
        in.a = 0x5A77u;
        in.y = 0x0044u;
        if (!run_rom_routine(snes, &in, 0x008822u, false, &expected)) {
            return false;
        }
        load_chip(host->apu, &booted_chip);
        MmxState *actual = &in;
        uint16_t sp = in.sp;
        apu_send_queued_command(actual);
        ok = compare_states("apu_send_queued_command", &expected, actual, REG_ALL, sp) && ok;
        if (memcmp(snes->apu->inPorts, host->apu->inPorts, 4u) != 0) {
            fprintf(stderr, "FAIL apu_send_queued_command: ports differ for command $%02X\n", (unsigned)commands[i % sizeof(commands)]);
            ok = false;
        }
    }
    snes_free(host);
    return ok;
}

static void randomize_camera(MmxState *in, uint32_t *seed) {
    static const uint8_t bg2_states[] = { 0x00u, 0x02u, 0x04u, 0x06u, 0x08u, 0x0Au, 0x0Cu, 0x0Eu, 0x10u };
    static const uint8_t shown_states[] = { 0x02u, 0x04u, 0x0Eu, 0x10u };
    uint16_t x = (uint16_t)(0x0100u + sweep_next(seed) % 0x0600u);
    uint16_t y = (uint16_t)(0x0080u + sweep_next(seed) % 0x0300u);
    mmx_wram_w8(in, 0x1E48u, (uint8_t)(sweep_next(seed) & 1u));
    mmx_wram_w8(in, 0x1E49u, (uint8_t)((sweep_next(seed) % 3u) * 2u));
    mmx_wram_w16(in, 0x1E4Du, x);
    mmx_wram_w16(in, 0x1E50u, y);
    mmx_wram_w16(in, 0x1E52u, 0x0002u);
    mmx_wram_w16(in, 0x1E54u, 0x0008u);
    for (uint32_t off = 0x1E56u; off < 0x1E60u; off += 2u) {
        mmx_wram_w16(in, off, (uint16_t)(sweep_next(seed) % 0x0800u));
    }
    for (uint32_t off = 0x1E60u; off < 0x1E70u; off += 2u) {
        mmx_wram_w16(in, off, (uint16_t)(sweep_next(seed) % 0x0800u));
    }
    mmx_wram_w16(in, WRAM_CAMERA_PREV_X, (uint16_t)(x + sweep_next(seed) % 0x20u - 0x10u));
    mmx_wram_w16(in, WRAM_CAMERA_PREV_Y, (uint16_t)(y + sweep_next(seed) % 0x20u - 0x10u));
    mmx_wram_w16(in, 0x1E70u, 0x0068u);
    mmx_wram_w16(in, 0x1E72u, 0x0078u);
    mmx_wram_w16(in, 0x1E74u, 0x0070u);
    mmx_wram_w16(in, 0x1E76u, 0x0080u);
    if (sweep_chance(seed, 2u)) {
        uint16_t px = (uint16_t)(x + 0x30u + sweep_next(seed) % 0xA0u);
        uint16_t py = (uint16_t)(y + 0x30u + sweep_next(seed) % 0x80u);
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, px);
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, py);
        mmx_wram_w16(in, 0x0BCAu, (uint16_t)(px + sweep_next(seed) % 0x11u - 0x08u));
        mmx_wram_w16(in, 0x0BCCu, (uint16_t)(py + sweep_next(seed) % 0x11u - 0x08u));
        for (uint32_t off = 0x1E56u; off < 0x1E70u; off += 2u) {
            uint16_t near_by = (off == 0x1E5Au || off == 0x1E5Cu || off == 0x1E68u || off == 0x1E6Eu) ? y : x;
            if (off != 0x1E62u && off != 0x1E64u && off != 0x1E66u && off != 0x1E6Au && off != 0x1E6Cu) {
                mmx_wram_w16(in, off, (uint16_t)(near_by + sweep_next(seed) % 0x19u - 0x0Cu));
            }
        }
    }
    mmx_wram_w8(in, WRAM_CAMERA_SHAKE_FLAGS, (uint8_t)(sweep_next(seed) & 3u));
    for (uint32_t off = WRAM_CAMERA_SHAKE_X_TIME; off < 0x1E86u; off++) {
        mmx_wram_w8(in, off, (uint8_t)(1u + sweep_next(seed) % 3u));
    }
    mmx_wram_w8(in, WRAM_CAMERA_SHAKE_X_SIGN, (uint8_t)(sweep_next(seed) & 0x80u));
    mmx_wram_w8(in, WRAM_CAMERA_SHAKE_Y_SIGN, (uint8_t)(sweep_next(seed) & 0x80u));

    mmx_wram_w16(in, WRAM_STAGE_LAYER1_BLOCKS_PTR, 0x8000u);
    mmx_wram_w8(in, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u, 0x95u);
    mmx_wram_w16(in, WRAM_STAGE_LAYER2_BLOCKS_PTR, 0x9000u);
    mmx_wram_w8(in, WRAM_STAGE_LAYER2_BLOCKS_PTR + 2u, 0x98u);
    for (uint32_t block = 0; block < 0x400u; block += 2u) {
        mmx_wram_w16(in, 0x2000u + block, (uint16_t)(sweep_next(seed) % 0x200u));
        mmx_wram_w16(in, 0xA600u + block, (uint16_t)(sweep_next(seed) % 0x200u));
    }

    uint8_t state = bg2_states[sweep_next(seed) % sizeof(bg2_states)];
    uint8_t steps = state == 0x0Au ? 3u : 2u;
    mmx_wram_w8(in, 0x1E88u, (uint8_t)(sweep_next(seed) & 1u));
    mmx_wram_w8(in, WRAM_BG2_CAMERA_STATE, state);
    mmx_wram_w8(in, 0x1E8Au, (uint8_t)((sweep_next(seed) % steps) * 2u));
    mmx_wram_w8(in, 0x1E8Bu, shown_states[sweep_next(seed) % sizeof(shown_states)]);
    mmx_wram_w16(in, WRAM_BG2_CAMERA_X, (uint16_t)(sweep_next(seed) % 0x0800u));
    mmx_wram_w16(in, WRAM_BG2_CAMERA_Y, (uint16_t)(sweep_next(seed) % 0x0400u));
    mmx_wram_w16(in, 0x1E92u, (uint16_t)(sweep_next(seed) % 0x0100u));
    mmx_wram_w16(in, 0x1E94u, (uint16_t)(sweep_next(seed) % 0x0100u));
    mmx_wram_w16(in, 0x1E96u, (uint16_t)(sweep_next(seed) % 0x0400u));
    mmx_wram_w16(in, 0x1E98u, (uint16_t)(sweep_next(seed) % 0x0400u));
    mmx_wram_w8(in, 0x1E9Au, (uint8_t)(sweep_next(seed) & 1u));
    mmx_wram_w16(in, 0x1EA2u, sweep_chance(seed, 3u) ? 0x01F0u : (uint16_t)(sweep_next(seed) % 0x20u * 0x10u));
    mmx_wram_w16(in, 0x1EA4u, sweep_chance(seed, 3u)
        ? (uint16_t)(mmx_wram_r16(in, WRAM_BG2_CAMERA_Y) - 0x10u)
        : (uint16_t)(sweep_next(seed) % 0x11u * 0x10u));
    mmx_wram_w16(in, 0x1EAAu, (uint16_t)(mmx_wram_r16(in, WRAM_BG2_CAMERA_X) + sweep_next(seed) % 0x300u - 0x180u));
    mmx_wram_w16(in, 0x1EACu, (uint16_t)(mmx_wram_r16(in, WRAM_BG2_CAMERA_Y) + sweep_next(seed) % 0x300u - 0x180u));
}

static bool test_ride_armor_update(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const RoutineEntry updates[] = {
        { "ride_armor_update", 0x00D29Du, ride_armor_update },
        { "ride_armor_update_held", 0x00D2ABu, ride_armor_update_held },
    };
    static const EnemyRun scene = { .type = 0x01u, .dp = 0x0E68u };
    static MmxState in;
    uint32_t seed = 0x21DEA201u;
    for (uint32_t i = 0; i < 16u; i++) {
        run_setup(&in, rom, rom_size, &scene, &seed);
        mmx_wram_w8(&in, WRAM_RIDE_ARMOR_EXISTS, (uint8_t)(i % 4u != 0u));
        mmx_wram_w8(&in, 0x0E18u + OBJ_SCREEN_FLAGS, i & 4u ? 0x80u : 0x0Eu);
        mmx_wram_w8(&in, 0x0E18u + OBJ_ANIM, 0x05u);
        mmx_wram_w16(&in, WRAM_RIDE_ARMOR_X_POS, (uint16_t)(i & 8u ? 0x0400u : 0x0180u));
        mmx_wram_w16(&in, WRAM_RIDE_ARMOR_Y_POS, 0x0170u);
        for (uint32_t u = 0; u < 2u; u++) {
            if (!verify_engine(snes, updates[u].name, updates[u].addr, false, &in, updates[u].fn, REG_DP | REG_DB)) {
                return false;
            }
        }
    }
    return true;
}

static bool test_camera_update(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const RoutineEntry updates[] = {
        { "camera_update", 0x00DDDBu, camera_update },
        { "bg2_scroll_update", 0x00DEDBu, bg2_scroll_update },
        { "bg2_scroll_sync_object", 0x00D547u, bg2_scroll_sync_object },
    };
    static const EnemyRun scene = { .type = 0x01u, .dp = 0x0E68u };
    static MmxState in;
    uint32_t seed = 0xCA3E2A01u;
    char name[64];
    for (uint32_t i = 0; i < 1500u; i++) {
        run_setup(&in, rom, rom_size, &scene, &seed);
        randomize_camera(&in, &seed);
        in.dp = 0x0000u;
        if (sweep_chance(&seed, 2u)) {
            mmx_wram_w16(&in, WRAM_BG2_ANCHOR_OBJECT, 0x0E68u);
            mmx_wram_w16(&in, 0x0E68u + 0x12u, (uint16_t)sweep_next(&seed));
            mmx_wram_w16(&in, 0x0E68u + 0x14u, (uint16_t)sweep_next(&seed));
        }
        const RoutineEntry *update = &updates[i % 3u];
        snprintf(name, sizeof(name), "%s case %u", update->name, (unsigned)i);
        if (!verify_engine(snes, name, update->addr, false, &in, update->fn, REG_DP | REG_DB | (i % 3u == 2u ? 0u : REG_FLAGS))) {
            return false;
        }
    }
    return true;
}

typedef struct {
    uint16_t start;
    uint16_t end;
    uint16_t stride;
    uint8_t types;
    uint8_t left_out;
    RoutineEntry updates[4];
} ObjectList;

static const ObjectList object_lists[] = {
    { 0x0C38u, 0x0C98u, 0x20u, 1u, 0xFFu, { { "obj_list_0c38_update", 0x00D2BDu, obj_list_0c38_update } } },
    { 0x0C98u, 0x0E18u, 0x20u, 4u, 0xFFu,
      { { "obj_list_0c98_update", 0x00D43Au, obj_list_0c98_update }, { "obj_list_0c98_update_held", 0x00D457u, obj_list_0c98_update_held } } },
    { 0x0E68u, 0x1228u, 0x40u, 108u, 0xFFu,
      { { "enemy_table_update", 0x00D4EAu, enemy_table_update }, { "enemy_table_update_held", 0x00D507u, enemy_table_update_held } } },
    { 0x1228u, 0x1428u, 0x40u, 30u, 0xFFu,
      { { "player_shot_table_update", 0x00D3DDu, player_shot_table_update }, { "player_shot_table_update_held", 0x00D3FAu, player_shot_table_update_held } } },
    { 0x1428u, 0x1628u, 0x40u, 51u, 0xFFu,
      { { "enemy_shot_table_update", 0x00D48Du, enemy_shot_table_update }, { "enemy_shot_table_update_held", 0x00D4AAu, enemy_shot_table_update_held } } },
    { 0x1628u, 0x1928u, 0x30u, 23u, 0xFFu,
      { { "item_table_update", 0x00D2DEu, item_table_update }, { "item_table_update_held", 0x00D300u, item_table_update_held } } },
    { 0x1928u, 0x1D08u, 0x20u, 70u, 0xFFu,
      { { "obj_list_1928_update", 0x00D345u, obj_list_1928_update }, { "obj_list_1928_update_held", 0x00D36Au, obj_list_1928_update_held } } },
    { 0x1D08u, 0x1E08u, 0x10u, 35u, 0x0Au,
      { { "obj_list_1d08_update", 0x00D39Bu, obj_list_1d08_update }, { "obj_list_1d08_update_held", 0x00D3BCu, obj_list_1d08_update_held } } },
};

static void place_object(MmxState *in, uint32_t *seed, const ObjectList *list, uint16_t slot, uint8_t type) {
    memset(&in->wram[slot], 0, list->stride);
    mmx_wram_w8(in, slot, sweep_chance(seed, 2u) ? 0x01u : 0x81u);
    mmx_wram_w8(in, slot + OBJ_TYPE, type);
    mmx_wram_w16(in, slot + OBJ_X_POS, (uint16_t)(0x0100u + sweep_next(seed) % 0x100u));
    mmx_wram_w16(in, slot + OBJ_Y_POS, (uint16_t)(0x0100u + sweep_next(seed) % 0xE0u));
    mmx_wram_w8(in, slot + OBJ_SCREEN_FLAGS, (uint8_t)(sweep_next(seed) & 0x8Eu));
    if (list->stride > 0x10u) {
        mmx_wram_w8(in, slot + OBJ_ANIM, (uint8_t)(1u + sweep_next(seed) % 0x20u));
    }
}

static bool test_object_types(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const EnemyRun scene = { .type = 0x01u, .dp = 0x0E68u };
    static MmxState in;
    uint32_t seed = 0x0B1EC701u;
    char name[96];
    bool ok = true;
    for (size_t l = 0; l < sizeof(object_lists) / sizeof(object_lists[0]); l++) {
        const ObjectList *list = &object_lists[l];
        for (uint32_t type = 0; type < list->types; type++) {
            if (type == list->left_out) {
                continue;
            }
            for (uint32_t u = 0; u < 4u && list->updates[u].fn; u++) {
                run_setup(&in, rom, rom_size, &scene, &seed);
                memset(&in.wram[0x0E68u], 0, 0x3C0u);
                in.dp = 0x0000u;
                uint32_t slots = (uint32_t)(list->end - list->start) / list->stride;
                for (uint32_t n = 0; n < 2u; n++) {
                    place_object(&in, &seed, list, (uint16_t)(list->start + (sweep_next(&seed) % slots) * list->stride), (uint8_t)type);
                }
                if (u == 1u) {
                    memset(&in.wram[WRAM_OBJ_HOLD_PLAYER_SHOTS], 0x01, 6u);
                }
                snprintf(name, sizeof(name), "%s type %02X", list->updates[u].name, (unsigned)type);
                ok = verify_engine(snes, name, list->updates[u].addr, false, &in, list->updates[u].fn, REG_DP | REG_DB) && ok;
            }
        }
    }
    return ok;
}

static bool test_objects_update_all(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const EnemyRun scene = { .type = 0x01u, .dp = 0x0E68u };
    static const uint8_t enemies[] = { 0x01u, 0x04u, 0x06u, 0x0Bu, 0x0Eu, 0x16u, 0x18u, 0x27u, 0x2Du, 0x34u, 0x36u, 0x44u };
    static MmxState in;
    static MmxState next;
    uint32_t seed = 0xA11F2A3Eu;
    char name[64];
    for (uint32_t play = 0; play < 60u; play++) {
        run_setup(&in, rom, rom_size, &scene, &seed);
        randomize_camera(&in, &seed);
        in.dp = 0x0000u;
        mmx_wram_w8(&in, 0x0BA8u + OBJ_ACTIVE, 0x01u);
        mmx_wram_w8(&in, WRAM_RIDE_ARMOR_EXISTS, (uint8_t)(play % 4u == 0u));
        mmx_wram_w16(&in, 0x0E18u + OBJ_X_POS, 0x0180u);
        mmx_wram_w16(&in, 0x0E18u + OBJ_Y_POS, 0x0170u);
        for (uint32_t n = 0; n < 3u; n++) {
            place_object(&in, &seed, &object_lists[2], (uint16_t)(0x0E68u + n * 0x40u), enemies[sweep_next(&seed) % sizeof(enemies)]);
        }
        place_object(&in, &seed, &object_lists[5], 0x1628u, 0x01u);
        place_object(&in, &seed, &object_lists[6], 0x1928u, 0x02u);
        for (uint32_t frame = 0; frame < 12u; frame++) {
            for (uint32_t hold = WRAM_OBJ_HOLD_PLAYER_SHOTS; hold <= WRAM_OBJ_SKIP_PLAYER; hold++) {
                mmx_wram_w8(&in, hold, (uint8_t)sweep_chance(&seed, 6u));
            }
            snprintf(name, sizeof(name), "objects_update_all play %u frame %u", (unsigned)play, (unsigned)frame);
            if (!verify_engine(snes, name, 0x00D1EDu, false, &in, objects_update_all, REG_DP | REG_DB | REG_FLAGS)) {
                return false;
            }
            next = in;
            objects_update_all(&next);
            in = next;
            in.dp = 0x0000u;
        }
    }
    return true;
}

static void set_password_progress(MmxState *in, uint32_t *seed) {
    in->wram[WRAM_UPGRADE_FLAGS] = (uint8_t)sweep_next(seed);
    in->wram[WRAM_HEART_TANK_FLAGS] = (uint8_t)sweep_next(seed);
    for (uint32_t i = 0; i < 0x10u; i++) {
        in->wram[WRAM_WEAPON_ENERGY + i] = (uint8_t)sweep_next(seed);
        if (sweep_chance(seed, 2u)) {
            in->wram[WRAM_WEAPON_ENERGY + i] |= 0x40u;
        }
    }
    if (sweep_chance(seed, 8u)) {
        for (uint32_t i = 1; i < 0x10u; i += 2u) {
            in->wram[WRAM_WEAPON_ENERGY + i] = 0x40u;
        }
    }
    in->wram[WRAM_CAPSULE_VISIT_COUNT] = sweep_chance(seed, 2u) ? 0x80u : 0x03u;
    in->wram[WRAM_INTRO_STAGE_DONE] = sweep_chance(seed, 4u) ? 0x00u : 0x10u;
    if (sweep_chance(seed, 10u)) {
        in->wram[WRAM_UPGRADE_FLAGS] = 0u;
        in->wram[WRAM_HEART_TANK_FLAGS] = 0u;
        memset(&in->wram[WRAM_WEAPON_ENERGY], 0, 0x10u);
    }
    mmx_wram_w16(in, WRAM_PRNG, (uint16_t)sweep_next(seed));
}

static bool test_password_codes(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static MmxState in;
    static MmxState typed;
    static MmxState loaded;
    uint32_t seed = 0x9A5501DDu;
    uint32_t accepted = 0;
    uint32_t refused = 0;
    for (uint32_t i = 0; i < 600u; i++) {
        init_state(&in, rom, rom_size);
        in.db = 0x06u;
        set_password_progress(&in, &seed);
        if (!verify_engine(snes, "password_encode", 0x00F090u, false, &in, password_encode, REG_DP | REG_DB)) {
            return false;
        }
        typed = in;
        password_encode(&typed);
        for (uint32_t digit = 0; digit < 12u; digit++) {
            typed.wram[0x18u + digit] = typed.wram[0xFFCBu + digit];
            typed.wram[0x0Cu + digit] = 0xEEu;
        }
        typed.db = 0x06u;
        typed.m8 = true;
        typed.x8 = true;
        if (!verify_engine(snes, "password_digits_to_codes", 0x00F2E9u, false, &typed, password_digits_to_codes, REG_DP | REG_DB)) {
            return false;
        }
        password_digits_to_codes(&typed);
        typed.m8 = true;
        typed.x8 = true;
        if (i % 3u == 1u) {
            typed.wram[0x0Cu + sweep_next(&seed) % 12u] ^= (uint8_t)(1u + sweep_next(&seed) % 7u);
        } else if (i % 3u == 2u) {
            for (uint32_t digit = 0; digit < 12u; digit++) {
                typed.wram[0x0Cu + digit] = (uint8_t)(sweep_next(&seed) & 7u);
            }
        }
        mmx_wram_w16(&typed, WRAM_PAD1_HELD, sweep_chance(&seed, 2u) ? 0x0470u : (uint16_t)sweep_next(&seed));
        if (!verify_engine(snes, "password_decode", 0x00F18Cu, false, &typed, password_decode, REG_DP | REG_DB)) {
            return false;
        }
        loaded = typed;
        password_decode(&loaded);
        if (loaded.z) {
            accepted++;
        } else {
            refused++;
        }
        if (i % 3u == 0u && in.wram[WRAM_INTRO_STAGE_DONE] != 0u &&
            (!loaded.z || loaded.wram[WRAM_HEART_TANK_FLAGS] != in.wram[WRAM_HEART_TANK_FLAGS])) {
            fprintf(stderr, "FAIL password round trip %u\n", (unsigned)i);
            return false;
        }
    }
    if (accepted == 0u || refused == 0u) {
        fprintf(stderr, "FAIL password_decode: %u accepted, %u refused\n", (unsigned)accepted, (unsigned)refused);
        return false;
    }
    for (uint32_t i = 0; i < 0x200u; i++) {
        init_state(&in, rom, rom_size);
        in.db = 0x06u;
        in.wram[0x30] = (uint8_t)i;
        in.wram[0x31] = (uint8_t)(i >> 8);
        in.wram[0x32] = (uint8_t)(i % 12u);
        in.y = (uint16_t)(i % 5u);
        if (!verify_engine(snes, "password_parity_check", 0x00F30Eu, false, &in, password_parity_check, REG_DP | REG_DB | REG_A) ||
            !verify_engine(snes, "password_unpack_digit", 0x00F2CAu, false, &in, password_unpack_digit, REG_DP | REG_DB | REG_Y)) {
            return false;
        }
    }
    return true;
}

static bool test_stage_select_cursor(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        RoutineEntry routine;
        bool is_long;
        uint16_t dp;
    } updates[] = {
        { { "stage_select_cursor_update", 0x018000u, stage_select_cursor_update }, true, 0x0000u },
        { { "stage_select_marker_update", 0x01808Fu, stage_select_marker_update }, true, 0x0000u },
        { { "stage_select_cursor_init", 0x018021u, stage_select_cursor_init }, false, 0x0E68u },
        { { "stage_select_cursor_move", 0x01803Du, stage_select_cursor_move }, false, 0x0E68u },
    };
    static MmxState in;
    uint32_t seed = 0x57A6E5E1u;
    for (uint32_t i = 0; i < 1200u; i++) {
        init_state(&in, rom, rom_size);
        in.db = 0x86u;
        in.dp = updates[i % 4u].dp;
        in.wram[0x1E4Bu] = (uint8_t)((sweep_next(&seed) % 3u) * 2u);
        in.wram[0x1E4Cu] = (uint8_t)(sweep_next(&seed) % 4u);
        in.wram[0x1E4Fu] = sweep_chance(&seed, 20u) ? 0x40u : (uint8_t)(sweep_next(&seed) % 4u);
        in.wram[WRAM_CAMERA_PREV_X] = sweep_chance(&seed, 2u) ? in.wram[0x1E4Cu] : (uint8_t)(sweep_next(&seed) % 4u);
        in.wram[WRAM_CAMERA_PREV_Y] = sweep_chance(&seed, 2u) ? in.wram[0x1E4Fu] : (uint8_t)(sweep_next(&seed) % 4u);
        in.wram[0x1E5Du] = (uint8_t)sweep_chance(&seed, 2u);
        for (uint32_t slot = 0x0E68u; slot <= 0x1428u; slot += 0x05C0u) {
            in.wram[slot + OBJ_ANIM] = 0x40u;
            in.dp = (uint16_t)slot;
            in.a = 0x0000u;
            object_anim_start(&in);
            in.wram[slot + OBJ_STATE] = sweep_chance(&seed, 3u) ? 0x00u : 0x02u;
            if (sweep_chance(&seed, 2u)) {
                in.wram[slot + OBJ_ANIM_FLAGS] |= 0x80u;
            }
        }
        in.a = 0x0000u;
        in.x = 0x0000u;
        in.y = 0x0000u;
        in.m8 = true;
        in.x8 = true;
        in.db = 0x86u;
        in.dp = updates[i % 4u].dp;
        if (!verify_engine(snes, updates[i % 4u].routine.name, updates[i % 4u].routine.addr, updates[i % 4u].is_long, &in, updates[i % 4u].routine.fn, REG_DP | REG_DB)) {
            return false;
        }
    }
    return true;
}

#include "task_tests.h"
#include "register_tests.h"
#include "menu_tests.h"
#include "scene_tests.h"
#include "game_tests.h"

#include "sound_driver_tests.h"

static bool test_engine(Snes *snes, const uint8_t *rom, size_t rom_size, int only) {
    typedef bool (*EngineTest)(Snes *, const uint8_t *, size_t);
    static const EngineTest tests[] = { test_sound_upload, test_sound_driver_songs, test_sound_driver_effects, test_sound_driver_mixed, test_sound_host, test_ride_armor_update, test_camera_update, test_object_types, test_objects_update_all,
        test_password_codes, test_stage_select_cursor, test_task_primitives, test_fades, test_screen_queues, test_gfx_loads,
        test_draw_screens, test_text_boxes, test_interrupts, test_register_setup, test_reset,
        test_pause_menu, test_menu_screens, test_stage_select_screen, test_scenes, test_title_loop, test_demos, test_boss_intros, test_stage_play, test_stage_clear, test_boot,
#ifdef _WIN32
        test_task_scheduler,
#endif
    };
    bool ok = true;
    stack_window = 0xC0u;
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        if (only >= 0 ? (size_t)only == i : in_part()) {
            ok = tests[i](snes, rom, rom_size) && ok;
        }
    }
    stack_window = 32u;
    return ok;
}
