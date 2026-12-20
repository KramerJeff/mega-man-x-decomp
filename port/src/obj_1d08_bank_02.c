#include "mmx_routines.h"

void obj_1d08_type_0e(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= 0x1B60u) {
            mmx_wram_w16(s, 0x1E5Eu, 0x1B40u);
            mmx_wram_w16(s, 0x1E60u, 0x1D00u);
            mmx_wram_w8(s, WRAM_CHECKPOINT, 0x02u);
            mmx_dp_w8(s, OBJ_STATE, 0x01u);
        }
        return;
    }
    if (mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) < 0x1AE0u) {
        return;
    }
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x1Au);
    object_delete_keep_record(s);
}

void object_test_player_in_range_long(MmxState *s) {
    uint8_t idx = (uint8_t)(s->x & 0xFFu);
    uint16_t lim = mmx_rom_r16(s, s->db, (uint16_t)(0xE47Bu + idx));
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t dx = (ox >= px) ? (uint16_t)(ox - px) : (uint16_t)(px - ox);
    if (dx >= lim) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        s->z = false;
        s->n = false;
        return;
    }
    if ((s->y & 0xFFu) != 0u) {
        uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
        uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
        uint16_t dy = (oy >= py) ? (uint16_t)(oy - py) : (uint16_t)(py - oy);
        if (dy >= lim) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            s->z = false;
            s->n = false;
            return;
        }
    }
    s->a = (uint16_t)(s->a & 0xFF00u);
    s->z = true;
    s->n = false;
}

void obj_1d08_0f_spawn_obj_1928_17(MmxState *s) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x17u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x01u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
}

void obj_1d08_0f_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x03u, 0x01u);
    mmx_dp_w8(s, OBJ_SUB_STATE, (mmx_dp_r8(s, OBJ_PARAM) != 0u) ? 0x04u : 0x06u);
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x01u);
}

void obj_1d08_0f_state_wait_player(MmxState *s) {
    s->x = 0x00u;
    s->y = 0x00u;
    object_test_player_in_range_long(s);
    if (!s->z) {
        return;
    }
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    if (sub == 0u) {
        return;
    }
    uint8_t full = (mmx_dp_r8(s, OBJ_PARAM) != 0u) ? 0x04u : 0x06u;
    if (sub == full) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
        mmx_dp_w8(s, 0x03u, t);
        if (t != 0u) {
            return;
        }
        mmx_dp_w8(s, 0x03u, 0x80u);
        prng_next(s);
        uint8_t r = (uint8_t)(s->a & 0x0Fu);
        if ((int8_t)(r - 0x0Du) < 0) {
            uint8_t f = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) - 1u);
            mmx_dp_w8(s, OBJ_ANIM_FLAGS, f);
            if (f != 0u) {
                return;
            }
            mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x03u);
        }
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    obj_1d08_0f_spawn_obj_1928_17(s);
    mmx_dp_w8(s, 0x03u, 0x24u);
}

void obj_1d08_0f_state_delay(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
    mmx_dp_w8(s, 0x03u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
    }
}

void obj_1d08_0f_state_spawn(MmxState *s) {
    while (true) {
        enemy_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        uint8_t sub = (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) - 2u);
        mmx_dp_w8(s, OBJ_SUB_STATE, sub);
        mmx_wram_w8(s, (uint32_t)(slot + 0x33u), sub);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x1Cu);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), mmx_dp_r8(s, OBJ_PARAM));
        if (sub == 0u) {
            break;
        }
    }
    mmx_dp_w8(s, 0x03u, 0x3Cu);
    mmx_dp_w8(s, OBJ_SUB_STATE, (mmx_dp_r8(s, OBJ_PARAM) != 0u) ? 0x04u : 0x06u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
}

void obj_1d08_type_0f(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: obj_1d08_0f_state_init(s); break;
        case 0x02u: obj_1d08_0f_state_wait_player(s); break;
        case 0x04u: obj_1d08_0f_state_delay(s); break;
        case 0x06u: obj_1d08_0f_state_spawn(s); break;
        default: break;
    }
    s->x = 0x00u;
    s->y = 0x00u;
    object_test_player_in_range_long(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void obj_1d08_type_10(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x06u, 0x00u);
        mmx_wram_w8(s, 0x1F2Du, mmx_rom_r8(s, s->db, 0xE47Fu));
        mmx_dp_w8(s, 0x07u, mmx_rom_r8(s, s->db, 0xE480u));
    }
    uint16_t cam_y = mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y);
    uint16_t base = mmx_wram_r16(s, 0x1F2Du);
    uint16_t scr = (uint16_t)(cam_y - base - 0x00B0u);
    if (scr & 0x8000u) {
        scr = 0x0000u;
    } else if (scr >= 0x0100u) {
        scr = 0x0100u;
    }
    mmx_dp_w16(s, 0x04u, scr);
    mmx_wram_w16(s, WRAM_BG3_VSCROLL, scr);
}

void obj_1d08_11_step_from_camera_x(MmxState *s) {
    mmx_dp_w16(s, 0x05u, 0x0000u);
    uint16_t cam_x = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    for (uint8_t x = 0u; x < 0x20u; x = (uint8_t)(x + 2u)) {
        uint16_t pt = mmx_rom_r16(s, s->db, (uint16_t)(0xE4BCu + x));
        if (pt == cam_x) {
            mmx_dp_w8(s, 0x0Bu, 0x00u);
            return;
        }
        if (pt > cam_x) {
            uint16_t d1 = (uint16_t)(pt - cam_x);
            mmx_dp_w16(s, 0x07u, d1);
            uint16_t prev = mmx_dp_r16(s, 0x05u);
            uint16_t d2 = (prev >= cam_x) ? (uint16_t)(prev - cam_x) : (uint16_t)(cam_x - prev);
            uint16_t dist = (d2 < d1) ? d2 : d1;
            dist = (dist < 0x0040u) ? 0x0000u : (uint16_t)(dist - 0x0040u);
            uint8_t step = (uint8_t)(dist / 12u);
            if (step >= 0x07u) {
                step = 0x07u;
            }
            mmx_dp_w8(s, 0x0Bu, step);
            return;
        }
        mmx_dp_w16(s, 0x05u, pt);
    }
    mmx_dp_w8(s, 0x0Bu, 0x00u);
}

void obj_1d08_type_11(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x01u);
            mmx_dp_w8(s, 0x09u, 0x3Cu);
        }
        obj_1d08_11_step_from_camera_x(s);
    } else {
        uint8_t w = mmx_dp_r8(s, 0x09u);
        if (w != 0u) {
            mmx_dp_w8(s, 0x09u, (uint8_t)(w - 1u));
        } else if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) == 0u) {
            uint8_t st = (uint8_t)(mmx_dp_r8(s, 0x0Bu) - 1u);
            if (st & 0x80u) {
                st = 0x00u;
            }
            mmx_dp_w8(s, 0x0Bu, st);
        }
    }
    uint8_t step = mmx_dp_r8(s, 0x0Bu);
    if (step != mmx_dp_r8(s, 0x04u)) {
        mmx_dp_w8(s, 0x05u, 0x00u);
        mmx_dp_w8(s, 0x06u, 0x00u);
        mmx_wram_w8(s, WRAM_COLDATA_RED, step);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, step);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, (uint8_t)(step >> 1));
    }
    mmx_dp_w8(s, 0x04u, step);
}

void obj_1d08_type_12(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x78u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_SCREEN_FLAGS) - 1u);
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, t);
    if (t == 0u) {
        object_delete_keep_record(s);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x07u) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x20u);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
    prng_next(s);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)((s->a & 0x001Fu) + mmx_dp_r16(s, OBJ_X_POS)));
}

void obj_1d08_type_13(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        if ((mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 9u) & 0x40u) == 0u) {
            object_delete_keep_record(s);
            return;
        }
    }
    if (mmx_dp_r16(s, OBJ_X_POS) < mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        uint16_t cx = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
        uint16_t cy = mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y);
        mmx_wram_w16(s, 0x1E60u, cx);
        mmx_wram_w16(s, 0x1E5Eu, cx);
        mmx_wram_w16(s, 0x1E6Eu, cy);
        mmx_wram_w16(s, 0x1E68u, cy);
        mmx_wram_w8(s, WRAM_STAGE_EXIT, (uint8_t)(mmx_wram_r8(s, WRAM_STAGE_EXIT) + 1u));
        object_delete_keep_record(s);
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void obj_1d08_type_14(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        enemy_table_clear(s);
        return;
    }
    enemy_table_find_free(s);
    uint16_t slot = s->x;
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x23u);
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), p);
    if (p != 0u) {
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), 0x04A0u);
    }
    object_delete_keep_record(s);
}

void obj_1d08_type_1e(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x0Fu, 0x00u);
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    while (true) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
        if (sub == 0u) {
            break;
        }
        sub = (uint8_t)(sub - 1u);
        mmx_dp_w8(s, OBJ_SUB_STATE, sub);
        enemy_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        uint16_t dx;
        if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
            dx = (sub != 0u) ? 0xFFE0u : 0xFFD0u;
        } else {
            dx = (sub != 0u) ? 0x0020u : 0x0030u;
        }
        uint16_t dy = (sub != 0u) ? 0x0000u : 0x0010u;
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, dx);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, dy);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + dx));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - dy));
        mmx_wram_w16(s, (uint32_t)(slot + 0x36u), s->dp);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x3Fu);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + 0x38u), sub);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), mmx_dp_r8(s, OBJ_PARAM));
    }
    if (mmx_dp_r8(s, 0x0Fu) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x38u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x03u);
    mmx_dp_w8(s, 0x0Fu, 0x01u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), 0x00u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), 0x00u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_SUB_STATE), 0x02u);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0024u));
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0008u));
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_GRAVITY), s->dp);
}
