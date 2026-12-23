#include "mmx_enemy.h"

void enemy_metal_wing(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_metal_wing_state_init(s); break;
    case 0x02u: enemy_metal_wing_state_active(s); break;
    case 0x04u: enemy_metal_wing_state_crash(s); break;
    default: break;
    }
}

void enemy_metal_wing_state_init(MmxState *s) {
    enemy_table_collect_same_type(s);
    if ((s->y & 0xFFu) >= 0x0Au || (mmx_wram_r8(s, 0x0C26u) & 0x20u) == 0u) {
        object_delete(s);
        return;
    }
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, OBJ_HP, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    if (enemy_player_side(s) != 0u) {
        object_delete(s);
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD0BEu);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0480u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
    enemy_anim_start(s, 0x02u);
}

void enemy_metal_wing_state_active(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 86u) | 0x40u));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_metal_wing_sub_wait(s); break;
    case 0x02u: enemy_metal_wing_sub_boost_dispatch(s); break;
    case 0x04u: enemy_metal_wing_sub_brake(s); break;
    default: break;
    }
    enemy_test_player_shots(s);
    if ((get_a8(s) & 0x80u) != 0u) {
        object_spawn_effect_here(s);
        enemy_set_state(s, 0x04u);
        return;
    }
    if (get_a8(s) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_metal_wing_sub_wait(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        uint8_t delay = 0x01u;
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
            prng_next(s);
            delay = (uint8_t)((s->a & 0x7Eu) + 0x3Cu);
        }
        mmx_dp_w8(s, 0x33u, delay);
        enemy_anim_start(s, 0x00u);
    }
    if (dp_dec8(s, 0x33u) == 0u) {
        enemy_set_sub(s, 0x04u);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void enemy_metal_wing_sub_boost_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_metal_wing_boost_init(s); break;
    case 0x02u: enemy_metal_wing_boost_anim(s); break;
    case 0x04u: enemy_metal_wing_boost_accel(s); break;
    default: break;
    }
}

void enemy_metal_wing_boost_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x40u);
    enemy_anim_start(s, 0x02u);
    enemy_metal_wing_boost_anim(s);
}

void enemy_metal_wing_boost_anim(MmxState *s) {
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
        enemy_anim_start(s, 0x00u);
    }
    object_apply_accel_down_right(s);
    object_anim_advance(s);
}

void enemy_metal_wing_boost_accel(MmxState *s) {
    object_apply_accel_down_right(s);
    if (mmx_dp_r16(s, OBJ_X_SPEED) > 0x0680u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0680u);
        enemy_set_sub(s, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_metal_wing_sub_brake(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x04u);
        enemy_anim_start(s, 0x01u);
    }
    object_apply_accel_down_left(s);
    if ((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0040u) < mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) ||
        mmx_dp_r16(s, OBJ_X_SPEED) < 0x0200u) {
        enemy_set_sub(s, 0x02u);
        return;
    }
    object_anim_advance(s);
}

void enemy_metal_wing_state_crash(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_metal_wing_crash_init(s); break;
    case 0x02u: enemy_metal_wing_crash_fall(s); break;
    case 0x04u: enemy_metal_wing_crash_explode(s); break;
    default: break;
    }
    object_update_visibility(s);
}

void enemy_metal_wing_crash_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x10u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x10u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x10u);
    enemy_anim_start(s, 0x03u);
    enemy_metal_wing_crash_fall(s);
}

void enemy_metal_wing_crash_fall(MmxState *s) {
    enemy_metal_wing_spawn_smoke(s);
    object_probe_tile_long(s);
    if (get_a8(s) >= 0x34u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    object_apply_accel_down_left(s);
    if (mmx_dp_r16(s, OBJ_X_SPEED) <= 0x0200u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0200u);
    }
    object_anim_advance(s);
}

void enemy_metal_wing_crash_explode(MmxState *s) {
    object_spawn_effect_here(s);
    object_delete(s);
}

void enemy_metal_wing_spawn_smoke(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x07u) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x09u);
    mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
    prng_next(s);
    mmx_wram_w16(s, slot + 0x05u, (uint16_t)((s->a & 0x000Fu) + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
}
