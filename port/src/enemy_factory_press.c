#include "mmx_enemy.h"

static bool enemy_factory_press_crusher_near(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    for (uint32_t slot = 0x0E68u; slot < 0x1228u; slot += 0x40u) {
        if (mmx_wram_r8(s, slot) != 0u && mmx_wram_r8(s, slot + OBJ_TYPE) == 0x2Au &&
            (mmx_wram_r8(s, slot + OBJ_ANIM_FLAGS) & 0x02u) == 0u &&
            enemy_abs_diff(mmx_wram_r16(s, slot + OBJ_X_POS), x) < 0x0028u) {
            return true;
        }
    }
    return false;
}

static void enemy_factory_press_hold_x(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x36u));
    object_anim_advance(s);
}

void enemy_factory_press(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_factory_press_state_init(s); break;
    case 0x02u: enemy_factory_press_state_wait_trigger(s); break;
    case 0x04u: enemy_factory_press_state_shake(s); break;
    case 0x06u: enemy_factory_press_state_fall(s); break;
    case 0x08u: enemy_factory_press_state_rise(s); break;
    default: break;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD160u);
    enemy_test_player_shots(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD156u);
    enemy_test_player_shots(s);
    dp_add16(s, OBJ_Y_POS, 0x0030u);
    object_update_visibility(s);
    if (enemy_left_area(s)) {
        object_delete(s);
        return;
    }
    dp_add16(s, OBJ_Y_POS, 0xFFD0u);
}

void enemy_factory_press_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x35u, 0x01u);
    mmx_dp_w8(s, 0x38u, 0x14u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
    dp_add16(s, OBJ_Y_POS, 0xFFEFu);
    mmx_dp_w16(s, 0x33u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_dp_w16(s, 0x36u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w8(s, OBJ_GRAVITY, 0x50u);
    enemy_anim_start(s, 0x00u);
}

void enemy_factory_press_state_wait_trigger(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_wram_w16(s, WRAM_SCRATCH, x);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, y);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, s->dp);
    if (enemy_factory_press_crusher_near(s) ||
        (enemy_abs_diff(mmx_wram_r16(s, WRAM_PLAYER_X_POS), x) < 0x0020u && mmx_wram_r16(s, WRAM_PLAYER_Y_POS) >= y)) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    enemy_factory_press_push_player(s);
}

void enemy_factory_press_state_shake(MmxState *s) {
    uint8_t timer = dp_dec8(s, 0x38u);
    if (timer == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, 0x38u, 0x14u);
    } else {
        uint8_t step = ((timer & 0x01u) != 0u) ? 0x02u : 0xFEu;
        mmx_wram_w8(s, WRAM_SCRATCH, step);
        mmx_dp_w8(s, OBJ_X_POS, (uint8_t)(mmx_dp_r8(s, OBJ_X_POS) - step));
    }
    enemy_factory_press_push_player(s);
}

static void enemy_factory_press_crush_player(MmxState *s) {
    uint16_t depth = mmx_wram_r16(s, WRAM_SCRATCH + 6u);
    if (depth >= 0x0008u || (mmx_wram_r16(s, WRAM_SCRATCH + 2u) & 0x8000u) != 0u) {
        return;
    }
    if (depth >= 0x0004u) {
        depth = 0x0003u;
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, depth);
    }
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) - depth));
    if (((mmx_wram_r8(s, WRAM_PLAYER_SOLID_FLAGS) | mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS)) & 0x04u) != 0u) {
        enemy_contact_damage(s);
    }
}

void enemy_factory_press_state_fall(MmxState *s) {
    enemy_factory_press_push_player(s);
    enemy_factory_press_crush_player(s);
    if (dp_dec8(s, 0x35u) == 0u) {
        mmx_dp_w8(s, 0x35u, 0x01u);
        object_apply_accel_down(s);
        if ((mmx_dp_r8(s, 0x2Cu) & 0x7Fu) != 0u) {
            object_carry_player(s);
        }
        object_collide_terrain(s);
        if (mmx_dp_r8(s, OBJ_VERTICAL_TILE) != 0u) {
            set_a8(s, 0x10u);
            camera_shake_y_start(s);
            enemy_sound(s, 0x3Du);
            mmx_dp_w8(s, OBJ_STATE, 0x08u);
            mmx_dp_w8(s, 0x35u, 0x2Cu);
            enemy_anim_start(s, 0x01u);
            enemy_test_other_enemies(s);
            if (!s->z && get_a8(s) == 0x2Au) {
                dp_add16(s, OBJ_Y_POS, 0xFFFAu);
            }
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0180u);
        }
    }
    enemy_factory_press_hold_x(s);
}

void enemy_factory_press_state_rise(MmxState *s) {
    enemy_factory_press_push_player(s);
    if (dp_dec8(s, 0x35u) == 0u) {
        mmx_dp_w8(s, 0x35u, 0x01u);
        enemy_anim_start(s, 0x00u);
        object_apply_speed_y(s);
        if (((mmx_dp_r16(s, OBJ_Y_POS) - mmx_dp_r16(s, 0x33u)) & 0x8000u) != 0u) {
            mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
            mmx_dp_w8(s, OBJ_STATE, 0x02u);
            mmx_dp_w8(s, 0x35u, 0x20u);
        }
    }
    enemy_factory_press_hold_x(s);
}

void enemy_factory_press_push_player(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, 0xD160u);
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    object_solid_push_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD156u);
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    object_solid_push_player(s);
}
