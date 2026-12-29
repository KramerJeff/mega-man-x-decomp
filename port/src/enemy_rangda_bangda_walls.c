#include "mmx_enemy.h"

#define WRAM_WALL_STATUS 0x1F42u
#define MOVE_TIMER 0x33u
#define ROUNDS 0x34u
#define NEXT_PATCH 0x35u
#define PLAYER_WIDTH 0x0010u

static bool enemy_rangda_bangda_walls_on_right(const MmxState *s) {
    return mmx_dp_r8(s, OBJ_PARAM) != 0u;
}

static void enemy_rangda_bangda_walls_load_route(MmxState *s, uint16_t starts, uint16_t speeds) {
    uint16_t side = mmx_dp_r8(s, OBJ_PARAM);
    mmx_dp_w16(s, OBJ_X_POS, enemy_data_r16(s, (uint16_t)(starts + side * 4u)));
    mmx_dp_w16(s, OBJ_Y_POS, enemy_data_r16(s, (uint16_t)(starts + 2u + side * 4u)));
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_data_r16(s, (uint16_t)(speeds + side * 2u)));
}

static void enemy_rangda_bangda_walls_patrol_next(MmxState *s, uint8_t step, uint8_t time) {
    mmx_dp_w8(s, OBJ_STEP, step);
    mmx_dp_w8(s, MOVE_TIMER, time);
}

static void enemy_rangda_bangda_walls_move(MmxState *s, uint8_t next) {
    object_apply_speed_x(s);
    if (dp_dec8(s, MOVE_TIMER) == 0u) {
        enemy_rangda_bangda_walls_patrol_next(s, next, 0x3Cu);
    }
}

static void enemy_rangda_bangda_walls_patch_behind(MmxState *s) {
    uint16_t column = enemy_rangda_bangda_walls_on_right(s) ? 0x0007u : 0x0008u;
    mmx_wram_w8(s, WRAM_SCRATCH, 0x00u);
    mmx_wram_w16(s, WRAM_SCRATCH + 1u, column);
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    if ((x & 0x000Fu) == column) {
        dp_set_bits(s, OBJ_ATTR, 0x10u);
        enemy_patch_tiles_at(s, 0x00u, x, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0050u));
    }
}

void enemy_rangda_bangda_walls(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_rangda_bangda_walls_state_init(s); break;
    case 0x02u: enemy_rangda_bangda_walls_state_active(s); break;
    case 0x04u: enemy_rangda_bangda_walls_state_delete(s); break;
    default: break;
    }
}

void enemy_rangda_bangda_walls_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_ATTR, enemy_rangda_bangda_walls_on_right(s) ? 0x6Fu : 0x2Fu);
    mmx_wram_w8(s, WRAM_WALL_STATUS, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x30u, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD575u);
    mmx_dp_w8(s, OBJ_ANIM, 0x9Bu);
    enemy_anim_start(s, 0x0Eu);
}

void enemy_rangda_bangda_walls_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_rangda_bangda_walls_sub_patrol_dispatch(s); break;
    case 0x02u: enemy_rangda_bangda_walls_sub_step_a(s); break;
    case 0x04u: enemy_rangda_bangda_walls_sub_step_b(s); break;
    default: break;
    }
    enemy_rangda_bangda_walls_push_player_x(s);
    enemy_rangda_bangda_walls_check_player_contact(s);
    object_update_visibility(s);
}

void enemy_rangda_bangda_walls_sub_patrol_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_rangda_bangda_walls_patrol_init_a(s); break;
    case 0x02u: enemy_rangda_bangda_walls_patrol_move_a(s); break;
    case 0x04u: enemy_rangda_bangda_walls_patrol_init_b(s); break;
    case 0x06u: enemy_rangda_bangda_walls_patrol_move_b(s); break;
    case 0x08u: enemy_rangda_bangda_walls_sub_trigger_state(s); break;
    default: break;
    }
}

void enemy_rangda_bangda_walls_patrol_init_a(MmxState *s) {
    enemy_rangda_bangda_walls_load_route(s, 0xD57Du, 0xD585u);
    enemy_rangda_bangda_walls_patrol_next(s, 0x02u, 0x20u);
}

void enemy_rangda_bangda_walls_patrol_move_a(MmxState *s) {
    enemy_rangda_bangda_walls_move(s, 0x04u);
}

void enemy_rangda_bangda_walls_patrol_init_b(MmxState *s) {
    if (dp_dec8(s, MOVE_TIMER) == 0u) {
        enemy_rangda_bangda_walls_patrol_next(s, 0x06u, 0x20u);
        dp_negate16(s, OBJ_X_SPEED);
    }
}

void enemy_rangda_bangda_walls_patrol_move_b(MmxState *s) {
    enemy_rangda_bangda_walls_move(s, 0x08u);
}

void enemy_rangda_bangda_walls_sub_trigger_state(MmxState *s) {
    if (dp_dec8(s, MOVE_TIMER) != 0u) {
        return;
    }
    if (dp_dec8(s, ROUNDS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    } else {
        mmx_dp_w8(s, OBJ_STEP, 0x00u);
    }
}

void enemy_rangda_bangda_walls_sub_step_a(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        enemy_rangda_bangda_walls_load_route(s, 0xD57Du, 0xD585u);
        enemy_rangda_bangda_walls_patrol_next(s, 0x01u, enemy_rangda_bangda_walls_on_right(s) ? 0x3Fu : 0x41u);
        dp_clear_bits(s, OBJ_ATTR, 0x10u);
        return;
    }
    object_apply_speed_x(s);
    if (dp_dec8(s, MOVE_TIMER) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        set_a8(s, 0x03u);
        tile_patch_apply(s);
        return;
    }
    enemy_rangda_bangda_walls_patch_behind(s);
}

void enemy_rangda_bangda_walls_sub_step_b(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        enemy_rangda_bangda_walls_load_route(s, 0xD589u, 0xD591u);
        enemy_rangda_bangda_walls_patrol_next(s, 0x01u, 0x40u);
        mmx_dp_w8(s, NEXT_PATCH, 0x04u);
        dp_set_bits(s, OBJ_ATTR, 0x10u);
        return;
    }
    enemy_rangda_bangda_walls_apply_tile_patch(s);
    object_apply_speed_x(s);
    if (dp_dec8(s, MOVE_TIMER) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
}

void enemy_rangda_bangda_walls_state_delete(MmxState *s) {
    mmx_wram_w8(s, WRAM_WALL_STATUS, 0x80u);
    object_delete_keep_record(s);
}

void enemy_rangda_bangda_walls_check_player_contact(MmxState *s) {
    if (!enemy_player_in_box(s, 0xD579u)) {
        return;
    }
    uint8_t flags = (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0xC0u);
    if ((mmx_wram_r16(s, WRAM_SCRATCH) & 0x8000u) != 0u) {
        flags &= 0xBFu;
    }
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, flags);
}

void enemy_rangda_bangda_walls_push_player_x(MmxState *s) {
    bool right = enemy_rangda_bangda_walls_on_right(s);
    uint16_t player = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t edge = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + (right ? 0u - PLAYER_WIDTH : PLAYER_WIDTH));
    if (right ? edge > player : edge < player) {
        return;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u) == 0u) {
        edge = (uint16_t)(right ? edge + 1u : edge - 1u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, edge);
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, edge);
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | (right ? 0x01u : 0x02u)));
}

void enemy_rangda_bangda_walls_apply_tile_patch(MmxState *s) {
    if ((mmx_dp_r16(s, OBJ_X_POS) & 0x000Fu) != 0x0007u) {
        return;
    }
    set_a8(s, mmx_dp_r8(s, NEXT_PATCH));
    tile_patch_apply(s);
    if (mmx_dp_r8(s, NEXT_PATCH) == 0x07u) {
        dp_clear_bits(s, OBJ_ATTR, 0x10u);
    }
    dp_inc8(s, NEXT_PATCH);
}
