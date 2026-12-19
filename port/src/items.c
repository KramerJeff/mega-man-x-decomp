#include "mmx_routines.h"

void item_collide_terrain(MmxState *s) {
    if (mmx_dp_r8(s, 0x28u) != 0u) {
        return;
    }
    uint8_t saved = mmx_dp_r8(s, 0x30u);
    mmx_dp_w8(s, 0x30u, 0u);
    object_collide_terrain(s);
    mmx_dp_w8(s, 0x30u, saved);
}

void weapon_energy_refill_owned(MmxState *s) {
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;

    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0u);
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)((uint16_t)mmx_dp_r8(s, 0x27u) << 8));
    for (uint8_t x = 2u; x < 0x12u; x = (uint8_t)(x + 2u)) {
        uint16_t w = mmx_wram_r16(s, (uint32_t)(WRAM_WEAPON_ENERGY - 2u + x));
        if ((w & 0x4000u) == 0u) {
            continue;
        }
        uint16_t e = (uint16_t)(w & 0x3FFFu);
        if (e >= 0x1C00u) {
            continue;
        }
        uint16_t sum = (uint16_t)(e + mmx_wram_r16(s, WRAM_SCRATCH));
        if (sum >= 0x1C00u) {
            uint16_t rem = (uint16_t)(sum - 0x1C00u);
            mmx_wram_w16(s, WRAM_SCRATCH, rem);
            if (rem != 0u) {
                mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 2u) + 1u));
            }
            sum = 0x1C00u;
        }
        mmx_wram_w16(s, (uint32_t)(WRAM_WEAPON_ENERGY - 2u + x), (uint16_t)(sum | 0xC000u));
        s->a = 0x000Du;
        apu_queue_sound_long(s);
        if (mmx_wram_r16(s, WRAM_SCRATCH + 2u) == 0u) {
            break;
        }
    }

    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void item_01_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, 0x28u, 0u);
    mmx_dp_w8(s, 0x26u, 0xFFu);
    uint8_t attr = (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x30u) | 0x04u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x2Fu, attr);
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu);
    mmx_dp_w16(s, OBJ_HITBOX, (p == 0u) ? 0xD8A5u : 0xD89Bu);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x07u);
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(p + 1u));
    object_anim_start(s);
}

void item_01_collect_init(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    uint8_t amt = ((mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu) == 0u) ? 0x08u : 0x02u;
    mmx_dp_w8(s, 0x27u, amt);
    uint8_t w = mmx_wram_r8(s, WRAM_PLAYER_WEAPON);
    if (w == 0u || (mmx_wram_r8(s, (uint32_t)(WRAM_WEAPON_ENERGY - 1u + w)) & 0x3Fu) == 0x1Cu) {
        weapon_energy_refill_owned(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 1u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 1u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 1u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 1u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 1u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 1u);
    mmx_wram_w8(s, WRAM_OBJ_SKIP_PLAYER, 1u);
    mmx_wram_w8(s, 0x0BB6u, 1u);
    mmx_dp_w8(s, OBJ_ACTIVE, (uint8_t)(mmx_dp_r8(s, OBJ_ACTIVE) | 0x80u));
    mmx_dp_w8(s, 0x26u, 0x04u);
    player_freeze(s);
}

void item_01_collect_refill_step(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x26u) - 1u);
    mmx_dp_w8(s, 0x26u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x26u, 0x04u);
    uint8_t w = mmx_wram_r8(s, WRAM_PLAYER_WEAPON);
    uint16_t val = (uint16_t)((mmx_wram_r16(s, (uint32_t)(WRAM_SUB_TANKS + 2u + w)) & 0x3FFFu) + 0x0100u);
    if (val >= 0x1C00u) {
        uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x27u) - 1u);
        if (rem != 0u) {
            mmx_dp_w8(s, 0x27u, rem);
            weapon_energy_refill_owned(s);
        }
        mmx_dp_w8(s, 0x03u, 0x04u);
        val = 0x1C00u;
    }
    mmx_wram_w16(s, (uint32_t)(WRAM_SUB_TANKS + 2u + w), (uint16_t)(val | 0xC000u));
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
    apu_queue_sound_long(s);
    uint8_t left = (uint8_t)(mmx_dp_r8(s, 0x27u) - 1u);
    mmx_dp_w8(s, 0x27u, left);
    if (left == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void item_01_collect_unfreeze(MmxState *s) {
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0u);
    mmx_wram_w8(s, WRAM_OBJ_SKIP_PLAYER, 0u);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, OBJ_ACTIVE, (uint8_t)(mmx_dp_r8(s, OBJ_ACTIVE) & 0x7Fu));
    player_unfreeze(s);
}

void item_01_state_collect(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0u: item_01_collect_init(s); break;
        case 2u: item_01_collect_refill_step(s); break;
        case 4u: item_01_collect_unfreeze(s); break;
        default: break;
    }
}

static bool item_check_player_overlap(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return false;
    }
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    s->x8 = true;
    return s->c;
}

void item_01_sub_pop_init(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) ? 0u : 0x02F5u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x37u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x08u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        return;
    }
    object_apply_accel_down_left(s);
    object_update_visibility(s);
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        return;
    }
    item_collide_terrain(s);
    if (item_check_player_overlap(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0u);
        item_01_state_collect(s);
        return;
    }
    object_anim_advance(s);
}

void item_01_sub_fall(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x2Fu, 0u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        if ((mmx_dp_r8(s, 0x26u) & 0x80u) != 0u) {
            mmx_dp_w8(s, 0x26u, 0xF0u);
        }
        mmx_dp_w8(s, 0x27u, 0u);
    }
    object_apply_accel_down_left(s);
    if (((uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - 0xFB00u) & 0x8000u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFB00u);
    }
    if (mmx_dp_r8(s, 0x26u) >= 0x3Cu || (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        object_update_visibility(s);
    }
    item_collide_terrain(s);
    if (item_check_player_overlap(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0u);
        item_01_state_collect(s);
        return;
    }
    object_anim_advance(s);
}

void item_01_sub_grounded(MmxState *s) {
    item_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        return;
    }
    bool visible = true;
    if (mmx_dp_r8(s, 0x28u) == 0u && (mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
        uint8_t t = mmx_dp_r8(s, 0x26u);
        if (t < 0x3Cu) {
            mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) - 1u));
        }
        t--;
        mmx_dp_w8(s, 0x26u, t);
        if (t == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            return;
        }
        if ((mmx_dp_r8(s, 0x27u) & 0x01u) != 0u) {
            visible = false;
        }
    }
    if (visible) {
        object_update_visibility(s);
    }
    if (item_check_player_overlap(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0u);
        item_01_state_collect(s);
        return;
    }
    object_anim_advance(s);
}

void item_01_state_wait_pickup(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
            object_delete(s);
            return;
        }
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: item_01_sub_pop_init(s); break;
        case 2u: item_01_sub_fall(s); break;
        case 4u: item_01_sub_grounded(s); break;
        case 6u: item_01_state_collect(s); break;
        default: break;
    }
}

void item_01_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void item_type_01(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_01_state_init(s); break;
        case 2u: item_01_state_wait_pickup(s); break;
        case 4u: item_01_state_delete(s); break;
        default: break;
    }
}

static void item_04_collect_life(MmxState *s) {
    uint8_t lives = mmx_wram_r8(s, WRAM_LIVES);
    if (lives > 0x09u) {
        mmx_wram_w8(s, WRAM_LIVES, 0x09u);
    } else if (lives < 0x09u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x28u);
        apu_queue_sound_long(s);
        mmx_wram_w8(s, WRAM_LIVES, (uint8_t)(lives + 1u));
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
}

void item_04_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, 0x28u, 0u);
    mmx_dp_w8(s, 0x26u, 0xFFu);
    uint8_t attr = (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x30u) | 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x2Fu, attr);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD8B3u);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x11u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
}

void item_04_sub_pop_init(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) ? 0u : 0x02F5u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x37u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x08u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        return;
    }
    object_apply_accel_down_left(s);
    object_update_visibility(s);
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        return;
    }
    item_collide_terrain(s);
    if (item_check_player_overlap(s)) {
        item_04_collect_life(s);
        return;
    }
    object_anim_advance(s);
}

void item_04_sub_fall(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x2Fu, 0u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        if ((mmx_dp_r8(s, 0x26u) & 0x80u) != 0u) {
            mmx_dp_w8(s, 0x26u, 0xF0u);
        }
        mmx_dp_w8(s, 0x27u, 0u);
    }
    object_apply_accel_down_left(s);
    if (((uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - 0xFB00u) & 0x8000u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFB00u);
    }
    if (mmx_dp_r8(s, 0x26u) >= 0x3Cu || (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        object_update_visibility(s);
    }
    item_collide_terrain(s);
    if (item_check_player_overlap(s)) {
        item_04_collect_life(s);
        return;
    }
    object_anim_advance(s);
}

void item_04_sub_grounded(MmxState *s) {
    item_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        return;
    }
    bool visible = true;
    if (mmx_dp_r8(s, 0x28u) == 0u && (mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
        uint8_t t = mmx_dp_r8(s, 0x26u);
        if (t < 0x3Cu) {
            mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) - 1u));
        }
        t--;
        mmx_dp_w8(s, 0x26u, t);
        if (t == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            return;
        }
        if ((mmx_dp_r8(s, 0x27u) & 0x01u) != 0u) {
            visible = false;
        }
    }
    if (visible) {
        object_update_visibility(s);
    }
    if (item_check_player_overlap(s)) {
        item_04_collect_life(s);
        return;
    }
    object_anim_advance(s);
}

void item_04_state_wait_pickup(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
            object_delete(s);
            return;
        }
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: item_04_sub_pop_init(s); break;
        case 2u: item_04_sub_fall(s); break;
        case 4u: item_04_sub_grounded(s); break;
        default: break;
    }
}

void item_04_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void item_type_04(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_04_state_init(s); break;
        case 2u: item_04_state_wait_pickup(s); break;
        case 4u: item_04_state_delete(s); break;
        default: break;
    }
}
