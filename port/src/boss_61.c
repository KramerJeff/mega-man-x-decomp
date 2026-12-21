#include "mmx_routines.h"

static void boss_61_spawn_shot_2a(MmxState *s, uint8_t param, uint16_t y_off) {
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, y_off);
    mmx_wram_w8(s, WRAM_SCRATCH, param);
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x2Au);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, mmx_wram_r8(s, WRAM_SCRATCH));
        mmx_wram_w8(s, (uint32_t)slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, (uint32_t)slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + mmx_wram_r16(s, WRAM_SCRATCH + 2u)));
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    }
}

void boss_61_load_palette(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        s->y = 0x019Cu;
        palette_load_set(s);
    }
}

static void boss_61_load_palette_flash(MmxState *s) {
    s->y = 0x019Eu;
    palette_load_set(s);
}

static void boss_61_load_palette_hit(MmxState *s) {
    s->y = 0x00A4u;
    palette_load_set(s);
}

static void boss_61_barrage_flash(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, 0x36u) | 0x04u));
        boss_61_load_palette_flash(s);
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, mmx_dp_r8(s, 0x36u));
    boss_61_load_palette(s);
}

void boss_61_aim_at_player(MmxState *s) {
    uint16_t link = mmx_dp_r16(s, 0x37u);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t d0 = (uint16_t)(mmx_wram_r16(s, (uint32_t)link + 0x05u) - ox);
    if ((d0 & 0x8000u) != 0u) {
        d0 = (uint16_t)(0u - d0);
    }
    if (d0 < 0x0020u) {
        uint16_t d1 = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - ox);
        if ((d1 & 0x8000u) != 0u) {
            d1 = (uint16_t)(0u - d1);
        }
        if (d1 < 0x0020u) {
            uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x3Bu) + 1u);
            mmx_dp_w8(s, 0x3Bu, c);
            if (c < 0x03u) {
                s->a = s->a & 0xFF00u;
                s->z = true;
                s->n = false;
                return;
            }
        }
    }
    s->a = (s->a & 0xFF00u) | 0x01u;
    s->z = false;
    s->n = false;
}

void boss_61_test_near_link(MmxState *s) {
    uint16_t link = mmx_dp_r16(s, 0x37u);
    uint16_t d = (uint16_t)(mmx_wram_r16(s, (uint32_t)link + 0x05u) - mmx_dp_r16(s, OBJ_X_POS));
    if ((d & 0x8000u) != 0u) {
        d = (uint16_t)(0u - d);
    }
    s->c = (d >= 0x0002u);
}

void boss_61_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x06u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
    mmx_dp_w8(s, 0x34u, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x20u);
    mmx_dp_w8(s, 0x2Fu, 0x20u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD59Du);
    uint8_t attr = (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 152u) | 0x30u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x36u, attr);
}

void boss_61_sub_intro_freeze(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x33u, 0x28u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x01u);
        player_freeze(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_wram_w8(s, 0x1F3Fu, 0x00u);
        mmx_wram_w8(s, 0x1F42u, (uint8_t)(mmx_wram_r8(s, 0x1F42u) + 1u));
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x04u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x00u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x00u);
        player_set_sub_state_1e(s);
    }
}

void boss_61_sub_nop(MmxState *s) {
    (void)s;
}

void boss_61_sub_intro_roar(MmxState *s) {
    mmx_dp_w8(s, 0x3Cu, 0x04u);
    mmx_dp_w8(s, 0x28u, 0x05u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
    s->a = (s->a & 0xFF00u) | 0x13u;
    apu_queue_sound_at_object_long(s);
    mmx_dp_w8(s, 0x35u, 0x3Cu);
    s->a = (s->a & 0xFF00u) | 0x09u;
    object_anim_start(s);
}

void boss_61_sub_idle(MmxState *s) {
    bool done = ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u);
    if (!done) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
        mmx_dp_w8(s, 0x35u, t);
        done = (t == 0u);
    }
    if (done) {
        mmx_dp_w8(s, 0x3Cu, 0x00u);
        mmx_dp_w8(s, 0x28u, 0x06u);
        s->a = s->a & 0xFF00u;
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_ATTR, mmx_dp_r8(s, 0x36u));
        boss_61_load_palette(s);
        return;
    }
    if ((mmx_dp_r8(s, 0x35u) & 0x01u) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
        boss_61_load_palette_hit(s);
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, mmx_dp_r8(s, 0x36u));
    boss_61_load_palette(s);
}

void boss_61_hit_flash_step(MmxState *s) {
    switch (mmx_dp_r8(s, 0x3Cu)) {
    case 0x00u: boss_61_sub_nop(s); break;
    case 0x02u: boss_61_sub_intro_roar(s); break;
    case 0x04u: boss_61_sub_idle(s); break;
    default: break;
    }
}

void boss_61_sub_decide(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        uint16_t target = mmx_wram_r16(s, 0x1E5Eu);
        if (target == mmx_wram_r16(s, 0x1E56u)) {
            mmx_dp_w8(s, 0x03u, 0x01u);
        }
        mmx_dp_w8(s, 0x33u, 0x3Cu);
        s->a = (target & 0xFF00u);
        object_anim_start(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void boss_61_attack_a_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_dp_r8(s, 0x34u) | 0x40u));
    mmx_dp_w8(s, 0x33u, 0x1Eu);
}

void boss_61_attack_a_step(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, 0x33u);
    if (t != 0u) {
        t = (uint8_t)(t - 1u);
        mmx_dp_w8(s, 0x33u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_dp_r8(s, 0x34u) & (uint8_t)~0x40u));
        }
    }
    if (mmx_dp_r16(s, OBJ_Y_POS) > 0x027Fu) {
        mmx_dp_w8(s, OBJ_Y_POS, 0x7Fu);
        s->a = 0x021Eu;
        camera_shake_y_start(s);
        s->a = (s->a & 0xFF00u) | 0x20u;
        apu_queue_sound_at_object_long(s);
        uint16_t vy = (uint16_t)((uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)) >> 1);
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        s->a = vy;
        if (vy < 0x0100u) {
            mmx_dp_w8(s, 0x03u, 0x04u);
            mmx_dp_w8(s, 0x33u, 0x5Eu);
            return;
        }
    }
    object_apply_accel_down_left(s);
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(0xFA00u - vy) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA00u);
    }
}

void boss_61_attack_a_end(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_wram_w16(s, 0x1F0Eu, s->dp);
    }
}

void boss_61_sub_attack_a_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: boss_61_attack_a_init(s); break;
    case 0x02u: boss_61_attack_a_step(s); break;
    case 0x04u: boss_61_attack_a_end(s); break;
    default: break;
    }
}

void boss_61_attack_b_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
    s->a = (s->a & 0xFF00u) | 0x01u;
    object_anim_start(s);
}

void boss_61_attack_b_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = s->a & 0xFF00u;
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void boss_61_attack_b_move(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_Y_POS) <= 0x0230u) {
        mmx_dp_w16(s, OBJ_Y_POS, 0x0230u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void boss_61_sub_attack_b_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: boss_61_attack_b_init(s); break;
    case 0x02u: boss_61_attack_b_anim(s); break;
    case 0x04u: boss_61_attack_b_move(s); break;
    default: break;
    }
}

void boss_61_sub_recover(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x33u, 0x1Eu);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        prng_next(s);
        uint8_t idx = (uint8_t)((s->a & 0x0Fu) + mmx_dp_r8(s, 0x39u));
        uint8_t st = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD5B3u + idx));
        mmx_dp_w8(s, OBJ_SUB_STATE, st);
        mmx_dp_w8(s, 0x03u, 0x00u);
        if (st == 0x0Cu) {
            mmx_dp_w8(s, 0x39u, 0x00u);
        } else {
            uint8_t next = (uint8_t)(mmx_dp_r8(s, 0x39u) + 0x10u);
            if (next >= 0x60u) {
                next = 0x50u;
            }
            mmx_dp_w8(s, 0x39u, next);
        }
    }
    object_anim_advance(s);
}

void boss_61_sub_reposition(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        uint16_t vx = (mmx_dp_r16(s, OBJ_X_POS) < 0x1180u) ? 0x0180u : 0xFE80u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) < 0x10u) {
            mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(vx << 1));
        }
        return;
    }
    boss_61_aim_at_player(s);
    if (s->z) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Eu);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    object_anim_advance(s);
    object_apply_speed_x(s);
    if ((mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) == 0u) {
        if (mmx_dp_r16(s, OBJ_X_POS) > 0x11C0u) {
            mmx_dp_w16(s, OBJ_X_POS, 0x11C0u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            mmx_dp_w8(s, 0x3Bu, 0x00u);
        }
        return;
    }
    if (mmx_dp_r16(s, OBJ_X_POS) <= 0x1140u) {
        mmx_dp_w16(s, OBJ_X_POS, 0x1140u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x3Bu, 0x00u);
    }
}

void boss_61_attack_c_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t vx = (mmx_dp_r16(s, OBJ_X_POS) < 0x1180u) ? 0x0199u : 0xFE67u;
    uint16_t vy = 0xFECD;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) < 0x10u) {
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(vx << 1));
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(vy << 1));
    }
}

void boss_61_attack_c_move(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_Y_POS) > 0x027Fu) {
        mmx_dp_w16(s, OBJ_Y_POS, 0x027Fu);
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
    }
    object_apply_speed(s);
    object_anim_advance(s);
}

void boss_61_attack_c_end(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_Y_POS) <= 0x0230u) {
        mmx_dp_w16(s, OBJ_Y_POS, 0x0230u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void boss_61_sub_attack_c_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: boss_61_attack_c_init(s); break;
    case 0x02u: boss_61_attack_c_move(s); break;
    case 0x04u: boss_61_attack_c_end(s); break;
    default: break;
    }
}

void boss_61_dash_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, 0x1F3Fu, 0x00u);
    uint16_t link = mmx_dp_r16(s, 0x37u);
    uint16_t vx = (mmx_wram_r16(s, (uint32_t)link + 0x05u) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0100u : 0xFF00u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
}

void boss_61_dash_move(MmxState *s) {
    boss_61_test_near_link(s);
    if (!s->c) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x26u, 0x0Au);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void boss_61_dash_slam(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_Y_POS) > 0x027Fu) {
        mmx_dp_w8(s, OBJ_Y_POS, 0x7Fu);
        s->a = 0x021Eu;
        camera_shake_y_start(s);
        s->a = (s->a & 0xFF00u) | 0x20u;
        apu_queue_sound_at_object_long(s);
        uint16_t vy = (uint16_t)((uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)) >> 1);
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        s->a = vy;
        if (vy < 0x0100u) {
            mmx_dp_w8(s, 0x03u, 0x06u);
            mmx_dp_w8(s, 0x26u, 0x04u);
            s->a = (vy & 0xFF00u) | 0x01u;
            object_anim_start(s);
            return;
        }
    }
    object_apply_accel_down_left(s);
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(0xFA00u - vy) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA00u);
    }
}

void boss_61_dash_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
        s->a = s->a & 0xFF00u;
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void boss_61_dash_end(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_Y_POS) <= 0x0230u) {
        mmx_dp_w16(s, OBJ_Y_POS, 0x0230u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_wram_w8(s, 0x1F3Fu, 0x08u);
        return;
    }
    object_apply_speed_y(s);
}

void boss_61_sub_dash_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: boss_61_dash_init(s); break;
    case 0x02u: boss_61_dash_move(s); break;
    case 0x04u: boss_61_dash_slam(s); break;
    case 0x06u: boss_61_dash_anim(s); break;
    case 0x08u: boss_61_dash_end(s); break;
    default: break;
    }
}

void boss_61_barrage_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t vx = (0x11C0u >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0180u : 0xFE80u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w8(s, 0x3Au, 0x00u);
    mmx_wram_w8(s, 0x1F40u, 0x00u);
}

void boss_61_barrage_aim(MmxState *s) {
    uint16_t d = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x11C0u);
    if ((d & 0x8000u) != 0u) {
        d = (uint16_t)(0u - d);
    }
    if (d < 0x0002u) {
        mmx_dp_w16(s, OBJ_X_POS, 0x11C0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFEC0u);
        mmx_dp_w8(s, 0x03u, 0x04u);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void boss_61_barrage_wait(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_Y_POS) > 0x025Fu) {
        mmx_dp_w16(s, OBJ_Y_POS, 0x025Fu);
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_wram_w8(s, 0x1F40u, (uint8_t)(mmx_wram_r8(s, 0x1F40u) | 0x80u));
        return;
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void boss_61_barrage_prep(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F40u) == 0xC0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, 0x33u, 0x78u);
        boss_61_spawn_shot_2a(s, 0x00u, 0x001Au);
        return;
    }
    object_anim_advance(s);
}

void boss_61_barrage_fire_1(MmxState *s) {
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_dp_w8(s, 0x33u, ((mmx_dp_r8(s, 0x27u) & 0x7Fu) < 0x10u) ? 0x14u : 0x5Eu);
        mmx_dp_w8(s, OBJ_ATTR, mmx_dp_r8(s, 0x36u));
        boss_61_load_palette(s);
        return;
    }
    boss_61_barrage_flash(s);
}

void boss_61_barrage_fire_2(MmxState *s) {
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        prng_next(s);
        uint8_t idx = (uint8_t)((s->a & 0x0Fu) + mmx_dp_r8(s, 0x3Au));
        uint8_t st = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD613u + idx));
        mmx_dp_w8(s, 0x03u, st);
        if (st == 0x06u) {
            uint8_t next = (uint8_t)(mmx_dp_r8(s, 0x3Au) + 0x10u);
            if (next >= 0x30u) {
                next = 0x20u;
            }
            mmx_dp_w8(s, 0x3Au, next);
        } else {
            mmx_dp_w8(s, 0x3Au, 0x00u);
        }
    }
}

void boss_61_barrage_cooldown(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x0Eu);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
    mmx_wram_w8(s, 0x1F41u, 0x00u);
}

void boss_61_barrage_end(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_Y_POS) <= 0x0230u) {
        mmx_dp_w16(s, OBJ_Y_POS, 0x0230u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_wram_w8(s, 0x1F41u, 0x08u);
        return;
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void boss_61_sub_barrage_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: boss_61_barrage_init(s); break;
    case 0x02u: boss_61_barrage_aim(s); break;
    case 0x04u: boss_61_barrage_wait(s); break;
    case 0x06u: boss_61_barrage_prep(s); break;
    case 0x08u: boss_61_barrage_fire_1(s); break;
    case 0x0Au: boss_61_barrage_fire_2(s); break;
    case 0x0Cu: boss_61_barrage_cooldown(s); break;
    case 0x0Eu: boss_61_barrage_end(s); break;
    default: break;
    }
}

void boss_61_state_active(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_PLAYER_HEALTH) == 0x80u) {
        s->y = 0x019Cu;
        palette_load_set(s);
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: boss_61_sub_decide(s); break;
    case 0x02u: boss_61_sub_attack_a_dispatch(s); break;
    case 0x04u: boss_61_sub_attack_b_dispatch(s); break;
    case 0x06u: boss_61_sub_recover(s); break;
    case 0x08u: boss_61_sub_reposition(s); break;
    case 0x0Au: boss_61_sub_attack_c_dispatch(s); break;
    case 0x0Cu: boss_61_sub_barrage_dispatch(s); break;
    case 0x0Eu: boss_61_sub_dash_dispatch(s); break;
    case 0x10u: boss_61_sub_intro_freeze(s); break;
    default: break;
    }
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    object_solid_push_player(s);
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        enemy_test_player_shots(s);
        if (!s->z) {
            if (s->n) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x10u);
                mmx_dp_w8(s, 0x03u, 0x00u);
                s->a = (s->a & 0xFF00u) | 0x13u;
                apu_queue_sound_at_object_long(s);
                object_update_visibility(s);
                return;
            }
            mmx_dp_w8(s, 0x3Cu, 0x02u);
        }
        enemy_contact_damage(s);
    }
    boss_61_hit_flash_step(s);
    if ((mmx_dp_r8(s, 0x34u) & 0x40u) == 0u) {
        object_collide_terrain(s);
    }
    object_update_visibility(s);
}

void boss_61_defeat_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    s->y = 0x02u;
    s->a = (s->a & 0xFF00u) | 0xF6u;
    apu_queue_command_long(s);
    mmx_wram_w8(s, 0x0BB9u, (uint8_t)(mmx_wram_r8(s, 0x0BB9u) | 0x30u));
    mmx_dp_w8(s, 0x33u, 0xFFu);
    boss_61_load_palette(s);
    mmx_dp_w8(s, OBJ_ATTR, mmx_dp_r8(s, 0x36u));
    s->a = (s->a & 0xFF00u) | 0x0Au;
    object_anim_start(s);
    object_update_visibility(s);
}

void boss_61_defeat_shake(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x1Fu) == 0u) {
        s->a = (s->a & 0xFF00u) | 0x20u;
        camera_shake_y_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFF0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x001Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x03u);
    object_update_visibility(s);
    object_spawn_effect_random(s);
}

void boss_61_defeat_clear_table(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    for (uint16_t i = 0u; i < 7u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD526u + i)));
    }
    for (uint16_t i = 0u; i < 10u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD52Du + i)));
    }
    table_7fd000_clear(s);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x3Fu);
    mmx_wram_w8(s, WRAM_COLDATA_RED, 0x00u);
    mmx_dp_w8(s, 0x3Du, 0x01u);
    table_7fd000_spread_from_middle(s);
    mmx_dp_w8(s, 0x33u, 0xC0u);
    object_update_visibility(s);
}

void boss_61_defeat_explode(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        uint8_t d = mmx_dp_r8(s, 0x3Du);
        if (d != 0x1Fu) {
            mmx_dp_w8(s, 0x3Du, (uint8_t)(d + 1u));
        }
    }
    if (mmx_dp_r8(s, 0x33u) == 0xB0u) {
        s->a = (s->a & 0xFF00u) | 0x21u;
        apu_queue_sound_at_object_long(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_wram_w8(s, WRAM_COLDATA_RED, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x1Fu);
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x00u);
        mmx_wram_w8(s, 0x1F3Fu, (uint8_t)(mmx_wram_r8(s, 0x1F3Fu) + 1u));
        return;
    }
    if (t >= 0xB0u) {
        table_7fd000_spread_from_middle(s);
    } else {
        table_7fd000_spread_8_from_middle(s);
    }
    object_update_visibility(s);
}

void boss_61_defeat_fade_exit(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        return;
    }
    mmx_wram_w8(s, WRAM_COLDATA_RED, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_RED) - 1u));
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_GREEN) - 1u));
    uint8_t b = (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_BLUE) - 1u);
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, b);
    if (b == 0u) {
        mmx_wram_w8(s, WRAM_STAGE_EXIT, 0x01u);
        mmx_wram_w8(s, WRAM_SIGMA_PROGRESS, 0x03u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    }
}

void boss_61_defeat_done(MmxState *s) {
    object_delete_keep_record(s);
}

void boss_61_state_defeat_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: boss_61_defeat_init(s); break;
    case 0x02u: boss_61_defeat_shake(s); break;
    case 0x04u: boss_61_defeat_clear_table(s); break;
    case 0x06u: boss_61_defeat_explode(s); break;
    case 0x08u: boss_61_defeat_fade_exit(s); break;
    case 0x0Au: boss_61_defeat_done(s); break;
    default: break;
    }
}

void boss_61(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: boss_61_state_init(s); break;
    case 0x02u: boss_61_state_active(s); break;
    case 0x04u: boss_61_state_defeat_dispatch(s); break;
    default: break;
    }
}

void enemy_shot_2a_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x26u, 0x08u);
    mmx_dp_w8(s, 0x27u, 0x08u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, OBJ_ATTR, 0xEBu);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    mmx_dp_w8(s, OBJ_ANIM, 0xA0u);
}

void enemy_shot_2a_sub_0(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x1Eu);
        mmx_dp_w16(s, OBJ_HITBOX, 0xD5A7u);
        s->a = (s->a & 0xFF00u) | 0x02u;
        object_anim_start(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) - 1u);
    mmx_dp_w8(s, OBJ_X_ACCEL, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        boss_61_spawn_shot_2a(s, 0x01u, 0x0000u);
        return;
    }
    object_anim_advance(s);
}

void enemy_shot_2a_sub_1(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x3Cu);
        s->a = (s->a & 0xFF00u) | 0x03u;
        object_anim_start(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) - 1u);
    mmx_dp_w8(s, OBJ_X_ACCEL, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_anim_advance(s);
}

void enemy_shot_2a_sub_2(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x1Eu);
        mmx_dp_w8(s, 0x30u, 0x1Eu);
        s->a = (s->a & 0xFF00u) | 0x04u;
        object_anim_start(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) - 1u);
    mmx_dp_w8(s, OBJ_X_ACCEL, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_shot_2a_sub_3(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x1Eu);
        s->a = (s->a & 0xFF00u) | 0x05u;
        object_anim_start(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) - 1u);
    mmx_dp_w8(s, OBJ_X_ACCEL, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_shot_2a_sub_4(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x1Eu);
        mmx_dp_w8(s, 0x30u, 0x00u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xD5ABu);
        s->a = (s->a & 0xFF00u) | 0x06u;
        object_anim_start(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) - 1u);
    mmx_dp_w8(s, OBJ_X_ACCEL, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_shot_2a_sub_5(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x1Eu);
        mmx_dp_w16(s, OBJ_HITBOX, 0xD5AFu);
        s->a = (s->a & 0xFF00u) | 0x07u;
        object_anim_start(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) - 1u);
    mmx_dp_w8(s, OBJ_X_ACCEL, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_shot_2a_sub_aim_y(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFA00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
        uint16_t dy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
        if ((dy & 0x8000u) == 0u) {
            mmx_dp_w16(s, OBJ_GRAVITY, (uint16_t)(dy >> 2));
        }
        s->a = (s->a & 0xFF00u) | 0x44u;
        apu_queue_sound_at_object_long(s);
        return;
    }
    if (mmx_dp_r16(s, OBJ_X_POS) <= 0x1100u) {
        mmx_dp_w16(s, OBJ_X_POS, 0x1100u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Eu);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    object_apply_accel_up_left(s);
    object_anim_advance(s);
}

void enemy_shot_2a_sub_finish(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        s->a = (s->a & 0xFF00u) | 0x05u;
        object_anim_start(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_anim_advance(s);
}

void enemy_shot_2a_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_shot_2a_sub_0(s); break;
    case 0x02u: enemy_shot_2a_sub_1(s); break;
    case 0x04u: enemy_shot_2a_sub_2(s); break;
    case 0x06u: enemy_shot_2a_sub_3(s); break;
    case 0x08u: enemy_shot_2a_sub_4(s); break;
    case 0x0Au: enemy_shot_2a_sub_5(s); break;
    case 0x0Cu: enemy_shot_2a_sub_aim_y(s); break;
    case 0x0Eu: enemy_shot_2a_sub_finish(s); break;
    default: break;
    }
    if (mmx_wram_r8(s, 0x1F42u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_shot_2a_state_delete(MmxState *s) {
    object_delete_clear_2c(s);
}

void enemy_shot_type_2a(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_shot_2a_state_init(s); break;
    case 0x02u: enemy_shot_2a_state_active(s); break;
    case 0x04u: enemy_shot_2a_state_delete(s); break;
    default: break;
    }
}
