typedef struct {
    uint8_t type;
    uint32_t addr;
    void (*fn)(MmxState *);
    uint8_t params[4];
    void (*prepare)(MmxState *, uint32_t *);
    void (*nudge)(MmxState *, uint32_t *);
    uint32_t plays;
    const char *file;
    uint16_t dp;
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
    in->dp = run->dp ? run->dp : 0x0E68u;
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
            cur.dp = run->dp ? run->dp : 0x0E68u;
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
                next = cur;
                run->fn(&next);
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

static void prepare_enemy_launch_octopus_torpedo(MmxState *in, uint32_t *seed) {
    (void)seed;
    mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w8(in, 0x0EA8u + 0x27u, 0x05u);
}

static void nudge_enemy_launch_octopus_torpedo(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 200u)) {
        mmx_wram_w8(in, 0x0EA8u + 0x27u, 0x80u);
    }
}

static void nudge_enemy_hoganmer(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, 0x36u, 0x01u);
    }
    if (sweep_chance(seed, 120u)) {
        mmx_dp_w8(in, 0x37u, 0x01u);
    }
}

static void prepare_enemy_hoganmer(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 6u)) {
        for (uint32_t slot = 0x1628u; slot < 0x1928u; slot += 0x30u) {
            mmx_wram_w8(in, slot, 0x01u);
        }
    }
}

static void nudge_enemy_flammingle(MmxState *in, uint32_t *seed) {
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

static void nudge_enemy_axe_max(MmxState *in, uint32_t *seed) {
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

static void prepare_enemy_axe_max(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 8u)) {
        for (uint32_t slot = 0x1428u; slot < 0x1628u; slot += 0x40u) {
            mmx_wram_w8(in, slot, 0x01u);
        }
    }
}

static void nudge_enemy_flame_mammoth_trunk(MmxState *in, uint32_t *seed) {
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

static void prepare_enemy_flame_mammoth_trunk(MmxState *in, uint32_t *seed) {
    (void)seed;
    mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w8(in, 0x0EA8u + 0x01u, 0x02u);
    mmx_wram_w8(in, 0x0EA8u + 0x36u, 0x01u);
}

static void nudge_enemy_crusher(MmxState *in, uint32_t *seed) {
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

static void nudge_enemy_sine_faller(MmxState *in, uint32_t *seed) {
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

static void prepare_enemy_sine_faller(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 4u)) {
        add_same_type(in, seed);
    }
    mmx_dp_w16(in, 0x37u, mmx_dp_r16(in, OBJ_X_POS));
    mmx_dp_w16(in, 0x39u, mmx_dp_r16(in, OBJ_Y_POS));
}

static void nudge_enemy_road_attacker_car(MmxState *in, uint32_t *seed) {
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

static void prepare_enemy_road_attacker_car(MmxState *in, uint32_t *seed) {
    (void)seed;
    mmx_dp_w16(in, 0x33u, 0x0EA8u);
    mmx_wram_w16(in, 0x0EA8u, 0x0201u);
    mmx_wram_w8(in, 0x0EA8u + 0x11u, 0x25u);
    mmx_wram_w16(in, 0x0EA8u + 0x05u, mmx_dp_r16(in, OBJ_X_POS));
    mmx_wram_w16(in, 0x0EA8u + 0x08u, mmx_dp_r16(in, OBJ_Y_POS));
}

static void nudge_enemy_dodge_blaster(MmxState *in, uint32_t *seed) {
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

static void nudge_enemy_turn_cannon(MmxState *in, uint32_t *seed) {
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

static void prepare_enemy_turn_cannon_platform(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 8u)) {
        fill_enemy_slots(in);
    }
}

static void nudge_enemy_turn_cannon_platform(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 80u)) {
        mmx_dp_w8(in, 0x36u, 0x01u);
    }
    if (sweep_chance(seed, 200u) && mmx_dp_r8(in, 0x35u) != 0u) {
        mmx_dp_w8(in, 0x35u, 0xFFu);
    }
}

static void prepare_enemy_falling_rock(MmxState *in, uint32_t *seed) {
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

static void nudge_enemy_falling_rock(MmxState *in, uint32_t *seed) {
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

static void prepare_enemy_bomb_been(MmxState *in, uint32_t *seed) {
    uint16_t right = mmx_rom_r16(in, 0x86u, 0xCAFEu);
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x00u);
    if (sweep_chance(seed, 3u)) {
        mmx_wram_w8(in, WRAM_LEVEL_ID, 0x01u);
        right = mmx_rom_r16(in, 0x86u, 0xCB00u);
    }
    run_move_to(in, (uint16_t)(right - 0x10u - sweep_next(seed) % 0x80u), 0x0180u);
    run_move_player(in, seed);
}

static void nudge_enemy_bomb_been(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x38u, 12u);
    run_shorten_timer(in, seed, 0x35u, 6u);
}

static void prepare_enemy_sea_attacker(MmxState *in, uint32_t *seed) {
    mmx_dp_w8(in, 0x33u, (uint8_t)((sweep_next(seed) % 2u) * 2u));
}

static void nudge_enemy_sea_attacker(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 300u) && mmx_dp_r8(in, OBJ_STATE) == 0x04u) {
        mmx_dp_w8(in, 0x27u, 0x00u);
    }
    if (sweep_chance(seed, 20u) && mmx_dp_r8(in, OBJ_STATE) == 0x02u && mmx_dp_r8(in, OBJ_SUB_STATE) == 0x02u) {
        mmx_dp_w16(in, 0x38u, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) + ((mmx_dp_r16(in, OBJ_Y_SPEED) & 0x8000u) ? 2u : 0xFFFEu)));
    }
}

static void prepare_enemy_mad_pecker(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 6u)) {
        for (uint32_t slot = 0x0EA8u; slot < 0x1228u; slot += 0x40u) {
            mmx_wram_w8(in, slot, 0x01u);
            mmx_wram_w8(in, slot + OBJ_TYPE, sweep_chance(seed, 4u) ? 0x1Fu : 0x20u);
        }
    }
}

static void nudge_enemy_mad_pecker(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_STATE) != 0x04u || mmx_dp_r8(in, OBJ_SUB_STATE) == 0x00u) {
        run_shorten_timer(in, seed, 0x33u, 20u);
    }
}

static void nudge_enemy_creeper(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_STATE) == 0x02u && sweep_chance(seed, 4u)) {
        mmx_dp_w8(in, OBJ_STATE, 0x04u);
    }
}

static void prepare_enemy_utuboros_tail(MmxState *in, uint32_t *seed) {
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

static void nudge_enemy_utuboros_tail(MmxState *in, uint32_t *seed) {
    mmx_wram_w16(in, 0x0EA8u + 0x34u, (uint16_t)((mmx_wram_r16(in, 0x0EA8u + 0x34u) + 8u) & 0x03FFu));
    if (sweep_chance(seed, 40u)) {
        mmx_wram_w8(in, 0x0EA8u + 0x3Cu, 0x01u);
    }
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, 0x27u, 0x01u);
    }
}

static void nudge_enemy_gun_volt(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x34u, 10u);
    if (sweep_chance(seed, 30u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 4u) ? 0x01u : 0x10u);
    }
}

static void nudge_enemy_metall_c15(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x34u, 20u);
    if (sweep_chance(seed, 20u)) {
        mmx_wram_w8(in, 0x0BB9u, (uint8_t)(sweep_next(seed) & 0x40u));
    }
}

static void nudge_enemy_dig_labour(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x33u, 20u);
    run_shorten_timer(in, seed, 0x35u, 20u);
    if (sweep_chance(seed, 80u)) {
        mmx_dp_w8(in, OBJ_PARAM, 0xFFu);
    }
    if (sweep_chance(seed, 400u) && mmx_dp_r8(in, OBJ_STATE) != 0u) {
        mmx_dp_w8(in, 0x27u, 0x00u);
    }
}

static void nudge_enemy_crag_man(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x35u, 6u);
    if (mmx_dp_r8(in, OBJ_STATE) == 0x0Cu && sweep_chance(seed, 10u)) {
        mmx_dp_w8(in, OBJ_PARAM, sweep_chance(seed, 3u) ? 0xFFu : 0x01u);
    }
    if (sweep_chance(seed, 60u)) {

        setup_sweep_terrain(in, (uint8_t)(sweep_next(seed) % 9u), 0x35u);
    }
}

static void prepare_enemy_metal_wing(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, 0x0C26u, sweep_chance(seed, 10u) ? 0x00u : 0x20u);
    if (!sweep_chance(seed, 8u)) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, 0x0100u);
    }
}

static void nudge_enemy_metal_wing(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 30u)) {
        mmx_dp_w8(in, 0x27u, 0x10u);
    }
    run_shorten_timer(in, seed, 0x33u, 10u);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) - 0x80u + sweep_next(seed) % 0x30u));
    if (sweep_chance(seed, 200u)) {
        mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + 0x800u));
    }
}

static void nudge_enemy_jamminger(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 200u)) {
        mmx_dp_w16(in, 0x37u, 0x0600u);
    }
}

static void prepare_enemy_flamer(MmxState *in, uint32_t *seed) {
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

static void nudge_enemy_flamer(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 200u)) {
        mmx_wram_w8(in, 0x0EA8u + OBJ_TYPE, 0x20u);
    }
    if (mmx_dp_r8(in, OBJ_PARAM) == 0x00u) {
        run_shorten_timer(in, seed, 0x3Bu, 20u);
    }
}

static void nudge_enemy_factory_press(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, WRAM_PLAYER_SOLID_FLAGS, (uint8_t)(sweep_next(seed) & 0x04u));
    run_shorten_timer(in, seed, 0x35u, 20u);
    if (sweep_chance(seed, 40u)) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + sweep_next(seed) % 0x18u));
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) + 0x18u + sweep_next(seed) % 0x30u));
    }
    if (sweep_chance(seed, 60u)) {
        mmx_wram_w8(in, 0x0EA8u, 0x01u);
        mmx_wram_w8(in, 0x0EA8u + OBJ_TYPE, 0x2Au);
        mmx_wram_w8(in, 0x0EA8u + 0x30u, 0x00u);
        mmx_wram_w8(in, 0x0EA8u + OBJ_ANIM_FLAGS, (uint8_t)sweep_next(seed));
        mmx_wram_w16(in, 0x0EA8u + OBJ_HITBOX, 0xA552u);
        mmx_wram_w16(in, 0x0EA8u + OBJ_X_POS, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + sweep_next(seed) % 0x40u));
        mmx_wram_w16(in, 0x0EA8u + OBJ_Y_POS, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) + sweep_next(seed) % 0x40u));
    }
}

static void nudge_enemy_ladder_yadder(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 80u) && mmx_dp_r8(in, OBJ_STATE) == 0x02u) {
        mmx_dp_w8(in, OBJ_SUB_STATE, (uint8_t)((sweep_next(seed) % 4u) * 2u));
        mmx_dp_w8(in, 0x03u, 0x00u);
    }
    run_shorten_timer(in, seed, 0x37u, 10u);
    if (sweep_chance(seed, 4u)) {
        setup_sweep_terrain(in, (uint8_t)(sweep_next(seed) % 9u), sweep_chance(seed, 6u) ? 0x35u : 0x12u);
    }
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, 0x27u, 0x20u);
    }
}

static void prepare_enemy_dialogue_portrait(MmxState *in, uint32_t *seed) {
    mmx_dp_w8(in, OBJ_PARAM, (uint8_t)(sweep_next(seed) % 10u));
    mmx_wram_w8(in, 0x1F3Cu, 0x00u);
    mmx_wram_w8(in, 0x1F3Du, 0x00u);
    mmx_wram_w8(in, 0x0060u, 0x01u);
}

static void nudge_enemy_dialogue_portrait(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 24u)) {
        mmx_wram_w8(in, 0x1F3Cu, (uint8_t)((mmx_wram_r8(in, 0x1F3Cu) + 1u) & 0x07u));
    }
    mmx_wram_w8(in, 0x1F3Du, sweep_chance(seed, 8u) ? 0x01u : 0x00u);
    mmx_wram_w8(in, 0x0060u, sweep_chance(seed, 150u) ? 0x00u : 0x01u);
}

static void prepare_enemy_tower_elevator(MmxState *in, uint32_t *seed) {
    (void)seed;
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x07u);
}

static void nudge_enemy_tower_elevator(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_STATE) == 0u) {
        return;
    }
    run_shorten_timer(in, seed, 0x33u, 10u);
    if (sweep_chance(seed, 60u) && mmx_dp_r8(in, OBJ_SUB_STATE) == 0x02u) {
        static const uint16_t heights[] = { 0x1040u, 0x0F80u, 0x0C80u, 0x0ACFu };
        mmx_dp_w16(in, OBJ_Y_POS, (uint16_t)(heights[sweep_next(seed) % 4u] - 3u + sweep_next(seed) % 6u));
    }
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, 0x0500u);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_Y, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) - (sweep_chance(seed, 100u) ? 0x800u : 0x80u)));
    mmx_wram_w16(in, WRAM_CAMERA_X, 0x0500u);
    mmx_wram_w16(in, WRAM_CAMERA_Y, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) - 0x80u));
    if (sweep_chance(seed, 12u)) {
        mmx_wram_w8(in, WRAM_PLAYER_HEALTH, 0x00u);
    }
}

static void prepare_enemy_tombot_hive(MmxState *in, uint32_t *seed) {
    uint32_t others = sweep_next(seed) % 6u;
    for (uint32_t i = 1; i <= others; i++) {
        mmx_wram_w8(in, 0x0E68u + i * 0x40u, 0x01u);
        mmx_wram_w8(in, 0x0E68u + i * 0x40u + OBJ_TYPE, 0x3Au);
    }
}

static void nudge_enemy_tombot_hive(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x33u, 12u);
    run_shorten_timer(in, seed, 0x35u, 6u);
    if (sweep_chance(seed, 60u)) {
        mmx_wram_w8(in, 0x0E68u + 0x40u * (1u + sweep_next(seed) % 5u), (uint8_t)(sweep_next(seed) & 0x01u));
    }
    if (sweep_chance(seed, 80u)) {
        mmx_dp_w8(in, 0x27u, 0x20u);
    }
}

static void prepare_enemy_slide_cannon(MmxState *in, uint32_t *seed) {
    mmx_dp_w8(in, 0x38u, sweep_chance(seed, 2u) ? 0x01u : 0x00u);
    mmx_dp_w16(in, 0x36u, 0x1D08u);
}

static void nudge_enemy_slide_cannon(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, 0x1D08u, sweep_chance(seed, 300u) ? 0x00u : 0x01u);
    mmx_wram_w8(in, 0x1D08u + 0x0Au, 0x1Eu);
    run_shorten_timer(in, seed, 0x33u, 12u);
    if (sweep_chance(seed, 60u) && mmx_dp_r8(in, OBJ_STATE) == 0x04u) {
        mmx_dp_w8(in, 0x34u, 0x01u);
    }
    if (sweep_chance(seed, 40u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 2u) ? 0x01u : 0x20u);
    }
}

static void nudge_enemy_spring_launcher(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 12u)) {
        mmx_wram_w8(in, WRAM_PLAYER_SOLID_FLAGS, (uint8_t)(sweep_next(seed) & 0x04u));
    }
    if (mmx_dp_r8(in, OBJ_STATE) == 0x04u && mmx_dp_r8(in, 0x36u) != 0u) {
        mmx_wram_w8(in, WRAM_PLAYER_TERRAIN_FLAGS, 0x00u);
        mmx_wram_w8(in, WRAM_PLAYER_SOLID_FLAGS, 0x00u);
    }
}

static void prepare_enemy_breakable_window(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 8u)) {
        fill_enemy_slots(in);
    }
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x05u);
    mmx_wram_w8(in, 0x1F3Fu, sweep_chance(seed, 4u) ? 0x01u : 0x00u);
    mmx_wram_w8(in, 0x1F40u, sweep_chance(seed, 4u) ? 0x01u : 0x00u);
}

static void nudge_enemy_breakable_window(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 60u) && (mmx_dp_r8(in, OBJ_PARAM) & 0x80u) != 0u && mmx_dp_r16(in, 0x33u) != 0u) {
        mmx_wram_w8(in, mmx_dp_r16(in, 0x33u) + (sweep_chance(seed, 2u) ? 0x27u : 0x0Au), 0x80u);
    }
}

static void prepare_enemy_sensor_beam_emitter(MmxState *in, uint32_t *seed) {
    mmx_dp_w8(in, OBJ_PARAM, (uint8_t)((sweep_next(seed) % 5u) * 2u + (sweep_next(seed) & 0x30u)));
    if (sweep_chance(seed, 6u)) {
        for (uint32_t i = 1; i < 15u; i++) {
            mmx_wram_w8(in, 0x0E68u + i * 0x40u, 0x01u);
        }
    }
}

static void nudge_enemy_sensor_beam_emitter(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 60u) && mmx_dp_r8(in, OBJ_STATE) != 0u) {
        mmx_dp_w8(in, OBJ_STATE, 0x02u);
        mmx_dp_w8(in, 0x03u, 0x01u);
        mmx_dp_w8(in, OBJ_X_SPEED, 0x01u);
    }
}

static void prepare_enemy_sensor_beam(MmxState *in, uint32_t *seed) {
    mmx_dp_w8(in, 0x33u, (uint8_t)(sweep_next(seed) % 3u));
    mmx_dp_w16(in, 0x35u, 0x0EA8u);
    mmx_wram_w8(in, 0x0EA8u, 0x01u);
    mmx_wram_w8(in, 0x0EA8u + OBJ_TYPE, sweep_chance(seed, 8u) ? 0x20u : 0x42u);
    for (uint32_t i = 2; i < 15u; i++) {
        mmx_wram_w8(in, 0x0E68u + i * 0x40u, sweep_chance(seed, 2u) ? 0x01u : 0x00u);
        mmx_wram_w8(in, 0x0E68u + i * 0x40u + OBJ_TYPE, sweep_chance(seed, 6u) ? 0x01u : 0x44u);
    }
    if (sweep_chance(seed, 6u)) {
        mmx_dp_w8(in, OBJ_PARAM, 0x20u);
        for (uint32_t i = 2; i < 15u; i++) {
            mmx_wram_w8(in, 0x0E68u + i * 0x40u, 0x01u);
            mmx_wram_w8(in, 0x0E68u + i * 0x40u + OBJ_TYPE, 0x44u);
        }
    }
    mmx_wram_w16(in, WRAM_PLAYER_X_POS, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + 0x80u));
}

static void nudge_enemy_sensor_turret(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 10u)) {
        mmx_dp_w8(in, 0x36u, 0x01u);
    }
    run_shorten_timer(in, seed, 0x33u, 20u);
    if (sweep_chance(seed, 20u) && mmx_dp_r8(in, OBJ_STATE) != 0u) {
        mmx_dp_w8(in, 0x28u, (uint8_t)(sweep_next(seed) & 0x01u));
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 4u) ? 0x01u : 0x20u);
    }
}

static void prepare_enemy_travelling_spark(MmxState *in, uint32_t *seed) {
    (void)seed;
    mmx_dp_w16(in, 0x35u, mmx_dp_r16(in, OBJ_X_POS));
    mmx_dp_w16(in, 0x37u, mmx_dp_r16(in, OBJ_Y_POS));
}

static void nudge_enemy_travelling_spark(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x33u, 10u);
}

static void prepare_enemy_exploding_structure(MmxState *in, uint32_t *seed) {
    mmx_dp_w8(in, OBJ_PARAM, (uint8_t)(sweep_next(seed) % 6u));
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x05u);
}

static void nudge_enemy_exploding_structure(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 10u)) {
        mmx_dp_w8(in, 0x27u, 0x01u);
    }
}

static void prepare_enemy_fire_plume(MmxState *in, uint32_t *seed) {
    (void)seed;
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x04u);
}

static void nudge_enemy_fire_plume(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 300u)) {
        mmx_wram_w8(in, 0x1F96u, 0x40u);
    }
    if (sweep_chance(seed, 300u) && mmx_dp_r8(in, OBJ_STATE) != 0u) {
        mmx_dp_w8(in, OBJ_STATE, 0x08u);
    }
    if (sweep_chance(seed, 60u)) {
        setup_sweep_terrain(in, (uint8_t)(sweep_next(seed) % 9u), sweep_chance(seed, 3u) ? 0x33u : 0x35u);
    }
}

static void run_follow_camera(MmxState *in) {
    uint16_t x = (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) - 0x80u);
    uint16_t y = (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) - 0x70u);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, x);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_Y, y);
    mmx_wram_w16(in, WRAM_CAMERA_X, x);
    mmx_wram_w16(in, WRAM_CAMERA_Y, y);
}

static void run_clear_ports(MmxState *in, uint32_t *seed) {
    if (!sweep_chance(seed, 30u)) {
        memset(&in->wram[0x1428u], 0, 0x200u);
        memset(&in->wram[0x1928u], 0, 0x3E0u);
    }
}

static void prepare_enemy_storm_eagle_platform(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x05u);
    mmx_wram_w8(in, WRAM_PLAYER_WEAPON, (uint8_t)(sweep_next(seed) % 9u));
}

static void nudge_enemy_storm_eagle_platform(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_STATE) == 0u) {
        return;
    }
    run_clear_ports(in, seed);
    uint8_t sub = mmx_dp_r8(in, OBJ_SUB_STATE);
    run_shorten_timer(in, seed, 0x33u, (sub == 0x04u) ? 6u : 30u);
    mmx_wram_w8(in, 0x0040u, sweep_chance(seed, 4u) ? 0x00u : 0x01u);
    if (sweep_chance(seed, 30u)) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, sweep_chance(seed, 2u) ? 0x1400u : 0x1950u);
    }
    run_follow_camera(in);
}

static void prepare_enemy_explosion(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, 0x0BB9u, (uint8_t)sweep_next(seed));
    if (sweep_chance(seed, 4u)) {
        mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, 0x0500u);
    }
}

static void nudge_enemy_cruiziler_mine(MmxState *in, uint32_t *seed) {
    run_clear_ports(in, seed);
    if (mmx_dp_r8(in, OBJ_SUB_STATE) != 0x00u) {
        run_shorten_timer(in, seed, 0x33u, 30u);
        run_shorten_timer(in, seed, 0x34u, 100u);
    }
    if (sweep_chance(seed, 60u) && mmx_dp_r8(in, OBJ_SUB_STATE) == 0x04u) {
        mmx_dp_w16(in, OBJ_Y_POS, 0x02B0u);
    }
}

static void nudge_enemy_leaking_pipe(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x33u, 20u);
}

static void prepare_enemy_armor_part(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, WRAM_LEVEL_ID, sweep_chance(seed, 3u) ? 0x03u : 0x01u);
    mmx_wram_w8(in, WRAM_UPGRADE_FLAGS, 0x00u);
}

static void nudge_enemy_rolling_gabyoall(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x33u, 12u);
}

static void nudge_enemy_deck_cannon(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x33u, 20u);
    if (sweep_chance(seed, 30u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 4u) ? 0x01u : 0x20u);
    }
    if (sweep_chance(seed, 12u) && !sweep_chance(seed, 4u)) {
        uint16_t dx = (mmx_dp_r8(in, OBJ_ATTR) & 0x40u) ? 0x0050u : 0xFFB0u;
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + dx));
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, mmx_dp_r16(in, OBJ_Y_POS));
    }
}

static void nudge_enemy_ray_bit(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x33u, 40u);
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w16(in, 0x39u, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + (sweep_chance(seed, 2u) ? 0x90u : 0xFF70u)));
    }
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, 0x38u, 0x03u);
    }
}

static void nudge_enemy_snow_shooter(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 20u) && mmx_dp_r8(in, OBJ_STATE) == 0x02u) {
        mmx_dp_w8(in, 0x33u, sweep_chance(seed, 2u) ? 0x14u : 0x02u);
    }
    if (sweep_chance(seed, 40u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 2u) ? 0x01u : 0x20u);
    }
    if (mmx_wram_r8(in, 0x1228u) != 0u) {
        mmx_wram_w16(in, 0x1228u + OBJ_Y_POS, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) + 0x20u));
    }
}

static void prepare_enemy_snowball(MmxState *in, uint32_t *seed) {
    if (!sweep_chance(seed, 6u)) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, 0x0100u);
    }
}

static void nudge_enemy_snowball(MmxState *in, uint32_t *seed) {
    run_clear_ports(in, seed);
    if (sweep_chance(seed, 24u) && mmx_dp_r8(in, OBJ_STATE) == 0x02u) {
        mmx_dp_w8(in, 0x34u, 0x1Cu);
        setup_sweep_terrain(in, (uint8_t)(sweep_next(seed) % 9u), 0x35u);
    }
    if (sweep_chance(seed, 30u)) {
        mmx_dp_w16(in, OBJ_Y_SPEED, (uint16_t)(0xF700u + sweep_next(seed) % 0x900u));
    }
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w16(in, OBJ_X_SPEED, 0xFBF0u);
    }
    if (sweep_chance(seed, 20u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 4u) ? 0x01u : 0x20u);
    }
}

static void prepare_enemy_storm_eagle_egg(MmxState *in, uint32_t *seed) {
    mmx_dp_w8(in, OBJ_ATTR, (uint8_t)(sweep_next(seed) & 0x4Eu));
    if (sweep_chance(seed, 6u)) {
        fill_enemy_slots(in);
    }
}

static void nudge_enemy_tombot_dome(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x08u);
    run_clear_ports(in, seed);
    run_shorten_timer(in, seed, 0x33u, 20u);
    if (sweep_chance(seed, 20u)) {
        mmx_dp_w8(in, 0x34u, 0x00u);
    }
    run_shorten_timer(in, seed, 0x35u, 10u);
    if (sweep_chance(seed, 30u)) {
        mmx_dp_w8(in, 0x28u, 0x01u);
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 4u) ? 0x01u : 0x20u);
    }
    if (sweep_chance(seed, 200u)) {
        for (uint32_t i = 1; i < 15u; i++) {
            mmx_wram_w8(in, 0x0E68u + i * 0x40u, 0x01u);
            mmx_wram_w8(in, 0x0E68u + i * 0x40u + OBJ_TYPE, 0x3Au);
        }
    }
}

static void prepare_enemy_lift_cannon(MmxState *in, uint32_t *seed) {
    mmx_dp_w16(in, 0x3Au, 0x0EA8u);
    mmx_dp_w8(in, 0x3Cu, 0x00u);
    mmx_wram_w8(in, 0x0EA8u, 0x01u);
    mmx_wram_w8(in, 0x0EA8u + OBJ_TYPE, 0x59u);
    mmx_wram_w8(in, 0x0EA8u + 0x03u, (uint8_t)(sweep_next(seed) & 0x01u));
    mmx_wram_w16(in, 0x0EA8u + OBJ_Y_POS, 0x0180u);
    mmx_wram_w16(in, 0x0EA8u + OBJ_PREV_Y, 0x0180u);
}

static void nudge_platform(MmxState *in, uint32_t *seed) {
    static const uint8_t states[] = { 0x02u, 0x04u, 0x06u, 0x0Au };
    uint16_t platform = mmx_dp_r16(in, 0x3Au);
    mmx_wram_w8(in, platform + OBJ_STATE, states[sweep_next(seed) % 4u]);
    mmx_wram_w16(in, platform + OBJ_PREV_Y, mmx_wram_r16(in, platform + OBJ_Y_POS));
    mmx_wram_w16(in, platform + OBJ_Y_POS, (uint16_t)(mmx_wram_r16(in, platform + OBJ_Y_POS) - sweep_next(seed) % 3u));
}

static void nudge_enemy_lift_cannon(MmxState *in, uint32_t *seed) {
    nudge_platform(in, seed);
    if (sweep_chance(seed, 12u)) {
        mmx_dp_w8(in, 0x3Cu, 0x01u);
    }
    if (sweep_chance(seed, 12u)) {
        mmx_dp_w8(in, 0x3Du, 0x01u);
    }
    if (sweep_chance(seed, 40u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 2u) ? 0x01u : 0x20u);
    }
}

static void nudge_enemy_lift_cannon_platform(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_STATE) == 0u) {
        return;
    }
    uint16_t gunner = mmx_dp_r16(in, 0x33u);
    if (gunner != 0u) {
        mmx_wram_w8(in, gunner + OBJ_ANIM_FLAGS, (uint8_t)(1u + sweep_next(seed) % 3u));
    }
    run_shorten_timer(in, seed, OBJ_X_ACCEL, 12u);
    run_shorten_timer(in, seed, 0x39u, 12u);
    run_shorten_timer(in, seed, 0x3Au, 12u);
    if (sweep_chance(seed, 100u)) {
        mmx_dp_w8(in, 0x3Bu, 0x01u);
    }
    if (mmx_dp_r8(in, OBJ_STATE) == 0x0Eu && sweep_chance(seed, 10u)) {
        mmx_dp_w8(in, OBJ_X_ACCEL, 0x59u);
    }
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w16(in, 0x3Cu, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) + 4u));
    }
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w16(in, 0x37u, mmx_dp_r16(in, OBJ_Y_POS));
    }
    if (sweep_chance(seed, 10u)) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, mmx_dp_r16(in, OBJ_X_POS));
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) - 0x10u - sweep_next(seed) % 0x18u));
    }
    if (mmx_dp_r8(in, OBJ_STATE) == 0x0Eu) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, mmx_dp_r16(in, OBJ_X_POS));
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) - 0x12u - sweep_next(seed) % 5u));
    }
}

static void prepare_enemy_lift_cannon_pillar(MmxState *in, uint32_t *seed) {
    prepare_enemy_lift_cannon(in, seed);
    uint8_t lower = (uint8_t)(sweep_next(seed) & 0x01u);
    mmx_dp_w8(in, 0x35u, lower);
    mmx_dp_w8(in, 0x36u, lower);
}

static void nudge_enemy_lift_cannon_pillar(MmxState *in, uint32_t *seed) {
    nudge_platform(in, seed);
    if (sweep_chance(seed, 10u)) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, mmx_dp_r16(in, OBJ_X_POS));
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) - 0x20u - sweep_next(seed) % 0x30u));
    }
}

static void nudge_enemy_mega_tortoise(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x34u, 20u);
    if (sweep_chance(seed, 40u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 2u) ? 0x01u : 0x20u);
        mmx_dp_w8(in, 0x28u, 0x01u);
    }
}

static void prepare_enemy_dr_light_hologram(MmxState *in, uint32_t *seed) {
    static const uint8_t levels[] = { 0x03u, 0x04u, 0x01u, 0x00u };
    mmx_wram_w8(in, WRAM_LEVEL_ID, levels[sweep_next(seed) % 4u]);
    mmx_wram_w8(in, 0x1F2Cu, 0x80u);
    mmx_wram_w8(in, 0x1F3Cu, (uint8_t)(sweep_next(seed) & 0x01u));
    mmx_wram_w8(in, 0x1F3Du, 0x00u);
    for (uint32_t i = 0; i < 8u; i++) {
        mmx_wram_w8(in, 0x1F000u + i, (uint8_t)sweep_next(seed));
    }
}

static void nudge_enemy_dr_light_hologram(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, 0x0060u, sweep_chance(seed, 3u) ? 0x00u : 0x01u);
    if (sweep_chance(seed, 20u)) {
        mmx_wram_w8(in, 0x1F3Du, (uint8_t)(mmx_wram_r8(in, 0x1F3Du) ^ 0x01u));
    }
    if (sweep_chance(seed, 90u)) {
        mmx_wram_w8(in, 0x1F3Cu, (uint8_t)(mmx_wram_r8(in, 0x1F3Cu) ^ 0x01u));
    }
    if (sweep_chance(seed, 90u)) {
        mmx_wram_w8(in, 0x1F2Cu, (uint8_t)(mmx_wram_r8(in, 0x1F2Cu) ^ 0x80u));
    }
}

static void nudge_enemy_rangda_bangda_nose(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x0Au);
    run_clear_ports(in, seed);
    uint8_t sub = mmx_dp_r8(in, OBJ_SUB_STATE);
    if (mmx_dp_r8(in, OBJ_STATE) == 0x02u && sub == 0x00u && sweep_chance(seed, 10u)) {
        mmx_dp_w8(in, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(in, 0x03u, 0x00u);
        mmx_dp_w16(in, OBJ_Y_POS, 0x0088u);
    }
    if (sub == 0x04u && sweep_chance(seed, 40u)) {
        run_move_to(in, (uint16_t)(0x1478u + sweep_next(seed) % 0x18u), (uint16_t)(0x0088u + sweep_next(seed) % 0x18u));
    }
    if (sub == 0x04u && sweep_chance(seed, 30u)) {
        mmx_dp_w8(in, OBJ_TERRAIN_FLAGS, (uint8_t)(sweep_next(seed) & 0x0Fu));
    }
    if (sweep_chance(seed, 40u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 3u) ? 0x01u : 0x20u);
        mmx_dp_w8(in, 0x28u, 0x01u);
    }
    run_shorten_timer(in, seed, 0x34u, 20u);
    run_follow_camera(in);
}

static void prepare_enemy_rangda_bangda_walls(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x0Au);
    mmx_dp_w8(in, OBJ_SUB_STATE, (uint8_t)((sweep_next(seed) % 3u) * 2u));
    mmx_dp_w8(in, 0x34u, 0x02u);
}

static void nudge_enemy_rangda_bangda_walls(MmxState *in, uint32_t *seed) {
    run_clear_ports(in, seed);
    if (mmx_dp_r8(in, OBJ_SUB_STATE) == 0u) {
        run_shorten_timer(in, seed, 0x33u, 16u);
    }
    run_follow_camera(in);
}

static void prepare_enemy_vile_room_cage(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, WRAM_LEVEL_ID, 0x09u);
    mmx_wram_w8(in, 0x1F7Du, sweep_chance(seed, 4u) ? 0x02u : 0x01u);
    mmx_wram_w8(in, 0x1F40u, 0x00u);
    if (sweep_chance(seed, 6u)) {
        for (uint32_t i = 0; i < 0x3E0u; i += 0x20u) {
            mmx_wram_w8(in, 0x1928u + i, 0x01u);
        }
    }
}

static void nudge_enemy_vile_room_cage(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 30u)) {
        mmx_wram_w8(in, 0x1F40u, 0x01u);
    }
}

static void nudge_enemy_creeper_spawner(MmxState *in, uint32_t *seed) {
    run_shorten_timer(in, seed, 0x33u, 10u);
    if (sweep_chance(seed, 60u)) {
        fill_enemy_slots(in);
    }
}

static void nudge_enemy_shaft_creeper(MmxState *in, uint32_t *seed) {
    uint8_t state = mmx_dp_r8(in, OBJ_STATE);
    if (state == 0x04u && sweep_chance(seed, 20u)) {
        mmx_dp_w16(in, 0x35u, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) - 0x80u));
    }
    if (state == 0x06u && sweep_chance(seed, 20u)) {
        mmx_dp_w16(in, 0x35u, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) - 0xD0u));
    }
    if (state == 0x08u && sweep_chance(seed, 20u)) {
        setup_sweep_terrain(in, (uint8_t)(sweep_next(seed) % 9u), 0x35u);
    }
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, OBJ_SUB_STATE, 0x02u);
    }
    if (sweep_chance(seed, 20u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 4u) ? 0x01u : 0x20u);
    }
}

static void nudge_shot_at(MmxState *in, uint32_t *seed, uint16_t dx, uint16_t dy) {
    static const uint8_t kinds[] = { 0x00u, 0x0Au, 0x13u, 0x0Du, 0x16u, 0x07u };
    if (mmx_wram_r8(in, 0x1228u) != 0u) {
        mmx_wram_w16(in, 0x1228u + OBJ_X_POS, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + dx));
        mmx_wram_w16(in, 0x1228u + OBJ_Y_POS, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) + dy));
        mmx_wram_w8(in, 0x1228u + OBJ_TYPE, kinds[sweep_next(seed) % 6u]);
    }
}

static void prepare_boss(MmxState *in, uint32_t *seed) {
    memset(&in->wram[0x1F0Cu], 0, 0x10u);
    mmx_wram_w8(in, WRAM_LEVEL_ID, sweep_chance(seed, 4u) ? 0x09u : 0x08u);
    mmx_wram_w8(in, 0x1F26u, 0x00u);
    mmx_dp_w8(in, OBJ_PARAM, 0x00u);
    if (!sweep_chance(seed, 6u)) {
        static const uint8_t rooms[] = { 0x02u, 0x05u, 0x06u };
        setup_sweep_terrain(in, rooms[sweep_next(seed) % 3u], 0x35u);
    }
    if (sweep_chance(seed, 12u)) {
        mmx_wram_w8(in, WRAM_LEVEL_ID, 0x01u);
        mmx_wram_w8(in, WRAM_SUB_TANKS + 5u, 0x40u);
    }
}

static void fill_boss_ports(MmxState *in) {
    for (uint32_t slot = 0x1428u; slot < 0x1628u; slot += 0x40u) {
        mmx_wram_w8(in, slot, 0x01u);
    }
    for (uint32_t slot = 0x1928u; slot < 0x1D08u; slot += 0x20u) {
        mmx_wram_w8(in, slot, 0x01u);
    }
}

static void nudge_boss(MmxState *in, uint32_t *seed, uint8_t timer, const uint8_t *subs, uint32_t count) {
    uint8_t state = mmx_dp_r8(in, OBJ_STATE);
    if (mmx_wram_r8(in, 0x1F13u) == 0u && state != 0x06u) {
        mmx_wram_w8(in, 0x1F0Cu, 0x00u);
        mmx_wram_w8(in, WRAM_PLAYER_INVULNERABLE, 0x00u);
    }
    run_clear_ports(in, seed);
    if (sweep_chance(seed, 12u)) {
        fill_boss_ports(in);
        fill_enemy_slots(in);
    } else {
        memset(&in->wram[0x0EA8u], 0, 0x380u);
    }
    run_shorten_timer(in, seed, timer, state == 0x00u ? 2u : 20u);
    if (state == 0x02u && sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, OBJ_STATE, 0x04u);
        mmx_dp_w8(in, OBJ_SUB_STATE, subs[sweep_next(seed) % count]);
        mmx_dp_w8(in, 0x03u, 0x00u);
        mmx_dp_w8(in, 0x27u, 0xA0u);
        state = 0x04u;
    }
    if (state == 0x04u && sweep_chance(seed, 200u)) {
        mmx_dp_w8(in, OBJ_SUB_STATE, subs[sweep_next(seed) % count]);
        mmx_dp_w8(in, 0x03u, 0x00u);
    }
    if (state == 0x04u && sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 8u) ? 0x81u : 0xA0u);
    }
    if (state == 0x02u && sweep_chance(seed, 12u) && mmx_dp_r8(in, 0x27u) != 0u) {
        mmx_dp_w8(in, 0x27u, 0x9Fu);
    }
    if (sweep_chance(seed, 200u)) {
        mmx_wram_w8(in, WRAM_PLAYER_HEALTH, 0x00u);
    }
    if (state == 0x06u) {
        if (mmx_dp_r8(in, 0x03u) != 0u && sweep_chance(seed, 60u)) {
            mmx_dp_w8(in, 0x03u, sweep_chance(seed, 3u) ? 0x14u : 0x16u);
            mmx_wram_w8(in, 0x1E000u, 0x01u);
        }
        if (mmx_dp_r8(in, 0x03u) == 0x16u) {
            mmx_wram_w8(in, WRAM_LEVEL_ID, 0x08u);
        }
    }
    run_follow_camera(in);
}

static void nudge_boss_chill_penguin(MmxState *in, uint32_t *seed) {
    static const uint8_t subs[] = { 0x00u, 0x02u, 0x04u, 0x06u, 0x08u, 0x0Au };
    mmx_wram_w16(in, 0x1E60u, 0x0100u);
    nudge_boss(in, seed, 0x34u, subs, 6u);
    if (mmx_dp_r8(in, OBJ_STATE) == 0x04u && mmx_dp_r16(in, OBJ_SPAWN_FLAG_ADDR) >= 0x2000u && !sweep_chance(seed, 4u)) {
        mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, 0x1628u);
    }
    if (mmx_dp_r8(in, OBJ_STATE) == 0x04u && mmx_dp_r8(in, OBJ_SUB_STATE) == 0x00u) {
        run_shorten_timer(in, seed, 0x36u, 20u);
    }
    if (mmx_dp_r8(in, OBJ_SUB_STATE) == 0x08u && sweep_chance(seed, 4u)) {
        mmx_wram_w8(in, 0x1468u, 0x01u);
        mmx_wram_w8(in, 0x1468u + OBJ_TYPE, 0x1Au);
        mmx_wram_w8(in, 0x1468u + OBJ_PARAM, 0x01u);
    }
    nudge_shot_at(in, seed, 0x0000u, 0x0000u);
    if (sweep_chance(seed, 100u)) {
        mmx_wram_w8(in, 0x1428u, 0x01u);
        mmx_wram_w8(in, 0x1428u + OBJ_TYPE, 0x1Au);
        mmx_wram_w8(in, 0x1428u + OBJ_PARAM, (uint8_t)(sweep_next(seed) & 0x01u));
    }
    if (sweep_chance(seed, 20u)) {
        mmx_dp_w8(in, 0x35u, 0x00u);
    }
}

static void nudge_boss_launch_octopus(MmxState *in, uint32_t *seed) {
    static const uint8_t subs[] = { 0x00u, 0x02u, 0x04u, 0x06u, 0x0Au };
    uint8_t step = mmx_dp_r8(in, 0x03u);
    bool whirl = mmx_dp_r8(in, OBJ_STATE) == 0x04u && mmx_dp_r8(in, OBJ_SUB_STATE) == 0x02u;
    nudge_boss(in, seed, (whirl && step == 0x06u) ? 0x3Bu : 0x34u, subs, 5u);
    nudge_shot_at(in, seed, 0x0000u, 0x0000u);
    if (whirl && step == 0x04u && sweep_chance(seed, 4u)) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, mmx_dp_r16(in, OBJ_X_POS));
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) + 4u));
    }
    if (whirl && step == 0x06u) {
        mmx_wram_w16(in, WRAM_PLAYER_PAD_DATA + 4u, sweep_chance(seed, 6u) ? (uint16_t)sweep_next(seed) : 0x0000u);
        if (sweep_chance(seed, 40u)) {
            mmx_dp_w16(in, 0x34u, (uint16_t)(sweep_next(seed) % 0x18u));
        }
        if (sweep_chance(seed, 40u)) {
            mmx_wram_w8(in, WRAM_PLAYER_HEALTH, 0x81u);
            mmx_dp_w8(in, 0x3Bu, 0x01u);
        }
    }
    if (sweep_chance(seed, 20u)) {
        mmx_dp_w8(in, 0x3Cu, 0x00u);
    }
    if (sweep_chance(seed, 60u)) {
        mmx_dp_w8(in, 0x0Cu, 0x01u);
    }
}

static void nudge_boss_bospider(MmxState *in, uint32_t *seed) {
    static const uint8_t subs[] = { 0x00u, 0x02u, 0x04u, 0x06u, 0x08u, 0x0Au, 0x0Cu, 0x10u };
    static const uint8_t hps[] = { 0x84u, 0x8Au, 0xA0u, 0x81u };
    static const uint8_t rails[] = { 0x14u, 0x15u, 0x16u, 0x35u };
    nudge_boss(in, seed, 0x35u, subs, 8u);
    if (mmx_dp_r8(in, OBJ_SUB_STATE) == 0x0Au && mmx_dp_r8(in, 0x35u) == 0x11u && sweep_chance(seed, 3u)) {
        for (uint32_t slot = 0x1428u; slot < 0x1528u; slot += 0x40u) {
            mmx_wram_w8(in, slot, 0x01u);
            mmx_wram_w8(in, slot + OBJ_TYPE, 0x2Bu);
        }
    }
    nudge_shot_at(in, seed, 0x0000u, 0x0000u);
    if (mmx_dp_r8(in, OBJ_STATE) == 0x04u) {
        if (sweep_chance(seed, 20u)) {
            mmx_dp_w8(in, 0x27u, hps[sweep_next(seed) % 4u]);
        }
        if (sweep_chance(seed, 10u)) {
            mmx_dp_w8(in, 0x28u, 0x0Au);
        }
        if (sweep_chance(seed, 20u)) {
            setup_sweep_terrain(in, (uint8_t)(sweep_next(seed) % 9u), rails[sweep_next(seed) % 4u]);
        }
        if (sweep_chance(seed, 30u)) {
            mmx_dp_w16(in, OBJ_Y_POS, (uint16_t)(0x00D0u + sweep_next(seed) % 0xF0u));
        }
    }
    if (mmx_dp_r8(in, OBJ_STATE) == 0x06u && mmx_dp_r8(in, OBJ_SUB_STATE) == 0x06u && sweep_chance(seed, 10u)) {
        mmx_dp_w8(in, 0x35u, (uint8_t)(0xB0u + sweep_next(seed) % 3u));
    }
    if (mmx_dp_r8(in, OBJ_SUB_STATE) == 0x08u && sweep_chance(seed, 10u) && mmx_dp_r8(in, OBJ_STATE) == 0x06u) {
        mmx_wram_w8(in, WRAM_COLDATA_BLUE, 0x01u);
    }
}

static void prepare_penguin_shot(MmxState *in, uint32_t *seed) {
    memset(&in->wram[0x1F0Cu], 0, 0x10u);
    memset(&in->wram[0x0E68u], 0, 0x40u);
    mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_dp_w8(in, OBJ_ATTR, (uint8_t)(sweep_next(seed) & 0x40u));
    mmx_wram_w8(in, 0x0E68u, 0x01u);
    mmx_wram_w8(in, 0x0E68u + 0x27u, 0xA0u);
    mmx_wram_w16(in, 0x0E68u + OBJ_HITBOX, 0xC42Du);
    mmx_wram_w16(in, 0x0E68u + OBJ_X_POS, 0x0600u);
    mmx_wram_w8(in, WRAM_PLAYER_SCRIPT_HOLD, 0x00u);
}

static void nudge_penguin_shot(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 30u)) {
        fill_boss_ports(in);
    }
    if (mmx_dp_r8(in, OBJ_TYPE) == 0x1Au && mmx_dp_r8(in, OBJ_STATE) >= 0x06u) {
        if (sweep_chance(seed, 20u)) {
            mmx_dp_w16(in, OBJ_X_SPEED, sweep_chance(seed, 2u) ? 0x0400u : 0xFC00u);
            setup_sweep_terrain(in, (uint8_t)(3u + sweep_next(seed) % 2u), 0x35u);
        }
        if (sweep_chance(seed, 20u)) {
            mmx_dp_w8(in, 0x27u, 0x01u);
        }
    }
    nudge_shot_at(in, seed, 0x0000u, 0x0000u);
    run_shorten_timer(in, seed, 0x34u, 60u);
    if (sweep_chance(seed, 20u) && mmx_dp_r8(in, OBJ_STATE) != 0u) {
        mmx_dp_w8(in, 0x27u, sweep_chance(seed, 4u) ? 0x01u : 0x20u);
    }
    if (sweep_chance(seed, 20u)) {
        mmx_wram_w8(in, 0x1F3Fu, (uint8_t)(sweep_next(seed) & 0x01u));
        mmx_wram_w8(in, 0x1F40u, (uint8_t)(sweep_next(seed) & 0x40u));
    }
    if (sweep_chance(seed, 200u)) {
        mmx_wram_w8(in, 0x0E68u + 0x27u, 0x80u);
    }
    if (sweep_chance(seed, 100u)) {
        mmx_wram_w16(in, 0x0E68u + OBJ_X_POS, mmx_dp_r16(in, OBJ_X_POS));
        mmx_wram_w16(in, 0x0E68u + OBJ_Y_POS, mmx_dp_r16(in, OBJ_Y_POS));
    }
    if (sweep_chance(seed, 60u)) {
        mmx_wram_w8(in, 0x1468u, 0x01u);
        mmx_wram_w8(in, 0x1468u + OBJ_TYPE, 0x1Au);
        mmx_wram_w8(in, 0x1468u + OBJ_PARAM, 0x01u);
        mmx_wram_w16(in, 0x1468u + OBJ_HITBOX, 0xC451u);
        mmx_wram_w16(in, 0x1468u + OBJ_X_POS, mmx_dp_r16(in, OBJ_X_POS));
        mmx_wram_w16(in, 0x1468u + OBJ_Y_POS, mmx_dp_r16(in, OBJ_Y_POS));
    }
}

static void nudge_player_ice(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_STATE) == 0u) {
        mmx_wram_w8(in, 0x1F0Cu, sweep_chance(seed, 6u) ? 0x01u : 0x00u);
    }
    if (sweep_chance(seed, 60u)) {
        mmx_wram_w8(in, WRAM_PLAYER_SCRIPT_HOLD, 0x00u);
    }
    if (sweep_chance(seed, 200u)) {
        mmx_wram_w8(in, WRAM_PLAYER_HIT_IMMUNE, 0x01u);
    }
    if (sweep_chance(seed, 200u)) {
        mmx_wram_w8(in, WRAM_PLAYER_HEALTH, 0x00u);
    }
    mmx_wram_w16(in, WRAM_PLAYER_PAD_DATA + 5u, sweep_chance(seed, 4u) ? 0x0001u : 0x0000u);
    if (sweep_chance(seed, 30u) && mmx_dp_r8(in, OBJ_PARAM) == 0u) {
        mmx_dp_w16(in, OBJ_X_SPEED, (uint16_t)(sweep_next(seed) % 0x0Cu));
    }
    if (mmx_dp_r8(in, OBJ_PARAM) == 0u) {
        run_follow_camera(in);
    }
}

static void prepare_trail(MmxState *in, uint32_t *seed) {
    mmx_dp_w16(in, OBJ_SPAWN_FLAG_ADDR, 0x1228u);
    mmx_dp_w16(in, OBJ_X_SPEED, 0xD200u);
    for (uint32_t i = 0; i < 0x180u; i += 2u) {
        mmx_wram_w16(in, 0x1D200u + i, (uint16_t)((sweep_next(seed) & 0x4000u) | (0x0100u + sweep_next(seed) % 0x100u)));
    }
}

static void nudge_trail(MmxState *in, uint32_t *seed) {
    mmx_wram_w8(in, 0x1228u + 0x3Au, (uint8_t)(sweep_next(seed) & 0xFCu));
    if (sweep_chance(seed, 100u)) {
        mmx_wram_w16(in, 0x1D200u + (sweep_next(seed) % 0x40u) * 4u, 0x8000u);
    }
}

static void nudge_charge_effect(MmxState *in, uint32_t *seed) {
    static const uint8_t held[] = { 0x01u, 0x50u, 0x30u, 0x00u };
    mmx_wram_w8(in, WRAM_PLAYER_CHARGE_STATE, sweep_chance(seed, 60u) ? 0x00u : 0x02u);
    mmx_wram_w8(in, 0x0BFFu, held[sweep_next(seed) % 4u]);
    mmx_wram_w8(in, WRAM_UPGRADE_FLAGS, (uint8_t)(sweep_next(seed) & 0x02u));
    mmx_wram_w8(in, 0x0BB9u, (uint8_t)sweep_next(seed));
}

static void prepare_effect_fire_plume_ember(MmxState *in, uint32_t *seed) {
    mmx_dp_w16(in, OBJ_Y_SPEED, (uint16_t)(sweep_next(seed) % 0x400u));
    mmx_dp_w16(in, OBJ_X_SPEED, (uint16_t)(sweep_next(seed) % 0x200u));
    mmx_dp_w8(in, OBJ_GRAVITY, 0x40u);
}

static void prepare_trigger_checkpoint(MmxState *in, uint32_t *seed) {
    mmx_dp_w8(in, OBJ_PARAM, (uint8_t)((sweep_next(seed) & 0xC0u) | (sweep_next(seed) & 0x03u)));
    mmx_wram_w8(in, WRAM_CHECKPOINT, (uint8_t)(sweep_next(seed) & 0x01u));
}

static void nudge_trigger_checkpoint(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_STATE) != 0u && sweep_chance(seed, 3u)) {
        uint16_t off = ((mmx_dp_r8(in, OBJ_PARAM) & 0x80u) != 0u) ? 0x0040u : 0xFFC0u;
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + off));
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(in, OBJ_Y_POS) + off));
        if (sweep_chance(seed, 4u)) {
            mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, 0x0800u);
            mmx_wram_w16(in, WRAM_CAMERA_X, 0x0800u);
        }
    }
}

static void nudge_trigger_background_slide(MmxState *in, uint32_t *seed) {
    mmx_wram_w16(in, WRAM_PLAYER_X_POS, sweep_chance(seed, 100u) ? (uint16_t)(0x0A80u + sweep_next(seed) % 0x200u) : 0x0B80u);
    if (sweep_chance(seed, 12u)) {
        uint16_t line = mmx_rom_r16(in, 0x86u, 0xE479u);
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, (uint16_t)(line - 8u + sweep_next(seed) % 16u));
    } else {
        uint16_t line = mmx_rom_r16(in, 0x86u, 0xE479u);
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, (uint16_t)(line + (mmx_dp_r8(in, OBJ_X_SUB) == 0x02u ? 4u : 0xFFFCu)));
    }
    mmx_wram_w8(in, WRAM_BG2_SLIDE_ACTIVE, sweep_chance(seed, 4u) ? 0x00u : 0x01u);
}

static void nudge_trigger_scrap_robo_spawner(MmxState *in, uint32_t *seed) {
    if (sweep_chance(seed, 2u)) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, 0x0100u);
        mmx_wram_w16(in, WRAM_PLAYER_Y_POS, 0x0100u);
    }
    if (mmx_dp_r8(in, OBJ_STATE) != 0u) {
        run_shorten_timer(in, seed, OBJ_SUB_STATE, 12u);
    }
    if (sweep_chance(seed, 60u)) {
        memset(&in->wram[0x0E68u], 0, 0x3C0u);
    }
}

static void nudge_trigger_darkness(MmxState *in, uint32_t *seed) {
    static const uint16_t spots[] = { 0x0100u, 0x0200u, 0x0C00u, 0x0E00u, 0x1C00u };
    if (sweep_chance(seed, 6u)) {
        mmx_wram_w16(in, WRAM_PLAYER_X_POS, spots[sweep_next(seed) % 5u]);
    }
    if (sweep_chance(seed, 60u)) {
        mmx_wram_w8(in, 0x1D28u, 0x01u);
        mmx_wram_w8(in, 0x1D28u + OBJ_TYPE, 0x21u);
    }
}

static void nudge_trigger_palette_steps(MmxState *in, uint32_t *seed) {
    uint16_t reach = (uint16_t)(sweep_next(seed) % 0x600u);
    if (sweep_chance(seed, 8u)) {
        reach = (uint16_t)(0u - 0x0010u);
    }
    mmx_wram_w16(in, WRAM_PLAYER_X_POS, (uint16_t)(mmx_dp_r16(in, OBJ_X_POS) + (mmx_dp_r8(in, OBJ_STATE) == 0u ? 0u - reach / 0x40u : reach)));
}

static void nudge_opening_window(MmxState *in, uint32_t *seed) {
    if (mmx_dp_r8(in, OBJ_SUB_STATE) != 0u && sweep_chance(seed, 40u)) {
        mmx_dp_w8(in, OBJ_SUB_STATE, (uint8_t)(2u + (sweep_next(seed) % 4u) * 2u));
    }
    uint8_t awaited = (uint8_t)(7u + mmx_dp_r8(in, OBJ_SUB_STATE) / 2u);
    mmx_wram_w8(in, 0x1F3Cu, sweep_chance(seed, 6u) ? awaited : 0x00u);
    run_shorten_timer(in, seed, OBJ_ANIM_TIMER, 2u);
}

static const EnemyRun enemy_runs[] = {
    { 0x01u, 0x83AE81u, enemy_hoganmer, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_hoganmer, nudge_enemy_hoganmer },
    { 0x04u, 0x81C034u, enemy_flammingle, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_flammingle },
    { 0x06u, 0x81C24Bu, enemy_planty, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, NULL },
    { 0x08u, 0x81CB06u, enemy_launch_octopus_torpedo, { 0x00u, 0x01u, 0x02u, 0x03u }, prepare_enemy_launch_octopus_torpedo, nudge_enemy_launch_octopus_torpedo },
    { 0x0Bu, 0x81D033u, enemy_axe_max, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_axe_max, nudge_enemy_axe_max },
    { 0x0Eu, 0x8295A4u, enemy_flame_mammoth_trunk, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_flame_mammoth_trunk, nudge_enemy_flame_mammoth_trunk },
    { 0x0Fu, 0x829689u, enemy_crusher, { 0x00u, 0x00u, 0x00u, 0x00u }, add_same_type, nudge_enemy_crusher },
    { 0x10u, 0x81D2DFu, enemy_sine_faller, { 0x00u, 0x01u, 0x00u, 0x01u }, prepare_enemy_sine_faller, nudge_enemy_sine_faller },
    { 0x12u, 0x81DCD0u, enemy_road_attacker_car, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_road_attacker_car, nudge_enemy_road_attacker_car },
    { 0x13u, 0x8299A6u, enemy_dodge_blaster, { 0x00u, 0x40u, 0x00u, 0x40u }, NULL, nudge_enemy_dodge_blaster },
    { 0x16u, 0x879794u, enemy_turn_cannon_platform, { 0x00u, 0x01u, 0x80u, 0x81u }, prepare_enemy_turn_cannon_platform, nudge_enemy_turn_cannon_platform },
    { 0x17u, 0x879944u, enemy_turn_cannon, { 0x00u, 0x01u, 0x80u, 0x81u }, prepare_child, nudge_enemy_turn_cannon },
    { 0x18u, 0x83BBD2u, enemy_falling_rock, { 0x00u, 0x01u, 0x00u, 0x00u }, prepare_enemy_falling_rock, nudge_enemy_falling_rock, 240u },
    { 0x19u, 0x829F52u, enemy_bomb_been, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_bomb_been, nudge_enemy_bomb_been },
    { 0x1Bu, 0x82A0E5u, enemy_death_rogumer_arm, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_spawned_child, NULL },
    { 0x1Cu, 0x82A190u, enemy_sea_attacker, { 0x00u, 0x01u, 0x00u, 0x01u }, prepare_enemy_sea_attacker, nudge_enemy_sea_attacker },
    { 0x1Eu, 0x82A7DBu, enemy_mad_pecker, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_mad_pecker, nudge_enemy_mad_pecker, 80u },
    { 0x1Fu, 0x82A990u, enemy_creeper, { 0x00u, 0x01u, 0x02u, 0x03u }, NULL, nudge_enemy_creeper },
    { 0x25u, 0x82C734u, enemy_utuboros_tail, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_utuboros_tail, nudge_enemy_utuboros_tail, 0u },
    { 0x29u, 0x82D9EFu, enemy_gun_volt, { 0x00u, 0x80u, 0x00u, 0x80u }, NULL, nudge_enemy_gun_volt, 0u },
    { 0x2Eu, 0x83C387u, enemy_metall_c15, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_metall_c15, 80u },
    { 0x30u, 0x83CE03u, enemy_dig_labour, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_dig_labour, 0u },
    { 0x34u, 0x83D85Cu, enemy_crag_man, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_crag_man, 80u },
    { 0x35u, 0x83DB9Bu, enemy_metal_wing, { 0x00u, 0x80u, 0x00u, 0x80u }, prepare_enemy_metal_wing, nudge_enemy_metal_wing, 80u },
    { 0x36u, 0x83DD67u, enemy_jamminger, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_jamminger, 0u },
    { 0x38u, 0x83DF7Fu, enemy_flamer, { 0x00u, 0x01u, 0x80u, 0x02u }, prepare_enemy_flamer, nudge_enemy_flamer, 80u },
    { 0x39u, 0x83E1BCu, enemy_factory_press, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_factory_press, 80u },
    { 0x3Bu, 0x87A9DFu, enemy_ladder_yadder, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_ladder_yadder, 0u },
    { 0x3Cu, 0x87ABA3u, enemy_dialogue_portrait, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_dialogue_portrait, nudge_enemy_dialogue_portrait, 80u },
    { 0x3Du, 0x87ADD8u, enemy_tower_elevator, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_tower_elevator, nudge_enemy_tower_elevator, 0u },
    { 0x3Eu, 0x87AF5Du, enemy_tombot_hive, { 0x00u, 0x01u, 0x02u, 0x03u }, prepare_enemy_tombot_hive, nudge_enemy_tombot_hive, 80u },
    { 0x3Fu, 0x87B216u, enemy_slide_cannon, { 0x00u, 0x01u, 0x00u, 0x01u }, prepare_enemy_slide_cannon, nudge_enemy_slide_cannon, 0u },
    { 0x40u, 0x87B443u, enemy_spring_launcher, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_spring_launcher, 80u },
    { 0x41u, 0x87B542u, enemy_breakable_window, { 0x00u, 0x01u, 0x80u, 0x80u }, prepare_enemy_breakable_window, nudge_enemy_breakable_window, 80u },
    { 0x42u, 0x87B808u, enemy_sensor_beam_emitter, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_sensor_beam_emitter, nudge_enemy_sensor_beam_emitter, 0u },
    { 0x43u, 0x87B91Cu, enemy_sensor_beam, { 0x00u, 0x20u, 0x00u, 0x20u }, prepare_enemy_sensor_beam, NULL, 80u },
    { 0x44u, 0x87BA72u, enemy_sensor_turret, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_sensor_turret, 0u },
    { 0x45u, 0x87BBBEu, enemy_travelling_spark, { 0x01u, 0x02u, 0x04u, 0x08u }, prepare_enemy_travelling_spark, nudge_enemy_travelling_spark, 0u },
    { 0x46u, 0x87BC8Bu, enemy_exploding_structure, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_exploding_structure, nudge_enemy_exploding_structure, 0u },
    { 0x47u, 0x87BD70u, enemy_fire_plume, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_fire_plume, nudge_enemy_fire_plume, 0u },
    { 0x48u, 0x87C07Au, enemy_storm_eagle_platform, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_storm_eagle_platform, nudge_enemy_storm_eagle_platform, 80u },
    { 0x4Au, 0x87C70Au, enemy_explosion, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_explosion, NULL, 0u },
    { 0x4Bu, 0x87C75Eu, enemy_cruiziler_mine, { 0x00u, 0x01u, 0x02u, 0x03u }, NULL, nudge_enemy_cruiziler_mine, 80u },
    { 0x4Cu, 0x87C994u, enemy_leaking_pipe, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_leaking_pipe, 0u },
    { 0x4Eu, 0x87D012u, enemy_armor_part, { 0x00u, 0x01u, 0x02u, 0x03u }, prepare_enemy_armor_part, NULL, 0u },
    { 0x4Fu, 0x87D119u, enemy_rolling_gabyoall, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_rolling_gabyoall, 0u },
    { 0x50u, 0x87D3AFu, enemy_deck_cannon, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_deck_cannon, 0u },
    { 0x51u, 0x87D607u, enemy_ray_bit, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_ray_bit, 80u },
    { 0x53u, 0x87DE93u, enemy_snow_shooter, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_snow_shooter, 0u },
    { 0x54u, 0x87E037u, enemy_snowball, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_snowball, nudge_enemy_snowball, 80u },
    { 0x55u, 0x87E23Au, enemy_storm_eagle_egg, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_storm_eagle_egg, NULL, 0u },
    { 0x56u, 0x87E2B9u, enemy_storm_eagle_chick, { 0x00u, 0x01u, 0x02u, 0x03u }, NULL, NULL, 0u },
    { 0x57u, 0x87E354u, enemy_tombot_dome, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_tombot_dome, 0u },
    { 0x58u, 0x87E547u, enemy_lift_cannon, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_lift_cannon, nudge_enemy_lift_cannon, 0u },
    { 0x59u, 0x87E7D4u, enemy_lift_cannon_platform, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_lift_cannon_platform, 80u },
    { 0x5Au, 0x87EB09u, enemy_lift_cannon_pillar, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_lift_cannon_pillar, nudge_enemy_lift_cannon_pillar, 0u },
    { 0x5Bu, 0x87EBFEu, enemy_mega_tortoise, { 0x00u, 0x01u, 0x40u, 0x41u }, NULL, nudge_enemy_mega_tortoise, 0u },
    { 0x5Cu, 0x88A793u, enemy_dr_light_hologram, { 0x00u, 0x00u, 0x00u, 0x01u }, prepare_enemy_dr_light_hologram, nudge_enemy_dr_light_hologram, 120u },
    { 0x5Fu, 0x88B216u, enemy_rangda_bangda_nose, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_rangda_bangda_nose, 80u },
    { 0x60u, 0x88B452u, enemy_rangda_bangda_walls, { 0x00u, 0x01u, 0x00u, 0x01u }, prepare_enemy_rangda_bangda_walls, nudge_enemy_rangda_bangda_walls, 80u },
    { 0x64u, 0x87ED8Du, enemy_vile_room_cage, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_enemy_vile_room_cage, nudge_enemy_vile_room_cage, 0u },
    { 0x68u, 0x88D8A9u, enemy_creeper_spawner, { 0x00u, 0x40u, 0x00u, 0x40u }, NULL, nudge_enemy_creeper_spawner, 0u },
    { 0x6Au, 0x88D942u, enemy_shaft_creeper, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_enemy_shaft_creeper, 80u },
    { 0x02u, 0x81B516u, boss_chill_penguin, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_boss, nudge_boss_chill_penguin, 250u, "boss_chill_penguin", 0u },
    { 0x06u, 0x81BB81u, enemy_shot_chill_penguin_ice, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_penguin_shot, nudge_penguin_shot, 200u, "boss_chill_penguin", 0x1428u },
    { 0x1Au, 0x81BC85u, enemy_shot_ice_breath, { 0x00u, 0x01u, 0x01u, 0x01u }, prepare_penguin_shot, nudge_penguin_shot, 200u, "boss_chill_penguin", 0x1428u },
    { 0x08u, 0x81BE1Bu, effect_ice, { 0x00u, 0x00u, 0x00u, 0x01u }, prepare_penguin_shot, nudge_player_ice, 80u, "boss_chill_penguin", 0x1928u },
    { 0x07u, 0x81C433u, boss_launch_octopus, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_boss, nudge_boss_launch_octopus, 300u, "boss_launch_octopus", 0u },
    { 0x63u, 0x82DB7Du, boss_bospider, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_boss, nudge_boss_bospider, 160u, "boss_bospider", 0u },
    { 0x00u, 0x81A13Du, armor_part_overlay_update, { 0x00u, 0x01u, 0x02u, 0x01u }, NULL, NULL, 0u, "player_overlays", 0x0C38u },
    { 0x01u, 0x81A16Du, shot_effect_trail, { 0x00u, 0x01u, 0x02u, 0x03u }, prepare_trail, nudge_trail, 0u, "player_overlays", 0x0C98u },
    { 0x02u, 0x81A1BFu, charge_effect_update, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_charge_effect, 0u, "player_overlays", 0x0C98u },
    { 0x35u, 0x86E3A0u, effect_fire_plume_ember, { 0x00u, 0x04u, 0x06u, 0x02u }, prepare_effect_fire_plume_ember, NULL, 0u, "obj_1928_bank_06", 0x1928u },
    { 0x0Bu, 0x81FF22u, trigger_checkpoint, { 0x00u, 0x00u, 0x00u, 0x00u }, prepare_trigger_checkpoint, nudge_trigger_checkpoint, 0u, "obj_1d08_leftovers", 0x1D18u },
    { 0x0Du, 0x88EBEEu, trigger_background_slide, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_trigger_background_slide, 0u, "obj_1d08_leftovers", 0x1D18u },
    { 0x1Cu, 0x83FEA0u, trigger_scrap_robo_spawner, { 0x00u, 0x01u, 0x02u, 0x03u }, NULL, nudge_trigger_scrap_robo_spawner, 0u, "obj_1d08_leftovers", 0x1D18u },
    { 0x21u, 0x87FDC7u, trigger_darkness, { 0x00u, 0x01u, 0x00u, 0x01u }, NULL, nudge_trigger_darkness, 0u, "obj_1d08_leftovers", 0x1D18u },
    { 0x22u, 0x82FF63u, trigger_palette_steps, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_trigger_palette_steps, 0u, "obj_1d08_leftovers", 0x1D18u },
    { 0x3Du, 0x80A94Bu, effect_opening_window, { 0x00u, 0x00u, 0x00u, 0x00u }, NULL, nudge_opening_window, 0u, "obj_1928_bank_00", 0x1928u },
    { 0x40u, 0x80AB42u, effect_weapon_get_particle, { 0x00u, 0x05u, 0x0Au, 0x0Fu }, NULL, NULL, 0u, "obj_1928_bank_00", 0x1928u },
};

static bool test_enemy_runs(Snes *snes, const uint8_t *rom, size_t rom_size, const char *only) {
    bool ok = true;
    for (size_t i = 0; i < sizeof(enemy_runs) / sizeof(enemy_runs[0]); i++) {
        uint32_t checks = 0;
        const char *file = enemy_runs[i].file;
        bool chosen = !only || (file ? strcmp(only, file) == 0 : (strlen(only) == 2u && strtoul(only, NULL, 16) == enemy_runs[i].type));
        if (!chosen || !in_part()) {
            continue;
        }
        if (!verify_enemy_run(snes, rom, rom_size, &enemy_runs[i], enemy_runs[i].plays ? enemy_runs[i].plays : 40u, &checks)) {
            ok = false;
        }
        printf("enemy_run%s%s_%02X: %u frames compared\n", file ? "_" : "", file ? file : "", (unsigned)enemy_runs[i].type, (unsigned)checks);
    }
    return ok;
}
