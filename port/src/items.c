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

void item_weapon_energy_state_init(MmxState *s) {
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
    set_a8(s, (uint8_t)(p + 1u));
    object_anim_start(s);
}

void item_weapon_energy_collect_init(MmxState *s) {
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
    dp_set_bits(s, OBJ_ACTIVE, 0x80u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    player_freeze(s);
}

void item_weapon_energy_collect_refill_step(MmxState *s) {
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
    set_a8(s, 0x0Cu);
    apu_queue_sound_long(s);
    uint8_t left = (uint8_t)(mmx_dp_r8(s, 0x27u) - 1u);
    mmx_dp_w8(s, 0x27u, left);
    if (left == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void item_weapon_energy_collect_unfreeze(MmxState *s) {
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

void item_weapon_energy_state_collect(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0u: item_weapon_energy_collect_init(s); break;
        case 2u: item_weapon_energy_collect_refill_step(s); break;
        case 4u: item_weapon_energy_collect_unfreeze(s); break;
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

void item_weapon_energy_sub_pop_init(MmxState *s) {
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
        item_weapon_energy_state_collect(s);
        return;
    }
    object_anim_advance(s);
}

void item_weapon_energy_sub_fall(MmxState *s) {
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
        item_weapon_energy_state_collect(s);
        return;
    }
    object_anim_advance(s);
}

void item_weapon_energy_sub_grounded(MmxState *s) {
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
            dp_dec8(s, 0x27u);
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
        item_weapon_energy_state_collect(s);
        return;
    }
    object_anim_advance(s);
}

void item_weapon_energy_state_wait_pickup(MmxState *s) {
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
        case 0u: item_weapon_energy_sub_pop_init(s); break;
        case 2u: item_weapon_energy_sub_fall(s); break;
        case 4u: item_weapon_energy_sub_grounded(s); break;
        case 6u: item_weapon_energy_state_collect(s); break;
        default: break;
    }
}

void item_weapon_energy_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void item_weapon_energy(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_weapon_energy_state_init(s); break;
        case 2u: item_weapon_energy_state_wait_pickup(s); break;
        case 4u: item_weapon_energy_state_delete(s); break;
        default: break;
    }
}

static void item_extra_life_collect_life(MmxState *s) {
    uint8_t lives = mmx_wram_r8(s, WRAM_LIVES);
    if (lives > 0x09u) {
        mmx_wram_w8(s, WRAM_LIVES, 0x09u);
    } else if (lives < 0x09u) {
        set_a8(s, 0x28u);
        apu_queue_sound_long(s);
        mmx_wram_w8(s, WRAM_LIVES, (uint8_t)(lives + 1u));
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
}

void item_extra_life_state_init(MmxState *s) {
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

void item_extra_life_sub_pop_init(MmxState *s) {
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
        item_extra_life_collect_life(s);
        return;
    }
    object_anim_advance(s);
}

void item_extra_life_sub_fall(MmxState *s) {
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
        item_extra_life_collect_life(s);
        return;
    }
    object_anim_advance(s);
}

void item_extra_life_sub_grounded(MmxState *s) {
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
            dp_dec8(s, 0x27u);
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
        item_extra_life_collect_life(s);
        return;
    }
    object_anim_advance(s);
}

void item_extra_life_state_wait_pickup(MmxState *s) {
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
        case 0u: item_extra_life_sub_pop_init(s); break;
        case 2u: item_extra_life_sub_fall(s); break;
        case 4u: item_extra_life_sub_grounded(s); break;
        default: break;
    }
}

void item_extra_life_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void item_extra_life(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_extra_life_state_init(s); break;
        case 2u: item_extra_life_state_wait_pickup(s); break;
        case 4u: item_extra_life_state_delete(s); break;
        default: break;
    }
}

void item_health_energy_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, 0x28u, 0u);
    mmx_dp_w8(s, 0x26u, 0xFFu);
    uint8_t attr = (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x30u) | 0x04u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x2Fu, attr);
    uint8_t param = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu);
    mmx_dp_w16(s, OBJ_HITBOX, (param == 0u) ? 0xD8A5u : 0xD89Bu);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x12u);
    set_a8(s, (uint8_t)(param + 1u));
    object_anim_start(s);
}

void item_health_energy_collect_init(MmxState *s) {
    uint8_t hp = (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if (hp == mmx_wram_r8(s, WRAM_MAX_HEALTH)) {
        mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu));
        for (uint8_t i = 0u; i < 4u; i++) {
            uint8_t v = mmx_wram_r8(s, WRAM_SUB_TANKS + i);
            if ((v & 0x80u) != 0u && v < 0x8Eu) {
                set_a8(s, 0x0Du);
                apu_queue_sound_long(s);
                v++;
                mmx_wram_w8(s, WRAM_SUB_TANKS + i, v);
                if (v == 0x8Eu) {
                    set_a8(s, 0x2Bu);
                    apu_queue_sound_long(s);
                    mmx_dp_w8(s, OBJ_STATE, 0x04u);
                    return;
                }
                if (mmx_wram_r8(s, WRAM_SCRATCH) != 0u) {
                    mmx_dp_w8(s, OBJ_STATE, 0x04u);
                    return;
                }
                v++;
                mmx_wram_w8(s, WRAM_SUB_TANKS + i, v);
                if (v == 0x8Eu) {
                    set_a8(s, 0x2Bu);
                    apu_queue_sound_long(s);
                    mmx_dp_w8(s, OBJ_STATE, 0x04u);
                    return;
                }
                mmx_dp_w8(s, 0x03u, 0x06u);
                mmx_dp_w8(s, 0x26u, 0x04u);
                return;
            }
        }
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_SKIP_PLAYER, 0x01u);
    mmx_wram_w8(s, 0x0BB6u, 0x01u);
    dp_set_bits(s, OBJ_ACTIVE, 0x80u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, 0x27u, ((mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu) == 0u) ? 0x08u : 0x02u);
    player_freeze(s);
}

void item_health_energy_collect_refill_step(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x26u) - 1u);
    mmx_dp_w8(s, 0x26u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x26u, 0x04u);
    uint8_t hp = (uint8_t)((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) + 1u);
    uint8_t max_hp = mmx_wram_r8(s, WRAM_MAX_HEALTH);
    if (hp >= max_hp) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        hp = max_hp;
    }
    mmx_wram_w8(s, WRAM_PLAYER_HEALTH, (uint8_t)(hp | 0x80u));
    set_a8(s, 0x0Cu);
    apu_queue_sound_long(s);
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x27u) - 1u);
    mmx_dp_w8(s, 0x27u, rem);
    if (rem == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void item_health_energy_collect_unfreeze(MmxState *s) {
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

void item_health_energy_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void item_health_energy_collect_play_sound(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x26u) - 1u);
    mmx_dp_w8(s, 0x26u, t);
    if (t != 0u) {
        return;
    }
    set_a8(s, 0x0Du);
    apu_queue_sound_long(s);
    item_health_energy_state_delete(s);
}

void item_health_energy_state_collect_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0u: item_health_energy_collect_init(s); break;
        case 2u: item_health_energy_collect_refill_step(s); break;
        case 4u: item_health_energy_collect_unfreeze(s); break;
        case 6u: item_health_energy_collect_play_sound(s); break;
        default: break;
    }
}

void item_health_energy_sub_pop_init(MmxState *s) {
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
        item_health_energy_state_collect_dispatch(s);
    }
}

void item_health_energy_sub_fall(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x2Fu, 0u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0u);
        if ((mmx_dp_r8(s, 0x26u) & 0x80u) != 0u) {
            mmx_dp_w8(s, 0x26u, 0xF0u);
            if ((mmx_wram_r8(s, WRAM_COPY_CHECK_SPAWN_COUNT) & 0x80u) != 0u) {
                mmx_dp_w8(s, 0x26u, 0x06u);
            }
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
        item_health_energy_state_collect_dispatch(s);
    }
}

void item_health_energy_sub_grounded(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        uint8_t anim_idx = (uint8_t)((mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu) + 2u);
        s->a = (uint16_t)((s->a & 0xFF00u) | anim_idx);
        object_anim_start(s);
    }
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
            dp_dec8(s, 0x27u);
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
        item_health_energy_state_collect_dispatch(s);
        return;
    }
    object_anim_advance(s);
}

void item_health_energy_state_wait_pickup(MmxState *s) {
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
        case 0u: item_health_energy_sub_pop_init(s); break;
        case 2u: item_health_energy_sub_fall(s); break;
        case 4u: item_health_energy_sub_grounded(s); break;
        case 6u: item_health_energy_state_collect_dispatch(s); break;
        default: break;
    }
}

void item_health_energy(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_health_energy_state_init(s); break;
        case 2u: item_health_energy_state_wait_pickup(s); break;
        case 4u: item_health_energy_state_delete(s); break;
        default: break;
    }
}

void item_sub_tank_state_init(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & mmx_dp_r8(s, OBJ_PARAM)) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, 0x28u, 0u);
    mmx_dp_w8(s, 0x26u, 0xFFu);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 140u));
    uint8_t attr = (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x30u) | 0x04u);
    attr |= (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 140u) & 0x01u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    s->a = 0xD8BDu;
    mmx_dp_w16(s, OBJ_HITBOX, 0xD8BDu);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x96u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
}

void item_sub_tank_sub_fall_init(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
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
        mmx_wram_w8(s, 0x1F3Bu, 0x06u);
    }
    object_anim_advance(s);
}

void item_sub_tank_sub_fall(MmxState *s) {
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
        mmx_wram_w8(s, 0x1F3Bu, 0x06u);
    }
    object_anim_advance(s);
}

void item_sub_tank_sub_grounded(MmxState *s) {
    item_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        return;
    }
    bool visible = true;
    if (mmx_dp_r8(s, 0x28u) == 0u && mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        uint8_t t = mmx_dp_r8(s, 0x26u);
        if (t < 0x3Cu) {
            dp_dec8(s, 0x27u);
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
        mmx_wram_w8(s, 0x1F3Bu, 0x06u);
    }
    object_anim_advance(s);
}

void item_sub_tank_collected_grant(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    bool granted = false;
    for (uint8_t i = 0u; i < 4u; i++) {
        if ((mmx_wram_r8(s, WRAM_SUB_TANKS + i) & 0x80u) == 0u) {
            mmx_wram_w8(s, WRAM_SUB_TANKS + i, 0x80u);
            mmx_wram_w8(s, WRAM_UPGRADE_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) | mmx_dp_r8(s, OBJ_PARAM)));
            granted = true;
            break;
        }
    }
    if (!granted) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0x01u);
    mmx_wram_w8(s, 0x0BB6u, 0x01u);
    dp_set_bits(s, OBJ_ACTIVE, 0x80u);
    player_freeze(s);
    mmx_dp_w8(s, 0x27u, 0x50u);
    set_a8(s, 0x29u);
    apu_queue_sound_long(s);
}

void item_sub_tank_collected_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x27u) - 1u);
    mmx_dp_w8(s, 0x27u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void item_sub_tank_collected_unfreeze(MmxState *s) {
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0u);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, OBJ_ACTIVE, (uint8_t)(mmx_dp_r8(s, OBJ_ACTIVE) & 0x7Fu));
    player_unfreeze(s);
}

void item_sub_tank_state_collected(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0u: item_sub_tank_collected_grant(s); break;
        case 2u: item_sub_tank_collected_wait(s); break;
        case 4u: item_sub_tank_collected_unfreeze(s); break;
        default: break;
    }
}

void item_sub_tank_state_wait_pickup(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: item_sub_tank_sub_fall_init(s); break;
        case 2u: item_sub_tank_sub_fall(s); break;
        case 4u: item_sub_tank_sub_grounded(s); break;
        case 6u: item_sub_tank_state_collected(s); break;
        default: break;
    }
}

void item_sub_tank_collected_delete(MmxState *s) {
    mmx_wram_w8(s, 0x1F3Bu, 0u);
    object_delete_keep_record(s);
}

void item_sub_tank(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_sub_tank_state_init(s); break;
        case 2u: item_sub_tank_state_wait_pickup(s); break;
        case 4u: item_sub_tank_collected_delete(s); break;
        default: break;
    }
}

void item_heart_tank_state_init(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_PARAM) & mmx_wram_r8(s, WRAM_HEART_TANK_FLAGS)) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x28u, 0u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 54u));
    uint8_t base_attr = (uint8_t)(mmx_wram_r8(s, 0x0BB9u) & 0x30u);
    mmx_wram_w8(s, WRAM_SCRATCH, base_attr);
    uint8_t attr = (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 54u) | base_attr);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x2Fu, attr);
    s->a = 0xDAA3u;
    mmx_dp_w16(s, OBJ_HITBOX, 0xDAA3u);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x38u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
}

void item_heart_tank_collected_init(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    mmx_wram_w8(s, WRAM_HEART_TANK_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_HEART_TANK_FLAGS) | mmx_dp_r8(s, OBJ_PARAM)));
    if (mmx_wram_r8(s, WRAM_MAX_HEALTH) >= 0x20u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0x01u);
    mmx_wram_w8(s, 0x0BB6u, 0x01u);
    dp_set_bits(s, OBJ_ACTIVE, 0x80u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    player_freeze(s);
    mmx_dp_w8(s, 0x27u, 0x50u);
    set_a8(s, 0x29u);
    apu_queue_sound_long(s);
}

void item_heart_tank_collected_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x27u) - 1u);
    mmx_dp_w8(s, 0x27u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x27u, 0x02u);
    }
}

void item_heart_tank_collected_grow_max(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
    } else {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x26u) - 1u);
        mmx_dp_w8(s, 0x26u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x26u, 0x04u);
            uint8_t max_hp = (uint8_t)(mmx_wram_r8(s, WRAM_MAX_HEALTH) + 1u);
            if (max_hp >= 0x20u) {
                mmx_dp_w8(s, 0x03u, 0x06u);
                max_hp = 0x20u;
            }
            mmx_wram_w8(s, WRAM_MAX_HEALTH, max_hp);
            uint8_t hp = (uint8_t)((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) + 1u) | 0x80u);
            mmx_wram_w8(s, WRAM_PLAYER_HEALTH, hp);
            set_a8(s, 0x0Cu);
            apu_queue_sound_long(s);
            uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x27u) - 1u);
            mmx_dp_w8(s, 0x27u, rem);
            if (rem == 0u) {
                mmx_dp_w8(s, 0x03u, 0x06u);
            }
        }
    }
    for (int x = 0x18; x >= 0; x -= 4) {
        uint32_t addr = WRAM_OAM_BUFFER + 3u + (uint32_t)x;
        mmx_wram_w8(s, addr, (uint8_t)(mmx_wram_r8(s, addr) ^ 0x04u));
    }
}

void item_heart_tank_collected_finish(MmxState *s) {
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0u);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, OBJ_ACTIVE, (uint8_t)(mmx_dp_r8(s, OBJ_ACTIVE) & 0x7Fu));
    player_unfreeze(s);
    for (int x = 0x18; x >= 0; x -= 4) {
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 3u + (uint32_t)x, 0x34u);
    }
}

void item_heart_tank_state_collected(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0u: item_heart_tank_collected_init(s); break;
        case 2u: item_heart_tank_collected_wait(s); break;
        case 4u: item_heart_tank_collected_grow_max(s); break;
        case 6u: item_heart_tank_collected_finish(s); break;
        default: break;
    }
}

void item_heart_tank_sub_fall_init(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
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
        mmx_wram_w8(s, 0x1F3Bu, 0x06u);
        item_heart_tank_state_collected(s);
    }
}

void item_heart_tank_sub_fall(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x2Fu, 0u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    object_apply_accel_down_left(s);
    if (((uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - 0xFB00u) & 0x8000u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFB00u);
    }
    object_update_visibility(s);
    item_collide_terrain(s);
    if (item_check_player_overlap(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0u);
        mmx_wram_w8(s, 0x1F3Bu, 0x06u);
        item_heart_tank_state_collected(s);
        return;
    }
    object_anim_advance(s);
}

void item_heart_tank_sub_grounded(MmxState *s) {
    item_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        return;
    }
    object_update_visibility(s);
    if (item_check_player_overlap(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0u);
        mmx_wram_w8(s, 0x1F3Bu, 0x06u);
        item_heart_tank_state_collected(s);
        return;
    }
    object_anim_advance(s);
}

void item_heart_tank_state_wait_pickup(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: item_heart_tank_sub_fall_init(s); break;
        case 2u: item_heart_tank_sub_fall(s); break;
        case 4u: item_heart_tank_sub_grounded(s); break;
        case 6u: item_heart_tank_state_collected(s); break;
        default: break;
    }
}

void item_heart_tank_collected_delete(MmxState *s) {
    mmx_wram_w8(s, 0x1F3Bu, 0u);
    object_delete_keep_record(s);
}

void item_heart_tank(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_heart_tank_state_init(s); break;
        case 2u: item_heart_tank_state_wait_pickup(s); break;
        case 4u: item_heart_tank_collected_delete(s); break;
        default: break;
    }
}

void item_drop_platform_state_init(MmxState *s) {
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    if (px >= ox) {
        object_delete(s);
        return;
    }
    s->a = (uint16_t)(px - ox);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ANIM, 0x5Cu);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 91u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 91u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x2Cu, 0u);
}

void item_drop_platform_state_wait_trigger(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, 0x2Cu) | mmx_wram_r8(s, 0x1F45u)) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        set_a8(s, 0x02u);
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, OBJ_PARAM, 0x10u);
    }
}

void item_drop_platform_state_fall(MmxState *s) {
    object_anim_advance(s);
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    if (p != 0u) {
        mmx_dp_w8(s, OBJ_PARAM, (uint8_t)(p - 1u));
        return;
    }
    object_apply_accel_down(s);
}

void item_drop_platform(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_drop_platform_state_init(s); break;
        case 2u: item_drop_platform_state_wait_trigger(s); break;
        case 4u: item_drop_platform_state_fall(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xDB46u);
    object_platform_collide_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDB4Au);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    object_update_visibility(s);
}

void item_blizzard_machine_fill_bg3_map(MmxState *s) {
    uint16_t flip = (uint16_t)((uint16_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u) << 8);
    mmx_dp_w16(s, OBJ_Y_SPEED, flip);
    mmx_wram_w16(s, WRAM_BG3_VSCROLL, 0u);
    mmx_wram_w16(s, WRAM_BG3_HSCROLL, 0u);
    uint16_t x = 0u;
    while (x < 0x0800u) {
        uint16_t w0 = (uint16_t)(0x20FCu | flip);
        uint16_t w1 = (uint16_t)(0x20FDu | flip);
        for (int i = 0; i < 16; i++) {
            mmx_wram_w16(s, 0x1E000u + x, w0);
            mmx_wram_w16(s, 0x1E002u + x, w1);
            x = (uint16_t)(x + 4u);
        }
        uint16_t w2 = (uint16_t)(0x20FEu | flip);
        uint16_t w3 = (uint16_t)(0x20FFu | flip);
        for (int i = 0; i < 16; i++) {
            mmx_wram_w16(s, 0x1E000u + x, w2);
            mmx_wram_w16(s, 0x1E002u + x, w3);
            x = (uint16_t)(x + 4u);
        }
    }
    uint8_t q = mmx_wram_r8(s, WRAM_VRAM_QUEUE_SIZE);
    mmx_wram_w16(s, WRAM_VRAM_QUEUE + 1u + q, 0x0800u);
    mmx_wram_w16(s, WRAM_VRAM_QUEUE + 3u + q, 0x0800u);
    mmx_wram_w16(s, WRAM_VRAM_QUEUE + 5u + q, 0xE000u);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE + 7u + q, 0x7Fu);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE + q, 0x80u);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE_SIZE, (uint8_t)(q + 8u));
}

static void item_blizzard_machine_check_boss_dead(MmxState *s) {
    uint16_t boss = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint16_t)(boss + 0x27u)) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_X_SPEED, 0x20u);
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_wram_w8(s, WRAM_VRAM_CLEAR_MASK, (uint8_t)(mmx_wram_r8(s, WRAM_VRAM_CLEAR_MASK) | 0x04u));
        mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    }
}

void item_blizzard_machine_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x13u);
    mmx_dp_w8(s, OBJ_X_SPEED + 1u, 0u);
    mmx_wram_w8(s, 0x1F3Fu, 0u);
    mmx_dp_w8(s, OBJ_ANIM, 0x67u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 97u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 97u));
    set_a8(s, 0x0Cu);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_X_SPEED, 0x10u);
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0080u));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x000Cu));
}

void item_blizzard_machine_state_descend(MmxState *s) {
    dp_add16(s, OBJ_Y_POS, 1u);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_SPEED) - 1u);
    mmx_dp_w8(s, OBJ_X_SPEED, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
}

void item_blizzard_machine_state_idle(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_X_SPEED + 1u) != 0u) {
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, 0u);
        mmx_wram_w8(s, 0x1F3Fu, 0x78u);
        s->y = (uint16_t)(((0x78u & 0x03u) + 0x30u) << 1);
        vram_dma_list_queue_long(s);
        mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x40u);
        uint16_t boss = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        uint8_t dir = (uint8_t)(mmx_wram_r8(s, (uint16_t)(boss + 0x11u)) & 0x40u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(attr | dir));
        mmx_wram_w8(s, 0x1F40u, dir);
        item_blizzard_machine_fill_bg3_map(s);
        set_a8(s, 0x73u);
        apu_queue_sound_long(s);
    }
    item_blizzard_machine_check_boss_dead(s);
}

void item_blizzard_machine_state_flash(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_wram_r8(s, 0x1F3Fu) - 1u);
    mmx_wram_w8(s, 0x1F3Fu, t);
    if (t == 0u) {
        mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x13u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        item_blizzard_machine_check_boss_dead(s);
        return;
    }
    s->y = (uint16_t)(((t & 0x03u) + 0x30u) << 1);
    vram_dma_list_queue_long(s);
    uint16_t dx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0002u : 0xFFFEu;
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(dx + mmx_wram_r16(s, WRAM_PLAYER_X_POS)));
    item_blizzard_machine_check_boss_dead(s);
}

void item_blizzard_machine_state_ascend(MmxState *s) {
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 1u));
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_SPEED) - 1u);
    mmx_dp_w8(s, OBJ_X_SPEED, t);
    if (t == 0u) {
        mmx_wram_w8(s, 0x1F3Fu, 0u);
        mmx_wram_w8(s, 0x1F40u, 0u);
        object_delete_keep_record(s);
    }
}

void item_blizzard_machine(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_blizzard_machine_state_init(s); break;
        case 2u: item_blizzard_machine_state_descend(s); break;
        case 4u: item_blizzard_machine_state_idle(s); break;
        case 6u: item_blizzard_machine_state_flash(s); break;
        case 8u: item_blizzard_machine_state_ascend(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    object_update_visibility(s);
}

void item_ceiling_rock(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 1u);
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 18u));
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 18u));
        mmx_dp_w8(s, OBJ_ANIM, 0x14u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xDB4Eu);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    }
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        set_a8(s, 0x10u);
        camera_shake_y_start(s);
        set_a8(s, 0x1Au);
        apu_queue_sound_long(s);
        uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
        if (((uint16_t)(vy - 0xFE00u) & 0x8000u) == 0u) {
            mmx_wram_w16(s, 0x002Cu, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0008u));
            mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0008u));
            s->a = 0x0000u;
            tile_patch_apply_at(s);
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)((uint16_t)(0u - vy) >> 2));
    }
    object_update_visibility(s);
}

void item_falling_rock_spawner_state_cycle(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_SPEED) - 1u);
    mmx_dp_w8(s, OBJ_X_SPEED, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_X_SPEED, 0x1Eu);
    uint8_t p;
    do {
        prng_next(s);
        p = (uint8_t)(s->a & 0xF0u);
    } while (p == mmx_dp_r8(s, OBJ_PARAM));
    mmx_dp_w8(s, OBJ_PARAM, p);
    mmx_dp_w8(s, OBJ_PROBE_X, p);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x20u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        return;
    }
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x18u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0u);
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_dp_r16(s, OBJ_Y_POS));
        uint16_t dx = mmx_dp_r8(s, OBJ_PROBE_X);
        if ((dx & 0x0080u) != 0u) {
            dx |= 0xFF00u;
        }
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    }
    s->m8 = true;
    s->x8 = true;
}

void item_falling_rock_spawner_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    prng_next(s);
    mmx_dp_w8(s, OBJ_PARAM, (uint8_t)(s->a & 0xF0u));
    mmx_dp_w8(s, OBJ_X_SPEED, 0x1Eu);
    for (uint16_t x = 0x1628u; x < 0x1928u; x = (uint16_t)(x + 0x0030u)) {
        if (mmx_wram_r8(s, x) != 0u && mmx_wram_r8(s, (uint16_t)(x + OBJ_TYPE)) == 0x0Du) {
            mmx_wram_w16(s, WRAM_SCRATCH, s->dp);
            if (x != s->dp) {
                object_delete(s);
                return;
            }
        }
    }
    item_falling_rock_spawner_state_cycle(s);
}

void item_falling_rock_spawner(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Fu) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    uint16_t cx = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    if (cx < 0x0440u || cx >= 0x0CA0u) {
        object_delete(s);
        return;
    }
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)((cx & 0xFFF0u) + 0x0088u));
    if (mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) < 0x0140u) {
        object_delete(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_falling_rock_spawner_state_init(s); break;
        case 2u: item_falling_rock_spawner_state_cycle(s); break;
        default: break;
    }
}

void item_track_platform_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_ANIM, 0x5Bu);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 90u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 90u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_rom_r8(s, 0x86u, (uint16_t)(0xDAB5u + idx)));
    uint8_t widx = (uint8_t)(idx << 1);
    mmx_dp_w8(s, 0x2Cu, 0u);
    mmx_dp_w16(s, OBJ_X_POS, mmx_rom_r16(s, 0x86u, (uint16_t)(0xDABFu + widx)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_rom_r16(s, 0x86u, (uint16_t)(0xDAD3u + widx)));
    uint16_t pr = mmx_rom_r16(s, 0x86u, (uint16_t)(0xDAE7u + widx));
    mmx_dp_w16(s, OBJ_PROBE_X, pr);
    s->a = (uint16_t)(pr & 0xFF00u);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) ? 0x04u : 0x02u);
}

static void item_track_platform_finish_move(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xDAADu);
    object_platform_collide_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDAB1u);
    object_mark_player_contact(s);
    object_anim_advance(s);
    object_update_visibility(s);
}

static void item_track_platform_rect_step(MmxState *s) {
    uint16_t cnt = (uint16_t)(mmx_dp_r16(s, OBJ_PROBE_X) - 1u);
    mmx_dp_w16(s, OBJ_PROBE_X, cnt);
    if (cnt == 0u) {
        uint8_t sub = (uint8_t)((mmx_dp_r8(s, OBJ_SUB_STATE) + 2u) & 0x06u);
        mmx_dp_w8(s, OBJ_SUB_STATE, sub);
        mmx_dp_w16(s, OBJ_PROBE_X, ((sub & 0x02u) != 0u) ? 0x0040u : 0x0200u);
    }
    item_track_platform_finish_move(s);
}

void item_track_platform_rect_up(MmxState *s) {
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 1u));
    item_track_platform_rect_step(s);
}

void item_track_platform_rect_right(MmxState *s) {
    dp_add16(s, OBJ_X_POS, 1u);
    item_track_platform_rect_step(s);
}

void item_track_platform_rect_down(MmxState *s) {
    dp_add16(s, OBJ_Y_POS, 1u);
    item_track_platform_rect_step(s);
}

void item_track_platform_rect_left(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 1u));
    item_track_platform_rect_step(s);
}

void item_track_platform_state_rect_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: item_track_platform_rect_up(s); break;
        case 2u: item_track_platform_rect_right(s); break;
        case 4u: item_track_platform_rect_down(s); break;
        case 6u: item_track_platform_rect_left(s); break;
        default: break;
    }
}

void item_track_platform_poly_up(MmxState *s) {
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 1u));
    uint16_t cnt = (uint16_t)(mmx_dp_r16(s, OBJ_PROBE_X) - 1u);
    mmx_dp_w16(s, OBJ_PROBE_X, cnt);
    if (cnt == 0u) {
        dp_add16(s, OBJ_SUB_STATE, 2u);
        mmx_dp_w16(s, OBJ_PROBE_X, 0x0080u);
    }
    item_track_platform_finish_move(s);
}

void item_track_platform_poly_up_right(MmxState *s) {
    dp_add16(s, OBJ_X_POS, 1u);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 1u));
    uint16_t cnt = (uint16_t)(mmx_dp_r16(s, OBJ_PROBE_X) - 1u);
    mmx_dp_w16(s, OBJ_PROBE_X, cnt);
    if (cnt == 0u) {
        dp_add16(s, OBJ_SUB_STATE, 2u);
        mmx_dp_w16(s, OBJ_PROBE_X, 0x0040u);
    }
    item_track_platform_finish_move(s);
}

void item_track_platform_poly_right(MmxState *s) {
    dp_add16(s, OBJ_X_POS, 1u);
    uint16_t cnt = (uint16_t)(mmx_dp_r16(s, OBJ_PROBE_X) - 1u);
    mmx_dp_w16(s, OBJ_PROBE_X, cnt);
    if (cnt == 0u) {
        dp_add16(s, OBJ_SUB_STATE, 2u);
        mmx_dp_w16(s, OBJ_PROBE_X, 0x00E0u);
    }
    item_track_platform_finish_move(s);
}

void item_track_platform_poly_down(MmxState *s) {
    dp_add16(s, OBJ_Y_POS, 1u);
    uint16_t cnt = (uint16_t)(mmx_dp_r16(s, OBJ_PROBE_X) - 1u);
    mmx_dp_w16(s, OBJ_PROBE_X, cnt);
    if (cnt == 0u) {
        dp_add16(s, OBJ_SUB_STATE, 2u);
        mmx_dp_w16(s, OBJ_PROBE_X, 0x00C0u);
    }
    item_track_platform_finish_move(s);
}

void item_track_platform_poly_left(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 1u));
    uint16_t cnt = (uint16_t)(mmx_dp_r16(s, OBJ_PROBE_X) - 1u);
    mmx_dp_w16(s, OBJ_PROBE_X, cnt);
    if (cnt == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0u);
        mmx_dp_w16(s, OBJ_PROBE_X, 0x0060u);
    }
    item_track_platform_finish_move(s);
}

void item_track_platform_state_poly_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: item_track_platform_poly_up(s); break;
        case 2u: item_track_platform_poly_up_right(s); break;
        case 4u: item_track_platform_poly_right(s); break;
        case 6u: item_track_platform_poly_down(s); break;
        case 8u: item_track_platform_poly_left(s); break;
        default: break;
    }
}

void item_track_platform(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_track_platform_state_init(s); break;
        case 2u: item_track_platform_state_rect_dispatch(s); break;
        case 4u: item_track_platform_state_poly_dispatch(s); break;
        default: break;
    }
}

void item_flamer_platform_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_ANIM, 0x5Cu);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 91u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 91u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    mmx_dp_w8(s, OBJ_STATE, mmx_rom_r8(s, 0x86u, (uint16_t)(0xDB3Au + p)));
    uint8_t dy = mmx_rom_r8(s, 0x86u, (uint16_t)(0xDB2Fu + p));
    mmx_dp_w16(s, OBJ_Y_POS, dy);
    uint8_t widx = (uint8_t)(p << 1);
    mmx_dp_w16(s, OBJ_X_POS, mmx_rom_r16(s, 0x86u, (uint16_t)(0xDB03u + widx)));
    uint16_t base_y = mmx_rom_r16(s, 0x86u, (uint16_t)(0xDB19u + widx));
    mmx_dp_w16(s, OBJ_PROBE_X, base_y);
    uint16_t py = (uint16_t)(base_y + dy);
    mmx_dp_w16(s, OBJ_Y_POS, py);
    s->a = (uint16_t)(py & 0xFF00u);
    object_anim_start(s);
    prng_next(s);
}

void item_flamer_platform_state_rise(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 1u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
    }
    object_apply_speed_y(s);
    if ((uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0040u) == mmx_dp_r16(s, OBJ_PROBE_X)) {
        mmx_dp_w8(s, OBJ_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_STATE) + 2u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0u);
    }
}

void item_flamer_platform_state_lower(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 1u);
        set_a8(s, 0x02u);
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF00u);
    }
    object_apply_speed_y(s);
    if ((uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0040u) == mmx_dp_r16(s, OBJ_PROBE_X)) {
        mmx_dp_w8(s, OBJ_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_STATE) + 2u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0u);
    }
}

void item_flamer_platform_state_pause(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 1u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x1Eu);
        set_a8(s, 0x01u);
        object_anim_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_GRAVITY) - 1u);
    mmx_dp_w8(s, OBJ_GRAVITY, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_STATE) + 2u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0u);
    }
}

void item_flamer_platform_state_reset_cycle(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    item_flamer_platform_state_rise(s);
}

void item_flamer_platform(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_flamer_platform_state_init(s); break;
        case 2u: item_flamer_platform_state_rise(s); break;
        case 4u:
        case 8u: item_flamer_platform_state_pause(s); break;
        case 6u: item_flamer_platform_state_lower(s); break;
        case 10u: item_flamer_platform_state_reset_cycle(s); break;
        default: break;
    }
    object_anim_advance(s);
    object_test_out_of_range(s);
    if (s->c) {
        uint8_t a = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) + 1u);
        if ((a & 0x80u) != 0u) {
            a = 0x80u;
        }
        mmx_dp_w8(s, OBJ_X_ACCEL, a);
        return;
    }
    uint8_t off_t = mmx_dp_r8(s, OBJ_X_ACCEL);
    if (off_t != 0u) {
        mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
        if (off_t >= 0x0Au) {
            mmx_dp_w8(s, OBJ_TYPE, 0x38u);
            enemy_table_collect_same_type(s);
            mmx_dp_w8(s, OBJ_TYPE, 0x0Fu);
            if ((s->y & 0xFFu) < 0x02u) {
                enemy_table_find_free(s);
                if (s->z) {
                    uint16_t x = s->x;
                    wram_inc8(s, x);
                    mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x38u);
                    mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0x80u);
                    mmx_wram_w16(s, (uint16_t)(x + 0x0Cu), s->dp);
                }
                s->x8 = true;
            }
        }
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xDAFBu);
    object_platform_collide_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDAFFu);
    object_mark_player_contact(s);
    object_update_visibility(s);
}

void item_side_platform_set_x_speed(MmxState *s) {
    uint16_t idx = (uint16_t)((mmx_dp_r8(s, OBJ_PARAM) & 0x03u) << 1);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xDB90u + idx)));
}

void item_side_platform_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_ANIM, 0x9Cu);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 147u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 147u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    item_side_platform_set_x_speed(s);
    uint16_t idx = (uint16_t)((mmx_dp_r8(s, OBJ_PARAM) & 0x1Cu) >> 1);
    uint16_t bx = mmx_rom_r16(s, 0x86u, (uint16_t)(0xDB66u + idx));
    mmx_dp_w16(s, 0x1Eu, bx);
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(bx + mmx_rom_r16(s, 0x86u, (uint16_t)(0xDB82u + idx))));
    uint16_t by = mmx_rom_r16(s, 0x86u, (uint16_t)(0xDB74u + idx));
    mmx_dp_w16(s, OBJ_Y_POS, by);
    s->a = (uint16_t)(by & 0xFF00u);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
}

void item_side_platform_state_move(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDB58u);
    object_platform_collide_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDB62u);
    object_mark_player_contact(s);
    uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
    if ((vx & 0x8000u) == 0u) {
        uint16_t d = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_dp_r16(s, 0x1Eu));
        if ((d & 0x8000u) == 0u && d >= 0x0040u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, 0x26u, 0x40u);
            mmx_dp_w8(s, OBJ_PARAM, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) & ~0x02u));
            item_side_platform_set_x_speed(s);
        }
    } else {
        uint16_t d = (uint16_t)(mmx_dp_r16(s, 0x1Eu) - mmx_dp_r16(s, OBJ_X_POS));
        if ((d & 0x8000u) == 0u && d >= 0x0040u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, 0x26u, 0x40u);
            dp_set_bits(s, OBJ_PARAM, 0x02u);
            item_side_platform_set_x_speed(s);
        }
    }
}

void item_side_platform_state_pause(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x26u) - 1u);
    mmx_dp_w8(s, 0x26u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
    }
    object_anim_advance(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDB58u);
    object_platform_collide_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDB62u);
    object_mark_player_contact(s);
}

void item_side_platform(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_side_platform_init(s); break;
        case 2u: item_side_platform_state_move(s); break;
        case 4u: item_side_platform_state_pause(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void item_square_track_platform_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_ANIM, 0x5Bu);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 90u));
    uint8_t attr = mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 90u);
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        attr |= 0x40u;
    }
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_rom_r8(s, 0x86u, (uint16_t)(0xDBA0u + idx)));
    mmx_dp_w16(s, OBJ_X_POS, mmx_rom_r16(s, 0x86u, (uint16_t)(0xDBA6u + idx)));
    uint16_t py = mmx_rom_r16(s, 0x86u, (uint16_t)(0xDBACu + idx));
    mmx_dp_w16(s, OBJ_Y_POS, py);
    s->a = (uint16_t)(py & 0xFF00u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x26u, 0x40u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
}

static void item_square_track_platform_finish_move(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x26u) - 1u);
    mmx_dp_w8(s, 0x26u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)((mmx_dp_r8(s, OBJ_SUB_STATE) + 2u) & 0x06u));
        mmx_dp_w8(s, 0x26u, 0x40u);
    }
    object_anim_advance(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDB98u);
    object_platform_collide_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDB9Cu);
    object_mark_player_contact(s);
    object_update_visibility(s);
}

void item_square_track_platform_move_up(MmxState *s) {
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 1u));
    item_square_track_platform_finish_move(s);
}

void item_square_track_platform_move_horiz_a(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 1u));
    } else {
        dp_add16(s, OBJ_X_POS, 1u);
    }
    item_square_track_platform_finish_move(s);
}

void item_square_track_platform_move_down(MmxState *s) {
    dp_add16(s, OBJ_Y_POS, 1u);
    item_square_track_platform_finish_move(s);
}

void item_square_track_platform_move_horiz_b(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        dp_add16(s, OBJ_X_POS, 1u);
    } else {
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 1u));
    }
    item_square_track_platform_finish_move(s);
}

void item_square_track_platform_state_move_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: item_square_track_platform_move_up(s); break;
        case 2u: item_square_track_platform_move_horiz_a(s); break;
        case 4u: item_square_track_platform_move_down(s); break;
        case 6u: item_square_track_platform_move_horiz_b(s); break;
        default: break;
    }
}

void item_square_track_platform(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_square_track_platform_state_init(s); break;
        case 2u: item_square_track_platform_state_move_dispatch(s); break;
        default: break;
    }
}
