#include "mmx_routines.h"

void boomer_kuwanger_anim_start(MmxState *s) {
    uint8_t idx = (uint8_t)(s->a & 0xFFu);
    if (mmx_dp_r8(s, 0x35u) != 0u) {
        idx = (uint8_t)(idx + 0x07u);
    }
    uint8_t anim = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC597u + idx));
    s->a = (uint16_t)((s->a & 0xFF00u) | anim);
    object_anim_start(s);
}

static void boomer_kuwanger_teleport_x_offset(MmxState *s, uint16_t off) {
    mmx_dp_w16(s, 0x3Au, off);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t left = (uint16_t)(px - 0x0080u);
    uint16_t camx = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    if (left >= camx) {
        mmx_dp_w16(s, 0x3Au, (uint16_t)(px - off));
    } else {
        mmx_dp_w16(s, 0x3Au, (uint16_t)(px + off));
    }
}

void boomer_kuwanger_teleport_x_near(MmxState *s) {
    boomer_kuwanger_teleport_x_offset(s, 0x001Cu);
}

void boomer_kuwanger_teleport_x_mid(MmxState *s) {
    boomer_kuwanger_teleport_x_offset(s, 0x0030u);
}

void boomer_kuwanger_teleport_x_far(MmxState *s) {
    boomer_kuwanger_teleport_x_offset(s, 0x0050u);
}

void boomer_kuwanger_teleport_x_edge(MmxState *s) {
    uint16_t base = (mmx_dp_r16(s, OBJ_X_POS) >= mmx_wram_r16(s, WRAM_PLAYER_X_POS)) ? 0x0020u : 0x00E0u;
    mmx_dp_w16(s, 0x3Au, (uint16_t)(base + mmx_wram_r16(s, WRAM_OBJ_CAMERA_X)));
}

void boomer_kuwanger_pick_teleport_x(MmxState *s) {
    prng_next(s);
    switch (s->a & 0x03u) {
        case 0u: boomer_kuwanger_teleport_x_near(s); break;
        case 1u: boomer_kuwanger_teleport_x_mid(s); break;
        case 2u: boomer_kuwanger_teleport_x_far(s); break;
        case 3u: boomer_kuwanger_teleport_x_edge(s); break;
        default: break;
    }
}

void boomer_kuwanger_test_grab_range(MmxState *s) {
    if ((mmx_dp_r8(s, 0x35u) | mmx_dp_r8(s, 0x3Cu) | mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) | mmx_wram_r8(s, 0x1F0Cu)) != 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        s->z = true;
        return;
    }
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t limit = mmx_wram_r16(s, WRAM_SCRATCH);
    if (px < ox) {
        uint16_t dist = (uint16_t)(ox - px);
        if (dist >= limit || (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
            s->a = (uint16_t)(s->a & 0xFF00u);
            s->z = true;
            return;
        }
    } else {
        uint16_t dist = (uint16_t)(px - ox);
        if (dist >= limit || (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
            s->a = (uint16_t)(s->a & 0xFF00u);
            s->z = true;
            return;
        }
    }
    uint8_t on_ground = (uint8_t)(mmx_wram_r8(s, 0x0BD3u) & 0x04u);
    s->a = (uint16_t)((s->a & 0xFF00u) | on_ground);
    s->z = (on_ground == 0u);
}

void boomer_kuwanger_test_grab_range_28(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0028u);
    boomer_kuwanger_test_grab_range(s);
}

void boomer_kuwanger_try_start_grab(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0020u);
    boomer_kuwanger_test_grab_range(s);
    if (!s->z) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x36u, 0x00u);
    }
}

void boomer_kuwanger_check_thrown_ceiling(MmxState *s) {
    if ((mmx_dp_r8(s, 0x3Cu) & 0x80u) == 0u) {
        return;
    }
    if (mmx_wram_r8(s, 0x0BD3u) & 0x08u) {
        mmx_dp_w8(s, 0x3Cu, 0x00u);
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x04u);
        player_take_damage(s);
        if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
            mmx_dp_w8(s, 0x30u, 0x01u);
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x20u);
        camera_shake_y_start(s);
        return;
    }
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) - 0x0008u));
}

void boomer_kuwanger_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        boss_exit_if_beaten(s);
        if (!s->z) {
            object_delete_keep_record(s);
            return;
        }
        player_set_sub_state_1e(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x2Eu);
            apu_play_song_long(s);
        }
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    enemy_init_common(s);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x38u, 0x00u);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
    mmx_dp_w8(s, 0x32u, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x00u);
}

void boomer_kuwanger_intro_setup(MmxState *s) {
    uint16_t x = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0010u);
    mmx_dp_w16(s, OBJ_X_POS, x);
    mmx_dp_w16(s, 0x36u, x);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x1000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xF000u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC58Du);
    mmx_dp_w8(s, 0x34u, 0x07u);
    mmx_dp_w8(s, 0x35u, 0x07u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u));
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    s->a = 0xC518u;
    object_anim_start(s);
}

void boomer_kuwanger_intro_dash_x_1(MmxState *s) {
    object_apply_speed_x(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    if (rem != 0u) {
        mmx_dp_w8(s, 0x34u, rem);
        mmx_dp_w8(s, 0x35u, rem);
        uint16_t nx = (uint16_t)(mmx_dp_r16(s, 0x36u) + 0x0010u);
        mmx_dp_w16(s, OBJ_X_POS, nx);
        mmx_dp_w16(s, 0x36u, nx);
        return;
    }
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0010u));
    mmx_dp_w16(s, 0x36u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_dp_w8(s, 0x34u, 0x09u);
    mmx_dp_w8(s, 0x35u, 0x09u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x40u)));
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
}

void boomer_kuwanger_intro_dash_y(MmxState *s) {
    object_apply_speed_y(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    if (rem != 0u) {
        mmx_dp_w8(s, 0x34u, rem);
        mmx_dp_w8(s, 0x35u, rem);
        uint16_t ny = (uint16_t)(mmx_dp_r16(s, 0x36u) + 0x0010u);
        mmx_dp_w16(s, 0x36u, ny);
        mmx_dp_w16(s, OBJ_Y_POS, ny);
        return;
    }
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0010u));
    mmx_dp_w16(s, 0x36u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w8(s, 0x34u, 0x07u);
    mmx_dp_w8(s, 0x35u, 0x07u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
}

void boomer_kuwanger_intro_dash_x_2(MmxState *s) {
    object_apply_speed_x(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    if (rem != 0u) {
        mmx_dp_w8(s, 0x34u, rem);
        mmx_dp_w8(s, 0x35u, rem);
        uint16_t nx = (uint16_t)(mmx_dp_r16(s, 0x36u) + 0x0010u);
        mmx_dp_w16(s, 0x36u, nx);
        mmx_dp_w16(s, OBJ_X_POS, nx);
        return;
    }
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0010u));
    mmx_wram_w16(s, 0x1F0Eu, s->dp);
    mmx_dp_w8(s, 0x27u, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
}

void boomer_kuwanger_intro_pose(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        return;
    }
    if (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 1u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
        apu_queue_sound_long(s);
        uint8_t hp = (uint8_t)((mmx_dp_r8(s, 0x27u) & 0x7Fu) + 1u);
        mmx_dp_w8(s, 0x27u, hp);
        if (hp >= 0x20u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
            mmx_dp_w8(s, 0x34u, 0x1Eu);
        }
    }
    mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) | 0x80u));
}

void boomer_kuwanger_intro_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        player_clear_sub_state(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x35u, 0x00u);
        mmx_dp_w8(s, 0x37u, 0x00u);
        mmx_dp_w8(s, 0x36u, 0x00u);
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Eu);
            apu_play_song_long(s);
        }
    }
}

void boomer_kuwanger_state_intro(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: boomer_kuwanger_intro_setup(s); break;
        case 0x02u: boomer_kuwanger_intro_dash_x_1(s); break;
        case 0x04u: boomer_kuwanger_intro_dash_y(s); break;
        case 0x06u: boomer_kuwanger_intro_dash_x_2(s); break;
        case 0x08u: boomer_kuwanger_intro_pose(s); break;
        case 0x0Au: boomer_kuwanger_intro_wait(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void boomer_kuwanger_dash_init(MmxState *s) {
    object_face_player(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x53u);
    apu_queue_sound_at_object_long(s);
    mmx_dp_w8(s, 0x31u, 0x00u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    boomer_kuwanger_anim_start(s);
    mmx_dp_w16(s, OBJ_X_SPEED, (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x0400u : 0xFC00u);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t dist = (px >= ox) ? (uint16_t)(px - ox) : (uint16_t)(ox - px);
    mmx_dp_w8(s, 0x34u, (uint8_t)(((dist >> 2) + 1u) & 0xFFu));
    prng_next(s);
    uint8_t r = (uint8_t)(s->a & 0x0Fu);
    if (dist < 0x0080u) {
        if (r >= 0x06u) {
            mmx_dp_w8(s, 0x34u, 0x08u);
        }
    } else {
        if (r < 0x06u) {
            mmx_dp_w8(s, 0x34u, 0x08u);
        }
    }
}

void boomer_kuwanger_dash_windup(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x34u);
            mmx_dp_w8(s, 0x36u, (uint8_t)(mmx_dp_r8(s, 0x36u) + 1u));
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
        }
    }
    boomer_kuwanger_try_start_grab(s);
}

void boomer_kuwanger_dash_move(MmxState *s) {
    mmx_dp_w8(s, 0x31u, (uint8_t)(mmx_dp_r8(s, 0x31u) + 1u));
    object_apply_speed_x(s);
    object_collide_terrain(s);
    bool stop = (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u;
    if (!stop) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
        mmx_dp_w8(s, 0x34u, t);
        stop = (t == 0u);
    }
    if (stop) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x34u, 0x14u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        boomer_kuwanger_anim_start(s);
        mmx_dp_w8(s, 0x36u, 0x00u);
    }
    boomer_kuwanger_try_start_grab(s);
}

void boomer_kuwanger_dash_recover(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        if (mmx_dp_r8(s, 0x35u) == 0u) {
            prng_next(s);
            uint8_t idx = (uint8_t)(s->a & 0x0Fu);
            uint16_t tbl = (mmx_dp_r8(s, 0x31u) < 0x09u) ? 0xC5A3u : 0xC5B3u;
            mmx_dp_w8(s, OBJ_SUB_STATE, mmx_rom_r8(s, 0x06u, (uint16_t)(tbl + idx)));
        }
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    boomer_kuwanger_try_start_grab(s);
}

void boomer_kuwanger_sub_dash_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: boomer_kuwanger_dash_init(s); break;
        case 0x02u: boomer_kuwanger_dash_windup(s); break;
        case 0x04u: boomer_kuwanger_dash_move(s); break;
        case 0x06u: boomer_kuwanger_dash_recover(s); break;
        default: break;
    }
}

void boomer_kuwanger_throw_init(MmxState *s) {
    object_face_player(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
    boomer_kuwanger_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
}

void boomer_kuwanger_throw_release(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    uint8_t f = mmx_dp_r8(s, OBJ_FRAME);
    if ((f & 0x80u) == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(f & 0x7Fu));
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) != 0u) {
        enemy_shot_table_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            mmx_dp_w8(s, 0x35u, (uint8_t)(mmx_dp_r8(s, 0x35u) + 1u));
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x1Bu);
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0018u));
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
        }
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        boomer_kuwanger_anim_start(s);
        mmx_dp_w8(s, 0x34u, 0x08u);
    }
}

void boomer_kuwanger_throw_wait(MmxState *s) {
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void boomer_kuwanger_sub_throw_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: boomer_kuwanger_throw_init(s); break;
        case 0x02u: boomer_kuwanger_throw_release(s); break;
        case 0x04u: boomer_kuwanger_throw_wait(s); break;
        default: break;
    }
}

void boomer_kuwanger_teleport_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    boomer_kuwanger_pick_teleport_x(s);
    uint16_t vx = (mmx_dp_r16(s, 0x3Au) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0800u : 0xF800u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    s->a = (uint16_t)((vx & 0xFF00u) | 0x02u);
    boomer_kuwanger_anim_start(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x50u);
    apu_queue_sound_at_object_long(s);
}

void boomer_kuwanger_teleport_vanish(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        if (mmx_dp_r8(s, 0x39u) == 0u) {
            mmx_dp_w8(s, 0x03u, 0x04u);
            mmx_dp_w8(s, 0x39u, 0x02u);
        }
        return;
    }
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x39u, 0x14u);
        mmx_dp_w8(s, 0x38u, 0x01u);
    }
}

void boomer_kuwanger_teleport_move(MmxState *s) {
    mmx_dp_w8(s, 0x39u, 0x02u);
    object_apply_speed_x(s);
    object_collide_terrain(s);
    bool arrived = (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u;
    if (!arrived) {
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint16_t tx = mmx_dp_r16(s, 0x3Au);
        uint16_t dist = (ox >= tx) ? (uint16_t)(ox - tx) : (uint16_t)(tx - ox);
        if (dist < 0x0005u) {
            mmx_dp_w16(s, OBJ_X_POS, tx);
            arrived = true;
        }
    }
    if (arrived) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x50u);
        apu_queue_sound_at_object_long(s);
        mmx_dp_w8(s, 0x39u, 0x14u);
    }
}

void boomer_kuwanger_teleport_appear(MmxState *s) {
    object_face_player(s);
    if (mmx_dp_r8(s, 0x39u) == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, 0x34u, 0x08u);
        mmx_dp_w8(s, 0x38u, 0x00u);
    }
}

void boomer_kuwanger_teleport_recover(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        uint8_t rep = mmx_dp_r8(s, 0x32u);
        if (rep != 0u) {
            mmx_dp_w8(s, 0x32u, (uint8_t)(rep - 1u));
            mmx_dp_w8(s, 0x03u, 0x00u);
            return;
        }
        prng_next(s);
        uint8_t idx = (uint8_t)(s->a & 0x0Fu);
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint16_t dist = (px >= ox) ? (uint16_t)(px - ox) : (uint16_t)(ox - px);
        uint16_t tbl = (dist >= 0x0080u) ? 0xC5C3u : 0xC5D3u;
        mmx_dp_w8(s, OBJ_SUB_STATE, mmx_rom_r8(s, 0x06u, (uint16_t)(tbl + idx)));
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    boomer_kuwanger_try_start_grab(s);
}

void boomer_kuwanger_sub_teleport_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: boomer_kuwanger_teleport_init(s); break;
        case 0x02u: boomer_kuwanger_teleport_vanish(s); break;
        case 0x04u: boomer_kuwanger_teleport_move(s); break;
        case 0x06u: boomer_kuwanger_teleport_appear(s); break;
        case 0x08u: boomer_kuwanger_teleport_recover(s); break;
        default: break;
    }
}

void boomer_kuwanger_grab_init(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
    boomer_kuwanger_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
    object_face_player(s);
}

void boomer_kuwanger_grab_check(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
        return;
    }
    boomer_kuwanger_test_grab_range_28(s);
    if (s->z) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x04u);
    player_set_sub_state_16(s);
    mmx_dp_w8(s, 0x3Cu, 0x01u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x52u);
    apu_queue_sound_long(s);
    mmx_dp_w8(s, 0x34u, 0x14u);
    uint16_t dx = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x0020u : 0xFFE0u;
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
}

void boomer_kuwanger_grab_lift(MmxState *s) {
    uint16_t dx = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x0020u : 0xFFE0u;
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    uint8_t t = mmx_dp_r8(s, 0x34u);
    if (t != 0u) {
        mmx_dp_w8(s, 0x34u, (uint8_t)(t - 1u));
        return;
    }
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x3Cu, 0x80u);
    }
}

void boomer_kuwanger_grab_throw(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x34u, 0x1Eu);
    }
}

void boomer_kuwanger_grab_recover(MmxState *s) {
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void boomer_kuwanger_sub_grab_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: boomer_kuwanger_grab_init(s); break;
        case 0x02u: boomer_kuwanger_grab_check(s); break;
        case 0x04u: boomer_kuwanger_grab_lift(s); break;
        case 0x06u: boomer_kuwanger_grab_throw(s); break;
        case 0x08u: boomer_kuwanger_grab_recover(s); break;
        default: break;
    }
}

void boomer_kuwanger_hurt_reset(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
    boomer_kuwanger_anim_start(s);
}

void boomer_kuwanger_hurt_to_throw(MmxState *s) {
    if (mmx_dp_r8(s, 0x35u) != 0u || mmx_dp_r8(s, 0x03u) == 0x04u) {
        boomer_kuwanger_hurt_reset(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void boomer_kuwanger_hurt_to_teleport(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) >= 0x04u) {
        boomer_kuwanger_hurt_reset(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void boomer_kuwanger_hurt_check_grab(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    boomer_kuwanger_try_start_grab(s);
}

void boomer_kuwanger_sub_hurt_recoil(MmxState *s) {
    object_anim_advance(s);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
        ox = (uint16_t)(ox - 2u);
    } else {
        ox = (uint16_t)(ox + 2u);
    }
    mmx_dp_w16(s, OBJ_X_POS, ox);
    object_collide_terrain(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    if (mmx_dp_r8(s, 0x35u) == 0u) {
        if (mmx_dp_r8(s, 0x32u) != 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            return;
        }
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) < 0x11u) {
            prng_next(s);
            if ((s->a & 0x0Fu) < 0x06u) {
                prng_next(s);
                mmx_dp_w8(s, 0x32u, (uint8_t)((s->a & 0x07u) + 0x06u));
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
                mmx_dp_w8(s, 0x03u, 0x00u);
                return;
            }
        }
    }
    switch (mmx_dp_r8(s, 0x3Eu)) {
        case 0x00u: boomer_kuwanger_hurt_reset(s); break;
        case 0x02u: boomer_kuwanger_hurt_to_throw(s); break;
        case 0x04u: boomer_kuwanger_hurt_to_teleport(s); break;
        case 0x06u: boomer_kuwanger_hurt_check_grab(s); break;
        case 0x08u: boomer_kuwanger_hurt_reset(s); break;
        default: break;
    }
}

void boomer_kuwanger_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x33u)));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: boomer_kuwanger_sub_dash_dispatch(s); break;
        case 0x02u: boomer_kuwanger_sub_throw_dispatch(s); break;
        case 0x04u: boomer_kuwanger_sub_teleport_dispatch(s); break;
        case 0x06u: boomer_kuwanger_sub_grab_dispatch(s); break;
        case 0x08u: boomer_kuwanger_sub_hurt_recoil(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, 0x37u) != 0u) {
        mmx_dp_w8(s, 0x37u, 0x00u);
        mmx_dp_w8(s, 0x35u, 0x00u);
        uint8_t saved_t = mmx_dp_r8(s, OBJ_ANIM_TIMER);
        s->a = (uint16_t)((s->a & 0xFF00u) | (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu));
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_ANIM_TIMER, saved_t);
    }
    mmx_dp_w8(s, 0x28u, (mmx_dp_r8(s, 0x3Du) == 0u) ? 0x0Du : 0x05u);
    if (mmx_wram_r8(s, WRAM_PLAYER_WEAPON) == 0x02u || mmx_dp_r8(s, 0x38u) == 0u) {
        enemy_test_player_shots(s);
        if (!s->z && mmx_dp_r8(s, 0x3Du) == 0u) {
            mmx_dp_w8(s, 0x3Du, 0x3Cu);
            mmx_dp_w8(s, 0x3Eu, mmx_dp_r8(s, OBJ_SUB_STATE));
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x40u)) | mmx_wram_r8(s, 0x1F1Bu)));
            mmx_dp_w8(s, 0x34u, 0x10u);
            mmx_dp_w8(s, 0x38u, 0x00u);
            mmx_dp_w8(s, 0x36u, 0x00u);
            uint8_t c3c = mmx_dp_r8(s, 0x3Cu);
            if (c3c != 0u && (c3c & 0x80u) == 0u) {
                player_set_sub_state_8(s);
            }
            uint8_t anim = 0x03u;
            uint8_t hw = mmx_wram_r8(s, 0x1F1Du);
            if (hw == 0x07u || hw == 0x10u) {
                mmx_dp_w8(s, 0x34u, 0x18u);
                anim = 0x04u;
            }
            s->a = (uint16_t)((s->a & 0xFF00u) | anim);
            boomer_kuwanger_anim_start(s);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x13u);
            apu_queue_sound_at_object_long(s);
        }
    }
    uint8_t inv = mmx_dp_r8(s, 0x3Du);
    if (inv != 0u) {
        inv = (uint8_t)(inv - 1u);
        mmx_dp_w8(s, 0x3Du, inv);
        if ((inv & 0x03u) == 0u) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x0Eu)));
        }
    }
    if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_wram_w8(s, 0x1F0Cu, 0x01u);
        mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        boomer_kuwanger_anim_start(s);
        object_update_visibility(s);
        return;
    }
    if (mmx_dp_r8(s, 0x38u) == 0u && mmx_dp_r8(s, 0x39u) == 0u) {
        enemy_contact_damage(s);
        if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
            mmx_dp_w8(s, 0x30u, 0x01u);
        }
    }
    boomer_kuwanger_check_thrown_ceiling(s);
    uint8_t fl = mmx_dp_r8(s, 0x39u);
    if (fl != 0u) {
        fl = (uint8_t)(fl - 1u);
        mmx_dp_w8(s, 0x39u, fl);
        if (fl & 1u) {
            return;
        }
    }
    object_update_visibility(s);
}

void boomer_kuwanger_state_defeat(MmxState *s) {
    boss_defeat_step(s);
    if (s->n) {
        if (mmx_wram_r8(s, WRAM_LEVEL_ID) >= 0x09u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Au);
            apu_play_song_long(s);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0xF5u);
            s->y = 0x03u;
            apu_queue_command_long(s);
        }
        object_delete_keep_record(s);
        return;
    }
    if (mmx_wram_r8(s, WRAM_OBJ_HOLD_ENEMIES) == 0u) {
        object_anim_advance(s);
    }
    if (mmx_dp_r8(s, 0x03u) < 0x14u) {
        object_update_visibility(s);
    }
}

void boss_boomer_kuwanger(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: boomer_kuwanger_state_init(s); break;
        case 0x02u: boomer_kuwanger_state_intro(s); break;
        case 0x04u: boomer_kuwanger_state_active(s); break;
        case 0x06u: boomer_kuwanger_state_defeat(s); break;
        default: break;
    }
}
