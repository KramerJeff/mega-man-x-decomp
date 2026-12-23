#include "mmx_enemy.h"

static uint16_t enemy_sine_faller_distance(uint16_t a, uint16_t b) {
    return (a >= b) ? (uint16_t)(a - b) : (uint16_t)(b - a);
}

static void enemy_sine_faller_leave_if_player_far(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    if (enemy_sine_faller_distance(mmx_dp_r16(s, 0x37u), mmx_wram_r16(s, WRAM_PLAYER_X_POS)) >= 0x0100u ||
        enemy_sine_faller_distance(mmx_dp_r16(s, 0x39u), mmx_wram_r16(s, WRAM_PLAYER_Y_POS)) >= 0x00C0u) {
        enemy_set_state(s, 0x06u);
    }
}

static void enemy_sine_faller_fall_on_terrain(MmxState *s) {
    object_collide_terrain(s);
    uint8_t flags = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if (flags != 0u) {
        enemy_set_state(s, ((flags & 0x04u) != 0u) ? 0x0Au : 0x08u);
    }
}

void enemy_sine_faller(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x36u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_sine_faller_state_init(s); break;
    case 0x02u: enemy_sine_faller_state_enter(s); break;
    case 0x04u: enemy_sine_faller_state_patrol(s); break;
    case 0x06u: enemy_sine_faller_state_rise(s); break;
    case 0x08u: enemy_sine_faller_state_fall(s); break;
    case 0x0Au: enemy_sine_faller_state_active(s); break;
    default: break;
    }
    enemy_contact_damage(s);
    if (get_a8(s) != 0u) {
        dp_inc8(s, 0x3Bu);
    }
    if (enemy_shots_hit(s)) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        if (enemy_out_of_hp(s)) {
            enemy_drop(s, 0x00u);
            object_spawn_effect_here(s);
            object_delete_keep_record(s);
            return;
        }
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) != 0u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            object_delete_keep_record(s);
        }
    }
}

void enemy_sine_faller_state_init(MmxState *s) {
    enemy_table_collect_same_type(s);
    if ((s->y & 0xFFu) >= 0x03u) {
        object_delete_keep_record(s);
        return;
    }
    enemy_init_common(s);
    mmx_dp_w8(s, 0x36u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC8D5u);
    enemy_anim_start(s, 0x00u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        dp_set_bits(s, OBJ_ATTR, 0x30u);
        return;
    }
    uint8_t attr = mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 17u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 17u));
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x36u, (uint8_t)(attr & 0x0Eu));
    mmx_dp_w8(s, OBJ_ANIM, 0x13u);
    enemy_anim_start(s, 0x00u);
}

void enemy_sine_faller_state_enter(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed(s);
    uint16_t line = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0020u);
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    if (line < y && (uint16_t)(line - y) >= 0x0040u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    enemy_sine_faller_leave_if_player_far(s);
}

void enemy_sine_faller_state_patrol(MmxState *s) {
    if (mmx_dp_r8(s, 0x3Bu) != 0u) {
        enemy_set_state(s, 0x06u);
        return;
    }
    object_anim_advance(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_sine_faller_sub_launch_init(s); break;
    case 0x02u: enemy_sine_faller_sub_swoop_arc(s); break;
    case 0x04u: enemy_sine_faller_sub_decelerate(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        enemy_sine_faller_fall_on_terrain(s);
    }
}

void enemy_sine_faller_sub_launch_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFFC0u);
    mmx_dp_w8(s, 0x34u, (mmx_dp_r16(s, OBJ_X_POS) >= mmx_wram_r16(s, WRAM_PLAYER_X_POS)) ? 0x80u : 0x00u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x40u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
}

void enemy_sine_faller_sub_swoop_arc(MmxState *s) {
    if ((mmx_dp_r8(s, 0x34u) & 0x80u) == 0u) {
        object_apply_accel_up_right(s);
    } else {
        object_apply_accel_up_left(s);
    }
    uint16_t dx = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS));
    if ((uint8_t)((dx >> 8) & 0x80u) != mmx_dp_r8(s, 0x34u)) {
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x20u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    int16_t speed = (int16_t)mmx_dp_r16(s, OBJ_X_SPEED);
    if (speed >= 0x0400) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0400u);
    } else if (speed < -0x0400) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC00u);
    }
    enemy_sine_faller_leave_if_player_far(s);
}

void enemy_sine_faller_sub_decelerate(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_X_SPEED) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    } else if ((mmx_dp_r8(s, 0x34u) & 0x80u) == 0u) {
        object_apply_accel_up_left(s);
    } else {
        object_apply_accel_up_right(s);
    }
    enemy_sine_faller_leave_if_player_far(s);
}

void enemy_sine_faller_state_rise(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0400u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x36u));
        if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
            enemy_anim_start(s, 0x01u);
        }
    }
    object_apply_speed(s);
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        enemy_sine_faller_fall_on_terrain(s);
    }
}

void enemy_sine_faller_state_fall(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        enemy_anim_start(s, 0x01u);
    }
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
}

void enemy_sine_faller_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_sine_faller_sub_anim_1_init(s); break;
    case 0x02u: enemy_sine_faller_sub_anim_1_wait(s); break;
    case 0x04u: enemy_sine_faller_sub_rise(s); break;
    case 0x06u: enemy_sine_faller_sub_anim(s); break;
    default: break;
    }
}

void enemy_sine_faller_sub_anim_1_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    enemy_anim_start(s, 0x01u);
    enemy_sine_faller_sub_anim_1_wait(s);
}

void enemy_sine_faller_sub_anim_1_wait(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        enemy_anim_start(s, 0x02u);
        mmx_dp_w8(s, 0x35u, 0x30u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFFC0u);
    }
}

void enemy_sine_faller_sub_rise(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed_y(s);
    if (dp_dec8(s, 0x35u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        enemy_anim_start(s, 0x03u);
    }
}

void enemy_sine_faller_sub_anim(MmxState *s) {
    object_anim_advance(s);
}
