#include "mmx_routines.h"

void enemy_37_build_window_table(MmxState *s) {
    uint16_t y = 0u;
    mmx_dp_w8(s, 0x3Fu, mmx_rom_r8(s, 0x06u, 0xD136u));
    uint16_t x = 0u;
    if (mmx_dp_r16(s, 0x39u) == 0u) {
        do {
            mmx_wram_w16(s, 0x1D000u + x, 0xFFFFu);
            mmx_wram_w16(s, 0x1D0FFu + x, 0x0000u);
            x = (uint16_t)(x + 2u);
        } while (x < mmx_dp_r16(s, 0x36u));
        if (((uint16_t)(x - 0x00E8u) & 0x8000u) == 0u) {
            return;
        }
    }
    for (;;) {
        if (mmx_dp_r16(s, 0x39u) != 0u) {
            uint8_t skip = mmx_dp_r8(s, 0x38u);
            if (skip != 0u) {
                skip = (uint8_t)(skip - 1u);
                mmx_dp_w8(s, 0x38u, skip);
                if (skip == 0u) {
                    x = 0u;
                }
            }
        }
        if (mmx_dp_r8(s, OBJ_PARAM) == 0x01u) {
            mmx_wram_w8(s, 0x1D0FFu + x, (uint8_t)(mmx_dp_r8(s, 0x34u) - mmx_dp_r8(s, 0x3Eu)));
            mmx_wram_w8(s, 0x1D000u + x, mmx_dp_r8(s, 0x1Fu));
        } else {
            mmx_wram_w8(s, 0x1D000u + x, (uint8_t)(mmx_dp_r8(s, 0x34u) + mmx_dp_r8(s, 0x3Eu)));
            mmx_wram_w8(s, 0x1D0FFu + x, (uint8_t)(0xFFu - mmx_dp_r8(s, 0x1Fu)));
        }
        if (mmx_dp_r8(s, 0x03u) == 0u) {
            uint8_t f = mmx_dp_r8(s, 0x3Fu);
            if (f != 0u) {
                mmx_dp_w8(s, 0x3Fu, (uint8_t)(f - 1u));
            } else {
                uint8_t v = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD136u + y));
                mmx_dp_w8(s, 0x3Fu, v);
                if (((uint8_t)(v - 0x05u) & 0x80u) == 0u) {
                    mmx_dp_w8(s, 0x3Fu, (uint8_t)(v - 0x05u));
                    mmx_dp_w8(s, 0x3Eu, (uint8_t)(mmx_dp_r8(s, 0x3Eu) + 1u));
                } else {
                    mmx_dp_w8(s, 0x3Eu, (uint8_t)(mmx_dp_r8(s, 0x3Eu) - 1u));
                }
                y = (uint16_t)(y + 1u);
            }
        }
        x = (uint16_t)(x + 1u);
        uint8_t rem = (uint8_t)(mmx_wram_r8(s, WRAM_SCRATCH + 2u) - 1u);
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, rem);
        if (rem != 0u) {
            continue;
        }
        if (mmx_dp_r8(s, 0x38u) != 0u) {
            continue;
        }
        break;
    }
    do {
        mmx_wram_w16(s, 0x1D000u + x, 0xFFFFu);
        mmx_wram_w16(s, 0x1D0FFu + x, 0x0000u);
        x = (uint16_t)(x + 2u);
    } while (x < 0x00E8u);
}

void enemy_37_window_start(MmxState *s) {
    s->a = 0x33u;
    apu_queue_sound_at_object_long(s);
    uint16_t sx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + mmx_dp_r16(s, 0x3Cu) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    if (sx >= 0x0100u) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    if (mmx_dp_r8(s, 0x2Du) == 0x40u) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, (uint8_t)(mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE) + 1u));
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 7u, (uint8_t)(mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE + 7u) + 1u));
    } else {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 14u, (uint8_t)(mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE + 14u) + 1u));
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 21u, (uint8_t)(mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE + 21u) + 1u));
    }
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    uint16_t wx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + mmx_dp_r8(s, 0x1Eu) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    mmx_dp_w16(s, 0x34u, wx);
    uint16_t wy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - 0x0018u);
    mmx_dp_w16(s, 0x36u, wy);
    if ((wy & 0x8000u) != 0u) {
        mmx_dp_w16(s, 0x39u, 0x0001u);
        uint16_t dy = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - mmx_wram_r16(s, WRAM_CAMERA_PREV_Y));
        uint16_t sc = ((dy & 0x8000u) != 0u) ? 0x0001u : dy;
        mmx_wram_w16(s, WRAM_SCRATCH, sc);
        mmx_dp_w8(s, 0x38u, (uint8_t)((uint8_t)(0xFFu - (wy & 0xFFu)) + (sc & 0xFFu)));
    } else {
        mmx_dp_w16(s, 0x38u, 0x0000u);
        mmx_dp_w16(s, 0x39u, 0x0000u);
    }
    mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x02u);
    mmx_dp_w8(s, 0x3Eu, 0x00u);
    mmx_dp_w8(s, 0x1Fu, 0x00u);
    mmx_dp_w8(s, 0x3Bu, 0x31u);
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x31u);
    enemy_37_build_window_table(s);
}

void enemy_37_window_enable(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x20u);
    mmx_reg_w8(s, HW_CGWSEL, 0x20u);
}

void enemy_37_window_track(MmxState *s) {
    uint16_t wx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + mmx_dp_r8(s, 0x1Eu) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    mmx_dp_w16(s, 0x34u, wx);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0x01u) {
        if (((uint16_t)(wx - 0x0200u) & 0x8000u) == 0u) {
            mmx_dp_w16(s, 0x34u, 0x00FFu);
        }
    } else {
        if (((uint16_t)(wx - 0x0001u) & 0x8000u) != 0u) {
            mmx_dp_w16(s, 0x34u, 0x0000u);
        }
    }
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x3Eu, 0x0Cu);
    }
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, mmx_dp_r8(s, 0x3Bu));
    mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x02u);
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        uint16_t wy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - 0x0018u);
        mmx_dp_w16(s, 0x36u, wy);
        if ((wy & 0x8000u) != 0u) {
            mmx_dp_w16(s, 0x39u, 0x0001u);
            uint16_t dy = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - mmx_wram_r16(s, WRAM_CAMERA_PREV_Y));
            uint16_t sc = ((dy & 0x8000u) != 0u) ? 0x0001u : (uint16_t)(dy + 1u);
            mmx_wram_w16(s, WRAM_SCRATCH, sc);
            mmx_dp_w8(s, 0x38u, (uint8_t)((uint8_t)(0xFFu - (wy & 0xFFu)) + (sc & 0xFFu)));
        } else {
            mmx_dp_w16(s, 0x38u, 0x0000u);
            mmx_dp_w16(s, 0x39u, 0x0000u);
        }
    }
    enemy_37_build_window_table(s);
}

void enemy_37_update_window(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        if (mmx_dp_r8(s, 0x2Du) == 0x40u) {
            for (uint16_t i = 0u; i <= 0x0Du; i++) {
                mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD0CAu + i)));
            }
        } else {
            for (uint16_t i = 0u; i <= 0x0Du; i++) {
                mmx_wram_w8(s, 0x0AAFu + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD0D8u + i)));
            }
        }
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_37_window_start(s); break;
        case 0x02u: enemy_37_window_enable(s); break;
        case 0x04u: enemy_37_window_track(s); break;
        default: break;
    }
    uint16_t buf = mmx_dp_r16(s, 0x2Bu);
    if (mmx_dp_r8(s, 0x2Du) == 0x40u) {
        if (buf == 0u) {
            for (uint16_t i = 0u; i <= 0x13u; i++) {
                mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD0E6u + i)));
            }
            for (uint32_t i = 0u; i <= 0xE0u; i++) {
                mmx_wram_w8(s, 0x1D1FEu + i, mmx_wram_r8(s, 0x1D000u + i));
            }
            for (uint32_t i = 0u; i <= 0xE0u; i++) {
                mmx_wram_w8(s, 0x1D2FDu + i, mmx_wram_r8(s, 0x1D0FFu + i));
            }
        } else {
            for (uint16_t i = 0u; i <= 0x13u; i++) {
                mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD0FAu + i)));
            }
            for (uint32_t i = 0u; i <= 0xE0u; i++) {
                mmx_wram_w8(s, 0x1D3FCu + i, mmx_wram_r8(s, 0x1D000u + i));
            }
            for (uint32_t i = 0u; i <= 0xE0u; i++) {
                mmx_wram_w8(s, 0x1D4FBu + i, mmx_wram_r8(s, 0x1D0FFu + i));
            }
        }
    } else {
        if (buf == 0u) {
            for (uint16_t i = 0u; i <= 0x13u; i++) {
                mmx_wram_w8(s, 0x0B36u + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD10Eu + i)));
            }
            for (uint32_t i = 0u; i <= 0xE0u; i++) {
                mmx_wram_w8(s, 0x1D5FAu + i, mmx_wram_r8(s, 0x1D000u + i));
            }
            for (uint32_t i = 0u; i <= 0xE0u; i++) {
                mmx_wram_w8(s, 0x1D6F9u + i, mmx_wram_r8(s, 0x1D0FFu + i));
            }
        } else {
            for (uint16_t i = 0u; i <= 0x13u; i++) {
                mmx_wram_w8(s, 0x0B36u + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD122u + i)));
            }
            for (uint32_t i = 0u; i <= 0xE0u; i++) {
                mmx_wram_w8(s, 0x1D7F8u + i, mmx_wram_r8(s, 0x1D000u + i));
            }
            for (uint32_t i = 0u; i <= 0xE0u; i++) {
                mmx_wram_w8(s, 0x1D8F7u + i, mmx_wram_r8(s, 0x1D0FFu + i));
            }
        }
    }
    mmx_dp_w8(s, 0x2Bu, (uint8_t)(mmx_dp_r8(s, 0x2Bu) ^ 0x01u));
}

void enemy_37_shrink_window(MmxState *s) {
    if (mmx_dp_r8(s, 0x3Bu) != 0x01u) {
        uint16_t wy = (uint16_t)(mmx_dp_r16(s, 0x36u) + 0x0003u);
        mmx_dp_w16(s, 0x36u, wy);
        if ((wy & 0x8000u) != 0u) {
            uint16_t dy = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - mmx_wram_r16(s, WRAM_CAMERA_PREV_Y));
            uint16_t sc = ((dy & 0x8000u) != 0u) ? 0x0001u : (uint16_t)(dy + 1u);
            mmx_wram_w16(s, WRAM_SCRATCH, sc);
            mmx_dp_w8(s, 0x38u, (uint8_t)((uint8_t)(0xFFu - (wy & 0xFFu)) + (sc & 0xFFu)));
            mmx_dp_w8(s, 0x39u, 0x01u);
        } else {
            mmx_dp_w8(s, 0x38u, 0x00u);
            mmx_dp_w8(s, 0x39u, 0x00u);
        }
    } else {
        mmx_dp_w8(s, 0x38u, 0x00u);
        mmx_dp_w8(s, 0x39u, 0x00u);
    }
    mmx_dp_w8(s, 0x03u, 0x01u);
    mmx_dp_w8(s, 0x3Eu, 0x00u);
    uint8_t h = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 0x06u);
    mmx_dp_w8(s, 0x3Bu, h);
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, h);
    if (((uint8_t)(h - 0x01u) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x3Bu, 0x01u);
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x01u);
        uint8_t inset = (uint8_t)(mmx_dp_r8(s, 0x1Fu) + 0x18u);
        mmx_dp_w8(s, 0x1Fu, inset);
        if (inset == 0xF0u) {
            mmx_dp_w16(s, 0x36u, 0x00E8u);
        }
    }
    enemy_37_build_window_table(s);
}

void enemy_37_release_window(MmxState *s) {
    uint8_t bit = mmx_dp_r8(s, 0x2Du);
    if (bit == 0x40u) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x00u);
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 7u, 0x00u);
    } else {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 14u, 0x00u);
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 21u, 0x00u);
    }
    uint8_t rem = (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) & (uint8_t)~bit);
    mmx_wram_w8(s, 0x1F2Cu, rem);
    if (rem == 0u) {
        mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x00u);
    }
}

void enemy_37_spawn_obj_1928_30(MmxState *s) {
    obj_list_1928_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x30u);
        uint8_t attr = mmx_dp_r8(s, OBJ_ATTR);
        mmx_wram_w8(s, slot + 0x11u, attr);
        mmx_wram_w8(s, slot + 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 85u));
        mmx_wram_w8(s, slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
        mmx_wram_w8(s, slot + 0x0Bu, 0x01u);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        mmx_wram_w16(s, slot + 0x05u, ((attr & 0x40u) != 0u) ? (uint16_t)(ox - 0x0010u) : (uint16_t)(ox + 0x0010u));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x000Du));
        mmx_wram_w16(s, slot + 0x1Au, 0x0000u);
        mmx_wram_w16(s, slot + 0x1Cu, 0x0100u);
        mmx_wram_w8(s, slot + 0x02u, 0x1Eu);
        mmx_wram_w8(s, slot + 0x1Eu, 0x10u);
    }
}

void enemy_37_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x1Cu, 0x00u);
    enemy_table_collect_same_type(s);
    if (((uint8_t)((s->y & 0xFFu) - 0x04u) & 0x80u) == 0u || mmx_wram_r8(s, 0x1F2Cu) == 0xC0u) {
        object_delete(s);
        mmx_dp_w8(s, 0x1Cu, 0x01u);
        return;
    }
    uint8_t bit = (mmx_wram_r8(s, 0x1F2Cu) == 0x40u) ? 0x80u : 0x40u;
    mmx_dp_w8(s, 0x2Du, bit);
    mmx_wram_w8(s, 0x1F2Cu, (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) | bit));
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x2Fu, 0x03u);
    mmx_dp_w8(s, OBJ_PARAM, 0x00u);
    object_face_player_bank_07(s);
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFA00u);
        mmx_dp_w16(s, 0x3Cu, 0x0020u);
        mmx_dp_w16(s, 0x36u, 0x0000u);
        mmx_dp_w8(s, 0x1Eu, 0x18u);
        mmx_dp_w8(s, 0x3Eu, 0x0Cu);
    } else {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0600u);
        mmx_dp_w16(s, 0x3Cu, 0xFFE0u);
        mmx_dp_w8(s, 0x1Eu, 0xE8u);
        mmx_dp_w8(s, OBJ_PARAM, 0x01u);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD0C6u);
    mmx_dp_w16(s, 0x2Bu, 0x0000u);
    uint8_t windows = mmx_wram_r8(s, 0x1F2Cu);
    if (windows == 0x40u) {
        mmx_reg_w8(s, HW_WH2, 0xFFu);
        mmx_reg_w8(s, HW_WH3, 0x00u);
    } else if (windows == 0x80u) {
        mmx_reg_w8(s, HW_WH0, 0xFFu);
        mmx_reg_w8(s, HW_WH1, 0x00u);
    }
    s->a = 0xD000u;
    object_anim_start(s);
}

void enemy_37_state_move(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x2Fu) - 1u);
    mmx_dp_w8(s, 0x2Fu, t);
    if (t == 0u) {
        enemy_37_spawn_obj_1928_30(s);
        mmx_dp_w8(s, 0x2Fu, 0x03u);
    }
}

void enemy_type_37(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_37_state_init(s); break;
        case 0x02u: enemy_37_state_move(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, 0x1Cu) != 0u) {
        return;
    }
    bool dying = false;
    if (mmx_dp_r8(s, 0x27u) == 0u) {
        dying = true;
    } else {
        enemy_test_player_shots(s);
        if ((s->a & 0xFFu) != 0u && (mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
            object_spawn_effect_here(s);
            s->a = 0x01u;
            enemy_drop_item(s);
            dying = true;
        }
    }
    if (dying) {
        mmx_dp_w8(s, 0x27u, 0x00u);
        enemy_37_shrink_window(s);
        enemy_37_update_window(s);
        if (mmx_dp_r8(s, 0x1Fu) == 0xF0u) {
            enemy_37_release_window(s);
            object_delete(s);
        }
        return;
    }
    enemy_contact_damage(s);
    enemy_37_update_window(s);
    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        mmx_dp_w8(s, 0x27u, 0x00u);
        enemy_37_shrink_window(s);
        enemy_37_update_window(s);
        if (mmx_dp_r8(s, 0x1Fu) == 0xF0u) {
            enemy_37_release_window(s);
            object_delete(s);
        }
    }
}
