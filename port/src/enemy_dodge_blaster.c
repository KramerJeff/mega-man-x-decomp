#include "mmx_enemy.h"

void enemy_dodge_blaster(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x33u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u:
        enemy_dodge_blaster_state_init(s);
        if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
            return;
        }
        break;
    case 0x02u: enemy_dodge_blaster_state_wait_player(s); break;
    case 0x04u: enemy_dodge_blaster_state_active(s); break;
    case 0x06u: enemy_dodge_blaster_sub_chase_and_fire(s); break;
    default: break;
    }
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

void enemy_dodge_blaster_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC93Bu);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0080u);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    uint8_t side = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x40u);
    dp_set_bits(s, OBJ_ATTR, side);
    mmx_dp_w16(s, OBJ_X_SPEED, (side != 0u) ? 0xF800u : 0x0800u);
    mmx_dp_w8(s, 0x34u, 0x08u);
    for (;;) {
        object_apply_speed_x(s);
        object_collide_terrain(s);
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
            break;
        }
        if (dp_dec8(s, 0x34u) == 0u) {
            object_delete(s);
            return;
        }
    }
    mmx_dp_w8(s, OBJ_HP, 0x03u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    enemy_anim_start(s, 0x00u);
}

void enemy_dodge_blaster_state_wait_player(MmxState *s) {
    uint8_t px = mmx_wram_r8(s, WRAM_PLAYER_X_POS);
    uint8_t x = mmx_dp_r8(s, OBJ_X_POS);
    if (px < x || (uint8_t)(px - x) < 0x80u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
}

void enemy_dodge_blaster_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_dodge_blaster_sub_guard(s); break;
    case 0x02u: enemy_dodge_blaster_sub_patrol(s); break;
    default: break;
    }
}

static uint16_t enemy_dodge_blaster_player_height_gap(const MmxState *s) {
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    return (y >= py) ? (uint16_t)(y - py) : (uint16_t)(py - y);
}

void enemy_dodge_blaster_sub_guard(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_SHOT_FIRED_TYPE) != 0u) {
        uint8_t below = (mmx_dp_r16(s, OBJ_Y_POS) >= mmx_wram_r16(s, WRAM_PLAYER_Y_POS)) ? 0x00u : 0x01u;
        mmx_dp_w8(s, 0x36u, below);
        if (enemy_dodge_blaster_player_height_gap(s) < 0x0020u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
            enemy_anim_start(s, (uint8_t)(below + 0x02u));
            mmx_dp_w8(s, 0x35u, 0x10u);
            mmx_dp_w16(s, OBJ_Y_SPEED, (below != 0u) ? 0x0200u : 0xFE00u);
            return;
        }
    }
    enemy_dodge_blaster_climb_toward_player(s);
    if (enemy_dodge_blaster_player_height_gap(s) < 0x0004u) {
        enemy_set_state(s, 0x06u);
        enemy_anim_start(s, 0x01u);
        mmx_dp_w8(s, 0x35u, 0x30u);
    }
}

void enemy_dodge_blaster_sub_patrol(MmxState *s) {
    enemy_dodge_blaster_probe_ahead(s);
    if (get_a8(s) < 0x34u) {
        dp_flip_bits(s, 0x36u, 0x01u);
        dp_negate16(s, OBJ_Y_SPEED);
    }
    object_apply_speed_y(s);
    object_collide_terrain(s);
    object_anim_advance(s);
    if (dp_dec8(s, 0x35u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        enemy_anim_start(s, 0x00u);
    }
}

void enemy_dodge_blaster_sub_chase_and_fire(MmxState *s) {
    enemy_dodge_blaster_climb_toward_player(s);
    object_anim_advance(s);
    if (dp_dec8(s, 0x35u) != 0u) {
        return;
    }
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x02u);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w8(s, slot + 0x16u, 0x03u);
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + (enemy_faces_right(s) ? 0x000Cu : 0xFFF4u)));
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    enemy_anim_start(s, 0x00u);
}

void enemy_dodge_blaster_climb_toward_player(MmxState *s) {
    mmx_dp_w16(s, OBJ_Y_SPEED, (mmx_wram_r16(s, WRAM_PLAYER_Y_POS) >= mmx_dp_r16(s, OBJ_Y_POS)) ? 0xFF80u : 0x0080u);
    enemy_dodge_blaster_probe_ahead(s);
    if (get_a8(s) >= 0x34u) {
        object_apply_speed_y(s);
        object_collide_terrain(s);
    }
}

void enemy_dodge_blaster_probe_ahead(MmxState *s) {
    enemy_probe(s, enemy_faces_right(s) ? 0xF0u : 0x10u, dp_minus16(s, OBJ_Y_SPEED) ? 0x10u : 0xF0u);
}
