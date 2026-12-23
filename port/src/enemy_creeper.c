#include "mmx_enemy.h"

static void enemy_creeper_advance_and_check_range(MmxState *s) {
    object_anim_advance(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
    }
}

static void enemy_creeper_turn_at_wall(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        dp_flip_bits(s, OBJ_ATTR, 0x40u);
        dp_negate16(s, OBJ_X_SPEED);
    }
}

static void enemy_creeper_explode(MmxState *s) {
    object_spawn_effect_here(s);
    object_delete_keep_record(s);
}

void enemy_creeper(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x33u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_creeper_state_init(s); break;
    case 0x02u: enemy_creeper_state_nop(s); break;
    case 0x04u: enemy_creeper_state_fall(s); break;
    case 0x06u: enemy_creeper_state_walk(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    if (enemy_shots_hit(s)) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        if (enemy_out_of_hp(s)) {
            enemy_drop(s, 0x01u);
            enemy_creeper_explode(s);
            return;
        }
    }
    if (enemy_probe(s, 0x00u, 0x00u) >= 0x34u) {
        enemy_creeper_explode(s);
        return;
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_creeper_state_init(MmxState *s) {
    uint8_t side = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u);
    enemy_init_common(s);
    dp_set_bits(s, OBJ_ATTR, side);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    enemy_anim_start(s, 0x03u);
    uint16_t speed = enemy_data_r16(s, (uint16_t)(0xCB64u + (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) << 1)));
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_faces_right(s) ? speed : (uint16_t)(0u - speed));
    mmx_dp_w16(s, OBJ_HITBOX, 0xCB5Au);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
}

void enemy_creeper_state_nop(MmxState *s) {
    (void)s;
}

void enemy_creeper_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    enemy_creeper_turn_at_wall(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        enemy_anim_start(s, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        uint8_t side = enemy_player_side(s);
        dp_clear_bits(s, OBJ_ATTR, 0x40u);
        dp_set_bits(s, OBJ_ATTR, side);
        mmx_dp_w16(s, OBJ_X_SPEED, (side != 0u) ? 0x0080u : 0xFF80u);
        return;
    }
    enemy_creeper_advance_and_check_range(s);
}

void enemy_creeper_state_walk(MmxState *s) {
    object_apply_speed_x(s);
    object_collide_terrain(s);
    enemy_creeper_turn_at_wall(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        enemy_anim_start(s, 0x03u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
    }
    enemy_creeper_advance_and_check_range(s);
}
