#include "mmx_enemy.h"

static void enemy_road_attacker_car_run_anim(MmxState *s, uint8_t anim) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        enemy_anim_start(s, anim);
    }
    object_anim_advance(s);
}

static void enemy_road_attacker_car_run_anim_with_hitbox(MmxState *s, uint8_t anim, uint16_t hitbox) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        enemy_anim_start(s, anim);
        mmx_dp_w16(s, OBJ_HITBOX, hitbox);
    }
    object_anim_advance(s);
}

static void enemy_road_attacker_car_add_contact(MmxState *s, uint8_t flag) {
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | flag));
}

void enemy_road_attacker_car(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, 0x33u);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, parent + 0x05u));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, parent + 0x08u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, parent + 0x11u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_road_attacker_car_state_init(s); break;
    case 0x02u: enemy_road_attacker_car_state_active(s); break;
    case 0x04u: enemy_road_attacker_car_state_anim_1(s); break;
    case 0x06u: enemy_road_attacker_car_state_anim_2(s); break;
    case 0x08u: enemy_road_attacker_car_state_anim_11(s); break;
    case 0x0Au: enemy_road_attacker_car_state_idle(s); break;
    case 0x0Cu: enemy_road_attacker_car_state_done(s); break;
    case 0x0Eu: enemy_road_attacker_car_state_anim_step(s); break;
    default: break;
    }
    enemy_road_attacker_car_step_offset(s);
    dp_add16(s, OBJ_Y_POS, (uint8_t)(mmx_dp_r8(s, 0x35u) + mmx_dp_r8(s, 0x2Cu)));
    parent = mmx_dp_r16(s, 0x33u);
    mmx_dp_w16(s, OBJ_ACTIVE, mmx_wram_r16(s, parent));
    mmx_dp_w16(s, OBJ_SUB_STATE, mmx_wram_r16(s, parent + 2u));
    uint8_t state = mmx_dp_r8(s, OBJ_STATE);
    if (state >= 0x04u && state != 0x0Au) {
        enemy_road_attacker_car_carry_player(s);
    }
    object_update_visibility(s);
}

void enemy_road_attacker_car_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    enemy_anim_start(s, 0x03u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC92Bu);
}

void enemy_road_attacker_car_state_idle(MmxState *s) {
    (void)s;
}

void enemy_road_attacker_car_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_road_attacker_car_sub_anim_3(s); break;
    case 0x02u: enemy_road_attacker_car_sub_anim_3_or_5(s); break;
    case 0x04u: enemy_road_attacker_car_sub_anim_4(s); break;
    case 0x06u: enemy_road_attacker_car_sub_anim_10(s); break;
    default: break;
    }
}

void enemy_road_attacker_car_sub_anim_3(MmxState *s) {
    enemy_road_attacker_car_run_anim(s, 0x03u);
}

void enemy_road_attacker_car_sub_anim_3_or_5(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        enemy_anim_start(s, 0x03u);
    }
    if (mmx_dp_r8(s, 0x3Bu) != 0u) {
        mmx_dp_w8(s, 0x3Bu, 0x00u);
        enemy_anim_start(s, 0x05u);
    }
    object_anim_advance(s);
}

void enemy_road_attacker_car_sub_anim_4(MmxState *s) {
    enemy_road_attacker_car_run_anim(s, 0x04u);
}

void enemy_road_attacker_car_sub_anim_10(MmxState *s) {
    enemy_road_attacker_car_run_anim(s, 0x10u);
}

void enemy_road_attacker_car_state_anim_1(MmxState *s) {
    enemy_road_attacker_car_run_anim_with_hitbox(s, 0x01u, 0xC92Fu);
}

void enemy_road_attacker_car_state_anim_2(MmxState *s) {
    enemy_road_attacker_car_run_anim_with_hitbox(s, 0x02u, 0xC933u);
}

void enemy_road_attacker_car_state_anim_11(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        enemy_anim_start(s, 0x11u);
    }
}

void enemy_road_attacker_car_state_anim_step(MmxState *s) {
    object_anim_advance(s);
}

void enemy_road_attacker_car_state_done(MmxState *s) {
    (void)s;
}

void enemy_road_attacker_car_step_offset(MmxState *s) {
    uint8_t request = mmx_dp_r8(s, 0x37u);
    if (request != 0u) {
        mmx_dp_w8(s, 0x36u, request);
        mmx_dp_w8(s, 0x37u, 0x00u);
        mmx_dp_w8(s, 0x39u, 0x01u);
    } else if (mmx_dp_r8(s, 0x36u) == mmx_dp_r8(s, 0x35u)) {
        return;
    }
    if (dp_dec8(s, 0x39u) != 0u) {
        return;
    }
    uint8_t target = mmx_dp_r8(s, 0x36u);
    uint8_t offset = (target < mmx_dp_r8(s, 0x35u)) ? dp_dec8(s, 0x35u) : dp_inc8(s, 0x35u);
    mmx_dp_w8(s, 0x39u, (target == 0u || offset == target) ? 0x03u : 0x01u);
    if (offset == target) {
        mmx_dp_w8(s, 0x36u, 0x00u);
    }
}

void enemy_road_attacker_car_carry_player(MmxState *s) {
    uint8_t carried = mmx_dp_r8(s, 0x2Cu);
    mmx_dp_w8(s, 0x3Au, carried);
    if (carried != 0u && (mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) & 0x04u) == 0u) {
        mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + mmx_dp_r16(s, OBJ_X_POS) - mmx_dp_r16(s, OBJ_PREV_X)));
        mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + mmx_dp_r16(s, OBJ_Y_POS) - mmx_dp_r16(s, OBJ_PREV_Y)));
    }
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (!s->c) {
        return;
    }
    uint16_t push_x = mmx_wram_r16(s, WRAM_SCRATCH);
    uint16_t push_y = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
    if (mmx_wram_r16(s, WRAM_SCRATCH + 4u) <= mmx_wram_r16(s, WRAM_SCRATCH + 6u)) {
        bool left = (push_x & 0x8000u) != 0u;
        push_x = (uint16_t)(left ? push_x + 1u : push_x - 1u);
        mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + push_x));
        enemy_road_attacker_car_add_contact(s, left ? 0x01u : 0x02u);
        return;
    }
    if ((push_y & 0x8000u) != 0u) {
        mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + push_y + 2u));
        if (mmx_dp_r8(s, 0x3Au) == 0u) {
            mmx_dp_w8(s, 0x37u, 0x02u);
        }
        mmx_dp_w8(s, 0x2Cu, 0x01u);
        enemy_road_attacker_car_add_contact(s, 0x04u);
        return;
    }
    if (((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) | mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS)) & 0x04u) == 0u) {
        enemy_road_attacker_car_add_contact(s, 0x08u);
    }
}
