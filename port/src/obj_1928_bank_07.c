#include "mmx_routines.h"

static void effect_light_window_spawn_child(MmxState *s, uint8_t param) {
    mmx_wram_w8(s, WRAM_SCRATCH + 0u, param);
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x2Eu);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), mmx_wram_r8(s, WRAM_SCRATCH + 0u));
        mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, slot);
    }
}

void effect_light_window_beam_tier_1(MmxState *s) {
    effect_light_window_spawn_child(s, 0x04u);
}

void effect_light_window_beam_tier_2(MmxState *s) {
    effect_light_window_spawn_child(s, 0x06u);
}

void effect_light_window_beam_tier_3(MmxState *s) {
    effect_light_window_spawn_child(s, 0x08u);
}

void effect_light_window_beam_close_parent(MmxState *s) {
    uint16_t child = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_wram_w8(s, (uint32_t)(child + OBJ_STATE), 0x06u);
}

void effect_light_window_clear_window(MmxState *s) {
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x00u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x00u);
    uint8_t mask;
    if (mmx_dp_r8(s, 0x10u) & 0x40u) {
        mmx_wram_w8(s, 0x0AA1u, 0x00u);
        mmx_wram_w8(s, 0x0AA8u, 0x00u);
        mask = 0x40u;
    } else {
        mmx_wram_w8(s, 0x0AAFu, 0x00u);
        mmx_wram_w8(s, 0x0AB6u, 0x00u);
        mask = 0x80u;
    }
    mmx_wram_w8(s, 0x00C8u, (uint8_t)(mmx_wram_r8(s, 0x00C8u) & (uint8_t)~mask));
    mmx_reg_w8(s, HW_WOBJSEL, mmx_wram_r8(s, 0x00C8u));
    mmx_wram_w8(s, 0x1F2Cu, (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) & (uint8_t)~mmx_dp_r8(s, 0x10u)));
}

void effect_light_window_state_init(MmxState *s) {
    obj_list_1928_collect_same_type(s);
    uint8_t cnt = (uint8_t)(s->y & 0xFFu);
    if (cnt != 0u) {
        uint8_t my_param = mmx_dp_r8(s, OBJ_PARAM);
        for (int16_t y = (int16_t)cnt - 2; y >= 0; y -= 2) {
            uint16_t other = mmx_wram_r16(s, (uint32_t)y);
            if (mmx_wram_r8(s, (uint32_t)(other + OBJ_PARAM)) == my_param) {
                object_delete(s);
                return;
            }
        }
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    uint8_t slot_bit;
    if ((mmx_wram_r8(s, 0x1F2Cu) & 0x40u) == 0u) {
        for (uint32_t i = 0; i < 14u; i++) {
            mmx_wram_w8(s, 0x0AA1u + i, mmx_rom_r8(s, 0x86u, (uint16_t)(0xE1F5u + i)));
        }
        slot_bit = 0x40u;
    } else {
        for (uint32_t i = 0; i < 14u; i++) {
            mmx_wram_w8(s, 0x0AAFu + i, mmx_rom_r8(s, 0x86u, (uint16_t)(0xE203u + i)));
        }
        slot_bit = 0x80u;
    }
    mmx_dp_w8(s, 0x10u, slot_bit);
    mmx_wram_w8(s, 0x1F2Cu, (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) | slot_bit));
    mmx_wram_w8(s, 0x00C6u, 0x00u);
    mmx_reg_w8(s, HW_W12SEL, 0x00u);
    mmx_wram_w8(s, 0x00C7u, 0x00u);
    mmx_reg_w8(s, HW_W34SEL, 0x00u);
    uint8_t wobjsel = (slot_bit & 0x40u) ? 0x80u : 0x20u;
    mmx_wram_w8(s, 0x00C8u, (uint8_t)(mmx_wram_r8(s, 0x00C8u) | wobjsel));
    mmx_reg_w8(s, HW_WOBJSEL, mmx_wram_r8(s, 0x00C8u));
    mmx_reg_w8(s, HW_WBGLOG, 0x00u);
    mmx_reg_w8(s, HW_WOBJLOG, 0x00u);
}

void effect_light_window_state_setup_layers(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x13u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x10u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x12u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x41u);
}

void effect_light_window_state_active(MmxState *s) {
    uint8_t x = mmx_dp_r8(s, OBJ_PARAM);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t lo = mmx_rom_r16(s, s->db, (uint16_t)(0xE241u + x));
    uint16_t hi = mmx_rom_r16(s, s->db, (uint16_t)(0xE24Du + x));
    if (px < lo || px >= hi) {
        effect_light_window_clear_window(s);
        object_delete(s);
    }
}

void effect_light_window_state_delete(MmxState *s) {
    effect_light_window_clear_window(s);
    object_delete_keep_record(s);
}

void effect_light_window_build_window_hdma(MmxState *s) {
    uint16_t x = (mmx_dp_r8(s, 0x10u) & 0x40u) ? 0x00u : 0x16u;
    uint16_t y = (mmx_dp_r8(s, 0x10u) & 0x40u) ? 0x0Bu : 0x21u;
    uint16_t left = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 4u) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    if (left & 0x8000u) {
        left = 0x0000u;
    }
    if (left >= 0x0100u) {
        mmx_wram_w8(s, 0x0B22u + x, 0x00u);
        mmx_wram_w8(s, 0x0B22u + y, 0x00u);
        return;
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 14u, left);
    uint16_t right = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 6u) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    if (right & 0x8000u) {
        mmx_wram_w8(s, 0x0B22u + x, 0x00u);
        mmx_wram_w8(s, 0x0B22u + y, 0x00u);
        return;
    }
    if (right >= 0x0100u) {
        right = 0x00FFu;
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 12u, right);

    uint16_t top16 = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 0u) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    uint8_t top = (top16 & 0x8000u) ? 0x01u : (uint8_t)(top16 & 0xFFu);
    mmx_wram_w8(s, WRAM_SCRATCH + 10u, top);
    uint8_t rem = top;
    if (rem >= 0x7Fu) {
        if (rem >= 0xE0u) {
            rem = 0xE0u;
        }
        rem = (uint8_t)(rem - 0x7Fu);
        mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
        mmx_wram_w8(s, 0x0B22u + y, 0x7Fu);
        mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
        mmx_wram_w8(s, 0x0B23u + y, 0x00u);
        x += 2u;
        y += 2u;
    }
    mmx_wram_w8(s, 0x0B22u + x, rem);
    mmx_wram_w8(s, 0x0B22u + y, rem);
    mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
    mmx_wram_w8(s, 0x0B23u + y, 0x00u);
    x += 2u;
    y += 2u;

    if (mmx_wram_r8(s, WRAM_SCRATCH + 10u) < 0xE0u) {
        uint16_t bot16 = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 2u) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
        if ((bot16 & 0x8000u) == 0u) {
            uint8_t bot = (uint8_t)(bot16 & 0xFFu);
            if (bot >= 0xE0u) {
                bot = 0xE0u;
            }
            uint8_t cur = mmx_wram_r8(s, WRAM_SCRATCH + 10u);
            uint8_t h = (uint8_t)(bot - cur);
            mmx_wram_w8(s, 0x0B22u + x, h);
            mmx_wram_w8(s, 0x0B22u + y, h);
            cur = (uint8_t)(h + cur);
            mmx_wram_w8(s, WRAM_SCRATCH + 10u, cur);
            mmx_wram_w8(s, 0x0B23u + x, mmx_wram_r8(s, WRAM_SCRATCH + 14u));
            mmx_wram_w8(s, 0x0B23u + y, mmx_wram_r8(s, WRAM_SCRATCH + 12u));
            x += 2u;
            y += 2u;
            if (cur < 0xE0u) {
                uint8_t tail = (uint8_t)(0xE0u - cur);
                if (tail >= 0x7Fu) {
                    tail = (uint8_t)(tail - 0x7Fu);
                    mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
                    mmx_wram_w8(s, 0x0B22u + y, 0x7Fu);
                    mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
                    mmx_wram_w8(s, 0x0B23u + y, 0x00u);
                    x += 2u;
                    y += 2u;
                }
                mmx_wram_w8(s, 0x0B22u + x, tail);
                mmx_wram_w8(s, 0x0B22u + y, tail);
                mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
                mmx_wram_w8(s, 0x0B23u + y, 0x00u);
                x += 2u;
                y += 2u;
            }
        }
    }
    mmx_wram_w8(s, 0x0B22u + x, 0x00u);
    mmx_wram_w8(s, 0x0B22u + y, 0x00u);
}

void effect_light_window_find_player_band(MmxState *s) {
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    uint8_t x = 0u;
    while (x != 0x0Au) {
        if (py < mmx_rom_r16(s, s->db, (uint16_t)(0xE259u + x))) {
            break;
        }
        x = (uint8_t)(x + 2u);
    }
    mmx_dp_w8(s, OBJ_X_SUB, x);
    s->x = (uint16_t)((s->x & 0xFF00u) | x);
}

void effect_light_window(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PARAM) & 0x80u) {
        if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= 0x0400u) {
            return;
        }
        if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x01u);
            mmx_dp_w8(s, OBJ_X_SUB, 0xFFu);
        }
        uint8_t prev = mmx_dp_r8(s, OBJ_X_SUB);
        mmx_dp_w8(s, OBJ_X_POS, prev);
        effect_light_window_find_player_band(s);
        uint8_t band = (uint8_t)(s->x & 0xFFu);
        if (band != prev) {
            switch (band) {
                case 0x00u: effect_light_window_beam_close_parent(s); break;
                case 0x02u: effect_light_window_beam_tier_1(s); break;
                case 0x04u: effect_light_window_beam_close_parent(s); break;
                case 0x06u: effect_light_window_beam_tier_2(s); break;
                case 0x08u: effect_light_window_beam_close_parent(s); break;
                case 0x0Au: effect_light_window_beam_tier_3(s); break;
                default: break;
            }
        }
        return;
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: effect_light_window_state_init(s); break;
        case 0x02u: effect_light_window_state_setup_layers(s); break;
        case 0x04u: effect_light_window_state_active(s); break;
        case 0x06u: effect_light_window_state_delete(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, mmx_rom_r16(s, s->db, (uint16_t)(0xE211u + p)));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_rom_r16(s, s->db, (uint16_t)(0xE21Du + p)));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, mmx_rom_r16(s, s->db, (uint16_t)(0xE229u + p)));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, mmx_rom_r16(s, s->db, (uint16_t)(0xE235u + p)));
    effect_light_window_build_window_hdma(s);
}

void effect_kuwanger_afterimage(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 105u));
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 105u) + 2u));
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
        mmx_dp_w8(s, OBJ_PARAM, 0x00u);
        mmx_dp_w8(s, OBJ_ANIM, 0x75u);
        uint8_t flip = (uint8_t)(mmx_wram_r8(s, (uint32_t)(parent + OBJ_ATTR)) & 0x40u);
        dp_set_bits(s, OBJ_ATTR, flip);
        mmx_dp_w16(s, OBJ_X_SPEED, flip ? 0xFFF0u : 0x0010u);
        mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)));
    }
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) + 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p < 0x04u) {
        return;
    }
    uint16_t dx = mmx_dp_r16(s, OBJ_X_SPEED);
    if (p & 1u) {
        dx = (uint16_t)(dx << 1);
    }
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(dx + mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS))));
    mmx_dp_w8(s, OBJ_FRAME, mmx_wram_r8(s, (uint32_t)(parent + OBJ_FRAME)));
    if (mmx_wram_r8(s, (uint32_t)(parent + 0x36u)) != 0u) {
        object_update_visibility(s);
    } else {
        object_delete_keep_record(s);
    }
}

void effect_fire_plume_base_state_active(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
    mmx_dp_w8(s, 0x03u, t);
    if (t == 0u) {
        object_delete_keep_record(s);
    } else {
        object_anim_advance(s);
        object_update_visibility(s);
    }
}

void effect_fire_plume_base(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        uint8_t y = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) << 2);
        uint8_t gfx = mmx_rom_r8(s, s->db, (uint16_t)(0xE39Cu + y));
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + gfx));
        uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x70u) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR + gfx));
        mmx_dp_w8(s, OBJ_ATTR, attr);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, (uint8_t)(mmx_rom_r8(s, s->db, (uint16_t)(0xE39Fu + y)) & 0x0Fu));
        mmx_dp_w8(s, OBJ_ANIM, mmx_rom_r8(s, s->db, (uint16_t)(0xE39Du + y)));
        set_a8(s, mmx_rom_r8(s, s->db, (uint16_t)(0xE39Eu + y)));
        object_anim_start(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0x00u) {
        effect_fire_plume_base_state_active(s);
    }
}

void effect_smoke_emitter_spawn_spark(MmxState *s) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x39u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), 0x01u);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x80u);
    prng_next(s);
    uint16_t dx = s->a & 0x0007u;
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, dx);
    prng_next(s);
    uint16_t dy = s->a & 0x000Fu;
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, dy);
    if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
        dx = (uint16_t)(0u - dx);
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, dx);
    }
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + dx));
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + dy));
}

void effect_smoke_emitter_state_emit(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) != 0u) {
        uint16_t g = (uint16_t)(mmx_dp_r16(s, OBJ_GRAVITY) - 1u);
        mmx_dp_w16(s, OBJ_GRAVITY, g);
        if (g == 0u) {
            mmx_dp_w16(s, OBJ_GRAVITY, 1u);
        } else {
            uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
            mmx_dp_w8(s, 0x03u, t);
            if (t == 0u) {
                mmx_dp_w8(s, 0x03u, 0x08u);
                effect_smoke_emitter_spawn_spark(s);
            }
        }
    }
    if (mmx_wram_r8(s, 0x1F41u) != 0u) {
        object_delete_keep_record(s);
    } else {
        object_anim_advance(s);
        object_update_visibility(s);
    }
}

void effect_smoke_emitter_state_follow_parent(MmxState *s) {
    object_anim_advance(s);
    object_update_visibility(s);
    uint16_t parent = mmx_dp_r16(s, OBJ_GRAVITY);
    if (mmx_wram_r8(s, (uint32_t)(parent + OBJ_ACTIVE)) == 0u || mmx_wram_r8(s, (uint32_t)(parent + OBJ_TYPE)) != 0x1Eu) {
        object_delete_keep_record(s);
    }
}

void effect_smoke_emitter(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        if (mmx_dp_r8(s, OBJ_SUB_STATE) != 0x02u) {
            mmx_dp_w16(s, OBJ_GRAVITY, 0x0100u);
        }
        mmx_dp_w8(s, 0x03u, 0x10u);
        uint8_t y = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) << 2);
        uint8_t gfx = mmx_rom_r8(s, s->db, (uint16_t)(0xE3FAu + y));
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + gfx));
        uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x70u) | (mmx_wram_r8(s, WRAM_GFX_SET_ATTR + gfx) & 0x0Fu));
        mmx_dp_w8(s, OBJ_ATTR, attr);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, mmx_rom_r8(s, s->db, (uint16_t)(0xE3FDu + y)));
        mmx_dp_w8(s, OBJ_ANIM, mmx_rom_r8(s, s->db, (uint16_t)(0xE3FBu + y)));
        uint8_t hi = (mmx_dp_r8(s, OBJ_SUB_STATE) != 0x02u) ? 0x01u : (uint8_t)(s->a >> 8);
        s->a = (uint16_t)(((uint16_t)hi << 8) | mmx_rom_r8(s, s->db, (uint16_t)(0xE3FCu + y)));
        object_anim_start(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: effect_smoke_emitter_state_emit(s); break;
        case 0x02u: effect_smoke_emitter_state_follow_parent(s); break;
        default: break;
    }
}

void effect_smoke(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, 0x00u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x30u) | 0x04u));
        mmx_dp_w8(s, OBJ_ANIM, 0x17u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0xFFu);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x78u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        s->a = (uint16_t)((s->a & 0xFF00u) | (p & 0x7Fu));
        object_anim_start(s);
        if (p & 0x80u) {
            if (mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) != 0u) {
                dp_set_bits(s, OBJ_ATTR, 0x40u);
                mmx_dp_w16(s, OBJ_X_SPEED, 0xFF40u);
            } else {
                mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x40u));
                mmx_dp_w16(s, OBJ_X_SPEED, 0x00C0u);
            }
            mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
        }
    }
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u && mmx_dp_r8(s, OBJ_ANIM_TIMER) == 0x01u) {
            object_delete_keep_record(s);
        } else {
            object_update_visibility(s);
        }
        return;
    }
    object_apply_speed(s);
    uint16_t xspd = mmx_dp_r16(s, OBJ_X_SPEED);
    if (xspd & 0x8000u) {
        xspd = (uint16_t)(xspd + 0x0006u);
        if ((xspd & 0x8000u) == 0u) {
            object_delete_keep_record(s);
            return;
        }
    } else {
        xspd = (uint16_t)(xspd - 0x0006u);
        if (xspd & 0x8000u) {
            object_delete_keep_record(s);
            return;
        }
    }
    mmx_dp_w16(s, OBJ_X_SPEED, xspd);
    object_update_visibility(s);
}

void effect_screen_darkness_state_init(MmxState *s) {
    mmx_wram_w8(s, 0x00C6u, 0x00u);
    mmx_reg_w8(s, HW_W12SEL, 0x00u);
    mmx_wram_w8(s, 0x00C7u, 0x00u);
    mmx_reg_w8(s, HW_W34SEL, 0x00u);
    mmx_wram_w8(s, 0x00C8u, 0xA0u);
    mmx_reg_w8(s, HW_WOBJSEL, 0xA0u);
    mmx_reg_w8(s, HW_WBGLOG, 0x00u);
    mmx_reg_w8(s, HW_WOBJLOG, 0x00u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
    mmx_wram_w8(s, 0x00CEu, 0x00u);
    mmx_reg_w8(s, HW_TMW, 0x00u);
    mmx_wram_w8(s, 0x00CFu, 0x00u);
    mmx_reg_w8(s, HW_TSW, 0x00u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0xAFu);
    mmx_reg_w8(s, HW_CGADSUB, 0xAFu);
    mmx_wram_w8(s, WRAM_COLDATA_RED, 0x00u);
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x00u);
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x00u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, OBJ_ATTR, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    dp_inc8(s, 0x10u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x17u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    uint8_t x = mmx_dp_r8(s, OBJ_PARAM);
    if (mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 9u) & 0x40u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x1Fu);
        mmx_dp_w8(s, 0x03u, 0x0Fu);
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x60u);
        x = (uint8_t)(x + 0x08u);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xE40Au + x)));
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xE40Cu + x)));
}

void effect_screen_darkness_state_check_zone(MmxState *s) {
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if ((int16_t)(px - mmx_dp_r16(s, OBJ_X_SPEED)) >= 0 && (int16_t)(px - mmx_dp_r16(s, OBJ_Y_SPEED)) < 0) {
        if (mmx_dp_r8(s, OBJ_SPRITE_LIST) == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_GRAVITY, 0x02u);
        }
    } else {
        if (mmx_dp_r8(s, OBJ_SPRITE_LIST) != 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            mmx_dp_w8(s, OBJ_GRAVITY, 0x02u);
        }
    }
}

void effect_screen_darkness_state_fade_in(MmxState *s) {
    uint8_t g = (uint8_t)(mmx_dp_r8(s, OBJ_GRAVITY) - 1u);
    mmx_dp_w8(s, OBJ_GRAVITY, g);
    if (g != 0u) {
        return;
    }
    uint8_t cur = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) + 1u);
    mmx_dp_w8(s, OBJ_X_ACCEL, cur);
    uint8_t target = mmx_dp_r8(s, OBJ_SUB_STATE);
    if ((int8_t)(cur - target) >= 0) {
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x01u);
        mmx_dp_w8(s, OBJ_X_ACCEL, target);
        if (mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 9u) & 0x40u) {
            mmx_dp_w8(s, OBJ_STATE, 0x08u);
            mmx_dp_w8(s, OBJ_GRAVITY, 0x60u);
        } else {
            mmx_dp_w8(s, OBJ_STATE, 0x02u);
        }
        return;
    }
    mmx_wram_w8(s, WRAM_COLDATA_RED, cur);
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, cur);
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, cur);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x02u);
}

void effect_screen_darkness_state_fade_out(MmxState *s) {
    uint8_t g = (uint8_t)(mmx_dp_r8(s, OBJ_GRAVITY) - 1u);
    mmx_dp_w8(s, OBJ_GRAVITY, g);
    if (g != 0u) {
        return;
    }
    uint8_t cur = (uint8_t)(mmx_dp_r8(s, OBJ_X_ACCEL) - 1u);
    mmx_dp_w8(s, OBJ_X_ACCEL, cur);
    uint8_t target = mmx_dp_r8(s, 0x03u);
    if ((int8_t)(cur - target) < 0) {
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        mmx_dp_w8(s, OBJ_X_ACCEL, target);
        if (mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 9u) & 0x40u) {
            mmx_dp_w8(s, OBJ_STATE, 0x08u);
            mmx_dp_w8(s, OBJ_GRAVITY, 0x60u);
            mmx_dp_w8(s, 0x03u, 0x0Fu);
        } else {
            mmx_dp_w8(s, OBJ_STATE, 0x02u);
        }
        return;
    }
    mmx_wram_w8(s, WRAM_COLDATA_RED, cur);
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, cur);
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, cur);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x02u);
}

void effect_screen_darkness_state_hold(MmxState *s) {
    if (mmx_dp_r8(s, 0x10u) == 0u) {
        dp_dec8(s, OBJ_GRAVITY);
    }
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if ((int16_t)(px - mmx_dp_r16(s, OBJ_X_SPEED)) >= 0 && (int16_t)(px - mmx_dp_r16(s, OBJ_Y_SPEED)) < 0) {
        if (mmx_dp_r8(s, 0x10u) == 0u) {
            if (mmx_dp_r8(s, OBJ_GRAVITY) != 0u) {
                return;
            }
            mmx_dp_w8(s, OBJ_GRAVITY, 0x60u);
        }
        if (mmx_dp_r8(s, OBJ_SPRITE_LIST) == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, 0x10u, 0x00u);
        } else {
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
        }
        mmx_dp_w8(s, OBJ_GRAVITY, 0x02u);
    } else {
        mmx_dp_w8(s, 0x10u, 0x01u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x02u);
    }
}

void effect_screen_darkness_state_clear_tint(MmxState *s) {
    uint8_t cur = mmx_dp_r8(s, OBJ_X_ACCEL);
    if (cur != 0u) {
        cur = (uint8_t)(cur - 1u);
        mmx_dp_w8(s, OBJ_X_ACCEL, cur);
        mmx_wram_w8(s, WRAM_COLDATA_RED, cur);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, cur);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, cur);
    }
}

void effect_screen_darkness(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: effect_screen_darkness_state_init(s); break;
        case 0x02u: effect_screen_darkness_state_check_zone(s); break;
        case 0x04u: effect_screen_darkness_state_fade_in(s); break;
        case 0x06u: effect_screen_darkness_state_fade_out(s); break;
        case 0x08u: effect_screen_darkness_state_hold(s); break;
        case 0x0Au: effect_screen_darkness_state_clear_tint(s); break;
        default: break;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
    }
}
