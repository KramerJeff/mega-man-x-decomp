#include "mmx_enemy.h"

void enemy_exploding_structure(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        uint16_t entry = (uint16_t)(mmx_dp_r8(s, OBJ_PARAM) * 4u);
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_HP, 0x20u);
        mmx_dp_w8(s, 0x28u, 0x03u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(0xD234u + entry));
        mmx_dp_w16(s, OBJ_X_POS, enemy_data_r16(s, (uint16_t)(0xD26Au + entry)));
        mmx_dp_w16(s, OBJ_Y_POS, enemy_data_r16(s, (uint16_t)(0xD26Cu + entry)));
        return;
    }
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x01u);
    enemy_test_player_shots(s);
    if ((get_a8(s) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x00u);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_exploding_structure_sub_nop(s); break;
    case 0x02u: enemy_exploding_structure_sub_init(s); break;
    case 0x04u: enemy_exploding_structure_sub_explode_step(s); break;
    default: break;
    }
}

void enemy_exploding_structure_sub_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, 0x10u, 0x06u);
    mmx_dp_w8(s, 0x33u, 0x00u);
}

void enemy_exploding_structure_sub_explode_step(MmxState *s) {
    if (dp_dec8(s, 0x10u) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x10u, 0x06u);
    set_a8(s, 0x06u);
    s->x = 0x05u;
    s->y = 0x02u;
    camera_shake_x_start_at(s);
    uint8_t wall = mmx_dp_r8(s, OBJ_PARAM);
    uint8_t column = mmx_dp_r8(s, 0x33u);
    uint16_t entry = (uint16_t)(wall * 4u);
    mmx_wram_w16(s, 0x002Cu, (uint16_t)(enemy_data_r16(s, (uint16_t)(0xD24Cu + entry)) + column * 16u));
    mmx_wram_w16(s, 0x002Eu, enemy_data_r16(s, (uint16_t)(0xD24Eu + entry)));
    enemy_exploding_structure_spawn_sparks(s);
    set_a8(s, (wall == 0x05u) ? 0x09u : (uint8_t)((column & 0x01u) + 0x07u));
    tile_patch_apply_at(s);
    if (dp_inc8(s, 0x33u) == enemy_data_r8(s, (uint16_t)(0xD264u + wall))) {
        object_delete_keep_record(s);
    }
}

void enemy_exploding_structure_sub_nop(MmxState *s) {
    (void)s;
}

void enemy_exploding_structure_spawn_sparks(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0508u);
    for (uint32_t i = 0; i < 2u; i++) {
        uint16_t x = (uint16_t)(enemy_random(s, 0x000Fu) + mmx_wram_r16(s, 0x002Cu));
        mmx_wram_w16(s, WRAM_SCRATCH, x);
        mmx_dp_w16(s, OBJ_X_POS, x);
        uint16_t y = (uint16_t)(enemy_random(s, 0x003Fu) + mmx_wram_r16(s, 0x002Eu));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, y);
        mmx_dp_w16(s, OBJ_Y_POS, y);
        enemy_sound(s, 0x23u);
        effect_explosion_spawn_at(s);
    }
}
