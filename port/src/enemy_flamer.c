#include "mmx_enemy.h"

static uint32_t enemy_flamer_parent(const MmxState *s) {
    return mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
}

static bool enemy_flamer_carried(const MmxState *s) {
    return (mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u;
}

static void enemy_flamer_remove(MmxState *s) {
    if (enemy_flamer_carried(s)) {
        object_delete_keep_record(s);
    } else {
        object_delete(s);
    }
}

static bool enemy_flamer_parent_is_body(const MmxState *s) {
    uint32_t parent = enemy_flamer_parent(s);
    return mmx_wram_r8(s, parent + OBJ_ACTIVE) != 0u && mmx_wram_r8(s, parent + OBJ_STATE) != 0u &&
        (mmx_wram_r8(s, parent + OBJ_PARAM) & 0x7Fu) == 0u;
}

static void enemy_flamer_body_frame(MmxState *s) {
    if (enemy_flamer_carried(s)) {
        uint32_t carrier = enemy_flamer_parent(s);
        mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, carrier + 0x05u));
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, carrier + 0x08u) - 0x0013u));
    }
    mmx_dp_w16(s, 0x39u, mmx_dp_r16(s, 0x37u));
    mmx_dp_w16(s, 0x37u, mmx_dp_r16(s, 0x35u));
    mmx_dp_w16(s, 0x35u, mmx_dp_r16(s, 0x33u));
    mmx_dp_w16(s, 0x33u, mmx_dp_r16(s, OBJ_Y_POS));
    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    if ((get_a8(s) & 0x80u) != 0u) {
        if (!enemy_flamer_carried(s)) {
            enemy_drop(s, 0x00u);
        }
        object_spawn_effect_here(s);
        enemy_flamer_remove(s);
        return;
    }
    if (get_a8(s) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    object_test_out_of_range(s);
    if (s->c) {
        enemy_flamer_remove(s);
        return;
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

static void enemy_flamer_chain_frame(MmxState *s, bool expired) {
    if (expired || !enemy_flamer_parent_is_body(s) || mmx_wram_r8(s, enemy_flamer_parent(s) + OBJ_TYPE) != 0x38u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        enemy_anim_start(s, 0x03u);
    }
    enemy_contact_damage(s);
    object_anim_advance(s);
    object_update_visibility(s);
}

void enemy_flamer(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x3Eu));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_flamer_state_init(s); break;
    case 0x02u: enemy_flamer_state_idle(s); break;
    case 0x04u: enemy_flamer_state_cooldown(s); break;
    case 0x06u: enemy_flamer_state_chain_spawn(s); break;
    case 0x08u: enemy_flamer_state_chain_follow(s); break;
    case 0x0Au: enemy_flamer_state_fade(s); break;
    default: break;
    }
}

void enemy_flamer_state_init(MmxState *s) {
    enemy_init_common(s);
    enemy_remember_palette(s, 0x3Eu);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu) == 0u) {
        uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
        mmx_dp_w8(s, 0x3Bu, 0x03u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xD14Eu);
        for (uint8_t off = 0x33u; off <= 0x39u; off = (uint8_t)(off + 2u)) {
            mmx_dp_w16(s, off, y);
        }
        mmx_dp_w8(s, 0x26u, 0x03u);
        mmx_dp_w8(s, OBJ_HP, 0x06u);
        enemy_anim_start(s, 0x00u);
        return;
    }
    if (!enemy_flamer_parent_is_body(s)) {
        object_delete_keep_record(s);
        return;
    }
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x30u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x3Bu, 0x10u);
    enemy_anim_start(s, 0x02u);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    dp_set_bits(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, enemy_flamer_parent(s) + OBJ_ATTR) & 0x40u));
    if (mmx_dp_r8(s, OBJ_PARAM) == 0x01u) {
        mmx_dp_w8(s, 0x3Bu, 0x01u);
        mmx_dp_w8(s, 0x3Cu, 0x0Fu);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD152u);
}

void enemy_flamer_state_idle(MmxState *s) {
    object_face_player(s);
    if (mmx_dp_r8(s, 0x3Bu) != 0u) {
        dp_dec8(s, 0x3Bu);
    } else if (enemy_player_within(s, 0x0060u, 0x0020u)) {
        enemy_table_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            wram_inc8(s, slot);
            mmx_wram_w8(s, slot + 0x0Au, 0x38u);
            mmx_wram_w8(s, slot + 0x0Bu, 0x01u);
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, 0x3Bu, 0x50u);
            mmx_wram_w16(s, slot + 0x0Cu, s->dp);
            enemy_anim_start(s, 0x01u);
        }
    }
    enemy_flamer_body_frame(s);
}

void enemy_flamer_state_cooldown(MmxState *s) {
    if (dp_dec8(s, 0x3Bu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        enemy_anim_start(s, 0x00u);
        mmx_dp_w8(s, 0x3Bu, 0x3Cu);
    }
    enemy_flamer_body_frame(s);
}

void enemy_flamer_state_chain_spawn(MmxState *s) {
    uint8_t link = mmx_dp_r8(s, OBJ_PARAM);
    dp_inc8(s, 0x3Cu);
    enemy_flamer_follow_parent(s);
    if (dp_dec8(s, 0x3Bu) == 0u) {
        if (link != 0x04u) {
            enemy_table_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                wram_inc8(s, slot);
                mmx_wram_w8(s, slot + 0x0Au, 0x38u);
                mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)(link + 1u));
                mmx_wram_w16(s, slot + 0x0Cu, mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR));
                mmx_wram_w8(s, slot + 0x3Cu, mmx_dp_r8(s, 0x3Cu));
            }
        }
        mmx_dp_w8(s, 0x3Bu, (uint8_t)((uint8_t)(0x04u - link) * 16u + 0x1Eu));
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
    }
    enemy_flamer_chain_frame(s, false);
}

void enemy_flamer_state_chain_follow(MmxState *s) {
    enemy_flamer_follow_parent(s);
    enemy_flamer_chain_frame(s, dp_dec8(s, 0x3Bu) == 0u);
}

void enemy_flamer_state_fade(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_flamer_follow_parent(MmxState *s) {
    uint32_t parent = enemy_flamer_parent(s);
    uint16_t reach = mmx_dp_r8(s, 0x3Cu);
    uint16_t x = mmx_wram_r16(s, parent + 0x05u);
    uint16_t link = (uint16_t)((mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu) - 1u);
    mmx_wram_w16(s, WRAM_SCRATCH, reach);
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(enemy_faces_right(s) ? x + reach + 8u : x - reach - 8u));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, parent + 0x33u + link * 2u) - 0x0003u));
}
