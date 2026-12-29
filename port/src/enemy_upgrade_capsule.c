#include "mmx_enemy.h"

static void enemy_upgrade_capsule_spawn_enemy_dr_light_hologram(MmxState *s) {
    enemy_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x5Cu);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x000Au));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    }
}

void enemy_upgrade_capsule_next_hitbox(MmxState *s) {
    dp_add16(s, OBJ_HITBOX, 0x0010u);
}

void enemy_upgrade_capsule_inc_beam_speed(MmxState *s) {
    uint8_t v = mmx_dp_r8(s, 0x34u);
    if (v != 0x07u) {
        mmx_dp_w8(s, 0x34u, (uint8_t)(v + 1u));
    }
    mmx_dp_w8(s, 0x36u, 0x03u);
}

void enemy_upgrade_capsule_dec_beam_speed(MmxState *s) {
    uint8_t v = mmx_dp_r8(s, 0x34u);
    if (v != 0x01u) {
        mmx_dp_w8(s, 0x34u, (uint8_t)(v - 1u));
    }
    mmx_dp_w8(s, 0x36u, 0x01u);
}

void enemy_upgrade_capsule_spawn_effect_capsule_spark(MmxState *s) {
    uint8_t mode = get_a8(s);
    mmx_wram_w8(s, WRAM_SCRATCH, mode);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x35u, (uint8_t)(0x09u - mmx_dp_r8(s, 0x34u)));
    uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
    mmx_dp_w8(s, 0x36u, c);
    if (c == 0u) {
        if (mode == 0u) {
            enemy_upgrade_capsule_inc_beam_speed(s);
        } else {
            enemy_upgrade_capsule_dec_beam_speed(s);
        }
    }
    for (int32_t y = 3; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if ((s->a & 0xFFu) != 0u) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x37u);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_dp_r8(s, 0x34u));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFE8u));
        prng_next(s);
        uint16_t rx = (uint16_t)(s->a & 0x001Fu);
        mmx_wram_w16(s, WRAM_SCRATCH, rx);
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFF0u + rx));
    }
}

void enemy_upgrade_capsule_spawn_enemy_armor_part(MmxState *s) {
    uint8_t mode = get_a8(s);
    mmx_wram_w8(s, WRAM_SCRATCH, mode);
    enemy_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x4Eu);
        mmx_wram_w8(s, slot + 0x03u, mode);
        uint8_t lv = mmx_wram_r8(s, WRAM_LEVEL_ID);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD362u + lv)));
    }
}

void enemy_upgrade_capsule_slow_period(MmxState *s) {
    uint8_t v = mmx_dp_r8(s, 0x38u);
    if (v != 0x01u) {
        mmx_dp_w8(s, 0x38u, (uint8_t)(v - 1u));
    }
}

void enemy_upgrade_capsule_inc_period(MmxState *s) {
    uint8_t v = mmx_dp_r8(s, 0x38u);
    if (v != 0x08u) {
        mmx_dp_w8(s, 0x38u, (uint8_t)(v + 1u));
    }
}

static void enemy_upgrade_capsule_cycle_palette(MmxState *s, uint8_t inc_mode) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x37u, mmx_dp_r8(s, 0x38u));
    uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x3Au) - 1u);
    mmx_dp_w8(s, 0x3Au, c);
    if (c == 0u) {
        mmx_dp_w8(s, 0x3Au, 0x03u);
        if (inc_mode != 0u) {
            enemy_upgrade_capsule_inc_period(s);
        } else {
            enemy_upgrade_capsule_slow_period(s);
        }
    }
    uint8_t step = (uint8_t)((mmx_dp_r8(s, 0x39u) + 1u) & 0x03u);
    mmx_dp_w8(s, 0x39u, step);
    s->y = (uint16_t)(((uint16_t)step << 1) + 0x0160u);
    palette_load_set(s);
}

void enemy_upgrade_capsule_spawn_flash(MmxState *s) {
    obj_list_1928_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x10u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x1Du);
        mmx_wram_w8(s, slot + 0x11u, 0x00u);
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
}

void enemy_upgrade_capsule_place_child(MmxState *s) {
    uint16_t slot = s->x;
    uint16_t idx = (uint16_t)((uint16_t)mmx_wram_r8(s, WRAM_LEVEL_ID) << 2);
    mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xD340u + idx)) + 0xFFD0u));
    prng_next(s);
    uint16_t rx = (uint16_t)(s->a & 0x001Fu);
    mmx_wram_w16(s, WRAM_SCRATCH, rx);
    mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFF0u + rx));
}

void enemy_upgrade_capsule_spawn_ring_sparks(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x0Fu) != 0u) {
        return;
    }
    for (int32_t y = 3; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if ((s->a & 0xFFu) != 0u) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)(((uint8_t)y + 0x2Au) | 0x80u));
        mmx_wram_w8(s, slot + 0x11u, 0x30u);
        enemy_upgrade_capsule_place_child(s);
    }
}

void enemy_upgrade_capsule_spawn_effect_rising_puff(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x31u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        mmx_wram_w8(s, slot + 0x11u, 0x30u);
        enemy_upgrade_capsule_place_child(s);
    }
}

void enemy_upgrade_capsule_state_init(MmxState *s) {
    uint8_t lv = mmx_wram_r8(s, WRAM_LEVEL_ID);
    if (lv == 0x03u) {
        uint8_t cnt = mmx_wram_r8(s, WRAM_CAPSULE_VISIT_COUNT);
        if ((cnt & 0x80u) != 0u) {
            object_delete_keep_record(s);
            return;
        }
        cnt = (uint8_t)(cnt + 1u);
        mmx_wram_w8(s, WRAM_CAPSULE_VISIT_COUNT, cnt);
        if (cnt < 0x05u) {
            object_delete_keep_record(s);
            return;
        }
        mmx_wram_w8(s, WRAM_CAPSULE_VISIT_COUNT, 0x05u);
        if ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & mmx_wram_r8(s, WRAM_HEART_TANK_FLAGS)) != 0xFFu ||
            (mmx_wram_r8(s, 0x1F7Cu) & 0x40u) == 0u ||
            (mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0x20u) {
            object_delete_keep_record(s);
            return;
        }
    } else {
        uint8_t slot = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD362u + lv));
        uint8_t mask = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD3D5u + slot));
        if ((mask & mmx_wram_r8(s, WRAM_UPGRADE_FLAGS)) != 0u) {
            object_delete_keep_record(s);
            return;
        }
    }
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x01u);
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x00u);
    mmx_dp_w8(s, 0x10u, 0x25u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    uint16_t idx = (uint16_t)((uint16_t)lv << 2);
    mmx_dp_w16(s, OBJ_X_POS, mmx_rom_r16(s, 0x06u, (uint16_t)(0xD33Eu + idx)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_rom_r16(s, 0x06u, (uint16_t)(0xD340u + idx)));
    mmx_dp_w16(s, OBJ_HITBOX, 0xD316u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xB2E0u);
    if (lv == 0x02u || lv == 0x05u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        enemy_upgrade_capsule_spawn_flash(s);
    }
}

void enemy_upgrade_capsule_sub_descend(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        mmx_dp_w16(s, OBJ_PROBE_X, 0x2C00u);
        if (mmx_wram_r8(s, WRAM_LEVEL_ID) == 0x02u) {
            s->a = 0x20u;
            apu_queue_sound_at_object_long(s);
        }
        s->a = 0x40u;
        camera_shake_x_start(s);
        s->a = 0x2C00u;
        object_anim_start(s);
    }
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) != 0x05u) {
        enemy_upgrade_capsule_spawn_ring_sparks(s);
        enemy_upgrade_capsule_spawn_effect_rising_puff(s);
    }
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) < 0x34u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void enemy_upgrade_capsule_sub_wait_trigger(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD336u);
    enemy_contact_damage(s);
    if ((s->a & 0xFFu) != 0u) {
        s->a = 0xF1u;
        apu_queue_command_long(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_wram_w8(s, 0x1F49u, 0x04u);
        player_set_sub_state_1e(s);
        mmx_wram_w16(s, 0x1F000u, mmx_wram_r16(s, 0x1E56u));
        mmx_wram_w16(s, 0x1F002u, mmx_wram_r16(s, 0x1E58u));
        mmx_wram_w16(s, 0x1F004u, mmx_wram_r16(s, 0x1E5Au));
        mmx_wram_w16(s, 0x1F006u, mmx_wram_r16(s, 0x1E5Cu));
        uint16_t idx = (uint16_t)((uint16_t)mmx_wram_r8(s, WRAM_LEVEL_ID) << 2);
        uint16_t cx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xD3A1u + idx));
        if (cx != 0u) {
            mmx_wram_w16(s, 0x1E5Eu, cx);
            mmx_wram_w16(s, 0x1E60u, cx);
            uint16_t cy = mmx_rom_r16(s, 0x06u, (uint16_t)(0xD3A3u + idx));
            mmx_wram_w16(s, 0x1E68u, cy);
            mmx_wram_w16(s, 0x1E6Eu, cy);
        }
    }
    object_anim_advance(s);
}

void enemy_upgrade_capsule_open_wait_camera(MmxState *s) {
    uint16_t idx = (uint16_t)((uint16_t)mmx_wram_r8(s, WRAM_LEVEL_ID) << 2);
    if (mmx_rom_r16(s, 0x06u, (uint16_t)(0xD3A1u + idx)) != 0u) {
        if (mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) != mmx_wram_r16(s, WRAM_CAMERA_PREV_X) ||
            mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) != mmx_wram_r16(s, WRAM_CAMERA_PREV_Y)) {
            return;
        }
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, 0x1F49u, 0x00u);
}

void enemy_upgrade_capsule_open_wait_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        enemy_upgrade_capsule_spawn_enemy_dr_light_hologram(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_upgrade_capsule_open_start_anim(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x04u);
    uint16_t hb = (uint16_t)(s->a & 0xFF00u);
    s->a = (uint16_t)(hb | 0x2Au);
    apu_queue_sound_at_object_long(s);
    s->a = (uint16_t)(hb | 0x01u);
    object_anim_start(s);
    enemy_upgrade_capsule_open_wait_anim(s);
}

void enemy_upgrade_capsule_sub_open_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_upgrade_capsule_open_wait_camera(s); break;
        case 0x02u: enemy_upgrade_capsule_open_start_anim(s); break;
        case 0x04u: enemy_upgrade_capsule_open_wait_anim(s); break;
        default: break;
    }
}

void enemy_upgrade_capsule_sub_wait_enter(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        enemy_anim_start(s, 0x02u);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD33Au);
    enemy_contact_damage(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_wram_w8(s, 0x1F49u, 0x08u);
        mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x08u);
        mmx_wram_w8(s, 0x1F3Bu, 0x08u);
    }
    object_anim_advance(s);
}

void enemy_upgrade_capsule_grant_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, 0x1F49u, 0x00u);
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, 0x00A7u, 0x0000u);
    mmx_wram_w16(s, 0x00A9u, 0x0000u);
    mmx_wram_w16(s, 0x00ABu, 0x0000u);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA, 0x0000u);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 2u, 0x0000u);
    mmx_dp_w8(s, 0x33u, 0x14u);
    mmx_wram_w8(s, 0x1F48u, 0x14u);
    mmx_wram_w8(s, 0x1F31u, 0x14u);
    mmx_wram_w8(s, WRAM_PLAYER_WEAPON, 0x00u);
    mmx_wram_w8(s, 0x1F12u, 0x04u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_LIMIT, 0x03u);
    s->x = 0x30u;
    s->y = 0x40u;
    palette_load_set_at(s);
    s->y = 0x0100u;
    palette_load_set(s);
    player_shots_cancel(s);
    s->a = 0x4Bu;
    apu_queue_sound_at_object_long(s);
    player_set_sub_state_1e(s);
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, 0x00u);
}

void enemy_upgrade_capsule_grant_wait_light(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x33u, 0xFFu);
        mmx_dp_w8(s, 0x38u, 0x08u);
        mmx_dp_w8(s, 0x37u, 0x08u);
        mmx_dp_w8(s, 0x3Au, 0x03u);
        mmx_dp_w8(s, 0x39u, 0x00u);
        mmx_dp_w8(s, 0x36u, 0x08u);
        mmx_dp_w8(s, 0x35u, 0x08u);
        mmx_dp_w8(s, 0x34u, 0x01u);
    }
}

void enemy_upgrade_capsule_grant_beam_in(MmxState *s) {
    s->a = 0x00u;
    enemy_upgrade_capsule_spawn_effect_capsule_spark(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x33u, 0x80u);
        return;
    }
    if (t == 0x14u) {
        s->a = 0x00u;
        enemy_upgrade_capsule_spawn_enemy_armor_part(s);
    }
    enemy_upgrade_capsule_cycle_palette(s, 0x00u);
}

void enemy_upgrade_capsule_grant_beam_out(MmxState *s) {
    s->a = 0x01u;
    enemy_upgrade_capsule_spawn_effect_capsule_spark(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, 0x33u, 0x1Eu);
        s->y = 0x0160u;
        palette_load_set(s);
        s->y = (uint16_t)(mmx_wram_r8(s, WRAM_PLAYER_WEAPON) + 0x0100u + (s->c ? 1u : 0u));
        palette_load_set(s);
        return;
    }
    enemy_upgrade_capsule_cycle_palette(s, 0x01u);
}

void enemy_upgrade_capsule_grant_spawn_holo(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_dp_w8(s, 0x33u, 0x1Eu);
        s->a = 0x01u;
        enemy_upgrade_capsule_spawn_enemy_armor_part(s);
    }
}

void enemy_upgrade_capsule_grant_charge_pose(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        mmx_dp_w8(s, 0x33u, 0x3Cu);
        player_set_sub_state_38(s);
    }
}

void enemy_upgrade_capsule_grant_demo_init(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x00u);
        mmx_wram_w8(s, 0x1F3Bu, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x0Eu);
        mmx_dp_w8(s, 0x3Bu, 0x00u);
        mmx_dp_w8(s, 0x3Cu, 0x01u);
        for (uint32_t i = 0u; i < 6u; i++) {
            mmx_wram_w8(s, 0x1F008u + i, mmx_wram_r8(s, WRAM_BUTTON_CONFIG + i));
        }
        for (uint32_t i = 0u; i < 6u; i++) {
            mmx_wram_w8(s, WRAM_BUTTON_CONFIG + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xEE20u + i)));
        }
    }
}

void enemy_upgrade_capsule_grant_demo_step(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Cu) - 1u);
    mmx_dp_w8(s, 0x3Cu, t);
    if (t == 0u) {
        uint8_t lv = mmx_wram_r8(s, WRAM_LEVEL_ID);
        uint8_t off = (uint8_t)(mmx_rom_r8(s, 0x06u, (uint16_t)(0xD36Bu + lv)) + mmx_dp_r8(s, 0x3Bu));
        uint8_t dur = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD36Bu + off));
        if (dur == 0xFFu) {
            mmx_dp_w8(s, 0x03u, 0x10u);
            mmx_wram_w8(s, 0x1F48u, 0x00u);
            mmx_wram_w8(s, 0x1F31u, 0x00u);
            mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x00u);
            mmx_wram_w8(s, 0x1F3Bu, 0x00u);
            for (uint32_t i = 0u; i < 6u; i++) {
                mmx_wram_w8(s, WRAM_BUTTON_CONFIG + i, mmx_wram_r8(s, 0x1F008u + i));
            }
            return;
        }
        mmx_dp_w8(s, 0x3Cu, dur);
        mmx_dp_w8(s, 0x3Du, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD36Cu + off)));
        mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, 0x3Bu) + 2u));
    }
    uint8_t prev = mmx_wram_r8(s, 0x00A8u);
    mmx_wram_w8(s, 0x00AAu, prev);
    uint8_t held = mmx_dp_r8(s, 0x3Du);
    mmx_wram_w8(s, 0x00A8u, held);
    mmx_wram_w8(s, WRAM_PAD1_PRESSED_HI, (uint8_t)((held ^ prev) & held));
}

void enemy_upgrade_capsule_grant_done(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_anim_advance(s);
}

void enemy_upgrade_capsule_sub_grant_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_upgrade_capsule_grant_init(s); break;
        case 0x02u: enemy_upgrade_capsule_grant_wait_light(s); break;
        case 0x04u: enemy_upgrade_capsule_grant_beam_in(s); break;
        case 0x06u: enemy_upgrade_capsule_grant_beam_out(s); break;
        case 0x08u: enemy_upgrade_capsule_grant_spawn_holo(s); break;
        case 0x0Au: enemy_upgrade_capsule_grant_charge_pose(s); break;
        case 0x0Cu: enemy_upgrade_capsule_grant_demo_init(s); break;
        case 0x0Eu: enemy_upgrade_capsule_grant_demo_step(s); break;
        case 0x10u: enemy_upgrade_capsule_grant_done(s); break;
        default: break;
    }
}

void enemy_upgrade_capsule_state_active(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    dp_set_bits(s, 0x2Cu, 0x80u);
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu) + 0xD316u));
    object_solid_push_player(s);
    enemy_upgrade_capsule_next_hitbox(s);
    object_mark_player_contact_always(s);
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu) + 0xD31Au));
    object_solid_push_player(s);
    enemy_upgrade_capsule_next_hitbox(s);
    object_mark_player_contact_always(s);
    s->a = mmx_dp_r16(s, OBJ_HITBOX);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_upgrade_capsule_sub_descend(s); break;
        case 0x02u: enemy_upgrade_capsule_sub_wait_trigger(s); break;
        case 0x04u: enemy_upgrade_capsule_sub_open_dispatch(s); break;
        case 0x06u: enemy_upgrade_capsule_sub_wait_enter(s); break;
        case 0x08u: enemy_upgrade_capsule_sub_grant_dispatch(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
    object_update_visibility_wide(s);
}

void enemy_upgrade_capsule_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void enemy_upgrade_capsule(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_upgrade_capsule_state_init(s); break;
        case 0x02u: enemy_upgrade_capsule_state_active(s); break;
        case 0x04u: enemy_upgrade_capsule_state_delete(s); break;
        default: break;
    }
}
