#include "mmx_enemy.h"

static uint16_t enemy_deck_cannon_muzzle_x(MmxState *s) {
    uint16_t dx = enemy_faces_right(s) ? 0x0020u : 0xFFE0u;
    mmx_wram_w16(s, WRAM_SCRATCH, dx);
    return dx;
}

static uint8_t enemy_deck_cannon_full_attr(const MmxState *s) {
    return (uint8_t)(mmx_dp_r8(s, 0x34u) | mmx_dp_r8(s, OBJ_ATTR));
}

void enemy_deck_cannon(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_deck_cannon_state_init(s); break;
    case 0x02u: enemy_deck_cannon_state_idle(s); break;
    case 0x04u: enemy_deck_cannon_state_turn(s); break;
    default: break;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x06u) != 0x06u && mmx_dp_r8(s, OBJ_STATE) != 0x04u) {
        enemy_deck_cannon_check_facing_player(s);
    }
    if (mmx_dp_r8(s, OBJ_HP) != 0u) {
        if (!enemy_shots_hit(s)) {
            dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x34u));
        } else if (enemy_out_of_hp(s)) {
            enemy_deck_cannon_spawn_effect_smoke_emitter(s);
            enemy_deck_cannon_spawn_debris(s);
            object_spawn_effect_here(s);
            object_delete_keep_record(s);
            return;
        } else {
            dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        }
        enemy_contact_damage(s);
    }
    object_update_visibility(s);
}

void enemy_deck_cannon_state_init(MmxState *s) {
    enemy_init_common(s);
    dp_set_bits(s, OBJ_ATTR, 0x10u);
    enemy_remember_palette(s, 0x34u);
    object_face_player_bank_07(s);
    mmx_dp_w8(s, OBJ_HP, 0x0Du);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD3E8u);
    mmx_dp_w8(s, 0x33u, 0x01u);
    enemy_anim_start(s, 0x01u);
}

void enemy_deck_cannon_state_idle(MmxState *s) {
    if (dp_dec8(s, 0x33u) != 0u) {
        return;
    }
    if (mmx_dp_r8(s, 0x35u) == 0u) {
        enemy_anim_start(s, 0x00u);
        mmx_dp_w8(s, 0x35u, 0x01u);
    }
    if (!enemy_anim_ended(s)) {
        dp_inc8(s, 0x33u);
        object_anim_advance(s);
        return;
    }
    enemy_deck_cannon_spawn_cannon_bullet(s);
    enemy_deck_cannon_spawn_muzzle_smoke(s);
    mmx_dp_w8(s, 0x33u, 0x5Au);
    enemy_anim_start(s, 0x01u);
    mmx_dp_w8(s, 0x35u, 0x00u);
}

void enemy_deck_cannon_state_turn(MmxState *s) {
    if (!enemy_anim_ended(s)) {
        object_anim_advance(s);
        return;
    }
    dp_flip_bits(s, OBJ_ATTR, 0x40u);
    enemy_anim_start(s, 0x01u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x33u, 0x5Au);
}

void enemy_deck_cannon_spawn_cannon_bullet(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x13u);
    enemy_copy_look(s, slot, enemy_deck_cannon_full_attr(s));
    mmx_wram_w8(s, slot + 0x0Bu, 0x02u);
    mmx_wram_w8(s, slot + 0x28u, 0x00u);
    mmx_wram_w16(s, slot + 0x1Au, enemy_faces_right(s) ? 0x0200u : 0xFE00u);
    enemy_place(s, slot, enemy_deck_cannon_muzzle_x(s), 0xFFFEu);
    mmx_wram_w16(s, slot + 0x20u, 0xD3EDu);
}

void enemy_deck_cannon_spawn_muzzle_smoke(MmxState *s) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x09u);
    mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
    enemy_place(s, slot, enemy_deck_cannon_muzzle_x(s), 0xFFFEu);
}

void enemy_deck_cannon_check_facing_player(MmxState *s) {
    if (enemy_player_ahead_x(s) == enemy_faces_right(s)) {
        if (mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) == 0u) {
            return;
        }
        enemy_deck_cannon_check_aim_angle(s);
        if (mmx_dp_r8(s, 0x36u) != 0u) {
            return;
        }
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    enemy_anim_start(s, 0x01u);
}

void enemy_deck_cannon_check_aim_angle(MmxState *s) {
    object_angle_to_player(s);
    uint8_t angle = get_a8(s);
    if (angle < 0x04u || angle >= 0x1Cu) {
        mmx_dp_w8(s, 0x36u, 0x00u);
        return;
    }
    enemy_anim_start(s, 0x01u);
    mmx_dp_w8(s, 0x36u, 0x01u);
}

void enemy_deck_cannon_spawn_effect_smoke_emitter(MmxState *s) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x38u);
    enemy_place(s, slot, 0x0000u, 0x0000u);
    mmx_wram_w8(s, slot + 0x11u, enemy_deck_cannon_full_attr(s));
    mmx_wram_w8(s, slot + 0x02u, 0x00u);
    mmx_wram_w8(s, slot + 0x0Bu, 0x02u);
    mmx_wram_w8(s, slot + 0x0Cu, 0x01u);
}

void enemy_deck_cannon_spawn_debris(MmxState *s) {
    enemy_spawn_debris(s, 6u, 0xD3F2u);
}
