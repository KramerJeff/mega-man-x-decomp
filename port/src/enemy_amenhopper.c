#include "mmx_enemy.h"

static void enemy_amenhopper_snap_water_y(MmxState *s) {
    uint16_t base = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0007u) & 0xFFF0u);
    mmx_wram_w16(s, WRAM_SCRATCH, base);
    uint16_t ny = (uint16_t)(mmx_wram_r8(s, 0x1F2Du) + base - 0x0007u);
    mmx_dp_w16(s, OBJ_Y_POS, ny);
}

void enemy_amenhopper(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x33u)));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_amenhopper_state_init(s); break;
    case 0x02u: enemy_amenhopper_state_drop_dispatch(s); break;
    case 0x04u: enemy_amenhopper_state_walk_dispatch(s); break;
    case 0x06u: enemy_amenhopper_state_wait_jump(s); break;
    case 0x08u: enemy_amenhopper_state_jump_dispatch(s); break;
    default: break;
    }

    enemy_test_player_shots(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
            object_spawn_effect_here(s);
            enemy_drop(s, 0x01u);
            object_delete(s);
            return;
        }
    }
    enemy_contact_damage(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_amenhopper_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x35u, 0x3Cu);
    mmx_dp_w8(s, 0x38u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCB6Au);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    mmx_dp_w16(s, 0x36u, ox);
    s->a = (uint16_t)((ox & 0xFF00u) | 0x04u);
    object_anim_start(s);
}

void enemy_amenhopper_state_drop_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_amenhopper_drop_init(s); break;
    case 0x02u: enemy_amenhopper_drop_fall(s); break;
    case 0x04u: enemy_amenhopper_drop_land_walk(s); break;
    case 0x06u: enemy_amenhopper_drop_land_wait(s); break;
    default: break;
    }
}

void enemy_amenhopper_drop_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    enemy_anim_start(s, 0x04u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    enemy_amenhopper_drop_fall(s);
}

void enemy_amenhopper_drop_fall(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if ((uint16_t)(vy - 0xF800u) >= 0x8000u) {
        vy = 0xF800u;
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        s->a = (uint16_t)((vy & 0xFF00u) | 0x05u);
        object_anim_start(s);
        return;
    }
    uint8_t vt = mmx_dp_r8(s, 0x2Eu);
    if (vt == 0x0Eu || vt == 0x0Du) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        s->a = (uint16_t)((vy & 0xFF00u) | 0x05u);
        object_anim_start(s);
        enemy_amenhopper_snap_water_y(s);
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            wram_inc8(s, slot);
            mmx_wram_w8(s, slot + 0x0Au, 0x0Cu);
            mmx_wram_w8(s, slot + 0x0Bu, 0x01u);
            mmx_wram_w16(s, slot + 0x08u, mmx_wram_r16(s, WRAM_SCRATCH));
            mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        }
    }
}

void enemy_amenhopper_drop_land_walk(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void enemy_amenhopper_drop_land_wait(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x34u, (mmx_dp_r8(s, 0x38u) == 0u) ? 0x01u : 0x78u);
    }
}

void enemy_amenhopper_state_walk_dispatch(MmxState *s) {
    enemy_amenhopper_snap_water_y(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_amenhopper_walk_init(s); break;
    case 0x02u: enemy_amenhopper_walk_start_anim(s); break;
    case 0x04u: enemy_amenhopper_walk_left(s); break;
    case 0x06u: enemy_amenhopper_walk_right(s); break;
    default: break;
    }
}

void enemy_amenhopper_walk_init(MmxState *s) {
    enemy_amenhopper_face_home_or_player(s);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    enemy_anim_start(s, 0x01u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x1Cu);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0460u : 0xFBA0u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    s->a = vx;
    enemy_amenhopper_walk_start_anim(s);
}

void enemy_amenhopper_walk_start_anim(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        enemy_anim_start(s, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x06u : 0x04u);
    }
}

void enemy_amenhopper_walk_left(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down_right(s);
    enemy_amenhopper_tick_shot_timer(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x02u) != 0u) {
        mmx_dp_w8(s, OBJ_PROBE_X, 0xE6u);
        mmx_dp_w8(s, OBJ_PROBE_Y, 0xE0u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) < 0x34u) {
            mmx_dp_w8(s, OBJ_STATE, 0x08u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            mmx_dp_w8(s, 0x38u, 0x00u);
            return;
        }
        dp_set_bits(s, OBJ_ATTR, 0x40u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED)));
    }
    if (mmx_dp_r16(s, OBJ_X_SPEED) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void enemy_amenhopper_walk_right(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down_left(s);
    enemy_amenhopper_tick_shot_timer(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x01u) != 0u) {
        mmx_dp_w8(s, OBJ_PROBE_X, 0x1Au);
        mmx_dp_w8(s, OBJ_PROBE_Y, 0xE0u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) < 0x34u) {
            mmx_dp_w8(s, OBJ_STATE, 0x08u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            mmx_dp_w8(s, 0x38u, 0x00u);
            return;
        }
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x40u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED)));
    }
    if (mmx_dp_r16(s, OBJ_X_SPEED) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void enemy_amenhopper_state_wait_jump(MmxState *s) {
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        enemy_amenhopper_face_home_or_player(s);
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, 0x38u, 0x01u);
        return;
    }
    if (t == 0x28u) {
        enemy_amenhopper_maybe_fire_amenhopper_bomb(s);
    }
}

void enemy_amenhopper_state_jump_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_amenhopper_jump_init(s); break;
    case 0x02u: enemy_amenhopper_jump_launch(s); break;
    case 0x04u: enemy_amenhopper_jump_rise(s); break;
    default: break;
    }
}

void enemy_amenhopper_jump_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0140u : 0xFEC0u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0421u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    s->a = 0x0403u;
    object_anim_start(s);
    if (mmx_dp_r8(s, 0x38u) == 0u) {
        enemy_amenhopper_snap_water_y(s);
    }
}

void enemy_amenhopper_jump_launch(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0006u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    if (mmx_dp_r8(s, 0x38u) == 0u) {
        enemy_amenhopper_snap_water_y(s);
    }
}

void enemy_amenhopper_jump_rise(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((mmx_dp_r16(s, OBJ_Y_SPEED) & 0x8000u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void enemy_amenhopper_face_home_or_player(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x40u));
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t home = mmx_dp_r16(s, 0x36u);
    uint16_t dist = (ox >= home) ? (uint16_t)(ox - home) : (uint16_t)(home - ox);
    uint16_t target = (dist >= 0x0080u) ? home : mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t diff = (uint16_t)(target - ox);
    if (target >= ox) {
        dp_set_bits(s, OBJ_ATTR, 0x40u);
    }
    s->a = (uint16_t)((diff & 0xFF00u) | ((target >= ox) ? 0x40u : 0x00u));
}

void enemy_amenhopper_tick_shot_timer(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x35u, 0x3Cu);
        enemy_amenhopper_maybe_fire_amenhopper_bomb(s);
    }
}

void enemy_amenhopper_maybe_fire_amenhopper_bomb(MmxState *s) {
    prng_next(s);
    if ((s->a & 0x1Fu) < 0x0Bu) {
        enemy_shot_table_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            wram_inc8(s, slot);
            mmx_wram_w8(s, slot + 0x0Au, 0x0Cu);
            mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
            mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        }
    }
}
