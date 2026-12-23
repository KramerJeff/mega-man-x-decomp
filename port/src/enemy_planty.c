#include "mmx_enemy.h"

void enemy_planty(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_planty_state_init(s); break;
    case 0x02u: enemy_planty_state_active(s); break;
    case 0x04u: enemy_planty_state_delete(s); break;
    default: break;
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, 0x33u)));
}

void enemy_planty_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x33u, enemy_player_side(s));
    object_update_visibility(s);
    enemy_anim_start(s, 0x00u);
}

void enemy_planty_state_active(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_planty_sub_hide(s); break;
    case 0x02u: enemy_planty_sub_idle(s); break;
    case 0x04u: enemy_planty_sub_emerge(s); break;
    case 0x06u: enemy_planty_sub_anim_4(s); break;
    default: break;
    }
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 4u));
    if (enemy_shots_hit(s)) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        if (enemy_out_of_hp(s)) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            enemy_drop(s, 0x00u);
            object_spawn_effect_here(s);
            mmx_wram_w16(s, WRAM_SCRATCH, 0x0000u);
            enemy_planty_spawn_fragments(s);
            return;
        }
    }
    enemy_contact_damage(s);
}

void enemy_planty_sub_hide(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        mmx_dp_w16(s, OBJ_HITBOX, 0x0000u);
        dp_inc8(s, 0x30u);
        enemy_anim_start(s, 0x00u);
        return;
    }
    enemy_planty_test_player_near(s);
    if (get_a8(s) != 0u) {
        mmx_dp_w8(s, 0x30u, 0x00u);
        enemy_set_sub(s, 0x02u);
    }
}

void enemy_planty_sub_idle(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        enemy_anim_start(s, 0x00u);
        return;
    }
    if (enemy_anim_ended(s)) {
        enemy_set_sub(s, 0x04u);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x02u) != 0u) {
        mmx_dp_w16(s, OBJ_HITBOX, 0xC5E3u);
        enemy_sound(s, 0x2Fu);
        mmx_wram_w16(s, WRAM_SCRATCH, 0x0008u);
        enemy_planty_spawn_fragments(s);
    }
    object_anim_advance(s);
}

void enemy_planty_sub_emerge(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        enemy_anim_start(s, 0x01u);
        return;
    }
    mmx_dp_w8(s, 0x33u, enemy_player_side(s));
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u) != 0u) {
        enemy_planty_spawn_shot_05(s);
    }
    if (enemy_anim_ended(s)) {
        enemy_planty_test_player_near(s);
        if (get_a8(s) == 0u) {
            enemy_set_sub(s, 0x06u);
        }
    }
    object_anim_advance(s);
}

void enemy_planty_sub_anim_4(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        enemy_anim_start(s, 0x04u);
        return;
    }
    if (enemy_anim_ended(s)) {
        enemy_set_sub(s, 0x00u);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x02u) != 0u) {
        mmx_wram_w16(s, WRAM_SCRATCH, 0x0000u);
        enemy_planty_spawn_fragments(s);
    }
    object_anim_advance(s);
}

void enemy_planty_state_delete(MmxState *s) {
    object_delete(s);
}

void enemy_planty_spawn_shot_05(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x05u);
    mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
    mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0006u));
    mmx_wram_w16(s, slot + 0x3Au, s->dp);
}

void enemy_planty_spawn_fragments(MmxState *s) {
    for (int i = 8; i >= 0; i -= 4) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = s->x;
        uint16_t off = (uint16_t)i;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x01u);
        mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + enemy_data_r16(s, (uint16_t)(0xC5EFu + off))));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + enemy_data_r16(s, (uint16_t)(0xC5F1u + off)) - mmx_wram_r16(s, WRAM_SCRATCH)));
        mmx_wram_w16(s, slot + 0x1Au, enemy_data_r16(s, (uint16_t)(0xC5FBu + off)));
        mmx_wram_w16(s, slot + 0x1Cu, enemy_data_r16(s, (uint16_t)(0xC5FDu + off)));
    }
}

void enemy_planty_test_player_near(MmxState *s) {
    set_a8(s, enemy_player_in_box(s, 0xC5E7u) ? 0x01u : 0x00u);
}
