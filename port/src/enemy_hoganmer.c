#include "mmx_enemy.h"

static void enemy_hoganmer_spawn_shield_item(MmxState *s) {
    mmx_dp_w16(s, 0x34u, 0x0000u);
    item_table_find_free(s);
    if (!s->z) {
        mmx_dp_w8(s, 0x37u, get_a8(s));
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x03u);
    mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
    mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_wram_w16(s, slot + 0x29u, s->dp);
    mmx_dp_w16(s, 0x34u, slot);
}

void enemy_hoganmer(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_hoganmer_state_init(s); break;
    case 0x02u: enemy_hoganmer_state_active(s); break;
    case 0x04u: enemy_hoganmer_state_die(s); break;
    default: break;
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, 0x33u)));
}

void enemy_hoganmer_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x08u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, 0x38u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC423u);
    mmx_dp_w8(s, 0x33u, enemy_player_side(s));
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    enemy_anim_start(s, 0x00u);
    enemy_hoganmer_spawn_shield_item(s);
}

void enemy_hoganmer_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_hoganmer_sub_idle(s); break;
    case 0x02u: enemy_hoganmer_sub_fall_dispatch(s); break;
    case 0x04u: enemy_hoganmer_sub_fire_dispatch(s); break;
    case 0x06u: enemy_hoganmer_sub_jump_dispatch(s); break;
    case 0x08u: enemy_hoganmer_sub_land_wait(s); break;
    default: break;
    }
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR));
    if (enemy_shots_hit(s)) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        if (enemy_out_of_hp(s)) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_PARAM, 0x04u);
        }
    }
    object_update_visibility(s);
    enemy_contact_damage(s);
}

void enemy_hoganmer_sub_idle(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        mmx_dp_w8(s, 0x36u, 0x3Cu);
        enemy_anim_start(s, 0x00u);
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        uint16_t item = mmx_dp_r16(s, 0x34u);
        if (item != 0u) {
            mmx_wram_w16(s, item, 0x0000u);
            mmx_wram_w16(s, item + 2u, 0x0000u);
        }
        object_delete(s);
        return;
    }
    if (mmx_dp_r8(s, 0x37u) != 0u) {
        enemy_set_sub(s, 0x08u);
        return;
    }
    if (dp_dec8(s, 0x38u) == 0u) {
        mmx_dp_w8(s, 0x38u, 0x01u);
        if (enemy_player_in_box(s, 0xC41Bu)) {
            enemy_hoganmer_set_sub_state_4(s);
        }
    }
    if (dp_dec8(s, 0x36u) == 0u) {
        mmx_dp_w8(s, 0x36u, 0x3Cu);
        mmx_dp_w8(s, 0x33u, enemy_player_side(s));
    }
}

void enemy_hoganmer_sub_fall_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_hoganmer_fall_init(s); break;
    case 0x02u: enemy_hoganmer_fall_step(s); break;
    default: break;
    }
    object_collide_terrain(s);
}

void enemy_hoganmer_fall_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    enemy_anim_start(s, 0x06u);
}

void enemy_hoganmer_fall_step(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        enemy_set_sub(s, 0x00u);
        return;
    }
    object_apply_accel_down_left(s);
}

void enemy_hoganmer_sub_fire_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_hoganmer_fire_init(s); break;
    case 0x02u: enemy_hoganmer_fire_spawn(s); break;
    case 0x04u: enemy_hoganmer_fire_wait_recoil(s); break;
    case 0x06u: enemy_hoganmer_fire_finish(s); break;
    default: break;
    }
}

void enemy_hoganmer_fire_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    object_angle_to_player(s);
    mmx_dp_w8(s, 0x39u, get_a8(s));
    enemy_anim_start(s, 0x02u);
}

void enemy_hoganmer_fire_spawn(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u) != 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
        mmx_dp_w8(s, 0x36u, 0x00u);
        enemy_hoganmer_spawn_chain_ball(s);
        if (!s->z) {
            dp_inc8(s, 0x36u);
        }
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xC41Fu);
    enemy_contact_damage(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC423u);
    object_anim_advance(s);
}

void enemy_hoganmer_fire_wait_recoil(MmxState *s) {
    if (mmx_dp_r8(s, 0x36u) == 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STEP, 0x06u);
    enemy_anim_start(s, 0x04u);
}

void enemy_hoganmer_fire_finish(MmxState *s) {
    uint8_t flags = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((flags & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x38u, 0x3Cu);
        enemy_set_sub(s, 0x00u);
        return;
    }
    if ((flags & 0x01u) != 0u) {
        mmx_dp_w16(s, OBJ_HITBOX, 0xC417u);
        enemy_contact_damage(s);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC423u);
    }
    object_anim_advance(s);
}

void enemy_hoganmer_sub_jump_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_hoganmer_jump_init(s); break;
    case 0x02u: enemy_hoganmer_jump_rise(s); break;
    default: break;
    }
    object_collide_terrain(s);
}

void enemy_hoganmer_jump_init(MmxState *s) {
    uint8_t side = enemy_player_side(s);
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w8(s, 0x33u, side);
    mmx_dp_w16(s, OBJ_X_SPEED, (side != 0u) ? 0x0150u : 0xFEB0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0507u);
    enemy_anim_start(s, 0x06u);
}

void enemy_hoganmer_jump_rise(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x08u) != 0u) {
        enemy_set_sub(s, 0x02u);
        return;
    }
    object_apply_accel_down_left(s);
    if (((uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - 0x0080u) & 0x8000u) != 0u) {
        enemy_set_sub(s, 0x02u);
    }
}

void enemy_hoganmer_sub_land_wait(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        mmx_dp_w8(s, 0x36u, 0x08u);
        enemy_anim_start(s, 0x00u);
        return;
    }
    if (dp_dec8(s, 0x36u) == 0u) {
        enemy_hoganmer_set_sub_state_6(s);
        if (enemy_player_in_box(s, 0xC41Bu)) {
            enemy_hoganmer_set_sub_state_4(s);
        }
    }
}

void enemy_hoganmer_state_die(MmxState *s) {
    enemy_drop(s, 0x00u);
    object_spawn_effect_here(s);
    object_delete_keep_record(s);
}

void enemy_hoganmer_set_sub_state_4(MmxState *s) {
    enemy_set_sub(s, 0x04u);
}

void enemy_hoganmer_set_sub_state_6(MmxState *s) {
    enemy_set_sub(s, 0x06u);
}

void enemy_hoganmer_spawn_chain_ball(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        s->x8 = true;
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x01u);
    mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
    mmx_wram_w8(s, slot + 0x35u, mmx_dp_r8(s, 0x39u));
    mmx_wram_w8(s, slot + 0x28u, 0x00u);
    uint16_t dx = ((mmx_dp_r8(s, 0x33u) & 0x40u) != 0u) ? 0x0014u : 0xFFECu;
    mmx_wram_w16(s, slot + 0x05u, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_wram_w16(s, slot + 0x33u, s->dp);
    s->z = true;
    s->x8 = true;
}
