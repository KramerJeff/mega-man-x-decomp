#include "mmx_enemy.h"

static void enemy_metall_c15_open(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    enemy_anim_start(s, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x03u);
}

static uint8_t enemy_metall_c15_clamp_angle(uint8_t angle, uint8_t low, uint8_t high) {
    if (angle > high) {
        return high;
    }
    return (angle < low) ? low : angle;
}

void enemy_metall_c15(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x33u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_metall_c15_state_init(s); break;
    case 0x02u: enemy_metall_c15_state_hide(s); break;
    case 0x04u: enemy_metall_c15_state_chase_dispatch(s); break;
    case 0x06u: enemy_metall_c15_state_fire_dispatch(s); break;
    default: break;
    }
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(0xCF23u + (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu)));
    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    if ((get_a8(s) & 0x80u) != 0u) {
        object_spawn_effect_here(s);
        enemy_drop(s, 0x01u);
        object_delete(s);
        return;
    }
    if (get_a8(s) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_metall_c15_state_init(MmxState *s) {
    enemy_init_common(s);
    enemy_remember_palette(s, 0x33u);
    mmx_dp_w8(s, OBJ_HP, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, 0x34u, 0x78u);
}

void enemy_metall_c15_state_hide(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        enemy_anim_start(s, 0x00u);
        mmx_dp_w8(s, 0x28u, 0x00u);
    }
    object_face_player(s);
    enemy_metall_c15_test_player_ahead(s);
    if (s->z) {
        enemy_set_state(s, 0x04u);
        return;
    }
    if (dp_dec8(s, 0x34u) == 0u) {
        mmx_dp_w8(s, 0x34u, 0x01u);
        if (enemy_player_within(s, 0x0050u, 0x0020u)) {
            enemy_set_state(s, 0x06u);
        }
    }
}

void enemy_metall_c15_state_chase_dispatch(MmxState *s) {
    object_face_player(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_metall_c15_chase_open_init(s); break;
    case 0x02u: enemy_metall_c15_chase_open_wait(s); break;
    case 0x04u: enemy_metall_c15_chase_move(s); break;
    case 0x06u: enemy_metall_c15_chase_close(s); break;
    default: break;
    }
}

void enemy_metall_c15_chase_open_init(MmxState *s) {
    enemy_metall_c15_open(s);
    enemy_metall_c15_chase_open_wait(s);
}

void enemy_metall_c15_chase_open_wait(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        enemy_anim_start(s, 0x02u);
    }
}

void enemy_metall_c15_chase_move(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_faces_right(s) ? 0x01C0u : 0xFE40u);
    enemy_metall_c15_test_player_ahead(s);
    if (!s->z) {
        enemy_anim_start(s, 0x03u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
    object_collide_terrain(s);
}

void enemy_metall_c15_chase_close(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        enemy_set_state(s, 0x02u);
    }
}

void enemy_metall_c15_state_fire_dispatch(MmxState *s) {
    object_face_player(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_metall_c15_fire_open_init(s); break;
    case 0x02u: enemy_metall_c15_fire_spawn_shot(s); break;
    case 0x04u: enemy_metall_c15_fire_close(s); break;
    default: break;
    }
}

void enemy_metall_c15_fire_open_init(MmxState *s) {
    enemy_metall_c15_open(s);
    enemy_metall_c15_fire_spawn_shot(s);
}

void enemy_metall_c15_fire_spawn_shot(MmxState *s) {
    object_anim_advance(s);
    if (!enemy_anim_ended(s)) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    enemy_anim_start(s, 0x03u);
    object_angle_to_player(s);
    bool right = enemy_faces_right(s);
    uint8_t angle = right ? enemy_metall_c15_clamp_angle(get_a8(s), 0x06u, 0x0Au) : enemy_metall_c15_clamp_angle(get_a8(s), 0x16u, 0x1Au);
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x10u);
    mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
    mmx_wram_w8(s, slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
    mmx_wram_w8(s, slot + 0x0Bu, angle);
    mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
    mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + (right ? 0x0003u : 0xFFFDu)));
    mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0001u));
}

void enemy_metall_c15_fire_close(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        enemy_set_state(s, 0x02u);
        mmx_dp_w8(s, 0x34u, 0x78u);
    }
}

void enemy_metall_c15_test_player_ahead(MmxState *s) {
    s->z = false;
    if (enemy_abs_diff(mmx_dp_r16(s, OBJ_Y_POS), mmx_wram_r16(s, WRAM_PLAYER_Y_POS)) >= 0x0030u) {
        return;
    }
    if (enemy_probe(s, enemy_faces_right(s) ? 0x0Bu : 0xF5u, 0x00u) >= 0x34u) {
        s->z = false;
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x0Bu);
    object_probe_tile_long(s);
    uint8_t floor = get_a8(s);
    if (floor == 0x00u || (floor >= 0x0Du && floor < 0x34u && floor != 0x13u)) {
        s->z = false;
        return;
    }
    s->z = ((mmx_dp_r8(s, OBJ_ATTR) ^ mmx_wram_r8(s, 0x0BB9u)) & 0x40u) == 0u;
}
