#include "mmx_enemy.h"

static void enemy_wolf_sigma_hand_common_update(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, 0xD859u);
    object_platform_collide_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD867u);
    object_mark_player_contact(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD863u);
    if ((mmx_wram_r8(s, 0x1F3Fu) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        s->a = 0xD804u;
        object_anim_start(s);
        object_update_visibility(s);
        return;
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_wolf_sigma_hand(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_wolf_sigma_hand_state_init(s); break;
    case 0x02u: enemy_wolf_sigma_hand_state_orbit(s); break;
    case 0x04u: enemy_wolf_sigma_hand_state_orbit(s); break;
    case 0x06u: enemy_wolf_sigma_hand_state_sweep_dispatch(s); break;
    case 0x08u: enemy_wolf_sigma_hand_state_fire_dispatch(s); break;
    case 0x0Au: enemy_wolf_sigma_hand_state_die_dispatch(s); break;
    default: break;
    }
}

void enemy_wolf_sigma_hand_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, 0x2Du);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    uint16_t bx = 0x00D6u;
    uint8_t s33 = 0x00u;
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        bx = 0x002Au;
        s33 = 0x0Cu;
    }
    mmx_dp_w16(s, OBJ_X_POS, bx);
    mmx_dp_w16(s, 0x35u, bx);
    mmx_dp_w8(s, 0x33u, s33);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0070u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0x3Eu);
    s->a = 0x0004u;
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, OBJ_X_SUB, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x08u);
    mmx_dp_w8(s, 0x26u, 0x08u);
    mmx_dp_w8(s, 0x30u, 0x08u);
    object_update_visibility(s);
}

void enemy_wolf_sigma_hand_state_orbit(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
            dp_dec8(s, 0x37u);
        } else {
            dp_inc8(s, 0x37u);
        }
    }
    mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) & 0x1Fu));
    enemy_wolf_sigma_hand_circle_point(s);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_SCRATCH + 4u));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_SCRATCH + 6u));
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        if (mmx_wram_r8(s, 0x1F41u) != 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            enemy_wolf_sigma_hand_common_update(s);
            return;
        }
    } else {
        if (mmx_wram_r8(s, 0x1F40u) != 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            enemy_wolf_sigma_hand_common_update(s);
            return;
        }
    }
    if (mmx_wram_r8(s, 0x1F43u) != 0u) {
        prng_next(s);
        uint8_t r = get_a8(s);
        if (r == 0x3Au || r == 0x7Fu) {
            mmx_dp_w8(s, OBJ_STATE, 0x08u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        }
    }
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_state_sweep_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_wolf_sigma_hand_sweep_init(s); break;
    case 0x02u: enemy_wolf_sigma_hand_sweep_aim(s); break;
    case 0x04u: enemy_wolf_sigma_hand_sweep_move(s); break;
    case 0x06u: enemy_wolf_sigma_hand_sweep_hold(s); break;
    case 0x08u: enemy_wolf_sigma_hand_sweep_return_aim(s); break;
    case 0x0Au: enemy_wolf_sigma_hand_sweep_fire(s); break;
    case 0x0Cu: enemy_wolf_sigma_hand_sweep_end(s); break;
    default: break;
    }
}

void enemy_wolf_sigma_hand_sweep_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    enemy_anim_start(s, 0x04u);
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_sweep_aim(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        object_angle_to_player(s);
        uint8_t idx = (uint8_t)((s->a & 0xFFu) << 2);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)) << 1));
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx)) << 1));
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
        mmx_dp_w16(s, 0x39u, px);
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, px);
        mmx_dp_w16(s, 0x3Bu, py);
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, py);
        mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
        distance_long(s);
        mmx_dp_w8(s, 0x38u, (uint8_t)((mmx_wram_r16(s, WRAM_SCRATCH) >> 2) & 0xFFu));
    }
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_sweep_move(MmxState *s) {
    object_apply_speed(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x38u, 0x3Cu);
    }
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_sweep_hold(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
    }
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_sweep_return_aim(MmxState *s) {
    enemy_wolf_sigma_hand_circle_point(s);
    mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
    angle_between_points(s);
    uint8_t idx = (uint8_t)((s->a & 0xFFu) << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)));
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx)));
    object_apply_speed(s);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    uint16_t ty = mmx_wram_r16(s, WRAM_SCRATCH + 6u);
    uint16_t dy = (oy >= ty) ? (uint16_t)(oy - ty) : (uint16_t)(ty - oy);
    if (dy < 0x0002u) {
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint16_t tx = mmx_wram_r16(s, WRAM_SCRATCH + 4u);
        uint16_t dx = (ox >= tx) ? (uint16_t)(ox - tx) : (uint16_t)(tx - ox);
        if (dx < 0x0002u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
            s->a = (uint16_t)((dx & 0xFF00u) | 0x05u);
            object_anim_start(s);
        }
    }
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_sweep_fire(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        enemy_anim_start(s, 0x0Au);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
        enemy_wolf_sigma_hand_spawn_wolf_sigma_lightning(s);
    }
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_sweep_end(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        enemy_anim_start(s, 0x04u);
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
            mmx_wram_w8(s, 0x1F41u, 0x00u);
        } else {
            mmx_wram_w8(s, 0x1F40u, 0x00u);
        }
    }
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_state_fire_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_wolf_sigma_hand_fire_init(s); break;
    case 0x02u: enemy_wolf_sigma_hand_fire_windup(s); break;
    case 0x04u: enemy_wolf_sigma_hand_fire_shoot(s); break;
    case 0x06u: enemy_wolf_sigma_hand_fire_end(s); break;
    default: break;
    }
}

void enemy_wolf_sigma_hand_fire_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    enemy_anim_start(s, 0x04u);
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_fire_windup(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        enemy_anim_start(s, 0x05u);
    }
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_fire_shoot(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        enemy_anim_start(s, 0x0Au);
        enemy_wolf_sigma_hand_spawn_wolf_sigma_lightning(s);
    }
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_fire_end(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        enemy_anim_start(s, 0x04u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
    enemy_wolf_sigma_hand_common_update(s);
}

void enemy_wolf_sigma_hand_state_die_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_wolf_sigma_hand_die_init(s); break;
    case 0x02u: enemy_wolf_sigma_hand_die_fall_1(s); break;
    case 0x04u: enemy_wolf_sigma_hand_die_fall_2(s); break;
    case 0x06u: enemy_wolf_sigma_hand_die_explode(s); break;
    default: break;
    }
}

void enemy_wolf_sigma_hand_die_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD859u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    object_update_visibility(s);
}

void enemy_wolf_sigma_hand_die_fall_1(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        uint16_t vy = (uint16_t)((uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)) >> 2);
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    }
    object_update_visibility(s);
}

void enemy_wolf_sigma_hand_die_fall_2(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x38u, 0x78u);
    }
    object_update_visibility(s);
}

void enemy_wolf_sigma_hand_die_explode(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        object_delete_keep_record(s);
        return;
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFF0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFF0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x001Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x001Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x07u);
    object_spawn_effect_random(s);
    object_update_visibility(s);
}

void enemy_wolf_sigma_hand_circle_point(MmxState *s) {
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, 0x37u) << 2);
    uint16_t vx = (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEEB7u + idx)) << 3);
    int16_t dx = (int16_t)(int8_t)((vx >> 8) & 0xFFu);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, (uint16_t)((uint16_t)dx + mmx_dp_r16(s, 0x35u)));
    uint16_t vy = (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEEB9u + idx)) << 3);
    int16_t dy = (int16_t)(int8_t)((vy >> 8) & 0xFFu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, (uint16_t)((uint16_t)dy + 0x0070u));
}

void enemy_wolf_sigma_hand_spawn_wolf_sigma_lightning(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x30u);
        mmx_wram_w16(s, slot + 0x08u, 0x0070u);
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    }
}
