#include "mmx_routines.h"

static void enemy_22_common_update(MmxState *s) {
    enemy_22_creep_left(s);
    mmx_dp_w8(s, 0x3Du, mmx_dp_r8(s, 0x27u));
    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu));
        mmx_wram_w8(s, 0x1F30u, 0x01u);
        uint8_t diff = (uint8_t)(mmx_dp_r8(s, 0x3Du) - mmx_dp_r8(s, 0x27u));
        mmx_wram_w8(s, WRAM_SCRATCH, diff);
        uint8_t c = (diff & 0x80u) ? 1u : 0u;
        uint8_t v = (uint8_t)((diff << 1) + diff + c);
        mmx_dp_w8(s, 0x3Eu, (uint8_t)(v + mmx_dp_r8(s, 0x3Eu)));
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
        if (mmx_dp_r8(s, 0x27u) == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x0Eu);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        }
    }
    object_update_visibility_wide(s);
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) != 0u) {
        object_test_out_of_range(s);
        if (s->c && mmx_dp_r8(s, OBJ_STATE) != 0x0Eu) {
            mmx_wram_w16(s, 0x1E5Eu, mmx_dp_r16(s, 0x3Bu));
            mmx_wram_w16(s, 0x1E60u, mmx_dp_r16(s, OBJ_SPRITE_SET));
            object_delete(s);
        }
    }
}

void enemy_type_22(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x33u)));
    object_test_out_of_range(s);
    if (s->c && mmx_dp_r8(s, OBJ_STATE) != 0x0Eu) {
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        if (px >= ox && (uint16_t)(px - ox) >= 0x0200u) {
            uint16_t child = mmx_dp_r16(s, 0x39u);
            mmx_wram_w16(s, child, 0x0000u);
            mmx_wram_w16(s, child + 2u, 0x0000u);
            mmx_wram_w16(s, 0x1E5Eu, mmx_dp_r16(s, 0x3Bu));
            mmx_wram_w16(s, 0x1E60u, mmx_dp_r16(s, OBJ_SPRITE_SET));
            object_delete(s);
        }
        return;
    }

    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_22_state_init(s); break;
    case 0x02u: enemy_22_state_wait_player(s); break;
    case 0x04u: enemy_22_state_descend(s); break;
    case 0x06u: enemy_22_state_hover(s); break;
    case 0x08u: enemy_22_state_rapid_fire(s); break;
    case 0x0Au: enemy_22_state_fire_homing(s); break;
    case 0x0Cu: enemy_22_state_spawn_bee(s); break;
    case 0x0Eu: enemy_22_state_crash_dispatch(s); break;
    default: break;
    }
}

void enemy_22_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x3Eu, 0x00u);
    if (mmx_dp_r16(s, OBJ_X_POS) < mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        object_delete(s);
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        mmx_dp_w8(s, OBJ_STATE, 0x00u);
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, slot + 0x0Au, 0x1Fu);
    mmx_wram_w16(s, slot + 0x0Cu, s->dp);
    mmx_dp_w16(s, 0x39u, slot);
    mmx_wram_w16(s, slot + 0x05u, 0x0000u);
    mmx_wram_w16(s, slot + 0x08u, 0x0000u);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x27u, 0x20u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCC18u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA00u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x00F0u);
    mmx_dp_w16(s, 0x3Bu, mmx_wram_r16(s, 0x1E5Eu));
    mmx_dp_w16(s, OBJ_SPRITE_SET, mmx_wram_r16(s, 0x1E60u));
    uint16_t cam = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x00F0u);
    mmx_wram_w16(s, 0x1E5Eu, cam);
    mmx_wram_w16(s, 0x1E60u, cam);
    mmx_dp_w8(s, OBJ_Y_SUB, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x18u);
    s->a = (uint16_t)(cam & 0xFF00u);
    object_anim_start(s);
}

void enemy_22_state_wait_player(MmxState *s) {
    uint16_t thresh = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0080u);
    if (thresh < mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
}

void enemy_22_state_descend(MmxState *s) {
    object_apply_accel_up(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
        mmx_dp_w16(s, 0x35u, (uint16_t)(oy - 0x000Cu));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0040u);
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(oy - 1u));
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, 0x34u, 0x01u);
    }
    object_anim_advance(s);
    object_update_visibility_wide(s);
}

void enemy_22_state_hover(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        prng_next(s);
        uint8_t idx = (uint8_t)(s->a & 0x1Fu);
        mmx_dp_w8(s, OBJ_STATE, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCBF8u + idx)));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
    enemy_22_bob_vertical(s);
    object_anim_advance(s);
    enemy_22_common_update(s);
}

void enemy_22_state_rapid_fire(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, 0x34u, 0xF1u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if ((t & 0x03u) == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Du);
        apu_queue_sound_at_object_long(s);
        enemy_shot_table_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
            mmx_wram_w8(s, slot + 0x0Au, 0x0Du);
            mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
            mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0034u));
            mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x001Cu));
        }
        if (mmx_dp_r8(s, 0x34u) == 0u) {
            mmx_dp_w8(s, 0x34u, 0x10u);
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
        }
    }
    enemy_22_bob_vertical(s);
    object_anim_advance(s);
    enemy_22_common_update(s);
}

void enemy_22_state_fire_homing(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        enemy_22_spawn_shot_0d(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Eu);
        apu_queue_sound_at_object_long(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        enemy_22_spawn_shot_0d(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Eu);
        apu_queue_sound_at_object_long(s);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
    }
    enemy_22_bob_vertical(s);
    object_anim_advance(s);
    enemy_22_common_update(s);
}

void enemy_22_state_spawn_bee(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w8(s, 0x34u, 0x78u);
        mmx_dp_w8(s, OBJ_TYPE, 0x27u);
        enemy_table_collect_same_type(s);
        mmx_dp_w8(s, OBJ_TYPE, 0x22u);
        if ((s->y & 0xFFu) < 0x03u) {
            enemy_22_spawn_enemy_27(s);
        }
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_TYPE, 0x27u);
        enemy_table_collect_same_type(s);
        mmx_dp_w8(s, OBJ_TYPE, 0x22u);
        if ((s->y & 0xFFu) < 0x03u) {
            enemy_22_spawn_enemy_27(s);
        }
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
    }
    enemy_22_bob_vertical(s);
    object_anim_advance(s);
    enemy_22_common_update(s);
}

void enemy_22_state_crash_dispatch(MmxState *s) {
    enemy_22_creep_left(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_22_crash_init(s); break;
    case 0x02u: enemy_22_crash_fall_1(s); break;
    case 0x04u: enemy_22_crash_fall_2(s); break;
    case 0x06u: enemy_22_crash_explode(s); break;
    default: break;
    }
}

void enemy_22_crash_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x21u);
    apu_queue_sound_at_object_long(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCC22u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x20u);
    object_platform_collide_player(s);
    object_update_visibility_wide(s);
}

void enemy_22_crash_fall_1(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
    enemy_22_fall_step(s);
    if ((s->a & 0xFFu) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x22u);
        apu_queue_sound_long(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x20u);
        s->x = 0x03u;
        s->y = 0x01u;
        camera_shake_y_start_at(s);
        if (mmx_wram_r8(s, WRAM_LEVEL_ID) != 0u) {
            object_spawn_effect_here(s);
            mmx_wram_w16(s, 0x1E5Eu, mmx_dp_r16(s, 0x3Bu));
            mmx_wram_w16(s, 0x1E60u, mmx_dp_r16(s, OBJ_SPRITE_SET));
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        s->a = 0x010Au;
        object_anim_start(s);
        item_table_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
            mmx_wram_w8(s, slot + 0x0Au, 0x08u);
            mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) << 1));
            mmx_dp_w16(s, 0x37u, slot);
        }
    }
    object_update_visibility_wide(s);
}

void enemy_22_crash_fall_2(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
    enemy_22_fall_step(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0220u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        s->a = 0x0201u;
        object_anim_start(s);
        mmx_wram_w8(s, WRAM_SCRATCH, 0x00u);
        s->y = 0x05u;
        enemy_22_spawn_obj_1928_25(s);
    }
    object_update_visibility_wide(s);
}

void enemy_22_crash_explode(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
    enemy_22_fall_step(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_wram_w16(s, 0x002Cu, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0044u));
        mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0020u));
        mmx_wram_w8(s, WRAM_SCRATCH + 1u, 0x02u);
        mmx_wram_w8(s, WRAM_SCRATCH, 0x00u);
        obj_1d08_type_1b_spawn_long(s);
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
            mmx_wram_w8(s, slot + 0x0Au, 0x22u);
            mmx_wram_w8(s, slot + 0x0Bu, 0x04u);
            mmx_wram_w8(s, slot + 0x11u, 0x00u);
            mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
            mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0010u));
            mmx_wram_w16(s, WRAM_SCRATCH, 0x0006u);
            s->y = 0x0006u;
            enemy_22_spawn_obj_1928_25(s);
        }
        mmx_wram_w16(s, 0x1E5Eu, mmx_dp_r16(s, 0x3Bu));
        mmx_wram_w16(s, 0x1E60u, mmx_dp_r16(s, OBJ_SPRITE_SET));
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility_wide(s);
    object_platform_collide_player(s);
}

void enemy_22_fall_capped(MmxState *s) {
    object_apply_accel_down(s);
    int16_t vy = (int16_t)mmx_dp_r16(s, OBJ_Y_SPEED);
    if ((int16_t)(vy - (int16_t)0xFB00u) < 0) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFB00u);
    }
}

void enemy_22_bob_vertical(MmxState *s) {
    object_apply_speed_y(s);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    uint16_t base = mmx_dp_r16(s, 0x35u);
    uint16_t diff = (uint16_t)(oy - base);
    if (oy < base) {
        diff = (uint16_t)(0u - diff);
    }
    if (diff >= 0x000Cu) {
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)));
        object_apply_speed_y(s);
    }
}

void enemy_22_spawn_shot_0d(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x0Du);
        mmx_wram_w8(s, slot + 0x0Bu, 0x0Du);
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0018u));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x000Bu));
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
    }
}

void enemy_22_spawn_enemy_27(MmxState *s) {
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x27u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x001Du));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x001Bu));
    }
}

void enemy_22_spawn_effect_random(MmxState *s) {
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, (uint8_t)(s->a & 0xFFu));
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFF0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x001Fu);
    object_spawn_effect_random(s);
}

void enemy_22_crush_player(MmxState *s) {
    if (((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) |
          mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS)) & 0x04u) == 0u) {
        return;
    }
    if ((mmx_dp_r16(s, OBJ_Y_SPEED) & 0x8000u) == 0u) {
        return;
    }
    uint16_t saved_hb = mmx_dp_r16(s, OBJ_HITBOX);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCC2Cu);
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    mmx_dp_w16(s, OBJ_HITBOX, saved_hb);
    if (!s->c) {
        return;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x1Fu);
    player_take_damage(s);
}

void enemy_22_spawn_obj_1928_25(MmxState *s) {
    int16_t y = (int16_t)(int8_t)(s->y & 0xFFu);
    for (;;) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x25u);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)((uint8_t)y + mmx_wram_r8(s, WRAM_SCRATCH)));
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xFEu));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        y--;
        if (y < 0) {
            break;
        }
    }
}

void enemy_22_fall_step(MmxState *s) {
    enemy_22_spawn_effect_random(s);
    enemy_22_fall_capped(s);
    object_collide_terrain(s);
    object_platform_collide_player(s);
    enemy_22_crush_player(s);
    uint8_t res = (uint8_t)(mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u);
    s->a = (uint16_t)((s->a & 0xFF00u) | res);
    s->z = (res == 0u);
}

void enemy_22_creep_left(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        return;
    }
    uint8_t rem = mmx_dp_r8(s, 0x3Eu);
    if (rem == 0u) {
        return;
    }
    mmx_dp_w8(s, 0x3Eu, (uint8_t)(rem - 1u));
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 1u));
}
