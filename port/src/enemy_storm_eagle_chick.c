#include "mmx_enemy.h"

static void enemy_storm_eagle_chick_set_direction(MmxState *s, uint8_t angle) {
    uint8_t entry = (uint8_t)(angle * 4u);
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_data_r16(s, (uint16_t)(0xEE37u + entry)));
    mmx_dp_w16(s, OBJ_Y_SPEED, enemy_data_r16(s, (uint16_t)(0xEE39u + entry)));
}

void enemy_storm_eagle_chick(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_storm_eagle_chick_state_init(s); break;
    case 0x02u: enemy_storm_eagle_chick_state_aim(s); break;
    case 0x04u: enemy_storm_eagle_chick_state_fly(s); break;
    default: break;
    }
}

void enemy_storm_eagle_chick_state_init(MmxState *s) {
    enemy_init_common(s);
    dp_set_bits(s, OBJ_ATTR, 0x30u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    enemy_storm_eagle_chick_set_direction(s, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) * 8u + 0x04u));
    mmx_dp_w16(s, OBJ_HITBOX, 0xD461u);
    if ((mmx_dp_r8(s, OBJ_X_SPEED) & 0x80u) == 0u) {
        dp_set_bits(s, OBJ_ATTR, 0x40u);
    }
    enemy_anim_start(s, 0x09u);
    mmx_dp_w8(s, 0x33u, 0x10u);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    object_update_visibility(s);
}

void enemy_storm_eagle_chick_state_aim(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        object_angle_to_player(s);
        enemy_storm_eagle_chick_set_direction(s, get_a8(s));
        dp_clear_bits(s, OBJ_ATTR, 0x40u);
        if (!dp_minus16(s, OBJ_X_SPEED)) {
            dp_set_bits(s, OBJ_ATTR, 0x40u);
        }
    }
    enemy_storm_eagle_chick_state_fly(s);
}

void enemy_storm_eagle_chick_state_fly(MmxState *s) {
    object_apply_speed(s);
    object_anim_advance(s);
    enemy_contact_damage(s);
    if (get_a8(s) == 0u) {
        if (enemy_shots_hit(s)) {
            object_spawn_effect_here(s);
        } else {
            object_update_visibility(s);
            if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) != 0u) {
                return;
            }
        }
    }
    object_delete_keep_record(s);
}
