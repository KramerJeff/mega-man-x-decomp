#include "mmx_enemy.h"

static void enemy_turn_cannon_platform_carry_and_touch(MmxState *s) {
    object_anim_advance(s);
    object_platform_collide_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCA49u);
    object_mark_player_contact(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCA3Fu);
}

void enemy_turn_cannon_platform(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_turn_cannon_platform_state_init(s); break;
    case 0x02u: enemy_turn_cannon_platform_state_move(s); break;
    case 0x04u: enemy_turn_cannon_platform_state_pause(s); break;
    default: break;
    }
    object_test_out_of_range(s);
    if (s->c) {
        enemy_turn_cannon_platform_clear_child(s);
        object_delete(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_turn_cannon_platform_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x30u, 0x01u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x2Fu, 0x04u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0180u);
    } else {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFE80u);
        mmx_dp_w16(s, 0x37u, mmx_dp_r16(s, OBJ_X_POS));
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCA3Fu);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    enemy_turn_cannon_platform_spawn_enemy_turn_cannon(s);
}

void enemy_turn_cannon_platform_state_move(MmxState *s) {
    if (mmx_dp_r8(s, 0x35u) == 0u) {
        mmx_dp_w8(s, 0x36u, 0x00u);
    }
    if (mmx_dp_r8(s, 0x36u) == 0u) {
        object_apply_speed_x(s);
        object_collide_terrain(s);
    }
    enemy_turn_cannon_platform_carry_and_touch(s);

    uint16_t child = mmx_dp_r16(s, 0x33u);
    uint8_t link = mmx_dp_r8(s, 0x35u);
    if ((link & 0x80u) != 0u) {
        mmx_wram_w16(s, child, 0x0000u);
        mmx_wram_w16(s, child + 0x0Eu, 0x0000u);
        mmx_wram_w16(s, child + 0x02u, 0x0000u);
        mmx_dp_w8(s, 0x35u, 0x00u);
    } else if (link != 0u) {
        mmx_wram_w16(s, child + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    }

    bool moving_left = dp_minus16(s, OBJ_X_SPEED);
    bool turn = false;
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        uint16_t travel = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_dp_r16(s, 0x37u));
        if (moving_left) {
            travel = (uint16_t)(0u - travel);
        }
        if ((travel & 0x8000u) != 0u) {
            return;
        }
        turn = travel >= 0x0030u;
    }
    if (!turn && (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & (moving_left ? 0x02u : 0x01u)) == 0u) {
        return;
    }
    if (mmx_dp_r8(s, 0x35u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x39u, 0x40u);
    } else {
        uint8_t attr = mmx_wram_r8(s, child + 0x11u);
        mmx_wram_w8(s, child + 0x11u, (uint8_t)(moving_left ? (attr & 0xBFu) : (attr | 0x40u)));
    }
    mmx_dp_w16(s, OBJ_X_SPEED, moving_left ? 0x0180u : 0xFE80u);
}

void enemy_turn_cannon_platform_state_pause(MmxState *s) {
    if (dp_dec8(s, 0x39u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
    }
    enemy_turn_cannon_platform_carry_and_touch(s);
}

void enemy_turn_cannon_platform_spawn_enemy_turn_cannon(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) == 0u) {
        return;
    }
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    dp_inc8(s, 0x35u);
    mmx_dp_w16(s, 0x33u, slot);
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x17u);
    mmx_wram_w8(s, slot + 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 135u));
    mmx_wram_w8(s, slot + 0x16u, 0x8Du);
    mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
    mmx_wram_w8(s, slot + 0x0Bu, 0x80u);
    mmx_wram_w8(s, slot + 0x01u, 0x02u);
    mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0011u));
    mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, slot + 0x33u, s->dp);
}

void enemy_turn_cannon_platform_clear_child(MmxState *s) {
    if (mmx_dp_r8(s, 0x35u) == 0u) {
        return;
    }
    uint16_t child = mmx_dp_r16(s, 0x33u);
    mmx_wram_w16(s, child, 0x0000u);
    mmx_wram_w16(s, child + 0x0Eu, 0x0000u);
    mmx_wram_w16(s, child + 0x02u, 0x0000u);
}
