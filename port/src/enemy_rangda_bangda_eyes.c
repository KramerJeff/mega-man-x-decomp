#include "mmx_enemy.h"

static void enemy_rangda_bangda_eyes_negate_speed(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED)));
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)));
}

static void enemy_rangda_bangda_eyes_mark_active_slot(MmxState *s) {
    mmx_wram_w8(s, (uint16_t)(0x1F3Fu + mmx_dp_r8(s, OBJ_PARAM)), 0x01u);
}

void enemy_rangda_bangda_eyes(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_rangda_bangda_eyes_state_init(s); break;
    case 0x02u: enemy_rangda_bangda_eyes_state_active(s); break;
    case 0x04u: enemy_rangda_bangda_eyes_state_die(s); break;
    default: break;
    }
}

void enemy_rangda_bangda_eyes_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x28u, 0x07u);
    mmx_dp_w8(s, 0x27u, 0x0Au);
    mmx_dp_w8(s, 0x26u, 0x06u);
    mmx_dp_w8(s, OBJ_HITBOX, 0x37u);
    mmx_dp_w8(s, OBJ_HITBOX + 1u, 0xD5u);
    mmx_dp_w8(s, 0x33u, 0x00u);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
    mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xEFu));
}

void enemy_rangda_bangda_eyes_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, mmx_dp_r8(s, 0x3Bu));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_rangda_bangda_eyes_sub_idle(s); break;
    case 0x02u: enemy_rangda_bangda_eyes_sub_shot_a_dispatch(s); break;
    case 0x04u: enemy_rangda_bangda_eyes_sub_swoop_dispatch(s); break;
    case 0x06u: enemy_rangda_bangda_eyes_sub_shot_b_dispatch(s); break;
    case 0x08u: enemy_rangda_bangda_eyes_sub_hide_dispatch(s); break;
    default: break;
    }
    mmx_dp_w8(s, 0x30u, 0x01u);
    if ((mmx_dp_r8(s, 0x33u) & 0x40u) == 0u) {
        mmx_dp_w8(s, 0x30u, 0x00u);
        enemy_test_player_shots(s);
        if ((s->a & 0xFFu) != 0u) {
            if ((s->a & 0x80u) != 0u) {
                mmx_dp_w8(s, OBJ_STATE, 0x04u);
                enemy_rangda_bangda_eyes_spawn_effect(s);
                object_spawn_effect_here(s);
            }
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
            enemy_sound(s, 0x13u);
            mmx_dp_w8(s, 0x28u, 0x05u);
            mmx_dp_w8(s, 0x3Cu, 0x3Cu);
        }
        enemy_contact_damage(s);
    }
    uint8_t t = mmx_dp_r8(s, 0x3Cu);
    if (t != 0u) {
        t--;
        mmx_dp_w8(s, 0x3Cu, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x28u, 0x07u);
        }
    }
    object_update_visibility(s);
}

void enemy_rangda_bangda_eyes_sub_idle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
        mmx_wram_w8(s, (uint16_t)(0x1F3Fu + mmx_dp_r8(s, OBJ_PARAM)), 0x00u);
        dp_set_bits(s, 0x33u, 0x40u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    }
}

void enemy_rangda_bangda_eyes_sub_swoop_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_rangda_bangda_eyes_swoop_init(s); break;
    case 0x02u: enemy_rangda_bangda_eyes_swoop_aim(s); break;
    case 0x04u: enemy_rangda_bangda_eyes_swoop_move(s); break;
    case 0x06u: enemy_rangda_bangda_eyes_swoop_hold(s); break;
    case 0x08u: enemy_rangda_bangda_eyes_swoop_return(s); break;
    case 0x0Au: enemy_rangda_bangda_eyes_swoop_end(s); break;
    default: break;
    }
}

void enemy_rangda_bangda_eyes_swoop_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x0Au);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x3Bu, attr);
    enemy_anim_start(s, 0x01u);
    enemy_rangda_bangda_eyes_mark_active_slot(s);
}

void enemy_rangda_bangda_eyes_swoop_aim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) & (uint8_t)~0x40u));
        object_angle_to_player(s);
        uint8_t idx = (uint8_t)((s->a & 0xFFu) << 2);
        mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xEEB7u + idx)));
        mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xEEB9u + idx)));
        mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
        distance_long(s);
        uint16_t d = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH) >> 1);
        mmx_dp_w16(s, 0x34u, d);
        mmx_dp_w16(s, 0x36u, d);
    }
    object_anim_advance(s);
}

void enemy_rangda_bangda_eyes_swoop_move(MmxState *s) {
    object_apply_speed(s);
    uint16_t rem = (uint16_t)(mmx_dp_r16(s, 0x34u) - 1u);
    mmx_dp_w16(s, 0x34u, rem);
    if (rem == 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x38u, 0x3Cu);
    }
}

void enemy_rangda_bangda_eyes_swoop_hold(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        enemy_rangda_bangda_eyes_negate_speed(s);
    }
}

void enemy_rangda_bangda_eyes_swoop_return(MmxState *s) {
    uint16_t rem = (uint16_t)(mmx_dp_r16(s, 0x36u) - 1u);
    mmx_dp_w16(s, 0x36u, rem);
    if (rem == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        dp_set_bits(s, 0x33u, 0x40u);
        enemy_rangda_bangda_eyes_place_from_param(s);
        enemy_anim_start(s, 0x10u);
        return;
    }
    object_apply_speed(s);
}

void enemy_rangda_bangda_eyes_swoop_end(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_rangda_bangda_eyes_sub_shot_a_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_rangda_bangda_eyes_shot_a_init(s); break;
    case 0x02u: enemy_rangda_bangda_eyes_shot_a_windup(s); break;
    case 0x04u: enemy_rangda_bangda_eyes_shot_a_fire(s); break;
    case 0x06u: enemy_rangda_bangda_eyes_shot_a_recover(s); break;
    case 0x08u: enemy_rangda_bangda_eyes_shot_a_end(s); break;
    default: break;
    }
}

void enemy_rangda_bangda_eyes_shot_a_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xF9u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x3Bu, attr);
    enemy_anim_start(s, 0x01u);
    enemy_rangda_bangda_eyes_mark_active_slot(s);
}

void enemy_rangda_bangda_eyes_shot_a_windup(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) & (uint8_t)~0x40u));
        mmx_dp_w8(s, 0x38u, 0x0Fu);
    }
    object_anim_advance(s);
}

void enemy_rangda_bangda_eyes_shot_a_fire(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x38u, 0x3Cu);
        s->a = (uint16_t)(s->a & 0xFF00u);
        enemy_rangda_bangda_eyes_spawn_rangda_bangda_shot(s);
    }
}

void enemy_rangda_bangda_eyes_shot_a_recover(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        dp_set_bits(s, 0x33u, 0x40u);
        enemy_anim_start(s, 0x10u);
    }
}

void enemy_rangda_bangda_eyes_shot_a_end(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_rangda_bangda_eyes_sub_shot_b_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_rangda_bangda_eyes_shot_b_init(s); break;
    case 0x02u: enemy_rangda_bangda_eyes_shot_b_windup(s); break;
    case 0x04u: enemy_rangda_bangda_eyes_shot_b_fire(s); break;
    case 0x06u: enemy_rangda_bangda_eyes_shot_b_wait_1(s); break;
    case 0x08u: enemy_rangda_bangda_eyes_shot_b_wait_2(s); break;
    case 0x0Au: enemy_rangda_bangda_eyes_shot_b_return(s); break;
    case 0x0Cu: enemy_rangda_bangda_eyes_shot_b_end(s); break;
    default: break;
    }
}

void enemy_rangda_bangda_eyes_shot_b_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x0Cu);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x3Bu, attr);
    enemy_anim_start(s, 0x01u);
    enemy_rangda_bangda_eyes_mark_active_slot(s);
}

void enemy_rangda_bangda_eyes_shot_b_windup(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) & (uint8_t)~0x40u));
        mmx_dp_w8(s, 0x38u, 0x0Fu);
    }
    object_anim_advance(s);
}

void enemy_rangda_bangda_eyes_shot_b_fire(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x06u);
    prng_next(s);
    uint8_t x = (uint8_t)(s->a & 0x1Cu);
    mmx_dp_w8(s, 0x34u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xD53Bu + x)));
    mmx_dp_w8(s, 0x38u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xD53Cu + x)));
    set_a8(s, mmx_rom_r8(s, 0x86u, (uint16_t)(0xD53Du + x)));
    enemy_rangda_bangda_eyes_spawn_rangda_bangda_shot(s);
    set_a8(s, mmx_dp_r8(s, 0x38u));
    enemy_rangda_bangda_eyes_spawn_rangda_bangda_shot(s);
    mmx_dp_w8(s, 0x39u, mmx_dp_r8(s, 0x34u));
    enemy_rangda_bangda_eyes_angle_to_player(s);
    uint8_t idx = (uint8_t)((s->a & 0xFFu) << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xEEB7u + idx)));
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xEEB9u + idx)));
    mmx_dp_w8(s, 0x38u, 0x3Cu);
}

void enemy_rangda_bangda_eyes_shot_b_wait_1(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, 0x38u, 0x3Cu);
        enemy_rangda_bangda_eyes_negate_speed(s);
        return;
    }
    object_apply_speed(s);
}

void enemy_rangda_bangda_eyes_shot_b_wait_2(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_dp_w8(s, 0x38u, 0x3Cu);
    }
}

void enemy_rangda_bangda_eyes_shot_b_return(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        dp_set_bits(s, 0x33u, 0x40u);
        enemy_rangda_bangda_eyes_place_from_param(s);
        enemy_anim_start(s, 0x10u);
        return;
    }
    object_apply_speed(s);
}

void enemy_rangda_bangda_eyes_shot_b_end(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_rangda_bangda_eyes_sub_hide_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_rangda_bangda_eyes_hide_init(s); break;
    case 0x02u: enemy_rangda_bangda_eyes_hide_anim(s); break;
    case 0x04u: enemy_rangda_bangda_eyes_hide_reappear(s); break;
    case 0x06u: enemy_rangda_bangda_eyes_hide_wait(s); break;
    case 0x08u: enemy_rangda_bangda_eyes_hide_end(s); break;
    default: break;
    }
}

void enemy_rangda_bangda_eyes_hide_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x0Cu);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x3Bu, attr);
    enemy_anim_start(s, 0x01u);
    enemy_rangda_bangda_eyes_mark_active_slot(s);
}

void enemy_rangda_bangda_eyes_hide_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) & (uint8_t)~0x40u));
        mmx_dp_w8(s, 0x38u, 0x0Fu);
    }
    object_anim_advance(s);
}

void enemy_rangda_bangda_eyes_hide_reappear(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t != 0u) {
        return;
    }
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x3Au) - 1u);
    mmx_dp_w8(s, 0x3Au, rem);
    if (rem == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        dp_set_bits(s, 0x33u, 0x40u);
        enemy_anim_start(s, 0x10u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x06u);
    mmx_dp_w8(s, 0x38u, 0x5Au);
    s->a = (uint16_t)(s->a & 0xFF00u);
    enemy_rangda_bangda_eyes_spawn_rangda_bangda_shot(s);
    set_a8(s, 0x02u);
    enemy_rangda_bangda_eyes_spawn_rangda_bangda_shot(s);
    set_a8(s, 0xFEu);
    enemy_rangda_bangda_eyes_spawn_rangda_bangda_shot(s);
}

void enemy_rangda_bangda_eyes_hide_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x38u, 0x01u);
    }
}

void enemy_rangda_bangda_eyes_hide_end(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_rangda_bangda_eyes_state_die(MmxState *s) {
    mmx_wram_w8(s, (uint16_t)(0x1F3Fu + mmx_dp_r8(s, OBJ_PARAM)), 0x80u);
    object_delete_keep_record(s);
}

void enemy_rangda_bangda_eyes_angle_to_player(MmxState *s) {
    object_angle_to_player(s);
    uint8_t a = (uint8_t)((s->a & 0xFFu) + mmx_dp_r8(s, 0x39u));
    if ((a & 0x80u) != 0u) {
        a = (uint8_t)(a + 0x20u);
    }
    if ((uint8_t)(a - 0x20u) < 0x80u) {
        a = (uint8_t)(a - 0x20u);
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | a);
}

void enemy_rangda_bangda_eyes_place_from_param(MmxState *s) {
    uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, OBJ_PARAM) << 2);
    mmx_dp_w16(s, OBJ_X_POS, mmx_rom_r16(s, 0x86u, (uint16_t)(0xD4ECu + idx)));
    uint16_t oy = mmx_rom_r16(s, 0x86u, (uint16_t)(0xD4EEu + idx));
    mmx_dp_w16(s, OBJ_Y_POS, oy);
    s->a = oy;
}

void enemy_rangda_bangda_eyes_spawn_rangda_bangda_shot(MmxState *s) {
    mmx_wram_w8(s, WRAM_SCRATCH, get_a8(s));
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x26u);
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xF9u));
        mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_dp_w8(s, 0x39u, mmx_wram_r8(s, WRAM_SCRATCH));
        enemy_rangda_bangda_eyes_angle_to_player(s);
        uint16_t idx = (uint16_t)((s->a & 0xFFu) << 2);
        mmx_wram_w16(s, slot + 0x1Au, mmx_rom_r16(s, 0x86u, (uint16_t)(0xEEB7u + idx)));
        mmx_wram_w16(s, slot + 0x1Cu, mmx_rom_r16(s, 0x86u, (uint16_t)(0xEEB9u + idx)));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
}

void enemy_rangda_bangda_eyes_spawn_effect(MmxState *s) {
    mmx_wram_w8(s, WRAM_GFX_SET_ATTR + 143u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x20u));
    for (int y = 15; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        uint8_t attr = mmx_dp_r8(s, OBJ_ATTR);
        mmx_wram_w8(s, slot + 0x11u, attr);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(attr ^ 0x40u));
        prng_next(s);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)(((s->a & 0x01u) + 0x5Bu) | 0x80u));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
}
