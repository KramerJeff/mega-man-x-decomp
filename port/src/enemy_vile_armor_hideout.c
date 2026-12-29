#include "mmx_routines.h"

void enemy_zero_hideout_spawn_enemy_vile(MmxState *s) {
    enemy_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x69u);
        mmx_wram_w16(s, slot + 0x05u, 0x0B30u);
        mmx_wram_w16(s, slot + 0x08u, 0x059Bu);
    }
}

static void enemy_vile_armor_hideout_pick_sub_common(MmxState *s, uint8_t sub) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) < 0x07u) {
        sub = 0x14u;
    }
    s->a = sub;
    object_set_sub_state(s);
}

static void enemy_vile_armor_hideout_check_player_grabbed(MmxState *s) {
    if ((mmx_wram_r8(s, 0x0C26u) & 0x80u) != 0u) {
        s->a = 0x16u;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_hideout_player_distance_class(MmxState *s) {
    uint16_t diff = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    if ((diff & 0x8000u) != 0u) {
        diff = (uint16_t)(0u - diff);
    }
    if (diff < 0x0020u) {
        s->x = 0x00u;
    } else if (diff < 0x00A0u) {
        s->x = 0x02u;
    } else {
        s->x = 0x04u;
    }
}

void enemy_vile_armor_hideout_pick_attack_or_grab(MmxState *s) {
    enemy_vile_armor_hideout_pick_sub_common(s, 0x04u);
}

void enemy_vile_armor_hideout_spawn_vile_stun_shot(MmxState *s) {
    enemy_shot_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x16u);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, ARMOR_FACING));
        uint16_t dx = ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) != 0u) ? 0x0016u : 0xFFEAu;
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFE2u));
    }
}

void enemy_vile_armor_hideout_sync_grabbed_player_x(MmxState *s) {
    uint16_t idx = (uint16_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu);
    uint16_t dx = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD7F4u + idx));
    if ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) == 0u) {
        dx = (uint16_t)(0u - dx);
    }
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    uint16_t dy = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD7F5u + idx));
    if ((dy & 0x0080u) != 0u) {
        dy |= 0xFF00u;
    }
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(dy + mmx_dp_r16(s, OBJ_Y_POS)));
}

void enemy_vile_armor_hideout_spawn_enemy_dialogue_portrait(MmxState *s) {
    for (int32_t y = 1; y >= 0; y--) {
        enemy_table_find_free(s);
        if ((s->a & 0xFFu) != 0u) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x3Cu);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD800u + (uint16_t)y)));
    }
}

void enemy_vile_armor_hideout_spawn_enemy_zero_hideout(MmxState *s) {
    enemy_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x66u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x08u);
    }
}

void enemy_vile_armor_hideout_sub_wait_camera(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        if (mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) != mmx_wram_r16(s, 0x1E56u)) {
            return;
        }
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_wram_w8(s, 0x1F49u, 0x00u);
        if (mmx_wram_r8(s, 0x1F7Du) == 0x01u) {
            return;
        }
        mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
        mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
        mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
        mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x11u);
        effect_dialogue_window_spawn_long(s);
        mmx_wram_w8(s, WRAM_PLAYER_FACING, 0x40u);
        enemy_vile_armor_hideout_spawn_enemy_dialogue_portrait(s);
        s->a = 0x02u;
        object_anim_start(s);
        return;
    }
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        mmx_wram_w8(s, 0x1F7Du, 0x01u);
        mmx_wram_w8(s, WRAM_CHECKPOINT, 0x01u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        player_clear_sub_state(s);
        s->a = 0x1Eu;
        apu_play_song_long(s);
        s->a = 0x00u;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_hideout_decide_close(MmxState *s) {
    enemy_vile_armor_hideout_pick_attack_or_grab(s);
    prng_next(s);
    uint8_t idx = (uint8_t)(s->a & 0x07u);
    if (mmx_rom_r8(s, 0x06u, (uint16_t)(0xD7DCu + idx)) != 0u) {
        dp_set_bits(s, 0x10u, 0x80u);
        s->a = 0x06u;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_hideout_decide_mid(MmxState *s) {
    s->a = 0x02u;
    object_set_sub_state(s);
    prng_next(s);
    uint8_t idx = (uint8_t)(s->a & 0x07u);
    if (mmx_rom_r8(s, 0x06u, (uint16_t)(0xD7E4u + idx)) != 0u) {
        s->a = 0x0Au;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_hideout_decide_far(MmxState *s) {
    s->a = 0x0Au;
    object_set_sub_state(s);
    prng_next(s);
    if ((s->a & 0x01u) != 0u) {
        enemy_vile_armor_hideout_pick_sub_common(s, 0x18u);
        return;
    }
    prng_next(s);
    uint8_t idx = (uint8_t)(s->a & 0x07u);
    if (mmx_rom_r8(s, 0x06u, (uint16_t)(0xD7E4u + idx)) != 0u) {
        s->a = 0x02u;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_hideout_sub_decide(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        armor_face_player(s);
        s->a = (uint16_t)((mmx_wram_r16(s, WRAM_PLAYER_X_POS) & 0xFF00u) | 0x02u);
        object_anim_start(s);
    }
    enemy_vile_armor_hideout_player_distance_class(s);
    switch (s->x & 0xFFu) {
        case 0x00u: enemy_vile_armor_hideout_decide_close(s); break;
        case 0x02u: enemy_vile_armor_hideout_decide_mid(s); break;
        case 0x04u: enemy_vile_armor_hideout_decide_far(s); break;
        default: break;
    }
    enemy_vile_armor_hideout_check_player_grabbed(s);
}

void enemy_vile_armor_hideout_sub_walk(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = 0x00u;
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x10u;
        object_set_sub_state(s);
        return;
    }
    armor_walk_toward_player(s);
    enemy_vile_armor_hideout_player_distance_class(s);
    uint8_t prev = (uint8_t)(s->x & 0xFFu);
    mmx_wram_w8(s, WRAM_SCRATCH, prev);
    object_apply_speed_x(s);
    enemy_vile_armor_hideout_player_distance_class(s);
    if ((uint8_t)(s->x & 0xFFu) != prev) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
    s->a = 0x0020u;
    armor_test_player_within_x(s);
    if (!s->c) {
        enemy_vile_armor_hideout_pick_attack_or_grab(s);
        return;
    }
    object_anim_advance(s);
    uint8_t af = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x03u);
    if (af != 0u) {
        s->a = (uint8_t)(af | 0x38u);
        apu_queue_sound_at_object_long(s);
    }
    enemy_vile_armor_hideout_check_player_grabbed(s);
}

void enemy_vile_armor_hideout_pause_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x01u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void enemy_vile_armor_hideout_pause_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    prng_next(s);
    mmx_dp_w8(s, 0x34u, (uint8_t)((s->a & 0x0Fu) + 0x0Fu));
    s->a = 0x02u;
    object_anim_start(s);
    enemy_vile_armor_hideout_pause_wait(s);
}

void enemy_vile_armor_hideout_pause_end(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = 0x00u;
        object_set_sub_state(s);
        return;
    }
    armor_attack_contact(s);
    object_anim_advance(s);
    enemy_vile_armor_hideout_check_player_grabbed(s);
}

void enemy_vile_armor_hideout_sub_pause_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_hideout_pause_init(s); break;
        case 0x02u: enemy_vile_armor_hideout_pause_wait(s); break;
        case 0x04u: enemy_vile_armor_hideout_pause_end(s); break;
        default: break;
    }
}

void enemy_vile_armor_hideout_sub_jump(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
        if ((mmx_dp_r8(s, 0x10u) & 0x80u) != 0u) {
            vx = (uint16_t)(0u - vx);
        }
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0553u);
        mmx_dp_w8(s, 0x10u, (uint8_t)(mmx_dp_r8(s, 0x10u) & ~0x80u));
        s->a = 0x38u;
        apu_queue_sound_at_object_long(s);
        s->a = 0x0Cu;
        armor_spawn_effect_armor_spark(s);
        s->a = (uint16_t)((s->dp & 0xFF00u) | 0x03u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u ||
        (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x08u) != 0u) {
        s->a = 0x10u;
        object_set_sub_state(s);
        return;
    }
    object_apply_accel_down_left(s);
}

void enemy_vile_armor_hideout_sub_dash(MmxState *s) {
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
        s->a = 0x0Eu;
        object_set_sub_state(s);
        return;
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x10u;
        object_set_sub_state(s);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        s->a = 0x06u;
        object_set_sub_state(s);
        return;
    }
    s->a = 0x0020u;
    armor_test_player_within_x(s);
    if (!s->c) {
        prng_next(s);
        uint8_t idx = (uint8_t)(s->a & 0x07u);
        if (mmx_rom_r8(s, 0x06u, (uint16_t)(0xD7ECu + idx)) == 0u) {
            enemy_vile_armor_hideout_pick_attack_or_grab(s);
        } else {
            enemy_vile_armor_hideout_pick_sub_common(s, 0x0Cu);
        }
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
    enemy_vile_armor_hideout_check_player_grabbed(s);
}

void enemy_vile_armor_hideout_sub_punch_recover(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = 0x07u;
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = 0x00u;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_vile_armor_hideout_sub_punch_hold(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = 0x08u;
        object_anim_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x0Eu;
        object_set_sub_state(s);
        return;
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x10u;
        object_set_sub_state(s);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        s->a = 0x0Eu;
        object_set_sub_state(s);
        return;
    }
    armor_attack_contact(s);
    object_apply_speed_x(s);
    object_anim_advance(s);
    enemy_vile_armor_hideout_check_player_grabbed(s);
}

void enemy_vile_armor_hideout_charge_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x34u, 0x3Cu);
    s->a = 0x16u;
    object_anim_start(s);
}

void enemy_vile_armor_hideout_charge_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        uint16_t vx = ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) != 0u) ? 0x0400u : 0xFC00u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w8(s, ARMOR_EFFECT_COUNT, 0x00u);
        s->a = 0x3Bu;
        apu_queue_sound_at_object_long(s);
        mmx_dp_w8(s, 0x34u, 0x40u);
        s->a = (uint16_t)((vx & 0xFF00u) | 0x15u);
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void enemy_vile_armor_hideout_charge_dash(MmxState *s) {
    armor_spawn_effect_trail(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x0Eu;
        object_set_sub_state(s);
        return;
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x10u;
        object_set_sub_state(s);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        s->a = 0x0Eu;
        object_set_sub_state(s);
        return;
    }
    armor_attack_contact(s);
    object_apply_speed_x(s);
    object_anim_advance(s);
    enemy_vile_armor_hideout_check_player_grabbed(s);
}

void enemy_vile_armor_hideout_sub_charge_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_hideout_charge_init(s); break;
        case 0x02u: enemy_vile_armor_hideout_charge_wait(s); break;
        case 0x04u: enemy_vile_armor_hideout_charge_dash(s); break;
        default: break;
    }
}

void enemy_vile_armor_hideout_sub_fall(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = 0x03u;
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        s->a = 0x12u;
        object_set_sub_state(s);
        return;
    }
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(0xFA80u - vy) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA80u);
    }
    object_apply_accel_down_left(s);
}

void enemy_vile_armor_hideout_sub_land(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->x = 0x02u;
        s->y = 0x01u;
        s->a = 0x0Au;
        camera_shake_y_start_at(s);
        s->a = 0x39u;
        apu_queue_sound_at_object_long(s);
        armor_spawn_effect_dust(s);
        armor_spawn_effect_pair(s);
        s->a = 0x04u;
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = 0x00u;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_vile_armor_hideout_stun_shot_jump(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x2Fu, 0x02u);
    uint16_t vx = 0x0000u;
    prng_next(s);
    if ((s->a & 0x0007u) != 0u) {
        vx = ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) == 0u) ? 0x0178u : 0xFE88u;
    }
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0553u);
    s->a = 0x0503u;
    object_anim_start(s);
}

void enemy_vile_armor_hideout_stun_shot_fall(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        s->a = 0x0Fu;
        object_anim_start(s);
    }
    object_apply_accel_down_left(s);
}

void enemy_vile_armor_hideout_stun_shot_fire(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        enemy_vile_armor_hideout_spawn_vile_stun_shot(s);
        s->a = 0x00u;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_vile_armor_hideout_sub_stun_shot_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_hideout_stun_shot_jump(s); break;
        case 0x02u: enemy_vile_armor_hideout_stun_shot_fall(s); break;
        case 0x04u: enemy_vile_armor_hideout_stun_shot_fire(s); break;
        default: break;
    }
}

void enemy_vile_armor_hideout_script_grab_init(MmxState *s) {
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if (px < 0x0AB0u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint8_t facing = (ox < 0x0B30u) ? 0x40u : 0x00u;
        uint16_t vx = (ox < 0x0B30u) ? 0x0178u : 0xFE88u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w8(s, ARMOR_FACING, facing);
        s->a = (uint16_t)((ox & 0xFF00u) | 0x00u);
        object_anim_start(s);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t target = (uint16_t)(px + 0x0020u);
    uint16_t vx = (target >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0178u : 0xFE88u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    s->y = 0x03u;
    s->a = (uint16_t)((target & 0xFF00u) | 0xF6u);
    apu_queue_command_long(s);
    mmx_dp_w8(s, 0x34u, 0x78u);
    s->a = (uint16_t)((target & 0xFF00u) | 0x02u);
    object_anim_start(s);
}

void enemy_vile_armor_hideout_script_grab_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        uint16_t target = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0x0020u);
        uint8_t facing = (target >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x40u : 0x00u;
        mmx_dp_w8(s, ARMOR_FACING, facing);
        s->a = (uint16_t)((target & 0xFF00u) | 0x00u);
        object_anim_start(s);
    }
}

void enemy_vile_armor_hideout_script_grab_approach(MmxState *s) {
    uint16_t diff = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0x0020u - mmx_dp_r16(s, OBJ_X_POS) + 0x0008u);
    if (diff < 0x0010u) {
        mmx_dp_w8(s, ARMOR_FACING, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x30u, 0x06u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
        s->a = 0x14u;
        object_anim_start(s);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
    uint8_t af = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x03u);
    if (af != 0u) {
        s->a = (uint8_t)(af | 0x38u);
        apu_queue_sound_at_object_long(s);
    }
}

void enemy_vile_armor_hideout_script_grab_lift(MmxState *s) {
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFE88u);
        s->a = 0x17u;
        object_anim_start(s);
        enemy_vile_armor_hideout_sync_grabbed_player_x(s);
        return;
    }
    if ((af & 0x40u) != 0u) {
        player_set_sub_state_30(s);
        mmx_wram_w8(s, WRAM_PLAYER_FACING, 0x40u);
        enemy_vile_armor_hideout_sync_grabbed_player_x(s);
    }
}

void enemy_vile_armor_hideout_script_grab_carry_left(MmxState *s) {
    object_anim_advance(s);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    if (ox < 0x0AD0u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_dp_w8(s, ARMOR_FACING, 0x00u);
        s->a = (uint16_t)((ox & 0xFF00u) | 0x18u);
        object_anim_start(s);
    }
    object_apply_speed_x(s);
    uint8_t af = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x30u);
    if (af != 0u) {
        s->a = (uint8_t)((af >> 4) | 0x38u);
        apu_queue_sound_at_object_long(s);
    }
    enemy_vile_armor_hideout_sync_grabbed_player_x(s);
}

void enemy_vile_armor_hideout_script_grab_drop_player(MmxState *s) {
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        mmx_dp_w8(s, ARMOR_FACING, 0x40u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0178u);
        s->a = 0x00u;
        object_anim_start(s);
        return;
    }
    if ((af & 0x40u) != 0u) {
        if (af == 0x50u) {
            player_set_sub_state_3c(s);
        }
        enemy_vile_armor_hideout_sync_grabbed_player_x(s);
    }
}

void enemy_vile_armor_hideout_script_grab_walk_center(MmxState *s) {
    uint16_t diff = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0B30u);
    if ((diff & 0x8000u) != 0u) {
        diff = (uint16_t)(0u - diff);
    }
    if (diff < 0x0002u) {
        mmx_dp_w16(s, OBJ_X_POS, 0x0B30u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        mmx_dp_w8(s, ARMOR_FACING, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x0Eu);
        s->a = 0x0B16u;
        object_anim_start(s);
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
    uint8_t af = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x03u);
    if (af != 0u) {
        s->a = (uint8_t)(af | 0x38u);
        apu_queue_sound_at_object_long(s);
    }
}

void enemy_vile_armor_hideout_script_grab_wait_zero(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x10u);
        mmx_wram_w8(s, 0x1F40u, 0x10u);
    }
    object_anim_advance(s);
}

void enemy_vile_armor_hideout_script_grab_wait_end(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F42u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
}

void enemy_vile_armor_hideout_sub_script_grab_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_hideout_script_grab_init(s); break;
        case 0x02u: enemy_vile_armor_hideout_script_grab_wait(s); break;
        case 0x04u: enemy_vile_armor_hideout_script_grab_approach(s); break;
        case 0x06u: enemy_vile_armor_hideout_script_grab_lift(s); break;
        case 0x08u: enemy_vile_armor_hideout_script_grab_carry_left(s); break;
        case 0x0Au: enemy_vile_armor_hideout_script_grab_drop_player(s); break;
        case 0x0Cu: enemy_vile_armor_hideout_script_grab_walk_center(s); break;
        case 0x0Eu: enemy_vile_armor_hideout_script_grab_wait_zero(s); break;
        case 0x10u: enemy_vile_armor_hideout_script_grab_wait_end(s); break;
        default: break;
    }
}

void enemy_vile_armor_hideout_state_init(MmxState *s) {
    uint8_t st = mmx_wram_r8(s, 0x1F7Du);
    if (st == 0x03u) {
        object_delete_keep_record(s);
        return;
    }
    if (st == 0x02u) {
        mmx_wram_w16(s, 0x1E5Eu, 0x0A80u);
        mmx_wram_w16(s, 0x1E60u, 0x0A80u);
        enemy_vile_armor_hideout_spawn_enemy_zero_hideout(s);
        enemy_zero_hideout_spawn_enemy_vile(s);
        object_delete_keep_record(s);
        return;
    }
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x30u, 0x04u);
    mmx_dp_w8(s, ARMOR_FACING, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x06u);
    mmx_dp_w8(s, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w8(s, 0x3Bu, 0x7Fu);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, 0x10u, 0x00u);
    mmx_dp_w8(s, 0x32u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCF3Bu);
    mmx_dp_w16(s, 0x36u, 0x0000u);
    mmx_dp_w16(s, 0x38u, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    mmx_wram_w16(s, 0x1E5Eu, 0x0A80u);
    mmx_wram_w16(s, 0x1E60u, 0x0A80u);
    player_set_sub_state_1e(s);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x1Au);
    mmx_wram_w8(s, 0x1F49u, 0x1Au);
    enemy_vile_armor_hideout_spawn_enemy_zero_hideout(s);
    s->a = 0x02u;
    object_anim_start(s);
}

void enemy_vile_armor_hideout_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 73u) | mmx_dp_r8(s, ARMOR_FACING)));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_vile_armor_hideout_sub_decide(s); break;
        case 0x02u: enemy_vile_armor_hideout_sub_walk(s); break;
        case 0x04u: enemy_vile_armor_hideout_sub_pause_dispatch(s); break;
        case 0x06u: enemy_vile_armor_hideout_sub_jump(s); break;
        case 0x08u: enemy_vile_armor_hideout_sub_dash(s); break;
        case 0x0Au: enemy_vile_armor_hideout_sub_dash(s); break;
        case 0x0Cu: enemy_vile_armor_hideout_sub_punch_hold(s); break;
        case 0x0Eu: enemy_vile_armor_hideout_sub_punch_recover(s); break;
        case 0x10u: enemy_vile_armor_hideout_sub_fall(s); break;
        case 0x12u: enemy_vile_armor_hideout_sub_land(s); break;
        case 0x14u: enemy_vile_armor_hideout_sub_stun_shot_dispatch(s); break;
        case 0x16u: enemy_vile_armor_hideout_sub_script_grab_dispatch(s); break;
        case 0x18u: enemy_vile_armor_hideout_sub_charge_dispatch(s); break;
        case 0x1Au: enemy_vile_armor_hideout_sub_wait_camera(s); break;
        default: break;
    }
    object_update_visibility(s);
    mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, ARMOR_HEALTH) & 0x7Fu));
    enemy_test_player_shots(s);
    uint8_t hit = get_a8(s);
    if (hit != 0u) {
        if ((hit & 0x80u) != 0u) {
            mmx_dp_w8(s, ARMOR_HEALTH, 0x30u);
            mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, 0x3Bu) + 0x30u));
        }
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
        mmx_dp_w8(s, 0x3Au, mmx_wram_r8(s, 0x1F1Bu));
        if (mmx_dp_r8(s, 0x3Cu) == 0u) {
            mmx_dp_w8(s, 0x3Cu, 0x05u);
        }
        if ((mmx_dp_r8(s, 0x10u) & 0x40u) == 0u) {
            s->a = 0x13u;
            apu_queue_sound_at_object_long(s);
        }
        mmx_dp_w8(s, 0x32u, 0x02u);
    }
    uint8_t flash = mmx_dp_r8(s, 0x3Cu);
    if (flash != 0u) {
        mmx_dp_w8(s, 0x3Cu, (uint8_t)(flash - 1u));
    }
    armor_knockback_step(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, ARMOR_FACING)));
    if ((mmx_wram_r8(s, 0x0C2Fu) & 0x01u) == 0u) {
        enemy_contact_damage(s);
    }
    object_collide_terrain(s);
}

void enemy_vile_armor_hideout_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void enemy_vile_armor_hideout(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_vile_armor_hideout_state_init(s); break;
        case 0x02u: enemy_vile_armor_hideout_state_active(s); break;
        case 0x04u: enemy_vile_armor_hideout_state_delete(s); break;
        default: break;
    }
}
