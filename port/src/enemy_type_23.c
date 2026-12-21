#include "mmx_routines.h"

static void enemy_23_play_rumble(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x0Fu) == 0u) {
        s->a = 0x35u;
        apu_queue_sound_at_object_long(s);
    }
}

void enemy_23_set_speed_from_path(MmxState *s) {
    uint8_t idx = mmx_dp_r8(s, 0x38u);
    uint16_t b = mmx_rom_r8(s, 0x06u, (uint16_t)(0xCC62u + idx));
    if ((b & 0x0080u) != 0u) {
        s->a = b;
        s->z = false;
        return;
    }
    uint16_t off = (uint16_t)(b << 2);
    uint16_t vx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + off));
    vx = (uint16_t)(((int16_t)vx) >> 1);
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    uint16_t vy = mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + off));
    vy = (uint16_t)(((int16_t)vy) >> 1);
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    s->a = 0x0000u;
    s->z = true;
}

void enemy_23_record_trail(MmxState *s) {
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    if (ox == mmx_dp_r16(s, OBJ_PREV_X) && oy == mmx_dp_r16(s, OBJ_PREV_Y)) {
        return;
    }
    uint16_t pos = mmx_dp_r16(s, 0x34u);
    mmx_wram_w16(s, 0x1D200u + pos, ox);
    mmx_wram_w16(s, 0x1D202u + pos, oy);
    mmx_wram_w8(s, 0x1D204u + pos, (uint8_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) | mmx_dp_r8(s, 0x33u)));
    mmx_dp_w16(s, 0x34u, (uint16_t)((pos + 5u) & 0x03FFu));
}

void enemy_23_spawn_enemies_24_25(MmxState *s) {
    for (uint8_t y = 0u; y < 6u; y++) {
        enemy_table_find_free(s);
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x24u);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)(y << 1));
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
    enemy_table_find_free(s);
    uint16_t tail = s->x;
    mmx_wram_w8(s, tail + 0x00u, (uint8_t)(mmx_wram_r8(s, tail + 0x00u) + 1u));
    mmx_wram_w8(s, tail + 0x0Au, 0x25u);
    mmx_dp_w16(s, 0x3Au, tail);
    mmx_wram_w16(s, tail + 0x0Cu, s->dp);
    mmx_wram_w16(s, tail + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, tail + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
}

void enemy_23_reset_trail(MmxState *s) {
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    for (int32_t x = 0x0400; x >= 0; x -= 5) {
        mmx_wram_w16(s, 0x1D200u + (uint32_t)x, ox);
        mmx_wram_w16(s, 0x1D202u + (uint32_t)x, oy);
        mmx_wram_w8(s, 0x1D204u + (uint32_t)x, 0x00u);
    }
}

void enemy_23_spawn_obj_1928_1a(MmxState *s) {
    obj_list_1928_find_free(s);
    uint16_t slot = s->x;
    mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
    mmx_wram_w8(s, slot + 0x0Au, 0x1Au);
    mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 46u) | mmx_dp_r8(s, 0x33u)));
    mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
    mmx_wram_w8(s, slot + 0x17u, (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu));
    mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
}

void enemy_23_spawn_obj_1d08_12(MmxState *s) {
    obj_list_1d08_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x12u);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + mmx_wram_r16(s, WRAM_SCRATCH)));
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        mmx_wram_w16(s, slot + 0x05u, ox);
        s->a = ox;
    }
}

void enemy_23_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x18u);
    obj_list_1928_collect_same_type(s);
    if ((s->y & 0xFFu) != 0u) {
        uint16_t slot = mmx_wram_r16(s, WRAM_SCRATCH);
        mmx_wram_w16(s, slot + 0x00u, 0x0000u);
        mmx_wram_w16(s, slot + 0x02u, 0x0000u);
    }
    mmx_dp_w8(s, OBJ_TYPE, 0x23u);
    mmx_dp_w8(s, 0x27u, 0x48u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x28u, 0x06u);
    mmx_dp_w8(s, 0x33u, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
    mmx_dp_w8(s, 0x3Eu, 0x00u);
    mmx_dp_w16(s, 0x34u, 0x0000u);
    mmx_wram_w16(s, 0x1D700u, mmx_wram_r16(s, 0x1E5Eu));
    mmx_wram_w16(s, 0x1D702u, mmx_wram_r16(s, 0x1E60u));
    mmx_wram_w16(s, 0x1D704u, mmx_wram_r16(s, 0x1E68u));
    mmx_wram_w16(s, 0x1D706u, mmx_wram_r16(s, 0x1E6Eu));
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    uint16_t idx = (uint16_t)((uint16_t)p << 1);
    mmx_dp_w16(s, OBJ_X_POS, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCCA2u + idx)));
    mmx_wram_w16(s, 0x1E5Eu, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCCA6u + idx)));
    mmx_wram_w16(s, 0x1E60u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCCAAu + idx)));
    mmx_wram_w16(s, 0x1E68u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCCAEu + idx)));
    mmx_wram_w16(s, 0x1E6Eu, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCCB2u + idx)));
    mmx_dp_w16(s, OBJ_HITBOX, 0xCC30u);
    if (p == 0u) {
        mmx_dp_w16(s, OBJ_SUB_STATE, 0x0006u);
        mmx_dp_w16(s, 0x03u, 0x0000u);
        mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
        mmx_dp_w16(s, OBJ_Y_POS, 0x02E0u);
        mmx_dp_w16(s, 0x39u, (uint16_t)(mmx_dp_r16(s, 0x39u) + 1u));
    }
    enemy_23_spawn_enemies_24_25(s);
    enemy_23_reset_trail(s);
}

void enemy_23_rise_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE80u);
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0010u);
    enemy_23_spawn_obj_1d08_12(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
    object_anim_start(s);
}

void enemy_23_rise_climb(MmxState *s) {
    uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, OBJ_PARAM) << 1);
    if (mmx_dp_r16(s, OBJ_Y_POS) >= mmx_rom_r16(s, 0x06u, (uint16_t)(0xCCBEu + idx))) {
        mmx_dp_w8(s, 0x36u, 0xC8u);
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
    enemy_23_play_rumble(s);
}

void enemy_23_rise_hover(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
    mmx_dp_w8(s, 0x36u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)));
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
    enemy_23_play_rumble(s);
}

void enemy_23_sub_rise_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_23_rise_init(s); break;
        case 0x02u: enemy_23_rise_climb(s); break;
        case 0x04u: enemy_23_rise_hover(s); break;
        default: break;
    }
}

void enemy_23_dive_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    prng_next(s);
    uint16_t ox = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0080u);
    mmx_dp_w16(s, OBJ_X_POS, ox);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
    uint16_t mid = (uint16_t)((uint16_t)(mmx_wram_r16(s, 0x1E56u) + mmx_wram_r16(s, 0x1E58u) + 0x0100u) >> 1);
    mmx_wram_w16(s, WRAM_SCRATCH, mid);
    if (mid >= ox) {
        mmx_dp_w8(s, 0x33u, 0x40u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0162u);
    } else {
        mmx_dp_w8(s, 0x33u, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFE9Eu);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0xE0u);
    s->a = (uint16_t)(mid & 0xFF00u);
    object_anim_start(s);
}

void enemy_23_dive_enter_water(MmxState *s) {
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) == 0x0Du) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x36u, 0x3Cu);
        mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE8u);
        enemy_23_spawn_obj_1d08_12(s);
    }
    object_apply_speed_y(s);
    enemy_23_play_rumble(s);
}

void enemy_23_dive_pause(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
    mmx_dp_w8(s, 0x36u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x36u, 0x78u);
    }
    enemy_23_play_rumble(s);
}

void enemy_23_dive_move(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
    mmx_dp_w8(s, 0x36u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x39u, 0x00u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_apply_speed(s);
    enemy_23_play_rumble(s);
}

void enemy_23_sub_dive_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_23_dive_init(s); break;
        case 0x02u: enemy_23_dive_enter_water(s); break;
        case 0x04u: enemy_23_dive_pause(s); break;
        case 0x06u: enemy_23_dive_move(s); break;
        default: break;
    }
}

void enemy_23_sweep_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0xFE80u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    s->a = 0xFE00u;
    object_anim_start(s);
}

void enemy_23_sweep_wait(MmxState *s) {
    mmx_dp_w8(s, 0x36u, 0x3Cu);
    mmx_dp_w8(s, 0x03u, 0x04u);
}

void enemy_23_sweep_move(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
    mmx_dp_w8(s, 0x36u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_apply_speed_x(s);
}

void enemy_23_sub_sweep_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_23_sweep_init(s); break;
        case 0x02u: enemy_23_sweep_wait(s); break;
        case 0x04u: enemy_23_sweep_move(s); break;
        default: break;
    }
}

void enemy_23_sub_charge_player(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x36u, 0xC8u);
        mmx_dp_w8(s, 0x37u, 0x00u);
        object_angle_to_player(s);
        uint8_t a = (uint8_t)(s->a & 0xFFu);
        uint8_t x = a;
        if ((mmx_dp_r8(s, 0x33u) & 0x40u) != 0u) {
            if (a < 0x06u) {
                x = 0x06u;
            }
            if (a >= 0x0Bu) {
                if (a >= 0x18u) {
                    x = 0x06u;
                } else {
                    x = 0x0Au;
                }
            }
            if (a == 0x08u) {
                x = (mmx_wram_r16(s, WRAM_PLAYER_Y_POS) >= mmx_dp_r16(s, OBJ_Y_POS)) ? 0x09u : 0x07u;
            }
            uint8_t off = (uint8_t)((x << 2) & 0xFFu);
            mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCC22u + off)));
            uint16_t vy = mmx_rom_r16(s, 0x06u, (uint16_t)(0xCC24u + off));
            mmx_dp_w16(s, OBJ_Y_SPEED, vy);
            s->a = (uint16_t)(vy & 0xFF00u);
            object_anim_start(s);
            return;
        }
        if (a < 0x16u) {
            x = (a < 0x08u) ? 0x1Au : 0x16u;
        }
        if (a >= 0x1Bu) {
            x = 0x1Au;
        }
        if (a == 0x18u) {
            x = (mmx_wram_r16(s, WRAM_PLAYER_Y_POS) < mmx_dp_r16(s, OBJ_Y_POS)) ? 0x19u : 0x17u;
        }
        uint8_t off = (uint8_t)((x << 2) & 0xFFu);
        mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCBF6u + off)));
        uint16_t vy = mmx_rom_r16(s, 0x06u, (uint16_t)(0xCBF8u + off));
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        s->a = (uint16_t)(vy & 0xFF00u);
        object_anim_start(s);
        return;
    }
    uint16_t lead = ((mmx_dp_r8(s, 0x33u) & 0x40u) != 0u) ? 0x0060u : 0xFFA0u;
    uint16_t tx = (uint16_t)(lead + mmx_dp_r16(s, OBJ_X_POS));
    if (tx < mmx_wram_r16(s, 0x1E56u) || (uint16_t)(tx - 0x0100u) >= mmx_wram_r16(s, 0x1E58u)) {
        mmx_dp_w8(s, 0x3Eu, (uint8_t)(mmx_dp_r8(s, 0x3Eu) + 1u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    uint16_t t = (uint16_t)(mmx_dp_r16(s, 0x36u) - 1u);
    mmx_dp_w16(s, 0x36u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        uint16_t ty = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFB0u);
        if (ty < mmx_wram_r16(s, 0x1E5Au)) {
            uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
            if ((vy & 0x8000u) == 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(0u - vy));
            }
        } else if (ty >= mmx_wram_r16(s, 0x1E5Cu)) {
            uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
            if ((vy & 0x8000u) != 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(0u - vy));
            }
        }
    }
    object_apply_speed(s);
    if ((mmx_dp_r8(s, 0x27u) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x3Du, 0x08u);
        s->a = 0x36u;
        apu_queue_sound_at_object_long(s);
        s->a = 0x08u;
        object_anim_start(s);
    }
    uint8_t d = mmx_dp_r8(s, 0x3Du);
    if (d != 0u) {
        d = (uint8_t)(d - 1u);
        mmx_dp_w8(s, 0x3Du, d);
        if (d == 0u) {
            s->a = 0x00u;
            object_anim_start(s);
        }
    }
}

void enemy_23_sub_follow_path(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) != 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
        mmx_dp_w8(s, 0x36u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x36u, 0x08u);
            mmx_dp_w8(s, 0x38u, (uint8_t)(mmx_dp_r8(s, 0x38u) + 1u));
            enemy_23_set_speed_from_path(s);
            if (!s->z) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
                mmx_dp_w8(s, 0x03u, 0x00u);
                mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) ^ 0x40u));
                s->a = 0x00u;
                object_anim_start(s);
                return;
            }
        }
        object_apply_speed(s);
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x01u);
    uint8_t dir = (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x40u : 0x00u;
    if (dir == mmx_dp_r8(s, 0x33u)) {
        dir ^= 0x40u;
        uint8_t f = mmx_dp_r8(s, 0x3Eu);
        mmx_dp_w8(s, 0x3Eu, 0x00u);
        if (f == 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            return;
        }
    }
    uint16_t idx = (uint16_t)((uint16_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x7Fu) << 1);
    uint16_t s0 = mmx_rom_r16(s, 0x06u, (uint16_t)(0xCCB6u + idx));
    uint16_t s2 = mmx_rom_r16(s, 0x06u, (uint16_t)(0xCCBAu + idx));
    if (mmx_dp_r8(s, 0x27u) >= 0x24u) {
        s2 = 0x7F00u;
    }
    mmx_wram_w16(s, WRAM_SCRATCH, s0);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, s2);
    uint8_t y = (dir == 0x40u) ? 0x00u : 0x20u;
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    if (oy >= mmx_wram_r16(s, WRAM_PLAYER_Y_POS) && oy >= s0) {
        y = (uint8_t)(y + 0x10u);
    }
    if ((y == 0x00u || y == 0x20u) && oy >= s2) {
        y = (uint8_t)(y + 0x10u);
    }
    mmx_dp_w8(s, 0x38u, y);
    enemy_23_set_speed_from_path(s);
    mmx_dp_w8(s, 0x36u, 0x08u);
    s->a = 0x00u;
    object_anim_start(s);
}

void enemy_23_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_23_sub_sweep_dispatch(s); break;
        case 0x02u: enemy_23_sub_charge_player(s); break;
        case 0x04u: enemy_23_sub_follow_path(s); break;
        case 0x06u: enemy_23_sub_rise_dispatch(s); break;
        case 0x08u: enemy_23_sub_dive_dispatch(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, 0x39u) == 0u) {
        object_collide_terrain(s);
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
            if (mmx_dp_r8(s, OBJ_PARAM) == 0u && mmx_dp_r8(s, 0x27u) >= 0x24u) {
                mmx_dp_w8(s, 0x39u, (uint8_t)(mmx_dp_r8(s, 0x39u) + 1u));
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
                mmx_dp_w8(s, 0x03u, 0x00u);
            } else {
                mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)));
            }
        }
    }
    enemy_23_record_trail(s);
    if (mmx_dp_r8(s, OBJ_VERTICAL_TILE) == 0x0Eu) {
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)));
    }
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 46u));
    enemy_test_player_shots(s);
    uint8_t hit = (uint8_t)(s->a & 0xFFu);
    if (hit != 0u) {
        mmx_dp_w8(s, 0x3Cu, (uint8_t)(mmx_dp_r8(s, 0x3Cu) + 1u));
        uint16_t tail = mmx_dp_r16(s, 0x3Au);
        mmx_wram_w8(s, tail + 0x3Cu, hit);
        mmx_wram_w8(s, tail + 0x27u, mmx_dp_r8(s, 0x27u));
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, 0x33u)));
            object_update_visibility(s);
            return;
        }
    }
    if (mmx_dp_r8(s, 0x3Cu) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
    }
    enemy_contact_damage(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, 0x33u)));
    object_update_visibility(s);
}

void enemy_23_die_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    enemy_23_spawn_obj_1928_1a(s);
    object_spawn_effect_here(s);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0xF0u);
    mmx_dp_w8(s, 0x36u, 0x78u);
}

void enemy_23_die_bounce(MmxState *s) {
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) == 0x0Eu) {
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)));
    }
    object_apply_speed(s);
    enemy_23_record_trail(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
    mmx_dp_w8(s, 0x36u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
}

void enemy_23_die_finish(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x25u);
    enemy_table_collect_same_type(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x23u);
    if ((s->y & 0xFFu) == 0u) {
        mmx_wram_w16(s, 0x1E5Eu, mmx_wram_r16(s, 0x1D700u));
        mmx_wram_w16(s, 0x1E60u, mmx_wram_r16(s, 0x1D702u));
        mmx_wram_w16(s, 0x1E68u, mmx_wram_r16(s, 0x1D704u));
        mmx_wram_w16(s, 0x1E6Eu, mmx_wram_r16(s, 0x1D706u));
        object_delete_keep_record(s);
    }
}

void enemy_23_state_die_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_23_die_init(s); break;
        case 0x02u: enemy_23_die_bounce(s); break;
        case 0x04u: enemy_23_die_finish(s); break;
        default: break;
    }
}

void enemy_type_23(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_23_state_init(s); break;
        case 0x02u: enemy_23_state_active(s); break;
        case 0x04u: enemy_23_state_die_dispatch(s); break;
        default: break;
    }
}
