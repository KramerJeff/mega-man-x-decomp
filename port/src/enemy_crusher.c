#include "mmx_enemy.h"

static void enemy_crusher_set_part_sub(MmxState *s, uint8_t sub) {
    uint16_t part = mmx_dp_r16(s, 0x34u);
    mmx_wram_w8(s, part + 0x02u, sub);
    mmx_wram_w8(s, part + 0x03u, 0x00u);
}

static void enemy_crusher_move_part(MmxState *s) {
    uint16_t part = mmx_dp_r16(s, 0x34u);
    mmx_wram_w16(s, part + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, part + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
}

void enemy_crusher(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_crusher_state_init(s); break;
    case 0x02u: enemy_crusher_state_active(s); break;
    case 0x04u: enemy_crusher_state_delete(s); break;
    default: break;
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, 0x33u)));
}

void enemy_crusher_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x28u, 0x01u);
    dp_set_bits(s, OBJ_ATTR, 0x30u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, OBJ_HP, 0x04u);
    enemy_table_collect_same_type(s);
    uint8_t count = (uint8_t)s->y;
    if (count >= 0x04u) {
        object_delete(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    if (count == 0x02u && mmx_wram_r8(s, mmx_wram_r16(s, WRAM_SCRATCH) + 0x12u) >= 0x04u) {
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    }
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    enemy_shot_table_find_free(s);
    uint16_t part = s->x;
    wram_inc8(s, part);
    mmx_wram_w8(s, part + 0x0Au, 0x09u);
    mmx_dp_w16(s, 0x34u, part);
    mmx_wram_w16(s, part + 0x0Cu, s->dp);
    mmx_wram_w16(s, part + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, part + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_wram_w16(s, part + 0x12u, (uint16_t)(mmx_dp_r16(s, OBJ_SPRITE_LIST) + 0x0002u));
    mmx_dp_w8(s, 0x33u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC8CBu);
    mmx_dp_w16(s, 0x3Bu, mmx_dp_r16(s, OBJ_X_POS));
}

void enemy_crusher_state_active(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_wram_w8(s, mmx_dp_r16(s, 0x34u) + 0x01u, 0x04u);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_crusher_sub_patrol(s); break;
    case 0x02u: enemy_crusher_sub_turn(s); break;
    case 0x04u: enemy_crusher_sub_attack_dispatch(s); break;
    case 0x06u: enemy_crusher_sub_die(s); break;
    default: break;
    }
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 30u));
    object_update_visibility(s);
    if (enemy_shots_hit(s)) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        if (enemy_out_of_hp(s)) {
            uint16_t part = mmx_dp_r16(s, 0x34u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
            mmx_wram_w8(s, part + 0x2Au, 0x7Fu);
            if ((mmx_wram_r8(s, part + 0x27u) & 0x7Fu) != 0u) {
                enemy_crusher_set_part_sub(s, 0x08u);
            }
            return;
        }
    }
    enemy_contact_damage(s);
}

void enemy_crusher_sub_patrol(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        enemy_crusher_set_part_sub(s, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, ((mmx_dp_r8(s, 0x33u) & 0x40u) != 0u) ? 0x00C0u : 0xFF40u);
        mmx_dp_w8(s, 0x36u, 0x20u);
        enemy_anim_start(s, 0x01u);
        return;
    }
    uint16_t drift = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_dp_r16(s, 0x3Bu));
    bool left_of_home = (drift & 0x8000u) != 0u;
    mmx_wram_w16(s, WRAM_SCRATCH, drift);
    if ((left_of_home ? (uint16_t)(0u - drift) : drift) >= 0x0040u) {
        mmx_dp_w16(s, OBJ_X_SPEED, left_of_home ? 0x00C0u : 0xFF40u);
        mmx_dp_w8(s, 0x33u, left_of_home ? 0x40u : 0x00u);
    }
    object_apply_speed_x(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        dp_negate16(s, OBJ_X_SPEED);
        dp_flip_bits(s, 0x33u, 0x40u);
    }
    if (mmx_dp_r8(s, 0x36u) != 0u) {
        dp_dec8(s, 0x36u);
    } else if ((mmx_dp_r8(s, OBJ_X_POS) & 0x0Fu) == 0u) {
        enemy_crusher_probe_below_sides(s);
        if (s->z) {
            enemy_set_sub(s, 0x02u);
            return;
        }
        mmx_dp_w8(s, 0x36u, 0x1Eu);
    }
    object_anim_advance(s);
    enemy_crusher_move_part(s);
}

void enemy_crusher_sub_turn(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        enemy_crusher_set_part_sub(s, 0x02u);
        enemy_anim_start(s, 0x02u);
        return;
    }
    if (enemy_anim_ended(s)) {
        enemy_set_sub(s, 0x04u);
        enemy_crusher_set_part_sub(s, 0x04u);
        mmx_dp_w16(s, 0x37u, 0x0002u);
    }
    object_anim_advance(s);
    enemy_crusher_move_part(s);
}

void enemy_crusher_sub_attack_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_crusher_attack_init(s); break;
    case 0x02u: enemy_crusher_attack_spawn_claw(s); break;
    case 0x04u: enemy_crusher_attack_wait_claw(s); break;
    case 0x06u: enemy_crusher_attack_rise(s); break;
    case 0x08u: enemy_crusher_attack_wait_reset(s); break;
    case 0x0Au: enemy_crusher_attack_rebound(s); break;
    default: break;
    }
}

void enemy_crusher_attack_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w16(s, 0x39u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_dp_w8(s, 0x36u, 0x08u);
    enemy_anim_start(s, 0x0Cu);
}

void enemy_crusher_attack_spawn_claw(MmxState *s) {
    if (dp_dec8(s, 0x36u) != 0u) {
        if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
            dp_add16(s, OBJ_X_POS, mmx_dp_r16(s, 0x37u));
            dp_negate16(s, 0x37u);
        }
        object_anim_advance(s);
        enemy_crusher_move_part(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STEP, 0x04u);
    mmx_dp_w16(s, 0x37u, 0x0000u);
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x10u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
}

void enemy_crusher_attack_wait_claw(MmxState *s) {
    uint8_t signal = mmx_dp_r8(s, 0x37u);
    if ((signal & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x0Au);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
        return;
    }
    if (signal != 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x06u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
    }
    object_anim_advance(s);
}

void enemy_crusher_attack_rise(MmxState *s) {
    object_apply_speed_y(s);
    if (mmx_dp_r16(s, 0x39u) >= mmx_dp_r16(s, OBJ_Y_POS)) {
        mmx_dp_w8(s, OBJ_STEP, 0x08u);
    }
    object_anim_advance(s);
}

void enemy_crusher_attack_wait_reset(MmxState *s) {
    if (mmx_dp_r8(s, 0x37u) == 0u) {
        enemy_set_sub(s, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_crusher_attack_rebound(MmxState *s) {
    object_apply_accel_up_left(s);
    if (((uint8_t)(mmx_dp_r8(s, OBJ_Y_SPEED + 1u) - 0x02u) & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
        mmx_dp_w8(s, 0x37u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_crusher_sub_die(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    object_spawn_effect_here(s);
    enemy_drop(s, 0x03u);
}

void enemy_crusher_state_delete(MmxState *s) {
    object_delete(s);
}

void enemy_crusher_probe_below_sides(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0xF8u);
    enemy_crusher_scan_below(s);
    if (s->z) {
        mmx_dp_w8(s, OBJ_PROBE_X, 0x08u);
        enemy_crusher_scan_below(s);
    }
}

void enemy_crusher_scan_below(MmxState *s) {
    uint16_t top = mmx_dp_r16(s, OBJ_Y_POS);
    bool found = false;
    mmx_dp_w8(s, 0x36u, 0x10u);
    mmx_dp_w16(s, 0x37u, top);
    do {
        object_probe_tile_long(s);
        uint8_t tile = get_a8(s);
        if (tile == 0x35u || tile == 0x3Bu) {
            found = true;
            break;
        }
        if (tile == 0x34u || (tile != 0x00u && tile < 0x0Du)) {
            break;
        }
        dp_add16(s, OBJ_Y_POS, 0x0010u);
    } while (dp_dec8(s, 0x36u) != 0u);
    mmx_dp_w16(s, OBJ_Y_POS, top);
    s->z = found || top == 0u;
}
