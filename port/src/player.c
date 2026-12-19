#include "mmx_routines.h"

void player_set_state_speed(MmxState *s) {
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    if (s->m8) {
        mmx_wram_w8(s, WRAM_SCRATCH, sub);
    } else {
        mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_SUB_STATE));
    }
    uint8_t idx = (uint8_t)((sub << 1) + sub);
    uint16_t xspd = mmx_rom_r16(s, s->db, (uint16_t)(0xB9B1u + idx));
    if (!(mmx_dp_r8(s, PLAYER_FACING) & 0x40u)) {
        xspd = (uint16_t)(0u - xspd);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, xspd);
    uint16_t yspd = mmx_rom_r16(s, s->db, (uint16_t)(0xB9B3u + idx));
    s->a = yspd;
    mmx_dp_w16(s, OBJ_Y_SPEED, yspd);
    mmx_dp_w8(s, OBJ_GRAVITY, mmx_rom_r8(s, s->db, (uint16_t)(0xB9B5u + idx)));
    if (mmx_rom_r8(s, 0x81u, 0x853Du) != mmx_rom_r8(s, 0x81u, 0x9674u)) {
        mmx_wram_w8(s, WRAM_COPY_CHECK_STATE_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_COPY_CHECK_STATE_COUNT) | 0x80u));
    }
    s->m8 = true;
}

void player_face_dpad(MmxState *s) {
    uint8_t pad = mmx_dp_r8(s, PLAYER_PAD + 1u);
    if (pad & 0x02u) {
        mmx_dp_w8(s, PLAYER_FACING, 0x00u);
        s->z = false;
    } else if (pad & 0x01u) {
        mmx_dp_w8(s, PLAYER_FACING, 0x40u);
        s->z = false;
    } else {
        s->z = true;
    }
}

void player_enter_stand(MmxState *s) {
    mmx_dp_w8(s, PLAYER_DASH_MOMENTUM, 0x00u);
    mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_walk(MmxState *s) {
    mmx_dp_w8(s, PLAYER_DASH_MOMENTUM, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_jump(MmxState *s) {
    mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0x08u);
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    if (sub == 0x04u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        uint16_t abs_x = mmx_dp_r16(s, OBJ_X_SPEED);
        if (abs_x & 0x8000u) {
            abs_x = (uint16_t)(0u - abs_x);
        }
        mmx_dp_w16(s, PLAYER_RUN_SPEED, abs_x);
        if (abs_x == 0x01C8u) {
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0621u);
            mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        } else if (abs_x == 0x0198u) {
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x05C9u);
            mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        } else {
            player_set_state_speed(s);
        }
    } else if (mmx_dp_r8(s, PLAYER_DASH_MOMENTUM) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w16(s, PLAYER_RUN_SPEED, 0x0375u);
        player_set_state_speed(s);
    } else {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        player_set_state_speed(s);
        mmx_dp_w16(s, PLAYER_RUN_SPEED, 0x0178u);
        if (mmx_rom_r16(s, 0x81u, 0x8545u) != 0x1F9Eu) {
            mmx_wram_w16(s, WRAM_COPY_CHECK_STATE_COUNT, (uint16_t)(mmx_wram_r16(s, WRAM_COPY_CHECK_STATE_COUNT) | 0x0080u));
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void player_enter_fall(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0x08u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_land(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_COPY_CHECK_STATE_COUNT) & 0x80u) {
        mmx_wram_w8(s, WRAM_CHECKPOINT, 0x00u);
    }
    mmx_dp_w8(s, PLAYER_DASH_MOMENTUM, 0x00u);
    mmx_dp_w8(s, 0x6Cu, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_hurt(MmxState *s) {
    mmx_dp_w8(s, 0x6Cu, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Eu);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_wall_kick(MmxState *s) {
    mmx_dp_w8(s, PLAYER_DASH_MOMENTUM, 0x00u);
    mmx_dp_w8(s, 0x6Cu, 0x00u);
    mmx_dp_w8(s, 0x4Fu, (uint8_t)((s->y & 0xFFu) ^ 0x40u));
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x10u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_wall_slide(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_COPY_CHECK_STATE_COUNT) & 0x80u) {
        uint8_t hp = mmx_dp_r8(s, PLAYER_HEALTH);
        if (hp != 0x01u) {
            mmx_dp_w8(s, PLAYER_HEALTH, (uint8_t)((hp - 1u) | 0x80u));
        }
    }
    mmx_dp_w8(s, PLAYER_DASH_MOMENTUM, 0x00u);
    mmx_dp_w8(s, PLAYER_FLOOR_SNAP_OFF, 0x00u);
    mmx_dp_w8(s, 0x6Cu, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x12u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_dash(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x14u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_frozen(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x18u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_kill(MmxState *s) {
    mmx_dp_w8(s, PLAYER_HEALTH, 0x80u);
    mmx_dp_w8(s, 0x6Cu, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_dp_w8(s, PLAYER_INVULNERABLE, 0x0Cu);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_stage_clear(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x1Au);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_ladder_grab(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x24u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_ladder_top_exit(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x26u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_ladder_top_enter(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x28u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_ladder(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x2Au);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_enter_dash_end(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x20u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->m8 = true;
    s->x8 = true;
}

void player_test_dash_allowed(MmxState *s) {
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    if (sub == 0x00u || sub == 0x02u || sub == 0x04u || sub == 0x0Au) {
        player_test_wall_ahead(s);
        if (!s->c) {
            s->a = (uint16_t)(s->a & 0xFF00u);
            s->z = true;
            return;
        }
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    s->z = false;
}

void player_double_tap_wait_first(MmxState *s) {
    uint8_t dir = (uint8_t)(mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x03u);
    if (dir != 0u) {
        mmx_dp_w8(s, 0x53u, dir);
        mmx_dp_w8(s, 0x54u, 0x02u);
        mmx_dp_w8(s, 0x51u, 0x0Cu);
    }
}

void player_double_tap_check_second(MmxState *s) {
    if (mmx_dp_r8(s, 0x53u) & mmx_dp_r8(s, PLAYER_PAD + 5u)) {
        uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
        if (sub == 0x02u || sub == 0x08u) {
            if (mmx_dp_r8(s, PLAYER_CONTACT_FLAGS) & 0x80u) {
                mmx_dp_w8(s, PLAYER_DASH_KICK_TIMER, 0x0Au);
                return;
            }
            player_test_wall_near(s);
            if (s->c) {
                mmx_dp_w8(s, PLAYER_DASH_KICK_TIMER, 0x0Au);
                return;
            }
        }
        player_test_dash_allowed(s);
        if (s->z) {
            player_face_dpad(s);
            mmx_dp_w8(s, 0x7Eu, (uint8_t)(mmx_dp_r8(s, 0x7Eu) & (uint8_t)(~0x40u)));
            player_enter_dash(s);
            return;
        }
    }
    uint8_t timer = (uint8_t)(mmx_dp_r8(s, 0x51u) - 1u);
    mmx_dp_w8(s, 0x51u, timer);
    if (timer == 0u) {
        mmx_dp_w8(s, 0x54u, 0x00u);
    }
}

void player_double_tap_dash(MmxState *s) {
    if (!(mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x08u) || mmx_wram_r8(s, WRAM_STAGE_EXIT) != 0u) {
        return;
    }
    if (mmx_dp_r8(s, 0x54u) == 0u) {
        player_double_tap_wait_first(s);
    } else {
        player_double_tap_check_second(s);
    }
}

void player_dash_button(MmxState *s) {
    if (!(mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x08u) || mmx_wram_r8(s, WRAM_STAGE_EXIT) != 0u) {
        return;
    }
    if (!(mmx_dp_r8(s, PLAYER_PAD + 4u) & 0x80u)) {
        return;
    }
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    if (sub == 0x02u || sub == 0x08u || sub == 0x10u || sub == 0x12u) {
        if (mmx_dp_r8(s, PLAYER_CONTACT_FLAGS) & 0x80u) {
            mmx_dp_w8(s, PLAYER_DASH_KICK_TIMER, 0x0Au);
            return;
        }
        player_test_wall_near(s);
        if (s->c) {
            mmx_dp_w8(s, PLAYER_DASH_KICK_TIMER, 0x0Au);
            return;
        }
    }
    player_test_dash_allowed(s);
    if (!s->z) {
        return;
    }
    mmx_dp_w8(s, 0x7Eu, (uint8_t)(mmx_dp_r8(s, 0x7Eu) | 0x40u));
    player_enter_dash(s);
}

void player_probe_tile(MmxState *s) {
    if (mmx_dp_r8(s, 0x7Eu) & 0x10u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        return;
    }
    object_probe_tile_long(s);
}

void player_load_weapon_palette(MmxState *s) {
    s->y = (uint16_t)(0x0100u + mmx_dp_r8(s, PLAYER_WEAPON));
    palette_load_set(s);
    s->m8 = true;
    s->x8 = true;
}

void player_spawn_charge_effect(MmxState *s) {
    obj_list_0c98_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) - 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x01u);
    }
    s->x8 = true;
}

void player_spawn_victory_effect(MmxState *s) {
    s->y = 0x16u;
    vram_dma_list_queue_long(s);
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x10u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x2Du);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, WRAM_GFX_SET_ATTR + 155u, 0x30u);
        mmx_wram_w8(s, WRAM_GFX_SET_VRAM + 155u, 0x08u);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->m8 = true;
    s->x8 = true;
}

void player_water_surface_check(MmxState *s) {
    uint8_t f = (uint8_t)(mmx_dp_r8(s, 0x72u) << 1);
    mmx_dp_w8(s, 0x72u, f);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x08u);
    player_probe_tile(s);
    if ((s->a & 0xFFu) == 0x0Eu && mmx_dp_r8(s, PLAYER_HEALTH) != 0u) {
        f |= 0x01u;
        mmx_dp_w8(s, 0x72u, f);
        if (!(f & 0x02u)) {
            obj_list_1928_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x2Eu);
                apu_queue_sound_long(s);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x0Cu);
                uint8_t param = 0x01u;
                int16_t dy = (int16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_dp_r16(s, PLAYER_PREV_Y));
                if ((dy & 0xFF) == 0 || !(dy & 0x80)) {
                    mmx_dp_w8(s, 0x74u, 0x20u);
                    param = 0x00u;
                }
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), param);
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
                uint16_t wy = (uint16_t)((mmx_dp_r8(s, OBJ_PROBE_Y) + mmx_dp_r16(s, OBJ_Y_POS)) & 0xFFF0u);
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), wy);
            }
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void player_spawn_splash_bubbles(MmxState *s) {
    uint8_t timer = mmx_dp_r8(s, 0x74u);
    if (timer != 0u) {
        timer--;
        mmx_dp_w8(s, 0x74u, timer);
        if ((timer & 0x03u) == 0u) {
            for (int k = 0; k < 3; k++) {
                obj_list_1928_find_free(s);
                if (!s->z) {
                    break;
                }
                uint16_t slot = s->x;
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x0Cu);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x02u);
                prng_next(s);
                uint16_t bx = (uint16_t)((s->a & 0x000Fu) + mmx_dp_r16(s, OBJ_X_POS) - 0x0008u);
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), bx);
                prng_next(s);
                uint16_t by = (uint16_t)((s->a & 0x0007u) + mmx_dp_r16(s, OBJ_Y_POS) + 0x0008u);
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), by);
            }
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void player_spawn_breath_bubbles(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_UNDERWATER) != 0u && mmx_dp_r8(s, PLAYER_HEALTH) != 0u) {
        uint8_t cnt = (uint8_t)(mmx_dp_r8(s, 0x71u) + 1u);
        mmx_dp_w8(s, 0x71u, cnt);
        if (cnt >= 0x3Cu) {
            obj_list_1928_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x0Cu);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x03u);
                uint16_t dx = (mmx_dp_r8(s, PLAYER_FACING) & 0x40u) ? 0x0007u : 0xFFF9u;
                uint32_t xsum = (uint32_t)dx + mmx_dp_r16(s, OBJ_X_POS);
                uint16_t carry = (xsum > 0xFFFFu) ? 1u : 0u;
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)xsum);
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFFAu + carry));
            }
            mmx_dp_w8(s, 0x71u, 0x00u);
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void player_spawn_slide_dust(MmxState *s) {
    if (!(mmx_dp_r8(s, PLAYER_UNDERWATER) & 0x01u) &&
        mmx_dp_r8(s, 0x77u) == 0u &&
        (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) == 0u) {
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x10u);
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x0Du);
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x000Cu));
            prng_next(s);
            uint16_t r = (uint16_t)(s->a & 0x0003u);
            mmx_wram_w16(s, WRAM_SCRATCH, r);
            uint16_t dx = (mmx_dp_r8(s, 0x4Eu) & 0x40u) ? 0x000Cu : 0xFFF4u;
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(dx + r + mmx_dp_r16(s, OBJ_X_POS)));
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void player_test_tile_11_below(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x22u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) == 0x11u) {
        s->z = true;
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x10u);
    object_probe_tile_long(s);
    s->z = ((s->a & 0xFFu) == 0x11u);
}

void player_spawn_dash_dust(MmxState *s) {
    if (!(mmx_dp_r8(s, PLAYER_UNDERWATER) & 0x01u) &&
        mmx_dp_r8(s, 0x75u) < 0x06u &&
        (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) == 0u) {
        player_test_tile_11_below(s);
        if (!s->z) {
            obj_list_1928_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                mmx_dp_w8(s, 0x75u, (uint8_t)(mmx_dp_r8(s, 0x75u) + 1u));
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x31u);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x00u);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), mmx_dp_r8(s, OBJ_ATTR));
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x000Fu));
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
            }
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void player_spawn_state_overlay(MmxState *s) {
    uint8_t param = (uint8_t)(s->a & 0xFFu);
    mmx_wram_w8(s, WRAM_SCRATCH, param);
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x0Bu);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), param);
    }
    s->x8 = true;
}

void palette_brighten_step(MmxState *s) {
    for (int x = 0x1FE; x >= 0; x -= 2) {
        uint16_t c = mmx_wram_r16(s, WRAM_PALETTE_BUFFER + (uint32_t)x);
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, c);
        uint16_t r = c & 0x001Fu;
        if (r != 0x001Fu) {
            r++;
        }
        uint16_t g = c & 0x03E0u;
        if (g != 0x03E0u) {
            g = (uint16_t)(g + 0x0020u);
        }
        uint16_t b = c & 0x7C00u;
        if (b != 0x7C00u) {
            b = (uint16_t)(b + 0x0400u);
        }
        uint16_t out = (uint16_t)(r | g | b);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, out);
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + (uint32_t)x, out);
    }
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
    s->m8 = true;
    s->x8 = true;
}

void player_anim_step_keep_frame(MmxState *s) {
    uint8_t base_anim = (uint8_t)(s->a & 0xFFu);
    mmx_wram_w8(s, WRAM_SCRATCH, base_anim);
    uint8_t t = mmx_dp_r8(s, PLAYER_SHOOT_POSE_TIMER);
    if ((t & 0x80u) == 0u) {
        t = (uint8_t)(t - 1u);
        mmx_dp_w8(s, PLAYER_SHOOT_POSE_TIMER, t);
        if ((t & 0x80u) != 0u) {
            mmx_dp_w8(s, PLAYER_SHOOT_ANIM_OFFSET, 0x22u);
            uint8_t saved_t = mmx_dp_r8(s, OBJ_ANIM_TIMER);
            mmx_wram_w8(s, WRAM_SCRATCH + 1u, saved_t);
            uint8_t anim = (uint8_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu) + base_anim);
            s->a = (uint16_t)((s->a & 0xFF00u) | anim);
            object_anim_start(s);
            mmx_dp_w8(s, OBJ_ANIM_TIMER, mmx_wram_r8(s, WRAM_SCRATCH + 1u));
        }
    }
    object_anim_advance(s);
}

void player_anim_step(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, PLAYER_SHOOT_POSE_TIMER);
    if ((t & 0x80u) == 0u) {
        t = (uint8_t)(t - 1u);
        mmx_dp_w8(s, PLAYER_SHOOT_POSE_TIMER, t);
        if ((t & 0x80u) != 0u) {
            object_anim_start(s);
            mmx_dp_w8(s, PLAYER_SHOOT_ANIM_OFFSET, 0x22u);
            return;
        }
    }
    object_anim_advance(s);
}

void player_set_normal_anims(MmxState *s) {
    uint8_t anim = ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x01u) != 0u) ? 0x18u : 0x00u;
    mmx_dp_w8(s, OBJ_ANIM, anim);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 16u, 0x5Du);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 48u, 0x5Du);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 80u, 0x5Du);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 1u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 33u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 65u, 0u);
}

void player_set_stun_anims(MmxState *s) {
    uint8_t anim = ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x01u) != 0u) ? 0xA4u : 0x66u;
    mmx_dp_w8(s, OBJ_ANIM, anim);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 16u, 0xA5u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 48u, 0xA5u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 80u, 0xA5u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 1u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 33u, 0u);
    mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + 65u, 0u);
}

static void player_spawn_block_debris_core(MmxState *s) {
    for (int16_t y = 4; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        s->m8 = true;
        prng_next(s);
        uint8_t r = (uint8_t)(s->a & 0x03u);
        mmx_wram_w8(s, WRAM_SCRATCH, r);
        uint16_t tidx = (uint16_t)((mmx_wram_r8(s, WRAM_LEVEL_ID) << 2) + r);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_rom_r8(s, 0x86u, (uint16_t)(0xBADAu + tidx)));
        mmx_wram_w8(s, slot + 0x11u, 0x30u);

        bool side = (mmx_dp_r8(s, 0x7Eu) & 0x02u) != 0u;
        uint16_t dy = side ? 0x0008u : 0xFFEDu;
        mmx_wram_w16(s, WRAM_SCRATCH, dy);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + dy));
        mmx_wram_w16(s, slot + 0x0Cu, 0u);

        uint16_t dx = side ? 0x0010u : 0x0008u;
        if ((mmx_dp_r8(s, OBJ_PROBE_X) & 0x80u) != 0u) {
            dx = (uint16_t)(0u - dx);
        }
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, slot + 0x1Eu, 0x0030u);

        s->m8 = false;
        prng_next(s);
        uint16_t sx_idx = (uint16_t)(s->a & 0x000Cu);
        mmx_wram_w16(s, slot + 0x1Au, mmx_rom_r16(s, 0x86u, (uint16_t)(0xCE69u + sx_idx)));
        prng_next(s);
        uint16_t sy_idx = (uint16_t)(s->a & 0x000Cu);
        mmx_wram_w16(s, slot + 0x1Cu, mmx_rom_r16(s, 0x86u, (uint16_t)(0xCE71u + sy_idx)));
        s->m8 = true;
    }
    s->x8 = true;
}

void player_spawn_block_debris_side(MmxState *s) {
    mmx_dp_w8(s, 0x7Eu, (uint8_t)(mmx_dp_r8(s, 0x7Eu) | 0x02u));
    player_spawn_block_debris_core(s);
}

void player_spawn_block_debris_above(MmxState *s) {
    mmx_dp_w8(s, 0x7Eu, (uint8_t)(mmx_dp_r8(s, 0x7Eu) & 0xFDu));
    player_spawn_block_debris_core(s);
}

void player_break_wall_block(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x08u) == 0u) {
        return;
    }
    uint16_t px = (uint16_t)(int16_t)(int8_t)mmx_dp_r8(s, OBJ_PROBE_X);
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(px + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0008u));
    block_map_inc_long(s);
    bg1_draw_block_long(s);
    s->m8 = true;
    s->x8 = true;
    player_spawn_block_debris_side(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x23u);
    apu_queue_sound_long(s);
}

void player_set_slope_speed(MmxState *s) {
    object_floor_slope_index(s);
    uint16_t idx = (uint16_t)((s->a & 0xFFu) << 1);
    uint16_t spd = mmx_rom_r16(s, 0x86u, (uint16_t)(0xBA65u + idx));
    if ((mmx_dp_r8(s, PLAYER_FACING) & 0x40u) == 0u) {
        spd = (uint16_t)(0u - spd);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
}

void player_steer_x(MmxState *s) {
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;

    player_face_dpad(s);
    if (!s->z) {
        uint16_t spd = mmx_dp_r16(s, PLAYER_RUN_SPEED);
        if ((mmx_dp_r8(s, PLAYER_FACING) & 0x40u) == 0u) {
            spd = (uint16_t)(0u - spd);
        }
        s->a = spd;
        mmx_dp_w16(s, OBJ_X_SPEED, spd);
    }

    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void player_low_health_check(MmxState *s) {
    uint8_t thresh = (uint8_t)(mmx_wram_r8(s, WRAM_MAX_HEALTH) >> 2);
    if (thresh >= mmx_dp_r8(s, PLAYER_HEALTH)) {
        mmx_dp_w8(s, PLAYER_LOW_HEALTH_ANIM, 0x1Du);
        return;
    }
    if (mmx_dp_r8(s, PLAYER_LOW_HEALTH_ANIM) != 0u) {
        uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
        if (sub == 0u || (sub == 0x18u && mmx_dp_r8(s, 0x6Au) == 0u)) {
            mmx_dp_w8(s, PLAYER_STEP, 0u);
        }
        mmx_dp_w8(s, PLAYER_LOW_HEALTH_ANIM, 0u);
    }
}

void player_probe_slide_wall(MmxState *s) {
    uint16_t hb = mmx_dp_r16(s, OBJ_HITBOX);
    uint8_t bank = s->db;
    uint8_t w = (uint8_t)(mmx_rom_r8(s, bank, (uint16_t)(hb + 7u)) + 8u);
    if ((mmx_dp_r8(s, 0x4Fu) & 0x40u) == 0u) {
        w = (uint8_t)(0u - w);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(w + mmx_rom_r8(s, bank, (uint16_t)(hb + 5u))));
    uint8_t y6 = mmx_rom_r8(s, bank, (uint16_t)(hb + 6u));
    uint8_t y8 = mmx_rom_r8(s, bank, (uint16_t)(hb + 8u));
    uint8_t y9 = mmx_rom_r8(s, bank, (uint16_t)(hb + 9u));
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(y6 + y8 - y9));
    player_probe_tile(s);
    uint8_t t = (uint8_t)(s->a & 0xFFu);
    s->z = (t == 0x3Cu);
    s->c = (t >= 0x3Cu);
    s->n = (((uint8_t)(t - 0x3Cu)) & 0x80u) != 0u;
    s->x8 = true;
}

void player_apply_push_x(MmxState *s) {
    uint16_t push = mmx_dp_r16(s, PLAYER_PUSH_X_SPEED);
    uint16_t sign_ext = ((push & 0x8000u) != 0u) ? 0xFFFFu : 0x0000u;
    mmx_wram_w16(s, WRAM_SCRATCH, sign_ext);
    uint32_t sum = (uint32_t)push + (uint32_t)mmx_dp_r16(s, OBJ_X_SUB);
    mmx_dp_w16(s, OBJ_X_SUB, (uint16_t)sum);
    uint8_t carry = (sum > 0xFFFFu) ? 1u : 0u;
    mmx_dp_w8(s, OBJ_X_POS + 1u, (uint8_t)(mmx_dp_r8(s, OBJ_X_POS + 1u) + (uint8_t)(sign_ext & 0xFFu) + carry));
}

void player_test_dash_held(MmxState *s) {
    uint8_t pad1 = mmx_dp_r8(s, PLAYER_PAD + 1u);
    bool right = (mmx_dp_r8(s, PLAYER_FACING) & 0x40u) != 0u;
    if ((mmx_dp_r8(s, 0x7Eu) & 0x40u) == 0u) {
        uint8_t mask = right ? 0x01u : 0x02u;
        s->z = ((pad1 & mask) == 0u);
        return;
    }
    uint8_t opp = right ? 0x02u : 0x01u;
    if ((pad1 & opp) != 0u) {
        s->z = true;
        return;
    }
    s->z = ((mmx_dp_r8(s, PLAYER_PAD) & 0x80u) == 0u);
}

void player_spawn_armor_parts(MmxState *s) {
    mmx_dp_w8(s, OBJ_ANIM, 0u);
    uint8_t upg = mmx_wram_r8(s, WRAM_UPGRADE_FLAGS);
    bool helm = (upg & 0x01u) != 0u;
    upg >>= 1;
    mmx_wram_w8(s, WRAM_SCRATCH, upg);
    if (helm) {
        mmx_dp_w8(s, OBJ_ANIM, 0x18u);
    }
    uint16_t slot = 0x0C38u;
    for (uint8_t y = 0u; y < 3u; y++) {
        uint8_t cur = mmx_wram_r8(s, WRAM_SCRATCH);
        bool bit = (cur & 0x01u) != 0u;
        mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(cur >> 1));
        if (bit) {
            mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
            mmx_wram_w8(s, slot + 0x0Au, 0u);
            mmx_wram_w8(s, slot + 0x01u, 0u);
            mmx_wram_w8(s, slot + 0x0Bu, y);
            mmx_wram_w8(s, slot + 0x10u, 0x5Du);
        }
        slot = (uint16_t)(slot + 0x20u);
    }
    s->m8 = true;
    s->x8 = true;
}

void player_spawn_kick_spark(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x10u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x0Eu);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        uint16_t dx = ((mmx_dp_r8(s, PLAYER_FACING) & 0x40u) != 0u) ? 0x000Eu : 0xFFF2u;
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        uint8_t yidx = mmx_dp_r8(s, 0x81u);
        int16_t dy = (int8_t)mmx_rom_r8(s, 0x86u, (uint16_t)(0xBACFu + yidx));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)((uint16_t)dy + mmx_dp_r16(s, OBJ_Y_POS)));
    }
    s->m8 = true;
    s->x8 = true;
}

void player_set_normal_hitbox(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, 0xA552u);
}

void player_spawn_death_effect(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) - 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x10u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x11u);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->m8 = true;
    s->x8 = true;
}

void player_spawn_level_8_idle_effect(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) != 0x08u) {
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) == 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x31u);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, slot + 0x0Bu, 0x07u);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFFDu));
        uint16_t dx = ((mmx_dp_r8(s, PLAYER_FACING) & 0x40u) != 0u) ? 0x000Bu : 0xFFF5u;
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    }
    s->m8 = true;
    s->x8 = true;
}

void player_break_ceiling_block(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFEDu));
    block_map_inc_long(s);
    bg1_draw_block_long(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x23u);
    apu_queue_sound_long(s);
    player_spawn_block_debris_above(s);
}

void player_head_break_blocks(MmxState *s) {
    mmx_dp_w8(s, 0x7Eu, (uint8_t)(mmx_dp_r8(s, 0x7Eu) & 0xFBu));
    if ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x01u) != 0u) {
        mmx_dp_w8(s, OBJ_PROBE_Y, 0xEDu);
        mmx_dp_w8(s, OBJ_PROBE_X, 0x08u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) == 0x3Cu) {
            mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0008u));
            player_break_ceiling_block(s);
            mmx_dp_w8(s, 0x7Eu, (uint8_t)(mmx_dp_r8(s, 0x7Eu) | 0x04u));
        }
        mmx_dp_w8(s, OBJ_PROBE_X, 0xF8u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) == 0x3Cu) {
            mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFF8u));
            player_break_ceiling_block(s);
            mmx_dp_w8(s, 0x7Eu, (uint8_t)(mmx_dp_r8(s, 0x7Eu) | 0x04u));
        }
    }
    s->z = ((mmx_dp_r8(s, 0x7Eu) & 0x04u) == 0u);
}

void player_find_ladder(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
    const uint8_t xs[3] = { 0x00u, 0x08u, 0xF8u };
    bool found = false;
    for (int i = 0; i < 3; i++) {
        mmx_dp_w8(s, OBJ_PROBE_X, xs[i]);
        player_probe_tile(s);
        if ((s->a & 0xFFu) == 0x12u) {
            found = true;
            break;
        }
    }
    mmx_dp_w8(s, 0x86u, mmx_dp_r8(s, OBJ_PROBE_X));
    s->z = found;
}

void player_weapon_autofire(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_WEAPON) != 0x08u) {
        return;
    }
    if ((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x40u) == 0u) {
        return;
    }
    if (mmx_dp_r8(s, PLAYER_CHARGE_SHOT_COUNT) != 0u) {
        return;
    }
    if (mmx_dp_r8(s, PLAYER_CHARGE_LEVEL) == 0x01u) {
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x78u) - 1u);
    mmx_dp_w8(s, 0x78u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x78u, 0x02u);
        mmx_dp_w8(s, PLAYER_PAD + 5u, (uint8_t)(mmx_dp_r8(s, PLAYER_PAD + 5u) | 0x40u));
    }
}

void player_spawn_ring_effect(MmxState *s) {
    for (int16_t y = 7; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x40u);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)y);
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->x8 = true;
}

void player_test_hadouken_allowed(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_HADOUKEN_COUNT) != 0u ||
        mmx_dp_r8(s, PLAYER_CHARGE_SHOT_COUNT) != 0u ||
        mmx_dp_r8(s, PLAYER_WEAPON) != 0u ||
        mmx_dp_r8(s, PLAYER_HEALTH) != 0x20u ||
        (mmx_wram_r8(s, WRAM_CAPSULE_VISIT_COUNT) & 0x80u) != 0x80u) {
        s->z = false;
        return;
    }
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    s->z = (sub == 0x00u || sub == 0x02u || sub == 0x04u || sub == 0x0Au);
}

void player_hadouken_wait_down(MmxState *s) {
    if ((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x0Fu) == 0x04u) {
        mmx_dp_w8(s, PLAYER_HADOUKEN_STEP, 0x02u);
        mmx_dp_w8(s, PLAYER_HADOUKEN_TIMER, 0x14u);
    }
}

void player_hadouken_wait_diag(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, PLAYER_HADOUKEN_TIMER) - 1u);
    mmx_dp_w8(s, PLAYER_HADOUKEN_TIMER, t);
    if (t == 0u) {
        mmx_dp_w8(s, PLAYER_HADOUKEN_STEP, 0u);
    }
    uint8_t want = ((mmx_dp_r8(s, PLAYER_FACING) & 0x40u) != 0u) ? 0x05u : 0x06u;
    mmx_wram_w8(s, WRAM_SCRATCH, want);
    if ((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x0Fu) == want) {
        mmx_dp_w8(s, PLAYER_HADOUKEN_STEP, 0x04u);
        mmx_dp_w8(s, PLAYER_HADOUKEN_TIMER, 0x14u);
    }
}

void player_hadouken_wait_forward(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, PLAYER_HADOUKEN_TIMER) - 1u);
    mmx_dp_w8(s, PLAYER_HADOUKEN_TIMER, t);
    if (t == 0u) {
        mmx_dp_w8(s, PLAYER_HADOUKEN_STEP, 0u);
    }
    uint8_t want = ((mmx_dp_r8(s, PLAYER_FACING) & 0x40u) != 0u) ? 0x01u : 0x02u;
    mmx_wram_w8(s, WRAM_SCRATCH, want);
    if ((mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x0Fu) == want) {
        mmx_dp_w8(s, PLAYER_HADOUKEN_STEP, 0x06u);
        mmx_dp_w8(s, PLAYER_HADOUKEN_TIMER, 0x14u);
    }
}

void player_hadouken_wait_fire(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, PLAYER_HADOUKEN_TIMER) - 1u);
    mmx_dp_w8(s, PLAYER_HADOUKEN_TIMER, t);
    if (t == 0u) {
        mmx_dp_w8(s, PLAYER_HADOUKEN_STEP, 0u);
    }
    uint8_t p1 = mmx_dp_r8(s, PLAYER_PAD + 1u);
    uint8_t p3 = mmx_dp_r8(s, PLAYER_PAD + 3u);
    uint8_t released = (uint8_t)((p3 ^ p1) & p3);
    if ((released & 0x40u) != 0u || (mmx_dp_r8(s, PLAYER_PAD + 5u) & 0x40u) != 0u) {
        player_test_hadouken_allowed(s);
        if (s->z) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x42u);
            mmx_dp_w8(s, PLAYER_STEP, 0u);
            mmx_dp_w8(s, PLAYER_HADOUKEN_STEP, 0u);
        }
    }
}

void player_hadouken_input(MmxState *s) {
    switch (mmx_dp_r8(s, PLAYER_HADOUKEN_STEP)) {
        case 0u: player_hadouken_wait_down(s); break;
        case 2u: player_hadouken_wait_diag(s); break;
        case 4u: player_hadouken_wait_forward(s); break;
        case 6u: player_hadouken_wait_fire(s); break;
        default: break;
    }
}

void player_spawn_hadouken_shot(MmxState *s) {
    player_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_dp_w8(s, PLAYER_SHOT_COUNT, (uint8_t)(mmx_dp_r8(s, PLAYER_SHOT_COUNT) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x04u);
    }
    s->x8 = true;
}

void player_spawn_ending_object(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x44u);
        mmx_wram_w8(s, 0x1F2Cu, (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) | 0x80u));
    }
    s->x8 = true;
}
