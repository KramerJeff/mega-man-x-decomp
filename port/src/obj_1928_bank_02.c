#include "mmx_routines.h"

void object_spawn_obj_1928_0c_below(MmxState *s) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x0Cu);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x03u);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0010u));
    prng_next(s);
    uint16_t rx = s->a & 0x001Fu;
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(rx + mmx_dp_r16(s, OBJ_X_POS) - 0x0010u));
}

void obj_1928_10_state_wait_delete(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_keep_record(s);
        return;
    }
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0x1Du) {
        object_update_visibility_wide(s);
    } else {
        object_update_visibility(s);
    }
}

void obj_1928_10_state_hold_last(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
    }
    object_update_visibility(s);
}

void obj_1928_10_state_loop(MmxState *s) {
    object_anim_advance(s);
    object_update_visibility(s);
}

void obj_1928_10_state_hold_wide(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
    }
    object_update_visibility_wide(s);
}

void obj_1928_type_10(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        uint8_t y = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) << 2);
        uint8_t gfx = mmx_rom_r8(s, s->db, (uint16_t)(0xDD21u + y));
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + gfx));
        uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x70u) | (mmx_wram_r8(s, WRAM_GFX_SET_ATTR + gfx) & 0x0Fu));
        mmx_dp_w8(s, OBJ_ATTR, attr);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, mmx_rom_r8(s, s->db, (uint16_t)(0xDD24u + y)));
        mmx_dp_w8(s, OBJ_ANIM, mmx_rom_r8(s, s->db, (uint16_t)(0xDD22u + y)));
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_rom_r8(s, s->db, (uint16_t)(0xDD23u + y)));
        object_anim_start(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: obj_1928_10_state_wait_delete(s); break;
        case 0x02u: obj_1928_10_state_hold_last(s); break;
        case 0x04u: obj_1928_10_state_loop(s); break;
        case 0x06u: obj_1928_10_state_hold_wide(s); break;
        default: break;
    }
}

void obj_1928_13_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 35u));
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 35u) | 0x30u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0x27u);
    s->a = (uint16_t)((s->a & 0xFF00u) | (mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu));
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    object_update_visibility_wide(s);
}

void obj_1928_13_state_active(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PARAM) & 0x80u) {
        object_apply_accel_down(s);
    }
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_keep_record(s);
    } else {
        object_update_visibility_wide(s);
    }
}

void obj_1928_type_13(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_13_state_init(s); break;
        case 0x02u: obj_1928_13_state_active(s); break;
        default: break;
    }
}

void obj_1928_type_17_tile_above(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0012u));
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    block_map_offset_at_long(s);
    uint16_t blk = mmx_wram_r16(s, WRAM_LAYER1_BLOCK_MAP + s->x);
    uint16_t cptr = mmx_wram_r16(s, WRAM_STAGE_COLLISION_PTR);
    uint8_t cbank = mmx_wram_r8(s, WRAM_STAGE_COLLISION_PTR + 2u);
    mmx_wram_w16(s, 0x0010u, cptr);
    mmx_wram_w16(s, 0x0012u, mmx_wram_r16(s, WRAM_STAGE_COLLISION_PTR + 2u));
    uint8_t tile = mmx_rom_r8(s, cbank, (uint16_t)(cptr + blk));
    s->a = (uint16_t)(tile & 0xFFu);
    s->dp = saved_dp;
}

void obj_1928_17_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ANIM, 0x2Bu);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 41u));
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x25u));
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    s->a = (uint16_t)((s->a & 0xFF00u) | p);
    object_anim_start(s);
    if (p == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
    } else {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
    }
    object_update_visibility(s);
}

void obj_1928_17_state_follow_parent(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, (uint32_t)(parent + 0x03u)) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void obj_1928_17_state_rise_water(MmxState *s) {
    object_apply_speed_y(s);
    obj_1928_type_17_tile_above(s);
    uint8_t tile = (uint8_t)(s->a & 0xFFu);
    if (tile == 0x0Eu || tile == 0x0Du) {
        object_anim_advance(s);
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) != 0u) {
            return;
        }
    }
    object_delete_keep_record(s);
}

void obj_1928_type_17(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_17_state_init(s); break;
        case 0x02u: obj_1928_17_state_follow_parent(s); break;
        case 0x04u: obj_1928_17_state_rise_water(s); break;
        default: break;
    }
}

void obj_1928_18_spawn_splash(MmxState *s) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x0Cu);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x83u);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0010u));
    prng_next(s);
    uint16_t rx = s->a & 0x000Fu;
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, rx);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0008u + rx));
}

void obj_1928_type_18(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        obj_list_1928_collect_same_type(s);
        if ((s->y & 0xFFu) != 0u) {
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 41u));
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        mmx_dp_w8(s, 0x1Fu, 0xFFu);
        mmx_dp_w8(s, OBJ_ANIM, 0x2Bu);
        s->a = 0x1D03u;
        object_anim_start(s);
        return;
    }
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)((mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + 0x0008u) & 0xFFF0u));
    uint16_t saved_px = mmx_dp_r16(s, OBJ_PROBE_X);
    mmx_dp_w16(s, OBJ_PROBE_X, 0x0800u);
    object_probe_tile_long(s);
    uint8_t tile = (uint8_t)(s->a & 0xFFu);
    mmx_dp_w16(s, OBJ_PROBE_X, saved_px);
    uint8_t psub = mmx_wram_r8(s, WRAM_PLAYER_SUB_STATE);
    if (tile == 0x0Eu) {
        uint8_t last = mmx_dp_r8(s, 0x1Fu);
        bool draw = true;
        if (psub == 0x04u || psub == 0x02u || psub == 0x14u) {
            if (psub == last) {
                if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) == 0u) {
                    obj_1928_18_spawn_splash(s);
                }
                object_anim_advance(s);
            } else {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
                mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 1u));
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
                object_anim_start(s);
            }
        } else if (psub == 0x00u) {
            if (last != 0x00u) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
                mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 1u));
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
                object_anim_start(s);
            } else if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0x04u) {
                if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
                    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                    mmx_dp_w8(s, 0x03u, 0x00u);
                }
                object_anim_advance(s);
            } else if (mmx_dp_r8(s, 0x03u) != 0u) {
                object_anim_advance(s);
            } else {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                mmx_dp_w8(s, 0x03u, 0x01u);
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
                object_anim_start(s);
            }
        } else {
            draw = false;
        }
        if (draw) {
            mmx_dp_w8(s, OBJ_ATTR, (mmx_wram_r8(s, 0x0BB9u) & 0x40u) ? 0x65u : 0x25u);
            object_update_visibility(s);
        }
    }
    mmx_dp_w8(s, 0x1Fu, mmx_wram_r8(s, WRAM_PLAYER_SUB_STATE));
}

void obj_1928_type_19(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) == 0u) {
        mmx_dp_w8(s, OBJ_TYPE, 0x11u);
        obj_list_1d08_collect_same_type(s);
        if ((s->y & 0xFFu) == 0u) {
            mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x00u);
            mmx_wram_w8(s, WRAM_COLDATA_RED, 0x00u);
            mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x00u);
            mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x00u);
            mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x13u);
            mmx_reg_w8(s, HW_TM, 0x13u);
            mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0xBDu);
            obj_list_1d08_find_free(s);
            uint16_t slot = s->x;
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x11u);
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x04u);
            mmx_wram_w8(s, (uint32_t)(slot + 0x04u), 0x00u);
        }
        object_delete_keep_record(s);
        return;
    }
    mmx_dp_w8(s, OBJ_TYPE, 0x10u);
    obj_list_1d08_collect_same_type(s);
    if ((s->y & 0xFFu) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    mmx_wram_w8(s, WRAM_VRAM_CLEAR_MASK, 0x04u);
    for (uint32_t i = 0; i < 0x0880u; i += 2u) {
        mmx_wram_w16(s, 0x1D000u + i, 0x2002u);
    }
    uint8_t q = mmx_wram_r8(s, WRAM_VRAM_QUEUE_SIZE);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE + q + 0u, 0x80u);
    mmx_wram_w16(s, WRAM_VRAM_QUEUE + q + 1u, 0x0BC0u);
    mmx_wram_w16(s, WRAM_VRAM_QUEUE + q + 3u, 0x0880u);
    mmx_wram_w16(s, WRAM_VRAM_QUEUE + q + 5u, 0xD000u);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE + q + 7u, 0x7Fu);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE_SIZE, (uint8_t)(q + 8u));
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x13u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x02u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x7Fu);
    mmx_wram_w8(s, WRAM_PALETTE_BUFFER + 3u, 0x55u);
    mmx_wram_w8(s, WRAM_PALETTE_BUFFER + 2u, 0x65u);
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) | 0x01u));
    obj_list_1d08_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x10u);
        uint16_t saved_dp = s->dp;
        s->dp = slot;
        obj_1d08_type_10(s);
        s->dp = saved_dp;
    }
    object_delete_keep_record(s);
}

void obj_1928_type_1a(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_ANIM, 0x30u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x08u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, OBJ_FRAME));
        object_anim_start(s);
        return;
    }
    object_apply_accel_down_left(s);
    if ((int16_t)(0xFE00u - mmx_dp_r16(s, OBJ_Y_SPEED)) >= 0) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
    }
    uint16_t lim = (uint16_t)(mmx_wram_r16(s, 0x1E5Cu) + 0x0140u);
    if (lim >= mmx_dp_r16(s, OBJ_Y_POS)) {
        uint16_t saved_px = mmx_dp_r16(s, OBJ_PROBE_X);
        mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x10u);
        object_probe_tile_long(s);
        mmx_dp_w16(s, OBJ_PROBE_X, saved_px);
        if ((s->a & 0xFFu) == 0x0Du) {
            if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x1Fu) == 0u) {
                object_spawn_obj_1928_0c_below(s);
            }
            if (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 1u) {
                object_update_visibility(s);
            }
            return;
        }
    }
    object_spawn_effect_here(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x3Cu);
    camera_shake_y_start(s);
    object_delete_keep_record(s);
}

void obj_1928_1b_sub_arc_init(MmxState *s) {
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + mmx_rom_r16(s, s->db, (uint16_t)(0xDE2Du + p))));
    uint16_t x = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_rom_r16(s, s->db, (uint16_t)(0xDE2Bu + p)));
    mmx_dp_w16(s, OBJ_X_POS, x);
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, x);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xDE4Bu + p)));
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xDE4Du + p)));
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x10u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
}

void obj_1928_1b_sub_arc_move(MmxState *s) {
    uint8_t dx = (uint8_t)((mmx_dp_r16(s, OBJ_X_POS) - mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR)) & 0xFFu);
    if (dx >= mmx_rom_r8(s, s->db, (uint16_t)(0xDE2Bu + mmx_dp_r8(s, OBJ_PARAM)))) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_apply_accel_down_right(s);
    object_anim_advance(s);
}

void obj_1928_1b_sub_burst_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    prng_next(s);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xDE6Bu + (s->a & 0x1Cu))));
    prng_next(s);
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xDE6Du + (s->a & 0x001Cu))));
    mmx_dp_w8(s, 0x10u, 0x3Cu);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x10u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
}

void obj_1928_1b_sub_burst_move(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
    mmx_dp_w8(s, 0x10u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_apply_accel_up_right(s);
    if ((mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, 0x00u);
    }
    if ((int8_t)(0x02u - mmx_dp_r8(s, OBJ_Y_SPEED + 1u)) < 0) {
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0x02u);
    }
}

void obj_1928_1b_weave_fast(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
        mmx_dp_w8(s, 0x10u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x10u, 0x0Fu);
            mmx_dp_w8(s, 0x03u, 0x01u);
            mmx_dp_w16(s, OBJ_X_SPEED, 0xFB83u);
        }
        object_apply_accel_down_left(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
    mmx_dp_w8(s, 0x10u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x10u, 0x0Fu);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x047Du);
    }
    object_apply_accel_down_right(s);
}

void obj_1928_1b_weave_slow(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
        mmx_dp_w8(s, 0x10u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x10u, 0x39u);
            mmx_dp_w8(s, 0x03u, 0x01u);
            mmx_dp_w16(s, OBJ_X_SPEED, 0xFE40u);
        }
        object_apply_accel_down_left(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
    mmx_dp_w8(s, 0x10u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x10u, 0x39u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x01C0u);
    }
    object_apply_accel_down_right(s);
}

void obj_1928_1b_face_by_speed(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, 0x25u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    if (mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) {
        mmx_dp_w8(s, OBJ_ATTR, 0x05u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    }
}

void obj_1928_1b_state_active(MmxState *s) {
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    if ((p & 0x80u) == 0u) {
        switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
            case 0x00u: obj_1928_1b_sub_arc_init(s); break;
            case 0x02u: obj_1928_1b_sub_arc_move(s); break;
            default: break;
        }
    } else if (p != 0x80u) {
        switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
            case 0x00u: obj_1928_1b_sub_burst_init(s); break;
            case 0x02u: obj_1928_1b_sub_burst_move(s); break;
            default: break;
        }
    } else {
        uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        if (mmx_wram_r8(s, (uint32_t)(parent + OBJ_SUB_STATE)) != 0u) {
            obj_1928_1b_weave_fast(s);
            obj_1928_1b_face_by_speed(s);
        } else {
            if (mmx_wram_r8(s, (uint32_t)(parent + OBJ_PARAM)) >= 0xEEu) {
                mmx_dp_w8(s, OBJ_ATTR, 0x25u);
                mmx_dp_w8(s, OBJ_X_ACCEL, 0x08u);
                mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
                mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
            }
            obj_1928_1b_weave_slow(s);
        }
        uint16_t saved_px = mmx_dp_r16(s, OBJ_PROBE_X);
        mmx_dp_w16(s, OBJ_PROBE_X, 0x0000u);
        object_probe_tile_long(s);
        if (s->a == 0x000Eu) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
        }
        mmx_dp_w16(s, OBJ_PROBE_X, saved_px);
        object_test_out_of_range(s);
        if (s->c) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
        }
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void obj_1928_1b_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_ATTR, 0x25u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 24u));
    uint8_t hi = (uint8_t)(s->a >> 8);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0x80u) {
        mmx_dp_w8(s, 0x10u, 0x0Fu);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x50u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x047Du);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
        hi = 0x01u;
    }
    mmx_dp_w8(s, OBJ_ANIM, 0x1Au);
    s->a = (uint16_t)(((uint16_t)hi << 8) | 0x03u);
    object_anim_start(s);
    obj_1928_1b_state_active(s);
}

void obj_1928_1b_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void obj_1928_type_1b(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_1b_state_init(s); break;
        case 0x02u: obj_1928_1b_state_active(s); break;
        case 0x04u: obj_1928_1b_state_delete(s); break;
        default: break;
    }
}

void obj_1928_1c_state_follow(MmxState *s) {
    uint8_t base_attr = mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 49u);
    mmx_dp_w8(s, OBJ_ATTR, base_attr);
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, (uint32_t)(parent + 0x2Au)) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(base_attr & (uint8_t)~0x0Eu));
    }
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_ATTR, base_attr);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0100u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void obj_1928_1c_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 49u));
    mmx_dp_w8(s, OBJ_ANIM, 0x33u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
    object_anim_start(s);
    obj_1928_1c_state_follow(s);
}

void obj_1928_1c_state_offscreen(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
        return;
    }
    object_apply_accel_down_left(s);
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_LOADING) & 1u) == 0u) {
        object_update_visibility(s);
    }
}

void obj_1928_type_1c(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_1c_state_init(s); break;
        case 0x02u: obj_1928_1c_state_follow(s); break;
        case 0x04u: obj_1928_1c_state_offscreen(s); break;
        default: break;
    }
}

void obj_1928_1e_state_follow(MmxState *s) {
    uint8_t base_attr = mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 49u);
    mmx_dp_w8(s, OBJ_ATTR, base_attr);
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x80u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(base_attr & (uint8_t)~0x0Eu));
    }
    if (mmx_wram_r8(s, parent) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_ATTR, base_attr);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFEE0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
    }
    if (mmx_wram_r8(s, (uint32_t)(parent + OBJ_STATE)) != 0u) {
        uint8_t psub = mmx_wram_r8(s, (uint32_t)(parent + OBJ_SUB_STATE));
        if (psub == 0x04u) {
            if (mmx_wram_r8(s, (uint32_t)(parent + 0x2Cu)) != 0u) {
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
                object_anim_start(s);
            }
            object_anim_advance(s);
        } else if (psub == 0x06u) {
            if (mmx_wram_r8(s, (uint32_t)(parent + 0x2Cu)) != 0u) {
                uint8_t anim = (mmx_wram_r8(s, (uint32_t)(parent + OBJ_X_ACCEL)) != 0u) ? 0x03u : 0x07u;
                s->a = (uint16_t)((s->a & 0xFF00u) | anim);
                object_anim_start(s);
            }
            object_anim_advance(s);
        }
    }
    object_update_visibility(s);
}

void obj_1928_1e_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 49u));
    mmx_dp_w8(s, OBJ_ANIM, 0x33u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
    object_anim_start(s);
    obj_1928_1e_state_follow(s);
}

void obj_1928_1e_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void obj_1928_type_1e(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_1e_state_init(s); break;
        case 0x02u: obj_1928_1e_state_follow(s); break;
        case 0x04u: obj_1928_1e_state_delete(s); break;
        default: break;
    }
}

void obj_1928_1f_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_PARAM, 0x00u);
    mmx_dp_w8(s, 0x18u, 0x00u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 45u) & 0xFEu));
    mmx_dp_w8(s, OBJ_ANIM, 0x36u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
}

void obj_1928_1f_state_follow(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)));
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x20u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    }
    object_anim_advance(s);
    object_update_visibility_wide(s);
}

void obj_1928_1f_state_rise(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_up(s);
    object_update_visibility_wide(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
    }
}

void obj_1928_type_1f(MmxState *s) {
    object_test_out_of_range(s);
    if (!s->c) {
        uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) + 1u);
        mmx_dp_w8(s, OBJ_PARAM, p);
        if (p == 0x06u) {
            mmx_dp_w8(s, OBJ_PARAM, 0x00u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Cu);
            apu_queue_sound_at_object_long(s);
        }
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_1f_state_init(s); break;
        case 0x02u: obj_1928_1f_state_follow(s); break;
        case 0x04u: obj_1928_1f_state_rise(s); break;
        default: break;
    }
}

void obj_1928_20_state_fall(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
    mmx_dp_w8(s, 0x10u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_apply_accel_down_left(s);
    if (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 1u) {
        object_update_visibility(s);
    }
    object_anim_advance(s);
}

void obj_1928_20_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 56u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 56u));
    prng_next(s);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xDE8Bu + (s->a & 0x0006u))));
    prng_next(s);
    uint16_t vy = mmx_rom_r16(s, s->db, (uint16_t)(0xDE93u + (s->a & 0x0006u)));
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x04u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, 0x10u, 0x78u);
    mmx_dp_w8(s, OBJ_ANIM, 0x39u);
    s->a = (uint16_t)(vy & 0xFF00u);
    object_anim_start(s);
    obj_1928_20_state_fall(s);
}

void obj_1928_20_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void obj_1928_type_20(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_20_state_init(s); break;
        case 0x02u: obj_1928_20_state_fall(s); break;
        case 0x04u: obj_1928_20_state_delete(s); break;
        default: break;
    }
}

void obj_1928_21_spawn_obj_1928_09(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x07u) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x09u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x80u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), 0x00u);
    prng_next(s);
    uint16_t rx = s->a & 0x000Fu;
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, rx);
    prng_next(s);
    uint16_t ry = s->a & 0x000Fu;
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, ry);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0011u + rx));
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFEDu + ry));
}

void obj_1928_type_21(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) {
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        uint8_t idx = (uint8_t)(p & 0x07u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, mmx_rom_r8(s, s->db, (uint16_t)(0xDE9Eu + idx)));
        uint16_t xspd = mmx_rom_r16(s, s->db, (uint16_t)(0xDEA6u + (uint16_t)(idx << 1)));
        mmx_dp_w16(s, OBJ_X_SPEED, xspd);
        uint8_t kind = (uint8_t)((p & 0x30u) >> 4);
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, kind);
        uint8_t gfx = mmx_rom_r8(s, s->db, (uint16_t)(0xDE9Bu + kind));
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + gfx));
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + gfx));
        mmx_dp_w8(s, OBJ_ANIM, (uint8_t)(0x3Au + kind));
        s->a = (uint16_t)(xspd & 0xFF00u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM) & 0x7Fu) == 0x3Cu) {
        obj_1928_21_spawn_obj_1928_09(s);
    }
    object_apply_speed_x(s);
    object_update_visibility_wide(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    object_anim_advance(s);
}

void obj_1928_type_22(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x34u));
        mmx_dp_w8(s, 0x18u, 0x00u);
        mmx_dp_w8(s, OBJ_ANIM, 0x17u);
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, OBJ_PARAM));
        object_anim_start(s);
    }
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_keep_record(s);
    } else {
        object_update_visibility_wide(s);
    }
}

void obj_1928_type_23(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        mmx_dp_w8(s, OBJ_ANIM, (p & 0x80u) ? 0x49u : 0x37u);
        uint8_t p7 = (uint8_t)(p & 0x7Fu);
        mmx_dp_w8(s, OBJ_GRAVITY, mmx_rom_r8(s, s->db, (uint16_t)(0xDF06u + p7)));
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_rom_r8(s, s->db, (uint16_t)(0xDEB6u + p7)));
        object_anim_start(s);
        uint8_t idx = (uint8_t)(p << 1);
        mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xDEC6u + idx)));
        mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xDEE6u + idx)));
    }
    object_anim_advance(s);
    object_apply_accel_down(s);
    if ((mmx_dp_r8(s, OBJ_PARAM) ^ mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE)) & 1u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            object_delete_keep_record(s);
        }
    }
}

void obj_1928_type_24(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, 0x00u);
        mmx_dp_w8(s, OBJ_ANIM, 0x27u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_rom_r8(s, s->db, (uint16_t)(0xDF16u + p)));
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_GRAVITY, mmx_rom_r8(s, s->db, (uint16_t)(0xDF43u + p)));
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, mmx_rom_r8(s, s->db, (uint16_t)(0xDF31u + p)));
        mmx_dp_w8(s, OBJ_X_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, mmx_rom_r8(s, s->db, (uint16_t)(0xDF3Au + p)));
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
        uint16_t dx = (uint16_t)(int16_t)(int8_t)mmx_rom_r8(s, s->db, (uint16_t)(0xDF1Fu + p));
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + dx));
        uint16_t dy = (uint16_t)(int16_t)(int8_t)mmx_rom_r8(s, s->db, (uint16_t)(0xDF28u + p));
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + dy));
    }
    object_apply_accel_down(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
    } else {
        object_update_visibility(s);
    }
}

void obj_1928_type_25(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, 0x00u);
        mmx_dp_w8(s, OBJ_ANIM, 0x36u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_rom_r8(s, s->db, (uint16_t)(0xDF4Cu + p)));
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_GRAVITY, mmx_rom_r8(s, s->db, (uint16_t)(0xDF8Du + p)));
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, mmx_rom_r8(s, s->db, (uint16_t)(0xDF73u + p)));
        mmx_dp_w8(s, OBJ_X_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, mmx_rom_r8(s, s->db, (uint16_t)(0xDF80u + p)));
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
        uint16_t dx = (uint16_t)(int16_t)(int8_t)mmx_rom_r8(s, s->db, (uint16_t)(0xDF59u + p));
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + dx));
        uint16_t dy = (uint16_t)(int16_t)(int8_t)mmx_rom_r8(s, s->db, (uint16_t)(0xDF66u + p));
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + dy));
    }
    object_apply_accel_down(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) ^ mmx_dp_r8(s, OBJ_PARAM)) & 1u) {
        object_update_visibility(s);
    }
}

void obj_1928_26_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 63u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, OBJ_ANIM, 0x3Fu);
    s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, OBJ_PARAM));
    object_anim_start(s);
}

void obj_1928_26_state_follow(MmxState *s) {
    uint8_t attr = (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 63u) | 0x30u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS)) + 0xFFF5u));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)) + 0x002Fu));
    uint8_t hp = mmx_wram_r8(s, (uint32_t)(parent + 0x27u));
    if (hp & 0x80u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(attr & (uint8_t)~0x0Eu));
    } else if ((hp & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_update_visibility(s);
    object_anim_advance(s);
}

void obj_1928_26_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void obj_1928_type_26(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_26_state_init(s); break;
        case 0x02u: obj_1928_26_state_follow(s); break;
        case 0x04u: obj_1928_26_state_delete(s); break;
        default: break;
    }
}

void obj_1928_27_write_wave_table(MmxState *s) {
    uint16_t x = (mmx_dp_r16(s, 0x0Fu) & 1u) ? 0x0024u : 0x0000u;
    uint16_t bg2y = mmx_wram_r16(s, WRAM_BG2_CAMERA_Y);
    mmx_wram_w16(s, 0x1DA3Cu + x, bg2y);
    uint16_t diff = (uint16_t)(bg2y - 0x02F8u);
    if (diff & 0x8000u) {
        diff = 0x0000u;
    }
    uint16_t y = (uint16_t)((diff + mmx_dp_r16(s, 0x0Cu)) & 0x000Fu);
    for (int i = 0; i <= 16; i++) {
        uint16_t v = (uint16_t)((mmx_rom_r8(s, s->db, (uint16_t)(0xDFA1u + y)) & 0xFFu) + bg2y);
        mmx_wram_w16(s, 0x1DA1Au + x, v);
        y = (uint16_t)((y + 1u) & 0x000Fu);
        x = (uint16_t)(x + 2u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, 0xFFFFu);
    uint16_t t = (uint16_t)(mmx_dp_r16(s, 0x14u) - 1u);
    mmx_dp_w16(s, 0x14u, t);
    if (t == 0u) {
        mmx_dp_w16(s, 0x14u, 0x0004u);
        mmx_dp_w16(s, 0x0Cu, (uint16_t)(mmx_dp_r16(s, 0x0Cu) + 1u));
    }
}

void obj_1928_27_build_hdma_table(MmxState *s) {
    uint16_t off = (mmx_dp_r16(s, 0x0Fu) & 1u) ? 0x0024u : 0x0000u;
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, off);
    uint16_t x = 0x0014u;
    uint16_t bg2y = mmx_wram_r16(s, WRAM_BG2_CAMERA_Y);
    uint16_t top = (uint16_t)(0x02F8u - bg2y);
    if (top != 0u && (top & 0x8000u) == 0u) {
        if (top >= 0x0071u) {
            if (top >= 0x00E0u) {
                top = 0x00E0u;
            }
            mmx_wram_w16(s, 0x0B22u + x, 0x0070u);
            mmx_wram_w16(s, 0x0B23u + x, (uint16_t)(0xDA3Cu + off));
            x = (uint16_t)(x + 3u);
            top = (uint16_t)(top - 0x0070u);
        }
        mmx_wram_w16(s, 0x0B22u + x, top);
        mmx_wram_w16(s, 0x0B23u + x, (uint16_t)(0xDA3Cu + off));
        x = (uint16_t)(x + 3u);
    }
    uint16_t rem = (uint16_t)(bg2y + 0x00E0u - 0x02F8u);
    while (rem >= 0x0011u) {
        if (rem >= 0x00E0u) {
            rem = 0x00E0u;
        }
        mmx_wram_w16(s, 0x0B22u + x, 0x0090u);
        mmx_wram_w16(s, 0x0B23u + x, (uint16_t)(0xDA1Au + off));
        x = (uint16_t)(x + 3u);
        rem = (uint16_t)(rem - 0x0010u);
    }
    mmx_wram_w16(s, 0x0B22u + x, (uint16_t)(rem | 0x0080u));
    mmx_wram_w16(s, 0x0B23u + x, (uint16_t)(0xDA1Au + off));
    x = (uint16_t)(x + 3u);
    mmx_wram_w16(s, 0x0B22u + x, 0x0001u);
    mmx_wram_w16(s, 0x0B23u + x, (uint16_t)(0xDA3Cu + off));
    x = (uint16_t)(x + 3u);
    mmx_wram_w16(s, 0x0B22u + x, 0x0000u);
}

void obj_1928_type_27(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        obj_list_1928_collect_same_type(s);
        if ((s->y & 0xFFu) != 0u) {
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x0Fu, 0x00u);
        mmx_dp_w16(s, 0x0Cu, 0x0000u);
        mmx_dp_w16(s, 0x14u, 0x0004u);
        for (uint32_t i = 0; i < 7u; i++) {
            mmx_wram_w8(s, 0x0AAFu + i, mmx_rom_r8(s, 0x86u, (uint16_t)(0xDF9Au + i)));
        }
    }
    obj_1928_27_write_wave_table(s);
    obj_1928_27_build_hdma_table(s);
    mmx_dp_w16(s, 0x0Fu, (uint16_t)(mmx_dp_r16(s, 0x0Fu) ^ 0x0001u));
}

void obj_1928_type_31(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, 0x00u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x70u) | 0x04u));
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        mmx_dp_w16(s, OBJ_GRAVITY, (p == 0u) ? 0x0010u : 0x0008u);
        mmx_dp_w8(s, OBJ_ANIM, 0x17u);
        s->a = (uint16_t)(p & 0xFFu);
        object_anim_start(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_keep_record(s);
        return;
    }
    object_anim_advance(s);
    object_apply_accel_up_left(s);
    object_update_visibility(s);
}

void obj_1928_32_sub_step_anim(MmxState *s) {
    object_anim_advance(s);
}

void obj_1928_32_sub_start_anim(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, 0x10u));
    object_anim_start(s);
    obj_1928_32_sub_step_anim(s);
}

void obj_1928_32_state_active(MmxState *s) {
    uint8_t ga = (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 92u) | 0x02u);
    mmx_wram_w8(s, WRAM_GFX_SET_ATTR + 92u, ga);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((ga | 0x20u) & 0xFDu));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: obj_1928_32_sub_start_anim(s); break;
        case 0x02u: obj_1928_32_sub_step_anim(s); break;
        default: break;
    }
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)));
    if (mmx_wram_r8(s, (uint32_t)(parent + 0x38u)) & 1u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
    }
    if (mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) == 0xFFu) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
    object_update_visibility(s);
}

void obj_1928_32_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 92u));
    mmx_dp_w8(s, OBJ_ANIM, 0x61u);
    obj_1928_32_state_active(s);
}

void obj_1928_32_state_wait_parent(MmxState *s) {
    mmx_wram_w8(s, WRAM_GFX_SET_ATTR + 92u, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 92u) | 0x02u));
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    if (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 1u) {
        object_update_visibility(s);
    }
}

void obj_1928_type_32(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_32_state_init(s); break;
        case 0x02u: obj_1928_32_state_active(s); break;
        case 0x04u: obj_1928_32_state_wait_parent(s); break;
        default: break;
    }
}

void obj_1928_type_33(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        uint16_t my_type = mmx_dp_r16(s, OBJ_TYPE);
        for (uint16_t x = 0x1928u; x < 0x1D08u; x = (uint16_t)(x + 0x0020u)) {
            if (mmx_wram_r16(s, x) == 0u) {
                continue;
            }
            mmx_wram_w16(s, WRAM_SCRATCH + 0u, s->dp);
            if (x == s->dp) {
                continue;
            }
            if (mmx_wram_r16(s, (uint32_t)(x + OBJ_TYPE)) == my_type) {
                object_delete(s);
                return;
            }
        }
        mmx_dp_w8(s, OBJ_ACTIVE, (uint8_t)(mmx_dp_r8(s, OBJ_ACTIVE) | 0x80u));
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        uint8_t off = 0u;
        if (mmx_wram_r8(s, 0x00D2u) != 0x02u) {
            uint8_t lv = mmx_wram_r8(s, WRAM_LEVEL_ID);
            if (lv == 0x04u && (mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 15u) & 0x40u) != 0u) {
                off = 0x0Au;
            } else if (lv == 0x06u && (mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 9u) & 0x40u) != 0u) {
                off = 0x0Eu;
            }
        }
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, off);
        s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) + off));
        palette_cycle_start(s);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, OBJ_PARAM) << 1);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if (px < mmx_rom_r16(s, s->db, (uint16_t)(0xE324u + idx))) {
        object_delete(s);
        return;
    }
    if (px < mmx_rom_r16(s, s->db, (uint16_t)(0xE360u + idx))) {
        palette_cycle_update(s);
    }
}

void obj_1928_37_sub_fall(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_Y_POS) >= mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR)) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_apply_accel_down_left(s);
}

void obj_1928_37_sub_launch(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    prng_next(s);
    uint16_t r = s->a & 0x07FFu;
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, r);
    uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, OBJ_PARAM) << 1);
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xE3EAu + idx)) - r));
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0028u));
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    s->a = 0x0003u;
    object_anim_start(s);
    obj_1928_37_sub_fall(s);
}

void obj_1928_37_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: obj_1928_37_sub_launch(s); break;
        case 0x02u: obj_1928_37_sub_fall(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void obj_1928_37_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x18u, 0x00u);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 37u));
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
    mmx_dp_w8(s, OBJ_ANIM, 0x26u);
    obj_1928_37_state_active(s);
}

void obj_1928_37_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void obj_1928_type_37(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1928_37_state_init(s); break;
        case 0x02u: obj_1928_37_state_active(s); break;
        case 0x04u: obj_1928_37_state_delete(s); break;
        default: break;
    }
}

void obj_1928_type_3b(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 143u));
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 143u));
        mmx_dp_w8(s, OBJ_ANIM, 0x9Bu);
        s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) + 0x05u));
        object_anim_start(s);
    }
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_keep_record(s);
        return;
    }
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)));
    object_update_visibility(s);
}
