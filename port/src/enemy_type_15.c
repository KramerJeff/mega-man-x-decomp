#include "mmx_routines.h"

void enemy_type_15(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_15_state_init(s); break;
    case 0x02u: enemy_15_state_active(s); break;
    case 0x04u: enemy_15_state_die(s); break;
    default: break;
    }

    if (mmx_dp_r8(s, 0x3Du) != 0u) {
        return;
    }
    if (mmx_dp_r8(s, 0x27u) != 0u) {
        enemy_test_player_shots(s);
        if ((s->a & 0xFFu) != 0u) {
            if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
                if (mmx_dp_r8(s, OBJ_STATE) != 0x04u) {
                    mmx_dp_w8(s, 0x27u, 0x01u);
                }
                if (mmx_dp_r8(s, 0x27u) == 0x80u) {
                    mmx_dp_w8(s, 0x34u, 0x01u);
                    mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, 0x3Bu) + 1u));
                }
                mmx_dp_w16(s, OBJ_HITBOX, 0xCA35u);
                if (mmx_dp_r8(s, OBJ_STATE) != 0x04u) {
                    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                    s->a = 0xCA02u;
                    object_anim_start(s);
                }
                mmx_dp_w8(s, OBJ_STATE, 0x04u);
                goto after_slope;
            }
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xF1u));
        } else {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x33u)));
        }
        object_floor_slope_index(s);
        uint8_t si = (uint8_t)(s->a & 0xFFu);
        mmx_dp_w8(s, 0x38u, si);
        if ((uint8_t)(si - 0x04u) >= 0x80u && mmx_dp_r8(s, 0x03u) == 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        }
    }
after_slope:
    enemy_contact_damage(s);
    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) == 0x3Fu) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x3Bu, 0x01u);
        mmx_dp_w8(s, 0x34u, 0x01u);
        mmx_dp_w8(s, 0x3Eu, 0x01u);
    }
}

void enemy_15_state_init(MmxState *s) {
    mmx_dp_w8(s, 0x3Du, 0x00u);
    enemy_init_common(s);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x39u, 0x06u);
    mmx_dp_w8(s, 0x35u, 0x01u);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, 0x3Eu, 0x00u);
    mmx_dp_w16(s, 0x36u, 0x0180u);
    enemy_15_test_player_right(s);
    mmx_dp_w16(s, OBJ_X_SPEED, s->z ? 0xFE80u : 0x0180u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFC00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCA2Bu);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    object_collide_terrain(s);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
}

void enemy_15_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_15_sub_walk(s); break;
    case 0x02u: enemy_15_sub_turn_dispatch(s); break;
    case 0x04u: enemy_15_sub_fall(s); break;
    default: break;
    }
    object_anim_advance(s);
}

void enemy_15_sub_walk(MmxState *s) {
    uint8_t s39 = mmx_dp_r8(s, 0x39u);
    if (s39 != 0u && s39 != 0x02u) {
        mmx_dp_w16(s, OBJ_X_SPEED, ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0180u : 0xFE80u);
    } else if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        uint16_t vx = (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) + 0x0004u);
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        if ((uint16_t)(vx - 0xFE80u) < 0x8000u) {
            mmx_dp_w16(s, 0x39u, 0x0006u);
            mmx_dp_w16(s, OBJ_X_SPEED, 0xFE80u);
        }
    } else {
        uint16_t vx = (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) - 0x0004u);
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        if ((uint16_t)(vx - 0x0180u) >= 0x8000u) {
            mmx_dp_w16(s, 0x39u, 0x0006u);
            mmx_dp_w16(s, OBJ_X_SPEED, 0x0180u);
        }
    }
    object_apply_speed(s);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    object_collide_terrain(s);
    mmx_dp_w8(s, 0x03u, 0x00u);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        enemy_15_turn_or_jump(s);
    }
}

void enemy_15_turn_or_jump(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, 0x36u)));
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0600u);
    mmx_dp_w16(s, 0x36u, mmx_dp_r16(s, OBJ_X_SPEED));
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0xC0u);
}

void enemy_15_sub_turn_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_15_turn_init(s); break;
    case 0x02u: enemy_15_turn_accel(s); break;
    default: break;
    }
    object_anim_advance(s);
}

void enemy_15_turn_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
    uint8_t sl = mmx_dp_r8(s, 0x38u);
    mmx_dp_w8(s, 0x39u, sl);
    mmx_dp_w8(s, 0x3Cu, sl);
    uint8_t facing = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u);
    if (sl == 0x00u) {
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w8(s, 0x3Au, (facing != 0u) ? 0x01u : 0x00u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
    } else if (sl == 0x01u) {
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w8(s, 0x3Au, (facing != 0u) ? 0x00u : 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
        object_anim_start(s);
    } else if (sl == 0x02u) {
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x03u);
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w8(s, 0x3Au, (facing != 0u) ? 0x01u : 0x00u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
    } else if (sl == 0x03u) {
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x03u);
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w8(s, 0x3Au, (facing != 0u) ? 0x00u : 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
        object_anim_start(s);
    }
}

void enemy_15_turn_accel(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_X_SPEED + 1u) == 0x04u) {
        object_apply_speed(s);
    } else {
        if (mmx_dp_r16(s, OBJ_X_SPEED) == 0u) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
            s->a = 0x0003u;
            object_anim_start(s);
        }
        if (mmx_dp_r8(s, 0x3Au) == 0u) {
            object_apply_accel_down_left(s);
        } else {
            object_apply_accel_down_right(s);
        }
    }
    object_floor_slope_index(s);
    uint8_t si = (uint8_t)(s->a & 0xFFu);
    if ((uint8_t)(si - 0x04u) < 0x80u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    } else if (si != mmx_dp_r8(s, 0x3Cu)) {
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        enemy_15_turn_or_jump(s);
    }
}

void enemy_15_sub_fall(MmxState *s) {
    object_apply_accel_down(s);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, 0x36u)));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFC00u);
    }
}

void enemy_15_state_die(MmxState *s) {
    if (mmx_dp_r8(s, 0x3Bu) != 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
        mmx_dp_w8(s, 0x34u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x3Du, 0x01u);
            object_spawn_effect_here(s);
            object_delete(s);
            if (mmx_dp_r8(s, 0x3Eu) == 0u) {
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
                enemy_drop_item(s);
            }
        }
        return;
    }
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) == 0u || mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x80u) {
        mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, 0x3Bu) + 1u));
        mmx_dp_w8(s, 0x34u, 0x03u);
        return;
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x01u) {
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0x04u) {
            mmx_dp_w8(s, OBJ_GRAVITY, 0xC0u);
            object_apply_accel_down(s);
        } else {
            mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
        }
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x05u);
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
            object_apply_accel_up_left(s);
        } else {
            object_apply_accel_down_right(s);
        }
        mmx_dp_w8(s, 0x2Fu, 0x01u);
        object_collide_terrain(s);
    }
    object_anim_advance(s);
}

void enemy_15_test_player_right(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) {
        uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u);
        mmx_dp_w8(s, OBJ_ATTR, attr);
        s->a = (uint16_t)((s->a & 0xFF00u) | attr);
        s->z = (attr == 0u);
    } else {
        s->a = 0x0000u;
        s->z = true;
    }
}
