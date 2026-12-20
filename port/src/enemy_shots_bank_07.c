#include "mmx_routines.h"

void enemy_shot_11_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 32u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 32u));
    mmx_dp_w8(s, OBJ_ANIM, 0x23u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    uint8_t param = mmx_dp_r8(s, OBJ_PARAM);
    if (param == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
        camera_shake_x_start(s);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC2B3u);
        prng_next(s);
        uint16_t rx = (uint16_t)((s->a & 0x00FFu) + mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
        mmx_dp_w16(s, OBJ_X_POS, rx);
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0008u));
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        s->a = 0x0202u;
        prng_next(s);
        uint8_t sfx = (uint8_t)((s->a & 0x01u) + 0x7Au);
        s->a = (uint16_t)((s->a & 0xFF00u) | sfx);
        apu_queue_sound_at_object_long(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x10u);
        object_anim_start(s);
        object_update_visibility(s);
        return;
    }
    if (param < 0x05u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u));
    }
    uint8_t anim = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC2BAu + param));
    s->a = (uint16_t)((s->a & 0xFF00u) | anim);
    object_anim_start(s);
    uint8_t idx = (uint8_t)((((uint8_t)(param << 1)) + 0x06u + ((param & 0x80u) ? 1u : 0u)) << 2);
    uint16_t vx = (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + idx)) << 1);
    uint16_t vy = (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + idx)) << 1);
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC2B7u);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    object_update_visibility(s);
}

static void enemy_shot_11_tail(MmxState *s) {
    enemy_contact_damage(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_11_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    enemy_shot_11_tail(s);
}

void enemy_shot_11_state_fly(MmxState *s) {
    object_apply_speed(s);
    enemy_shot_11_tail(s);
}

void enemy_shot_type_11(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_11_state_init(s); break;
        case 0x02u: enemy_shot_11_state_fall(s); break;
        case 0x04u: enemy_shot_11_state_fly(s); break;
        default: break;
    }
}

void enemy_shot_1d_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x02u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 107u));
    uint8_t attr = (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 107u) | 0x20u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | attr));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0x77u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0050u));
    object_update_visibility(s);
}

void enemy_shot_1d_state_form(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x37u, 0x1Eu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x31u);
        apu_queue_sound_at_object_long(s);
    }
    object_update_visibility(s);
}

void enemy_shot_1d_state_chase(MmxState *s) {
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x37u, 0x1Eu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x31u);
        apu_queue_sound_at_object_long(s);
    }
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t diff = (uint16_t)(ox - px);
    if (diff != 0u) {
        uint16_t psub = mmx_wram_r16(s, WRAM_PLAYER_X_SUB);
        if (diff & 0x8000u) {
            uint16_t nsub = (uint16_t)(psub - 0x0180u);
            mmx_wram_w16(s, WRAM_PLAYER_X_SUB, nsub);
            if (psub < 0x0180u) {
                mmx_wram_w16(s, WRAM_PLAYER_X_POS + 1u, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS + 1u) - 1u));
            }
        } else {
            uint32_t sum = (uint32_t)psub + 0x0180u;
            mmx_wram_w16(s, WRAM_PLAYER_X_SUB, (uint16_t)sum);
            if (sum >= 0x10000u) {
                mmx_wram_w16(s, WRAM_PLAYER_X_POS + 1u, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS + 1u) + 1u));
            }
        }
    }
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u || mmx_wram_r8(s, (uint32_t)(parent + 0x39u)) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_anim_start(s);
    }
    object_update_visibility(s);
}

void enemy_shot_1d_state_fade(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_shot_type_1d(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_1d_state_init(s); break;
        case 0x02u: enemy_shot_1d_state_form(s); break;
        case 0x04u: enemy_shot_1d_state_chase(s); break;
        case 0x06u: enemy_shot_1d_state_fade(s); break;
        default: break;
    }
}

void enemy_shot_1e_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, OBJ_ANIM, 0x76u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 106u));
    uint8_t attr = (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 106u) | mmx_dp_r8(s, OBJ_ATTR));
    mmx_dp_w8(s, OBJ_ATTR, attr);
    uint8_t base = (attr & 0x40u) ? 0x08u : 0x18u;
    uint8_t val = (uint8_t)(base + mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, 0x37u, val);
    uint8_t idx = (uint8_t)(val << 2);
    uint16_t vx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + idx));
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    uint16_t ax = (vx & 0x8000u) ? (uint16_t)(~vx + 1u) : vx;
    mmx_dp_w8(s, OBJ_X_ACCEL, (uint8_t)(((uint16_t)(ax << 3)) >> 8));
    uint16_t vy = mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + idx));
    if (vy == 0u) {
        vy = 0x0040u;
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    uint16_t ay = (vy & 0x8000u) ? (uint16_t)(~vy + 1u) : vy;
    mmx_dp_w8(s, OBJ_GRAVITY, (uint8_t)(((uint16_t)(ay << 3)) >> 8));
    mmx_dp_w16(s, OBJ_HITBOX, 0xC35Cu);
    mmx_dp_w8(s, 0x27u, 0x7Fu);
    mmx_dp_w8(s, 0x26u, 0x02u);
    s->a = 0xC310u;
    object_anim_start(s);
    object_update_visibility(s);
}

void enemy_shot_1e_state_boomerang(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) {
        if (mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) {
            object_apply_accel_down_left(s);
        } else {
            object_apply_accel_down_right(s);
        }
    } else {
        if (mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) {
            object_apply_accel_up_left(s);
        } else {
            object_apply_accel_up_right(s);
        }
    }
    enemy_contact_damage(s);
    if (!s->z) {
        object_spawn_effect_here(s);
        object_delete_clear_2c(s);
        return;
    }
    enemy_test_player_shots(s);
    if (!s->z) {
        object_spawn_effect_here(s);
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_type_1e(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_1e_state_init(s); break;
        case 0x02u: enemy_shot_1e_state_boomerang(s); break;
        default: break;
    }
}

void enemy_shot_1f_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x38u, 0x00u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC360u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x08u);
    s->a = 0xC302u;
    object_anim_start(s);
}

void enemy_shot_1f_state_probe(MmxState *s) {
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x01u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    object_apply_accel_down(s);
    object_anim_advance(s);
}

void enemy_shot_1f_state_burn(MmxState *s) {
    if (mmx_dp_r8(s, 0x38u) == 0u && mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x01u) {
        mmx_dp_w8(s, 0x38u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x56u);
        apu_queue_sound_at_object_long(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
    } else {
        mmx_dp_w8(s, 0x03u, 0x01u);
    }
}

void enemy_shot_type_1f(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_1f_state_init(s); break;
        case 0x02u: enemy_shot_1f_state_probe(s); break;
        case 0x04u: enemy_shot_1f_state_burn(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, 0x03u) != 0u) {
        object_delete_clear_2c(s);
        return;
    }
    if (mmx_dp_r8(s, 0x37u) == 0u) {
        uint8_t hp = mmx_wram_r8(s, WRAM_PLAYER_HEALTH);
        mmx_dp_w8(s, OBJ_SUB_STATE, hp);
        enemy_contact_damage(s);
        if (mmx_wram_r8(s, WRAM_PLAYER_HEALTH) != mmx_dp_r8(s, OBJ_SUB_STATE)) {
            object_delete_clear_2c(s);
            return;
        }
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

static void enemy_shot_20_tail(MmxState *s) {
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_shot_20_state_fly(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x18u);
        object_anim_start(s);
    }
    enemy_shot_20_tail(s);
}

void enemy_shot_20_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x02u);
    mmx_dp_w8(s, OBJ_ANIM, 0x06u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 1u));
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 1u) | mmx_dp_r8(s, OBJ_ATTR)));
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC365u);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t dist = (ox >= px) ? (uint16_t)(ox - px) : (uint16_t)(px - ox);
    uint16_t vx = (dist >= 0x0050u) ? 0x0440u : 0x0260u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    uint16_t w10 = mmx_dp_r16(s, 0x10u);
    uint16_t a_val = (uint16_t)(w10 << 2);
    if ((w10 & 0x4000u) == 0u) {
        vx = (uint16_t)(~vx + 1u);
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        a_val = vx;
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
    s->a = (uint16_t)((a_val & 0xFF00u) | 0x17u);
    object_anim_start(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x5Bu);
    apu_queue_sound_at_object_long(s);
    enemy_shot_20_state_fly(s);
}

void enemy_shot_20_state_burn(MmxState *s) {
    object_anim_advance(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_clear_2c(s);
        return;
    }
    enemy_shot_20_tail(s);
}

void enemy_shot_type_20(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_20_state_init(s); break;
        case 0x02u: enemy_shot_20_state_fly(s); break;
        case 0x04u: enemy_shot_20_state_burn(s); break;
        default: break;
    }
}

void enemy_shot_21_test_wall(MmxState *s) {
    uint8_t v = (uint8_t)(mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u);
    s->a = (uint16_t)((s->a & 0xFF00u) | v);
    s->z = (v == 0u);
    s->n = false;
}

void enemy_shot_21_slow_player(MmxState *s) {
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (s->c) {
        uint16_t prev_x = mmx_wram_r16(s, 0x0BCAu);
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        uint16_t round = (prev_x < px) ? 0x0001u : 0x0000u;
        mmx_wram_w16(s, WRAM_SCRATCH, round);
        uint16_t sum = (uint16_t)(prev_x + px);
        uint16_t mid = (uint16_t)(sum >> 1);
        if (sum & 1u) {
            mid = (uint16_t)(mid + round);
        }
        mmx_wram_w16(s, WRAM_PLAYER_X_POS, mid);
    }
}

void enemy_shot_21_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 1u));
    uint8_t attr = (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 1u) | mmx_dp_r8(s, OBJ_ATTR));
    mmx_dp_w8(s, OBJ_ATTR, attr);
    uint16_t base = (attr & 0x40u) ? 0x0280u : 0xFD00u;
    mmx_wram_w16(s, WRAM_SCRATCH, base);
    prng_next(s);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)((s->a & 0x007Fu) + base));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC36Fu);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
    mmx_dp_w8(s, OBJ_ANIM, 0x06u);
    s->a = 0xC30Eu;
    object_anim_start(s);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    object_update_visibility(s);
}

void enemy_shot_21_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x56u);
        apu_queue_sound_at_object_long(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Fu);
        object_anim_start(s);
    }
    object_update_visibility(s);
}

void enemy_shot_21_state_oil(MmxState *s) {
    object_anim_advance(s);
    object_collide_terrain(s);
    enemy_shot_21_slow_player(s);
    enemy_shot_21_test_wall(s);
    if (!s->z) {
        object_delete_clear_2c(s);
        return;
    }
    for (uint16_t slot = 0x1428u; slot < 0x1628u; slot = (uint16_t)(slot + 0x0040u)) {
        if (mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) == 0u) {
            continue;
        }
        if (mmx_wram_r8(s, (uint32_t)(slot + OBJ_TYPE)) != 0x20u) {
            continue;
        }
        s->x = slot;
        object_test_hitbox_overlap(s);
        if (s->c) {
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x11u);
            object_anim_start(s);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x5Cu);
            apu_queue_sound_at_object_long(s);
            object_update_visibility(s);
            return;
        }
    }
    object_update_visibility(s);
}

void enemy_shot_21_state_ignite_1(MmxState *s) {
    object_collide_terrain(s);
    object_anim_advance(s);
    enemy_shot_21_test_wall(s);
    if (!s->z) {
        object_delete_clear_2c(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 5u));
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 5u));
        mmx_dp_w8(s, OBJ_ANIM, 0x0Cu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0010u));
        mmx_dp_w16(s, OBJ_HITBOX, 0xC383u);
    }
    object_update_visibility(s);
}

void enemy_shot_21_state_ignite_2(MmxState *s) {
    object_anim_advance(s);
    object_collide_terrain(s);
    enemy_shot_21_test_wall(s);
    if (!s->z) {
        object_delete_clear_2c(s);
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu) + 0xC38Du));
    enemy_contact_damage(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC383u);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        s->a = 0xC300u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0xB4u);
    }
    object_update_visibility(s);
}

void enemy_shot_21_state_burn_out(MmxState *s) {
    object_anim_advance(s);
    object_collide_terrain(s);
    enemy_shot_21_test_wall(s);
    if (!s->z) {
        object_delete_clear_2c(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    enemy_contact_damage(s);
    if (t >= 0x1Eu || (t & 1u) != 0u) {
        object_update_visibility(s);
    }
}

void enemy_shot_type_21(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_21_state_init(s); break;
        case 0x02u: enemy_shot_21_state_fall(s); break;
        case 0x04u: enemy_shot_21_state_oil(s); break;
        case 0x06u: enemy_shot_21_state_ignite_1(s); break;
        case 0x08u: enemy_shot_21_state_ignite_2(s); break;
        case 0x0Au: enemy_shot_21_state_burn_out(s); break;
        case 0x0Cu: enemy_shot_21_test_wall(s); break;
        default: break;
    }
}

void enemy_shot_22_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x28u, (uint8_t)(mmx_dp_r8(s, 0x28u) + 1u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    object_update_visibility(s);
    mmx_dp_w8(s, 0x39u, 0x40u);
    s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, OBJ_PARAM));
    object_anim_start(s);
}

void enemy_shot_22_state_grow(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
    } else {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_anim_start(s);
        uint16_t dx = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x0012u : 0xFFEEu;
        mmx_wram_w16(s, WRAM_SCRATCH, dx);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0x0014u);
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + dx));
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0014u));
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x33u);
        apu_queue_sound_at_object_long(s);
    }
    object_update_visibility(s);
}

void enemy_shot_22_state_active(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
    mmx_dp_w8(s, 0x39u, t);
    if (t == 0u) {
        if (mmx_dp_r8(s, OBJ_ANIM) == 0x28u) {
            object_spawn_effect_here(s);
        }
        object_delete_clear_2c(s);
        return;
    }
    if (mmx_dp_r8(s, 0x28u) == 0u) {
        enemy_test_player_shots(s);
    }
    enemy_contact_damage(s);
    if (!s->z) {
        if (mmx_dp_r8(s, OBJ_ANIM) == 0x28u) {
            object_spawn_effect_here(s);
        }
        object_delete_clear_2c(s);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_type_22(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_22_state_init(s); break;
        case 0x02u: enemy_shot_22_state_grow(s); break;
        case 0x04u: enemy_shot_22_state_active(s); break;
        default: break;
    }
}

void enemy_shot_23_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3A2u);
    object_update_visibility(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | mmx_dp_r8(s, OBJ_PARAM));
    object_anim_start(s);
    mmx_dp_w8(s, 0x38u, 0x40u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x34u);
    apu_queue_sound_at_object_long(s);
}

void enemy_shot_23_state_fly(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    enemy_contact_damage(s);
    object_apply_speed(s);
    object_anim_advance(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_type_23(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_23_state_init(s); break;
        case 0x02u: enemy_shot_23_state_fly(s); break;
        default: break;
    }
}

static void enemy_shot_24_tail(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x1Fu) + 0xC3A7u));
    enemy_contact_damage(s);
    if (!s->z) {
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
            px = (uint16_t)(px + 0x0004u);
        } else {
            px = (uint16_t)(px - 0x0004u);
        }
        mmx_wram_w16(s, WRAM_PLAYER_X_POS, px);
    }
    object_update_visibility_wide(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_24_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, 0x10u, 0x83u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_PARAM, 0xFFu);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    uint8_t attr = (uint8_t)(((mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 131u) | mmx_dp_r8(s, OBJ_ATTR)) | 0x30u) + 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w16(s, OBJ_X_SPEED, (attr & 0x40u) ? 0x0400u : 0xFC00u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xB32Eu);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3A7u);
    mmx_dp_w8(s, 0x26u, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x01u);
    mmx_dp_w8(s, OBJ_ANIM, 0x8Au);
    s->a = 0xC300u;
    object_anim_start(s);
    object_queue_sprite_tiles(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x5Au);
    apu_queue_sound_at_object_long(s);
    object_update_visibility(s);
}

void enemy_shot_24_state_grow(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x10u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_PARAM, 0x55u);
    }
    enemy_shot_24_tail(s);
}

void enemy_shot_24_state_push(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed_x(s);
    enemy_shot_24_tail(s);
}

void enemy_shot_type_24(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_24_state_init(s); break;
        case 0x02u: enemy_shot_24_state_grow(s); break;
        case 0x04u: enemy_shot_24_state_push(s); break;
        default: break;
    }
}
