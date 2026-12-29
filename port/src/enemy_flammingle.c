#include "mmx_enemy.h"

void enemy_flammingle(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_flammingle_state_init(s); break;
    case 0x02u: enemy_flammingle_state_active(s); break;
    case 0x04u: enemy_flammingle_state_die(s); break;
    default: break;
    }
}

void enemy_flammingle_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x08u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 2u));
    mmx_dp_w8(s, 0x33u, 0x00u);
    object_update_visibility(s);
    enemy_anim_start(s, 0x01u);
}

void enemy_flammingle_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_flammingle_sub_wait_init(s); break;
    case 0x02u: enemy_flammingle_sub_anim_2(s); break;
    case 0x04u: enemy_flammingle_sub_anim_3(s); break;
    case 0x06u: enemy_flammingle_sub_dispatch(s); break;
    default: break;
    }
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 2u) & 0x3Fu) | mmx_dp_r8(s, 0x33u)));
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(0xC559u + (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x3Fu) * 2u));
    enemy_contact_damage(s);
    mmx_dp_w8(s, 0x30u, 0x00u);
    if (enemy_shots_hit(s)) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        mmx_dp_w8(s, 0x30u, 0x0Eu);
        if (enemy_out_of_hp(s)) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
        }
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xC555u);
    if (enemy_shots_hit(s)) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        if (enemy_out_of_hp(s)) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
        }
    }
    enemy_contact_damage(s);
}

void enemy_flammingle_sub_wait_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        mmx_dp_w8(s, 0x34u, 0x78u);
        enemy_anim_start(s, 0x01u);
        return;
    }
    if (mmx_dp_r8(s, 0x34u) != 0u) {
        if (mmx_dp_r8(s, 0x35u) != 0u) {
            mmx_dp_w8(s, 0x35u, 0x00u);
            enemy_set_sub(s, 0x06u);
            return;
        }
        dp_dec8(s, 0x34u);
    } else if (enemy_player_in_box(s, 0xC551u)) {
        enemy_set_sub(s, 0x02u);
    }
    object_anim_advance(s);
}

void enemy_flammingle_sub_anim_2(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        enemy_anim_start(s, 0x02u);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) != 0u) {
        enemy_flammingle_spawn_flammingle_shot(s);
    }
    if (enemy_anim_ended(s)) {
        enemy_set_sub(s, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_flammingle_sub_anim_3(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        enemy_anim_start(s, 0x03u);
        return;
    }
    if (enemy_anim_ended(s)) {
        dp_flip_bits(s, 0x33u, 0x40u);
        enemy_set_sub(s, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_flammingle_sub_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_flammingle_sub_start_anim(s); break;
    case 0x02u: enemy_flammingle_sub_anim_2_end(s); break;
    case 0x04u: enemy_flammingle_sub_wait_anim(s); break;
    default: break;
    }
}

void enemy_flammingle_sub_start_anim(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    enemy_anim_start(s, 0x02u);
}

void enemy_flammingle_sub_anim_2_end(MmxState *s) {
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
        enemy_anim_start(s, 0x02u);
    }
    object_anim_advance(s);
}

void enemy_flammingle_sub_wait_anim(MmxState *s) {
    if (enemy_anim_ended(s)) {
        enemy_set_sub(s, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_flammingle_state_die(MmxState *s) {
    enemy_drop(s, 0x00u);
    object_spawn_effect_here(s);
    prng_next(s);
    uint16_t first = (uint16_t)((s->a & 0x03u) * 2u);
    prng_next(s);
    uint16_t second = (uint16_t)((s->a & 0x03u) * 2u);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(ox + enemy_data_r16(s, (uint16_t)(0xC57Du + first))));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(oy - enemy_data_r16(s, (uint16_t)(0xC585u + second))));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0508u);
    effect_explosion_spawn_at(s);
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(ox + enemy_data_r16(s, (uint16_t)(0xC57Du + second))));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(oy + enemy_data_r16(s, (uint16_t)(0xC585u + first))));
    effect_explosion_spawn_at(s);
    object_delete(s);
    mmx_dp_w8(s, 0x30u, 0x00u);
}

void enemy_flammingle_spawn_flammingle_shot(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x03u);
    mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
    mmx_wram_w8(s, slot + 0x11u, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF0u) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 2u)));
    mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + (enemy_faces_right(s) ? 0x0010u : 0xFFF0u)));
    mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0010u));
    mmx_wram_w16(s, slot + 0x3Au, s->dp);
}
