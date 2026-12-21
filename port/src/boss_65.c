#include "mmx_routines.h"

static void boss_65_p1_pick_idle(MmxState *s) {
    prng_next(s);
    mmx_dp_w8(s, OBJ_SUB_STATE, ((s->a & 0x0Fu) < 0x06u) ? 0x0Eu : 0x08u);
    mmx_dp_w8(s, 0x03u, 0x00u);
}

static void boss_65_p1_pick_attack(MmxState *s) {
    mmx_dp_w8(s, 0x3Du, 0x00u);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if (px < 0x0040u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t dx = (px >= ox) ? (uint16_t)(px - ox) : (uint16_t)(ox - px);
    uint8_t idx = (dx >= 0x0050u) ? 1u : 0u;
    idx = (uint8_t)((idx << 1) | ((0x00A8u >= mmx_wram_r16(s, WRAM_PLAYER_Y_POS)) ? 1u : 0u));
    mmx_dp_w8(s, 0x3Du, idx);
    uint8_t x = (uint8_t)(idx * 3u + 2u);
    uint8_t y = 2u;
    prng_next(s);
    uint8_t r = (uint8_t)(s->a & 0x0Fu);
    while (y != 0u) {
        uint8_t w = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD7A9u + x));
        if (r < w) {
            break;
        }
        r = (uint8_t)(r - w);
        x--;
        y--;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(y << 1));
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void boss_65_shake_timer(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
    mmx_dp_w8(s, 0x39u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x39u, 0xF0u);
        s->a = (s->a & 0xFF00u) | 0xF0u;
        camera_shake_x_start(s);
    }
}

void boss_65_spawn_effect_random(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x003Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x07u);
    object_spawn_effect_random(s);
}

void boss_65_state_wait_trigger(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_PLAYER_Y_POS) < 0x00C0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        player_freeze(s);
        mmx_wram_w16(s, 0x1E6Eu, 0x0000u);
        mmx_wram_w16(s, 0x1E68u, 0x0000u);
        s->a = (s->a & 0xFF00u) | 0xF6u;
        s->y = 0x03u;
        apu_queue_command_long(s);
        mmx_wram_w8(s, 0x1F49u, (uint8_t)(mmx_wram_r8(s, 0x1F49u) + 1u));
    }
    mmx_dp_w8(s, 0x27u, 0x00u);
}

void boss_65_door_wait_camera(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) == 0x0000u) {
        mmx_dp_w8(s, 0x33u, 0x1Eu);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_wram_w8(s, 0x1F49u, 0x00u);
    }
}

void boss_65_door_patch_1(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        s->a = s->a & 0xFF00u;
        tile_patch_apply(s);
        mmx_dp_w8(s, 0x33u, 0x10u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
}

void boss_65_door_patch_2(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        s->a = (s->a & 0xFF00u) | 0x01u;
        tile_patch_apply(s);
        mmx_dp_w8(s, 0x33u, 0x3Cu);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        player_unfreeze(s);
        player_set_sub_state_3a(s);
    }
}

void boss_65_door_spawn_effect(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) + 1u));
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x3Eu);
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, slot);
    mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
    mmx_dp_w16(s, OBJ_Y_POS, 0xFFE0u);
    mmx_dp_w16(s, OBJ_X_POS, 0x00D0u);
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    s->a = s->a & 0xFF00u;
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    s->a = (s->a & 0xFF00u) | 0x2Eu;
    apu_play_song_long(s);
}

void boss_65_state_door_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: boss_65_door_wait_camera(s); break;
    case 0x02u: boss_65_door_patch_1(s); break;
    case 0x04u: boss_65_door_patch_2(s); break;
    case 0x06u: boss_65_door_spawn_effect(s); break;
    default: break;
    }
}

void boss_65_velguarder_spawn(MmxState *s) {
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x26u);
    mmx_wram_w16(s, (uint32_t)slot + 0x05u, 0x00C0u);
    mmx_wram_w16(s, (uint32_t)slot + 0x08u, 0xFFFFu);
    mmx_dp_w16(s, OBJ_HITBOX, slot);
    mmx_dp_w16(s, OBJ_Y_POS, 0xFFEEu);
    mmx_dp_w16(s, 0x35u, 0xFFEEu);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xF000u);
    mmx_dp_w8(s, 0x37u, 0x0Cu);
    mmx_dp_w8(s, 0x38u, 0x0Cu);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
}

void boss_65_velguarder_wait(MmxState *s) {
    uint8_t c = mmx_dp_r8(s, 0x38u);
    if (c == 0u) {
        uint8_t n = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
        if (n == 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
            mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
            mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
            mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
            mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
            mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x12u);
            obj_1928_type_2a_spawn_long(s);
            object_update_visibility(s);
            return;
        }
        mmx_dp_w8(s, 0x38u, n);
        mmx_dp_w8(s, 0x37u, n);
        uint16_t delta = (uint16_t)(0u - ((uint16_t)n << 4));
        uint16_t ny = (uint16_t)(delta + mmx_dp_r16(s, OBJ_Y_POS));
        mmx_dp_w16(s, OBJ_Y_POS, ny);
        uint16_t link = mmx_dp_r16(s, OBJ_HITBOX);
        mmx_wram_w16(s, (uint32_t)link + 0x08u, (uint16_t)(ny + 0x0011u));
        object_update_visibility(s);
        return;
    }
    mmx_dp_w8(s, 0x38u, (uint8_t)(c - 1u));
    object_apply_speed_y(s);
    uint16_t link = mmx_dp_r16(s, OBJ_HITBOX);
    mmx_wram_w16(s, (uint32_t)link + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0011u));
    object_update_visibility(s);
}

void boss_65_velguarder_ascend_init(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        mmx_dp_w8(s, 0x33u, 0x0Eu);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x1000u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
    object_update_visibility(s);
}

void boss_65_velguarder_ascend(MmxState *s) {
    object_apply_speed_y(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_wram_w8(s, 0x1F3Fu, 0x01u);
        player_clear_sub_state(s);
    }
    object_update_visibility(s);
}

void boss_65_state_velguarder_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: boss_65_velguarder_spawn(s); break;
    case 0x02u: boss_65_velguarder_wait(s); break;
    case 0x04u: boss_65_velguarder_ascend_init(s); break;
    case 0x06u: boss_65_velguarder_ascend(s); break;
    default: break;
    }
}

void boss_65_state_phase1_prep(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Fu) == 0u) {
        s->a = (s->a & 0xFF00u) | 0xF6u;
        s->y = 0x03u;
        apu_queue_command_long(s);
        player_set_sub_state_3a(s);
        mmx_dp_w8(s, 0x33u, 0x78u);
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void boss_65_phase1_load_gfx(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_wram_w8(s, 0x1F08u, (uint8_t)(mmx_wram_r8(s, 0x1F08u) + 1u));
        stage_gfx_load_task_start_long(s);
        mmx_dp_w8(s, 0x33u, 0x14u);
        s->a = (s->a & 0xFF00u) | 0x23u;
        apu_play_song_long(s);
    }
}

void boss_65_phase1_wait_gfx(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w16(s, OBJ_Y_POS, 0xFFEEu);
        mmx_dp_w16(s, 0x35u, 0xFFEEu);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xF000u);
        mmx_dp_w8(s, 0x37u, 0x0Cu);
        mmx_dp_w8(s, 0x38u, 0x0Cu);
    }
}

void boss_65_phase1_appear(MmxState *s) {
    uint8_t c = mmx_dp_r8(s, 0x38u);
    if (c == 0u) {
        uint8_t n = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
        if (n == 0u) {
            mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
            mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
            mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
            mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
            mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x13u);
            obj_1928_type_2a_spawn_long(s);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
            object_update_visibility(s);
            return;
        }
        mmx_dp_w8(s, 0x37u, n);
        mmx_dp_w8(s, 0x38u, n);
        uint16_t delta = (uint16_t)(0u - ((uint16_t)n << 4));
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(delta + mmx_dp_r16(s, OBJ_Y_POS)));
        object_update_visibility(s);
        return;
    }
    mmx_dp_w8(s, 0x38u, (uint8_t)(c - 1u));
    object_apply_speed_y(s);
    object_update_visibility(s);
}

void boss_65_phase1_cloak_init(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        s->a = (s->a & 0xFF00u) | 0x02u;
        object_anim_start(s);
        mmx_wram_w16(s, 0x1F0Eu, s->dp);
        uint16_t link = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        mmx_wram_w8(s, (uint32_t)link + 1u, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
    }
    object_update_visibility(s);
}

void boss_65_phase1_cloak_anim(MmxState *s) {
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (af != 0u) {
        if ((af & 0x80u) != 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        } else {
            s->a = (s->a & 0xFF00u) | 0xA2u;
            apu_queue_sound_long(s);
        }
    }
    object_update_visibility(s);
}

void boss_65_phase1_fill_bar(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        s->a = (s->a & 0xFF00u) | 0x0Cu;
        apu_queue_sound_long(s);
        uint8_t hp = (uint8_t)((mmx_dp_r8(s, 0x27u) & 0x7Fu) + 1u);
        mmx_dp_w8(s, 0x27u, hp);
        if (hp >= 0x20u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
            mmx_dp_w8(s, 0x33u, 0x1Eu);
        }
    }
    mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) | 0x80u));
    object_update_visibility(s);
}

void boss_65_phase1_start_fight(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        s->a = (s->a & 0xFF00u) | 0x2Au;
        apu_play_song_long(s);
        s->a = (s->a & 0xFF00u) | 0x03u;
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        mmx_dp_w8(s, 0x35u, 0x00u);
        mmx_dp_w8(s, 0x36u, 0x00u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
        mmx_dp_w8(s, 0x26u, 0x0Au);
        player_clear_sub_state(s);
    }
    object_update_visibility(s);
}

void boss_65_state_phase1_intro_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: boss_65_phase1_load_gfx(s); break;
    case 0x02u: boss_65_phase1_wait_gfx(s); break;
    case 0x04u: boss_65_phase1_appear(s); break;
    case 0x06u: boss_65_phase1_cloak_init(s); break;
    case 0x08u: boss_65_phase1_cloak_anim(s); break;
    case 0x0Au: boss_65_phase1_fill_bar(s); break;
    case 0x0Cu: boss_65_phase1_start_fight(s); break;
    default: break;
    }
}

void boss_65_p1_slash_init(MmxState *s) {
    object_face_player(s);
    uint16_t off;
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0400u);
        off = 0x0030u;
    } else {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC00u);
        off = 0xFFD0u;
    }
    uint16_t target = (uint16_t)(off + mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t dist = (target >= ox) ? (uint16_t)(target - ox) : (uint16_t)(ox - target);
    dist >>= 2;
    mmx_dp_w8(s, 0x33u, (uint8_t)(dist & 0xFFu));
    s->a = (uint16_t)((dist & 0xFF00u) | 0x04u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x02u);
}

void boss_65_p1_slash_windup(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x36u, 0x04u);
    }
}

void boss_65_p1_slash_dash(MmxState *s) {
    object_apply_speed_x(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        boss_65_p1_pick_idle(s);
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD77Du);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        boss_65_p1_pick_idle(s);
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD7A1u);
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (s->c) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void boss_65_p1_sub_slash_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: boss_65_p1_slash_init(s); break;
    case 0x02u: boss_65_p1_slash_windup(s); break;
    case 0x04u: boss_65_p1_slash_dash(s); break;
    default: break;
    }
}

void boss_65_p1_jump_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (s->a & 0xFF00u) | 0x04u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x36u, 0x00u);
    object_face_player(s);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0600u : 0xFA00u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
}

void boss_65_p1_jump_windup(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        mmx_dp_w8(s, 0x36u, 0x04u);
    }
}

void boss_65_p1_jump_air(MmxState *s) {
    object_apply_speed(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD77Du);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x00C0u);
    }
}

void boss_65_p1_sub_jump_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: boss_65_p1_jump_init(s); break;
    case 0x02u: boss_65_p1_jump_windup(s); break;
    case 0x04u: boss_65_p1_jump_air(s); break;
    default: break;
    }
}

void boss_65_p1_sub_guard(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        object_face_player(s);
        s->a = (s->a & 0xFF00u) | 0x09u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x36u, 0x00u);
    }
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (af == 0u) {
        return;
    }
    if ((af & 0x80u) != 0u) {
        boss_65_p1_pick_idle(s);
        return;
    }
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x2Du);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, af);
        mmx_wram_w8(s, (uint32_t)slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0014u));
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
    }
}

void boss_65_p1_sub_recover(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (s->a & 0xFF00u) | 0x05u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x36u, 0x08u);
    }
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (af == 0u) {
        return;
    }
    if ((af & 0x80u) != 0u) {
        boss_65_p1_pick_idle(s);
        return;
    }
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x2Cu);
        mmx_wram_w8(s, (uint32_t)slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
    }
    s->a = (s->a & 0xFF00u) | 0x50u;
    apu_queue_sound_at_object_long(s);
}

void boss_65_p1_sub_turn_idle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (s->a & 0xFF00u) | 0x08u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x36u, 0x00u);
        mmx_dp_w8(s, 0x33u, 0x3Cu);
    }
    object_face_player(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        boss_65_p1_pick_attack(s);
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD7A5u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    enemy_test_player_shots(s);
    if (s->v) {
        s->a = (s->a & 0xFF00u) | 0x47u;
        apu_queue_sound_at_object_long(s);
    }
}

void boss_65_p1_wall_jump_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (s->a & 0xFF00u) | 0x06u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x36u, 0x08u);
}

void boss_65_p1_wall_jump_windup(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = (s->a & 0xFF00u) | 0x07u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x36u, 0x04u);
        uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
        bool neg = ((vx & 0x8000u) != 0u);
        uint16_t mag = neg ? (uint16_t)(0u - vx) : vx;
        mag = (uint16_t)(mag + 0x0080u);
        mmx_dp_w16(s, OBJ_X_SPEED, neg ? mag : (uint16_t)(0u - mag));
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
    }
}

void boss_65_p1_wall_jump_air(MmxState *s) {
    object_apply_speed(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD77Du);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
        if (oy >= 0x0040u && (uint16_t)(oy - 0x0018u) >= mmx_wram_r16(s, WRAM_PLAYER_Y_POS)) {
            mmx_dp_w8(s, 0x03u, 0x00u);
            return;
        }
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE80u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void boss_65_p1_sub_wall_jump_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: boss_65_p1_wall_jump_init(s); break;
    case 0x02u: boss_65_p1_wall_jump_windup(s); break;
    case 0x04u: boss_65_p1_wall_jump_air(s); break;
    default: break;
    }
}

void boss_65_p1_dive_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (s->a & 0xFF00u) | 0x06u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x36u, 0x08u);
}

void boss_65_p1_dive_windup(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        uint16_t vx = (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED));
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
        s->a = (vx & 0xFF00u) | 0x07u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x36u, 0x04u);
    }
}

void boss_65_p1_dive_air(MmxState *s) {
    object_apply_speed(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD77Du);
    object_collide_terrain(s);
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        boss_65_p1_pick_idle(s);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void boss_65_p1_sub_dive_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: boss_65_p1_dive_init(s); break;
    case 0x02u: boss_65_p1_dive_windup(s); break;
    case 0x04u: boss_65_p1_dive_air(s); break;
    default: break;
    }
}

void boss_65_p1_sub_beam_fire(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (s->a & 0xFF00u) | 0x03u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x36u, 0x00u);
        mmx_dp_w8(s, 0x33u, 0x28u);
    }
    object_face_player(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        boss_65_p1_pick_attack(s);
    }
}

void boss_65_state_phase1_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
    mmx_dp_w8(s, 0x30u, 0x00u);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: boss_65_p1_sub_slash_dispatch(s); break;
    case 0x02u: boss_65_p1_sub_jump_dispatch(s); break;
    case 0x04u: boss_65_p1_sub_guard(s); break;
    case 0x06u: boss_65_p1_sub_recover(s); break;
    case 0x08u: boss_65_p1_sub_turn_idle(s); break;
    case 0x0Au: boss_65_p1_sub_wall_jump_dispatch(s); break;
    case 0x0Cu: boss_65_p1_sub_dive_dispatch(s); break;
    case 0x0Eu: boss_65_p1_sub_beam_fire(s); break;
    default: break;
    }
    mmx_dp_w8(s, 0x28u, (mmx_dp_r8(s, 0x35u) == 0u) ? 0x12u : 0x05u);
    uint16_t hb = (uint16_t)(0xD787u + mmx_dp_r8(s, 0x36u));
    mmx_dp_w16(s, OBJ_HITBOX, hb);
    s->a = hb;
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        enemy_test_player_shots(s);
        if (!s->z) {
            if (s->n) {
                mmx_dp_w8(s, OBJ_STATE, 0x0Cu);
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                mmx_dp_w8(s, 0x03u, 0x00u);
                mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_INVULNERABLE) + 1u));
                mmx_wram_w8(s, 0x1F0Cu, (uint8_t)(mmx_wram_r8(s, 0x1F0Cu) + 1u));
                s->a = (s->a & 0xFF00u) | 0x0Au;
                object_anim_start(s);
                s->y = 0x01E8u;
                palette_load_set(s);
                mmx_dp_w8(s, 0x3Du, 0x00u);
                object_update_visibility(s);
                return;
            }
            mmx_dp_w8(s, 0x35u, 0x3Cu);
            s->a = (s->a & 0xFF00u) | 0x13u;
            apu_queue_sound_at_object_long(s);
        }
    }
    uint8_t inv = mmx_dp_r8(s, 0x35u);
    if (inv != 0u) {
        inv = (uint8_t)(inv - 1u);
        mmx_dp_w8(s, 0x35u, inv);
        if ((inv & 0x03u) == 0u) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
        }
    }
    enemy_contact_damage(s);
    mmx_dp_w8(s, 0x30u, 0x01u);
    object_update_visibility(s);
}

void boss_65_state_phase1_defeat(MmxState *s) {
    boss_defeat_step(s);
    if (s->n) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Eu);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        object_update_visibility(s);
        return;
    }
    if (mmx_dp_r8(s, 0x03u) < 0x14u) {
        object_update_visibility(s);
        return;
    }
    uint8_t d = mmx_dp_r8(s, 0x3Du);
    if ((d & 0x80u) != 0u) {
        object_update_visibility(s);
        return;
    }
    if (d == 0u) {
        mmx_dp_w8(s, 0x3Du, 0x01u);
        mmx_wram_w8(s, 0x1F08u, (uint8_t)(mmx_wram_r8(s, 0x1F08u) + 1u));
        stage_gfx_load_task_start_long(s);
        return;
    }
    if (mmx_wram_r8(s, 0x0040u) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_ANIM, 0x3Eu);
    s->a = (s->a & 0xFF00u) | 0x02u;
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_ATTR, 0x2Du);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w16(s, OBJ_X_POS, 0x0080u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x003Eu);
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x43u);
    mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, 0x00u);
    mmx_dp_w8(s, 0x3Du, 0x80u);
    mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
    mmx_wram_w16(s, 0x1F3Fu, 0x0000u);
    mmx_wram_w16(s, 0x1F41u, 0x0000u);
    mmx_wram_w16(s, 0x1F43u, 0x0000u);
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t e0 = s->x;
    mmx_wram_w8(s, e0, (uint8_t)(mmx_wram_r8(s, e0) + 1u));
    mmx_wram_w8(s, (uint32_t)e0 + 0x0Au, 0x6Bu);
    mmx_wram_w8(s, (uint32_t)e0 + 0x0Bu, 0x00u);
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t e1 = s->x;
    mmx_wram_w8(s, e1, (uint8_t)(mmx_wram_r8(s, e1) + 1u));
    mmx_wram_w8(s, (uint32_t)e1 + 0x0Au, 0x6Bu);
    mmx_wram_w8(s, (uint32_t)e1 + 0x0Bu, 0x80u);
}

void boss_65_p2_intro_music(MmxState *s) {
    mmx_wram_w8(s, 0x1F3Bu, (uint8_t)(mmx_wram_r8(s, 0x1F3Bu) + 1u));
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x08u);
    s->a = (s->a & 0xFF00u) | 0x2Fu;
    apu_play_song_long(s);
    mmx_wram_w8(s, 0x1F3Fu, 0x01u);
}

void boss_65_p2_intro_spawn_1(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Fu) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x43u);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, 0x80u);
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
        mmx_wram_w16(s, 0x1F0Eu, s->dp);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_wram_w8(s, 0x1F3Fu, 0x01u);
        mmx_dp_w8(s, 0x27u, 0x00u);
    }
}

void boss_65_p2_intro_spawn_2(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Fu) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x43u);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, 0x01u);
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
        mmx_wram_w8(s, 0x1F3Fu, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
}

void boss_65_p2_intro_wait(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Fu) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
    }
}

void boss_65_p2_intro_fill_bar(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        s->a = (s->a & 0xFF00u) | 0x0Cu;
        apu_queue_sound_long(s);
        uint8_t hp = (uint8_t)((mmx_dp_r8(s, 0x27u) & 0x7Fu) + 1u);
        mmx_dp_w8(s, 0x27u, hp);
        if (hp >= 0x20u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
            mmx_dp_w8(s, 0x33u, 0x1Eu);
        }
    }
    mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) | 0x80u));
}

void boss_65_p2_intro_start(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x10u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        s->a = (s->a & 0xFF00u) | 0x2Bu;
        apu_play_song_long(s);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0040u);
        mmx_dp_w8(s, 0x33u, 0x10u);
        mmx_wram_w8(s, 0x1F3Fu, 0x00u);
        mmx_dp_w8(s, 0x35u, 0x00u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        mmx_wram_w8(s, 0x1F43u, (uint8_t)(mmx_wram_r8(s, 0x1F43u) + 1u));
        mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
        mmx_dp_w8(s, 0x26u, 0x0Au);
        player_clear_sub_state(s);
        mmx_wram_w8(s, 0x1F3Bu, (uint8_t)(mmx_wram_r8(s, 0x1F3Bu) - 1u));
        mmx_wram_w8(s, 0x1F08u, (uint8_t)(mmx_wram_r8(s, 0x1F08u) + 1u));
    }
}

void boss_65_state_phase2_intro_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: boss_65_p2_intro_music(s); break;
    case 0x02u: boss_65_p2_intro_spawn_1(s); break;
    case 0x04u: boss_65_p2_intro_spawn_2(s); break;
    case 0x06u: boss_65_p2_intro_wait(s); break;
    case 0x08u: boss_65_p2_intro_fill_bar(s); break;
    case 0x0Au: boss_65_p2_intro_start(s); break;
    default: break;
    }
    object_update_visibility(s);
}

void boss_65_p2_sub_pick_attack(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t != 0u) {
        return;
    }
    prng_next(s);
    if ((s->a & 0x01u) != 0u) {
        prng_next(s);
        uint8_t idx = (uint8_t)(s->a & 0x01u);
        mmx_wram_w8(s, 0x1F40u + idx, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        return;
    }
    prng_next(s);
    mmx_dp_w8(s, 0x3Du, (uint8_t)(s->a & 0x40u));
    prng_next(s);
    if ((s->a & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x38u, 0x3Fu);
        mmx_dp_w8(s, 0x33u, 0x3Cu);
        mmx_wram_w8(s, 0x1F42u, 0x3Cu);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, 0x38u, 0x08u);
    mmx_dp_w8(s, 0x33u, 0x1Eu);
    mmx_wram_w8(s, 0x1F42u, 0x1Eu);
}

void boss_65_p2_sub_idle(MmxState *s) {
    if (mmx_wram_r16(s, 0x1F40u) == 0x0000u) {
        prng_next(s);
        mmx_dp_w8(s, 0x33u, (uint8_t)((s->a & 0x3Fu) + 0x10u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void boss_65_p2_sub_fire_left(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x33u, 0x10u);
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x31u);
    mmx_wram_w8(s, (uint32_t)slot + 0x11u, mmx_dp_r8(s, 0x3Du));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, mmx_dp_r8(s, 0x38u));
    mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0010u));
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, rem);
    if ((rem & 0x80u) != 0u) {
        prng_next(s);
        mmx_dp_w8(s, 0x33u, (uint8_t)((s->a & 0x3Fu) + 0x10u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void boss_65_p2_sub_fire_right(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x33u, 0x03u);
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x32u);
    mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, (uint8_t)(mmx_dp_r8(s, 0x38u) >> 1));
    mmx_wram_w8(s, (uint32_t)slot + 0x11u, mmx_dp_r8(s, 0x3Du));
    mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0018u));
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, rem);
    if ((rem & 0x80u) != 0u) {
        prng_next(s);
        mmx_dp_w8(s, 0x33u, (uint8_t)((s->a & 0x3Fu) + 0x10u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void boss_65_state_phase2_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
    mmx_dp_w8(s, 0x30u, 0x00u);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: boss_65_p2_sub_pick_attack(s); break;
    case 0x02u: boss_65_p2_sub_idle(s); break;
    case 0x04u: boss_65_p2_sub_fire_left(s); break;
    case 0x06u: boss_65_p2_sub_fire_right(s); break;
    default: break;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD79Du);
    mmx_dp_w8(s, 0x28u, (mmx_dp_r8(s, 0x35u) == 0u) ? 0x13u : 0x00u);
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        enemy_test_player_shots(s);
        if (!s->z) {
            if (s->n) {
                mmx_dp_w8(s, OBJ_STATE, 0x12u);
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                mmx_dp_w8(s, 0x03u, 0x00u);
                mmx_wram_w8(s, 0x1F3Fu, 0x80u);
                mmx_wram_w8(s, 0x1F40u, 0x00u);
                mmx_wram_w8(s, 0x1F41u, 0x00u);
                mmx_wram_w8(s, 0x1F42u, 0x00u);
                mmx_wram_w8(s, 0x1F43u, 0x00u);
                mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_INVULNERABLE) + 1u));
                mmx_wram_w8(s, 0x1F0Cu, (uint8_t)(mmx_wram_r8(s, 0x1F0Cu) + 1u));
                object_update_visibility(s);
                return;
            }
            mmx_dp_w8(s, 0x35u, 0x3Cu);
            s->a = (s->a & 0xFF00u) | 0x13u;
            apu_queue_sound_at_object_long(s);
        }
    }
    uint8_t inv = mmx_dp_r8(s, 0x35u);
    if (inv != 0u) {
        inv = (uint8_t)(inv - 1u);
        mmx_dp_w8(s, 0x35u, inv);
        if ((inv & 0x03u) == 0u) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
        }
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD793u);
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void boss_65_p2_defeat_freeze(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ACTIVE, 0xFFu);
    player_freeze(s);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_ENEMIES) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_ITEMS) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_1928) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_1D08) + 1u));
    mmx_wram_w8(s, WRAM_PALETTE_CYCLE_HOLD, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_CYCLE_HOLD) + 1u));
    mmx_wram_w8(s, 0x1F3Bu, (uint8_t)(mmx_wram_r8(s, 0x1F3Bu) + 1u));
    mmx_wram_w8(s, 0x1F31u, (uint8_t)(mmx_wram_r8(s, 0x1F31u) + 1u));
    mmx_dp_w8(s, 0x33u, 0x3Cu);
    s->a = (s->a & 0xFF00u) | 0xF6u;
    s->y = 0x03u;
    apu_queue_command_long(s);
    object_update_visibility(s);
}

void boss_65_p2_defeat_unfreeze(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        player_unfreeze(s);
        player_set_sub_state_1e(s);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS) - 1u));
        mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS) - 1u));
        mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_ENEMIES) - 1u));
        mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_ITEMS) - 1u));
        mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_1928) - 1u));
        mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_1D08) - 1u));
        mmx_wram_w8(s, WRAM_PALETTE_CYCLE_HOLD, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_CYCLE_HOLD) - 1u));
        mmx_dp_w8(s, 0x33u, 0x78u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x39u, 0xF0u);
        s->a = (s->a & 0xFF00u) | 0xF0u;
        camera_shake_x_start(s);
    }
    object_update_visibility(s);
}

void boss_65_p2_defeat_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xD793u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
    boss_65_shake_timer(s);
    boss_65_spawn_effect_random(s);
    object_update_visibility(s);
}

void boss_65_p2_defeat_fall_1(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
    }
    boss_65_shake_timer(s);
    boss_65_spawn_effect_random(s);
    object_update_visibility(s);
}

void boss_65_p2_defeat_fall_2(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, 0x33u, 0x3Cu);
    }
    boss_65_shake_timer(s);
    boss_65_spawn_effect_random(s);
    object_update_visibility(s);
}

void boss_65_p2_defeat_explode(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
        s->a = (s->a & 0xFF00u) | 0x21u;
        apu_queue_sound_long(s);
    }
    boss_65_shake_timer(s);
    boss_65_spawn_effect_random(s);
    object_update_visibility(s);
}

void boss_65_p2_defeat_spawn_flash(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Eu);
    mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
    mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
    mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x1Eu);
    obj_1928_type_2a_spawn_long(s);
    boss_65_spawn_effect_random(s);
    boss_65_shake_timer(s);
    object_update_visibility(s);
}

void boss_65_p2_defeat_set_progress(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x10u);
        mmx_wram_w8(s, WRAM_SIGMA_PROGRESS, 0x04u);
        mmx_wram_w8(s, WRAM_COLDATA_RED, 0x00u);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x00u);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x00u);
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x3Fu);
        mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x00u);
    }
    boss_65_shake_timer(s);
    boss_65_spawn_effect_random(s);
    object_update_visibility(s);
}

void boss_65_p2_defeat_fade_out(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        uint8_t r = mmx_wram_r8(s, WRAM_COLDATA_RED);
        if (r != 0x1Fu) {
            r = (uint8_t)(r + 1u);
            mmx_wram_w8(s, WRAM_COLDATA_RED, r);
            mmx_wram_w8(s, WRAM_COLDATA_GREEN, r);
            mmx_wram_w8(s, WRAM_COLDATA_BLUE, r);
            if (r == 0x18u) {
                player_set_sub_state_34(s);
            }
        }
    }
    boss_65_spawn_effect_random(s);
    boss_65_shake_timer(s);
    object_update_visibility(s);
}

void boss_65_state_phase2_defeat_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: boss_65_p2_defeat_freeze(s); break;
    case 0x02u: boss_65_p2_defeat_unfreeze(s); break;
    case 0x04u: boss_65_p2_defeat_wait(s); break;
    case 0x06u: boss_65_p2_defeat_fall_1(s); break;
    case 0x08u: boss_65_p2_defeat_fall_2(s); break;
    case 0x0Au: boss_65_p2_defeat_explode(s); break;
    case 0x0Cu: boss_65_p2_defeat_spawn_flash(s); break;
    case 0x0Eu: boss_65_p2_defeat_set_progress(s); break;
    case 0x10u: boss_65_p2_defeat_fade_out(s); break;
    default: break;
    }
}

void boss_65(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: boss_65_state_wait_trigger(s); break;
    case 0x02u: boss_65_state_door_dispatch(s); break;
    case 0x04u: boss_65_state_velguarder_dispatch(s); break;
    case 0x06u: boss_65_state_phase1_prep(s); break;
    case 0x08u: boss_65_state_phase1_intro_dispatch(s); break;
    case 0x0Au: boss_65_state_phase1_active(s); break;
    case 0x0Cu: boss_65_state_phase1_defeat(s); break;
    case 0x0Eu: boss_65_state_phase2_intro_dispatch(s); break;
    case 0x10u: boss_65_state_phase2_active(s); break;
    case 0x12u: boss_65_state_phase2_defeat_dispatch(s); break;
    default: break;
    }
}
