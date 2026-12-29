#include "mmx_enemy.h"

#define LEAP_READY 0x35u
#define NEXT_ACTION 0x36u
#define SHOT_FIRED 0x37u
#define LEAPS 0x38u
#define HOME_X 0x39u
#define TURNED_HOME 0x3Bu

void enemy_ray_bit(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_ray_bit_state_init(s); break;
    case 0x02u: enemy_ray_bit_state_wait(s); break;
    case 0x04u: enemy_ray_bit_state_jump(s); break;
    case 0x06u: enemy_ray_bit_state_fire(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_HP) != 0u) {
        if (!enemy_shots_hit(s)) {
            dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x34u));
        } else if (enemy_out_of_hp(s)) {
            object_spawn_effect_here(s);
            enemy_drop(s, 0x01u);
            object_delete(s);
            return;
        } else {
            dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        }
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
    if (enemy_left_area(s)) {
        object_delete(s);
    }
}

void enemy_ray_bit_state_init(MmxState *s) {
    enemy_init_common(s);
    enemy_remember_palette(s, 0x34u);
    mmx_dp_w8(s, OBJ_HP, 0x04u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w8(s, LEAP_READY, 0x00u);
    mmx_dp_w8(s, SHOT_FIRED, 0x00u);
    mmx_dp_w8(s, LEAPS, 0x00u);
    mmx_dp_w8(s, TURNED_HOME, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD3F8u);
    mmx_dp_w16(s, HOME_X, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w8(s, 0x33u, 0x01u);
    enemy_ray_bit_jump_toward_player(s);
    mmx_dp_w8(s, NEXT_ACTION, 0x01u);
    enemy_anim_start(s, 0x05u);
}

void enemy_ray_bit_state_wait(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x01u) {
        object_anim_advance(s);
        return;
    }
    if (mmx_dp_r8(s, 0x33u) == 0x10u) {
        enemy_ray_bit_check_home_range(s);
        if (mmx_dp_r8(s, TURNED_HOME) == 0u) {
            enemy_ray_bit_jump_toward_player(s);
        } else {
            mmx_dp_w8(s, TURNED_HOME, 0x00u);
        }
    }
    if (dp_dec8(s, 0x33u) != 0u) {
        return;
    }
    if (mmx_dp_r8(s, NEXT_ACTION) > 0x01u) {
        enemy_anim_start(s, 0x02u);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        return;
    }
    if (mmx_dp_r8(s, NEXT_ACTION) == 0u) {
        enemy_ray_bit_roll_action(s);
    }
    dp_inc8(s, 0x33u);
    if (mmx_dp_r8(s, LEAP_READY) == 0u) {
        mmx_dp_w8(s, OBJ_PARAM, 0x00u);
        enemy_anim_start(s, 0x00u);
        mmx_dp_w8(s, LEAP_READY, 0x01u);
    } else if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, LEAP_READY, 0x00u);
    } else {
        object_anim_advance(s);
    }
}

void enemy_ray_bit_state_jump(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        mmx_dp_w8(s, OBJ_X_SPEED, 0x00u);
    }
    if (enemy_on_floor(s)) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, NEXT_ACTION, 0x00u);
        mmx_dp_w8(s, 0x33u, 0x1Eu);
        enemy_anim_start(s, 0x05u);
    } else if (!dp_minus16(s, OBJ_Y_SPEED)) {
        object_anim_advance(s);
    } else if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, OBJ_PARAM, 0x01u);
        enemy_anim_start(s, 0x01u);
    }
}

void enemy_ray_bit_state_fire(MmxState *s) {
    if (mmx_dp_r8(s, SHOT_FIRED) == 0u && mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x01u) {
        enemy_ray_bit_spawn_ray_bit_shot(s);
        mmx_dp_w8(s, SHOT_FIRED, 0x01u);
    }
    if (enemy_anim_ended(s)) {
        enemy_ray_bit_reset_to_wait(s);
        mmx_dp_w8(s, SHOT_FIRED, 0x00u);
    } else {
        object_anim_advance(s);
    }
}

void enemy_ray_bit_jump_toward_player(MmxState *s) {
    object_face_player_bank_07(s);
    enemy_ray_bit_set_jump_x_speed(s);
}

void enemy_ray_bit_set_jump_x_speed(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_faces_right(s) ? 0x0180u : 0xFE80u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0400u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
}

void enemy_ray_bit_check_home_range(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t home = mmx_dp_r16(s, HOME_X);
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0080u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, home);
    if (enemy_abs_diff(x, home) < 0x0080u) {
        return;
    }
    if (x >= home) {
        dp_clear_bits(s, OBJ_ATTR, 0x40u);
    } else {
        dp_set_bits(s, OBJ_ATTR, 0x40u);
    }
    mmx_dp_w8(s, TURNED_HOME, 0x01u);
    enemy_ray_bit_set_jump_x_speed(s);
}

void enemy_ray_bit_roll_action(MmxState *s) {
    if (enemy_random(s, 0x0003u) != 0u) {
        mmx_dp_w8(s, NEXT_ACTION, 0x01u);
        if (dp_inc8(s, LEAPS) <= 0x03u) {
            return;
        }
    }
    mmx_dp_w8(s, NEXT_ACTION, 0x02u);
    mmx_dp_w8(s, LEAPS, 0x00u);
}

void enemy_ray_bit_spawn_ray_bit_shot(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x22u);
    enemy_copy_look(s, slot, (uint8_t)(mmx_dp_r8(s, 0x34u) | mmx_dp_r8(s, OBJ_ATTR)));
    mmx_wram_w8(s, slot + 0x0Bu, 0x03u);
    mmx_wram_w8(s, slot + 0x16u, 0x85u);
    mmx_wram_w16(s, slot + 0x1Au, enemy_faces_right(s) ? 0x0240u : 0xFDC0u);
    enemy_place(s, slot, 0x0000u, 0x0000u);
    mmx_wram_w16(s, slot + 0x20u, 0xD402u);
}

void enemy_ray_bit_reset_to_wait(MmxState *s) {
    enemy_anim_start(s, 0x05u);
    mmx_dp_w8(s, 0x33u, 0x1Eu);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, NEXT_ACTION, 0x00u);
    mmx_dp_w8(s, LEAP_READY, 0x00u);
}
