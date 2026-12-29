#include "mmx_enemy.h"

static bool enemy_gun_volt_attached(const MmxState *s) {
    return (mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u;
}

static uint8_t enemy_gun_volt_take_frame_flags(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_FRAME) & 0x80u) == 0u) {
        return 0x00u;
    }
    dp_clear_bits(s, OBJ_FRAME, 0x80u);
    return mmx_dp_r8(s, OBJ_ANIM_FLAGS);
}

static void enemy_gun_volt_return_to_idle(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    enemy_anim_start(s, 0x07u);
    mmx_dp_w8(s, 0x34u, 0x3Cu);
}

void enemy_gun_volt(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x33u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u:
        enemy_gun_volt_state_init(s);
        if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
            return;
        }
        break;
    case 0x02u: enemy_gun_volt_state_idle(s); break;
    case 0x04u: enemy_gun_volt_state_fire_shot(s); break;
    case 0x06u: enemy_gun_volt_state_fire_burst(s); break;
    default: break;
    }
    enemy_contact_damage(s);
    if (enemy_shots_hit(s)) {
        if (enemy_out_of_hp(s)) {
            object_spawn_effect_here(s);
            enemy_drop(s, 0x01u);
            object_delete_keep_record(s);
            return;
        }
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    if (!enemy_gun_volt_attached(s)) {
        object_test_out_of_range(s);
        if (s->c) {
            object_delete(s);
            return;
        }
    }
    object_update_visibility(s);
}

void enemy_gun_volt_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x37u, 0x00u);
    enemy_remember_palette(s, 0x33u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_HP, 0x10u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, 0x34u, 0x3Cu);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCDF2u);
    if (!enemy_gun_volt_attached(s) && mmx_dp_r16(s, OBJ_X_POS) < mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        object_delete(s);
    }
}

void enemy_gun_volt_state_idle(MmxState *s) {
    object_anim_advance(s);
    if (dp_dec8(s, 0x34u) != 0u) {
        return;
    }
    set_a8(s, mmx_dp_r8(s, 0x37u));
    s->y = 0x01u;
    prng_step_signed_count(s);
    mmx_dp_w8(s, 0x37u, get_a8(s));
    if ((get_a8(s) & 0x80u) == 0u) {
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        return;
    }
    prng_next(s);
    mmx_dp_w8(s, OBJ_STATE, ((s->a & 0x01u) != 0u) ? 0x06u : 0x04u);
    mmx_dp_w8(s, 0x35u, 0x01u);
    prng_next(s);
    mmx_dp_w8(s, 0x36u, (uint8_t)(s->a & 0x07u));
    enemy_anim_start(s, 0x01u);
}

void enemy_gun_volt_state_fire_shot(MmxState *s) {
    uint8_t flags = enemy_gun_volt_take_frame_flags(s);
    if ((flags & 0x7Fu) != 0u) {
        enemy_gun_volt_spawn_gun_volt_missile(s);
        enemy_sound(s, 0x1Eu);
    }
    if ((flags & 0x80u) != 0u && (dp_dec8(s, 0x35u) & 0x80u) != 0u) {
        enemy_gun_volt_return_to_idle(s);
    }
}

void enemy_gun_volt_state_fire_burst(MmxState *s) {
    uint8_t flags = enemy_gun_volt_take_frame_flags(s);
    if ((flags & 0x7Fu) != 0u) {
        enemy_sound(s, 0x44u);
        mmx_wram_w16(s, WRAM_SCRATCH, 0xFFEFu);
        enemy_gun_volt_spawn_gun_volt_missile_at(s);
        mmx_wram_w16(s, WRAM_SCRATCH, 0x0000u);
        enemy_gun_volt_spawn_gun_volt_missile_at(s);
    }
    if ((flags & 0x80u) != 0u) {
        enemy_gun_volt_return_to_idle(s);
    }
}

void enemy_gun_volt_spawn_gun_volt_missile(MmxState *s) {
    uint8_t pick = (uint8_t)(mmx_dp_r8(s, 0x36u) * 2u + mmx_dp_r8(s, 0x35u));
    uint8_t offset = enemy_data_r8(s, (uint16_t)(0xCDF6u + pick));
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x0Eu);
    mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
    mmx_wram_w16(s, slot + 0x05u, (uint16_t)(enemy_data_r16(s, (uint16_t)(0xCE06u + offset)) + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, slot + 0x08u, (uint16_t)(enemy_data_r16(s, (uint16_t)(0xCE0Eu + offset)) + mmx_dp_r16(s, OBJ_Y_POS)));
}

void enemy_gun_volt_spawn_gun_volt_missile_at(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x0Eu);
    mmx_wram_w8(s, slot + 0x0Bu, 0x01u);
    mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH) + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0006u));
}
