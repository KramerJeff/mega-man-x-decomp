#include "mmx_enemy.h"

#define GUNNER 0x33u
#define PILLAR 0x35u
#define TARGET_Y 0x37u
#define FIRE_TIMER 0x39u
#define PAUSE_TIMER 0x3Au
#define GUNNER_DEAD 0x3Bu
#define TOP_Y 0x3Cu
#define SECOND_PILLAR 0x3Eu

static void enemy_lift_cannon_platform_push(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    object_solid_push_player(s);
}

static bool enemy_lift_cannon_platform_player_on(const MmxState *s) {
    return (mmx_dp_r8(s, 0x2Cu) & 0x7Fu) != 0u;
}

static void enemy_lift_cannon_platform_carry(MmxState *s) {
    if (enemy_lift_cannon_platform_player_on(s)) {
        object_carry_player(s);
    }
}

static bool enemy_lift_cannon_platform_try_fire(MmxState *s) {
    if (mmx_dp_r8(s, GUNNER_DEAD) != 0u || dp_dec8(s, FIRE_TIMER) != 0u) {
        return false;
    }
    uint8_t frame = mmx_wram_r8(s, mmx_dp_r16(s, GUNNER) + OBJ_ANIM_FLAGS);
    if ((frame & ((mmx_dp_r8(s, OBJ_STEP) != 0u) ? 0x02u : 0x01u)) == 0u) {
        dp_inc8(s, FIRE_TIMER);
        return false;
    }
    enemy_lift_cannon_platform_enter_state_8(s);
    return true;
}

static bool enemy_lift_cannon_platform_above(const MmxState *s, uint8_t limit) {
    return ((mmx_dp_r16(s, OBJ_Y_POS) - mmx_dp_r16(s, limit)) & 0x8000u) != 0u;
}

static void enemy_lift_cannon_platform_clear_child(MmxState *s, uint8_t link, uint8_t type) {
    uint32_t slot = mmx_dp_r16(s, link);
    if (mmx_wram_r8(s, slot + OBJ_TYPE) == type) {
        mmx_wram_w16(s, slot, 0x0000u);
        mmx_wram_w16(s, slot + 0x02u, 0x0000u);
        mmx_wram_w16(s, slot + 0x0Eu, 0x0000u);
    }
}

void enemy_lift_cannon_platform(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_lift_cannon_platform_state_init(s); break;
    case 0x02u: enemy_lift_cannon_platform_state_idle(s); break;
    case 0x04u: enemy_lift_cannon_platform_state_move_up(s); break;
    case 0x06u: enemy_lift_cannon_platform_state_move_down(s); break;
    case 0x08u: enemy_lift_cannon_platform_state_pause_fire(s); break;
    case 0x0Au: enemy_lift_cannon_platform_state_wait_player_off(s); break;
    case 0x0Cu: enemy_lift_cannon_platform_state_drop(s); break;
    case 0x0Eu: enemy_lift_cannon_platform_state_grounded(s); break;
    case 0x10u: enemy_lift_cannon_platform_state_return_home(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, GUNNER_DEAD) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Cu);
        mmx_dp_w8(s, GUNNER_DEAD, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    }
    enemy_test_player_shots(s);
    object_update_visibility_wide(s);
    if (s->c) {
        enemy_lift_cannon_platform_clear_children(s);
        object_delete(s);
    }
}

void enemy_lift_cannon_platform_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, GUNNER_DEAD, 0x00u);
    dp_inc8(s, 0x30u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, FIRE_TIMER, 0x25u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x01u);
    enemy_anim_start(s, 0x07u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, OBJ_STEP, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD4C9u);
    mmx_dp_w16(s, TOP_Y, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0090u));
    enemy_lift_cannon_platform_spawn_enemy_lift_cannon(s);
    enemy_lift_cannon_platform_spawn_enemy_lift_cannon_pillar(s);
}

void enemy_lift_cannon_platform_state_idle(MmxState *s) {
    enemy_lift_cannon_platform_push(s);
    if (dp_dec8(s, OBJ_X_ACCEL) != 0u) {
        return;
    }
    uint16_t player_y = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    bool down = player_y >= mmx_dp_r16(s, OBJ_Y_POS);
    uint16_t offset = down ? 0xFFE0u : 0x0048u;
    mmx_wram_w16(s, WRAM_SCRATCH, offset);
    mmx_dp_w16(s, OBJ_Y_SPEED, down ? 0xFE80u : 0x0180u);
    mmx_dp_w8(s, OBJ_STATE, down ? 0x06u : 0x04u);
    mmx_dp_w16(s, TARGET_Y, (uint16_t)(player_y - offset));
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x60u);
}

void enemy_lift_cannon_platform_state_move_up(MmxState *s) {
    enemy_lift_cannon_platform_push(s);
    if (!enemy_lift_cannon_platform_try_fire(s)) {
        if (enemy_lift_cannon_platform_above(s, TOP_Y)) {
            mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        } else {
            object_apply_speed_y(s);
            if (enemy_lift_cannon_platform_above(s, TARGET_Y)) {
                mmx_dp_w8(s, OBJ_STATE, 0x02u);
            }
        }
        object_anim_advance(s);
    }
    enemy_lift_cannon_platform_carry(s);
}

void enemy_lift_cannon_platform_state_move_down(MmxState *s) {
    enemy_lift_cannon_platform_push(s);
    if (!enemy_lift_cannon_platform_try_fire(s)) {
        object_apply_speed_y(s);
        object_collide_terrain(s);
        if (enemy_on_floor(s) || ((mmx_dp_r16(s, TARGET_Y) - mmx_dp_r16(s, OBJ_Y_POS)) & 0x8000u) != 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x02u);
        }
        object_anim_advance(s);
    }
    enemy_lift_cannon_platform_carry(s);
}

void enemy_lift_cannon_platform_state_pause_fire(MmxState *s) {
    enemy_lift_cannon_platform_push(s);
    if (dp_dec8(s, PAUSE_TIMER) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, mmx_dp_r8(s, OBJ_SUB_STATE));
        mmx_wram_w8(s, mmx_dp_r16(s, GUNNER) + 0x3Du, 0x01u);
    }
}

void enemy_lift_cannon_platform_state_wait_player_off(MmxState *s) {
    enemy_lift_cannon_platform_push(s);
    if (enemy_lift_cannon_platform_player_on(s)) {
        object_anim_advance(s);
    } else {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
    }
}

void enemy_lift_cannon_platform_state_drop(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Eu);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    }
}

void enemy_lift_cannon_platform_state_grounded(MmxState *s) {
    enemy_lift_cannon_platform_push(s);
    if (!enemy_lift_cannon_platform_player_on(s)) {
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    } else if (dp_inc8(s, OBJ_X_ACCEL) == 0x5Au) {
        mmx_dp_w8(s, OBJ_STATE, 0x10u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0180u);
        mmx_dp_w16(s, TARGET_Y, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x00C8u));
    }
}

void enemy_lift_cannon_platform_state_return_home(MmxState *s) {
    enemy_lift_cannon_platform_push(s);
    if (!enemy_lift_cannon_platform_above(s, TARGET_Y)) {
        object_apply_speed_y(s);
        enemy_lift_cannon_platform_carry(s);
    }
}

void enemy_lift_cannon_platform_enter_state_8(MmxState *s) {
    uint32_t gunner = mmx_dp_r16(s, GUNNER);
    mmx_dp_w8(s, FIRE_TIMER, 0x25u);
    mmx_dp_w8(s, PAUSE_TIMER, 0x10u);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, OBJ_STATE));
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    mmx_wram_w8(s, gunner + 0x3Cu, 0x01u);
    mmx_dp_w8(s, OBJ_STEP, (mmx_wram_r8(s, gunner + OBJ_ANIM_FLAGS) == 0x01u) ? 0x01u : 0x00u);
}

void enemy_lift_cannon_platform_spawn_enemy_lift_cannon(MmxState *s) {
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x58u);
    mmx_dp_w16(s, GUNNER, slot);
    mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
    mmx_wram_w8(s, slot + 0x3Cu, 0x00u);
    enemy_place(s, slot, 0x0000u, 0xFFF2u);
    mmx_wram_w16(s, slot + 0x3Au, s->dp);
}

void enemy_lift_cannon_platform_spawn_enemy_lift_cannon_pillar(MmxState *s) {
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x5Au);
    mmx_dp_w16(s, PILLAR, slot);
    enemy_place(s, slot, 0x0000u, 0x0053u);
    mmx_wram_w16(s, slot + 0x3Au, s->dp);
    mmx_wram_w16(s, slot + 0x36u, 0x0000u);
    mmx_wram_w16(s, slot + 0x35u, 0x0000u);
}

void enemy_lift_cannon_platform_clear_children(MmxState *s) {
    enemy_lift_cannon_platform_clear_child(s, GUNNER, 0x58u);
    enemy_lift_cannon_platform_clear_child(s, PILLAR, 0x5Au);
    enemy_lift_cannon_platform_clear_child(s, SECOND_PILLAR, 0x5Au);
}
