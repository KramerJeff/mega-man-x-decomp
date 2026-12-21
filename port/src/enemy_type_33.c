#include "mmx_routines.h"

void enemy_type_33(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_33_state_init(s); break;
    case 0x02u: enemy_33_state_active(s); break;
    case 0x04u: enemy_33_finish_delete_1(s); break;
    case 0x06u: enemy_33_finish_delete_2(s); break;
    default: break;
    }
    object_queue_sprite_tiles(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, 0x33u)));
}

void enemy_33_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x10u, 0x51u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x33u, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x7Fu);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, OBJ_FRAME, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD01Au);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA96Eu);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) == 0x09u) {
        if (mmx_wram_r8(s, 0x00D3u) != 0x0Au) {
            if ((mmx_wram_r8(s, 0x1F7Cu) & 0x80u) != 0u) {
                mmx_dp_w8(s, OBJ_STATE, 0x04u);
                return;
            }
            mmx_wram_w8(s, 0x1F7Cu, (uint8_t)(mmx_wram_r8(s, 0x1F7Cu) | 0x80u));
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
    }
}

void enemy_33_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_33_rescue_land_sfx(s); break;
    case 0x02u: enemy_33_sub_walk_dispatch(s); break;
    case 0x04u: enemy_33_walk_anim(s); break;
    case 0x06u: enemy_33_sub_talk_dispatch(s); break;
    case 0x08u: enemy_33_sub_leave_dispatch(s); break;
    case 0x0Au: enemy_33_sub_finish_dispatch(s); break;
    case 0x0Cu: enemy_33_sub_rescue_dispatch(s); break;
    case 0x0Eu: enemy_33_sub_intro_dispatch(s); break;
    default: break;
    }
    object_update_visibility(s);
    object_collide_terrain(s);
}

void enemy_33_sub_intro_dispatch(MmxState *s) {
    if (mmx_wram_r8(s, 0x0BAAu) == 0u && mmx_wram_r8(s, WRAM_PLAYER_STEP) == 0u) {
        player_set_sub_state_1e(s);
    }
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_33_intro_anim_1(s); break;
    case 0x02u: enemy_33_intro_setup_text(s); break;
    case 0x04u: enemy_33_intro_anim_2(s); break;
    case 0x06u: enemy_33_intro_check_exit(s); break;
    case 0x08u: enemy_33_intro_release_player(s); break;
    case 0x0Au: enemy_33_intro_sfx_step(s); break;
    case 0x0Cu: enemy_33_intro_ascend(s); break;
    default: break;
    }
}

void enemy_33_intro_anim_1(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x34u, 0x3Cu);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
    object_anim_start(s);
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x3Cu);
        mmx_wram_w8(s, slot + 0x0Bu, 0x03u);
    }
}

void enemy_33_intro_setup_text(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x04u);
    mmx_dp_w8(s, 0x3Bu, mmx_wram_r8(s, 0x1F3Du));
    mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
    mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
    mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
    uint8_t id = 0x17u;
    if (mmx_wram_r8(s, 0x00D3u) == 0x0Au) {
        id++;
    }
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, id);
    obj_1928_type_2a_spawn_long(s);
}

void enemy_33_intro_anim_2(MmxState *s) {
    uint8_t f = mmx_wram_r8(s, 0x1F3Cu);
    if (f != 0u) {
        if (f == 0x02u) {
            mmx_dp_w8(s, 0x03u, 0x06u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            object_anim_start(s);
            return;
        }
        uint8_t cur = mmx_wram_r8(s, 0x1F3Du);
        uint8_t prev = mmx_dp_r8(s, 0x3Bu);
        if (cur != prev) {
            s->a = (uint16_t)((s->a & 0xFF00u) | ((prev == 0u) ? 0x01u : 0x02u));
            object_anim_start(s);
        }
        object_anim_advance(s);
    }
    mmx_dp_w8(s, 0x3Bu, mmx_wram_r8(s, 0x1F3Du));
}

void enemy_33_intro_check_exit(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) != 0u) {
        return;
    }
    if (mmx_wram_r8(s, 0x00D3u) == 0x0Au) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_wram_w8(s, WRAM_STAGE_EXIT, 0x0Au);
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_anim_start(s);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x08u);
    mmx_dp_w8(s, 0x33u, 0x40u);
    mmx_dp_w8(s, OBJ_X_SPEED, 0x00u);
    mmx_dp_w8(s, OBJ_X_SPEED + 1u, 0x04u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
    apu_queue_sound_at_object_long(s);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
}

void enemy_33_intro_release_player(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        player_clear_sub_state(s);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void enemy_33_intro_sfx_step(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Fu);
        apu_queue_sound_at_object_long(s);
    }
    object_anim_advance(s);
}

void enemy_33_intro_ascend(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_apply_speed_y(s);
}

void enemy_33_sub_rescue_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_33_rescue_align_player(s); break;
    case 0x02u: enemy_33_rescue_rise(s); break;
    case 0x04u: enemy_33_rescue_anim_wait(s); break;
    default: break;
    }
}

void enemy_33_rescue_align_player(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xF800u);
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, 0x0060u);
    mmx_dp_w8(s, 0x33u, 0x00u);
    s->a = 0x000Eu;
    object_anim_start(s);
}

void enemy_33_rescue_rise(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Du);
        object_anim_start(s);
    }
    object_apply_speed_y(s);
}

void enemy_33_rescue_anim_wait(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Eu);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_33_rescue_land_sfx(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
    }
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x01u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        apu_queue_sound_at_object_long(s);
    }
    af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, 0x3Bu) & (uint8_t)~0x01u));
        if ((mmx_dp_r8(s, 0x3Bu) & 0x40u) != 0u) {
            player_set_sub_state_32(s);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
            enemy_33_set_sub_state(s);
            return;
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
        enemy_33_set_sub_state(s);
        return;
    }
    if ((af & 0x40u) != 0u) {
        mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, 0x3Bu) | 0x01u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        apu_queue_sound_at_object_long(s);
        enemy_33_spawn_buster_shot(s);
    }
    object_anim_advance(s);
}

void enemy_33_sub_walk_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_33_walk_init(s); break;
    case 0x02u: enemy_33_walk_move_x(s); break;
    case 0x04u: enemy_33_walk_hold(s); break;
    default: break;
    }
}

void enemy_33_walk_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t spd = ((mmx_dp_r8(s, 0x33u) & 0x40u) != 0u) ? 0x0400u : 0xFC00u;
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
    s->a = (uint16_t)((spd & 0xFF00u) | 0x08u);
    apu_queue_sound_at_object_long(s);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
    enemy_33_walk_move_x(s);
}

void enemy_33_walk_move_x(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed_x(s);
    uint16_t target = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0x0020u);
    if (target < mmx_dp_r16(s, OBJ_X_POS)) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        s->a = (uint16_t)((target & 0xFF00u) | 0x01u);
        object_anim_start(s);
        uint16_t cam = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFA0u);
        mmx_wram_w16(s, 0x1E5Eu, cam);
        mmx_wram_w16(s, 0x1E60u, cam);
    }
}

void enemy_33_walk_hold(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, 0x3Bu) | 0x40u));
        s->a = (uint16_t)(s->a & 0xFF00u);
        enemy_33_set_sub_state(s);
    }
}

void enemy_33_walk_anim(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_anim_start(s);
    }
}

void enemy_33_sub_talk_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_33_talk_pose_1(s); break;
    case 0x02u: enemy_33_talk_fade_music(s); break;
    case 0x04u: enemy_33_talk_play_theme(s); break;
    case 0x06u: enemy_33_talk_pose_2(s); break;
    case 0x08u: enemy_33_talk_wait(s); break;
    case 0x0Au: enemy_33_talk_pose_3(s); break;
    case 0x0Cu: enemy_33_talk_end(s); break;
    default: break;
    }
}

void enemy_33_talk_pose_1(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x34u, 0x80u);
}

void enemy_33_talk_fade_music(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->y = 0x02u;
        s->a = (uint16_t)((s->a & 0xFF00u) | 0xF6u);
        apu_queue_command_long(s);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
    }
}

void enemy_33_talk_play_theme(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x26u);
            apu_play_song_long(s);
        }
    }
}

void enemy_33_talk_pose_2(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Cu) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) ^ 0x40u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_anim_start(s);
    }
}

void enemy_33_talk_wait(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Cu) == 0x04u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
    }
}

void enemy_33_talk_pose_3(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Cu) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
        return;
    }
    if (mmx_wram_r8(s, 0x1F3Du) == 0u) {
        object_anim_advance(s);
        return;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
    object_anim_start(s);
}

void enemy_33_talk_end(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
        enemy_33_set_sub_state(s);
    }
}

void enemy_33_sub_leave_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_33_leave_init(s); break;
    case 0x02u: enemy_33_leave_sfx(s); break;
    case 0x04u: enemy_33_leave_exit_stage(s); break;
    default: break;
    }
}

void enemy_33_leave_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
    object_anim_start(s);
    enemy_33_leave_sfx(s);
}

void enemy_33_leave_sfx(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, OBJ_Y_SPEED, 0xA6u);
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0x0Au);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Fu);
        apu_queue_sound_at_object_long(s);
    }
    object_anim_advance(s);
}

void enemy_33_leave_exit_stage(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_wram_w8(s, WRAM_STAGE_EXIT, 0x04u);
        mmx_wram_w8(s, WRAM_INTRO_STAGE_DONE, 0x04u);
    }
    object_apply_speed_y(s);
}

void enemy_33_sub_finish_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_33_finish_music_1(s); break;
    case 0x02u: enemy_33_finish_music_2(s); break;
    case 0x04u: enemy_33_finish_next(s); break;
    default: break;
    }
}

void enemy_33_finish_music_1(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    enemy_33_finish_music_2(s);
}

void enemy_33_finish_music_2(MmxState *s) {
    if ((mmx_dp_r8(s, 0x3Bu) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x25u);
            apu_play_song_long(s);
        }
    }
}

void enemy_33_finish_next(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if ((t & 0x80u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        enemy_33_set_sub_state(s);
    }
}

void enemy_33_finish_delete_1(MmxState *s) {
    object_delete_keep_record(s);
}

void enemy_33_finish_delete_2(MmxState *s) {
    object_delete_keep_record(s);
}

void enemy_33_spawn_buster_shot(MmxState *s) {
    player_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x1Cu);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        uint16_t off = ((mmx_dp_r8(s, 0x33u) & 0x40u) != 0u) ? 0x0016u : 0xFFEAu;
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(off + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFFDu));
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
        s->a = s->dp;
    }
}

void enemy_33_set_sub_state(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(s->a & 0xFFu));
    mmx_dp_w8(s, 0x03u, 0x00u);
}
