#include "mmx_routines.h"

static void armor_spawn_debris_loop(MmxState *s, uint16_t count) {
    for (int32_t y = (int32_t)count; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        mmx_wram_w8(s, x, (uint8_t)(mmx_wram_r8(s, x) + 1u));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x2Bu);
        uint8_t p = mmx_wram_r8(s, WRAM_SCRATCH);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), p);
        mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(p + 1u));
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), (uint8_t)(mmx_dp_r8(s, ARMOR_FACING) | 0x30u));
        mmx_wram_w8(s, (uint16_t)(x + 0x1Fu), 0u);
        mmx_wram_w8(s, (uint16_t)(x + 0x1Eu), 0x30u);
        mmx_wram_w16(s, (uint16_t)(x + 0x0Cu), 0u);
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_dp_r16(s, OBJ_Y_POS));
        prng_next(s);
        uint16_t idx = (uint16_t)(s->a & 0x0006u);
        mmx_wram_w16(s, (uint16_t)(x + 0x1Au), mmx_rom_r16(s, s->db, (uint16_t)(0xCF51u + idx)));
        prng_next(s);
        idx = (uint16_t)(s->a & 0x0006u);
        mmx_wram_w16(s, (uint16_t)(x + 0x1Cu), mmx_rom_r16(s, s->db, (uint16_t)(0xCF59u + idx)));
    }
    s->x8 = true;
}

void armor_spawn_small_debris(MmxState *s) {
    mmx_wram_w8(s, WRAM_SCRATCH, 0x12u);
    armor_spawn_debris_loop(s, 1u);
}

void armor_spawn_wreck_debris(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x21u);
    apu_queue_sound_at_object_long(s);
    mmx_wram_w8(s, WRAM_SCRATCH, 0x08u);
    armor_spawn_debris_loop(s, 9u);
}

void armor_spawn_large_debris(MmxState *s) {
    for (int32_t y = 7; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        mmx_wram_w8(s, x, (uint8_t)(mmx_wram_r8(s, x) + 1u));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x2Bu);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), (uint8_t)(((uint8_t)y & 0x03u) + 0x0Eu));
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, (uint16_t)(x + 0x1Fu), 0u);
        mmx_wram_w8(s, (uint16_t)(x + 0x1Eu), 0x30u);
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_dp_r16(s, OBJ_Y_POS));
        prng_next(s);
        uint16_t idx = (uint16_t)(s->a & 0x0006u);
        mmx_wram_w16(s, (uint16_t)(x + 0x1Au), mmx_rom_r16(s, s->db, (uint16_t)(0xCF61u + idx)));
        prng_next(s);
        idx = (uint16_t)(s->a & 0x0006u);
        mmx_wram_w16(s, (uint16_t)(x + 0x1Cu), mmx_rom_r16(s, s->db, (uint16_t)(0xCF69u + idx)));
    }
    s->x8 = true;
}

void armor_spawn_obj_1928_2c(MmxState *s) {
    mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(s->a & 0xFFu));
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        mmx_wram_w8(s, x, (uint8_t)(mmx_wram_r8(s, x) + 1u));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x2Cu);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), mmx_wram_r8(s, WRAM_SCRATCH));
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, ARMOR_FACING)));
        s->a = s->dp;
        mmx_wram_w16(s, (uint16_t)(x + 0x0Cu), s->dp);
    }
    s->x8 = true;
}

void armor_spawn_obj_1928_10(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        mmx_wram_w8(s, x, (uint8_t)(mmx_wram_r8(s, x) + 1u));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x10u);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, ARMOR_FACING)));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0x0Bu);
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_dp_r16(s, OBJ_Y_POS));
        s->a = mmx_dp_r16(s, OBJ_Y_POS);
    }
    s->x8 = true;
}

void armor_test_tile_11_below(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, 0u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x22u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) == 0x11u) {
        s->z = true;
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x10u);
    object_probe_tile_long(s);
    s->z = ((s->a & 0xFFu) == 0x11u);
}

void armor_spawn_effect_pair(MmxState *s) {
    armor_test_tile_11_below(s);
    if (s->z) {
        return;
    }
    for (int32_t y = 1; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        mmx_wram_w8(s, x, (uint8_t)(mmx_wram_r8(s, x) + 1u));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x09u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0u);
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0020u));
        prng_next(s);
        uint16_t dx = (uint16_t)((s->a & 0x0007u) + 0x0008u);
        if (y != 1) {
            dx = (uint16_t)(0u - dx);
        }
        uint16_t px = (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), px);
        s->a = px;
    }
    s->x8 = true;
}

void armor_spawn_effect_trail(MmxState *s) {
    armor_test_tile_11_below(s);
    if (s->z) {
        return;
    }
    if (mmx_dp_r8(s, ARMOR_EFFECT_COUNT) < 0x04u && (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) == 0u) {
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t x = s->x;
            mmx_dp_w8(s, ARMOR_EFFECT_COUNT, (uint8_t)(mmx_dp_r8(s, ARMOR_EFFECT_COUNT) + 1u));
            mmx_wram_w8(s, x, (uint8_t)(mmx_wram_r8(s, x) + 1u));
            mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x09u);
            mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0u);
            mmx_wram_w16(s, (uint16_t)(x + 0x08u), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0020u));
            uint16_t px = mmx_dp_r16(s, OBJ_X_POS);
            mmx_wram_w16(s, (uint16_t)(x + 0x05u), px);
            s->a = px;
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void object_set_sub_state(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(s->a & 0xFFu));
    mmx_dp_w8(s, 0x03u, 0u);
}

void ride_armor_set_player_anim(MmxState *s) {
    mmx_wram_w8(s, 0x0C23u, (uint8_t)(s->a & 0xFFu));
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0u);
}

void ride_armor_test_exit_input(MmxState *s) {
    if ((mmx_dp_r8(s, RIDE_ARMOR_PAD_HELD + 1u) & 0x08u) == 0u) {
        s->z = true;
        return;
    }
    s->z = ((mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED + 1u) & 0x80u) == 0u);
}

void ride_armor_set_walk_speed(MmxState *s) {
    uint16_t spd = ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) != 0u) ? 0x0178u : 0xFE88u;
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
    s->a = spd;
}

void ride_armor_face_from_pad(MmxState *s) {
    uint8_t pad = mmx_dp_r8(s, RIDE_ARMOR_PAD_HELD + 1u);
    if ((pad & 0x02u) != 0u) {
        mmx_dp_w8(s, ARMOR_FACING, 0u);
        s->z = false;
        return;
    }
    if ((pad & 0x01u) != 0u) {
        mmx_dp_w8(s, ARMOR_FACING, 0x40u);
        s->z = false;
        return;
    }
    s->z = true;
}

void ride_armor_walk_from_pad(MmxState *s) {
    ride_armor_face_from_pad(s);
    if (!s->z) {
        uint16_t spd = mmx_dp_r16(s, 0x34u);
        if ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) == 0u) {
            spd = (uint16_t)(0u - spd);
        }
        mmx_dp_w16(s, OBJ_X_SPEED, spd);
        s->a = spd;
    }
}

void ride_armor_set_x_speed_from_pad(MmxState *s) {
    uint8_t d = (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_PAD_HELD + 1u) & 0x03u);
    if (d == 0u) {
        return;
    }
    uint16_t spd = mmx_dp_r16(s, 0x34u);
    if (d != 0x01u) {
        spd = (uint16_t)(0u - spd);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
    s->a = spd;
}

void ride_armor_sync_player_pos(MmxState *s) {
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_wram_w8(s, WRAM_PLAYER_FACING, mmx_dp_r8(s, ARMOR_FACING));
}

void ride_armor_test_sub_state_2_4_a(MmxState *s) {
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    s->z = (sub == 0x02u || sub == 0x04u || sub == 0x0Au);
}

void ride_armor_double_tap_dash(MmxState *s) {
    uint8_t fl = mmx_dp_r8(s, RIDE_ARMOR_FLAGS);
    if ((fl & 0x82u) != 0u) {
        return;
    }
    if (mmx_dp_r8(s, 0x10u) == 0u) {
        uint8_t d = (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED + 1u) & 0x03u);
        if (d != 0u) {
            mmx_dp_w8(s, RIDE_ARMOR_TAP_DIR, d);
            mmx_dp_w8(s, 0x10u, 1u);
            mmx_dp_w8(s, RIDE_ARMOR_TAP_TIMER, 0x0Cu);
        }
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_TAP_DIR) & mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED + 1u)) != 0u) {
        ride_armor_test_sub_state_2_4_a(s);
        if (s->z) {
            mmx_dp_w8(s, RIDE_ARMOR_FLAGS, (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & ~0x08u));
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Eu);
            object_set_sub_state(s);
            return;
        }
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_TAP_TIMER) - 1u);
    mmx_dp_w8(s, RIDE_ARMOR_TAP_TIMER, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x10u, 0u);
    }
}

void ride_armor_test_dash_button(MmxState *s) {
    uint8_t fl = mmx_dp_r8(s, RIDE_ARMOR_FLAGS);
    if ((fl & 0x82u) != 0u) {
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED) & 0x80u) == 0u) {
        return;
    }
    ride_armor_test_sub_state_2_4_a(s);
    if (!s->z) {
        return;
    }
    mmx_dp_w8(s, RIDE_ARMOR_FLAGS, (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_FLAGS) | 0x08u));
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Eu);
    object_set_sub_state(s);
}

void ride_armor_flash_player(MmxState *s) {
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x40u) == 0u) {
        return;
    }
    uint8_t t = mmx_dp_r8(s, 0x26u);
    if (t == 0u) {
        return;
    }
    mmx_wram_w8(s, 0x0BB6u, 0x01u);
    if ((t & 0x01u) != 0u) {
        mmx_wram_w8(s, 0x0BB6u, 0u);
    }
}

void ride_armor_tick_self_destruct(MmxState *s) {
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x80u) == 0u) {
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x32u) - 1u);
    mmx_dp_w8(s, 0x32u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
    uint8_t c = mmx_dp_r8(s, 0x47u);
    mmx_dp_w8(s, 0x32u, c);
    c--;
    mmx_dp_w8(s, 0x47u, c);
    if (c == 0u) {
        mmx_dp_w8(s, RIDE_ARMOR_DESTROY_STEP, 0x02u);
    }
}

void ride_armor_eject_player(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x06u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0u);
    mmx_wram_w8(s, 0x0C0Cu, 0u);
    mmx_wram_w8(s, 0x0C24u, 0u);
    mmx_wram_w8(s, 0x0BB6u, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 16u, 0x5Du);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 48u, 0x5Du);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 80u, 0x5Du);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 1u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 33u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 65u, 0u);
    uint16_t run_spd = (mmx_dp_r16(s, 0x34u) == 0x0178u) ? 0x0178u : 0x0375u;
    mmx_wram_w16(s, 0x0C04u, run_spd);
    mmx_wram_w16(s, WRAM_PLAYER_X_SPEED, 0u);
    mmx_wram_w16(s, WRAM_PLAYER_Y_SPEED, 0x0553u);
    mmx_wram_w16(s, 0x0BC8u, 0xA552u);
    mmx_wram_w16(s, 0x0BD9u, 0xA597u);
    s->a = 0xA597u;
    uint8_t anim = ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x01u) != 0u) ? 0x18u : 0x00u;
    mmx_wram_w8(s, 0x0BBEu, anim);
    mmx_wram_w8(s, 0x0BC7u, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_GRAVITY, 0x40u);
    mmx_dp_w8(s, RIDE_ARMOR_FLAGS, (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & ~0x40u));
}

void ride_armor_mount_player(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x2Cu);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x2Cu);
    mmx_wram_w8(s, 0x0C0Cu, 0x2Cu);
    mmx_wram_w8(s, 0x0C24u, 0x2Cu);
    mmx_wram_w8(s, WRAM_PLAYER_CHARGE_STATE, 0u);
    mmx_wram_w8(s, WRAM_CHARGE_LEVEL, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_HIT_RECOVERY_TIMER, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_TERRAIN_FLAGS, 0u);
    mmx_wram_w8(s, 0x0BB6u, 0x01u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x17u);
    apu_queue_sound_long(s);
    uint8_t anim = ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x01u) != 0u) ? 0x6Bu : 0x6Au;
    mmx_wram_w8(s, 0x0BBEu, anim);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 16u, 0x6Cu);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 48u, 0x6Cu);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 80u, 0x6Cu);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 1u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 33u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 65u, 0u);
    uint16_t pal = (uint16_t)(mmx_wram_r8(s, WRAM_PLAYER_WEAPON) + 0x0100u);
    s->a = pal;
    s->y = pal;
    s->m8 = false;
    s->x8 = false;
    palette_load_set(s);
    mmx_wram_w16(s, 0x0BD9u, 0xA8A5u);
    mmx_wram_w16(s, 0x0BC8u, 0xBB56u);
    s->a = 0xBB56u;
    s->m8 = true;
    s->x8 = true;
    mmx_dp_w8(s, RIDE_ARMOR_FLAGS, (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_FLAGS) | 0x40u));
    ride_armor_sync_player_pos(s);
}

void ride_armor_destroy_nop(MmxState *s) {
    (void)s;
}

void ride_armor_destroy_init(MmxState *s) {
    mmx_dp_w8(s, RIDE_ARMOR_DESTROY_STEP, 0x04u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 73u) | mmx_dp_r8(s, ARMOR_FACING)));
    mmx_dp_w8(s, 0x26u, 0xFFu);
    uint8_t off = 0x0Du;
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x40u) != 0u) {
        ride_armor_eject_player(s);
        off = 0x00u;
    }
    mmx_dp_w8(s, 0x10u, off);
    mmx_dp_w8(s, RIDE_ARMOR_FLAGS, (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_FLAGS) | 0x04u));
    mmx_dp_w8(s, 0x2Cu, 0x1Eu);
    armor_spawn_wreck_debris(s);
    armor_spawn_large_debris(s);
}

void ride_armor_destroy_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x2Cu) - 1u);
    mmx_dp_w8(s, 0x2Cu, t);
    if (t == 0u) {
        object_spawn_effect_here(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    uint16_t off = mmx_dp_r8(s, 0x10u);
    if ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) != 0u) {
        off = (uint16_t)(0u - off);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(off - 0x000Du));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x001Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x001Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x07u);
    object_test_out_of_range(s);
    if (!s->c) {
        object_spawn_effect_random(s);
    }
}

void ride_armor_destroy_step(MmxState *s) {
    switch (mmx_dp_r8(s, RIDE_ARMOR_DESTROY_STEP)) {
        case 0u: ride_armor_destroy_nop(s); break;
        case 2u: ride_armor_destroy_init(s); break;
        case 4u: ride_armor_destroy_wait(s); break;
        default: break;
    }
}

void ride_armor_knockback_nop(MmxState *s) {
    (void)s;
}

void ride_armor_knockback_init(MmxState *s) {
    mmx_dp_w8(s, RIDE_ARMOR_KNOCKBACK_STEP, 0x04u);
    mmx_dp_w16(s, 0x41u, mmx_dp_r16(s, OBJ_X_SPEED));
    mmx_dp_w16(s, 0x43u, mmx_dp_r16(s, OBJ_Y_SPEED));
    mmx_dp_w16(s, 0x45u, mmx_dp_r16(s, OBJ_GRAVITY));
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)((uint16_t)mmx_dp_r8(s, 0x3Fu) << 8));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x4040u);
    mmx_dp_w8(s, ARMOR_EFFECT_COUNT, 0u);
}

void ride_armor_knockback_slide(MmxState *s) {
    if ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) != 0u) {
        object_apply_accel_down_right(s);
    } else {
        object_apply_accel_down_left(s);
    }
    uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
    if ((vx & 0x8000u) != 0u) {
        vx = (uint16_t)(0u - vx);
    }
    if (vx < 0x0040u) {
        mmx_dp_w8(s, RIDE_ARMOR_FLAGS, (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & ~0x02u));
        mmx_dp_w8(s, RIDE_ARMOR_KNOCKBACK_STEP, 0u);
        mmx_dp_w16(s, OBJ_X_SPEED, mmx_dp_r16(s, 0x41u));
        mmx_dp_w16(s, OBJ_GRAVITY, mmx_dp_r16(s, 0x45u));
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        armor_spawn_effect_trail(s);
    }
}

void ride_armor_knockback_step(MmxState *s) {
    switch (mmx_dp_r8(s, RIDE_ARMOR_KNOCKBACK_STEP)) {
        case 0u: ride_armor_knockback_nop(s); break;
        case 2u: ride_armor_knockback_init(s); break;
        case 4u: ride_armor_knockback_slide(s); break;
        default: break;
    }
}

void ride_armor_spawn_player_shot(MmxState *s) {
    mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(s->a & 0xFFu));
    player_shot_table_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        mmx_wram_w8(s, x, (uint8_t)(mmx_wram_r8(s, x) + 1u));
        uint8_t t = mmx_wram_r8(s, WRAM_SCRATCH);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), t);
        s->a = (uint16_t)((s->a & 0xFF00u) | t);
    }
    s->x8 = true;
}

void ride_armor_test_out_of_range(MmxState *s) {
    uint16_t dx = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X)) + 0x0080u);
    s->a = dx;
    if (dx >= 0x0200u) {
        s->c = true;
        return;
    }
    uint16_t dy = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y)) + 0x0080u);
    s->a = dy;
    s->c = (dy >= 0x01E0u);
}

void ride_armor_test_move_held(MmxState *s) {
    uint8_t facing_right = (mmx_dp_r8(s, ARMOR_FACING) & 0x40u) != 0u;
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x08u) == 0u) {
        uint8_t mask = facing_right ? 0x01u : 0x02u;
        s->z = ((mmx_dp_r8(s, RIDE_ARMOR_PAD_HELD + 1u) & mask) == 0u);
        return;
    }
    uint8_t opp = facing_right ? 0x02u : 0x01u;
    if ((mmx_dp_r8(s, RIDE_ARMOR_PAD_HELD + 1u) & opp) != 0u) {
        s->z = true;
        return;
    }
    s->z = ((mmx_dp_r8(s, RIDE_ARMOR_PAD_HELD) & 0x80u) == 0u);
}

void ride_armor_sub_empty(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xBB4Cu);
        s->a = 0xBB09u;
        object_anim_start(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x82u) != 0u) {
        return;
    }
    s->x8 = false;
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    s->x8 = true;
    if (!s->c) {
        return;
    }
    if ((mmx_wram_r8(s, WRAM_COPY_CHECK_STATE_COUNT) & 0x80u) != 0u) {
        return;
    }
    if (mmx_wram_r8(s, WRAM_STAGE_EXIT) != 0u) {
        return;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x14u);
    mmx_dp_w8(s, 0x03u, 0u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBB42u);
    s->a = 0xBB09u;
    ride_armor_set_player_anim(s);
    ride_armor_mount_player(s);
}

void ride_armor_sub_stand(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x34u, 0x78u);
        mmx_dp_w8(s, 0x35u, 0x01u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        ride_armor_set_player_anim(s);
        object_anim_start(s);
    }
    ride_armor_test_exit_input(s);
    if (!s->z) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x16u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x82u) != 0u) {
        return;
    }
    ride_armor_face_from_pad(s);
    if (!s->z) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_set_sub_state(s);
        return;
    }
    uint8_t pressed = mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED + 1u);
    if ((pressed & 0x80u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
        object_set_sub_state(s);
        return;
    }
    if ((pressed & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
        object_set_sub_state(s);
    }
}

void ride_armor_sub_walk(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x34u, 0x78u);
        mmx_dp_w8(s, 0x35u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        ride_armor_set_player_anim(s);
        object_anim_start(s);
    }
    ride_armor_test_exit_input(s);
    if (!s->z) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x16u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x02u) == 0u) {
        ride_armor_face_from_pad(s);
        if (s->z) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
            object_set_sub_state(s);
            return;
        }
        uint8_t pressed = mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED + 1u);
        if ((pressed & 0x80u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
            object_set_sub_state(s);
            return;
        }
        if ((pressed & 0x40u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
            object_set_sub_state(s);
            return;
        }
        ride_armor_set_walk_speed(s);
        object_apply_speed_x(s);
    }
    object_anim_advance(s);
    uint8_t af = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x03u);
    if (af != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(af | 0x38u));
        apu_queue_sound_long(s);
    }
}

void ride_armor_sub_punch(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x19u);
        ride_armor_spawn_player_shot(s);
        mmx_wram_w8(s, WRAM_SHOT_FIRED_TYPE, (uint8_t)((s->a & 0xFFu) + 1u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        ride_armor_set_player_anim(s);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void ride_armor_sub_jump(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0553u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
        s->a = 0x000Cu;
        armor_spawn_obj_1928_2c(s);
        mmx_dp_w8(s, 0x2Fu, (uint8_t)(mmx_dp_r8(s, 0x2Fu) + 1u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x38u);
        apu_queue_sound_long(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        ride_armor_set_player_anim(s);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED + 1u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
        object_set_sub_state(s);
        return;
    }
    ride_armor_test_exit_input(s);
    if (!s->z) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x16u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x02u) != 0u) {
        return;
    }
    mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    ride_armor_walk_from_pad(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x08u) != 0u ||
        (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u ||
        (mmx_dp_r8(s, RIDE_ARMOR_PAD_HELD + 1u) & 0x80u) == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
        object_set_sub_state(s);
        return;
    }
    object_apply_accel_down_left(s);
}

void ride_armor_sub_land(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x2Fu, 0u);
        mmx_dp_w8(s, 0x34u, 0x78u);
        mmx_dp_w8(s, 0x35u, 0x01u);
        s->x = 0x02u;
        s->y = 0x01u;
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
        camera_shake_y_start_at(s);
        armor_spawn_obj_1928_10(s);
        armor_spawn_effect_pair(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x39u);
        apu_queue_sound_long(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        ride_armor_set_player_anim(s);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, (uint8_t)(mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) | 0x04u));
    }
    ride_armor_test_exit_input(s);
    if (!s->z) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x16u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x82u) == 0u) {
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
            object_set_sub_state(s);
            return;
        }
        if ((mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED + 1u) & 0x40u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
            object_set_sub_state(s);
            return;
        }
        ride_armor_face_from_pad(s);
        if (!s->z) {
            ride_armor_set_walk_speed(s);
            object_apply_speed_x(s);
        }
    }
    object_anim_advance(s);
}

void ride_armor_sub_air_punch(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x19u);
        ride_armor_spawn_player_shot(s);
        mmx_wram_w8(s, WRAM_SHOT_FIRED_TYPE, (uint8_t)((s->a & 0xFFu) + 1u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
        ride_armor_set_player_anim(s);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x02u) == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        ride_armor_set_x_speed_from_pad(s);
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x08u) != 0u ||
            ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) == 0u &&
             (mmx_dp_r8(s, RIDE_ARMOR_PAD_HELD + 1u) & 0x80u) == 0u)) {
            mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        }
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
            uint8_t next = ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) ? 0x18u : 0x08u;
            mmx_dp_w8(s, OBJ_SUB_STATE, next);
            return;
        }
        if (((uint16_t)(0xFA80u - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
            mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA80u);
        }
        object_apply_accel_down_left(s);
    }
    object_anim_advance(s);
}

void ride_armor_sub_dash(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w16(s, 0x34u, 0x0400u);
        uint16_t vx = ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) != 0u) ? 0x0400u : 0xFC00u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        s->a = vx;
        mmx_dp_w8(s, ARMOR_EFFECT_COUNT, 0u);
        mmx_dp_w8(s, 0x2Cu, 0x40u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x3Bu);
        apu_queue_sound_long(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
        ride_armor_set_player_anim(s);
        object_anim_start(s);
    }
    armor_spawn_effect_trail(s);
    ride_armor_test_exit_input(s);
    if (!s->z) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x16u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x02u) == 0u) {
        uint8_t pressed = mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED + 1u);
        if ((pressed & 0x80u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
            object_set_sub_state(s);
            return;
        }
        if ((pressed & 0x40u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x12u);
            object_set_sub_state(s);
            return;
        }
        uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
        if ((tf & 0x04u) == 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
            object_set_sub_state(s);
            return;
        }
        if ((tf & 0x03u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x10u);
            object_set_sub_state(s);
            return;
        }
        ride_armor_test_move_held(s);
        if (s->z) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x10u);
            object_set_sub_state(s);
            return;
        }
        object_apply_speed_x(s);
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x2Cu) - 1u);
        mmx_dp_w8(s, 0x2Cu, t);
        if ((t & 0x80u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x10u);
            object_set_sub_state(s);
            return;
        }
    }
    object_anim_advance(s);
}

void ride_armor_sub_crouch(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x34u, 0x78u);
        mmx_dp_w8(s, 0x35u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
        ride_armor_set_player_anim(s);
        object_anim_start(s);
    }
    ride_armor_test_exit_input(s);
    if (!s->z) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x16u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x02u) == 0u) {
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
            object_set_sub_state(s);
            return;
        }
        uint8_t pressed = mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED + 1u);
        if ((pressed & 0x80u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
            object_set_sub_state(s);
            return;
        }
        if ((pressed & 0x40u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
            object_set_sub_state(s);
            return;
        }
        if ((mmx_dp_r8(s, RIDE_ARMOR_PAD_HELD + 1u) & 0x03u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
            object_set_sub_state(s);
            return;
        }
    }
    object_anim_advance(s);
}

void ride_armor_sub_dash_punch(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Au);
        ride_armor_spawn_player_shot(s);
        mmx_wram_w8(s, WRAM_SHOT_FIRED_TYPE, (uint8_t)((s->a & 0xFFu) + 1u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
        ride_armor_set_player_anim(s);
        object_anim_start(s);
    }
    mmx_dp_w8(s, 0x2Cu, (uint8_t)(mmx_dp_r8(s, 0x2Cu) - 1u));
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x02u) == 0u) {
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u || (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
            uint8_t next = ((mmx_dp_r8(s, 0x2Cu) & 0x80u) != 0u) ? 0x10u : 0x0Eu;
            mmx_dp_w8(s, OBJ_SUB_STATE, next);
            return;
        }
        ride_armor_test_move_held(s);
        if (!s->z) {
            object_apply_speed_x(s);
        }
    }
    object_anim_advance(s);
}

void ride_armor_sub_board(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
        ride_armor_set_player_anim(s);
        object_anim_start(s);
    }
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x80u) != 0u) {
        if (mmx_dp_r8(s, 0x26u) == 0u) {
            mmx_dp_w8(s, 0x30u, 0u);
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
        return;
    }
    if ((af & 0x01u) != 0u) {
        armor_spawn_obj_1928_10(s);
    }
    object_anim_advance(s);
}

void ride_armor_exit(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, (uint8_t)(mmx_dp_r8(s, 0x30u) + 1u));
        mmx_dp_w16(s, 0x41u, 0u);
        mmx_dp_w16(s, 0x43u, 0u);
        mmx_dp_w16(s, 0x45u, 0x0040u);
        s->a = 0x0040u;
        if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x02u) == 0u) {
            mmx_dp_w16(s, OBJ_X_SPEED, 0u);
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x01DCu);
            mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
            s->a = 0x0040u;
        }
        if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x40u) != 0u) {
            if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x02u) == 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
                mmx_dp_w16(s, OBJ_GRAVITY, 0u);
            }
            ride_armor_eject_player(s);
        }
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
            object_set_sub_state(s);
            return;
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x02u) == 0u) {
        object_apply_accel_down_left(s);
    }
    object_anim_advance(s);
}

void ride_armor_sub_fall(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
        s->a = 0x0040u;
        mmx_dp_w8(s, 0x2Fu, (uint8_t)(mmx_dp_r8(s, 0x2Fu) + 1u));
        if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x40u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
            ride_armor_set_player_anim(s);
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x40u) != 0u) {
        ride_armor_test_exit_input(s);
        if (!s->z) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x16u);
            object_set_sub_state(s);
            return;
        }
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x40u) == 0u) {
            mmx_dp_w8(s, 0x2Fu, 0u);
            s->x = 0x02u;
            s->y = 0x01u;
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
            camera_shake_y_start_at(s);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x16u);
            object_set_sub_state(s);
            return;
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
        object_set_sub_state(s);
        return;
    }
    uint8_t fl = mmx_dp_r8(s, RIDE_ARMOR_FLAGS);
    if ((fl & 0x02u) == 0u) {
        if ((fl & 0x80u) == 0u && (fl & 0x40u) != 0u) {
            if ((mmx_dp_r8(s, RIDE_ARMOR_PAD_PRESSED + 1u) & 0x40u) != 0u) {
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
                object_set_sub_state(s);
                return;
            }
            mmx_dp_w16(s, OBJ_X_SPEED, 0u);
            ride_armor_walk_from_pad(s);
        }
        if (((uint16_t)(0xFA80u - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
            mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA80u);
        }
        object_apply_accel_down_left(s);
    }
    s->m8 = true;
}

void ride_armor_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ANIM, 0x4Au);
    mmx_dp_w8(s, 0x30u, 0x4Au);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 73u));
    mmx_dp_w8(s, ARMOR_HEALTH, 0x10u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x2Fu, 0u);
    mmx_dp_w8(s, RIDE_ARMOR_FLAGS, 0u);
    mmx_dp_w8(s, 0x10u, 0u);
    mmx_dp_w8(s, RIDE_ARMOR_TAP_TIMER, 0u);
    mmx_dp_w8(s, RIDE_ARMOR_TAP_DIR, 0u);
    mmx_dp_w8(s, 0x2Cu, 0u);
    mmx_dp_w8(s, 0x47u, 0u);
    mmx_dp_w8(s, 0x32u, 0u);
    mmx_dp_w8(s, 0x26u, 0u);
    mmx_dp_w8(s, RIDE_ARMOR_DESTROY_STEP, 0u);
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBB4Cu);
}

static void ride_armor_clamp_bounds(MmxState *s) {
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x40u) != 0u) {
        uint16_t max_x = (uint16_t)(mmx_wram_r16(s, 0x1E58u) + 0x0100u);
        mmx_wram_w16(s, WRAM_SCRATCH, max_x);
        if (((uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0010u) - max_x) & 0x8000u) == 0u) {
            mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_wram_r16(s, 0x1E58u) + 0x00F0u));
        }
        uint16_t min_x = mmx_wram_r16(s, 0x1E56u);
        if (((uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0010u) - min_x) & 0x8000u) != 0u) {
            mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(min_x + 0x0010u));
        }
    }
    uint16_t max_y = (uint16_t)(mmx_wram_r16(s, 0x1E5Cu) + 0x00E0u);
    mmx_wram_w16(s, WRAM_SCRATCH, max_y);
    if (((uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFE0u) - max_y) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_STATE, 0x0004u);
    }
}

void ride_armor_state_active(MmxState *s) {
    ride_armor_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 73u) | mmx_dp_r8(s, ARMOR_FACING)));
    uint8_t hp = mmx_dp_r8(s, ARMOR_HEALTH);
    if ((hp & 0x80u) != 0u) {
        if (hp == 0x80u) {
            mmx_dp_w8(s, RIDE_ARMOR_FLAGS, (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_FLAGS) | 0x80u));
            mmx_dp_w8(s, 0x47u, 0x1Eu);
            mmx_dp_w8(s, 0x32u, 0x1Eu);
            mmx_dp_w8(s, 0x26u, 0u);
            uint8_t sub = ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) ? 0x02u : 0x18u;
            s->a = (uint16_t)((s->a & 0xFF00u) | sub);
            object_set_sub_state(s);
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Du);
        armor_spawn_obj_1928_2c(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
        apu_queue_sound_long(s);
        mmx_dp_w8(s, RIDE_ARMOR_FLAGS, (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_FLAGS) | 0x02u));
        mmx_dp_w8(s, RIDE_ARMOR_KNOCKBACK_STEP, 0x02u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
    }
    uint8_t inv = mmx_dp_r8(s, 0x26u);
    if (inv != 0u) {
        inv--;
        mmx_dp_w8(s, 0x26u, inv);
        if (inv == 0u && (mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x40u) != 0u) {
            mmx_wram_w8(s, 0x0BB6u, 0x01u);
            mmx_dp_w8(s, 0x30u, 0u);
        }
    }
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x41u) == 0x41u) {
        mmx_dp_w8(s, RIDE_ARMOR_FLAGS, (uint8_t)(mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & ~0x01u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x16u);
        object_set_sub_state(s);
    }
    ride_armor_double_tap_dash(s);
    ride_armor_test_dash_button(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: ride_armor_sub_empty(s); break;
        case 0x02u: ride_armor_sub_stand(s); break;
        case 0x04u: ride_armor_sub_walk(s); break;
        case 0x06u: ride_armor_sub_punch(s); break;
        case 0x08u: ride_armor_sub_jump(s); break;
        case 0x0Au: ride_armor_sub_land(s); break;
        case 0x0Cu: ride_armor_sub_air_punch(s); break;
        case 0x0Eu: ride_armor_sub_dash(s); break;
        case 0x10u: ride_armor_sub_crouch(s); break;
        case 0x12u: ride_armor_sub_dash_punch(s); break;
        case 0x14u: ride_armor_sub_board(s); break;
        case 0x16u: ride_armor_exit(s); break;
        case 0x18u: ride_armor_sub_fall(s); break;
        default: break;
    }
    ride_armor_knockback_step(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x40u) != 0u) {
        ride_armor_sync_player_pos(s);
    }
    ride_armor_flash_player(s);
    ride_armor_tick_self_destruct(s);
    if ((mmx_dp_r8(s, RIDE_ARMOR_FLAGS) & 0x04u) == 0u && (mmx_dp_r8(s, 0x26u) & 0x01u) == 0u) {
        object_update_visibility_wide(s);
    }
    ride_armor_destroy_step(s);
    ride_armor_clamp_bounds(s);
}

void ride_armor_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void ride_armor_main(MmxState *s) {
    mmx_dp_w16(s, RIDE_ARMOR_PAD_HELD, mmx_wram_r16(s, WRAM_PLAYER_PAD_DATA));
    mmx_dp_w16(s, RIDE_ARMOR_PAD_PRESSED, mmx_wram_r16(s, WRAM_PLAYER_PAD_DATA + 4u));
    mmx_dp_w16(s, OBJ_PREV_X, mmx_dp_r16(s, OBJ_X_POS));
    uint16_t py = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_dp_w16(s, OBJ_PREV_Y, py);
    s->a = py;
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: ride_armor_state_init(s); break;
        case 2u: ride_armor_state_active(s); break;
        case 4u: ride_armor_state_delete(s); break;
        default: break;
    }
    mmx_dp_w8(s, ARMOR_HEALTH, (uint8_t)(mmx_dp_r8(s, ARMOR_HEALTH) & 0x7Fu));
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, ARMOR_FACING)));
}
