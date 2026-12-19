#include "mmx_routines.h"

void player_set_state_speed(MmxState *s) {
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    mmx_wram_w8(s, WRAM_SCRATCH, sub);
    uint8_t idx = (uint8_t)((sub << 1) + sub);
    uint16_t xspd = mmx_rom_r16(s, s->db, (uint16_t)(0xB9B1u + idx));
    if (!(mmx_dp_r8(s, PLAYER_FACING) & 0x40u)) {
        xspd = (uint16_t)(0u - xspd);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, xspd);
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xB9B3u + idx)));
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
    } else if (pad & 0x01u) {
        mmx_dp_w8(s, PLAYER_FACING, 0x40u);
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
