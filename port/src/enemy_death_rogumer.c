#include "mmx_enemy.h"

static void enemy_death_rogumer_spawn_enemies_3c(MmxState *s) {
    for (int y = 1; y >= 0; y--) {
        enemy_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x3Cu);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCB0Eu + y)));
    }
}

void enemy_death_rogumer(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_death_rogumer_state_intro_dispatch(s); break;
    case 0x02u: enemy_death_rogumer_state_active(s); break;
    case 0x04u: enemy_death_rogumer_state_nop(s); break;
    default: break;
    }
}

void enemy_death_rogumer_state_intro_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_death_rogumer_intro_setup(s); break;
    case 0x02u: enemy_death_rogumer_intro_wait_slide_1(s); break;
    case 0x04u: enemy_death_rogumer_intro_wait_slide_2(s); break;
    default: break;
    }
}

void enemy_death_rogumer_intro_setup(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    set_a8(s, 0xFAu);
    camera_shake_x_start(s);
    enemy_sound(s, 0x18u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x11u);
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x1Eu);
    mmx_dp_w8(s, OBJ_X_SUB, 0x00u);
    mmx_dp_w8(s, OBJ_Y_SUB, 0x00u);
    mmx_dp_w16(s, 0x37u, 0xFFFFu);
    mmx_dp_w16(s, OBJ_X_POS, 0x1B80u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(s, OBJ_SPRITE_LIST, 0x0B20u);
    mmx_dp_w16(s, OBJ_ANIM_STEP, 0x0150u);
    mmx_wram_w16(s, 0x1F2Eu, s->dp);
    bg2_scroll_slide_in_long(s);
}

void enemy_death_rogumer_intro_wait_slide_1(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_wram_w16(s, 0x1E8Du, (uint16_t)(mmx_wram_r16(s, 0x1E8Du) + 0x0100u));
    bg2_scroll_slide_in_long(s);
}

void enemy_death_rogumer_intro_wait_slide_2(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_wram_w16(s, 0x1E8Du, (uint16_t)(mmx_wram_r16(s, 0x1E8Du) + 0xFF00u));
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x13u);
    bg2_scroll_stop_long(s);
    wram_inc8(s, 0x1E88u);
}

void enemy_death_rogumer_state_active(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
    mmx_dp_w8(s, 0x39u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x39u, 0x1Eu);
        if (mmx_dp_r16(s, OBJ_Y_POS) >= 0x0100u) {
            enemy_sound(s, 0x19u);
        }
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_death_rogumer_sub_wait(s); break;
    case 0x02u: enemy_death_rogumer_sub_move_y(s); break;
    case 0x04u: enemy_death_rogumer_sub_choose_action(s); break;
    case 0x06u: enemy_death_rogumer_sub_hold(s); break;
    case 0x08u: enemy_death_rogumer_sub_sync_parts(s); break;
    case 0x0Au: enemy_death_rogumer_sub_phase_dispatch(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_SUB_STATE) != 0x0Au && mmx_dp_r8(s, OBJ_SCREEN_FLAGS) >= 0x02u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x3Bu, 0x00u);
        mmx_dp_w8(s, 0x3Cu, 0x00u);
    }
    enemy_death_rogumer_clamp_offset(s);
    if ((mmx_wram_r16(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x0001u) == 0u) {
        uint16_t d = mmx_dp_r16(s, 0x37u);
        dp_add16(s, OBJ_Y_POS, d);
        mmx_dp_w16(s, 0x37u, (uint16_t)(0u - d));
    }
    mmx_wram_w16(s, 0x1EAAu, mmx_wram_r16(s, 0x1E8Du));
    mmx_wram_w16(s, 0x1EACu, mmx_wram_r16(s, 0x1E90u));
    mmx_wram_w16(s, 0x1F2Eu, s->dp);
}

void enemy_death_rogumer_sub_wait(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF80u);
}

void enemy_death_rogumer_sub_move_y(MmxState *s) {
    object_apply_speed_y(s);
    if (mmx_dp_r16(s, OBJ_Y_POS) >= 0x0140u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w16(s, 0x35u, 0x0078u);
    }
}

void enemy_death_rogumer_sub_choose_action(MmxState *s) {
    uint16_t spd = 0x0160u;
    if ((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFA0u) >= mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        spd = 0xFEA0u;
    }
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
    prng_next(s);
    uint16_t idx = (uint16_t)(s->a & 0x0006u);
    mmx_dp_w16(s, 0x33u, mmx_rom_r16(s, 0x86u, (uint16_t)(0xCB06u + idx)));
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    object_apply_speed_x(s);
}

void enemy_death_rogumer_sub_hold(MmxState *s) {
    uint16_t t1 = (uint16_t)(mmx_dp_r16(s, 0x33u) - 1u);
    mmx_dp_w16(s, 0x33u, t1);
    if (t1 == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        return;
    }
    uint16_t t2 = (uint16_t)(mmx_dp_r16(s, 0x35u) - 1u);
    mmx_dp_w16(s, 0x35u, t2);
    if (t2 == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        return;
    }
    object_apply_speed_x(s);
}

void enemy_death_rogumer_sub_sync_parts(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x11u);
    enemy_table_collect_same_type(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x1Au);
    if ((s->y & 0xFFu) != 0x04u) {
        enemy_table_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            wram_inc8(s, slot);
            mmx_wram_w8(s, slot + 0x0Au, 0x11u);
            mmx_wram_w8(s, slot + 0x0Bu, 0x80u);
            mmx_wram_w16(s, slot + 0x0Cu, s->dp);
            mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
            mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0030u));
        }
    }
    mmx_dp_w8(s, 0x35u, 0xF0u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
}

void enemy_death_rogumer_sub_phase_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_death_rogumer_phase_collect_parts(s); break;
    case 0x02u: enemy_death_rogumer_phase_clear_charge(s); break;
    case 0x04u: enemy_death_rogumer_phase_play_music(s); break;
    case 0x06u: enemy_death_rogumer_phase_load_gfx(s); break;
    case 0x08u: enemy_death_rogumer_phase_spawn_parts(s); break;
    case 0x0Au: enemy_death_rogumer_phase_wait_1(s); break;
    case 0x0Cu: enemy_death_rogumer_phase_move_y(s); break;
    case 0x0Eu: enemy_death_rogumer_phase_wait_2(s); break;
    case 0x10u: enemy_death_rogumer_phase_sfx(s); break;
    case 0x12u: enemy_death_rogumer_phase_spawn_drop(s); break;
    case 0x14u: enemy_death_rogumer_phase_step(s); break;
    case 0x16u: enemy_death_rogumer_phase_flash(s); break;
    case 0x18u: enemy_death_rogumer_phase_finish(s); break;
    default: break;
    }
    uint16_t child = mmx_dp_r16(s, 0x3Bu);
    if (child != 0u && mmx_dp_r16(s, OBJ_Y_POS) < 0x0100u) {
        mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, child + 0x05u));
    }
}

void enemy_death_rogumer_phase_collect_parts(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x11u);
    enemy_table_collect_same_type(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x1Au);
    if ((s->y & 0xFFu) == 0u) {
        mmx_dp_w8(s, OBJ_Y_SUB, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x02u);
    }
}

void enemy_death_rogumer_phase_clear_charge(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x04u);
    mmx_dp_w8(s, 0x3Au, 0x04u);
    mmx_wram_w8(s, 0x0C00u, 0x00u);
    mmx_wram_w8(s, 0x0C03u, 0x00u);
    set_a8(s, 0x17u);
    apu_queue_sound_long(s);
    s->y = (uint16_t)(0x0100u + mmx_wram_r8(s, 0x0BDBu));
    palette_load_set(s);
    mmx_wram_w8(s, 0x0C11u, 0x40u);
    player_set_sub_state_1e(s);
    s->y = 0x02u;
    set_a8(s, 0xF6u);
    apu_queue_command_long(s);
    mmx_dp_w8(s, 0x33u, 0x3Cu);
}

void enemy_death_rogumer_phase_play_music(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            set_a8(s, 0x23u);
            apu_play_song_long(s);
        }
    }
    uint16_t diff = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFF4Cu) - mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    uint16_t spd = ((diff & 0x8000u) != 0u) ? 0x0080u : 0xFF80u;
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
    uint16_t cam = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - 0x0020u);
    mmx_wram_w16(s, 0x1E5Eu, cam);
    mmx_wram_w16(s, 0x1E60u, cam);
}

void enemy_death_rogumer_phase_load_gfx(MmxState *s) {
    uint16_t d = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFF4Cu) - mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0x0008u);
    if (d < 0x0010u) {
        mmx_wram_w8(s, 0x1F08u, 0x08u);
        stage_gfx_load_task_start_long(s);
        mmx_dp_w8(s, 0x03u, 0x08u);
    }
    object_apply_speed_x(s);
}

void enemy_death_rogumer_phase_spawn_parts(MmxState *s) {
    if (mmx_wram_r8(s, 0x0040u) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x0Au);
    mmx_dp_w8(s, 0x33u, 0xE8u);
    mmx_dp_w8(s, 0x34u, 0x00u);
    enemy_death_rogumer_spawn_effect_death_rogumer_smoke(s);
    enemy_death_rogumer_spawn_part(s);
}

void enemy_death_rogumer_phase_wait_1(MmxState *s) {
    uint16_t t = (uint16_t)(mmx_dp_r16(s, 0x33u) - 1u);
    mmx_dp_w16(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0080u);
        mmx_dp_w16(s, 0x33u, 0x00B4u);
        mmx_dp_w8(s, 0x03u, 0x0Cu);
    }
}

void enemy_death_rogumer_phase_move_y(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Eu);
    }
    object_apply_speed_y(s);
}

void enemy_death_rogumer_phase_wait_2(MmxState *s) {
    uint16_t child = mmx_dp_r16(s, 0x3Bu);
    if ((mmx_wram_r8(s, child + 0x10u) & 0x40u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x10u);
        mmx_dp_w8(s, 0x33u, 0xB4u);
    }
}

void enemy_death_rogumer_phase_sfx(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x12u);
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0xFFu);
        enemy_sound(s, 0x18u);
        mmx_dp_w8(s, 0x33u, 0x5Au);
    }
}

void enemy_death_rogumer_phase_spawn_drop(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x14u);
        enemy_death_rogumer_spawn_effect_death_rogumer_smoke(s);
        uint16_t child = mmx_dp_r16(s, 0x3Bu);
        mmx_wram_w16(s, child + 0x0Cu, mmx_wram_r16(s, WRAM_SCRATCH));
    }
    object_apply_speed_y(s);
}

void enemy_death_rogumer_phase_step(MmxState *s) {
    uint16_t child = mmx_dp_r16(s, 0x3Bu);
    if ((mmx_wram_r8(s, child + 0x10u) & 0x02u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x16u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0080u);
        mmx_dp_w16(s, 0x33u, 0x00B4u);
    }
}

void enemy_death_rogumer_phase_flash(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x18u);
        mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
        mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
        mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
        mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x00u);
        effect_dialogue_window_spawn_long(s);
        enemy_death_rogumer_spawn_enemies_3c(s);
        return;
    }
    object_apply_speed_y(s);
}

void enemy_death_rogumer_phase_finish(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
}

void enemy_death_rogumer_state_nop(MmxState *s) {
    (void)s;
}

void enemy_death_rogumer_clamp_offset(MmxState *s) {
    if (mmx_dp_r8(s, 0x3Au) != 0u) {
        return;
    }
    uint16_t lim = (uint16_t)(mmx_wram_r16(s, 0x1E58u) + 0x0100u);
    mmx_wram_w16(s, WRAM_SCRATCH, lim);
    if ((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFC0u) >= lim) {
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(lim - 0xFFC1u));
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        return;
    }
    if ((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFF80u) < 0x1B00u) {
        mmx_dp_w16(s, OBJ_X_POS, 0x1B80u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    }
}

void enemy_death_rogumer_spawn_effect_death_rogumer_smoke(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Du);
        mmx_wram_w16(s, WRAM_SCRATCH, slot);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFE0u));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    }
}

void enemy_death_rogumer_spawn_part(MmxState *s) {
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x32u);
        mmx_dp_w16(s, 0x3Bu, slot);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFC0u));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x0Cu, mmx_wram_r16(s, WRAM_SCRATCH));
    }
}
