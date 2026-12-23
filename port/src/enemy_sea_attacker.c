#include "mmx_enemy.h"

static uint16_t enemy_sea_attacker_table(const MmxState *s, uint16_t normal, uint16_t alternate) {
    uint16_t table = (mmx_dp_r8(s, OBJ_PARAM) != 0u) ? alternate : normal;
    return enemy_data_r16(s, (uint16_t)(table + mmx_dp_r8(s, 0x33u)));
}

static void enemy_sea_attacker_take_hits(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_HP) == 0u) {
        return;
    }
    if (enemy_shots_hit(s)) {
        if (enemy_out_of_hp(s)) {
            enemy_set_state(s, 0x06u);
            return;
        }
        mmx_dp_w8(s, OBJ_STEP, mmx_dp_r8(s, OBJ_STATE));
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    } else {
        dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x34u));
    }
    enemy_contact_damage(s);
}

void enemy_sea_attacker(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_sea_attacker_state_init(s); break;
    case 0x02u: enemy_sea_attacker_state_emerge(s); break;
    case 0x04u: enemy_sea_attacker_state_active(s); break;
    case 0x06u: enemy_sea_attacker_state_die(s); break;
    default: break;
    }
    enemy_sea_attacker_take_hits(s);
    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
    }
}

void enemy_sea_attacker_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_HP, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x37u, 0x3Cu);
    enemy_sea_attacker_jump_toward_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCB24u);
    mmx_dp_w16(s, 0x3Cu, mmx_dp_r16(s, OBJ_X_POS));
    enemy_anim_start(s, 0x00u);
}

void enemy_sea_attacker_state_emerge(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_sea_attacker_emerge_setup(s); break;
    case 0x02u: enemy_sea_attacker_emerge_rise(s); break;
    default: break;
    }
}

void enemy_sea_attacker_emerge_setup(MmxState *s) {
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w16(s, 0x38u, (uint16_t)(enemy_sea_attacker_table(s, 0xCB10u, 0xCB16u) + mmx_dp_r16(s, OBJ_Y_POS)));
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
}

void enemy_sea_attacker_emerge_rise(MmxState *s) {
    object_apply_speed_y(s);
    if (mmx_dp_r16(s, OBJ_Y_POS) == mmx_dp_r16(s, 0x38u)) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        enemy_set_sub(s, 0x00u);
        mmx_dp_w16(s, 0x3Au, 0x003Cu);
    }
    object_anim_advance(s);
}

void enemy_sea_attacker_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_sea_attacker_sub_wait(s); break;
    case 0x02u: enemy_sea_attacker_sub_swim(s); break;
    case 0x04u: enemy_sea_attacker_sub_turn(s); break;
    default: break;
    }
}

void enemy_sea_attacker_sub_wait(MmxState *s) {
    if (dp_dec8(s, 0x3Au) == 0x28u) {
        enemy_anim_start(s, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        dp_set_bits(s, OBJ_ATTR, 0x30u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xCB29u);
    }
}

void enemy_sea_attacker_sub_swim(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0080u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, 0x3Cu));
    object_test_near_point_long(s);
    if (!s->z) {
        enemy_sea_attacker_start_drop(s);
    }
    object_apply_speed_x(s);
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void enemy_sea_attacker_sub_turn(MmxState *s) {
    if (dp_dec8(s, 0x3Au) == 0u) {
        enemy_sea_attacker_jump_toward_player(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        enemy_anim_start(s, 0x03u);
        return;
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x80u) {
        enemy_anim_start(s, 0x02u);
    }
    object_anim_advance(s);
}

void enemy_sea_attacker_state_die(MmxState *s) {
    object_spawn_effect_here(s);
    object_delete_keep_record(s);
    enemy_drop(s, 0x01u);
}

void enemy_sea_attacker_jump_toward_player(MmxState *s) {
    if (enemy_player_side(s) != 0u) {
        dp_set_bits(s, OBJ_ATTR, 0x40u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0400u);
    } else {
        mmx_dp_w16(s, OBJ_ATTR, mmx_dp_r16(s, OBJ_ATTR) & 0x00BFu);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC00u);
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, enemy_sea_attacker_table(s, 0xCB1Au, 0xCB20u));
}

void enemy_sea_attacker_start_drop(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA00u);
    s->a = 0x0002u;
    object_anim_start(s);
}
