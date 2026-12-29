#include "mmx_routines.h"

void item_hoganmer_shield_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, 0x00u);
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    mmx_dp_w8(s, OBJ_WALL_TILE, 0x00u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x08u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD8AFu);
    mmx_dp_w8(s, OBJ_ANIM, 0x02u);
    s->a = 0xD801u;
    object_anim_start(s);
}

void item_hoganmer_shield_sub_sync_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t parent = mmx_dp_r16(s, 0x29u);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)));
    uint8_t anim = (mmx_dp_r8(s, OBJ_WALL_TILE) != 0u) ? 0x07u : 0x01u;
    s->a = (uint16_t)((s->a & 0xFF00u) | anim);
    object_anim_start(s);
}

void item_hoganmer_shield_state_idle(MmxState *s) {
    (void)s;
}

void item_hoganmer_shield_sub_hit_test_a(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: item_hoganmer_shield_sub_sync_init(s); break;
        case 0x02u: item_hoganmer_shield_state_idle(s); break;
        default: break;
    }
    mmx_dp_w8(s, OBJ_VERTICAL_TILE, mmx_dp_r8(s, 0x30u));
    mmx_dp_w8(s, 0x30u, 0x00u);
    enemy_test_player_shots(s);
    if (!s->z) {
        mmx_dp_w8(s, 0x30u, mmx_dp_r8(s, OBJ_VERTICAL_TILE));
        mmx_dp_w8(s, 0x2Cu, 0x0Eu);
        uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
        if (hp == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            set_a8(s, 0x03u);
            enemy_drop_item(s);
            return;
        }
        if ((int8_t)(hp - 0x07u) < 0) {
            mmx_dp_w8(s, OBJ_WALL_TILE, hp);
            set_a8(s, 0x07u);
            object_anim_start(s);
            return;
        }
    }
    mmx_dp_w8(s, 0x30u, mmx_dp_r8(s, OBJ_VERTICAL_TILE));
    enemy_contact_damage(s);
}

void item_hoganmer_shield_sub_start_anim(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint8_t anim = (mmx_dp_r8(s, OBJ_WALL_TILE) != 0u) ? 0x07u : 0x01u;
    s->a = (uint16_t)((s->a & 0xFF00u) | anim);
    object_anim_start(s);
}

void item_hoganmer_shield_sub_sync_pos(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, 0x29u);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)));
}

void item_hoganmer_shield_sub_hit_test_b(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: item_hoganmer_shield_sub_start_anim(s); break;
        case 0x02u: item_hoganmer_shield_sub_sync_pos(s); break;
        default: break;
    }
    mmx_dp_w8(s, OBJ_VERTICAL_TILE, mmx_dp_r8(s, 0x30u));
    mmx_dp_w8(s, 0x30u, 0x00u);
    enemy_test_player_shots(s);
    if (!s->z) {
        mmx_dp_w8(s, 0x30u, mmx_dp_r8(s, OBJ_VERTICAL_TILE));
        mmx_dp_w8(s, 0x2Cu, 0x0Eu);
        uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
        if (hp == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            return;
        }
        if ((int8_t)(hp - 0x07u) < 0) {
            mmx_dp_w8(s, OBJ_WALL_TILE, hp);
            set_a8(s, 0x07u);
            object_anim_start(s);
            return;
        }
    }
    mmx_dp_w8(s, 0x30u, mmx_dp_r8(s, OBJ_VERTICAL_TILE));
    enemy_contact_damage(s);
}

void item_hoganmer_shield_sub_anim_3_or_8(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint8_t anim = (mmx_dp_r8(s, OBJ_WALL_TILE) != 0u) ? 0x08u : 0x03u;
    s->a = (uint16_t)((s->a & 0xFF00u) | anim);
    object_anim_start(s);
}

void item_hoganmer_shield_sub_anim_wait(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
    object_anim_advance(s);
}

void item_hoganmer_shield_sub_check_parent_36(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, 0x29u);
    if (mmx_wram_r8(s, (uint32_t)(parent + 0x36u)) == 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x06u);
    set_a8(s, 0x05u);
    object_anim_start(s);
}

void item_hoganmer_shield_sub_anim_loop(MmxState *s) {
    object_anim_advance(s);
}

void item_hoganmer_shield_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: item_hoganmer_shield_sub_anim_3_or_8(s); break;
        case 0x02u: item_hoganmer_shield_sub_anim_wait(s); break;
        case 0x04u: item_hoganmer_shield_sub_check_parent_36(s); break;
        case 0x06u: item_hoganmer_shield_sub_anim_loop(s); break;
        default: break;
    }
}

void item_hoganmer_shield_state_follow(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: item_hoganmer_shield_sub_hit_test_a(s); break;
        case 0x02u: item_hoganmer_shield_sub_hit_test_b(s); break;
        case 0x04u: item_hoganmer_shield_state_active(s); break;
        case 0x06u: item_hoganmer_shield_sub_hit_test_b(s); break;
        case 0x08u: item_hoganmer_shield_sub_hit_test_a(s); break;
        default: break;
    }
    uint16_t parent = mmx_dp_r16(s, 0x29u);
    uint8_t psub = mmx_wram_r8(s, (uint32_t)(parent + OBJ_SUB_STATE));
    if (psub != mmx_dp_r8(s, OBJ_TERRAIN_FLAGS)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, psub);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, psub);
    if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, mmx_wram_r8(s, (uint32_t)(parent + OBJ_STATE)));
    }
    object_update_visibility(s);
}

void item_hoganmer_shield_state_break(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, 0x29u);
    wram_inc8(s, (uint32_t)(parent + 0x37u));
    mmx_wram_w8(s, (uint32_t)(parent + 0x34u), 0x00u);
    mmx_wram_w8(s, (uint32_t)(parent + 0x35u), 0x00u);
    for (int16_t y = 2; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x04u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), (uint8_t)y);
        uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF0u) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), attr);
        mmx_wram_w8(s, (uint32_t)(slot + 0x18u), mmx_dp_r8(s, 0x18u));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
    }
    object_delete_keep_record(s);
}

void item_hoganmer_shield(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: item_hoganmer_shield_state_init(s); break;
        case 0x02u: item_hoganmer_shield_state_follow(s); break;
        case 0x04u: item_hoganmer_shield_state_break(s); break;
        default: break;
    }
    uint16_t parent = mmx_dp_r16(s, 0x29u);
    uint8_t attr = (uint8_t)(mmx_wram_r8(s, (uint32_t)(parent + OBJ_ATTR)) | mmx_dp_r8(s, 0x2Cu));
    mmx_dp_w8(s, OBJ_ATTR, attr);
}

void item_write_level_blocks_2x3(MmxState *s) {
    uint16_t lv = (uint16_t)(mmx_wram_r8(s, WRAM_LEVEL_ID) & 0xFFu);
    uint16_t ptr = (uint16_t)(0xD8CBu + lv * 6u);
    uint16_t x0 = mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t y0 = mmx_dp_r16(s, OBJ_Y_POS);
    const int16_t dy[3] = { -16, 0, 16 };
    for (int i = 0; i < 3; i++) {
        mmx_dp_w16(s, 0x27u, ptr);
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, s->db, ptr));
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, x0);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(y0 + (uint16_t)dy[i]));
        block_map_write_long(s);
        bg1_draw_block_long(s);
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, (uint16_t)(x0 + 0x0010u));
        block_map_write_long(s);
        bg1_draw_block_long(s);
        ptr = (uint16_t)(ptr + 2u);
    }
}

void item_write_blocks_2x3(MmxState *s) {
    uint16_t param = (uint16_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu);
    uint16_t ptr = (uint16_t)(0xD913u + param * 12u);
    uint16_t x0 = mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t y0 = mmx_dp_r16(s, OBJ_Y_POS);
    const int16_t dy[3] = { -16, 0, 16 };
    for (int col = 0; col < 2; col++) {
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, (uint16_t)(x0 + (uint16_t)(col * 16)));
        for (int row = 0; row < 3; row++) {
            mmx_dp_w16(s, 0x27u, ptr);
            mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, s->db, ptr));
            mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(y0 + (uint16_t)dy[row]));
            block_map_write_long(s);
            bg1_draw_block_long(s);
            ptr = (uint16_t)(ptr + 2u);
        }
    }
}

void item_boss_door_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 25u));
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 25u) | 0x20u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w16(s, OBJ_HITBOX, 0xD8C7u);
    mmx_dp_w8(s, OBJ_ANIM, 0x1Bu);
    s->a = 0xD800u;
    object_anim_start(s);
}

void item_boss_door_state_wait_player(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_PLAYER_INVULNERABLE) != 0u && mmx_wram_r8(s, WRAM_PLAYER_HIT_RECOVERY_TIMER) == 0u) {
        return;
    }
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (!s->c) {
        return;
    }
    player_freeze(s);
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_wram_r16(s, WRAM_PLAYER_X_SPEED));
    s->y = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_WEAPON) + 0x0100u);
    palette_load_set(s);
    mmx_wram_w8(s, 0x0BB6u, (uint8_t)(mmx_wram_r8(s, 0x0BB6u) | 0x01u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0x01u);
    enemy_table_clear(s);
    enemy_shot_table_clear(s);
    item_table_clear(s);
    player_shots_cancel(s);
    mmx_dp_w8(s, OBJ_ACTIVE, 0xFFu);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    item_write_blocks_2x3(s);
    object_update_visibility(s);
}

void item_boss_door_state_open(MmxState *s) {
    object_anim_advance(s);
    uint8_t frame = mmx_dp_r8(s, OBJ_FRAME);
    if (frame & 0x80u) {
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(frame & 0x7Fu));
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) != 0u) {
            set_a8(s, 0x40u);
            apu_queue_sound_long(s);
        }
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_update_visibility(s);
        return;
    }
    player_unfreeze(s);
    player_set_sub_state_1c(s);
    item_write_blocks_2x3(s);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    mmx_wram_w16(s, WRAM_PLAYER_X_SPEED, 0x0074u);
    uint16_t cam = (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) + 0x0008u);
    mmx_wram_w16(s, 0x1E60u, cam);
    mmx_wram_w16(s, 0x1E5Eu, cam);
}

void item_boss_door_state_walk_through(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0BA8u;
    object_apply_speed_x(s);
    s->dp = saved_dp;
    uint16_t cam_x = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    if (cam_x != mmx_wram_r16(s, 0x1E60u)) {
        return;
    }
    s->a = (uint16_t)((cam_x & 0xFF00u) | 0x01u);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) + 0x0010u));
    player_restore_sub_state_1c(s);
    player_set_sub_state_1e(s);
    uint8_t snd = (mmx_dp_r8(s, OBJ_PARAM) & 0x80u) ? 0x41u : 0x40u;
    s->a = (uint16_t)((s->a & 0xFF00u) | snd);
    apu_queue_sound_long(s);
}

void item_boss_door_state_close(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_update_visibility(s);
        return;
    }
    item_write_level_blocks_2x3(s);
    player_clear_sub_state(s);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0x00u);
    mmx_wram_w16(s, WRAM_PLAYER_X_SPEED, mmx_dp_r16(s, OBJ_Y_SPEED));
    dp_add16(s, OBJ_X_POS, 0x0400u);
}

void item_boss_door(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: item_boss_door_state_init(s); break;
        case 0x02u: item_boss_door_state_wait_player(s); break;
        case 0x04u: item_boss_door_state_open(s); break;
        case 0x06u: item_boss_door_state_walk_through(s); break;
        case 0x08u: item_boss_door_state_close(s); break;
        default: break;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void item_scripted_door_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_ANIM, 0x1Bu);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 25u));
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 25u) | 0x20u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x40u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_dp_r16(s, OBJ_X_POS));
}

void item_scripted_door_wait_flag_1f3f(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Fu) == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    item_write_blocks_2x3(s);
}

void item_scripted_door_state_anim_sound(MmxState *s) {
    object_anim_advance(s);
    uint8_t frame = mmx_dp_r8(s, OBJ_FRAME);
    if (frame & 0x80u) {
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(frame & 0x7Fu));
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) != 0u) {
            set_a8(s, 0x40u);
            apu_queue_sound_long(s);
        }
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
    }
}

void item_scripted_door_state_wait_timer(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) - 1u);
    mmx_dp_w8(s, OBJ_SUB_STATE, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        set_a8(s, 0x40u);
        apu_queue_sound_long(s);
        return;
    }
    set_a8(s, 0x01u);
    object_anim_start(s);
}

static bool item_scripted_door_state_finish_anim_impl(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        return false;
    }
    item_write_level_blocks_2x3(s);
    object_delete_keep_record(s);
    return true;
}

void item_scripted_door_state_finish_anim(MmxState *s) {
    (void)item_scripted_door_state_finish_anim_impl(s);
}

void item_scripted_door(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: item_scripted_door_state_init(s); break;
        case 0x02u: item_scripted_door_wait_flag_1f3f(s); break;
        case 0x04u: item_scripted_door_state_anim_sound(s); break;
        case 0x06u: item_scripted_door_state_wait_timer(s); break;
        case 0x08u:
            if (item_scripted_door_state_finish_anim_impl(s)) {
                return;
            }
            break;
        default: break;
    }
    object_update_visibility(s);
}

void item_storm_eagle_door_write_block_column(MmxState *s) {
    uint16_t ptr = 0xDBB6u;
    uint16_t x0 = mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t y0 = mmx_dp_r16(s, OBJ_Y_POS);
    const int16_t dy[3] = { -16, 0, 16 };
    for (int i = 0; i < 3; i++) {
        mmx_dp_w16(s, 0x27u, ptr);
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, s->db, ptr));
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, x0);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(y0 + (uint16_t)dy[i]));
        block_map_write_long(s);
        bg1_draw_block_long(s);
        ptr = (uint16_t)(ptr + 2u);
    }
}

void item_storm_eagle_door_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 25u));
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 25u) | 0x30u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w16(s, OBJ_HITBOX, 0xDBB2u);
    mmx_dp_w8(s, OBJ_ANIM, 0x1Bu);
    s->a = 0xDB00u;
    object_anim_start(s);
}

static bool item_storm_eagle_door_state_wait_player_impl(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F41u) != 0u) {
        object_delete_keep_record(s);
        return true;
    }
    if (mmx_wram_r8(s, WRAM_PLAYER_INVULNERABLE) != 0u && mmx_wram_r8(s, WRAM_PLAYER_HIT_RECOVERY_TIMER) == 0u) {
        return false;
    }
    if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) < mmx_dp_r16(s, OBJ_X_SPEED)) {
        return false;
    }
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (!s->c) {
        return false;
    }
    player_freeze(s);
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_wram_r16(s, WRAM_PLAYER_X_SPEED));
    s->y = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_WEAPON) + 0x0100u);
    palette_load_set(s);
    mmx_wram_w8(s, 0x0BB6u, (uint8_t)(mmx_wram_r8(s, 0x0BB6u) | 0x01u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x01u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0x01u);
    enemy_table_clear_except_storm_eagle_platform(s);
    enemy_shot_table_clear(s);
    item_table_clear(s);
    player_shots_cancel(s);
    mmx_dp_w8(s, OBJ_ACTIVE, 0xFFu);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    item_write_blocks_2x3(s);
    object_update_visibility(s);
    return false;
}

void item_storm_eagle_door_state_wait_player(MmxState *s) {
    (void)item_storm_eagle_door_state_wait_player_impl(s);
}

void item_storm_eagle_door_state_open(MmxState *s) {
    object_anim_advance(s);
    uint8_t frame = mmx_dp_r8(s, OBJ_FRAME);
    if (frame & 0x80u) {
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(frame & 0x7Fu));
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) != 0u) {
            set_a8(s, 0x40u);
            apu_queue_sound_long(s);
        }
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_update_visibility(s);
        return;
    }
    player_unfreeze(s);
    player_set_sub_state_1c(s);
    item_write_blocks_2x3(s);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    mmx_wram_w16(s, WRAM_PLAYER_X_SPEED, 0xFF8Cu);
}

void item_storm_eagle_door_state_walk_through(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0BA8u;
    object_apply_speed_x(s);
    s->dp = saved_dp;
    uint16_t diff = (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) - mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    if ((diff & 0x8000u) != 0u || diff < 0x0010u) {
        return;
    }
    s->a = (uint16_t)((diff & 0xFF00u) | 0x01u);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    player_restore_sub_state_1c(s);
    player_set_sub_state_1e(s);
    set_a8(s, 0x40u);
    apu_queue_sound_long(s);
}

static bool item_storm_eagle_door_state_close_impl(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_update_visibility(s);
        return false;
    }
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0010u));
    item_storm_eagle_door_write_block_column(s);
    player_clear_sub_state(s);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0x00u);
    mmx_wram_w16(s, WRAM_PLAYER_X_SPEED, mmx_dp_r16(s, OBJ_Y_SPEED));
    object_delete_keep_record(s);
    return true;
}

void item_storm_eagle_door_state_close(MmxState *s) {
    (void)item_storm_eagle_door_state_close_impl(s);
}

void item_storm_eagle_door(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: item_storm_eagle_door_state_init(s); break;
        case 0x02u:
            if (item_storm_eagle_door_state_wait_player_impl(s)) {
                return;
            }
            break;
        case 0x04u: item_storm_eagle_door_state_open(s); break;
        case 0x06u: item_storm_eagle_door_state_walk_through(s); break;
        case 0x08u:
            if (item_storm_eagle_door_state_close_impl(s)) {
                return;
            }
            break;
        default: break;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}
