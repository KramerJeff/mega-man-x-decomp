#include "mmx_routines.h"

void storm_eagle_pick_next_action(MmxState *s) {
    uint8_t idx = (uint8_t)((mmx_dp_r8(s, OBJ_SUB_STATE) << 1) + 0x03u);
    uint8_t y = 0x03u;
    prng_next(s);
    uint8_t r = (uint8_t)(s->a & 0x1Fu);
    while (y != 0u) {
        uint8_t w = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD41Bu + idx));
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

void storm_eagle_play_flap_sound(MmxState *s) {
    uint8_t f = mmx_dp_r8(s, OBJ_FRAME);
    if ((f & 0x80u) == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(f & 0x7Fu));
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        return;
    }
    uint8_t a38 = mmx_dp_r8(s, 0x38u);
    if (a38 == 0x05u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x58u);
        apu_queue_sound_at_object_long(s);
    } else if (a38 == 0x01u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x59u);
        apu_queue_sound_at_object_long(s);
    }
}

void storm_eagle_spawn_feather_effect(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
    mmx_dp_w8(s, 0x39u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x39u, 0x03u);
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x29u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x001Au));
    }
}

void storm_eagle_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        boss_exit_if_beaten(s);
        if (!s->z) {
            object_delete_keep_record(s);
            return;
        }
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
    uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x30u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x33u, (uint8_t)(attr & 0x0Eu));
    mmx_dp_w8(s, 0x10u, 0x83u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x00u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD407u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xB32Eu);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
}

void storm_eagle_intro_setup(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x38u, 0x05u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x01u));
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x00D0u));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD407u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
}

void storm_eagle_intro_descend(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
    uint8_t f = mmx_dp_r8(s, OBJ_FRAME);
    if (f & 0x80u) {
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(f & 0x7Fu));
        if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x58u);
            apu_queue_sound_at_object_long(s);
        }
    }
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        mmx_dp_w8(s, 0x38u, 0x0Bu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Bu);
        object_anim_start(s);
        mmx_wram_w16(s, 0x1F0Eu, s->dp);
    }
}

void storm_eagle_intro_pose(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
}

void storm_eagle_intro_fill_health(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) + 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t & 1u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
        apu_queue_sound_long(s);
        uint8_t hp = (uint8_t)((mmx_dp_r8(s, 0x27u) & 0x7Fu) + 1u);
        mmx_dp_w8(s, 0x27u, hp);
        if (hp >= 0x20u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
            mmx_dp_w8(s, 0x34u, 0x1Eu);
            uint16_t base = (uint16_t)((mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) & 0xFF00u) - 0x0100u);
            mmx_wram_w16(s, 0x1E5Eu, base);
            mmx_wram_w16(s, 0x1E60u, (uint16_t)(base + 0x0200u));
            if (mmx_wram_r8(s, 0x1F26u) != 0u) {
                s->a = (uint16_t)((((uint16_t)(base + 0x0200u)) & 0xFF00u) | 0x1Eu);
                apu_play_song_long(s);
            }
        }
    }
    mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) | 0x80u));
}

void storm_eagle_intro_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        player_clear_sub_state(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void storm_eagle_state_intro(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: storm_eagle_intro_setup(s); break;
        case 0x02u: storm_eagle_intro_descend(s); break;
        case 0x04u: storm_eagle_intro_pose(s); break;
        case 0x06u: storm_eagle_intro_fill_health(s); break;
        case 0x08u: storm_eagle_intro_wait(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void storm_eagle_gust_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x04u);
    mmx_dp_w8(s, 0x39u, 0x03u);
    object_face_player(s);
    prng_next(s);
    uint16_t dur;
    if (s->a & 1u) {
        dur = 0x00F0u;
    } else if (s->a & 2u) {
        dur = 0x0168u;
    } else {
        dur = 0x0078u;
    }
    mmx_dp_w16(s, 0x34u, dur);
    if (mmx_dp_r8(s, 0x2Fu) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF00u);
        uint16_t mid = (uint16_t)(((uint16_t)(mmx_wram_r16(s, 0x1E60u) + mmx_wram_r16(s, 0x1E5Eu) + 0x0100u)) >> 1);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint16_t dist = (mid >= ox) ? (uint16_t)(mid - ox) : (uint16_t)(ox - mid);
        if (dist >= 0x00F0u) {
            storm_eagle_pick_next_action(s);
        }
        return;
    }
    mmx_dp_w8(s, 0x38u, 0x01u);
    s->a = (uint16_t)((dur & 0xFF00u) | 0x01u);
    object_anim_start(s);
}

void storm_eagle_gust_land(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed_y(s);
    object_face_player(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, 0x38u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void storm_eagle_gust_blow(MmxState *s) {
    object_anim_advance(s);
    storm_eagle_spawn_feather_effect(s);
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    if (py < oy || (uint16_t)(py - oy) < 0x0010u) {
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
            if (px >= ox) {
                uint32_t sum = (uint32_t)mmx_wram_r16(s, WRAM_PLAYER_X_SUB) + 0x0200u;
                mmx_wram_w16(s, WRAM_PLAYER_X_SUB, (uint16_t)sum);
                if (sum >= 0x10000u) {
                    mmx_wram_w8(s, WRAM_PLAYER_X_POS + 1u, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_X_POS + 1u) + 1u));
                }
            }
        } else {
            if (px < ox) {
                uint16_t sub = mmx_wram_r16(s, WRAM_PLAYER_X_SUB);
                mmx_wram_w16(s, WRAM_PLAYER_X_SUB, (uint16_t)(sub - 0x0200u));
                if (sub < 0x0200u) {
                    mmx_wram_w8(s, WRAM_PLAYER_X_POS + 1u, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_X_POS + 1u) - 1u));
                }
            }
        }
    }
    uint16_t t = (uint16_t)(mmx_dp_r16(s, 0x34u) - 1u);
    mmx_dp_w16(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x34u, 0x28u);
        mmx_dp_w8(s, 0x38u, 0x00u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x06u);
    }
}

void storm_eagle_gust_recover(MmxState *s) {
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        storm_eagle_pick_next_action(s);
    }
}

void storm_eagle_sub_gust_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: storm_eagle_gust_init(s); break;
        case 0x02u: storm_eagle_gust_land(s); break;
        case 0x04u: storm_eagle_gust_blow(s); break;
        case 0x06u: storm_eagle_gust_recover(s); break;
        default: break;
    }
}

void storm_eagle_dive_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    if (mmx_dp_r8(s, 0x2Fu) == 0u) {
        mmx_dp_w8(s, 0x38u, 0x05u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0180u);
    if (mmx_dp_r8(s, 0x36u) == 0u) {
        prng_next(s);
        if ((s->a & 0x0Fu) < 0x04u) {
            return;
        }
        prng_next(s);
        mmx_dp_w8(s, 0x36u, (uint8_t)((s->a & 0x03u) + 0x06u));
    }
    mmx_dp_w8(s, 0x36u, (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u));
}

void storm_eagle_dive_ascend(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed_y(s);
    int16_t dy = (int16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - mmx_dp_r16(s, OBJ_Y_POS));
    if (dy >= 0x0030) {
        uint16_t pdy = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) - mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, WRAM_SCRATCH, pdy);
        prng_next(s);
        if (s->a & 1u) {
            mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - pdy));
            mmx_dp_w16(s, OBJ_X_SPEED, 0x0400u);
        } else {
            mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + pdy));
            mmx_dp_w16(s, OBJ_X_SPEED, 0xFC00u);
        }
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFC00u);
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, OBJ_ANIM, 0x8Au);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x01u)));
        mmx_dp_w8(s, 0x38u, 0x02u);
        s->a = 0xFC02u;
        object_anim_start(s);
        object_queue_sprite_tiles(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Eu);
        apu_queue_sound_at_object_long(s);
    }
    object_face_player(s);
}

void storm_eagle_dive_swoop(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed(s);
    int16_t dy = (int16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    if (dy >= 0x0110) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x34u, 0x28u);
    }
}

void storm_eagle_dive_wait_reenter(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    uint16_t ny = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - 0x0030u);
    mmx_dp_w16(s, OBJ_Y_POS, ny);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x01u));
    mmx_dp_w8(s, OBJ_ANIM, 0x89u);
    mmx_dp_w8(s, 0x38u, 0x05u);
    s->a = (uint16_t)((ny & 0xFF00u) | 0x05u);
    object_anim_start(s);
    if (mmx_dp_r8(s, 0x36u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF00u);
    mmx_dp_w8(s, 0x03u, 0x08u);
}

void storm_eagle_dive_reenter(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
    object_face_player(s);
    int16_t dy = (int16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    if (dy >= 0x0040) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_dp_w8(s, 0x34u, 0x18u);
    }
}

void storm_eagle_dive_recover(MmxState *s) {
    object_anim_advance(s);
    object_face_player(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        storm_eagle_pick_next_action(s);
    }
}

void storm_eagle_sub_dive_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: storm_eagle_dive_init(s); break;
        case 0x02u: storm_eagle_dive_ascend(s); break;
        case 0x04u: storm_eagle_dive_swoop(s); break;
        case 0x06u: storm_eagle_dive_wait_reenter(s); break;
        case 0x08u: storm_eagle_dive_reenter(s); break;
        case 0x0Au: storm_eagle_dive_recover(s); break;
        default: break;
    }
}

static void storm_eagle_tornado_start_fire(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x04u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x38u, 0x03u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
    object_anim_start(s);
}

void storm_eagle_tornado_init(MmxState *s) {
    object_face_player(s);
    if (mmx_dp_r8(s, 0x2Fu) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x02u);
        uint16_t mid = (uint16_t)(((uint16_t)(mmx_wram_r16(s, 0x1E5Eu) + mmx_wram_r16(s, 0x1E60u) + 0x0100u)) >> 1);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint16_t dist = (mid >= ox) ? (uint16_t)(mid - ox) : (uint16_t)(ox - mid);
        if (dist >= 0x00F0u) {
            storm_eagle_pick_next_action(s);
            return;
        }
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF00u);
        return;
    }
    storm_eagle_tornado_start_fire(s);
}

void storm_eagle_tornado_land(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed_y(s);
    object_face_player(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        storm_eagle_tornado_start_fire(s);
    }
}

void storm_eagle_tornado_fire(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
        return;
    }
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x24u);
        uint8_t dir = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), dir);
        uint16_t dx = (dir != 0u) ? 0x0027u : 0xFFD9u;
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x000Au));
    }
    mmx_dp_w8(s, 0x03u, 0x06u);
}

void storm_eagle_tornado_recover(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        storm_eagle_pick_next_action(s);
    }
}

void storm_eagle_sub_tornado_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: storm_eagle_tornado_init(s); break;
        case 0x02u: storm_eagle_tornado_land(s); break;
        case 0x04u: storm_eagle_tornado_fire(s); break;
        case 0x06u: storm_eagle_tornado_recover(s); break;
        default: break;
    }
}

static void storm_eagle_egg_start_drop(MmxState *s) {
    mmx_dp_w8(s, 0x38u, 0x06u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x04u);
}

void storm_eagle_egg_init(MmxState *s) {
    object_face_player(s);
    if (mmx_dp_r8(s, 0x2Fu) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
        mmx_dp_w8(s, 0x38u, 0x05u);
        s->a = 0x0105u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x34u, 0x5Au);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        mmx_dp_w8(s, 0x03u, 0x02u);
        return;
    }
    storm_eagle_egg_start_drop(s);
}

void storm_eagle_egg_rise(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed_y(s);
    object_face_player(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        storm_eagle_egg_start_drop(s);
    }
}

void storm_eagle_egg_drop(MmxState *s) {
    object_anim_advance(s);
    uint8_t fl = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (fl == 0u) {
        return;
    }
    if (fl & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x38u, 0x05u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x34u, 0x14u);
        return;
    }
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x55u);
        uint8_t dir = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), dir);
        uint16_t dx = (dir != 0u) ? 0x0012u : 0xFFEEu;
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0006u));
    }
}

void storm_eagle_egg_recover(MmxState *s) {
    object_anim_advance(s);
    object_face_player(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        storm_eagle_pick_next_action(s);
    }
}

void storm_eagle_sub_egg_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: storm_eagle_egg_init(s); break;
        case 0x02u: storm_eagle_egg_rise(s); break;
        case 0x04u: storm_eagle_egg_drop(s); break;
        case 0x06u: storm_eagle_egg_recover(s); break;
        default: break;
    }
}

void storm_eagle_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x33u)));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: storm_eagle_sub_gust_dispatch(s); break;
        case 0x02u: storm_eagle_sub_dive_dispatch(s); break;
        case 0x04u: storm_eagle_sub_tornado_dispatch(s); break;
        case 0x06u: storm_eagle_sub_egg_dispatch(s); break;
        default: break;
    }
    storm_eagle_play_flap_sound(s);
    mmx_dp_w8(s, 0x28u, (mmx_dp_r8(s, 0x37u) == 0u) ? 0x07u : 0x05u);
    enemy_test_player_shots(s);
    if (!s->z) {
        if (s->n) {
            mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_INVULNERABLE) | 0x01u));
            mmx_wram_w8(s, 0x1F0Cu, (uint8_t)(mmx_wram_r8(s, 0x1F0Cu) | 0x01u));
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            mmx_dp_w8(s, OBJ_ANIM, 0x89u);
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x01u));
            mmx_dp_w8(s, 0x38u, 0x0Au);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
            object_anim_start(s);
            object_face_player(s);
            mmx_wram_w8(s, 0x1F42u, (uint8_t)(mmx_wram_r8(s, 0x1F42u) | 0x01u));
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x13u);
            apu_queue_sound_at_object_long(s);
            object_update_visibility(s);
            return;
        }
        if (mmx_dp_r8(s, 0x37u) == 0u) {
            mmx_dp_w8(s, 0x37u, 0x3Cu);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x13u);
            apu_queue_sound_at_object_long(s);
        }
    }
    uint8_t inv = mmx_dp_r8(s, 0x37u);
    if (inv != 0u) {
        inv = (uint8_t)(inv - 1u);
        mmx_dp_w8(s, 0x37u, inv);
        if ((inv & 0x03u) == 0u) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x0Eu)));
        }
    }
    enemy_contact_damage(s);
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, 0x30u, 0x01u);
    }
    object_update_visibility(s);
}

void storm_eagle_state_defeat(MmxState *s) {
    boss_defeat_step(s);
    if (s->n) {
        if (mmx_wram_r8(s, WRAM_LEVEL_ID) >= 0x09u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Bu);
            apu_play_song_long(s);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0xF5u);
            s->y = 0x03u;
            apu_queue_command_long(s);
            mmx_wram_w16(s, 0x1E60u, 0x1200u);
            mmx_wram_w16(s, 0x1E5Eu, 0x0D00u);
            mmx_wram_w8(s, WRAM_CHECKPOINT, 0x02u);
        }
        object_delete_keep_record(s);
        return;
    }
    if (mmx_dp_r8(s, 0x03u) < 0x14u) {
        object_update_visibility(s);
    }
}

void boss_storm_eagle(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: storm_eagle_state_init(s); break;
        case 0x02u: storm_eagle_state_intro(s); break;
        case 0x04u: storm_eagle_state_active(s); break;
        case 0x06u: storm_eagle_state_defeat(s); break;
        default: break;
    }
}
