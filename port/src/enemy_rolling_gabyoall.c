#include "mmx_enemy.h"

#define ATTACK_FLAGS 0x36u
#define CHARGE_CENTER 0x37u
#define CHARGES 0x39u
#define CURLED OBJ_PARAM

static void enemy_rolling_gabyoall_walk(MmxState *s) {
    object_apply_speed_x(s);
    enemy_rolling_gabyoall_turn_at_range(s);
}

static void enemy_rolling_gabyoall_back_to_patrol(MmxState *s) {
    enemy_set_state(s, 0x02u);
    mmx_dp_w8(s, 0x33u, 0x28u);
}

static void enemy_rolling_gabyoall_attack_anim(MmxState *s) {
    if (enemy_anim_ended(s)) {
        enemy_rolling_gabyoall_back_to_patrol(s);
        return;
    }
    enemy_rolling_gabyoall_walk(s);
    object_anim_advance(s);
}

static uint16_t enemy_rolling_gabyoall_pick_hitbox(const MmxState *s) {
    uint8_t flags = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((flags & 0x10u) != 0u) {
        return 0xD3D9u;
    }
    return ((flags & 0x22u) == 0x22u) ? 0xD3E3u : 0xD3DEu;
}

void enemy_rolling_gabyoall(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_rolling_gabyoall_state_init(s); break;
    case 0x02u: enemy_rolling_gabyoall_state_patrol(s); break;
    case 0x04u: enemy_rolling_gabyoall_state_attack_dispatch(s); break;
    default: break;
    }
    mmx_dp_w16(s, OBJ_HITBOX, enemy_rolling_gabyoall_pick_hitbox(s));
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x30u) != 0x30u) {
        enemy_test_player_shots(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x20u) == 0u) {
        enemy_contact_damage(s);
    }
    object_update_visibility(s);
    if (enemy_left_area(s)) {
        object_delete(s);
    }
}

void enemy_rolling_gabyoall_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD3D9u);
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_player_ahead_x(s) ? 0x00C0u : 0xFF40u);
    mmx_dp_w16(s, 0x34u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w8(s, 0x33u, 0x28u);
    enemy_anim_start(s, 0x03u);
    mmx_dp_w8(s, CURLED, 0x01u);
}

void enemy_rolling_gabyoall_state_patrol(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0u) {
        mmx_dp_w8(s, ATTACK_FLAGS, 0x00u);
        enemy_rolling_gabyoall_try_start_attack(s);
        if (get_a8(s) != 0xFFu) {
            return;
        }
        mmx_dp_w8(s, 0x33u, 0x28u);
    }
    enemy_rolling_gabyoall_walk(s);
}

void enemy_rolling_gabyoall_state_attack_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_rolling_gabyoall_attack_init(s); break;
    case 0x02u: enemy_rolling_gabyoall_attack_anim_a(s); break;
    case 0x04u: enemy_rolling_gabyoall_attack_anim_b(s); break;
    case 0x06u: enemy_rolling_gabyoall_attack_hold(s); break;
    case 0x08u: enemy_rolling_gabyoall_attack_recover(s); break;
    default: break;
    }
}

void enemy_rolling_gabyoall_attack_init(MmxState *s) {
    uint8_t flags = mmx_dp_r8(s, ATTACK_FLAGS);
    bool curl = (flags & 0x03u) == 0x01u;
    bool right = (flags & 0x0Cu) == 0x04u;
    enemy_anim_start(s, curl ? 0x01u : 0x02u);
    mmx_dp_w8(s, CURLED, curl ? 0x01u : 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, curl ? 0x04u : 0x02u);
    mmx_dp_w16(s, OBJ_X_SPEED, right ? 0x00C0u : 0xFF40u);
    if (mmx_dp_r8(s, CHARGES) != 0u) {
        uint16_t lead = right ? 0x0020u : 0xFFE0u;
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x33u, 0x80u);
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, lead);
        dp_add16(s, CHARGE_CENTER, lead);
    }
}

void enemy_rolling_gabyoall_attack_anim_a(MmxState *s) {
    enemy_rolling_gabyoall_attack_anim(s);
}

void enemy_rolling_gabyoall_attack_anim_b(MmxState *s) {
    enemy_rolling_gabyoall_attack_anim(s);
}

void enemy_rolling_gabyoall_attack_hold(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        return;
    }
    if (!enemy_anim_ended(s)) {
        object_anim_advance(s);
    } else if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu) == 0x01u) {
        enemy_anim_start(s, 0x02u);
        mmx_dp_w8(s, CURLED, 0x00u);
    } else {
        mmx_dp_w8(s, CURLED, 0x01u);
        enemy_anim_start(s, 0x01u);
    }
    enemy_rolling_gabyoall_walk(s);
}

void enemy_rolling_gabyoall_attack_recover(MmxState *s) {
    if (enemy_anim_ended(s)) {
        enemy_rolling_gabyoall_back_to_patrol(s);
        return;
    }
    object_anim_advance(s);
    enemy_rolling_gabyoall_walk(s);
}

void enemy_rolling_gabyoall_try_start_attack(MmxState *s) {
    enemy_rolling_gabyoall_roll_attack(s);
    if (get_a8(s) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    bool curled = mmx_dp_r8(s, CURLED) != 0u;
    dp_set_bits(s, ATTACK_FLAGS, curled ? 0x02u : 0x01u);
    mmx_dp_w8(s, CURLED, curled ? 0x00u : 0x01u);
    dp_set_bits(s, ATTACK_FLAGS, enemy_player_ahead_x(s) ? 0x04u : 0x08u);
    set_a8(s, mmx_dp_r8(s, ATTACK_FLAGS));
}

void enemy_rolling_gabyoall_roll_attack(MmxState *s) {
    bool curled = mmx_dp_r8(s, CURLED) != 0u;
    uint8_t roll = (uint8_t)enemy_random(s, 0x0007u);
    if (curled && roll == 0u) {
        mmx_dp_w8(s, CHARGES, 0x00u);
        set_a8(s, 0xFFu);
        return;
    }
    if (!curled && roll >= 0x04u) {
        set_a8(s, 0xFFu);
        return;
    }
    if (roll >= (curled ? 0x04u : 0x02u)) {
        mmx_dp_w8(s, CHARGES, 0x01u);
        mmx_dp_w16(s, CHARGE_CENTER, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    } else {
        mmx_dp_w8(s, CHARGES, 0x00u);
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    set_a8(s, 0x00u);
}

void enemy_rolling_gabyoall_turn_at_range(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t home = mmx_dp_r16(s, 0x34u);
    uint16_t distance = enemy_abs_diff(x, home);
    uint16_t limit = (x >= home) ? 0x0030u : 0xFFD0u;
    mmx_wram_w16(s, WRAM_SCRATCH, distance);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, limit);
    if (((distance - 0x0030u) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(home + limit));
        dp_negate16(s, OBJ_X_SPEED);
        dp_flip_bits(s, OBJ_ATTR, 0x40u);
    }
}
