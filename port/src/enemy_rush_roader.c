#include "mmx_routines.h"

static void enemy_rush_roader_set_sub(MmxState *s, uint8_t sub) {
    mmx_dp_w8(s, OBJ_SUB_STATE, sub);
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void enemy_rush_roader_probe_floor_ahead(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, ((mmx_dp_r8(s, 0x37u) & 0x40u) != 0u) ? 0x20u : 0xE0u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x10u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) != 0u) {
        s->z = false;
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x20u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) != 0u) {
        s->z = false;
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x30u);
    object_probe_tile_long(s);
    s->z = ((s->a & 0xFFu) == 0u);
}

void enemy_rush_roader_check_slope(MmxState *s) {
    object_floor_slope_index(s);
    uint8_t idx = get_a8(s);
    mmx_dp_w8(s, 0x34u, idx);
    if (idx != mmx_dp_r8(s, 0x35u)) {
        if (((uint8_t)(idx - 0x04u) & 0x80u) != 0u) {
            uint16_t vx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xC8B5u + ((uint16_t)idx << 1)));
            if ((mmx_dp_r8(s, 0x37u) & 0x40u) == 0u) {
                vx = (uint16_t)(0u - vx);
            }
            if ((mmx_rom_r8(s, 0x06u, (uint16_t)(0xC8C7u + idx)) & 0x80u) != 0u) {
                mmx_dp_w16(s, OBJ_X_SPEED, vx);
            } else {
                mmx_dp_w16(s, OBJ_X_SPEED, vx);
                mmx_dp_w8(s, 0x33u, 0x03u);
                s->a = (uint16_t)((vx & 0xFF00u) | 0x03u);
                object_anim_start(s);
            }
        } else {
            mmx_dp_w16(s, 0x33u, 0x0000u);
            uint16_t vx = ((mmx_dp_r8(s, 0x37u) & 0x40u) != 0u) ? 0x01C0u : 0xFE40u;
            mmx_dp_w16(s, OBJ_X_SPEED, vx);
        }
    }
    mmx_dp_w8(s, 0x35u, mmx_dp_r8(s, 0x34u));
}

void enemy_rush_roader_apply_slope_anim(MmxState *s) {
    object_floor_slope_index(s);
    uint8_t idx = get_a8(s);
    mmx_dp_w8(s, 0x34u, idx);
    if (idx != mmx_dp_r8(s, 0x35u)) {
        mmx_dp_w8(s, 0x33u, 0x00u);
        if (((uint8_t)(idx - 0x04u) & 0x80u) != 0u && (idx & 0x01u) != 0u) {
            mmx_dp_w8(s, 0x33u, 0x03u);
            s->a = 0x03u;
            object_anim_start(s);
        }
    }
    mmx_dp_w8(s, 0x35u, idx);
}

void enemy_rush_roader_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x10u, 0x07u);
    uint8_t tb = (mmx_dp_r8(s, OBJ_PARAM) == 0u) ? 0x00u : 0x08u;
    mmx_dp_w8(s, OBJ_TILE_BASE, tb);
    mmx_dp_w8(s, 0x2Fu, tb);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x33u, 0x00u);
    mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, 0x00u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x06u);
    uint16_t diff = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS));
    uint8_t facing = ((diff & 0x8000u) == 0u) ? 0x40u : 0x00u;
    mmx_dp_w8(s, 0x37u, facing);
    mmx_dp_w16(s, OBJ_X_SPEED, ((facing & 0x40u) != 0u) ? 0x01C0u : 0xFE40u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAA2Du);
    s->a = 0xAA00u;
    object_anim_start(s);
}

void enemy_rush_roader_walk_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    object_floor_slope_index(s);
    uint8_t idx = get_a8(s);
    mmx_dp_w8(s, OBJ_X_ACCEL, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC8C1u + idx)));
    mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    s->a = 0x00u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x35u, 0xFFu);
    enemy_rush_roader_apply_slope_anim(s);
}

void enemy_rush_roader_walk_step_1(MmxState *s) {
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        enemy_rush_roader_set_sub(s, 0x06u);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        enemy_rush_roader_set_sub(s, 0x02u);
        return;
    }
    if ((mmx_dp_r8(s, 0x37u) & 0x40u) != 0u) {
        object_apply_accel_down_right(s);
    } else {
        object_apply_accel_down_left(s);
    }
    if (mmx_dp_r8(s, 0x33u) != 0u) {
        object_floor_slope_class(s);
        if ((s->a & 0xFFu) == 0x04u) {
            enemy_rush_roader_set_sub(s, 0x04u);
            return;
        }
    }
    enemy_rush_roader_apply_slope_anim(s);
    object_floor_slope_index(s);
    uint8_t idx = (uint8_t)((s->a << 1) & 0xFFu);
    uint16_t cap = mmx_rom_r16(s, 0x06u, (uint16_t)(0xC8B5u + idx));
    uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
    bool reached;
    if ((mmx_dp_r8(s, 0x37u) & 0x40u) != 0u) {
        reached = (((uint16_t)(cap - vx) & 0x8000u) != 0u);
    } else {
        cap = (uint16_t)(0u - cap);
        reached = (((uint16_t)(cap - vx) & 0x8000u) == 0u);
    }
    if (reached) {
        mmx_dp_w16(s, OBJ_X_SPEED, cap);
        mmx_dp_w8(s, 0x03u, 0x04u);
        return;
    }
    enemy_rush_roader_probe_floor_ahead(s);
    if (s->z) {
        enemy_rush_roader_set_sub(s, 0x02u);
        return;
    }
    object_anim_advance(s);
}

void enemy_rush_roader_walk_step_2(MmxState *s) {
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        enemy_rush_roader_set_sub(s, 0x06u);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        enemy_rush_roader_set_sub(s, 0x0Au);
        return;
    }
    if (mmx_dp_r8(s, 0x33u) != 0u) {
        object_floor_slope_class(s);
        if ((s->a & 0xFFu) == 0x04u) {
            enemy_rush_roader_set_sub(s, 0x04u);
            return;
        }
    }
    enemy_rush_roader_check_slope(s);
    uint16_t diff = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS));
    uint8_t opp = ((diff & 0x8000u) != 0u) ? 0x40u : 0x00u;
    if (opp == mmx_dp_r8(s, 0x37u)) {
        enemy_rush_roader_set_sub(s, 0x02u);
        return;
    }
    enemy_rush_roader_probe_floor_ahead(s);
    if (s->z) {
        enemy_rush_roader_set_sub(s, 0x02u);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void enemy_rush_roader_sub_walk_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_rush_roader_walk_init(s); break;
        case 0x02u: enemy_rush_roader_walk_step_1(s); break;
        case 0x04u: enemy_rush_roader_walk_step_2(s); break;
        default: break;
    }
}

void enemy_rush_roader_turn_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x33u, 0x00u);
    uint16_t cap = ((mmx_dp_r8(s, 0x37u) & 0x40u) != 0u) ? 0x01C0u : 0xFE40u;
    uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t avx = ((vx & 0x8000u) != 0u) ? (uint16_t)(0u - vx) : vx;
    if (((uint16_t)(avx - 0x01C0u) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, cap);
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x08u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
    s->a = (uint16_t)((avx & 0xFF00u) | 0x01u);
    object_anim_start(s);
}

void enemy_rush_roader_turn_wait(MmxState *s) {
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        enemy_rush_roader_set_sub(s, 0x06u);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        return;
    }
    if ((mmx_dp_r8(s, 0x37u) & 0x40u) != 0u) {
        object_apply_accel_down_left(s);
    } else {
        object_apply_accel_down_right(s);
    }
    uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t avx = ((vx & 0x8000u) != 0u) ? (uint16_t)(0u - vx) : vx;
    if (((uint16_t)(avx - 0x0040u) & 0x8000u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        return;
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
        object_anim_advance(s);
    }
}

void enemy_rush_roader_turn_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) ^ 0x40u));
        s->a = 0x00u;
        object_anim_start(s);
        enemy_rush_roader_set_sub(s, 0x00u);
        return;
    }
    object_anim_advance(s);
}

void enemy_rush_roader_sub_turn_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_rush_roader_turn_init(s); break;
        case 0x02u: enemy_rush_roader_turn_wait(s); break;
        case 0x04u: enemy_rush_roader_turn_anim(s); break;
        default: break;
    }
}

void enemy_rush_roader_sub_pause_1(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        dp_dec8(s, 0x2Fu);
        mmx_dp_w8(s, 0x33u, 0x00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
        uint16_t avy = ((vy & 0x8000u) != 0u) ? (uint16_t)(0u - vy) : vy;
        avy >>= 1;
        mmx_dp_w16(s, OBJ_Y_SPEED, avy);
        if (((uint16_t)(avy - 0x0100u) & 0x8000u) != 0u) {
            mmx_dp_w8(s, 0x2Fu, 0x00u);
            enemy_rush_roader_set_sub(s, 0x00u);
            return;
        }
    }
    object_apply_accel_down_left(s);
    object_anim_advance(s);
}

void enemy_rush_roader_sub_pause_2(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        dp_dec8(s, 0x2Fu);
        mmx_dp_w8(s, 0x03u, 0x01u);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        enemy_rush_roader_set_sub(s, 0x00u);
        return;
    }
    object_apply_accel_down_left(s);
    object_anim_advance(s);
}

void enemy_rush_roader_attack_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x04u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    dp_inc8(s, 0x36u);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w8(s, 0x2Fu, 0x02u);
    }
    s->a = 0x02u;
    object_anim_start(s);
}

void enemy_rush_roader_attack_wait(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        return;
    }
    object_apply_accel_down_left(s);
}

void enemy_rush_roader_attack_fire(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w8(s, 0x2Fu, 0x02u);
        return;
    }
    uint8_t facing = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u);
    mmx_dp_w8(s, 0x37u, facing);
    mmx_dp_w16(s, OBJ_X_SPEED, (facing != 0u) ? 0x0155u : 0xFEABu);
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void enemy_rush_roader_sub_attack_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_rush_roader_attack_init(s); break;
        case 0x02u: enemy_rush_roader_attack_wait(s); break;
        case 0x04u: enemy_rush_roader_attack_fire(s); break;
        default: break;
    }
}

void enemy_rush_roader_attack_end(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        dp_dec8(s, 0x2Fu);
        uint16_t vx = (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED));
        vx = (uint16_t)(((int16_t)vx) >> 1);
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        uint16_t vy = (uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED));
        if (((uint16_t)(vy - 0x0100u) & 0x8000u) != 0u) {
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
            mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
            mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
            mmx_dp_w8(s, OBJ_X_ACCEL, 0x04u);
            mmx_dp_w8(s, 0x2Fu, 0x00u);
            enemy_rush_roader_set_sub(s, 0x00u);
            return;
        }
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(vy - 0x0080u));
    }
    object_apply_accel_down_left(s);
    object_anim_advance(s);
}

void enemy_rush_roader_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_rush_roader_sub_walk_dispatch(s); break;
        case 0x02u: enemy_rush_roader_sub_turn_dispatch(s); break;
        case 0x04u: enemy_rush_roader_sub_pause_1(s); break;
        case 0x06u: enemy_rush_roader_sub_pause_2(s); break;
        case 0x08u: enemy_rush_roader_sub_attack_dispatch(s); break;
        case 0x0Au: enemy_rush_roader_attack_end(s); break;
        default: break;
    }
    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xC8A3u);
    enemy_contact_damage(s);
    if (mmx_dp_r8(s, 0x36u) == 0u) {
        mmx_dp_w16(s, OBJ_HITBOX, 0xC8A7u);
        enemy_test_player_shots(s);
        if ((s->a & 0xFFu) != 0u) {
            if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
                mmx_dp_w8(s, OBJ_STATE, 0x04u);
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                object_collide_terrain(s);
                return;
            }
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
            mmx_dp_w8(s, OBJ_STATE, 0x02u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            return;
        }
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
            uint8_t vt = mmx_dp_r8(s, OBJ_VERTICAL_TILE);
            if (vt == 0x3Eu || vt == 0x3Fu) {
                enemy_rush_roader_set_sub(s, 0x08u);
                return;
            }
        }
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xC8ABu);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 7u));
    enemy_test_player_shots(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        }
    }
    object_collide_terrain(s);
}

void enemy_rush_roader_state_die(MmxState *s) {
    s->a = 0x00u;
    enemy_drop_item(s);
    object_spawn_effect_here(s);
    object_delete(s);
}

void enemy_rush_roader(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_rush_roader_state_init(s); break;
        case 0x02u: enemy_rush_roader_state_active(s); break;
        case 0x04u: enemy_rush_roader_state_die(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, 0x37u)));
}
