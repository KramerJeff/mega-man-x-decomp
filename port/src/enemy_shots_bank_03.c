#include "mmx_enemy.h"

void enemy_shot_metall_bullet(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x28u, 0x01u);
        uint8_t idx = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) << 2);
        mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + idx)));
        mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + idx)));
        mmx_dp_w16(s, OBJ_HITBOX, 0xC2AFu);
        mmx_dp_w8(s, 0x27u, 0x01u);
        mmx_dp_w8(s, 0x26u, 0x01u);
        s->a = 0xC204u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x80u);
    }
    object_apply_speed(s);
    enemy_contact_damage(s);
    if (!s->z) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_cannon_bullet_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    object_update_visibility(s);
    mmx_dp_w8(s, 0x39u, 0x60u);
    enemy_anim_start(s, mmx_dp_r8(s, OBJ_PARAM));
}

void enemy_shot_cannon_bullet_state_active(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
    mmx_dp_w8(s, 0x39u, t);
    if (t == 0u) {
        if (mmx_dp_r8(s, OBJ_ANIM) == 0x28u) {
            object_spawn_effect_here(s);
        }
        object_delete_clear_2c(s);
        return;
    }
    if (mmx_dp_r8(s, 0x28u) == 0u) {
        enemy_test_player_shots(s);
    }
    enemy_contact_damage(s);
    if (!s->z) {
        if (mmx_dp_r8(s, OBJ_ANIM) == 0x28u) {
            object_spawn_effect_here(s);
        }
        object_delete_clear_2c(s);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_cannon_bullet(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_cannon_bullet_state_init(s); break;
        case 0x02u: enemy_shot_cannon_bullet_state_active(s); break;
        default: break;
    }
}

void enemy_shot_pickaxe_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC2C9u);
    mmx_dp_w8(s, OBJ_ANIM, 0x50u);
    s->a = 0xC202u;
    object_anim_start(s);
    object_update_visibility(s);
}

void enemy_shot_pickaxe_state_fall(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, 0x37u, 0x01u);
    }
    enemy_contact_damage(s);
    if (!s->z) {
        object_delete_clear_2c(s);
        if (mmx_dp_r8(s, 0x37u) == 0u) {
            if (mmx_wram_r8(s, (uint32_t)(parent + OBJ_TYPE)) == 0x30u &&
                mmx_wram_r8(s, (uint32_t)(parent + OBJ_ACTIVE)) != 0u) {
                mmx_wram_w8(s, (uint32_t)(parent + OBJ_PARAM), 0xFFu);
            }
        }
        return;
    }
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_pickaxe(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_pickaxe_state_init(s); break;
        case 0x02u: enemy_shot_pickaxe_state_fall(s); break;
        default: break;
    }
}

void enemy_shot_crag_man_rock_spawn_debris(MmxState *s) {
    prng_next(s);
    mmx_dp_w16(s, 0x39u, (uint16_t)((s->a & 0x03FFu) + 0x0100u));
    prng_next(s);
    mmx_dp_w16(s, 0x3Bu, (uint16_t)((s->a & 0x01FFu) + mmx_dp_r16(s, 0x3Bu)));
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x2Bu);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), mmx_dp_r8(s, 0x37u));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_X_ACCEL), 0x00u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_GRAVITY), 0x40u);
    uint8_t attr = (uint8_t)(mmx_dp_r8(s, 0x38u) | 0x30u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), attr);
    uint16_t vx = mmx_dp_r16(s, 0x39u);
    if ((attr & 0x40u) == 0u) {
        vx = (uint16_t)(~vx + 1u);
    }
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_SPEED), vx);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_SPEED), mmx_dp_r16(s, 0x3Bu));
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), 0x0000u);
}

void enemy_shot_crag_man_rock_state_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, 0xC2D5u);
    s->a = 0xC20Cu;
    object_anim_start(s);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        object_update_visibility(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    object_angle_to_player(s);
    uint8_t ang = get_a8(s);
    mmx_dp_w8(s, OBJ_PARAM, ang);
    if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
        if (ang >= 0x0Du) {
            ang = 0x0Cu;
        } else if (ang < 0x04u) {
            ang = 0x04u;
        }
    } else {
        if (ang >= 0x1Du) {
            ang = 0x1Cu;
        } else if (ang < 0x14u) {
            ang = 0x14u;
        }
    }
    uint8_t idx = (uint8_t)(ang << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + idx)) << 1));
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + idx)) << 1));
    object_update_visibility(s);
}

void enemy_shot_crag_man_rock_state_arc(MmxState *s) {
    object_apply_accel_down(s);
    enemy_contact_damage(s);
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        if (mmx_wram_r8(s, (uint32_t)(parent + OBJ_ACTIVE)) == 0u) {
            dp_inc8(s, OBJ_SUB_STATE);
        } else {
            s->x = parent;
            object_test_hitbox_overlap(s);
            if (s->c) {
                mmx_wram_w8(s, (uint32_t)(parent + OBJ_PARAM), 0x01u);
                object_delete_clear_2c(s);
                return;
            }
        }
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) != 0u) {
        return;
    }
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        mmx_wram_w8(s, (uint32_t)(parent + OBJ_PARAM), 0x80u);
    }
    object_delete_clear_2c(s);
}

void enemy_shot_crag_man_rock_state_fly(MmxState *s) {
    object_apply_speed(s);
    enemy_contact_damage(s);
    bool hit = !s->z;
    if (!hit) {
        object_test_out_of_range(s);
        hit = s->c;
    }
    if (!hit) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            object_delete_clear_2c(s);
        }
        return;
    }
    mmx_dp_w8(s, 0x38u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x18u);
    mmx_dp_w8(s, 0x3Cu, 0x03u);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    enemy_shot_crag_man_rock_spawn_debris(s);
    mmx_dp_w8(s, 0x38u, 0x40u);
    mmx_dp_w8(s, 0x37u, 0x19u);
    mmx_dp_w8(s, 0x3Cu, 0x03u);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    enemy_shot_crag_man_rock_spawn_debris(s);
    mmx_dp_w8(s, 0x38u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x19u);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
    enemy_shot_crag_man_rock_spawn_debris(s);
    mmx_dp_w8(s, 0x38u, 0x40u);
    mmx_dp_w8(s, 0x37u, 0x1Au);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
    enemy_shot_crag_man_rock_spawn_debris(s);
    object_delete_clear_2c(s);
}

void enemy_shot_crag_man_rock(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_crag_man_rock_state_init(s); break;
        case 0x02u: enemy_shot_crag_man_rock_state_arc(s); break;
        case 0x04u: enemy_shot_crag_man_rock_state_fly(s); break;
        default: break;
    }
}

static void enemy_shot_thunder_slimer_slime_check_wall(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
        uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(~vx + 1u));
        set_a8(s, 0x04u);
        object_set_sub_state(s);
    }
}

static void enemy_shot_thunder_slimer_slime_sync_player(MmxState *s) {
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF8u));
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, mmx_dp_r16(s, OBJ_X_POS));
}

void enemy_shot_thunder_slimer_slime_cap_fall_speed(MmxState *s) {
    int16_t vy = (int16_t)mmx_dp_r16(s, OBJ_Y_SPEED);
    if (vy < (int16_t)0xFD00) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFD00u);
    }
}

void enemy_shot_thunder_slimer_slime_sub_rise(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        dp_inc8(s, 0x2Fu);
        enemy_anim_start(s, 0x01u);
    }
    if (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) {
        set_a8(s, 0x02u);
        object_set_sub_state(s);
        return;
    }
    object_apply_accel_down_left(s);
    object_anim_advance(s);
    enemy_shot_thunder_slimer_slime_check_wall(s);
}

void enemy_shot_thunder_slimer_slime_sub_fall(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        dp_inc8(s, 0x2Fu);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    }
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        set_a8(s, 0x06u);
        object_set_sub_state(s);
        return;
    }
    object_apply_accel_down_left(s);
    enemy_shot_thunder_slimer_slime_cap_fall_speed(s);
    object_anim_advance(s);
    enemy_shot_thunder_slimer_slime_check_wall(s);
}

void enemy_shot_thunder_slimer_slime_sub_bounce_anim(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        enemy_anim_start(s, 0x03u);
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        uint8_t next = (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) ? 0x02u : 0x00u;
        s->a = (uint16_t)((s->a & 0xFF00u) | next);
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_shot_thunder_slimer_slime_sub_land_bounce(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        dp_inc8(s, 0x10u);
        enemy_anim_start(s, 0x04u);
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        uint8_t next = 0x08u;
        if (mmx_dp_r8(s, 0x10u) < 0x02u) {
            uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
            mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(((uint16_t)(~vy + 1u)) >> 1));
            next = 0x00u;
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | next);
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_shot_thunder_slimer_slime_sub_expand(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        enemy_anim_start(s, 0x05u);
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        set_a8(s, 0x0Au);
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_shot_thunder_slimer_slime_sub_linger(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x10u, 0x5Au);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC307u);
        enemy_anim_start(s, 0x06u);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
    mmx_dp_w8(s, 0x10u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    if (t == 0x0Au) {
        mmx_dp_w8(s, 0x33u, 0x0Au);
    }
    object_anim_advance(s);
}

void enemy_shot_thunder_slimer_slime_sub_trap_player(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC307u);
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        mmx_dp_w16(s, OBJ_X_POS, px);
        mmx_dp_w8(s, 0x10u, 0x78u);
        s->a = (uint16_t)((px & 0xFF00u) | 0x07u);
        object_anim_start(s);
    }
    uint8_t hp = mmx_wram_r8(s, WRAM_PLAYER_HEALTH);
    if (hp == 0u || (hp & 0x80u) != 0u) {
        set_a8(s, 0x10u);
        object_set_sub_state(s);
        return;
    }
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x08u));
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
    mmx_dp_w8(s, 0x10u, t);
    if (t == 0u) {
        set_a8(s, 0x10u);
        object_set_sub_state(s);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 4u) | mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 5u)) != 0u) {
        t = (uint8_t)(t - 0x05u);
        mmx_dp_w8(s, 0x10u, t);
        if (t & 0x80u) {
            set_a8(s, 0x10u);
            object_set_sub_state(s);
            return;
        }
    }
    object_anim_advance(s);
    enemy_shot_thunder_slimer_slime_sync_player(s);
}

void enemy_shot_thunder_slimer_slime_sub_hold_player(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
        uint16_t py = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + 0x0008u);
        mmx_dp_w16(s, OBJ_Y_POS, py);
        s->a = (uint16_t)((py & 0xFF00u) | 0x08u);
        object_anim_start(s);
        enemy_shot_thunder_slimer_slime_sync_player(s);
        return;
    }
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x08u));
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        set_a8(s, 0x0Cu);
        object_set_sub_state(s);
        return;
    }
    object_apply_accel_down_left(s);
    enemy_shot_thunder_slimer_slime_cap_fall_speed(s);
    enemy_shot_thunder_slimer_slime_sync_player(s);
}

void enemy_shot_thunder_slimer_slime_sub_fade(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        enemy_anim_start(s, 0x09u);
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_anim_advance(s);
}

void enemy_shot_thunder_slimer_slime_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 92u) | 0x30u));
    object_test_out_of_range(s);
    if (s->c) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_shot_thunder_slimer_slime_sub_rise(s); break;
        case 0x02u: enemy_shot_thunder_slimer_slime_sub_fall(s); break;
        case 0x04u: enemy_shot_thunder_slimer_slime_sub_bounce_anim(s); break;
        case 0x06u: enemy_shot_thunder_slimer_slime_sub_land_bounce(s); break;
        case 0x08u: enemy_shot_thunder_slimer_slime_sub_expand(s); break;
        case 0x0Au: enemy_shot_thunder_slimer_slime_sub_linger(s); break;
        case 0x0Cu: enemy_shot_thunder_slimer_slime_sub_trap_player(s); break;
        case 0x0Eu: enemy_shot_thunder_slimer_slime_sub_hold_player(s); break;
        case 0x10u: enemy_shot_thunder_slimer_slime_sub_fade(s); break;
        default: break;
    }
    if ((mmx_dp_r8(s, 0x34u) & 0x40u) == 0u) {
        enemy_contact_damage(s);
        if (!s->z) {
            dp_set_bits(s, 0x34u, 0x40u);
            s->a = (uint16_t)((s->a & 0xFF00u) | ((mmx_dp_r8(s, 0x2Fu) == 0u) ? 0x0Cu : 0x0Eu));
            object_set_sub_state(s);
        }
    }
    enemy_test_player_shots(s);
    if (!s->z) {
        if (s->n) {
            set_a8(s, 0x10u);
            object_set_sub_state(s);
        }
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x0Eu)));
    }
    uint8_t fl = mmx_dp_r8(s, 0x33u);
    if (fl != 0u) {
        fl = (uint8_t)(fl - 1u);
        mmx_dp_w8(s, 0x33u, fl);
    }
    if ((fl & 1u) == 0u) {
        object_update_visibility(s);
    }
    object_collide_terrain(s);
}

void enemy_shot_thunder_slimer_slime_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 92u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x00u);
    mmx_dp_w8(s, 0x34u, 0x00u);
    mmx_dp_w8(s, 0x33u, 0x00u);
    mmx_dp_w8(s, 0x10u, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x04u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC2FDu);
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) << 1);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x06u, (uint16_t)(0xC311u + idx)));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x02F5u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    s->a = 0x0040u;
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | ((mmx_dp_r8(s, OBJ_X_SPEED) & 0x40u) ^ 0x40u)));
    mmx_dp_w8(s, OBJ_ANIM, 0x65u);
    enemy_shot_thunder_slimer_slime_state_active(s);
}

void enemy_shot_thunder_slimer_slime_state_delete(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_wram_w8(s, (uint32_t)(parent + 0x37u), (uint8_t)(mmx_wram_r8(s, (uint32_t)(parent + 0x37u)) - 1u));
    object_delete_clear_2c(s);
}

void enemy_shot_thunder_slimer_slime(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_thunder_slimer_slime_state_init(s); break;
        case 0x02u: enemy_shot_thunder_slimer_slime_state_active(s); break;
        case 0x04u: enemy_shot_thunder_slimer_slime_state_delete(s); break;
        default: break;
    }
}

void enemy_shot_kuwanger_boomerang_state_init(MmxState *s) {
    mmx_dp_w8(s, 0x28u, 0x00u);
    object_angle_to_player(s);
    uint8_t ang = get_a8(s);
    mmx_dp_w8(s, 0x37u, ang);
    uint8_t idx = (uint8_t)(ang << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + idx)) << 1));
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + idx)) << 1));
    mmx_dp_w16(s, OBJ_HITBOX, 0xC319u);
    mmx_dp_w8(s, 0x38u, 0x28u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 105u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 105u));
    mmx_dp_w8(s, OBJ_ANIM, 0x75u);
    s->a = 0xC316u;
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_shot_kuwanger_boomerang_state_fly_out(MmxState *s) {
    object_apply_speed(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_anim_advance(s);
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_shot_kuwanger_boomerang_state_return(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS)));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, (uint16_t)(mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)) - 0x0010u));
    mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
    angle_between_points(s);
    uint8_t cur = mmx_dp_r8(s, 0x37u);
    uint8_t diff = (uint8_t)((s->a & 0xFFu) - cur);
    if (diff != 0u) {
        if (diff & 0x10u) {
            cur = (uint8_t)(cur - 1u);
        } else {
            cur = (uint8_t)(cur + 1u);
        }
    }
    cur &= 0x1Fu;
    mmx_dp_w8(s, 0x37u, cur);
    uint8_t idx = (uint8_t)(cur << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + idx)) << 1));
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + idx)) << 1));
    object_apply_speed(s);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t px = mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS));
    uint16_t dx = (ox >= px) ? (uint16_t)(ox - px) : (uint16_t)(px - ox);
    if (dx < 0x0006u) {
        uint16_t oy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0010u);
        uint16_t py = mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS));
        uint16_t dy = (oy >= py) ? (uint16_t)(oy - py) : (uint16_t)(py - oy);
        if (dy < 0x0006u) {
            wram_inc8(s, (uint32_t)(parent + 0x37u));
            object_delete_clear_2c(s);
            return;
        }
    }
    object_anim_advance(s);
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_shot_kuwanger_boomerang(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        enemy_sound(s, 0x51u);
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_kuwanger_boomerang_state_init(s); break;
        case 0x02u: enemy_shot_kuwanger_boomerang_state_fly_out(s); break;
        case 0x04u: enemy_shot_kuwanger_boomerang_state_return(s); break;
        default: break;
    }
}

void enemy_shot_sensor_turret_state_init(MmxState *s) {
    dp_inc8(s, 0x28u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    uint8_t d = (uint8_t)(0x0Au - mmx_dp_r8(s, OBJ_PARAM));
    mmx_dp_w8(s, 0x38u, d);
    uint8_t d5 = (uint8_t)((uint8_t)(d << 2) + d);
    mmx_dp_w8(s, 0x37u, d5);
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(0xC31Du + d5));
    object_update_visibility(s);
    enemy_anim_start(s, mmx_dp_r8(s, OBJ_PARAM));
    uint8_t idx = (uint8_t)(d << 1);
    uint8_t px = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC34Au + idx));
    uint8_t py = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC34Bu + idx));
    mmx_dp_w8(s, OBJ_PROBE_X, px);
    mmx_dp_w8(s, OBJ_PROBE_Y, py);
    if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
        mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(~px + 1u));
    }
}

void enemy_shot_sensor_turret_state_expand(MmxState *s) {
    enemy_contact_damage(s);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) != 0u) {
        uint8_t px = mmx_dp_r8(s, OBJ_PROBE_X);
        uint16_t sx = (px & 0x80u) ? (uint16_t)(0xFF00u | px) : (uint16_t)px;
        mmx_wram_w16(s, WRAM_SCRATCH, sx);
        uint8_t py = mmx_dp_r8(s, OBJ_PROBE_Y);
        uint16_t sy = (py & 0x80u) ? (uint16_t)(0xFF00u | py) : (uint16_t)py;
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, sy);
        dp_add16(s, OBJ_X_POS, sx);
        uint16_t ny = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + sy);
        mmx_dp_w16(s, OBJ_Y_POS, ny);
        s->a = (uint16_t)((ny & 0xFF00u) | 0x0Bu);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    object_apply_speed(s);
    object_anim_advance(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_sensor_turret_state_fade(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_clear_2c(s);
        return;
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void enemy_shot_sensor_turret(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_sensor_turret_state_init(s); break;
        case 0x02u: enemy_shot_sensor_turret_state_expand(s); break;
        case 0x04u: enemy_shot_sensor_turret_state_fade(s); break;
        default: break;
    }
}

void enemy_shot_mega_tortoise_bomb_state_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3BBu);
    uint16_t vx = (uint16_t)((mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS)) << 3);
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0606u);
    mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x44u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, 0x27u, 0x04u);
    mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->a = 0x0605u;
    object_anim_start(s);
}

void enemy_shot_mega_tortoise_bomb_sub_rise(MmxState *s) {
    object_apply_accel_down(s);
    if (mmx_dp_r16(s, OBJ_Y_SPEED) & 0x8000u) {
        s->a = (uint16_t)((mmx_dp_r16(s, OBJ_Y_SPEED) & 0xFF00u) | 0x04u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
}

void enemy_shot_mega_tortoise_bomb_sub_open(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        enemy_anim_start(s, 0x06u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE80u);
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0003u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    object_apply_accel_down(s);
    object_anim_advance(s);
}

void enemy_shot_mega_tortoise_bomb_sub_fall(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void enemy_shot_mega_tortoise_bomb_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_shot_mega_tortoise_bomb_sub_rise(s); break;
        case 0x02u: enemy_shot_mega_tortoise_bomb_sub_open(s); break;
        case 0x04u: enemy_shot_mega_tortoise_bomb_sub_fall(s); break;
        default: break;
    }
}

void enemy_shot_mega_tortoise_bomb_state_hatch(MmxState *s) {
    object_delete_clear_2c(s);
    object_spawn_enemy_explosion(s);
}

void enemy_shot_mega_tortoise_bomb(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_mega_tortoise_bomb_state_init(s); break;
        case 0x02u: enemy_shot_mega_tortoise_bomb_state_active(s); break;
        case 0x04u: enemy_shot_mega_tortoise_bomb_state_hatch(s); break;
        default: break;
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x37u)));
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    enemy_contact_damage(s);
    if (!s->z) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        object_update_visibility(s);
        return;
    }
    enemy_test_player_shots(s);
    if (!s->z) {
        if (s->n) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            object_update_visibility(s);
            return;
        }
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x0Eu)));
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_cannon_angled_bullet_state_init(MmxState *s) {
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x38u, 0x60u);
    enemy_anim_start(s, 0x05u);
}

void enemy_shot_cannon_angled_bullet_state_fly(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    object_apply_speed(s);
    enemy_contact_damage(s);
    if (!s->z) {
        object_delete_clear_2c(s);
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_shot_cannon_angled_bullet(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_cannon_angled_bullet_state_init(s); break;
        case 0x02u: enemy_shot_cannon_angled_bullet_state_fly(s); break;
        default: break;
    }
}
