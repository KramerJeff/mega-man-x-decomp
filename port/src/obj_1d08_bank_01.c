#include "mmx_routines.h"

void obj_1d08_00_state_active(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_X_SUB);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if (px >= mmx_rom_r16(s, s->db, x) || px < mmx_rom_r16(s, s->db, (uint16_t)(x + 2u))) {
        return;
    }
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    if (py >= mmx_rom_r16(s, s->db, (uint16_t)(x + 4u)) || py < mmx_rom_r16(s, s->db, (uint16_t)(x + 6u))) {
        return;
    }
    mmx_wram_w16(s, 0x1E52u, 0x0002u);
    while (true) {
        uint8_t cmd = mmx_rom_r8(s, s->db, (uint16_t)(x + 8u));
        if (cmd == 0u) {
            break;
        }
        uint16_t y = (uint16_t)((uint16_t)(cmd - 1u) << 2);
        uint16_t dst = mmx_rom_r16(s, s->db, (uint16_t)(0xECD0u + y));
        uint16_t val = mmx_rom_r16(s, s->db, (uint16_t)(0xECD2u + y));
        mmx_wram_w16(s, dst, val);
        x = (uint16_t)(x + 1u);
    }
}

void obj_1d08_00_load_region(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    uint16_t p = (uint16_t)((uint16_t)mmx_dp_r8(s, OBJ_PARAM) << 1);
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, p);
    uint16_t lv = (uint16_t)((uint16_t)mmx_wram_r8(s, WRAM_LEVEL_ID) << 1);
    uint16_t tbl = (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xE4E2u + lv)) + p);
    mmx_dp_w16(s, OBJ_X_SUB, mmx_rom_r16(s, s->db, tbl));
    obj_1d08_00_state_active(s);
}

void obj_1d08_00_delete_if_region_off_screen(MmxState *s) {
    uint16_t lo = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) - 0x0040u);
    uint16_t hi = (uint16_t)(lo + 0x0180u);
    mmx_dp_w16(s, OBJ_Y_POS, lo);
    mmx_dp_w16(s, OBJ_X_POS + 1u, hi);
    uint16_t x = mmx_dp_r16(s, OBJ_X_SUB);
    uint16_t r0 = mmx_rom_r16(s, s->db, x);
    if ((int16_t)(r0 - lo) < 0) {
        object_delete(s);
        return;
    }
    if ((int16_t)(r0 - hi) >= 0) {
        uint16_t r2 = mmx_rom_r16(s, s->db, (uint16_t)(x + 2u));
        if ((int16_t)(r2 - hi) >= 0) {
            object_delete(s);
            return;
        }
    }
    lo = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - 0x0040u);
    hi = (uint16_t)(lo + 0x0180u);
    mmx_dp_w16(s, OBJ_Y_POS, lo);
    mmx_dp_w16(s, OBJ_X_POS + 1u, hi);
    uint16_t r4 = mmx_rom_r16(s, s->db, (uint16_t)(x + 4u));
    if ((int16_t)(r4 - lo) < 0) {
        object_delete(s);
        return;
    }
    if ((int16_t)(r4 - hi) >= 0) {
        uint16_t r6 = mmx_rom_r16(s, s->db, (uint16_t)(x + 6u));
        if ((int16_t)(r6 - hi) >= 0) {
            object_delete(s);
            return;
        }
    }
}

void obj_1d08_type_00(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1d08_00_load_region(s); break;
        case 0x02u: obj_1d08_00_state_active(s); break;
        default: break;
    }
    obj_1d08_00_delete_if_region_off_screen(s);
}

void obj_1d08_01_build_window_hdma(MmxState *s) {
    uint8_t dy = (uint8_t)((0x0160u - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y)) & 0xFFu);
    if (dy >= 0x80u) {
        uint8_t b3 = (uint8_t)(dy - 0x80u);
        mmx_wram_w8(s, 0x0B22u + 3u, b3);
        mmx_wram_w8(s, 0x0B22u + 6u, (uint8_t)(0x60u - b3));
        mmx_wram_w8(s, 0x0B22u + 0u, 0x7Fu);
        mmx_wram_w8(s, 0x0B22u + 9u, 0x00u);
        mmx_wram_w16(s, 0x0B22u + 1u, 0x0ADEu);
        mmx_wram_w16(s, 0x0B22u + 4u, 0x0ADEu);
        mmx_wram_w16(s, 0x0B22u + 7u, 0x0AE0u);
    } else {
        uint8_t b0 = (uint8_t)(dy - 1u);
        mmx_wram_w8(s, 0x0B22u + 0u, b0);
        uint16_t sum = (uint16_t)b0 + 0x7Fu;
        if (sum >= 0xE0u) {
            mmx_wram_w8(s, 0x0B22u + 3u, (uint8_t)(0xE0u - b0));
            mmx_wram_w8(s, 0x0B22u + 6u, 0x00u);
        } else {
            mmx_wram_w8(s, 0x0B22u + 3u, 0x7Fu);
            mmx_wram_w8(s, 0x0B22u + 6u, (uint8_t)(0x60u - b0));
            mmx_wram_w8(s, 0x0B22u + 9u, 0x00u);
        }
        mmx_wram_w16(s, 0x0B22u + 1u, 0x0ADEu);
        mmx_wram_w16(s, 0x0B22u + 4u, 0x0AE0u);
        mmx_wram_w16(s, 0x0B22u + 7u, 0x0AE0u);
    }
    mmx_wram_w16(s, 0x0B22u + 12u, 0x0000u);
    mmx_wram_w8(s, 0x0B22u + 14u, mmx_wram_r8(s, WRAM_SCRATCH + 0u));
    mmx_wram_w8(s, 0x0B22u + 15u, mmx_wram_r8(s, WRAM_SCRATCH + 2u));
    uint8_t x = mmx_wram_r8(s, 0x0AA0u);
    mmx_wram_w8(s, 0x0AA1u + x + 0u, 0x41u);
    mmx_wram_w8(s, 0x0AA1u + x + 1u, 0x26u);
    mmx_wram_w8(s, 0x0AA1u + x + 2u, 0xD2u);
    mmx_wram_w8(s, 0x0AA1u + x + 3u, 0x0Au);
    mmx_wram_w8(s, 0x0AA1u + x + 4u, 0x00u);
    mmx_wram_w8(s, 0x0AA1u + x + 5u, 0x00u);
    mmx_wram_w8(s, 0x0AA0u, (uint8_t)(x + 6u));
}

void obj_1d08_type_01(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        if (mmx_wram_r8(s, 0x1F2Cu) != 0u) {
            object_delete(s);
            return;
        }
        mmx_wram_w8(s, 0x1F2Cu, 0x01u);
        mmx_dp_w8(s, OBJ_ACTIVE, 0xFFu);
    }
    uint16_t cx = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    uint16_t diff = (uint16_t)(cx - 0x0900u);
    if (diff & 0x8000u) {
        uint16_t ad = (uint16_t)(0u - diff);
        if ((int16_t)(ad - 0x0100u) >= 0) {
            mmx_wram_w8(s, WRAM_SCRATCH + 0u, 0xFFu);
            mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x00u);
        } else {
            mmx_wram_w8(s, WRAM_SCRATCH + 0u, (uint8_t)(ad & 0xFFu));
            mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0xFFu);
        }
    } else {
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, 0x0000u);
        uint16_t rem = (uint16_t)(0x0B60u - cx);
        if ((rem & 0x8000u) != 0u || rem == 0u) {
            mmx_wram_w8(s, WRAM_SCRATCH + 0u, 0xFFu);
            mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x00u);
        } else if ((int16_t)(rem - 0x0100u) >= 0) {
            mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0xFFu);
        } else {
            mmx_wram_w8(s, WRAM_SCRATCH + 2u, (uint8_t)(rem & 0xFFu));
        }
    }
    obj_1d08_01_build_window_hdma(s);
}

void obj_1d08_03_sub_slide_400(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0400u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, 0x0000u);
    bg2_scroll_slide_in_long(s);
}

void obj_1d08_03_sub_idle(MmxState *s) {
    (void)s;
}

void obj_1d08_03_sub_slide_500(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x04u);
    mmx_wram_w8(s, WRAM_BG2_CAMERA_X, 0x00u);
    mmx_wram_w8(s, WRAM_BG2_CAMERA_X + 1u, 0x05u);
    bg2_scroll_slide_in_long(s);
}

void obj_1d08_03_wait_bg2_slide(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    bg2_scroll_stop_long(s);
}

void obj_1d08_03_sub_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: obj_1d08_03_sub_slide_400(s); break;
        case 0x02u: obj_1d08_03_sub_slide_500(s); break;
        case 0x04u: obj_1d08_03_wait_bg2_slide(s); break;
        default: break;
    }
}

void obj_1d08_03_set_bg2_parallax_x(MmxState *s) {
    mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, 0x0Eu);
    mmx_wram_w8(s, 0x1E9Au, 0x00u);
    mmx_wram_w8(s, 0x1E88u, (uint8_t)(mmx_wram_r8(s, 0x1E88u) + 1u));
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
}

void obj_1d08_03_pick_section(MmxState *s) {
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    uint8_t x = 0u;
    while (x != 0x02u) {
        if ((int16_t)(py - mmx_rom_r16(s, s->db, (uint16_t)(0xE459u + x))) < 0) {
            break;
        }
        x = (uint8_t)(x + 2u);
    }
    mmx_dp_w8(s, OBJ_X_SUB, x);
    if (x != mmx_dp_r8(s, OBJ_X_POS)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, x);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void obj_1d08_type_03(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        obj_list_1d08_collect_same_type(s);
        if ((s->y & 0xFFu) != 0u) {
            object_delete(s);
            return;
        }
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_X_SUB, mmx_dp_r8(s, OBJ_PARAM));
    }
    mmx_dp_w8(s, OBJ_X_POS, mmx_dp_r8(s, OBJ_X_SUB));
    obj_1d08_03_pick_section(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: obj_1d08_03_sub_dispatch(s); break;
        case 0x02u: obj_1d08_03_set_bg2_parallax_x(s); break;
        case 0x04u: obj_1d08_03_sub_idle(s); break;
        default: break;
    }
}

void obj_1d08_04_compare_player_byte(MmxState *s) {
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    uint8_t off = mmx_rom_r8(s, s->db, (uint16_t)(0xE45Bu + p));
    uint16_t pv = mmx_wram_r16(s, (uint32_t)(0x0BA8u + off));
    uint16_t ov = mmx_dp_r16(s, off);
    uint16_t diff = (uint16_t)(pv - ov);
    s->n = ((diff & 0x8000u) != 0u);
    s->z = (diff == 0u);
    s->c = (pv >= ov);
}

void obj_1d08_04_param_nop(MmxState *s) {
    (void)s;
}

void obj_1d08_04_param_set_camera_0100(MmxState *s) {
    uint16_t ox = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    uint16_t oy = mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y);
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, ox);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, oy);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(s, WRAM_CAMERA_PREV_X, 0x0100u);
    mmx_wram_w16(s, 0x1E5Eu, 0x0100u);
    mmx_wram_w16(s, 0x1E60u, 0x0100u);
    mmx_wram_w16(s, 0x1E56u, 0x0100u);
    mmx_wram_w16(s, 0x1E58u, 0x0100u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, 0x0800u);
    mmx_wram_w16(s, WRAM_CAMERA_PREV_Y, 0x0800u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, 0x0380u);
    mmx_wram_w16(s, 0x1EACu, 0x0380u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0080u);
    mmx_wram_w16(s, 0x1EAAu, 0x0080u);
    uint16_t px = (uint16_t)((uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - ox) | 0x0100u);
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, px);
    mmx_wram_w16(s, 0x0BCAu, px);
    uint16_t py = (uint16_t)((uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) - oy) | 0x0800u);
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, py);
    mmx_wram_w16(s, 0x0BCCu, py);
    for (uint16_t x = 0x1228u; x < 0x1428u; x = (uint16_t)(x + 0x0040u)) {
        uint16_t sx = (uint16_t)(mmx_wram_r16(s, (uint32_t)(x + OBJ_X_POS)) - ox + 0x0100u);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_X_POS), sx);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_PREV_X), sx);
        uint16_t sy = (uint16_t)(mmx_wram_r16(s, (uint32_t)(x + OBJ_Y_POS)) - oy + 0x0800u);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_Y_POS), sy);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_PREV_Y), sy);
    }
    for (uint16_t x = 0x0C98u; x < 0x0E18u; x = (uint16_t)(x + 0x0020u)) {
        uint16_t sx = (uint16_t)((uint16_t)(mmx_wram_r16(s, (uint32_t)(x + OBJ_X_POS)) - ox) | 0x0100u);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_X_POS), sx);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_PREV_X), sx);
        uint16_t sy = (uint16_t)((uint16_t)(mmx_wram_r16(s, (uint32_t)(x + OBJ_Y_POS)) - oy) | 0x0800u);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_Y_POS), sy);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_PREV_Y), sy);
    }
}

void obj_1d08_04_param_color_math_4b(MmxState *s) {
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x13u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x10u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x02u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x4Bu);
}

void obj_1d08_04_param_reset_layers(MmxState *s) {
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x00u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x00u);
}

static void obj_1d08_04_clear_item_type(MmxState *s, uint8_t target) {
    for (uint16_t x = 0x1628u; x < 0x1928u; x = (uint16_t)(x + 0x0030u)) {
        if (mmx_wram_r16(s, x) != 0u && mmx_wram_r8(s, (uint32_t)(x + OBJ_TYPE)) == target) {
            mmx_wram_w16(s, x, 0x0000u);
            mmx_wram_w16(s, (uint32_t)(x + OBJ_SUB_STATE), 0x0000u);
        }
    }
}

static bool obj_1d08_04_has_item_type(MmxState *s, uint8_t target) {
    for (uint16_t x = 0x1628u; x < 0x1928u; x = (uint16_t)(x + 0x0030u)) {
        if (mmx_wram_r16(s, x) != 0u && mmx_wram_r8(s, (uint32_t)(x + OBJ_TYPE)) == target) {
            return true;
        }
    }
    return false;
}

void obj_1d08_04_param_clear_item_0e(MmxState *s) {
    obj_1d08_04_clear_item_type(s, 0x0Eu);
}

void obj_1d08_04_param_check_item_0e(MmxState *s) {
    if (obj_1d08_04_has_item_type(s, 0x0Eu)) {
        return;
    }
    for (int8_t y = 9; y >= 0; y--) {
        item_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x0Eu);
        uint8_t p = (y >= 6) ? (uint8_t)((uint8_t)y | 0x80u) : (uint8_t)y;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), p);
    }
}

void obj_1d08_04_param_check_item_0f(MmxState *s) {
    if (obj_1d08_04_has_item_type(s, 0x0Fu)) {
        return;
    }
    for (int8_t y = 11; y >= 0; y--) {
        item_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x0Fu);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), (uint8_t)y);
    }
}

void obj_1d08_04_param_clear_item_0f(MmxState *s) {
    obj_1d08_04_clear_item_type(s, 0x0Fu);
}

void obj_1d08_04_param_check_item_13(MmxState *s) {
    if (obj_1d08_04_has_item_type(s, 0x13u)) {
        return;
    }
    for (int8_t y = 6; y >= 0; y--) {
        item_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x13u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), mmx_rom_r8(s, s->db, (uint16_t)(0xE467u + (uint16_t)y)));
    }
}

void obj_1d08_04_param_clear_item_13(MmxState *s) {
    obj_1d08_04_clear_item_type(s, 0x13u);
}

void obj_1d08_04_param_check_item_14(MmxState *s) {
    if (obj_1d08_04_has_item_type(s, 0x14u)) {
        return;
    }
    for (int8_t y = 2; y >= 0; y--) {
        item_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x14u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), mmx_rom_r8(s, s->db, (uint16_t)(0xE46Eu + (uint16_t)y)));
    }
}

void obj_1d08_04_param_clear_item_14(MmxState *s) {
    obj_1d08_04_clear_item_type(s, 0x14u);
}

void obj_1d08_04_param_color_math_7f(MmxState *s) {
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x15u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x02u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x7Fu);
}

void obj_1d08_04_param_clear_color_math(MmxState *s) {
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x00u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x00u);
}

void obj_1d08_04_sub_wait_trigger(MmxState *s) {
    obj_1d08_04_compare_player_byte(s);
    if (!s->n) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    switch (mmx_dp_r8(s, OBJ_PARAM)) {
        case 0x00u: obj_1d08_04_param_nop(s); break;
        case 0x01u: obj_1d08_04_param_color_math_4b(s); break;
        case 0x02u: obj_1d08_04_param_reset_layers(s); break;
        case 0x03u: obj_1d08_04_param_clear_item_0e(s); break;
        case 0x04u: obj_1d08_04_param_check_item_0e(s); break;
        case 0x05u: obj_1d08_04_param_clear_item_0f(s); break;
        case 0x06u: obj_1d08_04_param_check_item_0f(s); break;
        case 0x07u: obj_1d08_04_param_clear_item_13(s); break;
        case 0x08u: obj_1d08_04_param_check_item_13(s); break;
        case 0x09u: obj_1d08_04_param_clear_item_14(s); break;
        case 0x0Au: obj_1d08_04_param_check_item_14(s); break;
        case 0x0Bu: obj_1d08_04_param_color_math_7f(s); break;
        default: break;
    }
}

void obj_1d08_04_trigger_param(MmxState *s) {
    obj_1d08_04_compare_player_byte(s);
    if (s->n) {
        return;
    }
    mmx_dp_w16(s, OBJ_SUB_STATE, 0x0000u);
    switch (mmx_dp_r8(s, OBJ_PARAM)) {
        case 0x00u: obj_1d08_04_param_set_camera_0100(s); break;
        case 0x01u: obj_1d08_04_param_reset_layers(s); break;
        case 0x02u: obj_1d08_04_param_color_math_4b(s); break;
        case 0x03u: obj_1d08_04_param_check_item_0e(s); break;
        case 0x04u: obj_1d08_04_param_clear_item_0e(s); break;
        case 0x05u: obj_1d08_04_param_check_item_0f(s); break;
        case 0x06u: obj_1d08_04_param_clear_item_0f(s); break;
        case 0x07u: obj_1d08_04_param_check_item_13(s); break;
        case 0x08u: obj_1d08_04_param_clear_item_13(s); break;
        case 0x09u: obj_1d08_04_param_check_item_14(s); break;
        case 0x0Au: obj_1d08_04_param_clear_item_14(s); break;
        case 0x0Bu: obj_1d08_04_param_clear_color_math(s); break;
        default: break;
    }
}

void obj_1d08_04_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: obj_1d08_04_sub_wait_trigger(s); break;
        case 0x02u: obj_1d08_04_trigger_param(s); break;
        default: break;
    }
}

void obj_1d08_04_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    obj_1d08_04_compare_player_byte(s);
    if (s->n) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
    obj_1d08_04_state_active(s);
}

void obj_1d08_type_04(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1d08_04_state_init(s); break;
        case 0x02u: obj_1d08_04_state_active(s); break;
        default: break;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

static bool obj_1d08_test_near_80(MmxState *s) {
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t dx = (ox >= px) ? (uint16_t)(ox - px) : (uint16_t)(px - ox);
    if (dx >= 0x0080u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        s->z = false;
        return false;
    }
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    uint16_t dy = (oy >= py) ? (uint16_t)(oy - py) : (uint16_t)(py - oy);
    if (dy >= 0x0080u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        s->z = false;
        return false;
    }
    s->a = (uint16_t)(s->a & 0xFF00u);
    s->z = true;
    return true;
}

void obj_1d08_05_test_player_near(MmxState *s) {
    (void)obj_1d08_test_near_80(s);
}

void obj_1d08_type_05(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w16(s, 0x0Eu, 0x0001u);
    }
    if (obj_1d08_test_near_80(s)) {
        uint16_t t = (uint16_t)(mmx_dp_r16(s, 0x0Eu) - 1u);
        mmx_dp_w16(s, 0x0Eu, t);
        if (t == 0u) {
            enemy_table_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0090u));
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
                mmx_wram_w16(s, (uint32_t)(slot + 0x37u), mmx_dp_r16(s, OBJ_X_POS));
                mmx_wram_w16(s, (uint32_t)(slot + 0x39u), mmx_dp_r16(s, OBJ_Y_POS));
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x10u);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), mmx_dp_r8(s, OBJ_PARAM));
            }
            mmx_dp_w16(s, 0x0Eu, 0x01A4u);
        }
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void obj_1d08_06_test_player_near(MmxState *s) {
    (void)obj_1d08_test_near_80(s);
}

void obj_1d08_type_06(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
    }
    if (obj_1d08_test_near_80(s)) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) - 1u);
        mmx_dp_w8(s, OBJ_SUB_STATE, t);
        if (t == 0u) {
            enemy_table_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                prng_next(s);
                uint16_t r = s->a & 0x007Fu;
                if ((r & 1u) == 0u) {
                    r = (uint16_t)(0u - r);
                }
                uint16_t sx = (uint16_t)(((uint16_t)(r + mmx_wram_r16(s, WRAM_PLAYER_X_POS)) & 0xFFF0u) + 0x0008u);
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), sx);
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x07u);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
            }
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x78u);
        }
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void obj_1d08_07_test_player_near(MmxState *s) {
    (void)obj_1d08_test_near_80(s);
}

void obj_1d08_type_07(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
    }
    if (obj_1d08_test_near_80(s)) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) - 1u);
        mmx_dp_w8(s, OBJ_SUB_STATE, t);
        if (t == 0u) {
            enemy_table_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                prng_next(s);
                uint16_t side = s->a & 0x0100u;
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(side + mmx_wram_r16(s, WRAM_OBJ_CAMERA_X)));
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0020u));
                uint8_t param = (uint8_t)(((side >> 2) & 0xFFu) ^ 0x40u);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), param);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x02u);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
            }
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x5Au);
        }
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void obj_1d08_type_09(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        if (mmx_wram_r8(s, WRAM_CHECKPOINT) != 0u) {
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w8(s, OBJ_PARAM, 0x0Au);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    for (int y = 3; y > 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x03u);
        prng_next(s);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), (uint8_t)((s->a & 0x3Fu) + 0x10u));
        prng_next(s);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_Y_SPEED), (uint8_t)(s->a & 0x7Fu));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_Y_SPEED + 1u), 0x00u);
        prng_next(s);
        uint8_t r8 = (uint8_t)(s->a & 0x1Fu);
        uint8_t dy = (uint8_t)(r8 >> 1);
        if (r8 & 1u) {
            dy = (uint8_t)(0u - dy);
        }
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_Y_POS), (uint8_t)(dy + mmx_dp_r8(s, 0x03u)));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_Y_POS + 1u), 0x02u);
        prng_next(s);
        uint16_t r16 = s->a & 0x003Fu;
        uint16_t dx = r16 >> 1;
        if (r16 & 1u) {
            dx = (uint16_t)(0u - dx);
        }
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(dx + 0x0080u));
    }
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, rem);
    if (rem == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x2Fu);
        apu_queue_sound_long(s);
        object_delete_keep_record(s);
        return;
    }
    if (rem & 1u) {
        mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 0x06u));
    }
}
