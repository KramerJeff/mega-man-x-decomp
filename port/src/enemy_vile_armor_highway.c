#include "mmx_routines.h"

static void enemy_vile_armor_highway_pick_sub_common(MmxState *s, uint8_t sub) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) < 0x04u) {
        sub = 0x18u;
    }
    s->a = sub;
    object_set_sub_state(s);
}

static void enemy_vile_armor_highway_check_player_grabbed(MmxState *s) {
    if ((mmx_wram_r8(s, 0x0C26u) & 0x80u) != 0u) {
        s->a = 0x1Au;
        object_set_sub_state(s);
    }
}

static void enemy_vile_armor_highway_spawn_enemy_dialogue_portrait(MmxState *s) {
    enemy_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x3Cu);
        mmx_wram_w8(s, slot + 0x0Bu, 0x01u);
    }
}

static void enemy_vile_armor_highway_apply_y_table(MmxState *s, uint16_t table_addr) {
    uint16_t scratch = 0x0000u;
    uint8_t idx = mmx_dp_r8(s, 0x34u);
    uint16_t delta = mmx_rom_r8(s, 0x06u, (uint16_t)(table_addr + idx));
    if ((delta & 0x0080u) != 0u) {
        scratch = 0xFFFFu;
        delta |= 0xFF00u;
    }
    mmx_wram_w16(s, WRAM_SCRATCH, scratch);
    uint32_t sum = (uint32_t)delta + (uint32_t)mmx_dp_r16(s, OBJ_Y_POS);
    uint8_t carry = (sum > 0xFFFFu) ? 1u : 0u;
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)sum);
    uint8_t lo = (uint8_t)((sum & 0xFFu) + (scratch & 0xFFu) + carry);
    mmx_dp_w8(s, OBJ_Y_POS, lo);
}

void enemy_vile_armor_highway_player_distance_class(MmxState *s) {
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

void enemy_vile_armor_highway_pick_attack_or_grab(MmxState *s) {
    enemy_vile_armor_highway_pick_sub_common(s, 0x08u);
}

void enemy_vile_armor_highway_spawn_vile_stun_shot(MmxState *s) {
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

void enemy_vile_armor_highway_sync_grabbed_player_x(MmxState *s) {
    uint16_t idx = (uint16_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x03u);
    uint16_t dx = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD016u + idx));
    if ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) == 0u) {
        dx = (uint16_t)(0u - dx);
    }
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    uint16_t dy = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD017u + idx));
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(dy + mmx_dp_r16(s, OBJ_Y_POS)));
}

void enemy_vile_armor_highway_spawn_enemy_zero_rescue(MmxState *s) {
    enemy_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x33u);
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0xFFD0u));
        mmx_wram_w16(s, slot + 0x08u, 0x01AFu);
    }
}

void enemy_vile_armor_highway_spawn_effect_debris_14(MmxState *s) {
    obj_list_1928_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        mmx_wram_w8(s, slot + 0x0Bu, 0x14u);
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, ARMOR_FACING) | 0x30u));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, slot + 0x1Au, 0xFF00u);
        mmx_wram_w16(s, slot + 0x1Cu, 0x0300u);
        mmx_wram_w16(s, slot + 0x1Eu, 0x0030u);
        mmx_wram_w16(s, slot + 0x0Cu, 0x01BCu);
    }
}

void enemy_vile_armor_highway_spawn_effect_explosion_spark(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFEDu));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF4u));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0508u);
    effect_explosion_spawn_at(s);
}

void enemy_vile_armor_highway_spawn_effect(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x07u) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x09u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x80u);
        prng_next(s);
        mmx_wram_w8(s, slot + 0x0Cu, (uint8_t)(s->a & 0x01u));
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0011u));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF5u));
    }
}

void enemy_vile_armor_highway_sub_drop_in(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = 0x02u;
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF80u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
        mmx_dp_w8(s, 0x34u, 0x54u);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x02u;
        object_set_sub_state(s);
    }
    object_apply_speed_y(s);
}

void enemy_vile_armor_highway_sub_intro_wait(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x34u, 0x00u);
        mmx_dp_w8(s, 0x35u, 0x07u);
    }
    uint16_t ship = mmx_dp_r16(s, 0x0Cu);
    if (mmx_wram_r8(s, ship + 0x13u) != 0x01u) {
        return;
    }
    enemy_vile_armor_highway_apply_y_table(s, 0xCFF3u);
    dp_inc8(s, 0x34u);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t == 0u) {
        s->a = 0x24u;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_highway_decide_close(MmxState *s) {
    enemy_vile_armor_highway_pick_attack_or_grab(s);
    prng_next(s);
    uint8_t idx = (uint8_t)(s->a & 0x07u);
    if (mmx_rom_r8(s, 0x06u, (uint16_t)(0xCFFEu + idx)) != 0u) {
        dp_set_bits(s, 0x10u, 0x80u);
        s->a = 0x0Au;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_highway_decide_mid(MmxState *s) {
    s->a = 0x06u;
    object_set_sub_state(s);
    prng_next(s);
    uint8_t idx = (uint8_t)(s->a & 0x07u);
    if (mmx_rom_r8(s, 0x06u, (uint16_t)(0xD006u + idx)) != 0u) {
        s->a = 0x0Eu;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_highway_decide_far(MmxState *s) {
    s->a = 0x0Eu;
    object_set_sub_state(s);
    prng_next(s);
    if ((s->a & 0x01u) != 0u) {
        enemy_vile_armor_highway_pick_sub_common(s, 0x26u);
        return;
    }
    prng_next(s);
    uint8_t idx = (uint8_t)(s->a & 0x07u);
    if (mmx_rom_r8(s, 0x06u, (uint16_t)(0xD006u + idx)) != 0u) {
        s->a = 0x06u;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_highway_sub_decide(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        armor_face_player(s);
        s->a = ((mmx_dp_r8(s, 0x10u) & 0x40u) != 0u) ? 0x09u : 0x02u;
        object_anim_start(s);
    }
    enemy_vile_armor_highway_player_distance_class(s);
    switch (s->x & 0xFFu) {
        case 0x00u: enemy_vile_armor_highway_decide_close(s); break;
        case 0x02u: enemy_vile_armor_highway_decide_mid(s); break;
        case 0x04u: enemy_vile_armor_highway_decide_far(s); break;
        default: break;
    }
    enemy_vile_armor_highway_check_player_grabbed(s);
}

void enemy_vile_armor_highway_sub_walk(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = 0x00u;
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x14u;
        object_set_sub_state(s);
        return;
    }
    armor_walk_toward_player(s);
    enemy_vile_armor_highway_player_distance_class(s);
    uint8_t prev = (uint8_t)(s->x & 0xFFu);
    mmx_wram_w8(s, WRAM_SCRATCH, prev);
    object_apply_speed_x(s);
    enemy_vile_armor_highway_player_distance_class(s);
    if ((uint8_t)(s->x & 0xFFu) != prev) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    s->a = 0x0020u;
    armor_test_player_within_x(s);
    if (!s->c) {
        enemy_vile_armor_highway_pick_attack_or_grab(s);
        return;
    }
    object_anim_advance(s);
    uint8_t af = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x03u);
    if (af != 0u) {
        s->a = (uint8_t)(af | 0x38u);
        apu_queue_sound_at_object_long(s);
    }
    enemy_vile_armor_highway_check_player_grabbed(s);
}

void enemy_vile_armor_highway_pause_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x01u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void enemy_vile_armor_highway_pause_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    prng_next(s);
    mmx_dp_w8(s, 0x34u, (uint8_t)((s->a & 0x0Fu) + 0x0Fu));
    s->a = 0x02u;
    object_anim_start(s);
    enemy_vile_armor_highway_pause_wait(s);
}

void enemy_vile_armor_highway_pause_end(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = 0x04u;
        object_set_sub_state(s);
        return;
    }
    armor_attack_contact(s);
    object_anim_advance(s);
    enemy_vile_armor_highway_check_player_grabbed(s);
}

void enemy_vile_armor_highway_sub_pause_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_highway_pause_init(s); break;
        case 0x02u: enemy_vile_armor_highway_pause_wait(s); break;
        case 0x04u: enemy_vile_armor_highway_pause_end(s); break;
        default: break;
    }
}

void enemy_vile_armor_highway_sub_jump(MmxState *s) {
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
        s->a = 0x14u;
        object_set_sub_state(s);
        return;
    }
    object_apply_accel_down_left(s);
}

void enemy_vile_armor_highway_sub_dash(MmxState *s) {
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
        s->a = 0x12u;
        object_set_sub_state(s);
        return;
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x14u;
        object_set_sub_state(s);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        s->a = 0x0Au;
        object_set_sub_state(s);
        return;
    }
    s->a = 0x0020u;
    armor_test_player_within_x(s);
    if (!s->c) {
        prng_next(s);
        uint8_t idx = (uint8_t)(s->a & 0x07u);
        if (mmx_rom_r8(s, 0x06u, (uint16_t)(0xD00Eu + idx)) == 0u) {
            enemy_vile_armor_highway_pick_attack_or_grab(s);
        } else {
            enemy_vile_armor_highway_pick_sub_common(s, 0x10u);
        }
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
    enemy_vile_armor_highway_check_player_grabbed(s);
}

void enemy_vile_armor_highway_sub_punch_recover(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = 0x07u;
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        s->a = 0x04u;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_vile_armor_highway_sub_punch_hold(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = 0x08u;
        object_anim_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x12u;
        object_set_sub_state(s);
        return;
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x14u;
        object_set_sub_state(s);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        s->a = 0x12u;
        object_set_sub_state(s);
        return;
    }
    armor_attack_contact(s);
    object_apply_speed_x(s);
    object_anim_advance(s);
    enemy_vile_armor_highway_check_player_grabbed(s);
}

void enemy_vile_armor_highway_charge_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x34u, 0x3Cu);
    s->a = 0x16u;
    object_anim_start(s);
}

void enemy_vile_armor_highway_charge_wait(MmxState *s) {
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

void enemy_vile_armor_highway_charge_dash(MmxState *s) {
    armor_spawn_effect_trail(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        s->a = 0x12u;
        object_set_sub_state(s);
        return;
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = 0x14u;
        object_set_sub_state(s);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        s->a = 0x12u;
        object_set_sub_state(s);
        return;
    }
    armor_attack_contact(s);
    object_apply_speed_x(s);
    object_anim_advance(s);
    enemy_vile_armor_highway_check_player_grabbed(s);
}

void enemy_vile_armor_highway_sub_charge_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_highway_charge_init(s); break;
        case 0x02u: enemy_vile_armor_highway_charge_wait(s); break;
        case 0x04u: enemy_vile_armor_highway_charge_dash(s); break;
        default: break;
    }
}

void enemy_vile_armor_highway_sub_fall(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = 0x03u;
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        s->a = 0x16u;
        object_set_sub_state(s);
        return;
    }
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(0xFA80u - vy) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA80u);
    }
    object_apply_accel_down_left(s);
}

void enemy_vile_armor_highway_sub_land(MmxState *s) {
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
        s->a = 0x04u;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_vile_armor_highway_stun_shot_jump(MmxState *s) {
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

void enemy_vile_armor_highway_stun_shot_fall(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        s->a = 0x0Fu;
        object_anim_start(s);
    }
    object_apply_accel_down_left(s);
}

void enemy_vile_armor_highway_stun_shot_fire(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        enemy_vile_armor_highway_spawn_vile_stun_shot(s);
        s->a = 0x04u;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_vile_armor_highway_sub_stun_shot_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_highway_stun_shot_jump(s); break;
        case 0x02u: enemy_vile_armor_highway_stun_shot_fall(s); break;
        case 0x04u: enemy_vile_armor_highway_stun_shot_fire(s); break;
        default: break;
    }
}

void enemy_vile_armor_highway_script_grab_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t cam = (uint16_t)(px + 0xFF80u);
    mmx_wram_w16(s, 0x1E5Eu, cam);
    mmx_wram_w16(s, 0x1E60u, cam);
    uint16_t target = (uint16_t)(px + 0x0020u);
    uint16_t vx = (target >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0178u : 0xFE88u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w8(s, 0x34u, 0x78u);
    s->a = 0x02u;
    object_anim_start(s);
}

void enemy_vile_armor_highway_script_grab_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        uint16_t target = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0x0020u);
        uint8_t facing = (target >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x40u : 0x00u;
        mmx_dp_w8(s, ARMOR_FACING, facing);
        s->a = 0x00u;
        object_anim_start(s);
    }
}

void enemy_vile_armor_highway_script_grab_approach(MmxState *s) {
    uint16_t diff = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0x0020u - mmx_dp_r16(s, OBJ_X_POS) + 0x0008u);
    if (diff < 0x0010u) {
        mmx_dp_w8(s, ARMOR_FACING, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x06u);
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

void enemy_vile_armor_highway_script_grab_lift(MmxState *s) {
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        s->y = 0x02u;
        s->a = 0xF6u;
        apu_queue_command_long(s);
        mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x48u);
        mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
        mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x28u);
        mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x01u);
        effect_dialogue_window_spawn_long(s);
        enemy_vile_armor_highway_spawn_enemy_dialogue_portrait(s);
        return;
    }
    if ((af & 0x40u) != 0u) {
        player_set_sub_state_30(s);
        enemy_vile_armor_highway_sync_grabbed_player_x(s);
    }
}

void enemy_vile_armor_highway_script_grab_nop(MmxState *s) {
    (void)s;
}

void enemy_vile_armor_highway_script_grab_spawn_zero(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x80u) != 0u) {
        enemy_vile_armor_highway_script_grab_nop(s);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x0Au);
    enemy_vile_armor_highway_spawn_enemy_zero_rescue(s);
}

void enemy_vile_armor_highway_sub_script_grab_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_highway_script_grab_init(s); break;
        case 0x02u: enemy_vile_armor_highway_script_grab_wait(s); break;
        case 0x04u: enemy_vile_armor_highway_script_grab_approach(s); break;
        case 0x06u: enemy_vile_armor_highway_script_grab_lift(s); break;
        case 0x08u: enemy_vile_armor_highway_script_grab_spawn_zero(s); break;
        case 0x0Au: enemy_vile_armor_highway_script_grab_nop(s); break;
        default: break;
    }
}

void enemy_vile_armor_highway_zero_hit_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, WRAM_PLAYER_FACING, 0x40u);
    s->a = 0x0Eu;
    object_anim_start(s);
}

void enemy_vile_armor_highway_zero_hit_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x30u, 0x04u);
        s->a = 0x09u;
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void enemy_vile_armor_highway_zero_hit_wait_zero(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x33u);
    enemy_table_collect_same_type(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x32u);
    uint16_t slot = mmx_wram_r16(s, WRAM_SCRATCH);
    if ((mmx_wram_r8(s, slot + 0x3Bu) & 0x01u) != 0u) {
        s->a = 0x1Eu;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_highway_sub_zero_hit_dispatch(MmxState *s) {
    enemy_vile_armor_highway_spawn_effect(s);
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_highway_zero_hit_init(s); break;
        case 0x02u: enemy_vile_armor_highway_zero_hit_anim(s); break;
        case 0x04u: enemy_vile_armor_highway_zero_hit_wait_zero(s); break;
        default: break;
    }
}

void enemy_vile_armor_highway_sub_retreat_jump(MmxState *s) {
    enemy_vile_armor_highway_spawn_effect(s);
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0500u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
        s->a = 0x050Au;
        object_anim_start(s);
    }
    object_apply_speed_y(s);
    if (0x0136u >= mmx_dp_r16(s, OBJ_Y_POS)) {
        mmx_dp_w16(s, OBJ_Y_POS, 0x0136u);
        s->a = 0x20u;
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_vile_armor_highway_retreat_wait_ship(MmxState *s) {
    uint16_t ship = mmx_dp_r16(s, 0x0Cu);
    if (mmx_wram_r8(s, ship + 0x02u) == 0x04u) {
        mmx_wram_w8(s, ship + 0x10u, 0x01u);
        mmx_dp_w8(s, 0x03u, 0x02u);
    }
    object_anim_advance(s);
}

void enemy_vile_armor_highway_retreat_board_shake(MmxState *s) {
    uint16_t ship = mmx_dp_r16(s, 0x0Cu);
    if (mmx_wram_r8(s, ship + 0x13u) != 0x01u) {
        return;
    }
    enemy_vile_armor_highway_apply_y_table(s, 0xCFFAu);
    dp_inc8(s, 0x34u);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t == 0u) {
        s->a = 0x22u;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_highway_retreat_board_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x04u);
    s->a = 0x09u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x34u, 0x00u);
    mmx_dp_w8(s, 0x35u, 0x04u);
    enemy_vile_armor_highway_retreat_board_shake(s);
}

void enemy_vile_armor_highway_sub_retreat_board_dispatch(MmxState *s) {
    enemy_vile_armor_highway_spawn_effect(s);
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_highway_retreat_wait_ship(s); break;
        case 0x02u: enemy_vile_armor_highway_retreat_board_init(s); break;
        case 0x04u: enemy_vile_armor_highway_retreat_board_shake(s); break;
        default: break;
    }
}

void enemy_vile_armor_highway_sub_retreat_fly_away(MmxState *s) {
    enemy_vile_armor_highway_spawn_effect(s);
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
        mmx_dp_w8(s, 0x34u, 0x2Au);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        dp_set_bits(s, 0x10u, 0x02u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_apply_speed_y(s);
}

void enemy_vile_armor_highway_intro_enter_land(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = 0x39u;
        apu_queue_sound_at_object_long(s);
        s->x = 0x02u;
        s->y = 0x01u;
        s->a = 0x0Au;
        camera_shake_y_start_at(s);
        armor_spawn_effect_dust(s);
        armor_spawn_effect_pair(s);
        s->a = 0x04u;
        object_anim_start(s);
        return;
    }
    object_apply_accel_down_left(s);
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(0xFA80u - vy) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA80u);
    }
}

void enemy_vile_armor_highway_intro_enter_jump(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0500u);
    s->a = 0x38u;
    apu_queue_sound_at_object_long(s);
    s->a = 0x0Cu;
    armor_spawn_effect_armor_spark(s);
    s->a = (uint16_t)((s->dp & 0xFF00u) | 0x03u);
    object_anim_start(s);
    enemy_vile_armor_highway_intro_enter_land(s);
}

void enemy_vile_armor_highway_intro_enter_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x34u, 0xB0u);
    }
    object_anim_advance(s);
}

void enemy_vile_armor_highway_intro_enter_wait_bgm(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        s->y = 0x02u;
        s->a = 0xF6u;
        apu_queue_command_long(s);
    }
}

void enemy_vile_armor_highway_intro_enter_start_fight(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            s->a = 0x24u;
            apu_play_song_long(s);
        }
        player_clear_sub_state(s);
        mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x00u);
        s->a = 0x04u;
        object_set_sub_state(s);
    }
}

void enemy_vile_armor_highway_sub_intro_enter_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_vile_armor_highway_intro_enter_jump(s); break;
        case 0x02u: enemy_vile_armor_highway_intro_enter_land(s); break;
        case 0x04u: enemy_vile_armor_highway_intro_enter_anim(s); break;
        case 0x06u: enemy_vile_armor_highway_intro_enter_wait_bgm(s); break;
        case 0x08u: enemy_vile_armor_highway_intro_enter_start_fight(s); break;
        default: break;
    }
}

void enemy_vile_armor_highway_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, ARMOR_FACING, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w8(s, 0x3Bu, 0x7Fu);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, 0x10u, 0x00u);
    mmx_dp_w8(s, 0x32u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCF3Bu);
    mmx_dp_w16(s, 0x36u, 0x0000u);
    mmx_dp_w16(s, 0x38u, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
}

void enemy_vile_armor_highway_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 73u) | mmx_dp_r8(s, ARMOR_FACING)));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_vile_armor_highway_sub_drop_in(s); break;
        case 0x02u: enemy_vile_armor_highway_sub_intro_wait(s); break;
        case 0x04u: enemy_vile_armor_highway_sub_decide(s); break;
        case 0x06u: enemy_vile_armor_highway_sub_walk(s); break;
        case 0x08u: enemy_vile_armor_highway_sub_pause_dispatch(s); break;
        case 0x0Au: enemy_vile_armor_highway_sub_jump(s); break;
        case 0x0Cu: enemy_vile_armor_highway_sub_dash(s); break;
        case 0x0Eu: enemy_vile_armor_highway_sub_dash(s); break;
        case 0x10u: enemy_vile_armor_highway_sub_punch_hold(s); break;
        case 0x12u: enemy_vile_armor_highway_sub_punch_recover(s); break;
        case 0x14u: enemy_vile_armor_highway_sub_fall(s); break;
        case 0x16u: enemy_vile_armor_highway_sub_land(s); break;
        case 0x18u: enemy_vile_armor_highway_sub_stun_shot_dispatch(s); break;
        case 0x1Au: enemy_vile_armor_highway_sub_script_grab_dispatch(s); break;
        case 0x1Cu: enemy_vile_armor_highway_sub_zero_hit_dispatch(s); break;
        case 0x1Eu: enemy_vile_armor_highway_sub_retreat_jump(s); break;
        case 0x20u: enemy_vile_armor_highway_sub_retreat_board_dispatch(s); break;
        case 0x22u: enemy_vile_armor_highway_sub_retreat_fly_away(s); break;
        case 0x24u: enemy_vile_armor_highway_sub_intro_enter_dispatch(s); break;
        case 0x26u: enemy_vile_armor_highway_sub_charge_dispatch(s); break;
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
        if (mmx_wram_r8(s, 0x1F1Du) == 0x1Cu && (mmx_dp_r8(s, 0x10u) & 0x40u) == 0u) {
            dp_set_bits(s, 0x10u, 0x40u);
            enemy_vile_armor_highway_spawn_effect_debris_14(s);
            enemy_vile_armor_highway_spawn_effect_explosion_spark(s);
            s->a = 0x1Cu;
            object_set_sub_state(s);
            wram_inc8(s, 0x1F3Bu);
            player_set_sub_state_2e(s);
        }
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
        uint8_t f = mmx_wram_r8(s, 0x1F1Bu);
        mmx_dp_w8(s, 0x3Au, f);
        mmx_dp_w8(s, ARMOR_FACING, f);
        if (mmx_dp_r8(s, 0x3Cu) == 0u) {
            mmx_dp_w8(s, 0x3Cu, 0x05u);
            s->a = 0x0Du;
            armor_spawn_effect_armor_spark(s);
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

void enemy_vile_armor_highway_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void enemy_vile_armor_highway(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_vile_armor_highway_state_init(s); break;
        case 0x02u: enemy_vile_armor_highway_state_active(s); break;
        case 0x04u: enemy_vile_armor_highway_state_delete(s); break;
        default: break;
    }
}
