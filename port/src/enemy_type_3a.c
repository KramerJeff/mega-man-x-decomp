#include "mmx_routines.h"

void object_test_near_point_long(MmxState *s) {
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t tx = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
    uint16_t dx = (ox >= tx) ? (uint16_t)(ox - tx) : (uint16_t)(tx - ox);
    if (dx >= mmx_wram_r16(s, WRAM_SCRATCH)) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        s->z = false;
        return;
    }
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
        uint16_t ty = mmx_wram_r16(s, WRAM_SCRATCH + 8u);
        uint16_t dy = (oy >= ty) ? (uint16_t)(oy - ty) : (uint16_t)(ty - oy);
        if (dy >= mmx_wram_r16(s, WRAM_SCRATCH + 4u)) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            s->z = false;
            return;
        }
    }
    s->a = (uint16_t)(s->a & 0xFF00u);
    s->z = true;
}

void enemy_type_3a(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_3a_state_init(s); break;
    case 0x02u: enemy_3a_state_enter(s); break;
    case 0x04u: enemy_3a_state_swoop_dispatch(s); break;
    case 0x06u: enemy_3a_state_wait_flag(s); break;
    case 0x08u: enemy_3a_state_turn(s); break;
    case 0x0Au: enemy_3a_state_ascend(s); break;
    default: break;
    }

    if (mmx_dp_r8(s, 0x27u) != 0u) {
        enemy_test_player_shots(s);
        if ((s->a & 0xFFu) != 0u) {
            if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
                object_spawn_effect_here(s);
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
                enemy_drop_item(s);
                object_delete_keep_record(s);
                return;
            }
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xF1u));
        } else {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x33u)));
        }
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
    }
}

void enemy_3a_state_init(MmxState *s) {
    enemy_init_common(s);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0x80u) {
        mmx_dp_w8(s, OBJ_Y_POS + 1u, 0x00u);
    }
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x02u) != 0x02u) {
        uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x10u);
        mmx_dp_w8(s, OBJ_ATTR, attr);
        mmx_dp_w8(s, 0x33u, (uint8_t)(attr & 0x0Eu));
    } else {
        mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    }
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x10u) != 0u) {
        if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) {
            mmx_dp_w8(s, OBJ_PARAM, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) | 0x01u));
        }
    }
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u));
    }
    mmx_dp_w8(s, 0x27u, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD16Au);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0180u);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    mmx_dp_w16(s, 0x3Cu, ox);
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x10u) != 0u) {
        mmx_dp_w8(s, 0x34u, 0x02u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_X_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
    } else {
        mmx_dp_w8(s, 0x34u, 0x10u);
    }
    s->a = (uint16_t)(ox & 0xFF00u);
    object_anim_start(s);
}

void enemy_3a_state_enter(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        object_apply_speed_y(s);
    } else {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, 0x34u, 0x02u);
    }
    object_anim_advance(s);
}

void enemy_3a_state_swoop_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_3a_swoop_wait(s); break;
    case 0x02u: enemy_3a_swoop_dive(s); break;
    case 0x04u: enemy_3a_swoop_pull_up(s); break;
    default: break;
    }
}

void enemy_3a_swoop_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x34u, 0x10u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x10u);
        mmx_dp_w8(s, 0x35u, 0x2Cu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
    }
}

void enemy_3a_swoop_dive(MmxState *s) {
    uint8_t t35 = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t35);
    if (t35 == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x10u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x18u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
        object_anim_advance(s);
        return;
    }
    uint8_t t34 = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t34);
    if (t34 == 0u) {
        mmx_dp_w8(s, 0x34u, 0x01u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x08u);
        if (mmx_dp_r16(s, OBJ_Y_SPEED) == 0xFF00u) {
            mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
        }
    }
    uint8_t cur34 = mmx_dp_r8(s, 0x34u);
    if (cur34 != 0x01u && (cur34 & 0x05u) == 0u) {
        enemy_3a_spawn_obj_1928_31(s);
    }
    uint16_t lim = ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u) ? 0x0200u : 0xFE00u;
    mmx_wram_w16(s, WRAM_SCRATCH, lim);
    if (mmx_dp_r16(s, OBJ_X_SPEED) == lim) {
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    }
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u) {
        object_apply_accel_up_right(s);
    } else {
        object_apply_accel_up_left(s);
    }
    object_anim_advance(s);
}

void enemy_3a_swoop_pull_up(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u) {
            object_apply_accel_down_left(s);
        } else {
            object_apply_accel_down_right(s);
        }
        return;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x10u));
    mmx_dp_w8(s, 0x39u, 0x01u);
    enemy_3a_spawn_obj_1928_30(s);
    enemy_3a_aim_at_player(s);
    enemy_3a_set_speed_from_angle(s);
    enemy_3a_set_timer(s);
    mmx_dp_w8(s, 0x2Cu, 0x07u);
}

void enemy_3a_state_wait_flag(MmxState *s) {
    if (mmx_dp_r8(s, 0x37u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x00u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        enemy_3a_aim_at_player(s);
        if (mmx_dp_r8(s, 0x37u) == 0u) {
            enemy_3a_set_speed_from_angle(s);
        }
        enemy_3a_set_timer(s);
    }
    object_apply_speed(s);
    enemy_3a_test_exit_point(s);
    object_anim_advance(s);
}

void enemy_3a_state_turn(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x81u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, 0x34u, 0x01u);
    }
    object_apply_speed(s);
}

void enemy_3a_state_ascend(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void enemy_3a_set_speed_from_angle(MmxState *s) {
    uint8_t idx = (uint8_t)(s->x & 0xFFu);
    uint16_t vx = mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx));
    vx = ((vx & 0x8000u) != 0u) ? (uint16_t)((vx >> 1) | 0xF000u) : (uint16_t)(vx >> 1);
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    uint16_t vy = mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx));
    vy = ((vy & 0x8000u) != 0u) ? (uint16_t)((vy >> 1) | 0xF000u) : (uint16_t)(vy >> 1);
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
}

void enemy_3a_aim_at_player(MmxState *s) {
    object_angle_to_player(s);
    uint8_t ang = (uint8_t)(s->a & 0xFFu);
    mmx_dp_w8(s, 0x36u, ang);
    mmx_dp_w8(s, 0x38u, ang);
    uint8_t idx = (uint8_t)(ang << 2);
    s->x = idx;
    if ((uint8_t)(idx - 0x40u) < 0x80u) {
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
            object_anim_start(s);
            mmx_dp_w8(s, 0x37u, 0x01u);
        }
    } else {
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
            object_anim_start(s);
            mmx_dp_w8(s, 0x37u, 0x01u);
        }
    }
    s->x = idx;
}

void enemy_3a_spawn_obj_1928_30(MmxState *s) {
    for (;;) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x30u);
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, 0x33u) | mmx_dp_r8(s, OBJ_ATTR)));
        mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w8(s, slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
        mmx_wram_w8(s, slot + 0x02u, 0x00u);
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
            mmx_wram_w16(s, WRAM_SCRATCH, 0xFFF7u);
            mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFFFu);
            mmx_wram_w16(s, slot + 0x1Au, 0x0080u);
        } else {
            mmx_wram_w16(s, WRAM_SCRATCH, 0x0009u);
            mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0x0001u);
            mmx_wram_w16(s, slot + 0x1Au, 0xFF80u);
        }
        uint8_t part = mmx_dp_r8(s, 0x39u);
        uint16_t off = (part == 0u) ? mmx_wram_r16(s, WRAM_SCRATCH) : mmx_wram_r16(s, WRAM_SCRATCH + 2u);
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - off));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0009u));
        mmx_wram_w16(s, slot + 0x1Cu, 0x0000u);
        mmx_wram_w8(s, slot + 0x1Eu, 0x30u);
        if (part != 0u) {
            mmx_wram_w8(s, slot + 0x0Bu, 0x06u);
            mmx_wram_w8(s, slot + 0x12u, 0x06u);
        } else {
            mmx_wram_w8(s, slot + 0x0Bu, 0x05u);
            mmx_wram_w8(s, slot + 0x12u, 0x04u);
        }
        uint8_t next = (uint8_t)(part - 1u);
        mmx_dp_w8(s, 0x39u, next);
        if ((next & 0x80u) != 0u) {
            break;
        }
    }
    mmx_dp_w8(s, 0x39u, 0x00u);
}

void enemy_3a_spawn_obj_1928_31(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x31u);
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, 0x33u) | mmx_dp_r8(s, OBJ_ATTR)));
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x000Bu));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    }
}

void enemy_3a_test_exit_point(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0128u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, 0x3Cu));
    object_test_near_point_long(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
    }
}

void enemy_3a_set_timer(MmxState *s) {
    uint16_t t = (uint16_t)((((s->dp >> 5) + mmx_wram_r16(s, WRAM_FRAME_COUNTER_EFFECTIVE)) & 0x0007u) + 0x0020u);
    mmx_dp_w8(s, 0x34u, (uint8_t)(t & 0xFFu));
}
