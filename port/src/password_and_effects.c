#include "mmx_routines.h"

void password_digit_update(MmxState *s) {
    if (mmx_dp_r8(s, 0x01u) == 0u) {
        mmx_dp_w8(s, 0x01u, 1u);
        mmx_dp_w8(s, 0x18u, 0u);
        mmx_dp_w8(s, 0x16u, 0x55u);
        uint16_t slot = (uint16_t)((uint16_t)(s->dp - 0x1928u) >> 5);
        s->a = slot;
        uint8_t idx = (uint8_t)(slot & 0xFFu);
        mmx_dp_w8(s, 0x0Bu, idx);
        uint8_t row = (uint8_t)(idx / 4u);
        uint8_t col = (uint8_t)(idx % 4u);
        mmx_dp_w8(s, 0x07u, row);
        mmx_dp_w8(s, 0x05u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xBD60u + col)));
        mmx_dp_w8(s, 0x06u, 0u);
        mmx_dp_w8(s, 0x08u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xBD64u + row)));
        mmx_dp_w8(s, 0x09u, 0u);
    }
    uint8_t pos = mmx_dp_r8(s, 0x0Bu);
    uint8_t val = mmx_wram_r8(s, 0x1E54u + pos);
    mmx_wram_w8(s, WRAM_SCRATCH, val);
    uint8_t tbl_idx = (uint8_t)((uint8_t)(pos << 3) + val);
    uint8_t digit = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBD6Fu + tbl_idx));
    uint8_t attr = (uint8_t)(mmx_rom_r8(s, 0x86u, (uint16_t)(0xBD67u + digit)) | 0x30u);
    mmx_dp_w8(s, 0x11u, attr);
    s->a = (uint16_t)((s->a & 0xFF00u) | digit);
    object_anim_start(s);
    object_update_visibility(s);
}

void password_digits_update_all(MmxState *s) {
    uint16_t saved_dp = s->dp;
    for (uint16_t dp = 0x1928u; dp < 0x1AA8u; dp = (uint16_t)(dp + 0x0020u)) {
        s->dp = dp;
        s->a = dp;
        password_digit_update(s);
    }
    s->dp = saved_dp;
}

void password_cursor_update(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0E68u;
    if (mmx_dp_r8(s, 0x01u) == 0u) {
        mmx_dp_w8(s, 0x01u, 1u);
        mmx_dp_w8(s, 0x18u, 0u);
        mmx_dp_w8(s, 0x16u, 0x55u);
        mmx_dp_w8(s, 0x11u, 0x34u);
        mmx_dp_w8(s, 0x04u, 0xFFu);
        mmx_dp_w8(s, 0x07u, 0xFFu);
        mmx_dp_w8(s, 0x06u, 0u);
        mmx_dp_w8(s, 0x09u, 0u);
        mmx_dp_w8(s, 0x0Bu, 0x09u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
        object_anim_start(s);
    }
    uint8_t row = mmx_wram_r8(s, 0x1E4Fu);
    if (row != mmx_dp_r8(s, 0x07u)) {
        mmx_dp_w8(s, 0x07u, row);
        if (row < 0x03u) {
            if (mmx_dp_r8(s, 0x0Bu) != 0x09u) {
                mmx_dp_w8(s, 0x0Bu, 0x09u);
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
                object_anim_start(s);
            }
            uint8_t y16 = (uint8_t)(row << 4);
            mmx_dp_w8(s, 0x08u, (uint8_t)((uint8_t)(y16 << 1) + y16 + 0x26u));
        } else {
            mmx_dp_w8(s, 0x0Bu, 0x08u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
            object_anim_start(s);
            mmx_dp_w8(s, 0x08u, (uint8_t)(((uint8_t)(row - 0x03u) << 4) + 0xABu));
        }
    }
    uint8_t col = mmx_wram_r8(s, 0x1E4Cu);
    mmx_dp_w8(s, 0x04u, col);
    if (mmx_dp_r8(s, 0x07u) < 0x03u) {
        uint8_t x16 = (uint8_t)(col << 4);
        mmx_dp_w8(s, 0x05u, (uint8_t)((uint8_t)(x16 << 1) + x16 + 0x38u));
    } else {
        mmx_dp_w8(s, 0x05u, 0x30u);
    }
    object_anim_advance(s);
    object_update_visibility(s);
    s->dp = saved_dp;
}

void password_cursor_move(MmxState *s) {
    uint8_t pad = mmx_wram_r8(s, WRAM_PAD1_PRESSED_HI);
    if ((pad & 0x08u) != 0u) {
        mmx_dp_w8(s, 0x07u, (uint8_t)(mmx_dp_r8(s, 0x07u) - 1u));
    } else if ((pad & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x07u, (uint8_t)(mmx_dp_r8(s, 0x07u) + 1u));
    }
    if ((pad & 0x02u) != 0u) {
        mmx_dp_w8(s, 0x04u, (uint8_t)(mmx_dp_r8(s, 0x04u) - 1u));
    } else if ((pad & 0x01u) != 0u) {
        mmx_dp_w8(s, 0x04u, (uint8_t)(mmx_dp_r8(s, 0x04u) + 1u));
    }
}

void password_item_test_cursor(MmxState *s) {
    uint8_t cur = (uint8_t)((uint8_t)(mmx_wram_r8(s, 0x1E4Fu) << 2) + mmx_wram_r8(s, 0x1E4Cu));
    s->z = (cur == mmx_dp_r8(s, 0x0Bu));
}

void password_item_state_init(MmxState *s) {
    uint8_t idx = (uint8_t)(s->y & 0xFFu);
    mmx_dp_w8(s, 0x0Bu, idx);
    mmx_dp_w8(s, 0x01u, 0x02u);
    mmx_dp_w8(s, 0x18u, 0x30u);
    prng_next(s);
    mmx_dp_w8(s, 0x11u, (uint8_t)(((uint8_t)(s->a & 0xFFu) & 0x40u) | 0x38u));
    mmx_dp_w8(s, 0x16u, 0x4Du);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
    uint8_t row = (uint8_t)(idx / 4u);
    uint8_t col = (uint8_t)(idx % 4u);
    uint8_t x16 = (uint8_t)(col << 4);
    mmx_dp_w8(s, 0x1Cu, x16);
    mmx_dp_w8(s, 0x05u, (uint8_t)((uint8_t)(x16 << 1) + x16 + 0x3Cu));
    mmx_dp_w8(s, 0x06u, 0u);
    uint8_t y16 = (uint8_t)(row << 4);
    mmx_dp_w8(s, 0x1Cu, y16);
    mmx_dp_w8(s, 0x08u, (uint8_t)((uint8_t)(y16 << 1) + y16 + 0x37u));
    mmx_dp_w8(s, 0x09u, 0u);
}

void password_item_state_idle(MmxState *s) {
    password_item_test_cursor(s);
    bool pop = s->z;
    if (!pop) {
        prng_next(s);
        if ((s->a & 0xFFu) == 0x3Au) {
            prng_next(s);
            if ((s->a & 0x03u) == 0u) {
                pop = true;
            }
        }
    }
    if (pop) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x01u, 0x04u);
    }
}

void password_item_state_pop_up(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, 0x0Fu) & 0x80u) != 0u) {
        password_item_test_cursor(s);
        if (s->z) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
            object_anim_start(s);
            mmx_dp_w8(s, 0x01u, 0x06u);
            return;
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x01u, 0x08u);
    }
}

void password_item_state_selected(MmxState *s) {
    object_anim_advance(s);
    password_item_test_cursor(s);
    if (!s->z) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x01u, 0x08u);
    }
}

void password_item_state_pop_down(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, 0x0Fu) & 0x80u) != 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x01u, 0x02u);
    }
}

void password_item_update(MmxState *s) {
    switch (mmx_dp_r8(s, 0x01u)) {
        case 0u: password_item_state_init(s); break;
        case 2u: password_item_state_idle(s); break;
        case 4u: password_item_state_pop_up(s); break;
        case 6u: password_item_state_selected(s); break;
        case 8u: password_item_state_pop_down(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void password_items_update_all(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x1628u;
    for (int32_t y = 0x0B; y >= 0; y--) {
        s->y = (uint16_t)y;
        password_item_update(s);
        s->dp = (uint16_t)(s->dp + 0x0030u);
        s->a = s->dp;
    }
    s->dp = saved_dp;
}

void obj_0c98_02_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x18u, 0x02u);
    mmx_dp_w8(s, OBJ_ANIM, 0x44u);
    uint8_t anim = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBDD7u + mmx_dp_r8(s, OBJ_PARAM)));
    s->a = (uint16_t)((s->a & 0xFF00u) | anim);
    object_anim_start(s);
    mmx_wram_w8(s, 0x1F31u, (uint8_t)(mmx_wram_r8(s, 0x1F31u) + 1u));
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x00A0u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x1Eu);
        object_update_visibility(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    prng_next(s);
    uint8_t ix = (uint8_t)(s->a & 0x0Eu);
    uint16_t vx = mmx_rom_r16(s, 0x86u, (uint16_t)(0xBDDAu + ix));
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        vx = (uint16_t)(0u - vx);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    prng_next(s);
    uint8_t iy = (uint8_t)(s->a & 0x0Eu);
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xBDEAu + iy)));
    mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
    object_update_visibility(s);
}

void obj_0c98_02_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_wram_w8(s, 0x1F31u, (uint8_t)(mmx_wram_r8(s, 0x1F31u) - 1u));
        object_delete_keep_record(s);
    }
}

void obj_0c98_02_state_timer(MmxState *s) {
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) - 1u);
    mmx_dp_w8(s, OBJ_X_ACCEL, t);
    if (t != 0u) {
        obj_0c98_02_state_fall(s);
        return;
    }
    mmx_wram_w8(s, 0x1F31u, (uint8_t)(mmx_wram_r8(s, 0x1F31u) - 1u));
    object_delete_keep_record(s);
}

void obj_0c98_type_02(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: obj_0c98_02_state_init(s); break;
        case 2u: obj_0c98_02_state_timer(s); break;
        case 4u: obj_0c98_02_state_fall(s); break;
        default: break;
    }
}

void obj_0c98_03_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_wram_w8(s, 0x1F31u, (uint8_t)(mmx_wram_r8(s, 0x1F31u) + 1u));
    mmx_dp_w8(s, 0x18u, 0x0Cu);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, OBJ_ANIM, 0x97u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    object_anim_start(s);
}

void obj_0c98_03_state_follow(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, x) == 0u) {
        mmx_wram_w8(s, 0x1F31u, (uint8_t)(mmx_wram_r8(s, 0x1F31u) - 1u));
        object_delete_keep_record(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_FRAME) & 0x01u) != 0u) {
        mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint16_t)(x + 0x28u)));
        mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint16_t)(x + 0x3Au)));
    } else {
        mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint16_t)(x + 0x2Du)));
        mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint16_t)(x + 0x3Eu)));
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void obj_0c98_type_03(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w8(s, OBJ_PARAM, mmx_wram_r8(s, (uint16_t)(parent + 0x0Bu)));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: obj_0c98_03_state_init(s); break;
        case 2u: obj_0c98_03_state_follow(s); break;
        default: break;
    }
}

void obj_1928_42_state_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void obj_1928_42_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, OBJ_ATTR, 0u);
    mmx_dp_w8(s, OBJ_ANIM, 0xAAu);
    mmx_dp_w16(s, OBJ_X_POS, 0x0BE4u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x05A7u);
    s->a = 0x0500u;
    object_anim_start(s);
    obj_1928_42_state_anim(s);
}

void obj_1928_42_state_track(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x66u);
    enemy_table_collect_same_type(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x42u);
    if ((s->y & 0xFFu) != 0u) {
        object_anim_advance(s);
        object_update_visibility(s);
        return;
    }
    object_delete_keep_record(s);
}

void obj_1928_type_42(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: obj_1928_42_state_init(s); break;
        case 2u: obj_1928_42_state_anim(s); break;
        case 4u: obj_1928_42_state_track(s); break;
        default: break;
    }
}

void obj_1928_43_state_init(MmxState *s) {
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, OBJ_ANIM, 0x3Eu);
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    if (p == 0u) {
        mmx_dp_w8(s, OBJ_ATTR, 0x2Bu);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_X_POS, 0x0080u);
        mmx_dp_w16(s, OBJ_Y_POS, 0x00C4u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
        object_update_visibility(s);
        return;
    }
    if ((p & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_ATTR, 0x2Du);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_Y_POS, 0x003Eu);
        mmx_dp_w16(s, OBJ_X_POS, 0x0080u);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
        object_update_visibility(s);
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, 0x29u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_X_POS, 0x0080u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x003Eu);
    s->x8 = false;
    s->y = 0x01EAu;
    palette_load_set(s);
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x46u);
    apu_queue_sound_long(s);
    object_update_visibility(s);
}

void obj_1928_43_state_wait(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Fu) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_X_SPEED, 0x9Cu);
    }
    object_update_visibility(s);
}

void obj_1928_43_state_move_y(MmxState *s) {
    object_apply_speed_y(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_SPEED) - 1u);
    mmx_dp_w8(s, OBJ_X_SPEED, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        mmx_wram_w8(s, 0x1F3Fu, 0u);
    }
    object_update_visibility(s);
}

void obj_1928_43_state_anim_1(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Cu);
        mmx_wram_w8(s, 0x1F3Fu, 0u);
    }
    object_update_visibility(s);
}

void obj_1928_43_state_anim_2(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_SPEED) - 1u);
        mmx_dp_w8(s, OBJ_X_SPEED, t);
        if (t == 0u) {
            mmx_dp_w8(s, OBJ_X_SPEED, 0x20u);
            uint8_t idx = (uint8_t)(0xF0u + mmx_dp_r8(s, OBJ_X_SPEED + 1u));
            s->m8 = false;
            s->x8 = false;
            s->y = (uint16_t)((uint16_t)idx << 1);
            palette_load_set(s);
            s->m8 = true;
            s->x8 = true;
            uint8_t c = (uint8_t)(mmx_dp_r8(s, OBJ_X_SPEED + 1u) + 1u);
            mmx_dp_w8(s, OBJ_X_SPEED + 1u, c);
            if (c >= 0x04u) {
                mmx_dp_w8(s, OBJ_STATE, 0x0Eu);
                mmx_wram_w8(s, 0x1F3Fu, 0u);
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Du);
                object_anim_start(s);
                return;
            }
        }
        object_update_visibility(s);
        return;
    }
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_X_SPEED, 0x20u);
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, 0u);
    }
    object_update_visibility(s);
}

void obj_1928_43_state_step_1(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint16_t)(x + 0x05u)));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, (uint16_t)(x + 0x08u)) - 0x0017u));
    object_update_visibility(s);
}

void obj_1928_43_state_step_2(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint16_t)(x + 0x05u)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint16_t)(x + 0x08u)));
    object_update_visibility(s);
}

void obj_1928_43_state_loop(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint16_t)(x + 0x05u)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint16_t)(x + 0x08u)));
    uint8_t c = mmx_wram_r8(s, 0x1F42u);
    if (c != 0u) {
        mmx_wram_w8(s, 0x1F42u, (uint8_t)(c - 1u));
        object_anim_advance(s);
        object_update_visibility(s);
    }
}

void obj_1928_type_43(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_43_state_init(s); break;
        case 0x02u: obj_1928_43_state_wait(s); break;
        case 0x04u: obj_1928_43_state_move_y(s); break;
        case 0x06u: obj_1928_43_state_anim_1(s); break;
        case 0x08u: obj_1928_43_state_anim_2(s); break;
        case 0x0Au: obj_1928_43_state_step_1(s); break;
        case 0x0Cu: obj_1928_43_state_step_2(s); break;
        case 0x0Eu: obj_1928_43_state_loop(s); break;
        default: break;
    }
}

void obj_1928_3f_state_init(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Du);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    mmx_dp_w16(s, OBJ_X_SPEED, 0x012Cu);
}

void obj_1928_3f_state_follow(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    bool broke = false;
    if (mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 5u) != 0u) {
        uint16_t t = (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) - 0x000Au);
        mmx_dp_w16(s, OBJ_X_SPEED, t);
        if ((t & 0x8000u) != 0u) {
            broke = true;
        }
    }
    if (!broke) {
        uint16_t t = (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) - 1u);
        mmx_dp_w16(s, OBJ_X_SPEED, t);
        if ((t & 0x8000u) != 0u) {
            broke = true;
        }
    }
    if (broke) {
        if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) == 0u) {
            player_clear_sub_state(s);
            return;
        }
    }
    object_anim_advance(s);
}

void obj_1928_type_3f(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: obj_1928_3f_state_init(s); break;
        case 2u: obj_1928_3f_state_follow(s); break;
        default: break;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u || mmx_wram_r8(s, WRAM_PLAYER_SCRIPT_HOLD) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
}

void obj_1928_type_06(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 1u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x2Bu));
        mmx_dp_w8(s, 0x18u, 0u);
        mmx_dp_w8(s, OBJ_ANIM, 0x91u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        uint8_t ix = (uint8_t)(p & 0x1Cu);
        uint16_t dx = mmx_rom_r16(s, 0x86u, (uint16_t)(0xDBDCu + ix));
        if ((p & 0x40u) == 0u) {
            dx = (uint16_t)(0u - dx);
        }
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        uint16_t dy = mmx_rom_r16(s, 0x86u, (uint16_t)(0xDBECu + ix));
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(dy + mmx_dp_r16(s, OBJ_Y_POS)));
        prng_next(s);
        uint8_t rx = (uint8_t)(s->a & 0x3Cu);
        uint16_t vx = mmx_rom_r16(s, 0x86u, (uint16_t)(0xDBFCu + rx));
        if ((p & 0x08u) == 0u) {
            vx = (uint16_t)(0u - vx);
        }
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        prng_next(s);
        uint8_t ry = (uint8_t)(s->a & 0x3Cu);
        uint16_t vy = mmx_rom_r16(s, 0x86u, (uint16_t)(0xDC1Cu + ry));
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        uint8_t anim = mmx_rom_r8(s, 0x86u, (uint16_t)(0xDC3Cu + p));
        s->a = (uint16_t)((vy & 0xFF00u) | anim);
        object_anim_start(s);
    }
    object_apply_accel_down(s);
    if (((mmx_dp_r8(s, OBJ_PARAM) ^ mmx_wram_r8(s, WRAM_FRAME_COUNTER_LOADING)) & 0x01u) != 0u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            object_delete_keep_record(s);
        }
    }
}

void obj_1928_type_07(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 1u);
        mmx_dp_w8(s, OBJ_ATTR, 0x29u);
        mmx_dp_w8(s, 0x18u, 0u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
        mmx_dp_w8(s, OBJ_ANIM, 0x76u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(0x29u | mmx_rom_r8(s, 0x86u, (uint16_t)(0xDC50u + p))));
        uint8_t anim = mmx_rom_r8(s, 0x86u, (uint16_t)(0xDC4Cu + p));
        s->a = (uint16_t)((s->a & 0xFF00u) | anim);
        object_anim_start(s);
        uint8_t idx = (uint8_t)(p << 1);
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xDC54u + idx)) + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xDC5Cu + idx)) + mmx_dp_r16(s, OBJ_Y_POS)));
        prng_next(s);
        uint16_t vx = (uint16_t)(s->a & 0x01FFu);
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
            vx = (uint16_t)(0u - vx);
        }
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        prng_next(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(s->a & 0x01FFu));
        mmx_dp_w8(s, OBJ_GRAVITY, 0x2Cu);
    }
    object_apply_accel_down(s);
    object_anim_advance(s);
    if (((mmx_dp_r8(s, OBJ_PARAM) ^ mmx_wram_r8(s, WRAM_FRAME_COUNTER_LOADING)) & 0x01u) != 0u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            object_delete_keep_record(s);
        }
    }
}

void obj_1928_type_30(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 1u);
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, OBJ_PARAM));
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_PARAM, 0x01u);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) - 1u);
    mmx_dp_w8(s, OBJ_SUB_STATE, t);
    if (t == 0u) {
        object_delete_keep_record(s);
        return;
    }
    object_anim_advance(s);
    object_apply_accel_down(s);
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) ^ 0x01u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p != 0u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            object_delete_keep_record(s);
        }
    }
}

static uint8_t obj_1928_45_param_match_val(const MmxState *s) {
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    if (p == 0x0Au) {
        return 0x0Au;
    }
    if (p == 0x0Bu) {
        return 0x0Bu;
    }
    return (uint8_t)(p + 1u);
}

void obj_1928_45_state_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_SUB_STATE, 0x009Cu);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x07u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x02u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x50u);
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    if (p != 0x0Au) {
        uint8_t y = (uint8_t)(p << 2);
        uint16_t px = mmx_rom_r16(s, 0x86u, (uint16_t)(0xE2F4u + y));
        uint16_t py = mmx_rom_r16(s, 0x86u, (uint16_t)(0xE2F6u + y));
        mmx_wram_w16(s, WRAM_SCRATCH, px);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, py);
        s->m8 = false;
        s->x8 = false;
        s->x = px;
        s->y = py;
        s->a = py;
        palette_load_set_at(s);
        s->m8 = true;
        s->x8 = true;
    }
    uint8_t y = (uint8_t)(p << 2);
    uint8_t gfx = mmx_rom_r8(s, 0x86u, (uint16_t)(0xE2C4u + y));
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + gfx));
    uint8_t mask = (p == 0x0Au) ? 0x1Au : 0x18u;
    mmx_wram_w8(s, WRAM_SCRATCH, mask);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, WRAM_GFX_SET_ATTR + gfx) & 0xF1u) | mask));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, mmx_rom_r8(s, 0x86u, (uint16_t)(0xE2C7u + y)));
    mmx_dp_w8(s, OBJ_ANIM, mmx_rom_r8(s, 0x86u, (uint16_t)(0xE2C5u + y)));
    uint8_t anim_idx = mmx_rom_r8(s, 0x86u, (uint16_t)(0xE2C6u + y));
    s->a = (uint16_t)((s->a & 0xFF00u) | anim_idx);
    object_anim_start(s);
}

void obj_1928_45_state_update(MmxState *s) {
    if (obj_1928_45_param_match_val(s) == mmx_wram_r8(s, 0x1F3Cu)) {
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0080u));
    }
}

void obj_1928_type_45(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: obj_1928_45_state_init(s); break;
        case 2u: obj_1928_45_state_update(s); break;
        default: break;
    }
    if (obj_1928_45_param_match_val(s) == mmx_wram_r8(s, 0x1F3Cu)) {
        uint16_t t = (uint16_t)(mmx_dp_r16(s, OBJ_SUB_STATE) - 1u);
        mmx_dp_w16(s, OBJ_SUB_STATE, t);
        if (t == 0u) {
            object_delete_keep_record(s);
            return;
        }
        object_update_visibility(s);
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
    }
}

void obj_1928_3e_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, OBJ_ATTR, 0x2Bu);
    mmx_dp_w8(s, OBJ_ANIM, 0xA1u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    object_anim_start(s);
}

void obj_1928_3e_state_wait(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint16_t)(x + 0x05u)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint16_t)(x + 0x08u)));
    object_update_visibility(s);
}

void obj_1928_3e_state_anim_step(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 1u);
        mmx_dp_w8(s, 0x18u, 0x40u);
        mmx_dp_w8(s, OBJ_ATTR, 0x2Au);
        mmx_dp_w8(s, OBJ_ANIM, 0xA2u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0020u));
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0080u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0080u);
    }
    object_apply_speed(s);
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            object_delete_keep_record(s);
        }
    }
}

void obj_1928_type_3e(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: obj_1928_3e_state_init(s); break;
        case 2u: obj_1928_3e_state_wait(s); break;
        case 4u: obj_1928_3e_state_anim_step(s); break;
        default: break;
    }
}

void obj_1928_3c_state_init(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    object_update_visibility(s);
}

void obj_1928_3c_state_open(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        object_update_visibility(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    uint16_t px = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0020u);
    mmx_wram_w16(s, 0x002Cu, px);
    mmx_dp_w16(s, OBJ_X_SPEED, px);
    uint16_t py = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_wram_w16(s, 0x002Eu, py);
    mmx_dp_w16(s, OBJ_Y_SPEED, py);
    mmx_dp_w8(s, OBJ_PARAM, 0u);
    s->a = (uint16_t)(py & 0xFF00u);
    tile_patch_apply_at(s);
}

void obj_1928_3c_state_wait_boss(MmxState *s) {
    uint16_t boss = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, (uint16_t)(boss + 0x02u)) != 0x0Cu) {
        return;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    mmx_wram_w16(s, 0x002Cu, mmx_dp_r16(s, OBJ_X_SPEED));
    mmx_wram_w16(s, 0x002Eu, mmx_dp_r16(s, OBJ_Y_SPEED));
    mmx_dp_w8(s, OBJ_PARAM, 0x01u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    tile_patch_apply_at(s);
    object_update_visibility(s);
}

void obj_1928_3c_state_close(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        object_update_visibility(s);
        return;
    }
    object_delete_keep_record(s);
}

void obj_1928_type_3c(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: obj_1928_3c_state_init(s); break;
        case 2u: obj_1928_3c_state_open(s); break;
        case 4u: obj_1928_3c_state_wait_boss(s); break;
        case 6u: obj_1928_3c_state_close(s); break;
        default: break;
    }
    uint16_t boss = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, (uint16_t)(boss + 0x01u)) == 0x06u) {
        object_delete_keep_record(s);
    }
}

void obj_1d08_type_1b(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
        mmx_wram_w16(s, 0x002Cu, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, 0x002Eu, mmx_dp_r16(s, OBJ_Y_POS));
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR));
        tile_patch_apply_at(s);
    } else {
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR));
        tile_patch_apply(s);
    }
    if (mmx_dp_r8(s, OBJ_STATE) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 1u);
}

void obj_1d08_type_1b_spawn_long(MmxState *s) {
    obj_list_1d08_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        mmx_wram_w8(s, x, (uint8_t)(mmx_wram_r8(s, x) + 1u));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x1Bu);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), mmx_wram_r8(s, WRAM_SCRATCH));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Cu), mmx_wram_r8(s, WRAM_SCRATCH + 1u));
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_wram_r16(s, 0x002Cu));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_wram_r16(s, 0x002Eu));
    }
    s->m8 = true;
    s->x8 = true;
}

void obj_1928_41_state_init(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F7Du) != 0u) {
        return;
    }
    if (mmx_wram_r16(s, WRAM_PLAYER_Y_POS) != 0x059Fu) {
        return;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u) == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_TYPE, 0x69u);
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x41u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    player_set_sub_state_1e(s);
    mmx_wram_w8(s, 0x1F49u, 0x01u);
    mmx_wram_w8(s, WRAM_PLAYER_FACING, 0x40u);
}

void obj_1928_41_state_start_anim(MmxState *s) {
    mmx_wram_w8(s, 0x1F49u, 0x00u);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
    object_anim_start(s);
    object_update_visibility(s);
}

void obj_1928_41_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    if ((int16_t)(y - 0x059Fu) >= 0) {
        mmx_dp_w16(s, OBJ_Y_POS, 0x059Bu);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x04u);
        s->a = 0x0501u;
        object_anim_start(s);
    } else {
        object_anim_advance(s);
    }
    object_update_visibility(s);
}

void obj_1928_41_state_land(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t == 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x3Cu);
    } else {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
        object_anim_advance(s);
    }
    object_update_visibility(s);
}

void obj_1928_41_state_wait(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t != 0u) {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
    } else {
        enemy_table_find_free(s);
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x66u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x00u);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), 0x0882u);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), 0x04F4u);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x3Cu);
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
    }
    object_update_visibility(s);
}

void obj_1928_41_state_prep_move(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t != 0u) {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(t - 1u));
    } else if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Cu);
        mmx_wram_w8(s, 0x1F3Fu, 0x01u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0400u);
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x3Cu);
    }
    object_update_visibility(s);
}

void obj_1928_41_state_anim(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Eu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u));
    }
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) - 1u));
    object_anim_advance(s);
    object_update_visibility(s);
}

void obj_1928_41_state_slide_x(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
    object_update_visibility(s);
}

void obj_1928_type_41(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_41_state_init(s); break;
        case 0x02u: obj_1928_41_state_start_anim(s); break;
        case 0x04u: obj_1928_41_state_fall(s); break;
        case 0x06u: obj_1928_41_state_land(s); break;
        case 0x08u: obj_1928_41_state_wait(s); break;
        case 0x0Au: obj_1928_41_state_prep_move(s); break;
        case 0x0Cu: obj_1928_41_state_anim(s); break;
        case 0x0Eu: obj_1928_41_state_slide_x(s); break;
        default: break;
    }
    if (mmx_wram_r8(s, 0x1F7Du) != 0u || (int16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0900u) >= 0) {
        object_delete_keep_record(s);
    }
}
