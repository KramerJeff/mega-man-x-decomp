#include "mmx_enemy.h"

static bool enemy_slide_cannon_is_platform(const MmxState *s) {
    return mmx_dp_r8(s, 0x38u) != 0u;
}

void enemy_slide_cannon(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_slide_cannon_state_init(s); break;
    case 0x02u: enemy_slide_cannon_state_wait(s); break;
    case 0x04u: enemy_slide_cannon_state_slide(s); break;
    case 0x06u: enemy_slide_cannon_state_flash(s); break;
    case 0x08u: enemy_slide_cannon_state_recover(s); break;
    default: break;
    }
    if (!enemy_slide_cannon_is_platform(s)) {
        object_probe_tile_long(s);
        mmx_dp_w8(s, 0x30u, (get_a8(s) != 0u) ? 0x01u : 0x00u);
    }
    if (mmx_dp_r8(s, OBJ_HP) != 0u) {
        if (!enemy_shots_hit(s)) {
            dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x3Bu));
        } else if (enemy_out_of_hp(s)) {
            object_spawn_effect_here(s);
            object_delete_keep_record(s);
            return;
        } else {
            dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        }
    }
    if (!enemy_slide_cannon_is_platform(s)) {
        enemy_contact_damage(s);
    }
    object_update_visibility(s);
    uint32_t parent = mmx_dp_r16(s, 0x36u);
    if (mmx_wram_r8(s, parent) == 0u || mmx_wram_r8(s, parent + 0x0Au) != 0x1Eu) {
        object_delete_keep_record(s);
    }
}

void enemy_slide_cannon_state_init(MmxState *s) {
    enemy_init_common(s);
    enemy_remember_palette(s, 0x3Bu);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    bool right = mmx_dp_r8(s, OBJ_PARAM) != 0u;
    if (right) {
        dp_set_bits(s, OBJ_ATTR, 0x40u);
    }
    mmx_dp_w8(s, OBJ_HP, 0x06u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x08u);
    if (enemy_slide_cannon_is_platform(s)) {
        mmx_dp_w8(s, 0x30u, 0x01u);
        mmx_dp_w8(s, 0x39u, 0x00u);
        mmx_dp_w8(s, 0x3Au, 0x04u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xD1BCu);
    } else {
        mmx_dp_w8(s, 0x28u, 0x01u);
        mmx_dp_w8(s, 0x39u, 0x01u);
        mmx_dp_w8(s, 0x3Au, 0x05u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xD1C1u);
    }
    mmx_dp_w8(s, 0x34u, 0x00u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w16(s, OBJ_X_SPEED, right ? 0x0100u : 0xFF00u);
    mmx_dp_w8(s, 0x33u, 0x5Au);
    enemy_anim_start(s, mmx_dp_r8(s, 0x39u));
}

void enemy_slide_cannon_state_wait(MmxState *s) {
    enemy_slide_cannon_push_player(s);
    if (dp_dec8(s, 0x33u) != 0u) {
        return;
    }
    if (mmx_dp_r8(s, 0x34u) != 0u) {
        dp_negate16(s, OBJ_X_SPEED);
        mmx_dp_w8(s, 0x34u, 0x00u);
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, 0x33u, 0x45u);
}

void enemy_slide_cannon_state_slide(MmxState *s) {
    enemy_slide_cannon_push_player(s);
    if (dp_dec8(s, 0x33u) != 0u) {
        object_apply_speed_x(s);
        if ((mmx_dp_r8(s, 0x2Cu) & 0x7Fu) != 0u) {
            object_carry_player(s);
        }
        return;
    }
    if (mmx_dp_r8(s, 0x34u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x33u, 0x1Eu);
        enemy_anim_start(s, mmx_dp_r8(s, 0x39u));
    } else {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, 0x33u, 0x03u);
        enemy_anim_start(s, mmx_dp_r8(s, 0x3Au));
    }
}

void enemy_slide_cannon_state_flash(MmxState *s) {
    enemy_slide_cannon_push_player(s);
    uint8_t timer = dp_dec8(s, 0x33u);
    if (timer != 0u) {
        enemy_anim_start(s, mmx_dp_r8(s, ((timer & 0x01u) != 0u) ? 0x3Au : 0x39u));
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    dp_flip_bits(s, 0x35u, 0x01u);
    bool turn = mmx_dp_r8(s, 0x35u) != 0u;
    if (turn && !enemy_slide_cannon_is_platform(s)) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        enemy_anim_start(s, 0x02u);
        enemy_slide_cannon_spawn_cannon_bullet(s);
    } else {
        mmx_dp_w8(s, 0x33u, turn ? 0x52u : 0x1Eu);
        enemy_anim_start(s, mmx_dp_r8(s, 0x39u));
    }
    mmx_dp_w8(s, 0x34u, 0x01u);
}

void enemy_slide_cannon_state_recover(MmxState *s) {
    if (!enemy_anim_ended(s)) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, 0x33u, 0x3Fu);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    enemy_anim_start(s, 0x01u);
}

void enemy_slide_cannon_push_player(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    if (enemy_slide_cannon_is_platform(s)) {
        object_solid_push_player(s);
    }
}

void enemy_slide_cannon_spawn_cannon_bullet(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x13u);
    bool right = enemy_faces_right(s);
    uint16_t dx = right ? 0x0017u : 0xFFE9u;
    mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
    mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, 0x3Bu) | mmx_dp_r8(s, OBJ_ATTR)));
    mmx_wram_w8(s, slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
    mmx_wram_w8(s, slot + 0x0Bu, 0x03u);
    mmx_wram_w8(s, slot + 0x28u, 0x00u);
    mmx_wram_w16(s, slot + 0x1Au, right ? 0x0200u : 0xFE00u);
    mmx_wram_w16(s, WRAM_SCRATCH, dx);
    enemy_place(s, slot, dx, 0x0000u);
    mmx_wram_w16(s, slot + 0x20u, 0xD1C6u);
    enemy_sound(s, 0x33u);
}
