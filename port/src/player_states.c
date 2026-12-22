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

void player_state_caught(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_STEP) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 1u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x45u);
        object_anim_start(s);
        return;
    }
    object_anim_advance(s);
}

void player_state_frozen(MmxState *s) {
    (void)s;
}

void player_state_hold(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_FLOOR_SNAP_OFF) != 0u) {
        return;
    }
    object_anim_advance(s);
}

void player_wait_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_SHOOT_ANIM_OFFSET, 0x22u);
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x02u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x28u);
        object_anim_start(s);
        player_set_state_speed(s);
        return;
    }
    mmx_dp_w8(s, PLAYER_STEP, 0x04u);
    mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x22u);
    object_anim_start(s);
}

void player_wait_fall(MmxState *s) {
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x22u);
        object_anim_start(s);
        return;
    }
    object_apply_accel_down_left(s);
}

void player_wait_stand(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) != 0x46u && (mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0u);
    }
    object_anim_advance(s);
}

void player_state_wait(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_wait_init(s); break;
        case 2u: player_wait_fall(s); break;
        case 4u: player_wait_stand(s); break;
        default: break;
    }
}

void player_stage_clear_init(MmxState *s) {
    mmx_wram_w16(s, 0x1E70u, 0xFFE0u);
    mmx_wram_w16(s, 0x1E74u, 0xFFE0u);
    mmx_wram_w16(s, 0x1E72u, 0x0120u);
    mmx_wram_w16(s, 0x1E76u, 0x0120u);
    mmx_dp_w8(s, PLAYER_INVULNERABLE, (uint8_t)(mmx_dp_r8(s, PLAYER_INVULNERABLE) + 1u));
    player_load_weapon_palette(s);
    mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0u);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x02u);
        s->m8 = false;
        player_set_state_speed(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x28u);
        object_anim_start(s);
        return;
    }
    mmx_dp_w8(s, PLAYER_STEP, 0x04u);
    uint16_t rel = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    uint8_t fac = (((uint16_t)(rel - 0x0080u) & 0x8000u) != 0u) ? 0x40u : 0x00u;
    mmx_dp_w8(s, PLAYER_FACING, fac);
    mmx_dp_w16(s, OBJ_X_SPEED, (fac & 0x40u) ? 0x0178u : 0xFE88u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA597u);
    s->a = 0xA597u;
    player_set_normal_anims(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x2Bu);
    object_anim_start(s);
}

void player_stage_clear_land_wait(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0u);
        mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0u);
        return;
    }
    object_apply_accel_down_left(s);
}

void player_stage_clear_center_x(MmxState *s) {
    uint16_t diff = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) - 0x0080u);
    if ((diff & 0x8000u) != 0u) {
        diff = (uint16_t)(0u - diff);
    }
    s->a = diff;
    if (((uint16_t)(diff - 0x0002u) & 0x8000u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x06u);
        mmx_dp_w8(s, PLAYER_TERRAIN_OFF, 0x06u);
        uint8_t f26 = mmx_wram_r8(s, 0x1F26u);
        uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
        bool long_wait = false;
        if (f26 != 0u) {
            if (lvl >= 0x09u) {
                long_wait = true;
            } else if (mmx_wram_r8(s, WRAM_BOSS_INTRO_SKIPPED) == 0u && lvl != 0u) {
                long_wait = true;
            }
        }
        if (long_wait) {
            mmx_dp_w8(s, 0x8Bu, 0x68u);
            mmx_dp_w8(s, PLAYER_FORCED_PAD, 0x01u);
        } else {
            mmx_dp_w8(s, 0x8Bu, 0x20u);
            mmx_dp_w8(s, PLAYER_FORCED_PAD, 0u);
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x22u);
        object_anim_start(s);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

static bool stage_boss_beaten(const MmxState *s) {
    uint8_t level = mmx_wram_r8(s, WRAM_LEVEL_ID);
    return mmx_wram_r8(s, 0x1F26u) != 0u && level != 0u &&
           (level >= 0x09u || mmx_wram_r8(s, WRAM_BOSS_INTRO_SKIPPED) == 0u);
}

void player_stage_clear_play_fanfare(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x08u);
    if (stage_boss_beaten(s)) {
        s->a = 0x0021u;
        apu_play_song_long(s);
    }
}

void player_stage_clear_fanfare_wait(MmxState *s) {
    uint16_t t = (uint16_t)(mmx_dp_r16(s, 0x8Bu) - 1u);
    mmx_dp_w16(s, 0x8Bu, t);
    if (t != 0u) {
        return;
    }
    uint8_t f26 = mmx_wram_r8(s, 0x1F26u);
    uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    bool do_pose = false;
    if (f26 != 0u && lvl != 0u) {
        if (lvl >= 0x09u || mmx_wram_r8(s, WRAM_BOSS_INTRO_SKIPPED) == 0u) {
            do_pose = true;
        }
    }
    if (do_pose) {
        mmx_dp_w8(s, PLAYER_STEP, 0x0Au);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Eu);
        object_anim_start(s);
        return;
    }
    mmx_dp_w8(s, PLAYER_STEP, 0x0Cu);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x49u);
    object_anim_start(s);
}

void player_stage_clear_pose_end(MmxState *s) {
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x80u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x0Cu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x49u);
        object_anim_start(s);
        return;
    }
    if ((af & 0x01u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x2Du);
        apu_queue_sound_long(s);
        player_spawn_victory_effect(s);
    }
    object_anim_advance(s);
}

void player_stage_clear_beam_start(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x0Eu);
        mmx_dp_w8(s, PLAYER_TERRAIN_OFF, (uint8_t)(mmx_dp_r8(s, PLAYER_TERRAIN_OFF) + 1u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Fu);
        apu_queue_sound_long(s);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0AA6u);
        s->a = 0x0A47u;
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void player_stage_clear_beam_up(MmxState *s) {
    object_apply_speed(s);
    object_test_out_of_range(s);
    if (s->c) {
        mmx_wram_w8(s, WRAM_STAGE_EXIT, 0xFFu);
        player_enter_frozen(s);
    }
}

void player_state_stage_clear(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_stage_clear_init(s); break;
        case 2u: player_stage_clear_land_wait(s); break;
        case 4u: player_stage_clear_center_x(s); break;
        case 6u: player_stage_clear_play_fanfare(s); break;
        case 8u: player_stage_clear_fanfare_wait(s); break;
        case 10u: player_stage_clear_pose_end(s); break;
        case 12u: player_stage_clear_beam_start(s); break;
        case 14u: player_stage_clear_beam_up(s); break;
        default: break;
    }
}

void player_state_ladder_grab(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_STEP) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 1u);
        uint16_t off = (uint16_t)(int16_t)(int8_t)mmx_dp_r8(s, 0x86u);
        uint16_t nx = (uint16_t)(((uint16_t)(off + mmx_dp_r16(s, OBJ_X_POS)) & 0xFFF0u) + 0x0008u);
        mmx_dp_w16(s, OBJ_X_POS, nx);
        s->a = nx;
        mmx_dp_w16(s, PLAYER_PUSH_X_SPEED, 0u);
        mmx_dp_w8(s, PLAYER_SHOOT_POSE_TIMER, 0u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x40u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, 0x4Eu));
        mmx_dp_w8(s, PLAYER_STEP, 0u);
        return;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x40u);
    player_anim_step(s);
}

void player_state_ladder_top_exit(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_STEP) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 1u);
        uint16_t ny = (uint16_t)((mmx_dp_r16(s, OBJ_Y_POS) & 0xFFF0u) + 0xFFF9u);
        mmx_dp_w16(s, OBJ_Y_POS, ny);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        s->a = 0x0200u;
        mmx_dp_w8(s, PLAYER_SHOOT_POSE_TIMER, 0u);
        mmx_dp_w8(s, 0x4Eu, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x41u);
        object_anim_start(s);
    }
    object_apply_speed_y(s);
    uint8_t t = mmx_dp_r8(s, 0x4Eu);
    if (t != 0u) {
        mmx_dp_w8(s, 0x4Eu, (uint8_t)(t - 1u));
        return;
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, PLAYER_TERRAIN_OFF, 0u);
        player_enter_stand(s);
        return;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x41u);
    player_anim_step(s);
}

void player_state_ladder_top_enter(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_STEP) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 1u);
        uint16_t nx = (uint16_t)((mmx_dp_r16(s, OBJ_X_POS) & 0xFFF0u) + 0x0008u);
        mmx_dp_w16(s, OBJ_X_POS, nx);
        s->a = nx;
        mmx_dp_w8(s, PLAYER_SHOOT_POSE_TIMER, 0u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x42u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        uint16_t ny = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0018u);
        mmx_dp_w16(s, OBJ_Y_POS, ny);
        s->a = ny;
        player_enter_ladder(s);
        player_state_ladder(s);
        return;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x42u);
    player_anim_step(s);
}

void player_state_ladder(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_STEP) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 1u);
        mmx_dp_w8(s, PLAYER_TERRAIN_OFF, (uint8_t)(mmx_dp_r8(s, PLAYER_TERRAIN_OFF) + 1u));
        mmx_dp_w8(s, PLAYER_SOLID_FLAGS, 0u);
        mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, 0u);
        mmx_dp_w8(s, PLAYER_CONTACT_FLAGS, 0u);
        player_set_state_speed(s);
        mmx_dp_w16(s, PLAYER_RUN_SPEED, 0x0178u);
        s->a = 0x0100u | (uint8_t)(0x21u + mmx_dp_r8(s, PLAYER_SHOOT_ANIM_OFFSET));
        object_anim_start(s);
    }
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        player_face_dpad(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x21u);
        player_fire(s);
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    uint8_t pad1 = mmx_dp_r8(s, PLAYER_PAD + 1u);
    if ((pad1 & 0x0Cu) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, (pad1 & 0x04u) ? 0xFE88u : 0x0178u);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, 0u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
    player_probe_tile(s);
    uint8_t t = (uint8_t)(s->a & 0xFFu);
    if (t == 0x00u) {
        mmx_dp_w8(s, PLAYER_TERRAIN_OFF, 0u);
        player_enter_fall(s);
        return;
    }
    if (t == 0x13u && (pad1 & 0x08u) != 0u) {
        player_enter_ladder_top_exit(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x80u) != 0u) {
        mmx_dp_w8(s, PLAYER_TERRAIN_OFF, 0u);
        player_enter_fall(s);
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x10u);
    player_probe_tile(s);
    if ((s->a & 0xFFu) == 0x3Bu) {
        mmx_dp_w8(s, PLAYER_TERRAIN_OFF, 0u);
        player_enter_stand(s);
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_SHOOT_POSE_TIMER) & 0x80u) != 0u) {
        if (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) == 0u) {
            return;
        }
        object_apply_speed_y(s);
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x43u);
    player_anim_step(s);
}

void player_state_ride_armor(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_STEP) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 1u);
        s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, 0x7Bu));
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void player_stun_fall_done(MmxState *s) {
    (void)s;
}

void player_stun_fall_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0x08u);
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) == 0x09u) {
        mmx_dp_w8(s, PLAYER_FACING, 0x40u);
    }
    mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0u);
    mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0u);
    player_load_weapon_palette(s);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA597u);
    player_set_normal_anims(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x44u);
    object_anim_start(s);
    player_set_state_speed(s);
}

void player_stun_fall_land(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u && (mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
        apu_queue_sound_long(s);
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x02u));
        mmx_dp_w8(s, 0x7Eu, (uint8_t)(mmx_dp_r8(s, 0x7Eu) | 0x80u));
        player_set_stun_anims(s);
        mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA886u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        return;
    }
    object_anim_advance(s);
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    }
    object_apply_accel_down_left(s);
    uint16_t cur_vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(0xFA80u - cur_vy) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA80u);
    }
    uint8_t base_attr = ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) != 0u) ? 0x00u : 0x02u;
    uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(base_attr | mmx_rom_r8(s, 0x86u, (uint16_t)(0xBAC2u + lvl))));
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u) != 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        player_spawn_state_overlay(s);
    }
}

void player_state_stun_fall(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_stun_fall_init(s); break;
        case 2u: player_stun_fall_land(s); break;
        case 4u: player_stun_fall_done(s); break;
        default: break;
    }
}

void player_state_stun_pose(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_STEP) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 1u);
        player_set_stun_anims(s);
        mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA886u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    }
}

void player_state_pose_2(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_STEP) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 1u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_anim_start(s);
    }
}

void player_health_refill_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w8(s, PLAYER_INVULNERABLE, 0u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA597u);
    s->a = 0xA597u;
    mmx_dp_w8(s, 0x8Bu, 0x05u);
    player_set_normal_anims(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Eu);
    object_anim_start(s);
}

void player_health_refill_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x8Bu) - 1u);
    mmx_dp_w8(s, 0x8Bu, t);
    if (t == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        mmx_dp_w8(s, 0x8Bu, 0x02u);
        enemy_shot_table_clear(s);
        player_spawn_ring_effect(s);
    }
}

void player_health_refill_tick(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x8Bu) - 1u);
    mmx_dp_w8(s, 0x8Bu, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x8Bu, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
    apu_queue_sound_long(s);
    uint8_t hp = (uint8_t)(mmx_dp_r8(s, PLAYER_HEALTH) + 1u);
    mmx_dp_w8(s, PLAYER_HEALTH, hp);
    if (hp >= mmx_wram_r8(s, WRAM_MAX_HEALTH)) {
        mmx_dp_w8(s, PLAYER_STEP, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x22u);
        object_anim_start(s);
    }
    mmx_dp_w8(s, PLAYER_HEALTH, (uint8_t)(mmx_dp_r8(s, PLAYER_HEALTH) | 0x80u));
}

void player_health_refill_done(MmxState *s) {
    (void)s;
}

void player_state_health_refill(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_health_refill_init(s); break;
        case 2u: player_health_refill_wait(s); break;
        case 4u: player_health_refill_tick(s); break;
        case 6u: player_health_refill_done(s); break;
        default: break;
    }
}

void player_scripted_charge_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w8(s, PLAYER_INVULNERABLE, 0u);
    mmx_dp_w8(s, PLAYER_SCRIPT_HOLD, 0u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA597u);
    s->a = 0xA597u;
    mmx_dp_w8(s, 0x8Bu, 0xC8u);
    player_set_normal_anims(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x22u);
    object_anim_start(s);
}

void player_scripted_charge_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x8Bu) - 1u);
    mmx_dp_w8(s, 0x8Bu, t);
    if (t == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        mmx_dp_w8(s, 0x8Bu, 0x3Cu);
        mmx_dp_w8(s, PLAYER_FORCED_PAD, 0u);
        return;
    }
    mmx_dp_w8(s, PLAYER_FORCED_PAD, (uint8_t)(mmx_dp_r8(s, PLAYER_FORCED_PAD) | 0x40u));
}

void player_scripted_charge_end(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x8Bu) - 1u);
    mmx_dp_w8(s, 0x8Bu, t);
    if (t == 0u) {
        mmx_wram_w8(s, 0x1F31u, 0u);
        mmx_wram_w8(s, 0x1F3Bu, 0u);
        player_enter_stand(s);
        return;
    }
    if (mmx_dp_r8(s, PLAYER_SHOT_LEVEL) != 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        player_fire(s);
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x22u);
    player_anim_step(s);
}

void player_state_scripted_charge(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_scripted_charge_init(s); break;
        case 2u: player_scripted_charge_wait(s); break;
        case 4u: player_scripted_charge_end(s); break;
        default: break;
    }
}

void player_hadouken_start(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w8(s, PLAYER_SHOOT_POSE_TIMER, 0u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Fu);
    object_anim_start(s);
}

void player_hadouken_fire(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x50u);
        object_anim_start(s);
        if (mmx_dp_r8(s, PLAYER_WEAPON) == 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0xAFu);
            apu_queue_sound_long(s);
            player_spawn_hadouken_shot(s);
            return;
        }
    }
    object_anim_advance(s);
}

void player_hadouken_finish(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        player_enter_stand(s);
        return;
    }
    object_anim_advance(s);
}

void player_state_hadouken(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_hadouken_start(s); break;
        case 2u: player_hadouken_fire(s); break;
        case 4u: player_hadouken_finish(s); break;
        default: break;
    }
}

void player_ending_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    mmx_dp_w16(s, PLAYER_PAD, 0u);
    mmx_dp_w16(s, PLAYER_PAD + 2u, 0u);
    mmx_dp_w16(s, PLAYER_PAD + 4u, 0u);
    mmx_wram_w16(s, 0x1E74u, 0x00C0u);
    mmx_wram_w16(s, 0x1E76u, 0x00C0u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0xFED0u);
    s->a = 0xFE2Bu;
    object_anim_start(s);
    s->a = 0xFEDFu;
    text_box_task_start(s);
    mmx_wram_w8(s, 0x1F34u, 0x01u);
}

void player_ending_start_dash(MmxState *s) {
    if (mmx_wram_r8(s, 0x0060u) == 0u) {
        mmx_wram_w16(s, 0x1E5Eu, mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC8Bu);
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        mmx_dp_w8(s, PLAYER_FORCED_PAD, 0x40u);
        mmx_dp_w8(s, 0x75u, 0u);
        s->a = 0xFC08u;
        apu_queue_sound_long(s);
        s->a = 0xFC35u;
        object_anim_start(s);
        return;
    }
    uint8_t s3c = mmx_wram_r8(s, 0x1F3Cu);
    if (s3c == 0x0Cu) {
        s->y = 0x01u;
        s->a = (uint16_t)((s->a & 0xFF00u) | 0xF6u);
        apu_queue_command_long(s);
    } else if (s3c == 0x0Du) {
        mmx_dp_w8(s, PLAYER_FORCED_PAD, 0x40u);
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void player_ending_dash_to_center(MmxState *s) {
    mmx_dp_w8(s, PLAYER_FORCED_PAD, 0x40u);
    uint16_t target = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0088u);
    s->a = target;
    if (target >= mmx_dp_r16(s, OBJ_X_POS)) {
        mmx_dp_w8(s, PLAYER_STEP, 0x06u);
        mmx_dp_w8(s, PLAYER_FORCED_PAD, 0u);
        mmx_dp_w8(s, PLAYER_PAD + 1u, 0u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x15u);
        object_anim_start(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
        apu_queue_sound_long(s);
        mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0u);
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x2Fu);
        mmx_wram_w8(s, WRAM_COLDATA_RED, 0u);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0u);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0u);
        return;
    }
    player_spawn_dash_dust(s);
    object_apply_speed_x(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        player_spawn_state_overlay(s);
    }
    object_anim_advance(s);
}

void player_ending_fade_white(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        return;
    }
    mmx_wram_w8(s, WRAM_COLDATA_RED, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_RED) + 1u));
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_GREEN) + 1u));
    uint8_t b = (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_BLUE) + 1u);
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, b);
    if (b == 0x1Fu) {
        mmx_dp_w8(s, PLAYER_STEP, 0x08u);
        mmx_wram_w8(s, WRAM_VRAM_CLEAR_MASK, (uint8_t)(mmx_wram_r8(s, WRAM_VRAM_CLEAR_MASK) | 0x04u));
    }
}

void player_ending_done(MmxState *s) {
    (void)s;
}

void player_ending_white_flash(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_COLDATA_RED) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x0Au);
        mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x80u);
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0xA0u);
        mmx_wram_w8(s, WRAM_COLDATA_RED, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x1Fu);
        player_spawn_ending_object(s);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        return;
    }
    mmx_wram_w8(s, WRAM_COLDATA_RED, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_RED) - 1u));
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_GREEN) - 1u));
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_BLUE) - 1u));
}

void player_state_ending(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_ending_init(s); break;
        case 2u: player_ending_start_dash(s); break;
        case 4u: player_ending_dash_to_center(s); break;
        case 6u: player_ending_fade_white(s); break;
        case 8u: player_ending_white_flash(s); break;
        case 10u: player_ending_done(s); break;
        default: break;
    }
}

void player_scene_wait_step(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Cu) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x02u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
    }
}

void player_scene_wait_step_2(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Cu) == 0x02u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void player_scene_wait_step_3(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Cu) == 0x03u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void player_scene_anim_step(MmxState *s) {
    object_anim_advance(s);
}

void player_scene_wait_step_5(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Cu) == 0x05u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_anim_start(s);
    }
    player_scene_anim_step(s);
}

void player_state_scene_steps(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_scene_wait_step(s); break;
        case 2u: player_scene_wait_step_2(s); break;
        case 4u: player_scene_wait_step_3(s); break;
        case 6u: player_scene_wait_step_5(s); break;
        case 8u: player_scene_anim_step(s); break;
        default: break;
    }
}

void player_teleport_out_start(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x49u);
    object_anim_start(s);
}

void player_teleport_out_launch(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        mmx_dp_w8(s, PLAYER_TERRAIN_OFF, 0x04u);
        mmx_dp_w8(s, PLAYER_INVULNERABLE, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Fu);
        apu_queue_sound_long(s);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0AA6u);
        uint16_t cx = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
        mmx_wram_w16(s, 0x1E5Eu, cx);
        mmx_wram_w16(s, 0x1E60u, cx);
        uint16_t cy = mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y);
        mmx_wram_w16(s, 0x1E68u, cy);
        mmx_wram_w16(s, 0x1E6Eu, cy);
        s->a = (uint16_t)((cy & 0xFF00u) | 0x47u);
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void player_teleport_out_rise(MmxState *s) {
    object_apply_speed_y(s);
    object_test_out_of_range(s);
    if (s->c) {
        mmx_wram_w8(s, WRAM_STAGE_EXIT, 0xFFu);
        player_enter_frozen(s);
    }
}

void player_state_teleport_out(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_teleport_out_start(s); break;
        case 2u: player_teleport_out_launch(s); break;
        case 4u: player_teleport_out_rise(s); break;
        default: break;
    }
}

void player_knockdown_init(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
    apu_queue_sound_long(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Au);
    object_anim_start(s);
    mmx_dp_w8(s, 0x87u, (uint8_t)(mmx_dp_r8(s, 0x87u) | 0x80u));
    player_set_state_speed(s);
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x08u);
        return;
    }
    mmx_dp_w8(s, PLAYER_STEP, 0x02u);
}

void player_knockdown_fall(MmxState *s) {
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Bu);
        object_anim_start(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
        apu_queue_sound_long(s);
        uint16_t ny = (uint16_t)(((uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED))) >> 1);
        mmx_dp_w16(s, OBJ_Y_SPEED, ny);
    }
    object_apply_accel_down_left(s);
    object_anim_advance(s);
}

void player_knockdown_bounce(MmxState *s) {
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
        apu_queue_sound_long(s);
        mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Cu);
        object_anim_start(s);
    }
    object_apply_accel_down_left(s);
    object_anim_advance(s);
}

void player_knockdown_recover(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, PLAYER_KNOCKDOWN_TIMER) - 1u);
    mmx_dp_w8(s, PLAYER_KNOCKDOWN_TIMER, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x87u, (uint8_t)(mmx_dp_r8(s, 0x87u) & 0x7Fu));
        player_enter_stand(s);
        return;
    }
    object_anim_advance(s);
}

void player_knockdown_wait_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Bu);
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0360u);
    }
    object_anim_advance(s);
}

void player_state_knockdown(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_knockdown_init(s); break;
        case 2u: player_knockdown_fall(s); break;
        case 4u: player_knockdown_bounce(s); break;
        case 6u: player_knockdown_recover(s); break;
        case 8u: player_knockdown_wait_anim(s); break;
        default: break;
    }
}

void player_state_victory_pose(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_STEP) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 1u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Eu);
        object_anim_start(s);
        return;
    }
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x80u) != 0u) {
        player_enter_stand(s);
        return;
    }
    if ((af & 0x01u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x2Du);
        apu_queue_sound_long(s);
        player_spawn_victory_effect(s);
    }
    object_anim_advance(s);
}

void player_scripted_walk_init(MmxState *s) {
    mmx_dp_w8(s, PLAYER_SHOOT_ANIM_OFFSET, 0x22u);
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x02u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x28u);
        object_anim_start(s);
        player_set_state_speed(s);
        return;
    }
    mmx_dp_w8(s, PLAYER_STEP, 0x04u);
}

void player_scripted_walk_land_wait(MmxState *s) {
    if ((mmx_dp_r8(s, PLAYER_SOLID_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x04u);
        return;
    }
    object_apply_accel_down_left(s);
}

void player_scripted_walk_start_move(MmxState *s) {
    mmx_dp_w8(s, PLAYER_STEP, 0x06u);
    mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x2Bu);
    object_anim_start(s);
    uint16_t rel = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    uint16_t spd = (rel < 0x0030u) ? 0x0178u : 0xFE88u;
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
    mmx_dp_w8(s, PLAYER_FACING, ((spd & 0x8000u) != 0u) ? 0x00u : 0x40u);
}

void player_scripted_walk_step(MmxState *s) {
    uint16_t diff = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) - 0x0030u);
    if ((diff & 0x8000u) != 0u) {
        diff = (uint16_t)(0u - diff);
    }
    s->a = diff;
    if (diff < 0x0002u) {
        mmx_dp_w8(s, PLAYER_STEP, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x22u);
        object_anim_start(s);
        mmx_dp_w8(s, PLAYER_FACING, 0x40u);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void player_scripted_walk_done(MmxState *s) {
    (void)s;
}

void player_state_scripted_walk(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_STEP)) {
        case 0u: player_scripted_walk_init(s); break;
        case 2u: player_scripted_walk_land_wait(s); break;
        case 4u: player_scripted_walk_start_move(s); break;
        case 6u: player_scripted_walk_step(s); break;
        case 8u: player_scripted_walk_done(s); break;
        default: break;
    }
}

void player_init(MmxState *s) {
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, PLAYER_LOW_HEALTH_ANIM, 0u);
    mmx_dp_w8(s, PLAYER_FACING, (mmx_wram_r8(s, WRAM_ENDING_FLAG) != 0u) ? 0x00u : 0x40u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, PLAYER_TERRAIN_OFF, 0u);
    mmx_dp_w8(s, 0x78u, 0x04u);
    mmx_dp_w8(s, OBJ_X_SUB, 0u);
    mmx_dp_w8(s, OBJ_Y_SUB, 0u);
    mmx_dp_w8(s, PLAYER_SHOOT_ANIM_OFFSET, 0x22u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, (mmx_wram_r8(s, WRAM_ENDING_FLAG) != 0u) ? 0x44u : 0x22u);
    uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(0x02u | mmx_rom_r8(s, 0x86u, (uint16_t)(0xBAC2u + lvl))));
    mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0u);
    mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0u);
    mmx_dp_w8(s, 0x66u, 0xFFu);
    mmx_dp_w8(s, 0x82u, 0u);
    s->x = (uint16_t)(lvl << 2);
    s->m8 = false;
    checkpoint_place_object_long(s);
    mmx_dp_w16(s, PLAYER_PUSH_X_SPEED, 0u);
    mmx_dp_w16(s, OBJ_PREV_X, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w16(s, OBJ_PREV_Y, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_dp_w16(s, OBJ_HITBOX, 0xA552u);
    mmx_dp_w16(s, PLAYER_MAX_FALL_SPEED, 0xFA80u);
    mmx_wram_w16(s, 0x1E70u, 0x0060u);
    mmx_wram_w16(s, 0x1E72u, 0x0080u);
    mmx_wram_w16(s, 0x1E74u, 0x0080u);
    mmx_wram_w16(s, 0x1E76u, 0x0080u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA597u);
    s->m8 = true;
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, (uint8_t)(mmx_dp_r8(s, OBJ_SCREEN_FLAGS) + 1u));
    mmx_dp_w8(s, PLAYER_INVULNERABLE, 0u);
    mmx_dp_w8(s, PLAYER_SHOT_INVULNERABLE, 0u);
    mmx_dp_w8(s, PLAYER_CONTACT_IMMUNE, 0u);
    mmx_dp_w8(s, PLAYER_HIT_IMMUNE, 0u);
    mmx_dp_w8(s, PLAYER_HADOUKEN_STEP, 0u);
    mmx_dp_w8(s, PLAYER_HADOUKEN_TIMER, 0u);
    mmx_dp_w8(s, PLAYER_SHOT_LIMIT, 0x03u);
    mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0x08u);
    prng_next(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x47u);
    object_anim_start(s);
    player_spawn_armor_parts(s);
}

void player_main(MmxState *s) {
    uint8_t exit_flag = mmx_wram_r8(s, WRAM_STAGE_EXIT);
    if (exit_flag != 0u && (exit_flag & 0x80u) == 0u &&
        mmx_dp_r8(s, OBJ_SUB_STATE) != 0x1Au &&
        mmx_dp_r8(s, PLAYER_HEALTH) != 0u) {
        player_enter_stage_clear(s);
        return;
    }
    uint8_t rec = mmx_dp_r8(s, PLAYER_HIT_RECOVERY_TIMER);
    if (rec != 0u) {
        mmx_dp_w8(s, OBJ_SCREEN_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u));
        if (mmx_dp_r8(s, OBJ_SUB_STATE) != 0x18u) {
            rec--;
            mmx_dp_w8(s, PLAYER_HIT_RECOVERY_TIMER, rec);
            if (rec == 0u) {
                mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 1u);
                mmx_dp_w8(s, PLAYER_INVULNERABLE, 0u);
            }
        }
    }
    uint8_t dkt = mmx_dp_r8(s, PLAYER_DASH_KICK_TIMER);
    if (dkt != 0u) {
        mmx_dp_w8(s, PLAYER_DASH_KICK_TIMER, (uint8_t)(dkt - 1u));
    }
    player_hadouken_input(s);
    player_charge_update(s);
    player_double_tap_dash(s);
    player_dash_button(s);
    player_low_health_check(s);

    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: player_state_stand(s); break;
        case 0x02u: player_state_walk_start(s); break;
        case 0x04u: player_state_walk(s); break;
        case 0x06u: player_state_jump(s); break;
        case 0x08u: player_state_fall(s); break;
        case 0x0Au: player_state_land(s); break;
        case 0x0Cu: player_state_dead(s); break;
        case 0x0Eu: player_state_hurt(s); break;
        case 0x10u: player_state_wall_kick(s); break;
        case 0x12u: player_state_wall_slide(s); break;
        case 0x14u: player_state_dash(s); break;
        case 0x16u: player_state_caught(s); break;
        case 0x18u: player_state_frozen(s); break;
        case 0x1Au: player_state_stage_clear(s); break;
        case 0x1Cu: player_state_hold(s); break;
        case 0x1Eu: player_state_wait(s); break;
        case 0x20u: player_state_dash_end(s); break;
        case 0x22u: player_state_warp_in(s); break;
        case 0x24u: player_state_ladder_grab(s); break;
        case 0x26u: player_state_ladder_top_exit(s); break;
        case 0x28u: player_state_ladder_top_enter(s); break;
        case 0x2Au: player_state_ladder(s); break;
        case 0x2Cu: player_state_ride_armor(s); break;
        case 0x2Eu: player_state_stun_fall(s); break;
        case 0x30u: player_state_pose_2(s); break;
        case 0x32u: player_state_scene_steps(s); break;
        case 0x34u: player_state_teleport_out(s); break;
        case 0x36u: player_state_knockdown(s); break;
        case 0x38u: player_state_victory_pose(s); break;
        case 0x3Au: player_state_scripted_walk(s); break;
        case 0x3Cu: player_state_stun_pose(s); break;
        case 0x3Eu: player_state_health_refill(s); break;
        case 0x40u: player_state_scripted_charge(s); break;
        case 0x42u: player_state_hadouken(s); break;
        case 0x44u: player_state_ending(s); break;
        case 0x46u: player_state_wait(s); break;
        default: break;
    }
}

void player_update(MmxState *s) {
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    uint16_t saved_dp = s->dp;

    s->m8 = true;
    s->x8 = true;
    s->dp = 0x0BA8u;

    object_floor_slope_index(s);
    mmx_dp_w8(s, 0x65u, (uint8_t)(s->a & 0xFFu));
    mmx_dp_w8(s, PLAYER_SOLID_FLAGS, (uint8_t)(mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) | mmx_dp_r8(s, PLAYER_CONTACT_FLAGS)));
    mmx_dp_w8(s, PLAYER_HIT_IMMUNE, (uint8_t)(mmx_wram_r8(s, 0x1F0Cu) | mmx_dp_r8(s, PLAYER_INVULNERABLE) | mmx_dp_r8(s, PLAYER_SHOT_INVULNERABLE)));
    player_water_surface_check(s);
    player_spawn_splash_bubbles(s);
    player_weapon_autofire(s);
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0x40u) {
        mmx_dp_w8(s, PLAYER_PAD + 1u, 0u);
    }
    mmx_dp_w8(s, PLAYER_PAD + 1u, (uint8_t)(mmx_dp_r8(s, PLAYER_PAD + 1u) | mmx_dp_r8(s, PLAYER_FORCED_PAD)));

    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_init(s); break;
        case 2u: player_main(s); break;
        default: break;
    }

    mmx_dp_w8(s, PLAYER_CONTACT_FLAGS, 0u);
    mmx_dp_w8(s, 0x66u, mmx_dp_r8(s, 0x65u));
    uint8_t cc = (uint8_t)(mmx_dp_r8(s, PLAYER_COPY_CHECK_COUNT) - 1u);
    if ((cc & 0x80u) != 0u) {
        cc = 0u;
    }
    mmx_dp_w8(s, PLAYER_COPY_CHECK_COUNT, cc);
    player_weapon_switch(s);
    player_spawn_breath_bubbles(s);
    object_queue_sprite_tiles(s);
    mmx_dp_w8(s, 0x7Eu, (uint8_t)(mmx_dp_r8(s, 0x7Eu) & 0xF7u));
    mmx_dp_w8(s, 0x19u, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, PLAYER_FACING)));

    s->dp = saved_dp;
    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}
