#include "mmx_routines.h"

static void enemy_zero_hideout_spawn_effect_zero_scene_prop(MmxState *s) {
    obj_list_1928_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x42u);
    }
}

void enemy_zero_hideout_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x10u, 0x51u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x30u, 0x06u);
    mmx_dp_w8(s, 0x33u, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x7Fu);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, OBJ_FRAME, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD7BDu);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA96Eu);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    mmx_dp_w16(s, OBJ_X_POS, 0x0880u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0500u);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, OBJ_PARAM));
    if (mmx_wram_r8(s, 0x1F7Du) == 0x02u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Eu);
    }
}

void enemy_zero_hideout_appear_sfx(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xF800u);
    s->a = 0x0Eu;
    apu_queue_sound_at_object_long(s);
    s->a = 0x0Eu;
    object_anim_start(s);
}

void enemy_zero_hideout_appear_rise(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = 0x0Du;
        object_anim_start(s);
    }
    object_apply_speed_y(s);
}

void enemy_zero_hideout_appear_end(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_zero_hideout_sub_appear_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_zero_hideout_appear_sfx(s); break;
        case 0x02u: enemy_zero_hideout_appear_rise(s); break;
        case 0x04u: enemy_zero_hideout_appear_end(s); break;
        default: break;
    }
}

void enemy_zero_hideout_dialog_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x3Cu, mmx_wram_r8(s, 0x1F3Du));
    s->a = 0x02u;
    object_anim_start(s);
    mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
    mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
    mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x15u);
    effect_dialogue_window_spawn_long(s);
    s->a = 0x08u;
    enemy_spawn_enemy_dialogue_portrait_long(s);
}

void enemy_zero_hideout_dialog_anim(MmxState *s) {
    uint8_t st = mmx_wram_r8(s, 0x1F3Cu);
    if (st != 0u) {
        if (st == 0x02u) {
            mmx_dp_w8(s, 0x03u, 0x04u);
            s->a = 0x01u;
            object_anim_start(s);
            return;
        }
        uint8_t cur = mmx_wram_r8(s, 0x1F3Du);
        uint8_t prev = mmx_dp_r8(s, 0x3Cu);
        if (cur != prev) {
            s->a = (prev == 0u) ? 0x01u : 0x02u;
            object_anim_start(s);
        }
        object_anim_advance(s);
    }
    mmx_dp_w8(s, 0x3Cu, mmx_wram_r8(s, 0x1F3Du));
}

void enemy_zero_hideout_dialog_end(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void enemy_zero_hideout_sub_dialog_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_zero_hideout_dialog_init(s); break;
        case 0x02u: enemy_zero_hideout_dialog_anim(s); break;
        case 0x04u: enemy_zero_hideout_dialog_end(s); break;
        default: break;
    }
}

void enemy_zero_hideout_dash_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0400u);
    dp_set_bits(s, 0x3Bu, 0x20u);
    mmx_dp_w8(s, 0x34u, 0x50u);
    s->a = 0x01u;
    object_anim_start(s);
}

void enemy_zero_hideout_dash_windup(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = 0x00u;
        object_anim_start(s);
    }
}

void enemy_zero_hideout_dash_move(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_X_POS) >= 0x0910u) {
        player_clear_sub_state(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void enemy_zero_hideout_sub_dash_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_zero_hideout_dash_init(s); break;
        case 0x02u: enemy_zero_hideout_dash_windup(s); break;
        case 0x04u: enemy_zero_hideout_dash_move(s); break;
        default: break;
    }
}

void enemy_zero_hideout_wait_player_set_state(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F7Du) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_X_POS, 0x0A80u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    s->y = 0x02u;
    s->a = 0xF6u;
    apu_queue_command_long(s);
    mmx_dp_w8(s, 0x34u, 0x01u);
    mmx_dp_w8(s, 0x36u, 0xB4u);
    player_set_sub_state_1e(s);
}

void enemy_zero_hideout_wait_player_check_x(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= 0x0900u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void enemy_zero_hideout_wait_player_release(MmxState *s) {
    uint8_t t36 = mmx_dp_r8(s, 0x36u);
    if (t36 != 0u) {
        t36 = (uint8_t)(t36 - 1u);
        mmx_dp_w8(s, 0x36u, t36);
        if (t36 == 0u) {
            player_clear_sub_state(s);
        }
    }
    uint8_t t34 = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t34);
    if (t34 == 0u) {
        uint8_t idx = mmx_dp_r8(s, 0x35u);
        uint8_t sfx = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD7C7u + idx));
        if (sfx == 0xFFu) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            return;
        }
        s->a = sfx;
        apu_queue_sound_at_object_long(s);
        mmx_dp_w8(s, 0x34u, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD7C8u + idx)));
        mmx_dp_w8(s, 0x35u, (uint8_t)(idx + 2u));
    }
}

void enemy_zero_hideout_sub_wait_player_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_zero_hideout_wait_player_set_state(s); break;
        case 0x02u: enemy_zero_hideout_wait_player_check_x(s); break;
        case 0x04u: enemy_zero_hideout_wait_player_release(s); break;
        default: break;
    }
}

void enemy_zero_hideout_cage_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_X_POS, 0x0B60u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x058Eu);
    mmx_dp_w8(s, 0x33u, 0x00u);
    if (mmx_wram_r8(s, 0x1F7Du) == 0x01u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = 0x0511u;
        object_anim_start(s);
        object_anim_advance(s);
        return;
    }
    s->a = 0x0511u;
    object_anim_start(s);
}

void enemy_zero_hideout_cage_wait(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Cu) == 0x03u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void enemy_zero_hideout_cage_anim(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Cu) == 0x04u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = 0x11u;
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void enemy_zero_hideout_cage_end(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F40u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void enemy_zero_hideout_sub_cage_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_zero_hideout_cage_init(s); break;
        case 0x02u: enemy_zero_hideout_cage_wait(s); break;
        case 0x04u: enemy_zero_hideout_cage_anim(s); break;
        case 0x06u: enemy_zero_hideout_cage_end(s); break;
        default: break;
    }
}

void enemy_zero_hideout_sac_play_music(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0588u);
    s->a = 0x25u;
    apu_play_song_long(s);
    s->a = 0x06u;
    object_anim_start(s);
}

void enemy_zero_hideout_sac_anim_wait(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFF80u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0674u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    }
    object_anim_advance(s);
}

void enemy_zero_hideout_sac_jump(MmxState *s) {
    object_apply_accel_down_left(s);
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = 0x07u;
        object_anim_start(s);
    }
}

void enemy_zero_hideout_sac_grab(MmxState *s) {
    if (0x0570u < mmx_dp_r16(s, OBJ_Y_POS)) {
        mmx_dp_w16(s, OBJ_Y_POS, 0x0570u);
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, 0x3Cu, mmx_wram_r8(s, 0x1F3Du));
        s->a = 0x0508u;
        object_anim_start(s);
        mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
        mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
        mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
        mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x14u);
        effect_dialogue_window_spawn_long(s);
        s->a = 0x05u;
        enemy_spawn_enemy_dialogue_portrait_long(s);
    }
    object_apply_accel_down_left(s);
}

void enemy_zero_hideout_sac_charge(MmxState *s) {
    uint8_t st = mmx_wram_r8(s, 0x1F3Cu);
    if (st != 0u) {
        if (st == 0x02u) {
            mmx_dp_w8(s, 0x03u, 0x0Au);
            s->a = 0x0Fu;
            object_anim_start(s);
            return;
        }
        uint8_t cur = mmx_wram_r8(s, 0x1F3Du);
        uint8_t prev = mmx_dp_r8(s, 0x3Cu);
        if (cur != prev) {
            s->a = (prev == 0u) ? 0x0Fu : 0x08u;
            object_anim_start(s);
        }
        object_anim_advance(s);
    }
    mmx_dp_w8(s, 0x3Cu, mmx_wram_r8(s, 0x1F3Du));
}

void enemy_zero_hideout_sac_sfx(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        s->y = 0x03u;
        s->a = 0xF6u;
        apu_queue_command_long(s);
        mmx_dp_w8(s, 0x34u, 0x78u);
        s->a = 0x03u;
        apu_queue_sound_at_object_long(s);
        s->a = 0x09u;
        object_anim_start(s);
    }
}

void enemy_zero_hideout_sac_end(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_zero_hideout_sub_sac_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_zero_hideout_sac_play_music(s); break;
        case 0x02u: enemy_zero_hideout_sac_anim_wait(s); break;
        case 0x04u: enemy_zero_hideout_sac_jump(s); break;
        case 0x06u: enemy_zero_hideout_sac_grab(s); break;
        case 0x08u: enemy_zero_hideout_sac_charge(s); break;
        case 0x0Au: enemy_zero_hideout_sac_sfx(s); break;
        case 0x0Cu: enemy_zero_hideout_sac_end(s); break;
        default: break;
    }
}

void enemy_zero_hideout_explode_stop_music(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->y = 0x02u;
    s->a = 0xF6u;
    apu_queue_command_long(s);
    mmx_dp_w8(s, 0x34u, 0xFFu);
}

void enemy_zero_hideout_explode_shake(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x1Fu) == 0u) {
        s->a = 0x20u;
        camera_shake_y_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFF0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x001Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x03u);
    object_spawn_effect_random(s);
    object_anim_advance(s);
}

void enemy_zero_hideout_explode_clear_table(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x06u);
    for (uint16_t i = 0u; i <= 0x06u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD526u + i)));
    }
    for (uint16_t i = 0u; i <= 0x09u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD52Du + i)));
    }
    table_7fd000_clear(s);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x3Fu);
    mmx_wram_w8(s, WRAM_COLDATA_RED, 0x00u);
    mmx_dp_w8(s, 0x3Du, 0x01u);
    table_7fd000_spread_from_middle(s);
    mmx_dp_w8(s, 0x34u, 0xC0u);
}

void enemy_zero_hideout_explode_bursts(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        uint8_t c = mmx_dp_r8(s, 0x3Du);
        if (c != 0x1Fu) {
            mmx_dp_w8(s, 0x3Du, (uint8_t)(c + 1u));
        }
    }
    if (mmx_dp_r8(s, 0x34u) == 0xB0u) {
        s->a = 0x21u;
        apu_queue_sound_at_object_long(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        mmx_wram_w8(s, WRAM_COLDATA_RED, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x1Fu);
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x00u);
        s->a = 0x23u;
        apu_play_song_long(s);
        s->y = 0x03u;
        s->a = 0xF5u;
        apu_queue_command_long(s);
        mmx_wram_w8(s, 0x1F08u, 0x0Au);
        stage_gfx_load_task_start_long(s);
        return;
    }
    if (t >= 0xB0u) {
        table_7fd000_spread_from_middle(s);
        return;
    }
    if (t == 0xAFu) {
        s->a = 0x0Bu;
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0200u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0010u);
    }
    object_apply_accel_down_left(s);
    table_7fd000_spread_8_from_middle(s);
}

void enemy_zero_hideout_explode_fade(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        mmx_wram_w8(s, WRAM_COLDATA_RED, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_RED) - 1u));
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_GREEN) - 1u));
        uint8_t b = (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_BLUE) - 1u);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, b);
        if (b == 0u) {
            mmx_dp_w8(s, 0x03u, 0x0Au);
        }
    }
}

void enemy_zero_hideout_explode_next(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Eu);
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void enemy_zero_hideout_explode_spawn_69(MmxState *s) {
    if (mmx_wram_r8(s, 0x0040u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        wram_inc8(s, 0x1F42u);
        enemy_zero_hideout_spawn_enemy_vile(s);
    }
}

void enemy_zero_hideout_sub_explode_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_zero_hideout_explode_stop_music(s); break;
        case 0x02u: enemy_zero_hideout_explode_shake(s); break;
        case 0x04u: enemy_zero_hideout_explode_clear_table(s); break;
        case 0x06u: enemy_zero_hideout_explode_bursts(s); break;
        case 0x08u: enemy_zero_hideout_explode_fade(s); break;
        case 0x0Au: enemy_zero_hideout_explode_next(s); break;
        case 0x0Cu: enemy_zero_hideout_explode_spawn_69(s); break;
        default: break;
    }
}

void enemy_zero_hideout_aftermath_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x33u, 0x00u);
    dp_set_bits(s, 0x3Bu, 0x20u);
    mmx_dp_w16(s, OBJ_X_POS, 0x0BE4u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x05A7u);
    s->a = 0x050Au;
    object_anim_start(s);
}

void enemy_zero_hideout_aftermath_wait_player(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= 0x0BB8u) {
        s->a = 0x26u;
        apu_play_song_long(s);
        player_set_sub_state_1e(s);
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_wram_w8(s, 0x1F31u, 0x04u);
        mmx_wram_w8(s, 0x1F3Bu, 0x04u);
        mmx_wram_w8(s, 0x1F49u, 0x04u);
        mmx_wram_w8(s, WRAM_PLAYER_WEAPON, 0x00u);
        mmx_wram_w8(s, 0x1F12u, 0x04u);
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_LIMIT, 0x03u);
        s->x = 0x30u;
        s->y = 0x40u;
        palette_load_set_at(s);
        player_shots_cancel(s);
        mmx_wram_w8(s, 0x0BB6u, 0x01u);
        s->y = 0x0100u;
        palette_load_set(s);
        mmx_wram_w16(s, 0x1E5Eu, 0x0B38u);
        s->a = 0x0Bu;
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void enemy_zero_hideout_aftermath_player_pose(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_wram_w8(s, 0x1F49u, 0x00u);
        player_set_sub_state_3c(s);
    }
}

void enemy_zero_hideout_aftermath_dialog(MmxState *s) {
    if (mmx_wram_r16(s, 0x1E56u) == mmx_wram_r16(s, 0x1E5Eu)) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, 0x3Cu, mmx_wram_r8(s, 0x1F3Du));
        mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
        mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
        mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
        uint8_t msg = ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x02u) != 0u) ? 0x1Cu : 0x1Du;
        mmx_wram_w8(s, WRAM_SCRATCH + 8u, msg);
        effect_dialogue_window_spawn_long(s);
        s->a = 0x06u;
        enemy_spawn_enemy_dialogue_portrait_long(s);
    }
}

void enemy_zero_hideout_aftermath_anim(MmxState *s) {
    uint8_t st = mmx_wram_r8(s, 0x1F3Cu);
    if (st != 0u) {
        if (st == 0x02u) {
            mmx_dp_w8(s, 0x03u, 0x0Au);
            s->a = 0x0Cu;
            object_anim_start(s);
            return;
        }
        uint8_t cur = mmx_wram_r8(s, 0x1F3Du);
        uint8_t prev = mmx_dp_r8(s, 0x3Cu);
        if (cur != prev) {
            s->a = (prev == 0u) ? 0x0Au : 0x0Bu;
            object_anim_start(s);
        }
        object_anim_advance(s);
    }
    mmx_dp_w8(s, 0x3Cu, mmx_wram_r8(s, 0x1F3Du));
}

void enemy_zero_hideout_aftermath_fade_music(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        s->y = 0x03u;
        s->a = 0xF6u;
        apu_queue_command_long(s);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        enemy_zero_hideout_spawn_effect_zero_scene_prop(s);
        return;
    }
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        mmx_wram_w8(s, 0x1F3Bu, 0x01u);
        mmx_wram_w8(s, 0x1F31u, 0x01u);
        object_anim_advance(s);
    }
}

void enemy_zero_hideout_aftermath_grant_buster(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        if ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x02u) != 0u) {
            player_clear_sub_state(s);
            mmx_wram_w8(s, 0x1F31u, 0x00u);
            mmx_wram_w8(s, 0x1F3Bu, 0x00u);
        } else {
            mmx_wram_w8(s, WRAM_UPGRADE_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) | 0x02u));
            wram_inc8(s, WRAM_OBJ_LIST_0C38);
            mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 10u, 0x00u);
            mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 11u, 0x00u);
            mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 1u, 0x00u);
            mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 16u, 0x5Du);
            player_set_sub_state_40(s);
        }
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        s->a = 0x1Au;
        apu_play_song_long(s);
        s->a = 0xF5u;
        apu_queue_command_long(s);
        mmx_wram_w8(s, 0x1F7Du, 0x03u);
        mmx_wram_w8(s, WRAM_CHECKPOINT, 0x02u);
    }
}

void enemy_zero_hideout_sub_aftermath_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_zero_hideout_aftermath_init(s); break;
        case 0x02u: enemy_zero_hideout_aftermath_wait_player(s); break;
        case 0x04u: enemy_zero_hideout_aftermath_player_pose(s); break;
        case 0x06u: enemy_zero_hideout_aftermath_dialog(s); break;
        case 0x08u: enemy_zero_hideout_aftermath_anim(s); break;
        case 0x0Au: enemy_zero_hideout_aftermath_fade_music(s); break;
        case 0x0Cu: enemy_zero_hideout_aftermath_grant_buster(s); break;
        default: break;
    }
}

void enemy_zero_hideout_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_zero_hideout_sub_appear_dispatch(s); break;
        case 0x02u: enemy_zero_hideout_sub_dialog_dispatch(s); break;
        case 0x04u: enemy_zero_hideout_sub_dash_dispatch(s); break;
        case 0x06u: enemy_zero_hideout_sub_wait_player_dispatch(s); break;
        case 0x08u: enemy_zero_hideout_sub_cage_dispatch(s); break;
        case 0x0Au: enemy_zero_hideout_sub_sac_dispatch(s); break;
        case 0x0Cu: enemy_zero_hideout_sub_explode_dispatch(s); break;
        case 0x0Eu: enemy_zero_hideout_sub_aftermath_dispatch(s); break;
        default: break;
    }
    if ((mmx_dp_r8(s, 0x3Bu) & 0x20u) == 0u) {
        object_collide_terrain(s);
    }
    object_update_visibility(s);
}

void enemy_zero_hideout_aftermath_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void enemy_zero_hideout(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_zero_hideout_state_init(s); break;
        case 0x02u: enemy_zero_hideout_state_active(s); break;
        case 0x04u: enemy_zero_hideout_aftermath_delete(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, 0x33u)));
}
