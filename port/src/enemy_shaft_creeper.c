#include "mmx_enemy.h"

#define START_Y 0x35u

static uint16_t enemy_shaft_creeper_forward(const MmxState *s, uint16_t v) {
    return enemy_faces_right(s) ? v : (uint16_t)(0u - v);
}

static uint16_t enemy_shaft_creeper_fallen(const MmxState *s) {
    return (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_dp_r16(s, START_Y));
}

static void enemy_shaft_creeper_change_state(MmxState *s, uint8_t state, uint8_t anim, uint16_t hitbox) {
    mmx_dp_w16(s, OBJ_HITBOX, hitbox);
    mmx_dp_w8(s, OBJ_STATE, state);
    enemy_anim_start(s, anim);
}

void enemy_shaft_creeper(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_shaft_creeper_state_init(s); break;
    case 0x02u: enemy_shaft_creeper_state_windup(s); break;
    case 0x04u: enemy_shaft_creeper_state_rise(s); break;
    case 0x06u: enemy_shaft_creeper_state_fall(s); break;
    case 0x08u: enemy_shaft_creeper_state_slide(s); break;
    default: break;
    }
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x34u));
    if (enemy_shots_hit(s)) {
        if ((get_a8(s) & 0x80u) != 0u) {
            object_spawn_effect_here(s);
            dp_add16(s, OBJ_X_POS, enemy_shaft_creeper_forward(s, (mmx_dp_r8(s, OBJ_SUB_STATE) >= 0x02u) ? 0x0006u : 0x000Au));
            enemy_drop(s, 0x05u);
            object_delete_keep_record(s);
            return;
        }
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    enemy_contact_damage(s);
    if (enemy_left_area(s)) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_shaft_creeper_state_init(MmxState *s) {
    enemy_remember_palette(s, 0x34u);
    mmx_dp_w8(s, OBJ_HP, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w16(s, START_Y, mmx_dp_r16(s, OBJ_Y_POS));
    enemy_shaft_creeper_change_state(s, 0x02u, 0x07u, 0xD802u);
}

void enemy_shaft_creeper_state_windup(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        dp_add16(s, OBJ_X_POS, enemy_shaft_creeper_forward(s, 0x0004u));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF40u);
        enemy_shaft_creeper_change_state(s, 0x04u, 0x05u, 0xD80Cu);
    }
}

void enemy_shaft_creeper_state_rise(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
    if (enemy_shaft_creeper_fallen(s) >= 0x0080u) {
        mmx_dp_w16(s, OBJ_X_SPEED, enemy_shaft_creeper_forward(s, 0x0100u));
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        enemy_shaft_creeper_change_state(s, 0x06u, 0x03u, 0xD802u);
    }
}

void enemy_shaft_creeper_state_fall(MmxState *s) {
    object_apply_accel_down_left(s);
    object_collide_terrain(s);
    object_anim_advance(s);
    if (enemy_shaft_creeper_fallen(s) >= 0x00C0u && enemy_on_floor(s)) {
        mmx_dp_w16(s, OBJ_X_SPEED, enemy_shaft_creeper_forward(s, 0x00C0u));
        enemy_shaft_creeper_change_state(s, 0x08u, 0x04u, 0xD816u);
    }
}

void enemy_shaft_creeper_state_slide(MmxState *s) {
    object_apply_speed_x(s);
    object_collide_terrain(s);
    object_anim_advance(s);
    uint8_t walls = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((walls & 0x02u) != 0u) {
        dp_set_bits(s, OBJ_ATTR, 0x40u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x00C0u);
    } else if ((walls & 0x01u) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x40u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFF40u);
    }
}
