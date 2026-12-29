#include "mmx_enemy.h"

void enemy_d_rex_lower_half(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_d_rex_lower_half_state_intro_dispatch(s); break;
    case 0x02u: enemy_d_rex_lower_half_state_wait_link(s); break;
    case 0x04u: enemy_d_rex_lower_half_state_defeat_dispatch(s); break;
    default: break;
    }
}

void enemy_d_rex_lower_half_state_intro_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_d_rex_lower_half_intro_setup(s); break;
    case 0x02u: enemy_d_rex_lower_half_intro_slide_bg2(s); break;
    case 0x04u: enemy_d_rex_lower_half_intro_finish_slide(s); break;
    default: break;
    }
}

void enemy_d_rex_lower_half_intro_setup(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x01u);
    mmx_dp_w8(s, 0x2Fu, 0x01u);
    mmx_dp_w16(s, OBJ_X_POS, 0x11C0u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x01E8u);
    mmx_dp_w16(s, OBJ_SPRITE_LIST, 0x02D2u);
    mmx_dp_w16(s, OBJ_ANIM_STEP, 0x0098u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD643u);
    mmx_wram_w16(s, 0x1E8Du, 0x02D2u);
    mmx_wram_w16(s, 0x1E90u, 0x0098u);
    mmx_wram_w16(s, 0x1E5Eu, 0x1100u);
    mmx_wram_w16(s, 0x1E60u, 0x1100u);
    mmx_wram_w16(s, 0x1E68u, 0x0200u);
    mmx_wram_w16(s, 0x1E6Eu, 0x0200u);
    mmx_dp_w8(s, 0x34u, 0x00u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS,
        (uint8_t)(mmx_wram_r8(s, WRAM_MAIN_SCREEN_LAYERS) & (uint8_t)~0x02u));
    player_set_sub_state_1e(s);
    bg2_scroll_slide_in_long(s);
}

void enemy_d_rex_lower_half_intro_slide_bg2(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_wram_w8(s, 0x1E8Du, 0xD2u);
        mmx_wram_w8(s, 0x1E8Eu, 0x03u);
        bg2_scroll_slide_in_long(s);
    }
}

void enemy_d_rex_lower_half_intro_finish_slide(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS,
        (uint8_t)(mmx_wram_r8(s, WRAM_MAIN_SCREEN_LAYERS) | 0x02u));
    enemy_d_rex_lower_half_spawn_partner(s);
    bg2_scroll_stop_long(s);
    wram_inc8(s, 0x1E88u);
}

void enemy_d_rex_lower_half_state_wait_link(MmxState *s) {
    enemy_d_rex_lower_half_test_link_sub_state_10(s);
    if (s->z) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        return;
    }
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_d_rex_lower_half_sub_play_music(s); break;
    case 0x02u: enemy_d_rex_lower_half_sub_slam_dispatch(s); break;
    case 0x04u: enemy_d_rex_lower_half_sub_idle(s); break;
    case 0x06u: enemy_d_rex_lower_half_sub_wait(s); break;
    case 0x08u: enemy_d_rex_lower_half_sub_pick_dispatch(s); break;
    case 0x0Au: enemy_d_rex_lower_half_sub_sweep_dispatch(s); break;
    case 0x0Cu: enemy_d_rex_lower_half_sub_rise_dispatch(s); break;
    default: break;
    }
    if ((mmx_dp_r8(s, 0x34u) & 0x80u) == 0u) {
        enemy_test_player_shots(s);
    }
    object_solid_push_player(s);
    enemy_d_rex_lower_half_damage_player(s);
    enemy_d_rex_lower_half_check_player_contact(s);
    enemy_d_rex_lower_half_anchor_bg2(s);
    if (mmx_dp_r8(s, 0x2Cu) != 0u) {
        object_carry_player(s);
    }
    if ((mmx_dp_r8(s, 0x34u) & 0x40u) == 0u) {
        object_collide_terrain(s);
    }
}

void enemy_d_rex_lower_half_sub_play_music(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        if (mmx_wram_r16(s, 0x1E5Eu) == mmx_wram_r16(s, 0x1E56u)) {
            mmx_dp_w8(s, 0x03u, 0x01u);
            set_a8(s, 0x23u);
            apu_play_song_long(s);
        }
        mmx_dp_w8(s, 0x33u, 0x28u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void enemy_d_rex_lower_half_sub_slam_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_d_rex_lower_half_slam_init(s); break;
    case 0x02u: enemy_d_rex_lower_half_slam_drop(s); break;
    case 0x04u: enemy_d_rex_lower_half_slam_end(s); break;
    default: break;
    }
}

void enemy_d_rex_lower_half_slam_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    dp_set_bits(s, 0x34u, 0x40u);
    mmx_dp_w8(s, 0x33u, 0x1Eu);
}

void enemy_d_rex_lower_half_slam_drop(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, 0x33u);
    if (t != 0u) {
        t--;
        mmx_dp_w8(s, 0x33u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_dp_r8(s, 0x34u) & (uint8_t)~0x40u));
        }
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        set_a8(s, 0x1Eu);
        camera_shake_y_start(s);
        enemy_sound(s, 0x20u);
        uint16_t vy = (uint16_t)((uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)) >> 1);
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        if (vy < 0x0100u) {
            mmx_dp_w8(s, 0x03u, 0x04u);
            mmx_dp_w8(s, 0x33u, 0x1Eu);
        }
    }
    object_apply_accel_down_left(s);
    uint16_t cur_vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if ((uint16_t)(0xFA00u - cur_vy) < 0x8000u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA00u);
    }
}

void enemy_d_rex_lower_half_slam_end(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void enemy_d_rex_lower_half_sub_idle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x27u, 0x00u);
        mmx_wram_w16(s, 0x1F0Eu, s->dp);
        mmx_dp_w8(s, 0x33u, 0x02u);
        dp_set_bits(s, 0x34u, 0x80u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x33u, 0x02u);
    set_a8(s, 0x0Cu);
    apu_queue_sound_long(s);
    uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
    if (hp >= 0x20u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_dp_r8(s, 0x34u) & 0x7Fu));
        set_a8(s, 0x24u);
        apu_play_song_long(s);
        player_clear_sub_state(s);
        return;
    }
    mmx_dp_w8(s, 0x27u, (uint8_t)((hp + 1u) | 0x80u));
}

void enemy_d_rex_lower_half_sub_wait(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x33u, 0x78u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void enemy_d_rex_lower_half_sub_pick_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_d_rex_lower_half_pick_init(s); break;
    case 0x02u: enemy_d_rex_lower_half_pick_wait_link(s); break;
    case 0x04u: enemy_d_rex_lower_half_pick_check_player(s); break;
    default: break;
    }
}

void enemy_d_rex_lower_half_pick_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t spd = 0x0140u;
    prng_next(s);
    if ((s->a & 0x0Fu) < 0x04u) {
        spd = 0x0200u;
    }
    uint16_t partner = mmx_dp_r16(s, 0x35u);
    if ((mmx_wram_r16(s, partner + 0x27u) & 0x007Fu) < 0x0010u) {
        spd = (uint16_t)(spd + 0x0200u);
    }
    if (mmx_dp_r16(s, OBJ_X_POS) >= 0x1180u) {
        spd = (uint16_t)(0u - spd);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
}

void enemy_d_rex_lower_half_pick_wait_link(MmxState *s) {
    enemy_d_rex_lower_half_test_link_sub_state_0e(s);
    if (s->z) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    enemy_d_rex_lower_half_test_link_sub_state_0c(s);
    if (s->z) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        enemy_sound(s, 0x48u);
        mmx_dp_w8(s, 0x33u, 0x28u);
        set_a8(s, 0x28u);
        camera_shake_x_start(s);
    }
    object_apply_speed_x(s);
}

void enemy_d_rex_lower_half_pick_check_player(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) != 0u) {
        return;
    }
    if ((mmx_wram_r8(s, 0x0C2Fu) & 0x80u) != 0u) {
        return;
    }
    uint8_t tf = mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS);
    if ((tf & 0x03u) == 0u || (tf & 0x04u) != 0u) {
        return;
    }
    set_a8(s, 0x1Eu);
    player_set_sub_state_36(s);
}

void enemy_d_rex_lower_half_sub_sweep_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_d_rex_lower_half_sweep_init(s); break;
    case 0x02u: enemy_d_rex_lower_half_sweep_move_x(s); break;
    case 0x04u: enemy_d_rex_lower_half_sweep_end(s); break;
    default: break;
    }
}

void enemy_d_rex_lower_half_sweep_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t partner = mmx_dp_r16(s, 0x35u);
    uint16_t spd = (mmx_wram_r16(s, partner + 0x05u) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0100u : 0xFF00u;
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
}

void enemy_d_rex_lower_half_sweep_move_x(MmxState *s) {
    enemy_d_rex_lower_half_update_speed(s);
    if (!s->c) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
    object_apply_speed_x(s);
}

void enemy_d_rex_lower_half_sweep_end(MmxState *s) {
    uint16_t partner = mmx_dp_r16(s, 0x35u);
    mmx_dp_w8(s, OBJ_X_POS, mmx_wram_r8(s, partner + 0x05u));
    if (mmx_wram_r8(s, 0x1F3Fu) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void enemy_d_rex_lower_half_sub_rise_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_d_rex_lower_half_rise_init(s); break;
    case 0x02u: enemy_d_rex_lower_half_rise_step_1(s); break;
    case 0x04u: enemy_d_rex_lower_half_rise_step_2(s); break;
    case 0x06u: enemy_d_rex_lower_half_rise_hold(s); break;
    case 0x08u: enemy_d_rex_lower_half_rise_end(s); break;
    default: break;
    }
}

void enemy_d_rex_lower_half_rise_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t spd = (0x11C0u >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0180u : 0xFE80u;
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
}

void enemy_d_rex_lower_half_rise_step_1(MmxState *s) {
    uint16_t diff = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x11C0u);
    if ((diff & 0x8000u) != 0u) {
        diff = (uint16_t)(0u - diff);
    }
    if (diff < 0x0002u) {
        mmx_dp_w16(s, OBJ_X_POS, 0x11C0u);
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_wram_w8(s, 0x1F40u, (uint8_t)(mmx_wram_r8(s, 0x1F40u) | 0x40u));
        return;
    }
    object_apply_speed_x(s);
}

void enemy_d_rex_lower_half_rise_step_2(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F40u) == 0xC0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x33u, 0x78u);
    }
}

void enemy_d_rex_lower_half_rise_hold(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
    }
}

void enemy_d_rex_lower_half_rise_end(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F41u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void enemy_d_rex_lower_half_state_defeat_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_d_rex_lower_half_defeat_init(s); break;
    case 0x02u: enemy_d_rex_lower_half_defeat_shake(s); break;
    case 0x04u: enemy_d_rex_lower_half_defeat_restore_layers(s); break;
    case 0x06u: enemy_d_rex_lower_half_defeat_wait(s); break;
    default: break;
    }
}

void enemy_d_rex_lower_half_defeat_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(s, 0x33u, 0x30u);
}

void enemy_d_rex_lower_half_defeat_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x33u, 0xFFu);
    }
}

void enemy_d_rex_lower_half_defeat_shake(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x1Fu) == 0u) {
        set_a8(s, 0x20u);
        camera_shake_y_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFF0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x001Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x07u);
    object_spawn_effect_random(s);
}

void enemy_d_rex_lower_half_defeat_restore_layers(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Fu) != 0u) {
        mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x15u);
        object_delete_keep_record(s);
    }
}

void enemy_d_rex_lower_half_anchor_bg2(MmxState *s) {
    mmx_wram_w16(s, 0x1EAAu, mmx_wram_r16(s, 0x1E8Du));
    mmx_wram_w16(s, 0x1EACu, mmx_wram_r16(s, 0x1E90u));
    mmx_wram_w16(s, 0x1F2Eu, s->dp);
}

void enemy_d_rex_lower_half_spawn_partner(MmxState *s) {
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x61u);
        mmx_dp_w16(s, 0x35u, slot);
        mmx_wram_w16(s, slot + 0x37u, s->dp);
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
}

void enemy_d_rex_lower_half_check_player_contact(MmxState *s) {
    uint16_t saved_hb = mmx_dp_r16(s, OBJ_HITBOX);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD64Du);
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (s->c) {
        mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS,
            (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0xC0u));
        if ((mmx_wram_r16(s, WRAM_SCRATCH) & 0x8000u) != 0u) {
            mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS,
                (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) & (uint8_t)~0x40u));
        }
    }
    mmx_dp_w16(s, OBJ_HITBOX, saved_hb);
}

void enemy_d_rex_lower_half_test_link_sub_state_0e(MmxState *s) {
    uint16_t partner = mmx_dp_r16(s, 0x35u);
    s->z = (mmx_wram_r8(s, partner + 0x02u) == 0x0Eu);
}

void enemy_d_rex_lower_half_test_link_sub_state_0c(MmxState *s) {
    uint16_t partner = mmx_dp_r16(s, 0x35u);
    s->z = (mmx_wram_r8(s, partner + 0x02u) == 0x0Cu);
}

void enemy_d_rex_lower_half_update_speed(MmxState *s) {
    uint16_t partner = mmx_dp_r16(s, 0x35u);
    uint16_t diff = (uint16_t)(mmx_wram_r16(s, partner + 0x05u) - mmx_dp_r16(s, OBJ_X_POS));
    if ((diff & 0x8000u) != 0u) {
        diff = (uint16_t)(0u - diff);
    }
    s->c = (diff >= 0x0002u);
}

void enemy_d_rex_lower_half_damage_player(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) != 0u) {
        return;
    }
    if ((mmx_wram_r8(s, 0x0C06u) & 0x03u) != 0x03u) {
        return;
    }
    mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x06u);
    player_take_damage(s);
}

void enemy_d_rex_lower_half_test_link_sub_state_10(MmxState *s) {
    uint16_t partner = mmx_dp_r16(s, 0x35u);
    s->z = (mmx_wram_r8(s, partner + 0x02u) == 0x10u);
}
