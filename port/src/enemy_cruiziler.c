#include "mmx_routines.h"

void object_carry_player(MmxState *s) {
    uint16_t dx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_dp_r16(s, OBJ_PREV_X));
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(dx + mmx_wram_r16(s, WRAM_PLAYER_X_POS)));
    uint16_t dy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_dp_r16(s, OBJ_PREV_Y));
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(dy + mmx_wram_r16(s, WRAM_PLAYER_Y_POS)));
}

static void enemy_cruiziler_spawn_debris(MmxState *s) {
    for (int32_t y = 0x1E; y >= 0; y -= 2) {
        obj_list_1928_find_free(s);
        if ((s->a & 0xFFu) != 0u) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        prng_next(s);
        uint8_t r = (uint8_t)(s->a & 0x0Fu);
        mmx_wram_w16(s, WRAM_SCRATCH, r);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)((r & 0x03u) + 0x2Au));
        mmx_wram_w8(s, slot + 0x11u, 0x30u);
        uint16_t off = mmx_rom_r16(s, 0x06u, (uint16_t)(0xCDBAu + (uint16_t)y));
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(off + mmx_dp_r16(s, OBJ_X_POS) + r));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0040u));
        mmx_wram_w16(s, slot + 0x1Au, (uint16_t)(off << 3));
        prng_next(s);
        uint16_t vy = (uint16_t)((((uint16_t)(s->a & 0xFFu) << 8) & 0x0180u) + 0x0100u);
        mmx_wram_w16(s, slot + 0x1Cu, vy);
        mmx_wram_w16(s, slot + 0x1Eu, 0x0030u);
    }
}

void enemy_cruiziler_set_hitbox(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, 0xCDA4u);
}

void enemy_cruiziler_mark_player_contact(MmxState *s) {
    uint16_t saved = mmx_dp_r16(s, OBJ_HITBOX);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD96u);
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (s->c) {
        uint8_t f = (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0xC0u);
        if ((mmx_wram_r16(s, WRAM_SCRATCH) & 0x8000u) != 0u) {
            f &= (uint8_t)~0x40u;
        }
        mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, f);
    }
    mmx_dp_w16(s, OBJ_HITBOX, saved);
}

void enemy_cruiziler_bob(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM) == 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) - 1u);
        mmx_dp_w8(s, OBJ_ANIM_FLAGS, t);
        if (t == 0u) {
            mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x41u);
            mmx_dp_w8(s, OBJ_ANIM, 0x01u);
            mmx_dp_w16(s, OBJ_Y_SPEED, 0xFFC0u);
        }
        object_apply_accel_down_left(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) - 1u);
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x41u);
        mmx_dp_w8(s, OBJ_ANIM, 0x00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0040u);
    }
    object_apply_accel_up_left(s);
}

void enemy_cruiziler_detach_bg2(MmxState *s) {
    if (mmx_dp_r8(s, 0x10u) != 0u) {
        mmx_wram_w16(s, 0x1EAAu, mmx_wram_r16(s, WRAM_BG2_CAMERA_X));
        mmx_wram_w16(s, 0x1EACu, mmx_wram_r16(s, WRAM_BG2_CAMERA_Y));
        mmx_wram_w16(s, 0x1F2Eu, s->dp);
    }
}

void enemy_cruiziler_spawn_effect_splash(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x0Cu);
        mmx_wram_w8(s, slot + 0x0Bu, 0x03u);
        prng_next(s);
        uint16_t rx = (uint16_t)(s->a & 0x007Fu);
        mmx_wram_w16(s, WRAM_SCRATCH, rx);
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFC0u + rx));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0040u));
    }
}

void enemy_cruiziler_spawn_effect_cruiziler_core(MmxState *s) {
    for (int32_t y = 1; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if ((s->a & 0xFFu) != 0u) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x26u);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)y);
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
    }
}

void enemy_cruiziler_spawn_enemy_sky_claw(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x34u, 0x78u);
    enemy_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x49u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x81u);
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0014u));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
}

void enemy_cruiziler_spawn_mines(MmxState *s) {
    for (int32_t y = 5; y >= 0; y--) {
        if (mmx_wram_r8(s, 0x1F3Fu + (uint32_t)y) != 0u) {
            continue;
        }
        enemy_table_find_free(s);
        if ((s->a & 0xFFu) != 0u) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x4Bu);
        mmx_wram_w8(s, 0x1F3Fu + (uint32_t)y, 0x4Bu);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)y);
        uint16_t idx = (uint16_t)((uint16_t)y << 2);
        mmx_wram_w16(s, slot + 0x05u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCDDAu + idx)));
        mmx_wram_w16(s, slot + 0x08u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCDDCu + idx)));
    }
}

void enemy_cruiziler_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x10u, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x40u);
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x08u);
    mmx_dp_w8(s, OBJ_ATTR, 0x00u);
    mmx_dp_w8(s, OBJ_FRAME, 0x00u);
    uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, OBJ_PARAM) << 2);
    mmx_dp_w16(s, OBJ_X_POS, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCDAEu + idx)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCDB0u + idx)));
    mmx_dp_w16(s, OBJ_SPRITE_LIST, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCDB2u + idx)));
    mmx_dp_w16(s, OBJ_ANIM_STEP, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCDB4u + idx)));
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0040u);
    enemy_cruiziler_spawn_effect_cruiziler_core(s);
    palette_save_row_1_by_param(s);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x01u);
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x41u);
    mmx_dp_w8(s, OBJ_ANIM, 0x00u);
}

void enemy_cruiziler_state_active(MmxState *s) {
    mmx_dp_w8(s, 0x30u, 0x00u);
    object_test_out_of_range(s);
    if (s->c) {
        mmx_dp_w8(s, 0x30u, 0x01u);
    }
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    enemy_cruiziler_spawn_enemy_sky_claw(s);
    enemy_cruiziler_spawn_mines(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD7Au);
    object_solid_push_player(s);
    enemy_cruiziler_mark_player_contact(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD8Eu);
    object_solid_push_player(s);
    enemy_cruiziler_mark_player_contact(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD9Au);
    object_solid_push_player(s);
    enemy_cruiziler_mark_player_contact(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD92u);
    object_solid_push_player(s);
    enemy_cruiziler_mark_player_contact(s);
    enemy_cruiziler_bob(s);
    enemy_cruiziler_detach_bg2(s);
    if (mmx_dp_r8(s, 0x2Cu) != 0u) {
        object_carry_player(s);
    }
    if (mmx_dp_r8(s, OBJ_FRAME) != 0u) {
        mmx_dp_w8(s, OBJ_FRAME, 0x00u);
        palette_restore_row_1_by_param(s);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD8Eu);
    enemy_test_player_shots(s);
    uint8_t hit = get_a8(s);
    if (hit != 0u) {
        if ((hit & 0x80u) != 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            mmx_dp_w8(s, 0x27u, 0x00u);
            return;
        }
        dp_inc8(s, OBJ_FRAME);
        palette_copy_row_8_to_1_while_alive(s);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD7Au);
}

void enemy_cruiziler_sub_crash_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x08u);
    s->a = 0x21u;
    apu_queue_sound_at_object_long(s);
    mmx_dp_w8(s, 0x33u, 0x14u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, 0x35u, 0x3Cu);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
}

void enemy_cruiziler_sub_crash_fall(MmxState *s) {
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(0xFC00u - vy) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFC00u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFA0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0x0000u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x007Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x003Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x07u);
    object_spawn_effect_random(s);
    uint8_t t = mmx_dp_r8(s, 0x35u);
    if (t != 0u) {
        t = (uint8_t)(t - 1u);
        mmx_dp_w8(s, 0x35u, t);
        if (t == 0u) {
            s->a = 0x06u;
            tile_patch_apply(s);
        }
    }
    enemy_cruiziler_spawn_effect_splash(s);
    object_apply_accel_down_left(s);
    if (mmx_dp_r8(s, 0x33u) == 0x18u) {
        enemy_cruiziler_set_hitbox(s);
    }
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        uint8_t p = mmx_dp_r8(s, 0x33u);
        if (p == 0x18u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
            mmx_dp_w8(s, OBJ_GRAVITY, 0x20u);
            s->x = 0x05u;
            s->y = 0x02u;
            s->a = 0x78u;
            camera_shake_y_start_at(s);
            s->a = 0x25u;
            apu_queue_sound_at_object_long(s);
            return;
        }
        s->a = p;
        tile_patch_apply(s);
        mmx_dp_w8(s, 0x33u, (uint8_t)(p + 1u));
        s->a = 0x25u;
        apu_queue_sound_at_object_long(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x25u;
        camera_shake_y_start(s);
        enemy_cruiziler_spawn_debris(s);
    }
}

void enemy_cruiziler_sub_crash_bounce_1(MmxState *s) {
    enemy_cruiziler_set_hitbox(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        s->a = 0x25u;
        apu_queue_sound_at_object_long(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
    }
    object_apply_accel_down_left(s);
}

void enemy_cruiziler_sub_crash_bounce_2(MmxState *s) {
    enemy_cruiziler_set_hitbox(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
    }
    object_apply_accel_down_left(s);
}

void enemy_cruiziler_sub_crash_explode(MmxState *s) {
    s->a = 0x25u;
    apu_queue_sound_at_object_long(s);
    mmx_wram_w16(s, 0x002Cu, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFF98u));
    mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0008u));
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    s->a = (uint8_t)((p << 1) + 1u);
    tile_patch_apply_at(s);
    uint16_t idx = (uint16_t)((uint16_t)p << 2);
    mmx_wram_w16(s, 0x002Cu, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCDB6u + idx)));
    mmx_wram_w16(s, 0x002Eu, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCDB8u + idx)));
    s->a = (uint8_t)((p << 1) + 2u);
    tile_patch_apply_at(s);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
}

void enemy_cruiziler_state_riding(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD7Au);
    object_solid_push_player(s);
    enemy_cruiziler_mark_player_contact(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD92u);
    object_solid_push_player(s);
    enemy_cruiziler_mark_player_contact(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD8Eu);
    object_solid_push_player(s);
    enemy_cruiziler_mark_player_contact(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD9Au);
    object_solid_push_player(s);
    enemy_cruiziler_mark_player_contact(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_cruiziler_sub_crash_init(s); break;
        case 0x02u: enemy_cruiziler_sub_crash_fall(s); break;
        case 0x04u: enemy_cruiziler_sub_crash_bounce_1(s); break;
        case 0x06u: enemy_cruiziler_sub_crash_bounce_2(s); break;
        case 0x08u: enemy_cruiziler_sub_crash_explode(s); break;
        default: break;
    }
    enemy_cruiziler_detach_bg2(s);
    if (mmx_dp_r8(s, 0x2Cu) != 0u) {
        object_carry_player(s);
    }
}

void enemy_cruiziler_state_detach(MmxState *s) {
    enemy_cruiziler_detach_bg2(s);
}

void enemy_cruiziler(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_cruiziler_state_init(s); break;
        case 0x02u: enemy_cruiziler_state_active(s); break;
        case 0x04u: enemy_cruiziler_state_riding(s); break;
        case 0x06u: enemy_cruiziler_state_detach(s); break;
        default: break;
    }
}
