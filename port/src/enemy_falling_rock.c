#include "mmx_enemy.h"

#define ENEMY_FALLING_ROCK_TILE_INTACT 0x34u

static void enemy_falling_rock_set_scratch_to_pos(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
}

static bool enemy_falling_rock_hits_player(MmxState *s) {
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (!s->c) {
        return false;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) | mmx_wram_r8(s, 0x1F0Cu)) != 0u) {
        return true;
    }
    if (mmx_wram_r16(s, WRAM_PLAYER_Y_POS) >= mmx_dp_r16(s, OBJ_Y_POS) &&
        (mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x01u) != 0u) {
        return true;
    }
    mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x01u);
    player_take_damage(s);
    return true;
}

static void enemy_falling_rock_finish_frame(MmxState *s) {
    bool broken = enemy_falling_rock_hits_player(s) || enemy_shots_hit(s);
    if (!broken) {
        enemy_falling_rock_test_enemy_crag_man_overlap(s);
        broken = get_a8(s) != 0u;
    }
    if (broken) {
        enemy_falling_rock_set_scratch_to_pos(s);
        enemy_falling_rock_spawn_block_debris(s);
        object_delete_keep_record(s);
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
}

static void enemy_falling_rock_init_breaker(MmxState *s) {
    for (uint32_t slot = 0x0E68u; slot < 0x1228u; slot += 0x40u) {
        if (mmx_wram_r8(s, slot) != 0u && mmx_wram_r8(s, slot + 0x0Au) == 0x18u && mmx_wram_r8(s, slot + 0x0Bu) != 0u) {
            mmx_wram_w16(s, WRAM_SCRATCH, s->dp);
            if (slot != s->dp) {
                object_delete(s);
                return;
            }
        }
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xCAA6u);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
}

void enemy_falling_rock(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_falling_rock_state_init(s); break;
    case 0x02u: enemy_falling_rock_state_wait_drop(s); break;
    case 0x04u: enemy_falling_rock_state_bounce(s); break;
    case 0x06u: enemy_falling_rock_state_break_check(s); break;
    default: break;
    }
}

void enemy_falling_rock_state_init(MmxState *s) {
    enemy_init_common(s);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        enemy_falling_rock_init_breaker(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCA9Cu);
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    if (x >= 0x0C20u || x < 0x05E0u) {
        object_delete_keep_record(s);
        return;
    }
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if ((uint16_t)((x >= px) ? x - px : px - x) < 0x0018u) {
        prng_next(s);
        if ((s->a & 0x0Fu) < 0x0Au) {
            object_delete_keep_record(s);
            return;
        }
    }
    set_a8(s, 0x20u);
    apu_queue_sound_long(s);
    set_a8(s, 0x14u);
    camera_shake_y_start(s);
    uint8_t tile = enemy_probe(s, 0x00u, 0xF7u);
    while (tile < ENEMY_FALLING_ROCK_TILE_INTACT) {
        dp_add16(s, OBJ_Y_POS, 0xFFF0u);
        object_probe_tile_long(s);
        tile = get_a8(s);
    }
    if (tile == ENEMY_FALLING_ROCK_TILE_INTACT) {
        object_delete_keep_record(s);
        return;
    }
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    object_update_visibility(s);
}

void enemy_falling_rock_state_wait_drop(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
        mmx_dp_w8(s, 0x36u, 0x00u);
    }
    enemy_falling_rock_finish_frame(s);
}

void enemy_falling_rock_state_bounce(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        uint16_t rebound = (uint16_t)((uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)) >> 2);
        if (mmx_dp_r8(s, 0x36u) != 0u && rebound < 0x0100u) {
            mmx_wram_w16(s, WRAM_SCRATCH + 8u, 0x0227u);
            enemy_falling_rock_set_scratch_to_pos(s);
            block_map_write_long(s);
            bg1_draw_block_long(s);
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w16(s, OBJ_Y_SPEED, rebound);
        dp_inc8(s, 0x36u);
    }
    enemy_falling_rock_finish_frame(s);
}

static uint16_t enemy_falling_rock_cell_edge(uint16_t pos, uint8_t offset) {
    uint16_t signed_offset = (uint16_t)(((offset & 0x80u) != 0u) ? (offset | 0xFF00u) : offset);
    return (uint16_t)(((pos + signed_offset) & 0xFFF0u) - 8u);
}

void enemy_falling_rock_state_break_check(MmxState *s) {
    static const int8_t steps[9][2] = { { 0, 0 }, { 1, 0 }, { 1, 0 }, { 0, 1 }, { -1, 0 }, { -1, 0 }, { 0, 1 }, { 1, 0 }, { 1, 0 } };
    for (uint16_t shot = 0x1228u; shot < 0x1428u; shot = (uint16_t)(shot + 0x40u)) {
        if (mmx_wram_r8(s, shot) == 0u || mmx_wram_r8(s, shot + 0x0Eu) == 0u || mmx_wram_r8(s, shot + 0x30u) != 0u) {
            continue;
        }
        uint16_t box = mmx_wram_r16(s, shot + 0x20u);
        uint8_t dx = enemy_data_r8(s, box);
        if ((mmx_wram_r8(s, shot + 0x11u) & 0x40u) != 0u) {
            dx = (uint8_t)(0u - dx);
        }
        mmx_dp_w16(s, OBJ_X_POS, enemy_falling_rock_cell_edge(mmx_wram_r16(s, shot + 0x05u), dx));
        mmx_dp_w16(s, OBJ_Y_POS, enemy_falling_rock_cell_edge(mmx_wram_r16(s, shot + 0x08u), enemy_data_r8(s, (uint16_t)(box + 1u))));
        for (int i = 0; i < 9; i++) {
            dp_add16(s, OBJ_X_POS, (uint16_t)(steps[i][0] * 16));
            dp_add16(s, OBJ_Y_POS, (uint16_t)(steps[i][1] * 16));
            s->x = shot;
            enemy_falling_rock_test_break_block(s);
        }
    }
    uint16_t camera = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    if (camera < 0x0440u || camera >= 0x0CA0u) {
        object_delete(s);
    }
}

void enemy_falling_rock_test_break_block(MmxState *s) {
    uint16_t shot = s->x;
    mmx_dp_w16(s, 0x34u, shot);
    uint16_t x = mmx_wram_r16(s, shot + 0x05u);
    uint16_t y = mmx_wram_r16(s, shot + 0x08u);
    if (x >= 0x0C50u || x < 0x05B0u || y >= 0x02F0u || y < 0x0250u) {
        return;
    }
    object_test_hitbox_overlap(s);
    if (!s->c) {
        return;
    }
    s->x = shot;
    object_hitbox_overlap_center(s);
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    block_map_offset_at_long(s);
    s->dp = saved_dp;
    uint16_t block = mmx_wram_r16(s, WRAM_LAYER1_BLOCK_MAP + s->x);
    uint16_t collision = mmx_wram_r16(s, WRAM_STAGE_COLLISION_PTR);
    uint8_t bank = mmx_wram_r8(s, WRAM_STAGE_COLLISION_PTR + 2u);
    mmx_wram_w16(s, 0x0010u, collision);
    mmx_wram_w16(s, 0x0012u, mmx_wram_r16(s, WRAM_STAGE_COLLISION_PTR + 2u));
    s->x = shot;
    if (mmx_bus_r8(s, bank, (uint16_t)(collision + block)) != ENEMY_FALLING_ROCK_TILE_INTACT) {
        return;
    }
    mmx_wram_w8(s, shot + 0x01u, 0x06u);
    mmx_wram_w16(s, shot + 0x33u, mmx_wram_r16(s, WRAM_SCRATCH));
    mmx_wram_w16(s, shot + 0x35u, mmx_wram_r16(s, WRAM_SCRATCH + 2u));
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, 0x0226u);
    block_map_write_long(s);
    bg1_draw_block_long(s);
    enemy_falling_rock_spawn_block_debris(s);
    s->x = shot;
}

void enemy_falling_rock_spawn_block_debris(MmxState *s) {
    prng_next(s);
    uint8_t set = (uint8_t)((s->a & 0x03u) << 2);
    mmx_dp_w8(s, 0x33u, set);
    for (int i = 3; i >= 0; i--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = s->x;
        uint16_t piece = (uint16_t)(set + i);
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        mmx_wram_w8(s, slot + 0x0Bu, enemy_data_r8(s, (uint16_t)(0xCAEAu + piece)));
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w16(s, slot + 0x1Eu, 0x0040u);
        mmx_wram_w16(s, slot + 0x1Au, enemy_data_r16(s, (uint16_t)(0xCAAAu + piece * 2u)));
        mmx_wram_w16(s, slot + 0x1Cu, enemy_data_r16(s, (uint16_t)(0xCACAu + piece * 2u)));
        mmx_wram_w16(s, slot + 0x05u, mmx_wram_r16(s, WRAM_SCRATCH));
        mmx_wram_w16(s, slot + 0x08u, mmx_wram_r16(s, WRAM_SCRATCH + 2u));
        mmx_wram_w16(s, slot + 0x0Cu, 0x0000u);
    }
}

void enemy_falling_rock_test_enemy_crag_man_overlap(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x34u);
    enemy_table_collect_same_type(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x18u);
    bool hit = false;
    if ((s->y & 0xFFu) != 0u) {
        s->x = mmx_wram_r16(s, WRAM_SCRATCH);
        object_test_hitbox_overlap(s);
        hit = s->c;
    }
    set_a8(s, hit ? 0x01u : 0x00u);
}
