#include "mmx_enemy.h"

#define ENEMY_MAD_PECKER_CHILD OBJ_SPRITE_SET
#define ENEMY_MAD_PECKER_TIMER 0x33u

static void enemy_mad_pecker_delete_if_out_of_range(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

static void enemy_mad_pecker_start_spawn(MmxState *s) {
    enemy_anim_start(s, 0x01u);
    enemy_set_state(s, 0x04u);
    mmx_dp_w8(s, ENEMY_MAD_PECKER_TIMER, 0x12u);
}

static uint8_t enemy_mad_pecker_random_child_param(MmxState *s) {
    prng_next(s);
    return enemy_data_r8(s, (uint16_t)(0xCB4Au + (s->a & 0x0Fu)));
}

void enemy_mad_pecker(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x35u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_mad_pecker_state_init(s); break;
    case 0x02u: enemy_mad_pecker_state_idle(s); break;
    case 0x04u: enemy_mad_pecker_state_spawn(s); break;
    case 0x06u: enemy_mad_pecker_state_cooldown(s); break;
    case 0x08u: enemy_mad_pecker_state_die(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    if (enemy_shots_hit(s)) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        if (enemy_out_of_hp(s)) {
            mmx_dp_w8(s, OBJ_STATE, 0x08u);
        }
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_mad_pecker_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x35u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_HP, 0x06u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCB46u);
    mmx_dp_w16(s, ENEMY_MAD_PECKER_CHILD, 0x0000u);
    uint8_t side = enemy_player_side(s);
    dp_set_bits(s, OBJ_ATTR, side);
    dp_add16(s, OBJ_X_POS, (side != 0u) ? 0xFFF2u : 0x000Eu);
}

void enemy_mad_pecker_state_idle(MmxState *s) {
    object_anim_advance(s);
    enemy_mad_pecker_test_spawn_allowed(s);
    if (!s->c) {
        enemy_mad_pecker_start_spawn(s);
    }
    enemy_mad_pecker_delete_if_out_of_range(s);
}

void enemy_mad_pecker_state_spawn(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        if (dp_dec8(s, ENEMY_MAD_PECKER_TIMER) != 0u) {
            return;
        }
        dp_inc8(s, OBJ_SUB_STATE);
        enemy_table_find_free(s);
        if (!s->z) {
            enemy_set_state(s, 0x06u);
            mmx_dp_w8(s, ENEMY_MAD_PECKER_TIMER, 0x3Cu);
            return;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x1Fu);
        mmx_wram_w8(s, slot + 0x0Bu, enemy_mad_pecker_random_child_param(s));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0009u));
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));
        mmx_dp_w16(s, ENEMY_MAD_PECKER_CHILD, slot);
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
        return;
    }
    uint16_t child = mmx_dp_r16(s, ENEMY_MAD_PECKER_CHILD);
    mmx_wram_w16(s, child + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + (enemy_faces_right(s) ? 0x0012u : 0xFFEEu)));
    mmx_dp_w16(s, ENEMY_MAD_PECKER_CHILD, 0x0000u);
    mmx_wram_w8(s, child + 0x01u, 0x04u);
    mmx_dp_w8(s, ENEMY_MAD_PECKER_TIMER, 0x3Cu);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
}

void enemy_mad_pecker_state_cooldown(MmxState *s) {
    object_anim_advance(s);
    enemy_mad_pecker_test_spawn_allowed(s);
    if (s->c) {
        mmx_dp_w8(s, ENEMY_MAD_PECKER_TIMER, 0x3Cu);
    }
    if (dp_dec8(s, ENEMY_MAD_PECKER_TIMER) == 0u) {
        if (enemy_mad_pecker_random_child_param(s) != 0u) {
            mmx_dp_w8(s, ENEMY_MAD_PECKER_TIMER, 0x3Bu);
        } else {
            enemy_mad_pecker_start_spawn(s);
        }
    }
    enemy_mad_pecker_delete_if_out_of_range(s);
}

void enemy_mad_pecker_state_die(MmxState *s) {
    enemy_drop(s, 0x01u);
    object_spawn_effect_here(s);
    uint16_t child = mmx_dp_r16(s, ENEMY_MAD_PECKER_CHILD);
    if (child != 0u) {
        mmx_wram_w8(s, child + 0x01u, 0x04u);
    }
    object_delete(s);
}

void enemy_mad_pecker_test_spawn_allowed(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    s->c = true;
    if (((enemy_player_side(s) ^ mmx_dp_r8(s, OBJ_ATTR)) & 0x40u) != 0u) {
        return;
    }
    if ((uint16_t)((px >= x) ? px - x : x - px) >= 0x0040u) {
        return;
    }
    mmx_dp_w8(s, OBJ_TYPE, 0x1Fu);
    enemy_table_collect_same_type(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x1Eu);
    s->c = (s->y & 0xFFu) >= 0x0Cu;
}
