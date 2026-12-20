#include "mmx_routines.h"

static void spark_mandrill_pick_next(MmxState *s) {
    uint8_t idx = (uint8_t)((mmx_dp_r8(s, OBJ_SUB_STATE) << 1) + 0x03u);
    uint8_t y = 0x03u;
    prng_next(s);
    uint8_t r = (uint8_t)(s->a & 0x1Fu);
    while (y != 0u) {
        uint8_t w = mmx_rom_r8(s, 0x06u, (uint16_t)(0xCFDBu + idx));
        if (r < w) {
            break;
        }
        r = (uint8_t)(r - w);
        idx = (uint8_t)(idx - 1u);
        y = (uint8_t)(y - 1u);
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(y << 1));
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void spark_mandrill_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        boss_exit_if_beaten(s);
        if (!s->z) {
            object_delete_keep_record(s);
            return;
        }
        player_set_sub_state_1e(s);
        mmx_wram_w8(s, 0x00CBu, 0x00u);
        mmx_wram_w8(s, 0x00CCu, 0x00u);
        mmx_wram_w8(s, 0x00CDu, 0x00u);
        mmx_wram_w8(s, 0x00C9u, 0x00u);
        mmx_wram_w8(s, 0x00CAu, 0xAFu);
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
        uint8_t c = (uint8_t)(mmx_wram_r8(s, 0x00CBu) + 1u);
        if (c < 0x20u) {
            mmx_wram_w8(s, 0x00CBu, c);
            mmx_wram_w8(s, 0x00CCu, c);
            mmx_wram_w8(s, 0x00CDu, c);
        }
        return;
    }
    enemy_init_common(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCFB8u);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    s->a = 0xCF06u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
}

void spark_mandrill_intro_flash_on(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_wram_w8(s, 0x00CAu, 0x9Fu);
    }
    object_update_visibility(s);
}

void spark_mandrill_intro_flash_off(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_wram_w8(s, 0x00CAu, 0x00u);
        mmx_wram_w8(s, 0x00CBu, 0x00u);
        mmx_wram_w8(s, 0x00CCu, 0x00u);
        mmx_wram_w8(s, 0x00CDu, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        object_update_visibility(s);
        return;
    }
    uint8_t c = (uint8_t)(mmx_wram_r8(s, 0x00CBu) - 1u);
    if ((c & 0x80u) == 0u) {
        mmx_wram_w8(s, 0x00CBu, c);
        mmx_wram_w8(s, 0x00CCu, c);
        mmx_wram_w8(s, 0x00CDu, c);
    }
    object_update_visibility(s);
}

void spark_mandrill_intro_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Du);
        apu_queue_sound_at_object_long(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Eu);
        camera_shake_y_start(s);
    }
    object_update_visibility(s);
}

void spark_mandrill_intro_land(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_anim_start(s);
        mmx_wram_w16(s, 0x1F0Eu, s->dp);
        mmx_dp_w8(s, 0x27u, 0x00u);
    }
    object_update_visibility(s);
}

void spark_mandrill_intro_pose(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    }
    object_update_visibility(s);
}

void spark_mandrill_intro_fill_bar(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 1u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
        apu_queue_sound_long(s);
        uint8_t hp = (uint8_t)((mmx_dp_r8(s, 0x27u) & 0x7Fu) + 1u);
        mmx_dp_w8(s, 0x27u, hp);
        if (hp >= 0x20u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
            mmx_dp_w8(s, 0x34u, 0x1Eu);
        }
    }
    mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) | 0x80u));
    object_update_visibility(s);
}

void spark_mandrill_intro_start_fight(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        player_clear_sub_state(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        prng_next(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)((s->a & 0x03u) << 1));
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x26u, 0x06u);
        mmx_dp_w8(s, 0x35u, 0x00u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        mmx_dp_w8(s, 0x36u, 0x00u);
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Eu);
            apu_play_song_long(s);
        }
    }
    object_update_visibility(s);
}

void spark_mandrill_state_intro_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: spark_mandrill_intro_flash_on(s); break;
        case 0x02u: spark_mandrill_intro_flash_off(s); break;
        case 0x04u: spark_mandrill_intro_fall(s); break;
        case 0x06u: spark_mandrill_intro_land(s); break;
        case 0x08u: spark_mandrill_intro_pose(s); break;
        case 0x0Au: spark_mandrill_intro_fill_bar(s); break;
        case 0x0Cu: spark_mandrill_intro_start_fight(s); break;
        default: break;
    }
}

void spark_mandrill_spark_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
    object_anim_start(s);
    object_face_player(s);
    mmx_dp_w8(s, OBJ_PROBE_Y, (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x16u : 0xEAu);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
    }
}

void spark_mandrill_spark_fire(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x04u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x06u));
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
    camera_shake_y_start(s);
    uint16_t dx = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x001Au : 0xFFE6u;
    uint16_t sx = (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS));
    uint16_t sy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0018u);
    mmx_wram_w16(s, WRAM_SCRATCH, sx);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, sy);
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x28u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x00u);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), sx);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), sy);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
    s->a = (uint16_t)((s->dp & 0xFF00u) | 0x44u);
    apu_queue_sound_at_object_long(s);
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    slot = s->x;
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x28u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x28u);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), sx);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), sy);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
}

void spark_mandrill_spark_recover(MmxState *s) {
    object_anim_advance(s);
    uint8_t fl = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (fl == 0u) {
        return;
    }
    if (fl & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x34u, 0x20u);
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x06u));
}

void spark_mandrill_spark_end(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        spark_mandrill_pick_next(s);
    }
}

void spark_mandrill_sub_spark_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: spark_mandrill_spark_init(s); break;
        case 0x02u: spark_mandrill_spark_fire(s); break;
        case 0x04u: spark_mandrill_spark_recover(s); break;
        case 0x06u: spark_mandrill_spark_end(s); break;
        default: break;
    }
}

void spark_mandrill_climb_init(MmxState *s) {
    object_face_player(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x06C3u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
}

void spark_mandrill_climb_jump(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        return;
    }
    object_apply_accel_down(s);
    if (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
        camera_shake_y_start(s);
    }
}

void spark_mandrill_climb_grab(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x06u);
    }
}

void spark_mandrill_climb_move(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        uint16_t dx = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x001Cu : 0xFFE4u;
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    }
    object_anim_advance(s);
    uint8_t af = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu);
    mmx_wram_w8(s, WRAM_SCRATCH, af);
    uint8_t af5 = (uint8_t)((uint8_t)(af << 2) + af);
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(0xCFBDu + af5));
    if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
        mmx_dp_w16(s, OBJ_PREV_X, (uint16_t)(mmx_dp_r16(s, OBJ_PREV_X) - 1u));
    } else {
        mmx_dp_w16(s, OBJ_PREV_X, (uint16_t)(mmx_dp_r16(s, OBJ_PREV_X) + 1u));
    }
    object_collide_terrain(s);
    bool drop = (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u;
    if (!drop) {
        uint8_t c_bit = (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x40u : 0x00u;
        drop = (((c_bit ^ mmx_dp_r8(s, OBJ_ATTR)) & 0x40u) != 0u);
    }
    if (drop) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    }
}

void spark_mandrill_climb_drop(MmxState *s) {
    object_apply_accel_down(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCFB8u);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        s->a = 0xCF05u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x0Au);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Du);
        apu_queue_sound_at_object_long(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Eu);
        camera_shake_y_start(s);
    }
}

void spark_mandrill_climb_land(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x34u, 0x20u);
    }
}

void spark_mandrill_climb_end(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        spark_mandrill_pick_next(s);
    }
}

void spark_mandrill_sub_climb_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: spark_mandrill_climb_init(s); break;
        case 0x02u: spark_mandrill_climb_jump(s); break;
        case 0x04u: spark_mandrill_climb_grab(s); break;
        case 0x06u: spark_mandrill_climb_move(s); break;
        case 0x08u: spark_mandrill_climb_drop(s); break;
        case 0x0Au: spark_mandrill_climb_land(s); break;
        case 0x0Cu: spark_mandrill_climb_end(s); break;
        default: break;
    }
}

void spark_mandrill_punch_init(MmxState *s) {
    object_face_player(s);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    bool right = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u;
    mmx_dp_w8(s, OBJ_PROBE_X, right ? 0x22u : 0xDEu);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x10u);
        object_anim_start(s);
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_X, right ? 0x32u : 0xCEu);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x10u);
        object_anim_start(s);
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_X, right ? 0x38u : 0xC8u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x10u);
        object_anim_start(s);
        return;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_X_SPEED, right ? 0x0400u : 0xFC00u);
    mmx_dp_w8(s, 0x03u, 0x02u);
}

void spark_mandrill_punch_dash(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_apply_speed_x(s);
        mmx_dp_w16(s, OBJ_HITBOX, 0xCFD1u);
        object_collide_terrain(s);
        if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) {
            s->a = 0xCF0Bu;
            object_anim_start(s);
            mmx_dp_w8(s, 0x03u, 0x06u);
            mmx_dp_w8(s, 0x34u, 0x1Eu);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Eu);
            camera_shake_x_start(s);
        }
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xCFD6u);
    enemy_contact_damage(s);
}

void spark_mandrill_punch_impact(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x34u, 0x1Eu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Eu);
        camera_shake_x_start(s);
    }
}

void spark_mandrill_punch_recover(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, 0xCFD6u);
    enemy_contact_damage(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x34u, 0x20u);
        return;
    }
    if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) == 0u &&
        (mmx_wram_r8(s, 0x0C06u) & 0x03u) != 0u &&
        (mmx_wram_r8(s, 0x0C2Fu) & 0x80u) == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x20u);
        player_set_sub_state_36(s);
    }
}

void spark_mandrill_punch_end(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        spark_mandrill_pick_next(s);
    }
}

void spark_mandrill_sub_punch_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: spark_mandrill_punch_init(s); break;
        case 0x02u: spark_mandrill_punch_dash(s); break;
        case 0x04u: spark_mandrill_punch_impact(s); break;
        case 0x06u: spark_mandrill_punch_recover(s); break;
        case 0x08u: spark_mandrill_punch_end(s); break;
        default: break;
    }
}

void spark_mandrill_leap_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
    object_anim_start(s);
    object_face_player(s);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)((mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS)) << 2));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x070Du);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
}

void spark_mandrill_leap_windup(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void spark_mandrill_leap_air(MmxState *s) {
    object_apply_accel_down(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCFB8u);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        s->a = 0xCF05u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Du);
        apu_queue_sound_at_object_long(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Eu);
        camera_shake_y_start(s);
    }
}

void spark_mandrill_leap_land(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x34u, 0x20u);
    }
}

void spark_mandrill_leap_end(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        spark_mandrill_pick_next(s);
    }
}

void spark_mandrill_sub_leap_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: spark_mandrill_leap_init(s); break;
        case 0x02u: spark_mandrill_leap_windup(s); break;
        case 0x04u: spark_mandrill_leap_air(s); break;
        case 0x06u: spark_mandrill_leap_land(s); break;
        case 0x08u: spark_mandrill_leap_end(s); break;
        default: break;
    }
}

void spark_mandrill_sub_pick_attack(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        uint16_t vx = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0xFC00u : 0x0400u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x20u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
        mmx_dp_w8(s, 0x34u, 0x20u);
        s->a = (uint16_t)((vx & 0xFF00u) | 0x01u);
        object_anim_start(s);
    }
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
        object_apply_accel_down_right(s);
    } else {
        object_apply_accel_down_left(s);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xCFB8u);
    object_collide_terrain(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        spark_mandrill_pick_next(s);
    }
}

void spark_mandrill_frozen_init(MmxState *s) {
    mmx_dp_w8(s, 0x36u, 0x01u);
    mmx_dp_w8(s, 0x34u, 0x3Cu);
    if (mmx_dp_r8(s, 0x2Fu) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x12u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x02u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x04u);
}

void spark_mandrill_frozen_fall(MmxState *s) {
    object_apply_accel_down(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCFB8u);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        s->a = 0xCF4Du;
        apu_queue_sound_at_object_long(s);
        s->a = 0xCF1Eu;
        camera_shake_y_start(s);
    }
    uint8_t t = mmx_dp_r8(s, 0x34u);
    if (t != 0u) {
        mmx_dp_w8(s, 0x34u, (uint8_t)(t - 1u));
    }
}

void spark_mandrill_frozen_hold(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, 0x34u);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x12u);
        object_anim_start(s);
        return;
    }
    mmx_dp_w8(s, 0x34u, (uint8_t)(t - 1u));
}

void spark_mandrill_frozen_shatter(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x08u);
    mmx_dp_w8(s, 0x34u, 0x1Eu);
    for (int y = 0x0F; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x06u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), (uint8_t)y);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Cu);
    apu_queue_sound_at_object_long(s);
}

void spark_mandrill_frozen_end(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x08u));
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x36u, 0x00u);
        spark_mandrill_pick_next(s);
    }
}

void spark_mandrill_sub_frozen_dispatch(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x0Au));
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: spark_mandrill_frozen_init(s); break;
        case 0x02u: spark_mandrill_frozen_fall(s); break;
        case 0x04u: spark_mandrill_frozen_hold(s); break;
        case 0x06u: spark_mandrill_frozen_shatter(s); break;
        case 0x08u: spark_mandrill_frozen_end(s); break;
        default: break;
    }
}

void spark_mandrill_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x0Eu)) | mmx_dp_r8(s, 0x33u)));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: spark_mandrill_sub_spark_dispatch(s); break;
        case 0x02u: spark_mandrill_sub_climb_dispatch(s); break;
        case 0x04u: spark_mandrill_sub_punch_dispatch(s); break;
        case 0x06u: spark_mandrill_sub_leap_dispatch(s); break;
        case 0x08u: spark_mandrill_sub_pick_attack(s); break;
        case 0x0Au: spark_mandrill_sub_frozen_dispatch(s); break;
        default: break;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        mmx_dp_w8(s, 0x28u, (mmx_dp_r8(s, 0x35u) == 0u) ? 0x0Au : 0x05u);
        uint8_t v = mmx_rom_r8(s, 0x06u, (uint16_t)(0xCF75u + (mmx_dp_r8(s, OBJ_FRAME) & 0x7Fu)));
        mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)((uint8_t)(v << 2) + 0xCF94u + ((v & 0x40u) ? 1u : 0u)));
        enemy_test_player_shots(s);
        if (!s->z) {
            if (s->n) {
                mmx_dp_w8(s, OBJ_STATE, 0x06u);
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                mmx_dp_w8(s, 0x03u, 0x00u);
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x11u);
                object_anim_start(s);
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x13u);
                apu_queue_sound_at_object_long(s);
                mmx_dp_w8(s, OBJ_ATTR, 0x29u);
                object_face_player(s);
                object_update_visibility(s);
                return;
            }
            mmx_dp_w8(s, 0x35u, 0x3Cu);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x13u);
            apu_queue_sound_at_object_long(s);
            uint8_t hw = mmx_wram_r8(s, 0x1F1Du);
            if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0x04u && mmx_dp_r8(s, 0x03u) == 0x02u &&
                (hw == 0x01u || hw == 0x02u || hw == 0x03u)) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
                mmx_dp_w8(s, 0x03u, 0x00u);
            } else if ((hw == 0x0Eu || hw == 0x17u) && mmx_dp_r8(s, OBJ_SUB_STATE) != 0x0Au) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
                mmx_dp_w8(s, 0x03u, 0x00u);
            }
        }
    }
    uint8_t inv = mmx_dp_r8(s, 0x35u);
    if (inv != 0u) {
        inv = (uint8_t)(inv - 1u);
        mmx_dp_w8(s, 0x35u, inv);
        if ((inv & 0x03u) == 0u && mmx_dp_r8(s, 0x36u) == 0u) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x0Eu)));
        }
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void spark_mandrill_state_defeat(MmxState *s) {
    boss_defeat_step(s);
    if (s->n) {
        if (mmx_wram_r8(s, WRAM_LEVEL_ID) >= 0x09u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Cu);
            apu_play_song_long(s);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0xF5u);
            s->y = 0x03u;
            apu_queue_command_long(s);
        }
        object_delete_keep_record(s);
        return;
    }
    object_anim_advance(s);
    if (mmx_dp_r8(s, 0x03u) < 0x14u) {
        object_update_visibility(s);
    }
}

void boss_spark_mandrill(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: spark_mandrill_state_init(s); break;
        case 0x02u: spark_mandrill_state_intro_dispatch(s); break;
        case 0x04u: spark_mandrill_state_active(s); break;
        case 0x06u: spark_mandrill_state_defeat(s); break;
        default: break;
    }
}
