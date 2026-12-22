#include "mmx_routines.h"

void palette_param_save_offset(MmxState *s) {
    uint8_t off = (uint8_t)((((mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu) << 5) + 0x1Eu) & 0xFFu);
    s->x = (s->x & 0xFF00u) | off;
}

void palette_save_row_1_by_param(MmxState *s) {
    palette_param_save_offset(s);
    uint8_t x = (uint8_t)(s->x & 0xFFu);
    for (int y = 0x1E; y >= 0; y -= 2) {
        mmx_wram_w16(s, 0x1D5FAu + x, mmx_wram_r16(s, WRAM_PALETTE_BUFFER + 32u + (uint32_t)y));
        x = (uint8_t)(x - 2u);
    }
}

void palette_restore_row_1_by_param(MmxState *s) {
    palette_param_save_offset(s);
    uint8_t x = (uint8_t)(s->x & 0xFFu);
    for (int y = 0x1E; y >= 0; y -= 2) {
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + 32u + (uint32_t)y, mmx_wram_r16(s, 0x1D5FAu + x));
        x = (uint8_t)(x - 2u);
    }
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
}

void palette_copy_row_8_to_1_while_alive(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    for (int x = 0x1E; x >= 0; x -= 2) {
        if (x != 0x02) {
            mmx_wram_w16(s, WRAM_PALETTE_BUFFER + 32u + (uint32_t)x, mmx_wram_r16(s, WRAM_PALETTE_BUFFER + 256u + (uint32_t)x));
        }
    }
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
}

void enemy_21_set_bg2_scroll(MmxState *s) {
    mmx_wram_w16(s, 0x00C4u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - mmx_dp_r16(s, 0x34u)));
}

void enemy_21_release_window(MmxState *s) {
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x00u);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 7u, 0x00u);
    mmx_wram_w8(s, 0x00C6u, 0x00u);
    mmx_reg_w8(s, HW_W12SEL, 0x00u);
    mmx_wram_w8(s, 0x00C7u, 0x00u);
    mmx_reg_w8(s, HW_W34SEL, 0x00u);
    mmx_wram_w8(s, 0x1F2Cu, (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) & (uint8_t)~0x40u));
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        mmx_wram_w8(s, WRAM_PALETTE_BUFFER, 0x00u);
        mmx_wram_w8(s, WRAM_PALETTE_BUFFER + 1u, 0x28u);
        mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
    }
}

static void enemy_21_build_window_hdma(MmxState *s) {
    uint16_t ox_off = (mmx_dp_r16(s, OBJ_X_SPEED) < 0xFF00u) ? 0x0000u : 0x0003u;
    uint16_t oy_off = (mmx_dp_r16(s, OBJ_X_SPEED) < 0xFF00u) ? 0x0006u : 0x000Au;
    mmx_wram_w16(s, WRAM_SCRATCH, ox_off);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, oy_off);
    mmx_dp_w16(s, 0x33u, 0x0000u);
    uint16_t base_x = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X)) + ox_off);
    mmx_dp_w16(s, 0x34u, base_x);
    uint16_t start_y = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0020u - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y)) + oy_off);
    mmx_dp_w16(s, 0x36u, start_y);
    if ((start_y & 0x8000u) != 0u || ((uint16_t)(start_y - 0x00E8u) & 0x8000u) == 0u) {
        return;
    }
    uint16_t x = 0x0000u;
    do {
        mmx_wram_w16(s, 0x1D000u + x, 0xFFFFu);
        mmx_wram_w16(s, 0x1D0FFu + x, 0x0000u);
        x = (uint16_t)(x + 2u);
    } while (x < start_y);
    mmx_wram_w16(s, 0x1D000u + x, 0xFFFFu);
    mmx_wram_w16(s, 0x1D0FFu + x, 0x0000u);
    uint16_t end_y = mmx_dp_r16(s, OBJ_ANIM_FLAGS);
    uint16_t xs = mmx_dp_r16(s, OBJ_X_SPEED);
    x = start_y;
    for (;;) {
        uint32_t sum = (uint32_t)mmx_dp_r16(s, 0x33u) + (uint32_t)xs;
        mmx_dp_w16(s, 0x33u, (uint16_t)(sum & 0xFFFFu));
        uint8_t c = (uint8_t)((sum >> 16) & 1u);
        mmx_dp_w8(s, 0x35u, (uint8_t)(mmx_dp_r8(s, 0x35u) + 0xFFu + c));
        uint16_t v = mmx_dp_r16(s, 0x34u);
        if ((v & 0x8000u) != 0u) {
            v = 0x0000u;
        } else if (v >= 0x0100u) {
            v = 0x00FFu;
        }
        mmx_wram_w16(s, 0x1D000u + x, v);
        x = (uint16_t)(x + 1u);
        if (x >= 0x00E8u) {
            break;
        }
        if (x >= end_y) {
            do {
                mmx_wram_w16(s, 0x1D000u + x, 0xFFFFu);
                x = (uint16_t)(x + 2u);
            } while (x < 0x00E8u);
            break;
        }
    }
    mmx_wram_w16(s, 0x1D0E8u, 0xFFFFu);
    mmx_dp_w16(s, 0x33u, 0x0000u);
    uint32_t bx_sum = (uint32_t)(uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X)) + (uint32_t)ox_off;
    mmx_dp_w16(s, 0x34u, (uint16_t)(bx_sum & 0xFFFFu));
    uint8_t carry = (uint8_t)((bx_sum >> 16) & 1u);
    uint16_t ys = mmx_dp_r16(s, OBJ_Y_SPEED);
    x = start_y;
    for (;;) {
        uint32_t sum = (uint32_t)mmx_dp_r16(s, 0x33u) + (uint32_t)ys + (uint32_t)carry;
        mmx_dp_w16(s, 0x33u, (uint16_t)(sum & 0xFFFFu));
        uint8_t c1 = (uint8_t)((sum >> 16) & 1u);
        uint16_t hi_sum = (uint16_t)mmx_dp_r8(s, 0x35u) + 0xFFu + c1;
        mmx_dp_w8(s, 0x35u, (uint8_t)(hi_sum & 0xFFu));
        carry = (uint8_t)((hi_sum >> 8) & 1u);
        uint16_t v = mmx_dp_r16(s, 0x34u);
        if ((v & 0x8000u) != 0u) {
            mmx_wram_w16(s, 0x1D000u + x, 0xFFFFu);
            v = 0x0000u;
        } else {
            carry = (v >= 0x0100u) ? 1u : 0u;
            if (v >= 0x0100u) {
                v = 0x00FFu;
            }
        }
        mmx_wram_w16(s, 0x1D0FFu + x, v);
        x = (uint16_t)(x + 1u);
        if (x >= 0x00E8u) {
            break;
        }
        if (x >= end_y) {
            do {
                mmx_wram_w16(s, 0x1D0FFu + x, 0x0000u);
                x = (uint16_t)(x + 2u);
            } while (x < 0x00E8u);
            break;
        }
        carry = 0u;
    }
}

void enemy_21_view_angle_from_x_speed(MmxState *s) {
    static const uint16_t thresh[6] = { 0xFFE0u, 0xFFA0u, 0xFF60u, 0xFF20u, 0xFEA0u, 0xFE71u };
    uint16_t xs = mmx_dp_r16(s, OBJ_X_SPEED);
    uint8_t y = 0x0Fu;
    for (int i = 0; i < 6; i++) {
        if (((uint16_t)(xs - thresh[i]) & 0x8000u) != 0u) {
            y++;
        }
    }
    mmx_dp_w8(s, 0x38u, y);
}

void enemy_21_view_angle_from_y_speed(MmxState *s) {
    static const uint16_t thresh[6] = { 0xFE71u, 0xFEA0u, 0xFF20u, 0xFF60u, 0xFFA0u, 0xFFE0u };
    uint16_t ys = mmx_dp_r16(s, OBJ_Y_SPEED);
    uint8_t y = 0x17u;
    for (int i = 0; i < 6; i++) {
        if (((uint16_t)(ys - thresh[i]) & 0x8000u) == 0u) {
            y--;
        }
    }
    mmx_dp_w8(s, 0x39u, y);
}

void enemy_21_test_player_in_view(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) != 0u) {
        s->a = s->a & 0xFF00u;
        s->z = true;
        s->n = false;
        return;
    }
    enemy_21_view_angle_from_x_speed(s);
    enemy_21_view_angle_from_y_speed(s);
    mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFE0u));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0x0008u));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + 0x0010u));
    angle_between_points(s);
    if ((s->a & 0xFFu) > mmx_dp_r8(s, 0x38u)) {
        s->a = s->a & 0xFF00u;
        s->z = true;
        s->n = false;
        return;
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0xFFF8u));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + 0xFFF0u));
    angle_between_points(s);
    if ((s->a & 0xFFu) < mmx_dp_r8(s, 0x39u)) {
        s->a = s->a & 0xFF00u;
        s->z = true;
        s->n = false;
        return;
    }
    uint16_t py = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    if (py >= mmx_dp_r16(s, OBJ_ANIM_FLAGS)) {
        s->a = s->a & 0xFF00u;
        s->z = true;
        s->n = false;
        return;
    }
    s->a = (s->a & 0xFF00u) | 0x01u;
    s->z = false;
    s->n = false;
}

void enemy_21_test_player_angle(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) != 0u || mmx_wram_r8(s, 0x1F0Cu) != 0u) {
        s->a = s->a & 0xFF00u;
        s->z = true;
        s->n = false;
        return;
    }
    if ((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFF60u) >= mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        s->a = (s->a & 0xFF00u) | 0xFFu;
        s->z = false;
        s->n = true;
        return;
    }
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0010u));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0009u));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    angle_between_points(s);
    uint8_t ang = (uint8_t)(s->a & 0xFFu);
    if (ang >= 0x1Cu || ang < 0x15u) {
        s->a = s->a & 0xFF00u;
        s->z = true;
        s->n = false;
        return;
    }
    s->a = (s->a & 0xFF00u) | 0x01u;
    s->z = false;
    s->n = false;
}

void enemy_21_spawn_obj_1928_1b(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x1Bu);
    uint8_t p = 0xFFu;
    if (mmx_dp_r8(s, OBJ_SUB_STATE) != 0x06u) {
        prng_next(s);
        p = (uint8_t)(s->a & 0x1Cu);
    }
    mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, p);
    prng_next(s);
    mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)((s->a & 0x000Fu) + mmx_dp_r16(s, OBJ_Y_POS)));
    prng_next(s);
    mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)((s->a & 0x0007u) + 0xFFF4u + mmx_dp_r16(s, OBJ_X_POS)));
}

void enemy_21_spawn_obj_1928_1c(MmxState *s) {
    obj_list_1928_find_free(s);
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x1Cu);
    mmx_dp_w16(s, OBJ_X_SPEED, slot);
    mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
    mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0032u));
    mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0008u));
}

void enemy_21_spawn_shots_0f(MmxState *s) {
    prng_next(s);
    uint8_t y0 = (uint8_t)(s->a & 0x07u);
    mmx_wram_w8(s, WRAM_SCRATCH, mmx_rom_r8(s, 0x06u, (uint16_t)(0xCBCDu + y0)));
    mmx_wram_w8(s, WRAM_SCRATCH + 1u, 0x03u);
    for (int i = 3; i >= 0; i--) {
        mmx_wram_w8(s, WRAM_SCRATCH + 1u, (uint8_t)i);
        enemy_shot_table_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = s->x;
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x0Fu);
        mmx_wram_w8(s, (uint32_t)slot + 0x02u, mmx_wram_r8(s, WRAM_SCRATCH));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, (uint8_t)i);
        uint16_t off = (uint16_t)((uint8_t)i << 1);
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)(mmx_rom_r8(s, 0x06u, (uint16_t)(0xCBD5u + off)) + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_rom_r8(s, 0x06u, (uint16_t)(0xCBD6u + off)) + mmx_dp_r16(s, OBJ_Y_POS) - 0x0020u));
    }
    mmx_wram_w8(s, WRAM_SCRATCH + 1u, 0xFFu);
}

void enemy_21_spawn_item_0a(MmxState *s) {
    item_table_find_free(s);
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x0Au);
    mmx_wram_w8(s, (uint32_t)slot + 0x2Bu, 0x0Au);
    mmx_dp_w16(s, OBJ_Y_SPEED, slot);
    mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
    mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x000Eu));
    mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFEFu));
}

void enemy_21_spawn_obj_1928_1e(MmxState *s) {
    obj_list_1928_find_free(s);
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x1Eu);
    mmx_dp_w16(s, OBJ_ANIM_FLAGS, slot);
    mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
    mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0004u));
}

static void enemy_21_raise_one_child(MmxState *s, uint16_t slot) {
    uint16_t lo = mmx_wram_r16(s, (uint32_t)slot + 7u);
    uint8_t borrow = (lo < 0x0108u) ? 1u : 0u;
    mmx_wram_w16(s, (uint32_t)slot + 7u, (uint16_t)(lo - 0x0108u));
    uint16_t bug_addr = (uint16_t)(0x0009u + (slot & 0x00FFu));
    mmx_wram_w8(s, bug_addr, (uint8_t)(mmx_wram_r8(s, bug_addr) - borrow));
}

void enemy_21_raise_children(MmxState *s) {
    enemy_21_raise_one_child(s, mmx_dp_r16(s, OBJ_X_SPEED));
    enemy_21_raise_one_child(s, mmx_dp_r16(s, OBJ_Y_SPEED));
    enemy_21_raise_one_child(s, mmx_dp_r16(s, OBJ_ANIM_FLAGS));
}

void enemy_21_drop_items(MmxState *s) {
    for (int i = 2; i >= 0; i--) {
        uint16_t y = (uint16_t)(i << 1);
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xCBDDu + y)) + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xCBDFu + y)) + mmx_dp_r16(s, OBJ_Y_POS) - 0x0020u));
        s->a = (s->a & 0xFF00u) | mmx_rom_r8(s, 0x06u, (uint16_t)(0xCBE9u + (uint16_t)i));
        enemy_drop_item(s);
    }
}

void enemy_21_spawn_obj_1928_20(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x20u);
    mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0030u));
    prng_next(s);
    mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)((s->a & 0x003Fu) + mmx_dp_r16(s, OBJ_X_POS)));
}

void enemy_21_intro_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, 0xCBAAu);
    for (uint16_t i = 0u; i < 14u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xCB74u + i)));
    }
    mmx_dp_w16(s, 0x3Bu, 0x012Cu);
    palette_save_row_1_by_param(s);
    enemy_21_spawn_obj_1928_1c(s);
    enemy_21_spawn_item_0a(s);
    enemy_21_spawn_obj_1928_1e(s);
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x01u);
    mmx_dp_w8(s, OBJ_ATTR, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, 0x27u, 0x40u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x40u);
    mmx_dp_w8(s, 0x28u, 0x07u);
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    mmx_dp_w8(s, 0x3Au, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    mmx_dp_w8(s, 0x19u, 0x00u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0xFFu);
    uint8_t param = mmx_dp_r8(s, OBJ_PARAM);
    if ((param & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_wram_w8(s, 0x0BA1u, 0x02u);
    uint16_t s0 = mmx_dp_r16(s, OBJ_X_SPEED);
    mmx_wram_w16(s, (uint32_t)s0 + 8u, (uint16_t)(mmx_wram_r16(s, (uint32_t)s0 + 8u) + 0x0050u));
    uint16_t s1 = mmx_dp_r16(s, OBJ_Y_SPEED);
    mmx_wram_w16(s, (uint32_t)s1 + 8u, (uint16_t)(mmx_wram_r16(s, (uint32_t)s1 + 8u) + 0x0050u));
    uint16_t s2 = mmx_dp_r16(s, OBJ_ANIM_FLAGS);
    mmx_wram_w16(s, (uint32_t)s2 + 8u, (uint16_t)(mmx_wram_r16(s, (uint32_t)s2 + 8u) + 0x0050u));
    uint16_t idx = (uint16_t)((param & 0x7Fu) << 1);
    mmx_wram_w16(s, 0x1F28u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCBECu + idx)));
    mmx_wram_w16(s, 0x1F2Au, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCBF2u + idx)));
    mmx_dp_w16(s, 0x34u, 0x0050u);
    enemy_21_set_bg2_scroll(s);
}

void enemy_21_intro_scroll_in(MmxState *s) {
    enemy_21_set_bg2_scroll(s);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t cam_x = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    if ((uint16_t)(ox + 0xFEE0u) >= cam_x) {
        mmx_wram_w8(s, 0x0BA1u, 0x00u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        return;
    }
    if ((uint16_t)(ox + 0xFF00u) < cam_x) {
        mmx_wram_w16(s, 0x1D61Au, mmx_wram_r16(s, 0x1E5Eu));
        mmx_wram_w16(s, 0x1D61Cu, mmx_wram_r16(s, 0x1E60u));
        mmx_wram_w16(s, 0x1D61Eu, mmx_wram_r16(s, 0x1E68u));
        mmx_wram_w16(s, 0x1D620u, mmx_wram_r16(s, 0x1E6Eu));
        mmx_wram_w16(s, 0x1E5Eu, (uint16_t)(ox + 0xFF60u));
        mmx_wram_w16(s, 0x1E60u, (uint16_t)(ox + 0xFF70u));
        uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
        mmx_wram_w16(s, 0x1E68u, (uint16_t)(oy + 0xFF30u));
        mmx_wram_w16(s, 0x1E6Eu, (uint16_t)(oy + 0xFF80u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        s->a = (s->a & 0xFF00u) | 0x3Cu;
        camera_shake_y_start(s);
        s->a = (s->a & 0xFF00u) | 0x30u;
        apu_queue_sound_at_object_long(s);
    }
}

void enemy_21_intro_wait_camera(MmxState *s) {
    if ((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFEE0u) < mmx_wram_r16(s, WRAM_OBJ_CAMERA_X)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_wram_w8(s, 0x0BA1u, 0x02u);
    }
}

void enemy_21_intro_raise(MmxState *s) {
    enemy_21_raise_children(s);
    enemy_21_spawn_obj_1928_20(s);
    uint16_t lo = mmx_dp_r16(s, 0x33u);
    uint8_t borrow = (lo < 0x0108u) ? 1u : 0u;
    mmx_dp_w16(s, 0x33u, (uint16_t)(lo - 0x0108u));
    uint8_t hi = (uint8_t)(mmx_dp_r8(s, 0x35u) - borrow);
    mmx_dp_w8(s, 0x35u, hi);
    if ((hi & 0x80u) != 0u) {
        uint16_t s0 = mmx_dp_r16(s, OBJ_X_SPEED);
        mmx_wram_w8(s, (uint32_t)s0 + 8u, (uint8_t)(mmx_dp_r8(s, OBJ_Y_POS) + 0x08u));
        uint16_t s1 = mmx_dp_r16(s, OBJ_Y_SPEED);
        mmx_wram_w8(s, (uint32_t)s1 + 0x2Bu, 0x00u);
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_wram_w8(s, 0x0BA1u, 0x00u);
        return;
    }
    enemy_21_set_bg2_scroll(s);
}

void enemy_21_state_intro_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_21_intro_init(s); break;
    case 0x02u: enemy_21_intro_scroll_in(s); break;
    case 0x04u: enemy_21_intro_raise(s); break;
    case 0x06u: enemy_21_intro_wait_camera(s); break;
    default: break;
    }
}

void enemy_21_shots_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, OBJ_ANIM, 0xFFu);
    enemy_21_spawn_shots_0f(s);
}

void enemy_21_wait_timer(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void enemy_21_sub_shots_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_21_shots_init(s); break;
    case 0x02u: enemy_21_wait_timer(s); break;
    default: break;
    }
}

void enemy_21_pick_sub_state(MmxState *s) {
    uint8_t x = (uint8_t)((s->x & 0xFFu) ^ 0x01u);
    s->x = (s->x & 0xFF00u) | x;
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_rom_r8(s, 0x06u, (uint16_t)(0xCBB6u + x)));
}

void enemy_21_sub_idle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_ANIM, 0x14u);
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t != 0u) {
        return;
    }
    uint8_t x = (uint8_t)((mmx_dp_r8(s, OBJ_PARAM) & 0x03u) << 2);
    if ((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFC0u) >= mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        x = (uint8_t)(x + 2u);
    }
    prng_next(s);
    if ((s->a & 0x0003u) != 0u) {
        x = (uint8_t)(x + 1u);
    }
    s->x = x;
    uint8_t st = mmx_rom_r8(s, 0x06u, (uint16_t)(0xCBB6u + x));
    mmx_dp_w8(s, OBJ_SUB_STATE, st);
    mmx_dp_w8(s, 0x03u, 0x00u);
    if (st == mmx_dp_r8(s, OBJ_TILE_BASE)) {
        uint8_t r = (uint8_t)(mmx_dp_r8(s, 0x19u) + 1u);
        mmx_dp_w8(s, 0x19u, r);
        if (r >= 0x02u) {
            enemy_21_pick_sub_state(s);
            mmx_dp_w8(s, 0x19u, 0x00u);
        }
    } else {
        mmx_dp_w8(s, 0x19u, 0x00u);
    }
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0x02u) {
        if (mmx_dp_r8(s, OBJ_PROBE_X) != 0u && (mmx_wram_r8(s, 0x1F2Cu) & 0x40u) == 0u) {
            mmx_wram_w8(s, 0x1F2Cu, (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) | 0x40u));
        } else {
            enemy_21_pick_sub_state(s);
        }
    }
    if (mmx_dp_r8(s, 0x3Au) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_dp_r8(s, OBJ_SUB_STATE));
}

void enemy_21_sub_charge_beam(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x2Cu, (uint8_t)(mmx_dp_r8(s, 0x2Cu) + 1u));
        mmx_dp_w8(s, OBJ_ANIM, 0x78u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x78u);
        mmx_dp_w8(s, 0x36u, 0x00u);
        mmx_dp_w8(s, 0x37u, 0x00u);
        if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0x06u) {
            uint8_t mask = (mmx_dp_r8(s, 0x3Au) == 0u) ? 0x03u : 0x00u;
            mmx_wram_w8(s, WRAM_SCRATCH, mask);
            mmx_dp_w8(s, 0x3Au, 0x00u);
            prng_next(s);
            uint8_t v = (uint8_t)((s->a & 0xFFu) & mask);
            mmx_dp_w8(s, OBJ_X_ACCEL, v);
            if (v == 0u && mmx_dp_r8(s, 0x3Bu) != 0u) {
                mmx_dp_w8(s, OBJ_X_ACCEL, 0x01u);
            }
        }
        return;
    }
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    enemy_21_spawn_obj_1928_1b(s);
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x1Fu) == 0u) {
        uint8_t sfx = (mmx_dp_r8(s, OBJ_SUB_STATE) == 0x06u) ? 0x32u : 0x31u;
        s->a = (s->a & 0xFF00u) | sfx;
        apu_queue_sound_at_object_long(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    bool stop = (t == 0u);
    if (!stop) {
        enemy_21_test_player_angle(s);
        if (s->z) {
            return;
        }
        stop = s->n;
    }
    if (stop) {
        uint16_t p = mmx_dp_r16(s, 0x36u);
        if (p != 0u) {
            mmx_wram_w8(s, (uint32_t)p + 0x0Bu, (uint8_t)(mmx_wram_r8(s, (uint32_t)p + 0x0Bu) + 1u));
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    uint16_t vx;
    if (mmx_dp_r8(s, OBJ_SUB_STATE) != 0x06u) {
        vx = ((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u) != 0u) ? 0x01C0u : 0x0200u;
    } else {
        uint16_t idx = ((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u) != 0u) ? 4u : 0u;
        if (mmx_dp_r8(s, OBJ_X_ACCEL) != 0u) {
            idx = (uint16_t)(idx + 2u);
        }
        vx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xCBAEu + idx));
    }
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    uint32_t sum = (uint32_t)mmx_wram_r16(s, WRAM_PLAYER_X_SUB) + (uint32_t)vx;
    mmx_wram_w16(s, WRAM_PLAYER_X_SUB, (uint16_t)(sum & 0xFFFFu));
    uint8_t carry = (uint8_t)((sum >> 16) & 1u);
    uint8_t ext = ((vx & 0x8000u) != 0u) ? 0xFFu : 0x00u;
    mmx_wram_w8(s, WRAM_SCRATCH, ext);
    mmx_wram_w8(s, WRAM_PLAYER_X_POS + 1u, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_X_POS + 1u) + ext + carry));
}

void enemy_21_window_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, (uint8_t)(mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE) + 1u));
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 7u, (uint8_t)(mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE + 7u) + 1u));
    mmx_dp_w8(s, OBJ_FRAME, 0x00u);
    mmx_dp_w8(s, 0x3Au, 0x00u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0xFF80u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF80u);
    mmx_dp_w16(s, OBJ_SPRITE_LIST, 0x0002u);
    uint16_t af = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0020u - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y)) + 0x0002u);
    mmx_dp_w16(s, OBJ_ANIM_FLAGS, af);
    if ((mmx_wram_r16(s, WRAM_PLAYER_HEALTH) & 0x007Fu) != 0u) {
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER, 0x231Du);
    }
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
    enemy_21_build_window_hdma(s);
}

void enemy_21_window_enable(MmxState *s) {
    mmx_wram_w8(s, 0x00C6u, 0x88u);
    mmx_reg_w8(s, HW_W12SEL, 0x88u);
    mmx_wram_w8(s, 0x00C7u, 0x08u);
    mmx_reg_w8(s, HW_W34SEL, 0x08u);
    mmx_wram_w8(s, 0x00C8u, 0x00u);
    mmx_reg_w8(s, HW_WOBJSEL, 0x00u);
    mmx_reg_w8(s, HW_WBGLOG, 0x00u);
    mmx_reg_w8(s, HW_WOBJLOG, 0x00u);
    mmx_wram_w8(s, 0x00CEu, 0x07u);
    mmx_reg_w8(s, HW_TMW, 0x07u);
    mmx_wram_w8(s, 0x00CFu, 0x00u);
    mmx_reg_w8(s, HW_TSW, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x04u);
}

void enemy_21_window_expand(MmxState *s) {
    uint16_t sl = (uint16_t)(mmx_dp_r16(s, OBJ_SPRITE_LIST) + 0x0006u);
    mmx_dp_w16(s, OBJ_SPRITE_LIST, sl);
    if (sl >= 0x00C0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        return;
    }
    uint16_t af = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0020u - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y)) + sl);
    mmx_dp_w16(s, OBJ_ANIM_FLAGS, af);
    enemy_21_test_player_in_view(s);
    if (!s->z) {
        mmx_dp_w8(s, 0x3Au, (uint8_t)(mmx_dp_r8(s, 0x3Au) + 1u));
    }
    enemy_21_build_window_hdma(s);
}

void enemy_21_window_open_sweep(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) + 0xFFFCu));
    uint16_t ys = (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) + 0x0004u);
    mmx_dp_w16(s, OBJ_Y_SPEED, ys);
    if (((uint16_t)(ys - 0xFFC0u) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFF40u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFFC0u);
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x01u);
    }
    enemy_21_test_player_in_view(s);
    if (!s->z) {
        mmx_dp_w8(s, 0x3Au, (uint8_t)(mmx_dp_r8(s, 0x3Au) + 1u));
    }
    enemy_21_build_window_hdma(s);
}

void enemy_21_accel_x(MmxState *s) {
    uint16_t delta = (mmx_dp_r8(s, OBJ_ANIM) == 0u) ? 0xFFFCu : 0x0004u;
    mmx_wram_w16(s, WRAM_SCRATCH, delta);
    uint16_t nx = (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) + delta);
    uint16_t cmp = (uint16_t)(nx - 0xFE70u);
    s->n = ((cmp & 0x8000u) != 0u);
    if (!s->n) {
        mmx_dp_w16(s, OBJ_X_SPEED, nx);
    }
}

void enemy_21_accel_y(MmxState *s) {
    uint16_t delta = (mmx_dp_r8(s, OBJ_ANIM) == 0u) ? 0xFFFDu : 0x0003u;
    mmx_wram_w16(s, WRAM_SCRATCH, delta);
    uint16_t ny = (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) + delta);
    s->n = ((ny & 0x8000u) != 0u);
    if (s->n) {
        mmx_dp_w16(s, OBJ_Y_SPEED, ny);
    }
}

void enemy_21_window_step_pattern(MmxState *s) {
    bool stop = (mmx_dp_r8(s, 0x3Au) != 0u);
    if (!stop) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) - 1u);
        mmx_dp_w8(s, OBJ_X_ACCEL, t);
        if (t == 0u) {
            uint8_t g = mmx_dp_r8(s, OBJ_GRAVITY);
            mmx_dp_w8(s, OBJ_GRAVITY, (uint8_t)(g + 2u));
            uint8_t cmd = mmx_rom_r8(s, 0x06u, (uint16_t)(0xCBC2u + g));
            if ((cmd & 0x80u) != 0u) {
                stop = true;
            } else {
                mmx_dp_w8(s, OBJ_ANIM, cmd);
                mmx_dp_w8(s, OBJ_X_ACCEL, mmx_rom_r8(s, 0x06u, (uint16_t)(0xCBC3u + g)));
            }
        }
    }
    if (stop) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_dp_w8(s, OBJ_ANIM, 0x10u);
    } else if (mmx_dp_r8(s, OBJ_ANIM) == 0u) {
        enemy_21_accel_x(s);
        if (!s->n) {
            enemy_21_accel_y(s);
        }
    } else {
        enemy_21_accel_y(s);
        if (s->n) {
            enemy_21_accel_x(s);
        }
    }
    enemy_21_test_player_in_view(s);
    if (!s->z) {
        mmx_dp_w8(s, 0x3Au, (uint8_t)(mmx_dp_r8(s, 0x3Au) + 1u));
    }
    enemy_21_build_window_hdma(s);
}

void enemy_21_window_hold(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        return;
    }
    enemy_21_test_player_in_view(s);
    if (!s->z) {
        mmx_dp_w8(s, 0x3Au, (uint8_t)(mmx_dp_r8(s, 0x3Au) + 1u));
    }
    enemy_21_build_window_hdma(s);
}

void enemy_21_window_close_sweep(MmxState *s) {
    uint16_t xs = (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) + 0x0004u);
    mmx_dp_w16(s, OBJ_X_SPEED, xs);
    uint16_t ys = (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) + 0xFFFCu);
    mmx_dp_w16(s, OBJ_Y_SPEED, ys);
    if (((uint16_t)(ys - xs) & 0x8000u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        enemy_21_release_window(s);
        return;
    }
    enemy_21_test_player_in_view(s);
    if (!s->z) {
        mmx_dp_w8(s, 0x3Au, (uint8_t)(mmx_dp_r8(s, 0x3Au) + 1u));
    }
    enemy_21_build_window_hdma(s);
}

void enemy_21_sub_window_dispatch(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PROBE_X) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        enemy_21_release_window(s);
        return;
    }
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_21_window_init(s); break;
    case 0x02u: enemy_21_window_enable(s); break;
    case 0x04u: enemy_21_window_expand(s); break;
    case 0x06u: enemy_21_window_open_sweep(s); break;
    case 0x08u: enemy_21_window_step_pattern(s); break;
    case 0x0Au: enemy_21_window_hold(s); break;
    case 0x0Cu: enemy_21_window_close_sweep(s); break;
    default: break;
    }
    if (mmx_dp_r16(s, OBJ_FRAME) == 0x0000u) {
        for (uint16_t i = 0u; i < 20u; i++) {
            mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xCB82u + i)));
        }
        for (uint32_t i = 0u; i < 0xE1u; i++) {
            mmx_wram_w8(s, 0x1D1FEu + i, mmx_wram_r8(s, 0x1D000u + i));
        }
        for (uint32_t i = 0u; i < 0xE1u; i++) {
            mmx_wram_w8(s, 0x1D2FDu + i, mmx_wram_r8(s, 0x1D0FFu + i));
        }
    } else {
        for (uint16_t i = 0u; i < 20u; i++) {
            mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xCB96u + i)));
        }
        for (uint32_t i = 0u; i < 0xE1u; i++) {
            mmx_wram_w8(s, 0x1D3FCu + i, mmx_wram_r8(s, 0x1D000u + i));
        }
        for (uint32_t i = 0u; i < 0xE1u; i++) {
            mmx_wram_w8(s, 0x1D4FBu + i, mmx_wram_r8(s, 0x1D0FFu + i));
        }
    }
    mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(mmx_dp_r8(s, OBJ_FRAME) ^ 0x01u));
}

void enemy_21_state_active(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 1u);
    if ((t & 0x80u) != 0u) {
        t = 0x00u;
    }
    mmx_dp_w8(s, 0x3Bu, t);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_21_sub_idle(s); break;
    case 0x02u: enemy_21_sub_window_dispatch(s); break;
    case 0x04u: enemy_21_sub_charge_beam(s); break;
    case 0x06u: enemy_21_sub_charge_beam(s); break;
    case 0x08u: enemy_21_sub_shots_dispatch(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_PROBE_Y) != 0u) {
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
        palette_restore_row_1_by_param(s);
    }
    enemy_test_player_shots(s);
    if (!s->z) {
        if (s->n) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            mmx_dp_w8(s, 0x27u, 0x00u);
        } else {
            mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_Y) + 1u));
            mmx_dp_w8(s, 0x3Du, 0x0Au);
            mmx_dp_w8(s, 0x28u, 0x05u);
            palette_copy_row_8_to_1_while_alive(s);
        }
    }
    uint8_t inv = mmx_dp_r8(s, 0x3Du);
    if (inv != 0u) {
        inv = (uint8_t)(inv - 1u);
        mmx_dp_w8(s, 0x3Du, inv);
        if (inv == 0u) {
            mmx_dp_w8(s, 0x28u, 0x01u);
        }
    }
    enemy_contact_damage(s);
}

void enemy_21_state_die(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_ANIM, 0x78u);
        s->a = (s->a & 0xFF00u) | 0x21u;
        apu_queue_sound_at_object_long(s);
        if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0x02u) {
            enemy_21_release_window(s);
        }
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t == 0u) {
        mmx_wram_w16(s, 0x002Cu, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFE0u));
        mmx_wram_w16(s, 0x1E5Eu, mmx_wram_r16(s, 0x1D61Au));
        mmx_wram_w16(s, 0x1E60u, mmx_wram_r16(s, 0x1D61Cu));
        mmx_wram_w16(s, 0x1E68u, mmx_wram_r16(s, 0x1D61Eu));
        mmx_wram_w16(s, 0x1E6Eu, mmx_wram_r16(s, 0x1D620u));
        s->a = s->a & 0xFF00u;
        tile_patch_apply_at(s);
        enemy_21_drop_items(s);
        object_delete_keep_record(s);
        return;
    }
    if (mmx_wram_r8(s, WRAM_VRAM_DMA_LOAD) < 0x20u) {
        mmx_wram_w16(s, 0x002Cu, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFE0u));
        uint8_t patch = ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x02u) != 0u) ? 0x05u : 0x00u;
        s->a = (s->a & 0xFF00u) | patch;
        tile_patch_apply_at(s);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0000u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x003Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x07u);
    object_spawn_effect_random(s);
}

void enemy_type_21(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_21_state_intro_dispatch(s); break;
    case 0x02u: enemy_21_state_active(s); break;
    case 0x04u: enemy_21_state_die(s); break;
    default: break;
    }
}
