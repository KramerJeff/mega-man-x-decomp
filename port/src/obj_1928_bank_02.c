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
