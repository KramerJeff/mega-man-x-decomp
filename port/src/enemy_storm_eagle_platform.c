#include "mmx_enemy.h"

#define WRAM_PLAYER_LAYER_FLAGS 0x0BB9u
#define WRAM_PLAYER_CARRIED 0x0C0Cu
#define LIFT_SCRIPT 0xD2A8u
#define COLLAPSE_COLUMNS 0xD2BCu

static void enemy_storm_eagle_platform_set_player_priority(MmxState *s) {
    uint16_t x = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint8_t flags = (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_LAYER_FLAGS) & 0xCFu);
    mmx_wram_w8(s, WRAM_SCRATCH, flags);
    mmx_wram_w8(s, WRAM_PLAYER_LAYER_FLAGS, (uint8_t)(flags | ((x >= 0x1500u && x < 0x1920u) ? 0x30u : 0x20u)));
}

static bool enemy_storm_eagle_platform_spawn_falling(MmxState *s, uint8_t type, uint16_t order, uint16_t spread_y, uint16_t dy, uint16_t spread_x) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return false;
    }
    uint16_t slot = enemy_spawn(s, type);
    mmx_wram_w8(s, slot + 0x11u, 0x30u);
    if (type == 0x2Bu) {
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)((enemy_random(s, 0x0007u) + 0x3Cu) | 0x80u));
    }
    mmx_wram_w16(s, WRAM_SCRATCH, spread_y);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, dy);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, spread_x);
    s->x = slot;
    s->y = order;
    enemy_storm_eagle_platform_place_child_random(s);
    s->x = slot;
    return true;
}

void enemy_storm_eagle_platform(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_storm_eagle_platform_state_init(s); break;
    case 0x02u: enemy_storm_eagle_platform_state_active(s); break;
    case 0x04u: enemy_storm_eagle_platform_state_delete(s); break;
    default: break;
    }
}

void enemy_storm_eagle_platform_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    dp_set_bits(s, OBJ_ATTR, 0x40u);
    enemy_anim_start(s, 0x02u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
    mmx_dp_w16(s, OBJ_X_POS, 0x1840u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0160u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD29Cu);
}

void enemy_storm_eagle_platform_state_active(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    object_solid_push_player(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_storm_eagle_platform_sub_wait_player(s); break;
    case 0x02u: enemy_storm_eagle_platform_sub_move_dispatch(s); break;
    case 0x04u: enemy_storm_eagle_platform_sub_collapse_dispatch(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, 0x2Cu) != 0u) {
        object_carry_player(s);
    }
    if (mmx_dp_r16(s, OBJ_Y_POS) >= 0x0120u) {
        object_update_visibility_wide(s);
    }
}

void enemy_storm_eagle_platform_sub_wait_player(MmxState *s) {
    if (mmx_dp_r8(s, 0x2Cu) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_wram_w8(s, WRAM_PLAYER_CARRIED, 0x02u);
        mmx_wram_w8(s, WRAM_CHECKPOINT, 0x02u);
        player_set_sub_state_46(s);
        enemy_storm_eagle_platform_clear_other_enemies(s);
        enemy_shot_table_clear(s);
        player_shots_cancel(s);
        wram_inc8(s, 0x1F41u);
        mmx_dp_w16(s, 0x33u, mmx_dp_r16(s, OBJ_Y_POS));
    }
    enemy_storm_eagle_platform_set_player_priority(s);
}

void enemy_storm_eagle_platform_sub_move_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_storm_eagle_platform_move_shake_init(s); break;
    case 0x02u: enemy_storm_eagle_platform_move_open_anim(s); break;
    case 0x04u: enemy_storm_eagle_platform_move_script_step(s); break;
    default: break;
    }
}

void enemy_storm_eagle_platform_move_shake_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_wram_w8(s, WRAM_PLAYER_LAYER_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_LAYER_FLAGS) & 0xEFu));
    set_a8(s, 0x10u);
    camera_shake_y_start(s);
    enemy_storm_eagle_platform_move_open_anim(s);
}

void enemy_storm_eagle_platform_move_open_anim(MmxState *s) {
    object_anim_advance(s);
    if (!enemy_anim_ended(s)) {
        uint8_t rise = enemy_data_r8(s, (uint16_t)(0xD2A4u + mmx_dp_r8(s, OBJ_ANIM_FLAGS)));
        mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(s, 0x33u) - rise));
        return;
    }
    mmx_dp_w8(s, OBJ_STEP, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD2A0u);
    mmx_wram_w16(s, 0x1E5Eu, 0x1760u);
    mmx_wram_w16(s, 0x1E60u, 0x1760u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    enemy_storm_eagle_platform_load_script_step(s);
}

void enemy_storm_eagle_platform_move_script_step(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0u) {
        enemy_storm_eagle_platform_load_script_step(s);
        if (s->n) {
            mmx_wram_w8(s, WRAM_PLAYER_FACING, 0x40u);
            enemy_set_sub(s, 0x04u);
            return;
        }
    }
    object_apply_speed(s);
}

void enemy_storm_eagle_platform_sub_collapse_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_storm_eagle_platform_collapse_init(s); break;
    case 0x02u: enemy_storm_eagle_platform_collapse_wait(s); break;
    case 0x04u: enemy_storm_eagle_platform_collapse_patch_step(s); break;
    case 0x06u: enemy_storm_eagle_platform_collapse_load_gfx(s); break;
    case 0x08u: enemy_storm_eagle_platform_collapse_spawn_boss(s); break;
    default: break;
    }
}

void enemy_storm_eagle_platform_collapse_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    enemy_start_shake_x(s, 0x78u, 0x05u, 0x02u);
    mmx_wram_w16(s, 0x1E68u, 0x002Fu);
    mmx_wram_w16(s, 0x1E6Eu, 0x002Fu);
    mmx_dp_w8(s, 0x33u, 0x3Cu);
}

void enemy_storm_eagle_platform_collapse_wait(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0u) {
        mmx_dp_w8(s, 0x33u, 0x01u);
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x0Au);
    }
}

void enemy_storm_eagle_platform_collapse_patch_step(MmxState *s) {
    if (dp_dec8(s, 0x33u) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x33u, 0x06u);
    enemy_sound(s, 0x21u);
    enemy_storm_eagle_platform_spawn_debris_pair(s);
    enemy_storm_eagle_platform_spawn_smoke_burst(s);
    set_a8(s, mmx_dp_r8(s, 0x34u));
    tile_patch_apply(s);
    if (dp_inc8(s, 0x34u) == 0x15u) {
        mmx_wram_w8(s, WRAM_PLAYER_LAYER_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_LAYER_FLAGS) | 0x10u));
        mmx_wram_w8(s, WRAM_PLAYER_CARRIED, 0x00u);
        mmx_dp_w8(s, OBJ_STEP, 0x06u);
        mmx_dp_w8(s, 0x33u, 0x3Cu);
    }
}

void enemy_storm_eagle_platform_collapse_load_gfx(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x08u);
        mmx_wram_w8(s, WRAM_STAGE_GFX_VARIANT, 0x07u);
        stage_gfx_load_task_start_long(s);
    }
}

void enemy_storm_eagle_platform_collapse_spawn_boss(MmxState *s) {
    if (mmx_wram_r8(s, 0x0040u) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    enemy_table_find_free(s);
    if (s->z) {
        enemy_spawn(s, 0x52u);
    }
}

void enemy_storm_eagle_platform_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void enemy_storm_eagle_platform_load_script_step(MmxState *s) {
    uint8_t pos = mmx_dp_r8(s, 0x35u);
    uint16_t time = enemy_data_r16(s, (uint16_t)(LIFT_SCRIPT + pos));
    s->n = (time & 0x8000u) != 0u;
    if (s->n) {
        return;
    }
    if (time == 0x0001u) {
        time = (uint16_t)(0x1840u - mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    }
    mmx_dp_w16(s, 0x33u, time);
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_data_r16(s, (uint16_t)(LIFT_SCRIPT + 2u + pos)));
    mmx_dp_w16(s, OBJ_Y_SPEED, enemy_data_r16(s, (uint16_t)(LIFT_SCRIPT + 4u + pos)));
    mmx_dp_w8(s, 0x35u, (uint8_t)(pos + 0x06u));
}

void enemy_storm_eagle_platform_spawn_smoke_burst(MmxState *s) {
    mmx_wram_w8(s, WRAM_GFX_SET_ATTR + 10u, 0x04u);
    for (uint16_t i = 4u; i-- > 0u;) {
        if (!enemy_storm_eagle_platform_spawn_falling(s, 0x10u, i, 0x007Fu, 0x0000u, 0x000Fu)) {
            return;
        }
        mmx_wram_w8(s, s->x + 0x0Bu, 0x1Cu);
    }
}

void enemy_storm_eagle_platform_spawn_debris_pair(MmxState *s) {
    for (uint16_t i = 2u; i-- > 0u;) {
        if (!enemy_storm_eagle_platform_spawn_falling(s, 0x2Bu, i, 0x007Fu, 0x0000u, 0x000Fu)) {
            return;
        }
    }
    for (uint16_t i = 2u; i-- > 0u;) {
        if (!enemy_storm_eagle_platform_spawn_falling(s, 0x10u, i, 0x0000u, 0x0040u, 0x0000u)) {
            return;
        }
        mmx_wram_w8(s, s->x + 0x0Bu, 0x20u);
    }
}

void enemy_storm_eagle_platform_place_child_random(MmxState *s) {
    uint16_t slot = s->x;
    uint16_t side = (uint16_t)((s->y & 0x0001u) << 1);
    uint16_t y = (uint16_t)(enemy_random(s, mmx_wram_r16(s, WRAM_SCRATCH)) + 0x0070u + mmx_wram_r16(s, WRAM_SCRATCH + 2u));
    mmx_wram_w16(s, slot + 0x08u, y);
    uint16_t dx = enemy_random(s, mmx_wram_r16(s, WRAM_SCRATCH + 4u));
    mmx_wram_w16(s, WRAM_SCRATCH, dx);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, side);
    uint16_t entry = (uint16_t)((mmx_dp_r8(s, 0x34u) - 0x000Au) * 4u + side);
    mmx_wram_w16(s, slot + 0x05u, (uint16_t)(enemy_data_r16(s, (uint16_t)(COLLAPSE_COLUMNS + entry)) + dx));
}

void enemy_storm_eagle_platform_clear_other_enemies(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, s->dp);
    for (uint32_t slot = 0x0E68u; slot < 0x1228u; slot += 0x40u) {
        if (slot != s->dp) {
            mmx_wram_w16(s, slot + OBJ_ACTIVE, 0x0000u);
            mmx_wram_w16(s, slot + OBJ_SUB_STATE, 0x0000u);
            mmx_wram_w16(s, slot + OBJ_HP, 0x0000u);
            mmx_wram_w16(s, slot + OBJ_SCREEN_FLAGS, 0x0000u);
        }
    }
}
