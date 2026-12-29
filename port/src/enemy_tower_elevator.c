#include "mmx_enemy.h"

void enemy_tower_elevator(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        enemy_init_common(s);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        enemy_anim_start(s, 0x00u);
        mmx_dp_w8(s, 0x30u, 0x01u);
        mmx_dp_w16(s, OBJ_X_POS, 0x0580u);
        mmx_dp_w16(s, OBJ_Y_POS, 0x1180u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xD19Eu);
        return;
    }
    if (enemy_left_area(s)) {
        return;
    }
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    enemy_tower_elevator_check_crush_player(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_tower_elevator_sub_wait_hit(s); break;
    case 0x02u: enemy_tower_elevator_sub_rise_dispatch(s); break;
    case 0x04u: enemy_tower_elevator_sub_stop(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, 0x2Cu) != 0u) {
        object_carry_player(s);
    }
    object_update_visibility_wide(s);
}

void enemy_tower_elevator_sub_wait_hit(MmxState *s) {
    if (mmx_dp_r8(s, 0x2Cu) == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    set_a8(s, 0x00u);
    tile_patch_apply(s);
    enemy_sound(s, 0x5Eu);
    mmx_dp_w8(s, 0x33u, 0x3Cu);
    mmx_dp_w8(s, 0x35u, 0x40u);
    mmx_dp_w8(s, 0x34u, 0x40u);
    mmx_wram_w16(s, 0x1E70u, 0x0080u);
    mmx_wram_w16(s, 0x1E72u, 0x00A0u);
    mmx_wram_w16(s, 0x1E5Eu, 0x0500u);
    mmx_wram_w16(s, 0x1E60u, 0x0500u);
    mmx_wram_w16(s, 0x1E68u, 0x0A00u);
}

void enemy_tower_elevator_sub_rise_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_tower_elevator_rise_delay(s); break;
    case 0x02u: enemy_tower_elevator_rise_start_shake(s); break;
    case 0x04u: enemy_tower_elevator_rise_move(s); break;
    default: break;
    }
}

void enemy_tower_elevator_rise_delay(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x02u);
    }
}

void enemy_tower_elevator_rise_start_shake(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x04u);
    set_a8(s, 0x10u);
    camera_shake_y_start(s);
    enemy_tower_elevator_rise_move(s);
}

void enemy_tower_elevator_rise_move(MmxState *s) {
    if (dp_dec8(s, 0x34u) == 0u) {
        mmx_dp_w8(s, 0x34u, mmx_dp_r8(s, 0x35u));
        enemy_sound(s, 0x5Fu);
    }
    enemy_tower_elevator_pick_y_speed(s);
    if (mmx_dp_r16(s, OBJ_Y_SPEED) == 0u) {
        enemy_set_sub(s, 0x04u);
    }
    object_apply_speed_y(s);
}

void enemy_tower_elevator_sub_stop(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STEP, 0x01u);
    set_a8(s, 0x10u);
    s->x = 0x01u;
    s->y = 0x04u;
    camera_shake_y_start_at(s);
    enemy_sound(s, 0x5Du);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0ACFu);
    mmx_wram_w16(s, 0x1E70u, 0x0060u);
    mmx_wram_w16(s, 0x1E72u, 0x0080u);
    mmx_wram_w16(s, 0x1E60u, 0x0600u);
    mmx_wram_w16(s, 0x1E6Eu, 0x0A00u);
}

void enemy_tower_elevator_pick_y_speed(MmxState *s) {
    static const uint16_t heights[] = { 0x1040u, 0x0F80u, 0x0C80u, 0x0ACFu };
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    uint16_t zone = 0u;
    while (zone < 4u && y < heights[zone]) {
        zone++;
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, enemy_data_r16(s, (uint16_t)(0xD1A2u + zone * 2u)));
    mmx_dp_w8(s, 0x35u, 0x10u);
}

void enemy_tower_elevator_check_crush_player(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    uint16_t player_x = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t player_y = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    if (player_x < 0x0520u || player_x >= 0x05DFu || (uint16_t)(y + 0x002Du) < player_y) {
        return;
    }
    uint16_t top = (uint16_t)(y + 0xFFEDu);
    uint16_t feet = (uint16_t)(player_y + 0x000Du);
    mmx_wram_w16(s, WRAM_SCRATCH, top);
    if (feet < top) {
        return;
    }
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(player_y - (feet - top)));
    mmx_wram_w16(s, WRAM_PLAYER_CONTACT_FLAGS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x0004u));
    mmx_dp_w16(s, 0x2Cu, 0x0004u);
}
