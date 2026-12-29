#include "mmx_enemy.h"

static bool enemy_turn_cannon_attached(const MmxState *s) {
    return (mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u;
}

static bool enemy_turn_cannon_upside_down(const MmxState *s) {
    return (mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u;
}

static void enemy_turn_cannon_start_wait(MmxState *s) {
    enemy_anim_start(s, enemy_turn_cannon_upside_down(s) ? 0x08u : 0x00u);
    enemy_set_state(s, 0x04u);
    mmx_dp_w8(s, 0x39u, 0x30u);
}

static void enemy_turn_cannon_place(MmxState *s, uint16_t slot, uint16_t table) {
    mmx_wram_w16(s, slot + 0x05u, (uint16_t)(enemy_data_r16(s, table) + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, slot + 0x08u, (uint16_t)(enemy_data_r16(s, (uint16_t)(table + 2u)) + mmx_dp_r16(s, OBJ_Y_POS)));
}

static void enemy_turn_cannon_init_shot(MmxState *s, uint8_t type) {
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
    mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x36u)));
    mmx_wram_w8(s, slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
    mmx_wram_w8(s, slot + 0x0Au, type);
    mmx_wram_w16(s, slot + 0x20u, 0xCA57u);
}

static void enemy_turn_cannon_fire_pair(MmxState *s, uint16_t base, void (*init_shot)(MmxState *)) {
    for (uint16_t offset = base; offset <= base + 4u; offset = (uint16_t)(offset + 4u)) {
        enemy_shot_table_find_free(s);
        if (!s->z) {
            return;
        }
        s->y = offset;
        init_shot(s);
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        s->y = offset;
        enemy_turn_cannon_init_effect(s);
    }
}

void enemy_turn_cannon(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_turn_cannon_state_init(s); break;
    case 0x02u: enemy_turn_cannon_state_init_attached(s); break;
    case 0x04u: enemy_turn_cannon_sub_wait(s); break;
    case 0x06u: enemy_turn_cannon_sub_fire(s); break;
    default: break;
    }
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x36u));
    enemy_test_player_shots(s);
    if ((get_a8(s) & 0x80u) != 0u) {
        object_spawn_effect_here(s);
        if (enemy_turn_cannon_attached(s)) {
            mmx_wram_w8(s, mmx_dp_r16(s, 0x33u) + 0x35u, 0xFFu);
            return;
        }
        enemy_drop(s, 0x00u);
        object_delete(s);
        return;
    }
    if (get_a8(s) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_turn_cannon_state_init(MmxState *s) {
    enemy_init_common(s);
    enemy_turn_cannon_state_init_attached(s);
}

void enemy_turn_cannon_state_init_attached(MmxState *s) {
    mmx_dp_w8(s, 0x36u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_HP, 0x05u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCA4Du);
    enemy_turn_cannon_start_wait(s);
}

void enemy_turn_cannon_sub_wait(MmxState *s) {
    if (dp_dec8(s, 0x39u) == 0u) {
        mmx_dp_w8(s, 0x39u, 0x01u);
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x02u) != 0u) {
            bool flipped = enemy_turn_cannon_upside_down(s);
            mmx_dp_w8(s, OBJ_SUB_STATE, flipped ? 0x06u : 0x04u);
            enemy_anim_start(s, flipped ? 0x09u : 0x01u);
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            return;
        }
    }
    object_anim_advance(s);
}

void enemy_turn_cannon_sub_fire(MmxState *s) {
    object_anim_advance(s);
    uint32_t parent = mmx_dp_r16(s, 0x33u);
    if (enemy_turn_cannon_attached(s)) {
        mmx_wram_w8(s, parent + 0x36u, 0x00u);
    }
    uint8_t flags = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((flags & 0x80u) != 0u) {
        enemy_turn_cannon_start_wait(s);
        return;
    }
    if (flags == 0u) {
        return;
    }
    if (enemy_turn_cannon_attached(s)) {
        wram_inc8(s, parent + 0x36u);
    }
    if (flags == 0x02u) {
        enemy_turn_cannon_fire_pair(s, 0x0000u, enemy_turn_cannon_init_cannon_bullet);
    } else if (flags == 0x01u) {
        enemy_turn_cannon_fire_pair(s, 0x0010u, enemy_turn_cannon_init_cannon_angled_bullet);
    }
}

void enemy_turn_cannon_init_cannon_bullet(MmxState *s) {
    uint16_t slot = s->x;
    enemy_turn_cannon_init_shot(s, 0x13u);
    mmx_wram_w8(s, slot + 0x0Bu, 0x05u);
    mmx_wram_w16(s, slot + 0x1Au, (s->y == 0u) ? 0xFE00u : 0x0200u);
    enemy_turn_cannon_place(s, slot, (uint16_t)(0xCA5Cu + s->y));
}

void enemy_turn_cannon_init_cannon_angled_bullet(MmxState *s) {
    uint16_t slot = s->x;
    bool flipped = enemy_turn_cannon_upside_down(s);
    enemy_turn_cannon_init_shot(s, 0x27u);
    mmx_wram_w16(s, slot + 0x1Au, ((s->y & 0x0004u) != 0u) ? 0x0170u : 0xFE90u);
    mmx_wram_w16(s, slot + 0x1Cu, flipped ? 0xFE90u : 0x0170u);
    enemy_turn_cannon_place(s, slot, (uint16_t)(0xCA5Cu + s->y + (flipped ? 8u : 0u)));
}

void enemy_turn_cannon_init_effect(MmxState *s) {
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x09u);
    mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
    mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x36u)));
    enemy_turn_cannon_place(s, slot, (uint16_t)(0xCA7Cu + s->y + (enemy_turn_cannon_upside_down(s) ? 8u : 0u)));
}
