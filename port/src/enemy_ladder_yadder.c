#include "mmx_enemy.h"

#define TURN_X_OFFSETS 0xD173u

static bool enemy_ladder_yadder_leg_done(MmxState *s) {
    if (dp_dec8(s, 0x33u) != 0u) {
        return false;
    }
    mmx_dp_w8(s, 0x33u, 0x20u);
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w8(s, 0x37u, 0x20u);
    dp_negate16(s, OBJ_Y_SPEED);
    return true;
}

static void enemy_ladder_yadder_move(MmxState *s) {
    enemy_ladder_yadder_bounce_vertical(s);
    object_apply_speed_y(s);
    object_anim_advance(s);
}

static void enemy_ladder_yadder_delay(MmxState *s) {
    if (dp_dec8(s, 0x37u) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
    }
}

static bool enemy_ladder_yadder_turn_frame(MmxState *s, uint8_t anim) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        enemy_anim_start(s, anim);
    }
    object_anim_advance(s);
    return enemy_anim_ended(s);
}

void enemy_ladder_yadder(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_ladder_yadder_state_init(s); break;
    case 0x02u: enemy_ladder_yadder_state_active(s); break;
    case 0x04u: enemy_ladder_yadder_state_delete(s); break;
    default: break;
    }
}

void enemy_ladder_yadder_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x03u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x33u, 0x20u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w16(s, 0x35u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w16(s, OBJ_HITBOX, 0xD16Fu);
}

void enemy_ladder_yadder_state_active(MmxState *s) {
    if (enemy_left_area(s)) {
        object_delete(s);
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 108u) & 0x0Fu) | mmx_dp_r8(s, 0x34u)));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_ladder_yadder_sub_rise_dispatch(s); break;
    case 0x02u: enemy_ladder_yadder_sub_turn_top(s); break;
    case 0x04u: enemy_ladder_yadder_sub_fall_dispatch(s); break;
    case 0x06u: enemy_ladder_yadder_sub_turn_bottom(s); break;
    default: break;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) != 0u) {
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    } else {
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
        enemy_test_player_shots(s);
        if ((get_a8(s) & 0x80u) != 0u) {
            object_spawn_effect_here(s);
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            return;
        }
        if (get_a8(s) != 0u) {
            dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        }
        enemy_contact_damage(s);
    }
    object_update_visibility(s);
}

void enemy_ladder_yadder_sub_rise_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_ladder_yadder_rise_init(s); break;
    case 0x02u: enemy_ladder_yadder_rise_delay(s); break;
    case 0x04u: enemy_ladder_yadder_rise_step(s); break;
    default: break;
    }
}

void enemy_ladder_yadder_rise_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w8(s, 0x37u, 0x20u);
    mmx_dp_w8(s, 0x34u, 0x30u);
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x35u));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
    enemy_anim_start(s, 0x00u);
    enemy_ladder_yadder_rise_delay(s);
}

void enemy_ladder_yadder_rise_delay(MmxState *s) {
    enemy_ladder_yadder_delay(s);
}

void enemy_ladder_yadder_rise_step(MmxState *s) {
    if (!enemy_ladder_yadder_leg_done(s)) {
        enemy_ladder_yadder_move(s);
    }
}

void enemy_ladder_yadder_sub_turn_top(MmxState *s) {
    if (enemy_ladder_yadder_turn_frame(s, 0x01u)) {
        enemy_set_sub(s, 0x04u);
        return;
    }
    uint8_t frame = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu);
    if (frame == 0x02u) {
        mmx_dp_w8(s, 0x34u, 0x00u);
    }
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, 0x35u) + enemy_data_r8(s, (uint16_t)(TURN_X_OFFSETS + frame))));
}

void enemy_ladder_yadder_sub_fall_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_ladder_yadder_fall_init(s); break;
    case 0x02u: enemy_ladder_yadder_fall_delay(s); break;
    case 0x04u: enemy_ladder_yadder_fall_step(s); break;
    default: break;
    }
}

void enemy_ladder_yadder_fall_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x35u));
    mmx_dp_w8(s, 0x38u, 0x3Cu);
    mmx_dp_w8(s, 0x34u, 0x40u);
    mmx_dp_w8(s, 0x37u, 0x20u);
    enemy_anim_start(s, 0x02u);
    enemy_ladder_yadder_fall_delay(s);
}

void enemy_ladder_yadder_fall_delay(MmxState *s) {
    enemy_ladder_yadder_delay(s);
}

void enemy_ladder_yadder_fall_step(MmxState *s) {
    if (dp_dec8(s, 0x38u) == 0u) {
        enemy_set_sub(s, 0x06u);
    } else if (!enemy_ladder_yadder_leg_done(s)) {
        enemy_ladder_yadder_move(s);
    }
}

void enemy_ladder_yadder_sub_turn_bottom(MmxState *s) {
    if (enemy_ladder_yadder_turn_frame(s, 0x03u)) {
        enemy_set_sub(s, 0x00u);
        return;
    }
    uint8_t frame = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu);
    if (frame == 0x00u) {
        mmx_dp_w8(s, 0x34u, 0x70u);
    }
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, 0x35u) - enemy_data_r8(s, (uint16_t)(TURN_X_OFFSETS + frame))));
}

void enemy_ladder_yadder_state_delete(MmxState *s) {
    object_delete(s);
}

void enemy_ladder_yadder_bounce_vertical(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_Y, dp_minus16(s, OBJ_Y_SPEED) ? 0x10u : 0xF0u);
    object_probe_tile_long(s);
    if (get_a8(s) != 0x12u) {
        dp_negate16(s, OBJ_Y_SPEED);
        mmx_dp_w8(s, 0x33u, 0x20u);
    }
}
