#include "mmx_enemy.h"

#define WRAM_BOMB_IN_USE 0x1F3Fu
#define WATER_LINE 0x01A0u

static bool enemy_cruiziler_mine_begin(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) != 0u) {
        return false;
    }
    mmx_dp_w8(s, OBJ_STEP, 0x01u);
    return true;
}

static void enemy_cruiziler_mine_sink(MmxState *s) {
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF00u);
}

static void enemy_cruiziler_mine_count_life(MmxState *s) {
    if (dp_dec8(s, 0x34u) == 0u) {
        enemy_set_sub(s, 0x08u);
    }
}

static void enemy_cruiziler_mine_drift(MmxState *s, uint8_t next) {
    if (dp_dec8(s, 0x33u) == 0u) {
        enemy_set_sub(s, next);
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void enemy_cruiziler_mine(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_cruiziler_mine_state_init(s); break;
    case 0x02u: enemy_cruiziler_mine_state_active(s); break;
    case 0x04u: enemy_cruiziler_mine_state_delete(s); break;
    default: break;
    }
}

void enemy_cruiziler_mine_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_HP, 0x03u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    if (mmx_dp_r8(s, OBJ_PARAM) >= 0x03u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD2F9u);
}

void enemy_cruiziler_mine_state_active(MmxState *s) {
    enemy_cruiziler_mine_check_contact(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_cruiziler_mine_sub_wait_spawn(s); break;
    case 0x02u: enemy_cruiziler_mine_sub_aim(s); break;
    case 0x04u: enemy_cruiziler_mine_sub_warn(s); break;
    case 0x06u: enemy_cruiziler_mine_sub_rise(s); break;
    case 0x08u: enemy_cruiziler_mine_sub_sink(s); break;
    default: break;
    }
    enemy_test_player_shots(s);
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_cruiziler_mine_sub_wait_spawn(MmxState *s) {
    if (enemy_cruiziler_mine_begin(s)) {
        uint16_t extra = enemy_random(s, 0x00FFu);
        mmx_wram_w16(s, WRAM_SCRATCH, extra);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(enemy_data_r16(s, (uint16_t)(0xD305u + mmx_dp_r8(s, OBJ_PARAM) * 2u)) + extra));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0700u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
        mmx_dp_w8(s, 0x33u, 0x05u);
        enemy_anim_start(s, 0x01u);
    }
    if (mmx_dp_r8(s, 0x33u) != 0u && dp_dec8(s, 0x33u) == 0u) {
        enemy_cruiziler_mine_spawn_warning(s);
        dp_set_bits(s, OBJ_ATTR, 0x30u);
    }
    if (mmx_dp_r16(s, OBJ_Y_POS) >= WATER_LINE) {
        enemy_cruiziler_mine_spawn_splash(s);
        enemy_set_sub(s, (enemy_random(s, 0x0003u) != 0u) ? 0x02u : 0x08u);
    }
    object_apply_accel_down_left(s);
    object_anim_advance(s);
}

void enemy_cruiziler_mine_sub_aim(MmxState *s) {
    if (!enemy_cruiziler_mine_begin(s)) {
        enemy_cruiziler_mine_drift(s, 0x04u);
        return;
    }
    mmx_dp_w8(s, 0x33u, enemy_data_r8(s, (uint16_t)(0xD301u + enemy_random(s, 0x0003u))));
    dp_set_bits(s, OBJ_ATTR, 0x30u);
    mmx_dp_w16(s, 0x34u, enemy_random(s, 0x01FFu));
    enemy_anim_start(s, 0x01u);
    enemy_cruiziler_mine_sink(s);
}

void enemy_cruiziler_mine_sub_warn(MmxState *s) {
    if (enemy_cruiziler_mine_begin(s)) {
        mmx_dp_w8(s, 0x33u, (uint8_t)(enemy_random(s, 0x001Fu) + 0x30u));
        enemy_anim_start(s, 0x01u);
        enemy_cruiziler_mine_sink(s);
        return;
    }
    enemy_cruiziler_mine_drift(s, 0x06u);
    enemy_cruiziler_mine_check_bottom(s);
    enemy_cruiziler_mine_count_life(s);
}

void enemy_cruiziler_mine_sub_rise(MmxState *s) {
    if (enemy_cruiziler_mine_begin(s)) {
        mmx_dp_w8(s, 0x33u, 0x1Eu);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
        enemy_anim_start(s, 0x00u);
        return;
    }
    enemy_cruiziler_mine_drift(s, 0x04u);
    enemy_cruiziler_mine_count_life(s);
}

void enemy_cruiziler_mine_sub_sink(MmxState *s) {
    if (enemy_cruiziler_mine_begin(s)) {
        mmx_dp_w8(s, 0x33u, 0x01u);
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 121u));
    if ((mmx_dp_r8(s, 0x33u) & 0x01u) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    if (dp_dec8(s, 0x33u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        object_spawn_enemy_explosion(s);
    }
}

void enemy_cruiziler_mine_state_delete(MmxState *s) {
    mmx_wram_w8(s, (uint32_t)(WRAM_BOMB_IN_USE + mmx_dp_r8(s, OBJ_PARAM)), 0x00u);
    object_delete_keep_record(s);
}

void enemy_cruiziler_mine_spawn_warning(MmxState *s) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x10u);
    mmx_wram_w8(s, slot + 0x0Bu, 0x1Au);
    mmx_wram_w8(s, slot + 0x11u, 0x30u);
    mmx_wram_w16(s, slot + 0x05u, enemy_data_r16(s, (uint16_t)(0xD30Bu + mmx_dp_r8(s, OBJ_PARAM) * 2u)));
    mmx_wram_w16(s, slot + 0x08u, 0x0178u);
}

void enemy_cruiziler_mine_spawn_splash(MmxState *s) {
    if (enemy_left_area(s)) {
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x0Cu);
    mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
    enemy_sound(s, 0x2Eu);
    mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, slot + 0x08u, WATER_LINE);
}

void enemy_cruiziler_mine_check_contact(MmxState *s) {
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    if (sub == 0x00u || sub == 0x08u) {
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD2FDu);
    mmx_dp_w8(s, 0x26u, 0x00u);
    enemy_contact_damage(s);
    if (get_a8(s) != 0u) {
        enemy_set_sub(s, 0x08u);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD2F9u);
    mmx_dp_w8(s, 0x26u, 0x03u);
}

void enemy_cruiziler_mine_check_bottom(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_Y_POS) >= 0x02B0u) {
        enemy_set_sub(s, 0x08u);
    }
}
