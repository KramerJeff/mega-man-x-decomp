#include "mmx_routines.h"

void enemy_2f_check_ride_armor_exit(MmxState *s) {
    if ((mmx_wram_r8(s, 0x0E22u) & 0x40u) != 0u) {
        s->a = 0x14u;
        object_set_sub_state(s);
        s->z = false;
        return;
    }
    s->a = 0x00u;
    s->z = true;
}

void enemy_2f_check_health_3(MmxState *s) {
    if ((mmx_dp_r8(s, ARMOR_HEALTH) & 0x7Fu) != 0x03u) {
        s->a = 0x02u;
        object_set_sub_state(s);
    }
}

void enemy_2f_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PARAM) != 0x01u) {
        enemy_table_collect_same_type(s);
        if ((s->y & 0xFFu) != 0u) {
            object_delete(s);
            return;
        }
    }
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, ARMOR_FACING, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, ARMOR_HEALTH, 0x03u);
    mmx_dp_w8(s, 0x3Bu, 0x03u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w8(s, 0x10u, 0x00u);
    mmx_dp_w8(s, 0x32u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCF31u);
    mmx_dp_w16(s, 0x36u, 0x0000u);
    mmx_dp_w16(s, 0x38u, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    uint8_t param = mmx_dp_r8(s, OBJ_PARAM);
    if ((param & 0x80u) == 0u && mmx_wram_r8(s, WRAM_RIDE_ARMOR_EXISTS) == 0u) {
        mmx_wram_w8(s, WRAM_RIDE_ARMOR_EXISTS, (uint8_t)(mmx_wram_r8(s, WRAM_RIDE_ARMOR_EXISTS) + 1u));
        mmx_wram_w8(s, WRAM_RIDE_ARMOR_HEADING, 0x00u);
        uint16_t dx = 0x0020u;
        if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) {
            mmx_wram_w16(s, WRAM_RIDE_ARMOR_HEADING, (uint16_t)(mmx_wram_r16(s, WRAM_RIDE_ARMOR_HEADING) | 0x0040u));
            dx = 0xFFE0u;
        }
        mmx_wram_w16(s, WRAM_RIDE_ARMOR_X_POS, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, WRAM_RIDE_ARMOR_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF0u));
        mmx_wram_w16(s, 0x0E19u, 0x0000u);
        mmx_wram_w16(s, 0x0E1Bu, 0x0000u);
        if (param != 0u) {
            object_delete(s);
        }
        return;
    }
    if ((param & 0x80u) == 0u && param != 0u) {
        object_delete(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(s, ARMOR_HEALTH, 0x10u);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF0u));
}

void enemy_2f_wait_player_near(MmxState *s) {
    uint16_t diff = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS) + 0x0060u);
    if (diff < 0x00C0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
    }
    enemy_2f_check_health_3(s);
    object_anim_advance(s);
}

void enemy_2f_wait_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
    object_anim_start(s);
    enemy_2f_wait_player_near(s);
}

void enemy_2f_wait_countdown(MmxState *s) {
    enemy_2f_check_health_3(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x02u;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_2f_sub_wait_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_2f_wait_init(s); break;
        case 0x02u: enemy_2f_wait_player_near(s); break;
        case 0x04u: enemy_2f_wait_countdown(s); break;
        default: break;
    }
    enemy_2f_check_ride_armor_exit(s);
}

void enemy_2f_sub_approach_armor(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, ARMOR_FACING, 0x40u);
        uint16_t vx = 0x0100u;
        if (mmx_wram_r16(s, WRAM_RIDE_ARMOR_X_POS) < mmx_dp_r16(s, OBJ_X_POS)) {
            mmx_dp_w16(s, ARMOR_FACING, (uint16_t)(mmx_dp_r16(s, ARMOR_FACING) & ~0x0040u));
            vx = 0xFF00u;
        }
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0500u);
        mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, (uint8_t)(mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & ~0x04u));
        s->a = 0x051Au;
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        enemy_2f_check_ride_armor_exit(s);
        if (s->z) {
            mmx_dp_w8(s, 0x10u, (uint8_t)(mmx_dp_r8(s, 0x10u) | 0x40u));
            mmx_dp_w8(s, ARMOR_HEALTH, 0x10u);
            mmx_wram_w8(s, WRAM_RIDE_ARMOR_EXISTS, 0x00u);
            mmx_wram_w8(s, 0x0E19u, 0x00u);
            mmx_wram_w8(s, 0x0E1Au, 0x00u);
            mmx_wram_w8(s, 0x0E1Bu, 0x00u);
            mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF8u));
            mmx_dp_w16(s, OBJ_HITBOX, 0xCF3Bu);
            s->a = 0x04u;
            object_set_sub_state(s);
            return;
        }
    }
    object_apply_accel_down_left(s);
}

void enemy_2f_sub_board_armor(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, ARMOR_FACING, (uint8_t)(mmx_dp_r8(s, ARMOR_FACING) ^ 0x40u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
        object_anim_start(s);
    }
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x80u) != 0u) {
        s->a = 0x06u;
        object_set_sub_state(s);
        return;
    }
    if ((af & 0x01u) != 0u) {
        armor_spawn_obj_1928_10(s);
    }
    object_anim_advance(s);
}

void enemy_2f_sub_idle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x10u, (uint8_t)(mmx_dp_r8(s, 0x10u) | 0x40u));
        mmx_dp_w16(s, OBJ_HITBOX, 0xCF3Bu);
        prng_next(s);
        mmx_dp_w8(s, 0x34u, (uint8_t)(s->a & 0x3Fu));
        s->a = 0x00u;
        object_anim_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x0Au;
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x16u;
        object_set_sub_state(s);
    }
}

void enemy_2f_sub_turn(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = 0x06u;
        object_set_sub_state(s);
        return;
    }
    armor_attack_contact(s);
    object_anim_advance(s);
}

void enemy_2f_sub_walk(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x16u;
        object_set_sub_state(s);
        return;
    }
    armor_walk_toward_player(s);
    object_apply_speed_x(s);
    s->a = 0x0070u;
    armor_test_player_within_x(s);
    if (s->c) {
        s->a = 0x10u;
        object_set_sub_state(s);
        return;
    }
    armor_test_player_shot_ahead(s);
    if (s->c) {
        s->a = 0x0Cu;
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        mmx_dp_w8(s, 0x10u, (uint8_t)(mmx_dp_r8(s, 0x10u) | 0x80u));
        s->a = 0x0Cu;
        object_set_sub_state(s);
        return;
    }
    s->a = 0x0035u;
    armor_test_player_within_x(s);
    if (!s->c) {
        s->a = 0x08u;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
    uint8_t af = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x03u);
    if (af != 0u) {
        s->a = (uint8_t)(af | 0x38u);
        apu_queue_sound_at_object_long(s);
    }
}

void enemy_2f_sub_jump_init(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        if ((mmx_dp_r8(s, 0x10u) & 0x80u) == 0u) {
            prng_next(s);
            if ((s->a & 0x01u) == 0u) {
                mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED)));
            }
        }
        mmx_dp_w8(s, 0x10u, (uint8_t)(mmx_dp_r8(s, 0x10u) & ~0x80u));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0553u);
        s->a = 0x38u;
        apu_queue_sound_at_object_long(s);
        mmx_dp_w8(s, 0x2Fu, 0x08u);
        s->a = 0x0Cu;
        armor_spawn_obj_1928_2c(s);
        s->a = (uint16_t)((s->dp & 0xFF00u) | 0x03u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u ||
        (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x08u) != 0u) {
        s->a = 0x16u;
        object_set_sub_state(s);
        return;
    }
    s->a = 0x0035u;
    armor_test_player_within_x(s);
    if (!s->c) {
        s->a = 0x0Eu;
        object_set_sub_state(s);
        return;
    }
    object_apply_accel_down_left(s);
}

void enemy_2f_sub_jump_air(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
        object_anim_start(s);
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x08u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    }
    if ((tf & 0x04u) != 0u) {
        s->a = 0x18u;
        object_set_sub_state(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        uint8_t next = ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) ? 0x0Cu : 0x16u;
        mmx_dp_w8(s, OBJ_SUB_STATE, next);
        return;
    }
    armor_attack_contact(s);
    object_apply_accel_down_left(s);
    object_anim_advance(s);
}

void enemy_2f_sub_dash(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        uint16_t vx = ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) != 0u) ? 0x0400u : 0xFC00u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w8(s, ARMOR_EFFECT_COUNT, 0x00u);
        s->a = 0x3Bu;
        apu_queue_sound_at_object_long(s);
        mmx_dp_w8(s, 0x34u, 0x40u);
        s->a = (uint16_t)((vx & 0xFF00u) | 0x06u);
        object_anim_start(s);
    }
    armor_spawn_effect_trail(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x1Au;
        object_set_sub_state(s);
        return;
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x16u;
        object_set_sub_state(s);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        mmx_dp_w8(s, 0x10u, (uint8_t)(mmx_dp_r8(s, 0x10u) | 0x80u));
        s->a = 0x0Cu;
        object_set_sub_state(s);
        return;
    }
    s->a = 0x0050u;
    armor_test_player_within_x(s);
    if (!s->c) {
        s->a = 0x12u;
        object_set_sub_state(s);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void enemy_2f_sub_punch_hold(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
        object_anim_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x1Au;
        object_set_sub_state(s);
        return;
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x16u;
        object_set_sub_state(s);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        s->a = 0x1Au;
        object_set_sub_state(s);
        return;
    }
    armor_attack_contact(s);
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void enemy_2f_sub_punch_recover(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = 0x0Au;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_2f_fire_spawn_shot(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) != 0u) {
        enemy_shot_table_find_free(s);
        if ((s->a & 0xFFu) == 0u) {
            uint16_t slot = s->x;
            mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
            mmx_wram_w8(s, slot + 0x0Au, 0x15u);
            mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, ARMOR_FACING));
            mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF9u));
            uint16_t dx = ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) != 0u) ? 0x0013u : 0xFFEDu;
            uint16_t sx = (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS));
            mmx_wram_w16(s, slot + 0x05u, sx);
            s->a = sx;
        }
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
    object_anim_advance(s);
}

void enemy_2f_fire_start(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Bu);
    object_anim_start(s);
    armor_face_player(s);
    s->a = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    enemy_2f_fire_spawn_shot(s);
}

void enemy_2f_fire_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    enemy_2f_fire_start(s);
}

void enemy_2f_sub_fire_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_2f_fire_start(s); break;
        case 0x02u: enemy_2f_fire_spawn_shot(s); break;
        case 0x04u: enemy_2f_fire_wait(s); break;
        default: break;
    }
}

void enemy_2f_sub_fall(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x2Fu, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        s->a = 0x18u;
        object_set_sub_state(s);
        return;
    }
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(0xFA80u - vy) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA80u);
    }
    object_apply_accel_down_left(s);
}

void enemy_2f_sub_land(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->x = 0x02u;
        s->y = 0x01u;
        s->a = 0x0Au;
        camera_shake_y_start_at(s);
        s->a = 0x39u;
        apu_queue_sound_at_object_long(s);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        armor_spawn_obj_1928_10(s);
        armor_spawn_effect_pair(s);
        s->a = 0x04u;
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = 0x0Au;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_2f_state_active(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 73u) | mmx_dp_r8(s, ARMOR_FACING)));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_2f_sub_wait_dispatch(s); break;
        case 0x02u: enemy_2f_sub_approach_armor(s); break;
        case 0x04u: enemy_2f_sub_board_armor(s); break;
        case 0x06u: enemy_2f_sub_idle(s); break;
        case 0x08u: enemy_2f_sub_turn(s); break;
        case 0x0Au: enemy_2f_sub_walk(s); break;
        case 0x0Cu: enemy_2f_sub_jump_init(s); break;
        case 0x0Eu: enemy_2f_sub_jump_air(s); break;
        case 0x10u: enemy_2f_sub_dash(s); break;
        case 0x12u: enemy_2f_sub_punch_hold(s); break;
        case 0x14u: enemy_2f_sub_fire_dispatch(s); break;
        case 0x16u: enemy_2f_sub_fall(s); break;
        case 0x18u: enemy_2f_sub_land(s); break;
        case 0x1Au: enemy_2f_sub_punch_recover(s); break;
        default: break;
    }
    object_update_visibility(s);
    mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, ARMOR_HEALTH) & 0x7Fu));
    enemy_test_player_shots(s);
    uint8_t hit = (uint8_t)(s->a & 0xFFu);
    if (hit != 0u) {
        if ((hit & 0x80u) != 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            return;
        }
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
        if ((mmx_dp_r8(s, 0x10u) & 0x40u) != 0u) {
            uint8_t f = mmx_wram_r8(s, 0x1F1Bu);
            mmx_dp_w8(s, 0x3Au, f);
            mmx_dp_w8(s, ARMOR_FACING, f);
            s->a = 0x0Du;
            armor_spawn_obj_1928_2c(s);
            uint8_t w = mmx_wram_r8(s, 0x1F1Du);
            s->a = (w == 0x19u || w == 0x1Au) ? 0x3Cu : 0x09u;
            apu_queue_sound_at_object_long(s);
            mmx_dp_w8(s, 0x35u, 0x06u);
            mmx_dp_w8(s, 0x28u, 0x05u);
            mmx_dp_w8(s, 0x32u, 0x02u);
        }
    }
    armor_tick_guard_timer(s);
    armor_knockback_step(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, ARMOR_FACING)));
    enemy_contact_damage(s);
    object_collide_terrain(s);
}

void enemy_2f_state_die(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w8(s, 0x34u, 0x01u);
        if ((mmx_dp_r8(s, 0x10u) & 0x40u) != 0u) {
            mmx_dp_w8(s, 0x34u, 0x1Eu);
            armor_spawn_wreck_debris(s);
            armor_spawn_small_debris(s);
            armor_spawn_large_debris(s);
        }
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        object_spawn_effect_here(s);
        object_delete(s);
        return;
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFF0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x001Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x003Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x07u);
    object_spawn_effect_random(s);
}

void enemy_type_2f(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_2f_state_init(s); break;
        case 0x02u: enemy_2f_state_active(s); break;
        case 0x04u: enemy_2f_state_die(s); break;
        default: break;
    }
}
