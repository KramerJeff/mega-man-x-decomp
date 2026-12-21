typedef struct {
    uint8_t type;
    uint32_t addr;
    void (*fn)(MmxState *);
    uint8_t params[4];
    void (*prepare)(MmxState *, uint32_t *);
    void (*nudge)(MmxState *, uint32_t *);
    uint32_t plays;
} EnemyRun;

static bool sweep_chance(uint32_t *seed, uint32_t n) {
    return sweep_next(seed) % n == 0u;
}

static void run_move_player(MmxState *in, uint32_t *seed) {
    static const uint8_t spreads[] = { 0x08u, 0x20u, 0x40u, 0x80u };
    uint8_t sx = spreads[sweep_next(seed) % 4u];
    uint8_t sy = spreads[sweep_next(seed) % 4u];
    mmx_wram_w16(in, WRAM_PLAYER_X_POS, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + sweep_next(seed) % (2u * sx) - sx));
    mmx_wram_w16(in, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) + sweep_next(seed) % (2u * sy) - sy));
    mmx_wram_w8(in, WRAM_PLAYER_TERRAIN_FLAGS, (uint8_t)(sweep_next(seed) & 0x04u));
}

static void run_setup(MmxState *in, const uint8_t *rom, size_t rom_size, const EnemyRun *run, uint32_t *seed) {
    static const uint8_t tiles[] = { 0x34u, 0x35u, 0x35u, 0x35u, 0x35u, 0x0Eu, 0x33u, 0x01u, 0x04u, 0x06u, 0x0Bu, 0x35u };
    setup_shot_b3_env(in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in->dp = 0x0E68u;
    in->db = 0x86u;
    memset(&in->wram[0x14A8u], 0, 0x80u);
    mmx_dp_w8(in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(in, OBJ_TYPE, run->type);
    mmx_dp_w8(in, OBJ_PARAM, run->params[sweep_next(seed) % 4u]);
    mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, (uint16_t)(0xFA02u + (sweep_next(seed) % 0x40u) * 8u));
    mmx_dp_w16(in, OBJ_X_POS, (uint16_t)(0x0168u + sweep_next(seed) % 0x40u));
    mmx_dp_w16(in, OBJ_Y_POS, (uint16_t)(0x0158u + sweep_next(seed) % 0x40u));
    mmx_dp_w16(in, OBJ_PREV_X, mmx_dp_r16(in, OBJ_X_POS));
    mmx_dp_w16(in, OBJ_PREV_Y, mmx_dp_r16(in, OBJ_Y_POS));
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_Y, 0x0100u);
    mmx_wram_w16(in, WRAM_CAMERA_X, 0x0100u);
    mmx_wram_w16(in, WRAM_CAMERA_Y, 0x0100u);
    mmx_wram_w16(in, 0x1E58u, 0x0800u);
    mmx_wram_w16(in, 0x1E5Cu, 0x0800u);
    mmx_wram_w16(in, WRAM_PRNG, (uint16_t)sweep_next(seed));
    mmx_wram_w8(in, WRAM_FRAME_COUNTER_EFFECTIVE, (uint8_t)sweep_next(seed));
    for (uint32_t i = 0; i < 0x100u; i++) {
        mmx_wram_w8(in, WRAM_GFX_SET_VRAM + i, (uint8_t)(i * 7u + 3u));
        mmx_wram_w8(in, WRAM_GFX_SET_ATTR + i, (uint8_t)((i * 5u + 0x21u) & 0x3Fu));
    }
    mmx_wram_w16(in, WRAM_STAGE_LAYER1_BLOCKS_PTR, 0x8000u);
    mmx_wram_w8(in, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u, 0x84u);
    mmx_wram_w8(in, WRAM_PLAYER_HEALTH, 0x10u);
    mmx_wram_w8(in, 0x0BB6u, 0x01u);
    mmx_wram_w16(in, 0x0BC8u, 0xA552u);
    setup_sweep_terrain(in, (uint8_t)(sweep_next(seed) % 9u), tiles[sweep_next(seed) % 12u]);
    run_move_player(in, seed);
}

static bool verify_enemy_run(Snes *snes, const uint8_t *rom, size_t rom_size, const EnemyRun *run, uint32_t plays, uint32_t *checks) {
    uint32_t seed = 0x5EED1000u + run->type;
    static MmxState cur;
    static MmxState next;
    static MmxState expected;
    char name[64];
    for (uint32_t play = 0; play < plays; play++) {
        run_setup(&cur, rom, rom_size, run, &seed);
        if (run->prepare) {
            run->prepare(&cur, &seed);
        }
        bool fights = sweep_chance(&seed, 2u);
        uint32_t last_state = 0xFFFFFFFFu;
        for (uint32_t frame = 0; frame < 220u; frame++) {
            cur.dp = 0x0E68u;
            cur.db = 0x86u;
            cur.m8 = true;
            cur.x8 = true;
            cur.x = (uint16_t)(cur.x & 0xFFu);
            cur.y = (uint16_t)(cur.y & 0xFFu);
            if (sweep_chance(&seed, 24u)) {
                run_move_player(&cur, &seed);
            }
            mmx_wram_w8(&cur, WRAM_PLAYER_HEALTH, 0x10u);
            mmx_wram_w8(&cur, WRAM_PLAYER_HIT_IMMUNE, 0x00u);
            memset(&cur.wram[0x1228u], 0, 0x40u);
            if (fights && frame > 4u && sweep_chance(&seed, 16u)) {
                mmx_wram_w8(&cur, 0x1228u + OBJ_ACTIVE, 0x01u);
                mmx_wram_w8(&cur, 0x1228u + OBJ_STATE, 0x02u);
                mmx_wram_w16(&cur, 0x1228u + OBJ_HITBOX, 0xA552u);
                mmx_wram_w16(&cur, 0x1228u + OBJ_X_POS, mmx_dp_r16(&cur, OBJ_X_POS));
                mmx_wram_w16(&cur, 0x1228u + OBJ_Y_POS, mmx_dp_r16(&cur, OBJ_Y_POS));
            }
            if (sweep_chance(&seed, 40u)) {
                memset(&cur.wram[0x1428u], 0, 0x200u);
                memset(&cur.wram[0x1928u], 0, 0x4E0u);
                if (sweep_chance(&seed, 4u)) {
                    for (uint32_t slot = 0x1428u; slot < 0x1628u; slot += 0x40u) {
                        mmx_wram_w8(&cur, slot, 0x01u);
                    }
                    for (uint32_t slot = 0x1928u; slot < 0x1D08u; slot += 0x20u) {
                        mmx_wram_w8(&cur, slot, 0x01u);
                    }
                }
            }
            if (sweep_chance(&seed, 400u)) {
                mmx_wram_w16(&cur, WRAM_OBJ_CAMERA_X, 0x0500u);
            }
            if (run->nudge) {
                run->nudge(&cur, &seed);
            }
            mmx_wram_w8(&cur, WRAM_FRAME_COUNTER_EFFECTIVE, (uint8_t)(mmx_wram_r8(&cur, WRAM_FRAME_COUNTER_EFFECTIVE) + 1u));

            uint32_t state = mmx_dp_r8(&cur, OBJ_STATE) | ((uint32_t)mmx_dp_r8(&cur, OBJ_SUB_STATE) << 8) |
                ((uint32_t)mmx_dp_r8(&cur, 0x03u) << 16) | ((uint32_t)mmx_dp_r8(&cur, OBJ_ANIM_FLAGS) << 24);
            next = cur;
            run->fn(&next);
            uint32_t after = mmx_dp_r8(&next, OBJ_STATE) | ((uint32_t)mmx_dp_r8(&next, OBJ_SUB_STATE) << 8) |
                ((uint32_t)mmx_dp_r8(&next, 0x03u) << 16) | ((uint32_t)mmx_dp_r8(&next, OBJ_ANIM_FLAGS) << 24);
            bool gone = mmx_dp_r8(&next, OBJ_ACTIVE) == 0u;
            if (state != last_state || after != state || gone || sweep_chance(&seed, 10u)) {
                snprintf(name, sizeof(name), "enemy_run_%02X play %u frame %u st %06X", (unsigned)run->type, (unsigned)play, (unsigned)frame, (unsigned)(state & 0xFFFFFFu));
                if (!run_rom_routine(snes, &cur, run->addr, true, &expected)) {
                    fprintf(stderr, "FAIL %s: no return\n", name);
                    return false;
                }
                expected.wram[0x0Fu] = next.wram[0x0Fu];
                (*checks)++;
                if (!compare_states(name, &expected, &next, REG_DP | REG_DB, cur.sp)) return false;
            }
            last_state = state;
            if (gone) {
                break;
            }
            cur = next;
        }
    }
    return true;
}

static void prepare_enemy_08(MmxState *in, uint32_t *seed) {
    (void)seed;
    mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w8(in, 0x0EA8u + 0x27u, 0x05u);
}

static void nudge_enemy_08(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 200u)) {
        mmx_wram_w8(in, 0x0EA8u + 0x27u, 0x80u);
    }
}

static void nudge_enemy_01(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, 0x36u, 0x01u);
    }
    if (sweep_chance(seed, 120u)) {
        mmx_dp_w8(in, 0x37u, 0x01u);
    }
}

static void prepare_enemy_01(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 6u)) {
        for (uint32_t slot = 0x1628u; slot < 0x1928u; slot += 0x30u) {
            mmx_wram_w8(in, slot, 0x01u);
        }
    }
}

static void nudge_enemy_04(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, 0x35u, 0x01u);
    }
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, 0x34u, 0x01u);
    }
    if (sweep_chance(seed, 100u) && mmx_dp_r8(in, OBJ_STATE) == 0x02u) {
        mmx_dp_w16(in, OBJ_SUB_STATE, 0x0004u);
    }
}

static void add_same_type(MmxState *in, uint32_t *seed) {
    uint32_t others = sweep_next(seed) % 6u;
    for (uint32_t i = 1; i <= others && i <= 4u; i++) {
        mmx_wram_w8(in, 0x0E68u + i * 0x40u, 0x01u);
        mmx_wram_w8(in, 0x0E68u + i * 0x40u + OBJ_TYPE, mmx_dp_r8(in, OBJ_TYPE));
        mmx_wram_w8(in, 0x0E68u + i * 0x40u + OBJ_SPRITE_LIST, (uint8_t)(sweep_next(seed) & 0x04u));
    }
}

static void nudge_enemy_0b(MmxState *in, uint32_t *seed) {
    uint16_t shot = mmx_dp_r16(in, 0x39u);
    if (sweep_chance(seed, 90u)) {
        mmx_dp_w8(in, 0x3Du, 0x01u);
    }
    if (sweep_chance(seed, 20u) && shot >= 0x1428u && shot < 0x1628u) {
        mmx_wram_w8(in, shot + 1u, 0x04u);
    }
    if (sweep_chance(seed, 20u) && mmx_dp_r8(in, 0x3Bu) > 2u) {
        mmx_dp_w8(in, 0x3Bu, 0x02u);
    }
}

static void prepare_enemy_0b(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 8u)) {
        for (uint32_t slot = 0x1428u; slot < 0x1628u; slot += 0x40u) {
            mmx_wram_w8(in, slot, 0x01u);
        }
    }
}

static void nudge_enemy_0e(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 8u)) {
        mmx_wram_w8(in, 0x0EA8u + 0x01u, (uint8_t)(2u + (sweep_next(seed) % 4u) * 2u));
        mmx_wram_w8(in, 0x0EA8u + 0x02u, (uint8_t)(sweep_next(seed) % 4u));
        mmx_wram_w8(in, 0x0EA8u + 0x03u, (uint8_t)(sweep_next(seed) % 0x15u));
        mmx_wram_w8(in, 0x0EA8u + 0x11u, (uint8_t)sweep_next(seed));
        mmx_wram_w8(in, 0x0EA8u + 0x37u, sweep_chance(seed, 2u) ? 0x80u : (uint8_t)(sweep_next(seed) % 0x12u));
        mmx_wram_w8(in, 0x0EA8u + 0x36u, sweep_chance(seed, 20u) ? 0x00u : 0x01u);
        mmx_wram_w16(in, 0x0EA8u + 0x05u, (uint16_t)(0x0140u + sweep_next(seed) % 0x80u));
        mmx_wram_w16(in, 0x0EA8u + 0x08u, (uint16_t)(0x0140u + sweep_next(seed) % 0x80u));
    }
}

static void prepare_enemy_0e(MmxState *in, uint32_t *seed) {
    (void)seed;
    mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w8(in, 0x0EA8u + 0x01u, 0x02u);
    mmx_wram_w8(in, 0x0EA8u + 0x36u, 0x01u);
}

static void nudge_enemy_0f(MmxState *in, uint32_t *seed) {
    static const uint8_t signals[] = { 0x00u, 0x01u, 0xFFu };
    uint16_t part = mmx_dp_r16(in, 0x34u);
    if (mmx_dp_r8(in, OBJ_SUB_STATE) == 0x04u && mmx_dp_r8(in, 0x03u) >= 0x04u && sweep_chance(seed, 5u)) {
        mmx_dp_w8(in, 0x37u, signals[(sweep_next(seed) >> 5) % 3u]);
    }
    if (part >= 0x1428u && part < 0x1628u && sweep_chance(seed, 10u)) {
        mmx_wram_w8(in, part + 0x27u, (uint8_t)(sweep_next(seed) & 1u));
    }
    if (sweep_chance(seed, 10u)) {
        mmx_dp_w8(in, 0x36u, 0x01u);
    }
    if (mmx_dp_r8(in, OBJ_STATE) == 0x02u && mmx_dp_r8(in, OBJ_SUB_STATE) == 0x00u && sweep_chance(seed, 60u)) {
        mmx_dp_w16(in, 0x3Bu, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + (sweep_chance(seed, 2u) ? 0x48u : 0xFFB8u)));
    }
}

static void nudge_enemy_10(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 200u)) {
        mmx_dp_w16(in, 0x37u, 0x0800u);
    }
    if (sweep_chance(seed, 200u)) {
        mmx_dp_w16(in, 0x39u, 0x0800u);
    }
    if (sweep_chance(seed, 200u) && mmx_dp_r8(in, OBJ_STATE) >= 0x04u) {
        mmx_dp_w16(in, OBJ_STATE, (uint16_t)(0x0004u + (sweep_next(seed) % 4u) * 2u));
    }
}

static void prepare_enemy_10(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 4u)) {
        add_same_type(in, seed);
    }
    mmx_dp_w16(in, 0x37u, mmx_dp_r16(in, OBJ_X_POS));
    mmx_dp_w16(in, 0x39u, mmx_dp_r16(in, OBJ_Y_POS));
}

static void nudge_enemy_12(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 16u)) {
        mmx_wram_w8(in, 0x0EA8u + 0x01u, (uint8_t)(2u + (sweep_next(seed) % 7u) * 2u));
        mmx_wram_w8(in, 0x0EA8u + 0x02u, (uint8_t)((sweep_next(seed) % 4u) * 2u));
        mmx_wram_w8(in, 0x0EA8u + 0x03u, 0x00u);
    } else {
        mmx_wram_w8(in, 0x0EA8u + 0x03u, 0x01u);
    }
    if (sweep_chance(seed, 20u)) {
        mmx_dp_w8(in, 0x3Bu, 0x01u);
    }
    mmx_dp_w16(in, OBJ_PREV_X, mmx_dp_r16(in, OBJ_X_POS));
    mmx_dp_w16(in, OBJ_PREV_Y, mmx_dp_r16(in, OBJ_Y_POS));
    mmx_wram_w8(in, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(sweep_next(seed) & sweep_next(seed) & 0x04u));
    mmx_wram_w16(in, 0x0EA8u + 0x05u, (uint16_t)(mmx_wram_r16(in, 0x0EA8u + 0x05u) + sweep_next(seed) % 3u - 1u));
}

static void prepare_enemy_12(MmxState *in, uint32_t *seed) {
    (void)seed;
    mmx_dp_w16(in, 0x33u, 0x0EA8u);
    mmx_wram_w16(in, 0x0EA8u, 0x0201u);
    mmx_wram_w8(in, 0x0EA8u + 0x11u, 0x25u);
    mmx_wram_w16(in, 0x0EA8u + 0x05u, mmx_dp_r16(in, OBJ_X_POS));
    mmx_wram_w16(in, 0x0EA8u + 0x08u, mmx_dp_r16(in, OBJ_Y_POS));
}

static void nudge_enemy_13(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, WRAM_SHOT_FIRED_TYPE, sweep_chance(seed, 6u) ? 0x01u : 0x00u);
}

static void run_move_to(MmxState *in, uint16_t x, uint16_t y) {
    mmx_dp_w16(in, OBJ_X_POS, x);
    mmx_dp_w16(in, OBJ_Y_POS, y);
    mmx_dp_w16(in, OBJ_PREV_X, x);
    mmx_dp_w16(in, OBJ_PREV_Y, y);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, (uint16_t)(x - 0x80u));
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_Y, (uint16_t)(y - 0x70u));
    mmx_wram_w16(in, WRAM_CAMERA_X, (uint16_t)(x - 0x80u));
    mmx_wram_w16(in, WRAM_CAMERA_Y, (uint16_t)(y - 0x70u));
}

static void run_shorten_timer(MmxState *in, uint32_t *seed, uint8_t off, uint32_t odds) {
    if (mmx_dp_r8(in, off) > 2u && sweep_chance(seed, odds)) {
        mmx_dp_w8(in, off, 0x02u);
    }
}

static void prepare_child(MmxState *in, uint32_t *seed) {
    (void)seed;
    mmx_dp_w16(in, 0x33u, 0x0EA8u);
    mmx_wram_w8(in, 0x0EA8u, 0x01u);
}

static void prepare_spawned_child(MmxState *in, uint32_t *seed) {
    mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w8(in, 0x0EA8u, 0x01u);
    mmx_wram_w8(in, 0x0EA8u + 0x27u, 0x10u);
    mmx_wram_w16(in, 0x0EA8u + 0x05u, (uint16_t)(0x0150u + sweep_next(seed) % 0x40u));
    mmx_wram_w16(in, 0x0EA8u + 0x08u, (uint16_t)(0x0150u + sweep_next(seed) % 0x40u));
}

static void nudge_enemy_17(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x39u, 8u);
    if (sweep_chance(seed, 30u)) {
        mmx_dp_w8(in, 0x27u, 0x05u);
    }
}

static void fill_enemy_slots(MmxState *in) {
    for (uint32_t slot = 0x0EA8u; slot < 0x1228u; slot += 0x40u) {
        mmx_wram_w8(in, slot, 0x01u);
    }
}

static void prepare_enemy_16(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 8u)) {
        fill_enemy_slots(in);
    }
}

static void nudge_enemy_16(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 80u)) {
        mmx_dp_w8(in, 0x36u, 0x01u);
    }
    if (sweep_chance(seed, 200u) && mmx_dp_r8(in, 0x35u) != 0u) {
        mmx_dp_w8(in, 0x35u, 0xFFu);
    }
}

static void prepare_enemy_18(MmxState *in, uint32_t *seed) {
    static const uint8_t layouts[] = { 1u, 2u, 4u, 5u, 6u };
    uint16_t x = (uint16_t)(((sweep_next(seed) >> 6) % 8u == 0u) ? 0x0400u : 0x0700u + sweep_next(seed) % 0x40u);
    run_move_to(in, x, (uint16_t)(0x0270u + sweep_next(seed) % 0x50u));
    run_move_player(in, seed);
    setup_sweep_terrain(in, layouts[sweep_next(seed) % 5u], sweep_chance(seed, 3u) ? 0x34u : 0x35u);
    mmx_wram_w8(in, WRAM_UPGRADE_FLAGS, (uint8_t)(sweep_next(seed) & 1u));
    if (sweep_chance(seed, 3u)) {
        mmx_wram_w8(in, 0x0EA8u, 0x01u);
        mmx_wram_w8(in, 0x0EA8u + OBJ_TYPE, sweep_chance(seed, 2u) ? 0x34u : 0x18u);
        mmx_wram_w8(in, 0x0EA8u + OBJ_PARAM, 0x01u);
        mmx_wram_w16(in, 0x0EA8u + OBJ_HITBOX, 0xCA9Cu);
        mmx_wram_w16(in, 0x0EA8u + OBJ_X_POS, x);
        mmx_wram_w16(in, 0x0EA8u + OBJ_Y_POS, (uint16_t)(0x0260u + sweep_next(seed) % 0x40u));
    }
}

static void nudge_enemy_18(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_STATE) == 0x04u && sweep_chance(seed, 6u)) {
        mmx_dp_w8(in, 0x36u, 0x01u);
        mmx_dp_w16(in, OBJ_Y_SPEED, 0xFF80u);
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, 0x0600u);
    }
    if (sweep_chance(seed, 60u)) {
        mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, 0x0400u);
    }
    mmx_wram_w8(in, 0x1F0Cu, (uint8_t)((sweep_next(seed) >> 4) % 8u == 0u));
    if (mmx_dp_r8(in, OBJ_STATE) == 0x06u) {
        memset(&in->wram[0x1228u], 0, 0x200u);
        if (sweep_chance(seed, 4u)) {
            uint32_t slot = 0x1228u + (sweep_next(seed) % 8u) * 0x40u;
            mmx_wram_w8(in, slot, 0x01u);
            mmx_wram_w8(in, slot + 0x01u, 0x02u);
            mmx_wram_w8(in, slot + 0x0Eu, 0x01u);
            mmx_wram_w8(in, slot + 0x11u, (uint8_t)(sweep_next(seed) & 0x40u));
            mmx_wram_w8(in, slot + 0x30u, sweep_chance(seed, 8u) ? 0x01u : 0x00u);
            mmx_wram_w16(in, slot + 0x20u, 0xA552u);
            mmx_wram_w16(in, slot + 0x05u, (uint16_t)(sweep_chance(seed, 8u) ? 0x0500u : 0x0700u + sweep_next(seed) % 0x80u));
            mmx_wram_w16(in, slot + 0x08u, (uint16_t)(0x0258u + sweep_next(seed) % 0x90u));
        }
    }
}

static void prepare_enemy_19(MmxState *in, uint32_t *seed) {
    uint16_t right = mmx_rom_r16(in, 0x86u, 0xCAFEu);
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x00u);
    if (sweep_chance(seed, 3u)) {
        mmx_wram_w8(in, WRAM_LEVEL_ID, 0x01u);
        right = mmx_rom_r16(in, 0x86u, 0xCB00u);
    }
    run_move_to(in, (uint16_t)(right - 0x10u - sweep_next(seed) % 0x80u), 0x0180u);
    run_move_player(in, seed);
}

static void nudge_enemy_19(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x38u, 12u);
    run_shorten_timer(in, seed, 0x35u, 6u);
}

static void prepare_enemy_1c(MmxState *in, uint32_t *seed) {
    mmx_dp_w8(in, 0x33u, (uint8_t)((sweep_next(seed) % 2u) * 2u));
}

static void nudge_enemy_1c(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 300u) && mmx_dp_r8(in, OBJ_STATE) == 0x04u) {
        mmx_dp_w8(in, 0x27u, 0x00u);
    }
    if (sweep_chance(seed, 20u) && mmx_dp_r8(in, OBJ_STATE) == 0x02u && mmx_dp_r8(in, OBJ_SUB_STATE) == 0x02u) {
        mmx_dp_w16(in, 0x38u, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) + ((mmx_dp_r16(in, OBJ_Y_SPEED) & 0x8000u) ? 2u : 0xFFFEu)));
    }
}

static void prepare_enemy_1e(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 6u)) {
        for (uint32_t slot = 0x0EA8u; slot < 0x1228u; slot += 0x40u) {
            mmx_wram_w8(in, slot, 0x01u);
            mmx_wram_w8(in, slot + OBJ_TYPE, sweep_chance(seed, 4u) ? 0x1Fu : 0x20u);
        }
    }
}

static void nudge_enemy_1e(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_STATE) != 0x04u || mmx_dp_r8(in, OBJ_SUB_STATE) == 0x00u) {
        run_shorten_timer(in, seed, 0x33u, 20u);
    }
}

static void nudge_enemy_1f(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_STATE) == 0x02u && sweep_chance(seed, 4u)) {
        mmx_dp_w8(in, OBJ_STATE, 0x04u);
    }
}

static void prepare_enemy_25(MmxState *in, uint32_t *seed) {
    mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w8(in, 0x0EA8u, 0x01u);
    mmx_wram_w8(in, 0x0EA8u + 0x27u, 0x48u);
    mmx_wram_w16(in, 0x0EA8u + 0x34u, (uint16_t)((sweep_next(seed) % 0x80u) * 8u));
    for (uint32_t i = 0; i < 0x400u; i += 8u) {
        mmx_wram_w16(in, 0x1D200u + i, (uint16_t)(0x0140u + sweep_next(seed) % 0x80u));
        mmx_wram_w16(in, 0x1D202u + i, (uint16_t)(0x0140u + sweep_next(seed) % 0x80u));
        mmx_wram_w8(in, 0x1D204u + i, (uint8_t)((sweep_next(seed) & 0x40u) | (sweep_next(seed) % 9u)));
    }
}

static void nudge_enemy_25(MmxState *in, uint32_t *seed) {
    mmx_wram_w16(in, 0x0EA8u + 0x34u, (uint16_t)((mmx_wram_r16(in, 0x0EA8u + 0x34u) + 8u) & 0x03FFu));
    if (sweep_chance(seed, 40u)) {
        mmx_wram_w8(in, 0x0EA8u + 0x3Cu, 0x01u);
    }
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, 0x27u, 0x01u);
    }
}

static void nudge_enemy_29(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x34u, 10u);
    if (sweep_chance(seed, 30u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 4u) ? 0x01u : 0x10u);
    }
}

static void nudge_enemy_2e(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x34u, 20u);
    if (sweep_chance(seed, 20u)) {
        mmx_wram_w8(in, 0x0BB9u, (uint8_t)(sweep_next(seed) & 0x40u));
    }
}

static void nudge_enemy_30(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x33u, 20u);
    run_shorten_timer(in, seed, 0x35u, 20u);
    if (sweep_chance(seed, 80u)) {
        mmx_dp_w8(in, OBJ_PARAM, 0xFFu);
    }
    if (sweep_chance(seed, 400u) && mmx_dp_r8(in, OBJ_STATE) != 0u) {
        mmx_dp_w8(in, 0x27u, 0x00u);
    }
}

static void nudge_enemy_34(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x35u, 6u);
    if (mmx_dp_r8(in, OBJ_STATE) == 0x0Cu && sweep_chance(seed, 10u)) {
        mmx_dp_w8(in, OBJ_PARAM, sweep_chance(seed, 3u) ? 0xFFu : 0x01u);
    }
    if (sweep_chance(seed, 60u)) {

        setup_sweep_terrain(in, (uint8_t)(sweep_next(seed) % 9u), 0x35u);
    }
}

static void prepare_enemy_35(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, 0x0C26u, sweep_chance(seed, 10u) ? 0x00u : 0x20u);
    if (!sweep_chance(seed, 8u)) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, 0x0100u);
    }
}

static void nudge_enemy_35(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 30u)) {
        mmx_dp_w8(in, 0x27u, 0x10u);
    }
    run_shorten_timer(in, seed, 0x33u, 10u);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) - 0x80u + sweep_next(seed) % 0x30u));
    if (sweep_chance(seed, 200u)) {
        mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + 0x800u));
    }
}

static void nudge_enemy_36(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 200u)) {
        mmx_dp_w16(in, 0x37u, 0x0600u);
    }
}

static void prepare_enemy_38(MmxState *in, uint32_t *seed) {
    mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w8(in, 0x0EA8u, 0x01u);
    mmx_wram_w8(in, 0x0EA8u + OBJ_STATE, sweep_chance(seed, 12u) ? 0x00u : 0x02u);
    mmx_wram_w8(in, 0x0EA8u + OBJ_TYPE, 0x38u);
    mmx_wram_w8(in, 0x0EA8u + OBJ_ATTR, (uint8_t)(sweep_next(seed) & 0x40u));
    mmx_wram_w16(in, 0x0EA8u + 0x05u, mmx_dp_r16(in, OBJ_X_POS));
    mmx_wram_w16(in, 0x0EA8u + 0x08u, mmx_dp_r16(in, OBJ_Y_POS));
    for (uint32_t off = 0x33u; off < 0x3Bu; off += 2u) {
        mmx_wram_w16(in, 0x0EA8u + off, (uint16_t)(0x0160u + sweep_next(seed) % 0x20u));
    }
    if ((mmx_dp_r8(in, OBJ_PARAM) & 0x7Fu) != 0u && sweep_chance(seed, 3u)) {
        mmx_dp_w8(in, OBJ_PARAM, 0x04u);
    }
}

static void nudge_enemy_38(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 200u)) {
        mmx_wram_w8(in, 0x0EA8u + OBJ_TYPE, 0x20u);
    }
    if (mmx_dp_r8(in, OBJ_PARAM) == 0x00u) {
        run_shorten_timer(in, seed, 0x3Bu, 20u);
    }
}

static const EnemyRun enemy_runs[] = {
    { 0x01u, 0x83AE81u, enemy_type_01, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_01, nudge_enemy_01 },
    { 0x04u, 0x81C034u, enemy_type_04, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_04 },
    { 0x06u, 0x81C24Bu, enemy_type_06, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, NULL },
    { 0x08u, 0x81CB06u, enemy_type_08, { 0x00u, 0x01u, 0x02u, 0x03u }, prepare_enemy_08, nudge_enemy_08 },
    { 0x0Bu, 0x81D033u, enemy_type_0b, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_0b, nudge_enemy_0b },
    { 0x0Eu, 0x8295A4u, enemy_type_0e, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_0e, nudge_enemy_0e },
    { 0x0Fu, 0x829689u, enemy_type_0f, { 0x00u, 0x00u, 0x00u, 0x00u }, add_same_type, nudge_enemy_0f },
    { 0x10u, 0x81D2DFu, enemy_type_10, { 0x00u, 0x01u, 0x00u, 0x01u }, prepare_enemy_10, nudge_enemy_10 },
    { 0x12u, 0x81DCD0u, enemy_type_12, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_12, nudge_enemy_12 },
    { 0x13u, 0x8299A6u, enemy_type_13, { 0x00u, 0x40u, 0x00u, 0x40u }, NULL, nudge_enemy_13 },
    { 0x16u, 0x879794u, enemy_type_16, { 0x00u, 0x01u, 0x80u, 0x81u }, prepare_enemy_16, nudge_enemy_16 },
    { 0x17u, 0x879944u, enemy_type_17, { 0x00u, 0x01u, 0x80u, 0x81u }, prepare_child, nudge_enemy_17 },
    { 0x18u, 0x83BBD2u, enemy_type_18, { 0x00u, 0x01u, 0x00u, 0x00u }, prepare_enemy_18, nudge_enemy_18, 240u },
    { 0x19u, 0x829F52u, enemy_type_19, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_19, nudge_enemy_19 },
    { 0x1Bu, 0x82A0E5u, enemy_type_1b, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_spawned_child, NULL },
    { 0x1Cu, 0x82A190u, enemy_type_1c, { 0x00u, 0x01u, 0x00u, 0x01u }, prepare_enemy_1c, nudge_enemy_1c },
    { 0x1Eu, 0x82A7DBu, enemy_type_1e, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_1e, nudge_enemy_1e, 80u },
    { 0x1Fu, 0x82A990u, enemy_type_1f, { 0x00u, 0x01u, 0x02u, 0x03u }, NULL, nudge_enemy_1f },
    { 0x25u, 0x82C734u, enemy_type_25, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_25, nudge_enemy_25, 0u },
    { 0x29u, 0x82D9EFu, enemy_type_29, { 0x00u, 0x80u, 0x00u, 0x80u }, NULL, nudge_enemy_29, 0u },
    { 0x2Eu, 0x83C387u, enemy_type_2e, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_2e, 80u },
    { 0x30u, 0x83CE03u, enemy_type_30, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_30, 0u },
    { 0x34u, 0x83D85Cu, enemy_type_34, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_34, 80u },
    { 0x35u, 0x83DB9Bu, enemy_type_35, { 0x00u, 0x80u, 0x00u, 0x80u }, prepare_enemy_35, nudge_enemy_35, 80u },
    { 0x36u, 0x83DD67u, enemy_type_36, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_36, 0u },
    { 0x38u, 0x83DF7Fu, enemy_type_38, { 0x00u, 0x01u, 0x80u, 0x02u }, prepare_enemy_38, nudge_enemy_38, 80u },
};

static bool test_enemy_runs(Snes *snes, const uint8_t *rom, size_t rom_size, const char *only) {
    bool ok = true;
    for (size_t i = 0; i < sizeof(enemy_runs) / sizeof(enemy_runs[0]); i++) {
        uint32_t checks = 0;
        if (only && strtoul(only, NULL, 16) != enemy_runs[i].type) {
            continue;
        }
        if (!verify_enemy_run(snes, rom, rom_size, &enemy_runs[i], enemy_runs[i].plays ? enemy_runs[i].plays : 40u, &checks)) {
            ok = false;
        }
        printf("enemy_run_%02X: %u frames compared\n", (unsigned)enemy_runs[i].type, (unsigned)checks);
    }
    return ok;
}
