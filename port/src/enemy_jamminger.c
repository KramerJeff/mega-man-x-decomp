#include "mmx_enemy.h"

#define DIRECTION_X_SPEEDS 0xEE37u
#define DIRECTION_Y_SPEEDS 0xEE39u

static uint16_t enemy_jamminger_half(uint16_t v) {
    return (uint16_t)((v >> 1) | (v & 0x8000u));
}

static uint8_t enemy_jamminger_sixteenth(uint16_t v) {
    uint8_t part = (uint8_t)(v >> 4);
    return ((part & 0x80u) != 0u) ? (uint8_t)(0u - part) : part;
}

static void enemy_jamminger_recoil(MmxState *s) {
    enemy_anim_start(s, 0x01u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0400u);
    mmx_dp_w8(s, 0x34u, 0x0Cu);
    mmx_dp_w8(s, OBJ_STATE, 0x0Au);
}

static void enemy_jamminger_orbit_finish(MmxState *s) {
    if (dp_dec8(s, 0x34u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, 0x34u, 0x1Eu);
    }
    if (mmx_dp_r8(s, 0x35u) != 0u) {
        enemy_jamminger_recoil(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

static uint8_t enemy_jamminger_player_direction(MmxState *s) {
    object_angle_to_player(s);
    return get_a8(s);
}

void enemy_jamminger(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x33u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_jamminger_state_init(s); break;
    case 0x02u: enemy_jamminger_state_approach(s); break;
    case 0x04u: enemy_jamminger_state_orbit_dispatch(s); break;
    case 0x06u: enemy_jamminger_state_pause(s); break;
    case 0x08u: enemy_jamminger_state_swoop(s); break;
    case 0x0Au: enemy_jamminger_state_hover(s); break;
    case 0x0Cu: enemy_jamminger_state_ascend(s); break;
    default: break;
    }
    object_anim_advance(s);
    enemy_contact_damage(s);
    mmx_dp_w8(s, 0x35u, (get_a8(s) != 0u) ? 0x01u : 0x00u);
    enemy_test_player_shots(s);
    if ((get_a8(s) & 0x80u) != 0u) {
        object_spawn_effect_here(s);
        enemy_drop(s, 0x01u);
        object_delete(s);
        return;
    }
    if (get_a8(s) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    enemy_jamminger_check_x_bounds(s);
    object_update_visibility(s);
}

void enemy_jamminger_state_init(MmxState *s) {
    enemy_init_common(s);
    enemy_remember_palette(s, 0x33u);
    mmx_dp_w8(s, OBJ_HP, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x34u, 0x00u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD0C2u);
    mmx_dp_w16(s, 0x37u, mmx_dp_r16(s, OBJ_X_POS));
}

void enemy_jamminger_state_approach(MmxState *s) {
    s->x = (uint8_t)(enemy_jamminger_player_direction(s) << 2);
    enemy_jamminger_set_speed_from_angle(s);
    object_apply_speed(s);
    if (!enemy_player_within(s, 0x0040u, 0x0040u)) {
        return;
    }
    uint8_t angle = enemy_jamminger_player_direction(s);
    uint8_t entry = (uint8_t)(angle << 2);
    mmx_wram_w8(s, WRAM_SCRATCH, angle);
    mmx_dp_w8(s, OBJ_X_ACCEL, enemy_jamminger_sixteenth(enemy_data_r16(s, (uint16_t)(DIRECTION_X_SPEEDS + entry))));
    mmx_dp_w8(s, OBJ_GRAVITY, enemy_jamminger_sixteenth(enemy_data_r16(s, (uint16_t)(DIRECTION_Y_SPEEDS + entry))));
    s->x = entry;
    enemy_jamminger_set_speed_from_angle(s);
    mmx_dp_w8(s, 0x36u, (uint8_t)((angle >> 2) & 0x06u));
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, 0x34u, 0x20u);
}

void enemy_jamminger_state_orbit_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x36u)) {
    case 0x00u: enemy_jamminger_orbit_down_left(s); break;
    case 0x02u: enemy_jamminger_orbit_up_left(s); break;
    case 0x04u: enemy_jamminger_orbit_up_right(s); break;
    case 0x06u: enemy_jamminger_orbit_down_right(s); break;
    default: break;
    }
}

void enemy_jamminger_orbit_down_left(MmxState *s) {
    object_apply_accel_down_left(s);
    enemy_jamminger_orbit_finish(s);
}

void enemy_jamminger_orbit_up_left(MmxState *s) {
    object_apply_accel_up_left(s);
    enemy_jamminger_orbit_finish(s);
}

void enemy_jamminger_orbit_up_right(MmxState *s) {
    object_apply_accel_up_right(s);
    enemy_jamminger_orbit_finish(s);
}

void enemy_jamminger_orbit_down_right(MmxState *s) {
    object_apply_accel_down_right(s);
    enemy_jamminger_orbit_finish(s);
}

void enemy_jamminger_state_pause(MmxState *s) {
    if (dp_dec8(s, 0x34u) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    uint8_t entry = (uint8_t)(enemy_jamminger_player_direction(s) << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_jamminger_half(enemy_data_r16(s, (uint16_t)(DIRECTION_X_SPEEDS + entry))));
    mmx_dp_w16(s, OBJ_Y_SPEED, enemy_jamminger_half(enemy_data_r16(s, (uint16_t)(DIRECTION_Y_SPEEDS + entry))));
}

void enemy_jamminger_state_swoop(MmxState *s) {
    object_apply_speed(s);
    if (mmx_dp_r8(s, 0x35u) != 0u) {
        enemy_jamminger_recoil(s);
    }
}

void enemy_jamminger_state_hover(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        object_apply_speed_y(s);
        if (dp_dec8(s, 0x34u) == 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
            mmx_dp_w8(s, 0x34u, 0x3Cu);
        }
        return;
    }
    if (dp_dec8(s, 0x34u) == 0u) {
        enemy_anim_start(s, 0x00u);
        enemy_set_state(s, 0x02u);
    }
}

void enemy_jamminger_state_ascend(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        enemy_anim_start(s, 0x00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
    }
    object_anim_advance(s);
    object_apply_speed_y(s);
}

void enemy_jamminger_set_speed_from_angle(MmxState *s) {
    uint16_t vx = enemy_data_r16(s, (uint16_t)(DIRECTION_X_SPEEDS + s->x));
    uint16_t vy = enemy_data_r16(s, (uint16_t)(DIRECTION_Y_SPEEDS + s->x));
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(vx + enemy_jamminger_half(vx)));
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(vy + enemy_jamminger_half(vy)));
}

void enemy_jamminger_check_x_bounds(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) != 0x0Cu &&
        enemy_abs_diff(mmx_dp_r16(s, OBJ_X_POS), mmx_dp_r16(s, 0x37u)) >= 0x00A0u) {
        enemy_set_state(s, 0x0Cu);
    }
}
