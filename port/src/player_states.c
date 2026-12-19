#include "mmx_routines.h"

void player_flip_facing(MmxState *s) {
    mmx_dp_w8(s, PLAYER_FACING, (uint8_t)(mmx_dp_r8(s, PLAYER_FACING) ^ 0x40u));
}

void player_stand_step(MmxState *s) {
    player_spawn_level_8_idle_effect(s);
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) == 0u) {
        player_enter_fall(s);
        return;
    }
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, PLAYER_LOW_HEALTH_ANIM));
        player_fire(s);
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x80u) != 0u) {
        player_test_ceiling(s);
        if (!s->c) {
            player_enter_jump(s);
            return;
        }
    }
    uint8_t t4f = mmx_dp_r8(s, 0x4Fu);
    if (t4f != 0u) {
        mmx_dp_w8(s, 0x4Fu, (uint8_t)(t4f - 1u));
    }
    player_face_dpad(s);
    if (!s->z) {
        player_test_wall_ahead(s);
        if (!s->c) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
            mmx_dp_w8(s, PLAYER_STEP, 0u);
            if (mmx_dp_r8(s, 0x4Fu) != 0u) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
                return;
            }
        }
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_PROBE_X, 0u);
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x18u);
        player_probe_tile(s);
        if ((s->a & 0xFFu) == 0x13u) {
            player_enter_ladder_top_enter(s);
            return;
        }
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x08u) != 0u) {
        player_find_ladder(s);
        if (s->z) {
            mmx_dp_w8(s, 0x4Eu, 0x2Au);
            player_enter_ladder_grab(s);
            return;
        }
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x22u + mmx_dp_r8(s, PLAYER_LOW_HEALTH_ANIM)));
    player_anim_step(s);
}

void player_stand_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w16(s, PLAYER_RUN_SPEED, 0x0178u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xA552u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA597u);
    s->m8 = false;
    player_set_state_speed(s);
    player_set_normal_anims(s);
    uint8_t anim = (uint8_t)(mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET) + mmx_dp_r8(s, PLAYER_LOW_HEALTH_ANIM));
    s->a = (uint16_t)((s->a & 0xFF00u) | anim);
    object_anim_start(s);
    player_stand_step(s);
}

void player_state_stand(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_stand_init(s); break;
        case 2u: player_stand_step(s); break;
        default: break;
    }
}

void player_walk_start_step(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Cu);
        player_fire(s);
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x80u) != 0u) {
        player_test_ceiling(s);
        if (!s->c) {
            player_enter_jump(s);
            return;
        }
    }
    if (((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x03u) & mmx_dp_r8(s, PLAYER_SOLID_FLAGS)) != 0u) {
        player_enter_stand(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) == 0u) {
        player_enter_fall(s);
        return;
    }
    player_face_dpad(s);
    if (s->z) {
        player_enter_stand(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x4Eu) - 1u);
    mmx_dp_w8(s, 0x4Eu, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, PLAYER_STEP, 0u);
        return;
    }
    object_apply_speed_x(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x3Eu);
    player_anim_step(s);
}

void player_walk_start_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    player_set_state_speed(s);
    mmx_dp_w8(s, 0x4Eu, 0x05u);
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x1Cu + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET)));
    object_anim_start(s);
    player_walk_start_step(s);
}

void player_state_walk_start(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_walk_start_init(s); break;
        case 2u: player_walk_start_step(s); break;
        default: break;
    }
}

void player_walk_step(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
        player_fire_keep_frame(s);
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x80u) != 0u) {
        player_test_ceiling(s);
        if (!s->c) {
            player_enter_jump(s);
            player_state_jump(s);
            return;
        }
    }
    if (((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x03u) & mmx_dp_r8(s, PLAYER_SOLID_FLAGS)) != 0u) {
        mmx_dp_w8(s, 0x4Fu, 0u);
        player_enter_stand(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) == 0u) {
        player_enter_fall(s);
        return;
    }
    player_face_dpad(s);
    if (s->z) {
        mmx_dp_w8(s, 0x4Fu, 0x0Au);
        player_enter_stand(s);
        return;
    }
    player_set_slope_speed(s);
    object_apply_speed_x(s);
    if ((mmx_dp_r8(s, 0x7Eu) & 0x08u) != 0u && (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        return;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x2Bu);
    player_anim_step_keep_frame(s);
}

void player_walk_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w16(s, PLAYER_RUN_SPEED, 0x0178u);
    player_set_state_speed(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x09u + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET)));
    object_anim_start(s);
    player_walk_step(s);
}

void player_state_walk(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_walk_init(s); break;
        case 2u: player_walk_step(s); break;
        default: break;
    }
}

void player_jump_delay_step(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x84u) - 1u);
    mmx_dp_w8(s, 0x84u, t);
    if (t == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    }
}

void player_jump_step(MmxState *s) {
    uint8_t cc = mmx_wram_r8(s, WRAM_COPY_CHECK_STATE_COUNT);
    if ((cc & 0x80u) != 0u && (cc & 0x01u) == 0u) {
        mmx_dp_w8(s, OBJ_GRAVITY, cc);
    }
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        player_fire_keep_frame(s);
    }
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x08u) != 0u) {
        player_head_break_blocks(s);
        if (!s->z) {
            mmx_dp_w8(s, PLAYER_STEP, 0x04u);
            mmx_dp_w8(s, 0x84u, 0x02u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Fu);
            camera_shake_y_start(s);
            return;
        }
        player_enter_fall(s);
        return;
    }
    mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
    player_steer_x(s);
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        player_enter_fall(s);
        player_state_fall(s);
        return;
    }
    uint8_t pad1 = mmx_dp_r8(s, PLAYER_PAD + 1u);
    if ((pad1 & 0x80u) == 0u) {
        player_enter_fall(s);
        player_state_fall(s);
        return;
    }
    if ((pad1 & 0x08u) != 0u) {
        player_find_ladder(s);
        if (s->z) {
            mmx_dp_w8(s, 0x4Eu, 0x2Au);
            player_enter_ladder_grab(s);
            return;
        }
    }
    object_apply_accel_down_left(s);
    player_apply_push_x(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x23u);
    player_anim_step_keep_frame(s);
}

void player_jump_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    player_steer_x(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
    apu_queue_sound_long(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x01u + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET)));
    object_anim_start(s);
    player_jump_step(s);
}

void player_state_jump(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_jump_init(s); break;
        case 2u: player_jump_step(s); break;
        case 4u: player_jump_delay_step(s); break;
        default: break;
    }
}

void player_fall_step(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        player_fire_keep_frame(s);
    }
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        player_enter_land(s);
        player_state_land(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x80u) != 0u) {
        uint8_t cf = mmx_dp_r8(s, PLAYER_CONTACT_FLAGS);
        if ((cf & 0x80u) != 0u) {
            s->y = (uint16_t)(cf & 0x40u);
            mmx_dp_w8(s, 0x81u, 1u);
            player_enter_wall_kick(s);
            return;
        }
        player_test_ceiling(s);
        if (!s->c) {
            player_test_wall_near(s);
            if (s->c) {
                uint8_t wt = (uint8_t)(s->a & 0xFFu);
                if (wt == 0x3Eu) {
                    if (mmx_dp_r8(s, 0x8Au) == 0u) {
                        player_enter_hurt(s);
                        return;
                    }
                    player_enter_wall_kick(s);
                    return;
                }
                if (wt == 0x3Fu) {
                    if (mmx_dp_r8(s, 0x8Au) == 0u) {
                        player_kill(s);
                        return;
                    }
                    player_enter_wall_kick(s);
                    return;
                }
                if (s->v) {
                    uint16_t saved_y = s->y;
                    player_break_wall_block(s);
                    s->y = saved_y;
                }
                player_enter_wall_kick(s);
                return;
            }
            if (mmx_dp_r8(s, 0x3Cu) != 0u) {
                player_enter_jump(s);
                return;
            }
        }
    }
    if (((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x03u) & mmx_dp_r8(s, PLAYER_SOLID_FLAGS)) != 0u &&
        mmx_dp_r8(s, OBJ_WALL_TILE) != 0x36u) {
        player_enter_wall_slide(s);
    }
    mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    player_steer_x(s);
    uint16_t max_fall = mmx_dp_r16(s, PLAYER_MAX_FALL_SPEED);
    uint16_t cur_vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(max_fall - cur_vy) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, max_fall);
    }
    object_apply_accel_down_left(s);
    player_apply_push_x(s);
    if ((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x08u) != 0u) {
        player_find_ladder(s);
        if (s->z) {
            mmx_dp_w8(s, 0x4Eu, 0x2Au);
            player_enter_ladder_grab(s);
            return;
        }
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x26u);
    player_anim_step_keep_frame(s);
}

void player_fall_init(MmxState *s) {
    uint8_t cc = (uint8_t)(mmx_wram_r8(s, WRAM_COPY_CHECK_STATE_COUNT) - 1u);
    if ((cc & 0x80u) != 0u) {
        cc = 0u;
    }
    mmx_wram_w8(s, WRAM_COPY_CHECK_STATE_COUNT, cc);
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    player_set_state_speed(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x04u + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET)));
    object_anim_start(s);
    player_fall_step(s);
}

void player_state_fall(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_fall_init(s); break;
        case 2u: player_fall_step(s); break;
        default: break;
    }
}

void player_land_step(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
        player_fire_keep_frame(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x4Eu) - 1u);
    mmx_dp_w8(s, 0x4Eu, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x4Fu, 0u);
        player_enter_stand(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x80u) != 0u) {
        player_enter_jump(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x03u) != 0u) {
        player_enter_walk(s);
        player_state_walk(s);
        return;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x29u);
    player_anim_step_keep_frame(s);
}

void player_land_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w16(s, PLAYER_RUN_SPEED, 0x0178u);
    s->a = 0x0178u;
    mmx_dp_w8(s, 0x4Eu, 0x04u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
    apu_queue_sound_long(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x07u + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET)));
    object_anim_start(s);
    player_land_step(s);
}

void player_state_land(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_land_init(s); break;
        case 2u: player_land_step(s); break;
        default: break;
    }
}

void player_hurt_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
    apu_queue_sound_long(s);
    mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0x08u);
    mmx_dp_w8(s, PLAYER_INVULNERABLE, 0x08u);
    mmx_dp_w8(s, 0x87u, (uint8_t)(mmx_dp_r8(s, 0x87u) & 0x7Fu));
    mmx_dp_w16(s, PLAYER_PUSH_X_SPEED, 0u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xA552u);
    mmx_dp_w8(s, PLAYER_SCRIPT_HOLD, 0u);
    mmx_dp_w8(s, PLAYER_TERRAIN_OFF, 0u);
    mmx_dp_w8(s, PLAYER_SHOOT_POSE_TIMER, 0u);
    player_set_state_speed(s);
    uint8_t anim = 0x44u;
    if ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) >> 1));
        anim = 0x4Du;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | anim);
    object_anim_start(s);
}

void player_hurt_step(MmxState *s) {
    uint16_t cur_vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(0xFA80u - cur_vy) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA80u);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, PLAYER_HIT_RECOVERY_TIMER, 0x3Cu);
        if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
            apu_queue_sound_long(s);
            player_enter_stand(s);
            return;
        }
        player_enter_fall(s);
        mmx_dp_w8(s, PLAYER_STEP, 0x02u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x26u);
        object_anim_start(s);
        return;
    }
    object_anim_advance(s);
    if (((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x03u) & mmx_dp_r8(s, PLAYER_SOLID_FLAGS)) != 0u) {
        player_face_dpad(s);
        player_enter_wall_slide(s);
        mmx_dp_w8(s, PLAYER_HIT_RECOVERY_TIMER, 0x3Cu);
        mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0u);
    }
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    }
    object_apply_accel_down_left(s);
    uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(0x02u | mmx_rom_r8(s, 0x86u, (uint16_t)(0xBAC2u + lvl))));
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u) != 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        player_spawn_state_overlay(s);
    }
}

void player_state_hurt(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_hurt_init(s); break;
        case 2u: player_hurt_step(s); break;
        default: break;
    }
}

void player_wall_kick_hold(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x4Eu) - 1u);
    mmx_dp_w8(s, 0x4Eu, t);
    if ((t & 0x80u) == 0u) {
        if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Au);
            player_fire(s);
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x3Cu);
        player_anim_step(s);
        return;
    }
    mmx_dp_w8(s, PLAYER_STEP, 0x04u);
    mmx_dp_w8(s, 0x4Eu, 0x08u);
    player_flip_facing(s);
    player_set_state_speed(s);
    uint16_t spd = 0x0178u;
    if (mmx_dp_r8(s, PLAYER_DASH_KICK_TIMER) != 0u && mmx_dp_r8(s, 0x6Cu) == 0u) {
        mmx_dp_w8(s, PLAYER_DASH_MOMENTUM, 0x10u);
        spd = 0x0375u;
    }
    mmx_dp_w16(s, PLAYER_RUN_SPEED, spd);
    if ((mmx_dp_r8(s, PLAYER_FACING) & 0x40u) == 0u) {
        spd = (uint16_t)(0u - spd);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
    player_flip_facing(s);
}

void player_wall_kick_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w8(s, 0x4Eu, 0x04u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
    apu_queue_sound_long(s);
    mmx_dp_w8(s, PLAYER_FACING, mmx_dp_r8(s, 0x4Fu));
    mmx_dp_w16(s, PLAYER_PUSH_X_SPEED, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, PLAYER_FACING)));
    player_spawn_kick_spark(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x1Au + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET)));
    object_anim_start(s);
    player_wall_kick_hold(s);
}

void player_wall_kick_rise(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Au);
        player_fire_keep_frame(s);
    }
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x08u) != 0u) {
        player_head_break_blocks(s);
        if (!s->z) {
            mmx_dp_w8(s, PLAYER_STEP, 0x06u);
            mmx_dp_w8(s, 0x84u, 0x02u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Fu);
            camera_shake_y_start(s);
            return;
        }
        player_enter_fall(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x80u) != 0u) {
        uint8_t cf = mmx_dp_r8(s, PLAYER_CONTACT_FLAGS);
        if ((cf & 0x80u) != 0u) {
            s->y = (uint16_t)(cf & 0x40u);
            mmx_dp_w8(s, 0x81u, 1u);
            player_enter_wall_kick(s);
            return;
        }
        player_test_ceiling(s);
        if (!s->c) {
            player_test_wall_near(s);
            if (s->c) {
                uint8_t wt = (uint8_t)(s->a & 0xFFu);
                if (wt == 0x3Eu) {
                    if (mmx_dp_r8(s, 0x8Au) == 0u) {
                        player_enter_hurt(s);
                        return;
                    }
                    player_enter_wall_kick(s);
                    return;
                }
                if (wt == 0x3Fu) {
                    if (mmx_dp_r8(s, 0x8Au) == 0u) {
                        player_kill(s);
                        return;
                    }
                    player_enter_wall_kick(s);
                    return;
                }
                if (s->v) {
                    uint16_t saved_y = s->y;
                    player_break_wall_block(s);
                    s->y = saved_y;
                }
                player_enter_wall_kick(s);
                return;
            }
        }
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x4Eu) - 1u);
    mmx_dp_w8(s, 0x4Eu, t);
    if (t == 0u) {
        if ((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x80u) != 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
            mmx_dp_w8(s, PLAYER_STEP, 0x02u);
            s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x03u + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET)));
            object_anim_start(s);
            return;
        }
        player_enter_fall(s);
        return;
    }
    object_apply_accel_down_left(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x3Cu);
    player_anim_step_keep_frame(s);
}

void player_wall_kick_delay_step(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x84u) - 1u);
    mmx_dp_w8(s, 0x84u, t);
    if (t == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
    }
}

void player_state_wall_kick(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_wall_kick_init(s); break;
        case 2u: player_wall_kick_hold(s); break;
        case 4u: player_wall_kick_rise(s); break;
        case 6u: player_wall_kick_delay_step(s); break;
        default: break;
    }
}

void player_wall_slide_step(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x17u);
        player_fire_keep_frame(s);
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x39u);
    player_anim_step_keep_frame(s);
    uint8_t flip = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u);
    mmx_wram_w8(s, WRAM_SCRATCH, flip);
    uint8_t fac = (uint8_t)(mmx_dp_r8(s, 0x4Eu) ^ flip);
    mmx_dp_w8(s, PLAYER_FACING, fac);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | fac));

    if ((mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x4Fu, mmx_dp_r8(s, 0x4Eu));
        player_probe_slide_wall(s);
        if (s->z) {
            player_break_wall_block(s);
        }
        player_test_wall_near(s);
        if ((mmx_dp_r8(s, PLAYER_CONTACT_FLAGS) & 0x03u) != 0u) {
            mmx_dp_w8(s, 0x81u, 1u);
        }
        s->y = (uint16_t)(mmx_dp_r8(s, 0x4Eu) ^ 0x40u);
        player_enter_wall_kick(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        player_enter_stand(s);
        return;
    }
    if (((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x03u) & mmx_dp_r8(s, PLAYER_SOLID_FLAGS)) == 0u ||
        mmx_dp_r8(s, OBJ_WALL_TILE) == 0x36u) {
        player_enter_fall(s);
        return;
    }
    if (mmx_dp_r8(s, 0x8Au) == 0u) {
        player_probe_slide_wall(s);
        uint8_t wt = (uint8_t)(s->a & 0xFFu);
        if (wt == 0x3Eu) {
            player_enter_hurt(s);
            return;
        }
        if (wt == 0x3Fu) {
            player_kill(s);
            return;
        }
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_dp_r16(s, 0x61u));
    uint8_t t77 = mmx_dp_r8(s, 0x77u);
    if (t77 != 0u) {
        mmx_dp_w8(s, 0x77u, (uint8_t)(t77 - 1u));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    }
    object_apply_speed(s);
    player_spawn_slide_dust(s);
}

void player_wall_slide_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
    apu_queue_sound_long(s);
    player_set_state_speed(s);
    mmx_dp_w8(s, 0x77u, 0x08u);
    mmx_dp_w8(s, 0x4Eu, mmx_dp_r8(s, PLAYER_FACING));
    mmx_dp_w16(s, PLAYER_RUN_SPEED, 0x0178u);
    uint16_t yspd = mmx_dp_r16(s, OBJ_Y_SPEED);
    s->a = yspd;
    mmx_dp_w16(s, 0x61u, yspd);
    mmx_dp_w16(s, PLAYER_PUSH_X_SPEED, 0u);
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x17u + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET)));
    object_anim_start(s);
    player_wall_slide_step(s);
}

void player_state_wall_slide(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_wall_slide_init(s); break;
        case 2u: player_wall_slide_step(s); break;
        default: break;
    }
}

void player_dash_step(MmxState *s) {
    player_spawn_dash_dust(s);
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x13u);
        player_fire_keep_frame(s);
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x80u) != 0u) {
        player_test_ceiling(s);
        if (!s->c) {
            player_set_normal_hitbox(s);
            player_enter_jump(s);
            return;
        }
    }
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) == 0u) {
        player_set_normal_hitbox(s);
        player_enter_fall(s);
        return;
    }
    uint8_t wall_bit = ((mmx_dp_r8(s, PLAYER_FACING) & 0x40u) != 0u) ? 0x01u : 0x02u;
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & wall_bit) != 0u) {
        player_enter_dash_end(s);
        return;
    }
    player_test_dash_held(s);
    if (s->z) {
        player_enter_dash_end(s);
        return;
    }
    object_apply_speed_x(s);
    uint8_t dt = (uint8_t)(mmx_dp_r8(s, PLAYER_DASH_TIMER) - 1u);
    mmx_dp_w8(s, PLAYER_DASH_TIMER, dt);
    if ((dt & 0x80u) != 0u) {
        player_enter_dash_end(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        player_spawn_state_overlay(s);
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x35u);
    player_anim_step_keep_frame(s);
}

void player_dash_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w8(s, 0x75u, 0u);
    player_set_state_speed(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
    apu_queue_sound_long(s);
    player_set_normal_anims(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x13u + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET)));
    object_anim_start(s);
    mmx_dp_w8(s, PLAYER_DASH_MOMENTUM, 0x10u);
    mmx_dp_w16(s, PLAYER_RUN_SPEED, 0x0375u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBB38u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA597u);
    mmx_dp_w8(s, PLAYER_DASH_TIMER, 0x20u);
    player_dash_step(s);
}

void player_state_dash(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_dash_init(s); break;
        case 2u: player_dash_step(s); break;
        default: break;
    }
}

void player_state_dash_end(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_STEP) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 1u);
        mmx_dp_w16(s, PLAYER_RUN_SPEED, 0x0178u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xA552u);
        s->a = 0xA552u;
        mmx_dp_w8(s, 0x4Eu, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x16u + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET)));
        object_anim_start(s);
    }
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x16u);
        player_fire(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x4Eu) - 1u);
    mmx_dp_w8(s, 0x4Eu, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x4Fu, 0u);
        player_enter_stand(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x80u) != 0u) {
        player_enter_jump(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x03u) != 0u) {
        player_enter_walk(s);
        return;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x29u);
    player_anim_step(s);
}

void player_warp_in_start(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, 0u);
    mmx_dp_w8(s, PLAYER_CONTACT_FLAGS, 0u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xF800u);
    s->a = 0xF800u;
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Eu);
    apu_queue_sound_long(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x47u);
    object_anim_start(s);
}

void player_warp_in_fall(MmxState *s) {
    uint8_t toff = mmx_dp_r8(s, PLAYER_TERRAIN_OFF);
    if (toff != 0u) {
        mmx_dp_w8(s, PLAYER_TERRAIN_OFF, (uint8_t)(toff - 1u));
    }
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        mmx_dp_w8(s, PLAYER_TERRAIN_OFF, 0u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x48u);
        object_anim_start(s);
        return;
    }
    object_apply_speed(s);
}

void player_warp_in_land(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        player_enter_stand(s);
        return;
    }
    object_anim_advance(s);
}

void player_state_warp_in(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_warp_in_start(s); break;
        case 2u: player_warp_in_fall(s); break;
        case 4u: player_warp_in_land(s); break;
        default: break;
    }
}

void player_spawn_death_orbs(MmxState *s) {
    for (int16_t y = 7; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x0Eu);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)((uint8_t)y + mmx_wram_r8(s, WRAM_SCRATCH)));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->x8 = true;
}

void player_dead_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_wram_w16(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x0101u);
    mmx_wram_w16(s, WRAM_OBJ_HOLD_ENEMIES, 0x0101u);
    mmx_wram_w16(s, WRAM_OBJ_HOLD_1928, 0x0101u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA597u);
    mmx_wram_w8(s, WRAM_OBJ_SKIP_PLAYER, 0x97u);
    player_load_weapon_palette(s);
    mmx_dp_w8(s, PLAYER_HIT_RECOVERY_TIMER, 0u);
    mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0u);
    mmx_dp_w8(s, 0x8Bu, 0x1Eu);
    mmx_dp_w8(s, PLAYER_TERRAIN_OFF, 0x1Eu);
    player_spawn_death_effect(s);
    player_set_normal_anims(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x44u);
    object_anim_start(s);
}

void player_dead_flash_wait(MmxState *s) {
    if (mmx_dp_r8(s, 0x8Bu) == 0x02u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xF1u));
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x8Bu) - 1u);
    mmx_dp_w8(s, 0x8Bu, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, PLAYER_STEP, 0x04u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
    apu_queue_sound_long(s);
    mmx_dp_w8(s, 0x19u, 0u);
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 0u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 32u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 64u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0u);
    mmx_wram_w8(s, WRAM_OBJ_SKIP_PLAYER, 0u);
    mmx_dp_w8(s, 0x4Fu, 0x3Cu);
    mmx_dp_w8(s, 0x8Bu, 0xA0u);
    s->y = 0x0004u;
    vram_dma_list_queue_long(s);
    mmx_wram_w8(s, WRAM_SCRATCH, 0u);
    player_spawn_death_orbs(s);
}

void player_dead_step_done(MmxState *s) {
    (void)s;
}

void player_dead_fade_and_orbs(MmxState *s) {
    uint8_t t4f = (uint8_t)(mmx_dp_r8(s, 0x4Fu) - 1u);
    mmx_dp_w8(s, 0x4Fu, t4f);
    if (t4f == 0u) {
        mmx_dp_w8(s, 0x4Fu, 0x03u);
        palette_brighten_step(s);
    }
    uint8_t t8b = mmx_dp_r8(s, 0x8Bu);
    if (t8b >= 0x01u && (t8b & 0x1Fu) == 0u) {
        mmx_wram_w8(s, WRAM_SCRATCH, 0x08u);
        player_spawn_death_orbs(s);
    }
    t8b = (uint8_t)(t8b - 1u);
    mmx_dp_w8(s, 0x8Bu, t8b);
    if (t8b != 0u) {
        player_dead_step_done(s);
        return;
    }
    mmx_dp_w8(s, PLAYER_STEP, 0x06u);
    mmx_wram_w8(s, 0x1F0Bu, (uint8_t)(mmx_wram_r8(s, 0x1F0Bu) + 1u));
    mmx_wram_w8(s, 0x1F0Eu, 0u);
    mmx_wram_w8(s, 0x1F0Fu, 0u);
}

void player_state_dead(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_dead_init(s); break;
        case 2u: player_dead_flash_wait(s); break;
        case 4u: player_dead_fade_and_orbs(s); break;
        case 6u: player_dead_step_done(s); break;
        default: break;
    }
}
