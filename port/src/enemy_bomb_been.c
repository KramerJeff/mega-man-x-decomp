#include "mmx_enemy.h"

static void enemy_bomb_been_drop_outside_bounds(MmxState *s) {
    uint8_t set = mmx_dp_r8(s, 0x3Au);
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    if (enemy_data_r16(s, (uint16_t)(0xCAFEu + set)) >= x && enemy_data_r16(s, (uint16_t)(0xCB02u + set)) < x) {
        return;
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_STATE, 0x0Au);
    enemy_anim_start(s, 0x00u);
}

static void enemy_bomb_been_fire_delay(MmxState *s, uint8_t frames) {
    mmx_dp_w8(s, 0x35u, frames);
    dp_inc8(s, OBJ_SUB_STATE);
    object_anim_advance(s);
}

void enemy_bomb_been(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_bomb_been_state_init(s); break;
    case 0x02u: enemy_bomb_been_state_patrol(s); break;
    case 0x04u: enemy_bomb_been_state_open(s); break;
    case 0x06u: enemy_bomb_been_state_fire(s); break;
    case 0x08u: enemy_bomb_been_state_close(s); break;
    case 0x0Au: enemy_bomb_been_state_drop(s); break;
    default: break;
    }
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x33u));
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    enemy_contact_damage(s);
    if (enemy_shots_hit(s)) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        if (enemy_out_of_hp(s)) {
            object_spawn_effect_here(s);
            object_delete(s);
            return;
        }
    }
    object_update_visibility(s);
}

void enemy_bomb_been_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, OBJ_HP, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, 0x38u, 0x5Au);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCAFAu);
    if (mmx_dp_r16(s, OBJ_X_POS) >= mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFEC0u);
        dp_clear_bits(s, OBJ_ATTR, 0x40u);
    } else {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0140u);
        dp_set_bits(s, OBJ_ATTR, 0x40u);
    }
    mmx_dp_w8(s, 0x34u, 0x00u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, 0x3Au, (mmx_wram_r8(s, WRAM_LEVEL_ID) != 0u) ? 0x02u : 0x00u);
}

void enemy_bomb_been_state_patrol(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
    if (dp_dec8(s, 0x38u) == 0u) {
        mmx_dp_w8(s, 0x38u, 0x5Au);
        set_a8(s, mmx_dp_r8(s, 0x37u));
        s->y = 0x03u;
        prng_step_signed_count(s);
        mmx_dp_w8(s, 0x37u, get_a8(s));
        if ((get_a8(s) & 0x80u) != 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, 0x35u, 0x08u);
        }
    }
    enemy_bomb_been_drop_outside_bounds(s);
}

void enemy_bomb_been_state_open(MmxState *s) {
    object_anim_advance(s);
    if (dp_dec8(s, 0x35u) != 0u) {
        return;
    }
    uint8_t stage = mmx_dp_r8(s, 0x34u);
    if (stage >= 0x02u) {
        enemy_set_state(s, 0x06u);
        dp_inc8(s, 0x35u);
        uint16_t dx = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS));
        mmx_dp_w8(s, 0x39u, (uint8_t)((dx >> 8) & 0x80u));
        return;
    }
    mmx_dp_w8(s, 0x34u, (uint8_t)(stage + 1u));
    enemy_anim_start(s, (uint8_t)(stage + 1u));
    mmx_dp_w8(s, 0x35u, 0x08u);
}

void enemy_bomb_been_state_fire(MmxState *s) {
    if (dp_dec8(s, 0x35u) != 0u) {
        object_anim_advance(s);
        return;
    }
    enemy_shot_table_find_free(s);
    if (!s->z) {
        enemy_bomb_been_fire_done(s);
        return;
    }
    uint16_t slot = s->x;
    uint8_t step = mmx_dp_r8(s, OBJ_SUB_STATE);
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)(mmx_dp_r8(s, 0x39u) | step));
    mmx_wram_w8(s, slot + 0x0Au, 0x0Bu);
    mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x000Au));
    switch (step) {
    case 0x00u: enemy_bomb_been_fire_delay_short(s); break;
    case 0x01u: enemy_bomb_been_fire_delay_long(s); break;
    case 0x02u: enemy_bomb_been_fire_done(s); break;
    default: break;
    }
}

void enemy_bomb_been_fire_delay_short(MmxState *s) {
    enemy_bomb_been_fire_delay(s, 0x18u);
}

void enemy_bomb_been_fire_delay_long(MmxState *s) {
    enemy_bomb_been_fire_delay(s, 0x30u);
}

void enemy_bomb_been_fire_done(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    mmx_dp_w8(s, 0x38u, 0x08u);
    object_anim_advance(s);
}

void enemy_bomb_been_state_close(MmxState *s) {
    if (dp_dec8(s, 0x38u) == 0u) {
        uint8_t stage = dp_dec8(s, 0x34u);
        enemy_anim_start(s, stage);
        mmx_dp_w8(s, 0x38u, 0x08u);
        if (stage == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x02u);
            mmx_dp_w8(s, 0x38u, 0x5Au);
        }
    }
    object_anim_advance(s);
}

void enemy_bomb_been_state_drop(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
}
