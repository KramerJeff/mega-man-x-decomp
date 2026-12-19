#include "mmx_routines.h"

void player_weapon_switch(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_STAGE_EXIT) != 0u) {
        return;
    }
    if (mmx_dp_r8(s, PLAYER_SHOT_COUNT) != 0u) {
        return;
    }
    if (mmx_wram_r8(s, 0x1F31u) != 0u) {
        return;
    }
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    if (sub == 0x18u || sub == 0x42u) {
        return;
    }

    bool reset_to_buster = false;
    bool switched_special = false;

    if ((mmx_dp_r8(s, PLAYER_PAD) & 0x30u) == 0x30u) {
        reset_to_buster = true;
    } else {
        uint8_t newly = mmx_dp_r8(s, PLAYER_PAD + 4u);
        if (newly & 0x20u) {
            for (;;) {
                uint8_t w = mmx_dp_r8(s, PLAYER_WEAPON);
                if (w == 0x00u) {
                    w = 0x10u;
                    mmx_dp_w8(s, PLAYER_WEAPON, w);
                } else if (w == 0x02u) {
                    reset_to_buster = true;
                    break;
                } else {
                    w = (uint8_t)(w - 2u);
                    mmx_dp_w8(s, PLAYER_WEAPON, w);
                }
                if (mmx_wram_r8(s, WRAM_WEAPON_ENERGY - 1u + w) & 0x40u) {
                    switched_special = true;
                    break;
                }
            }
        } else if (newly & 0x10u) {
            for (;;) {
                uint8_t w = mmx_dp_r8(s, PLAYER_WEAPON);
                if (w == 0x10u) {
                    reset_to_buster = true;
                    break;
                }
                w = (uint8_t)(w + 2u);
                mmx_dp_w8(s, PLAYER_WEAPON, w);
                if (mmx_wram_r8(s, WRAM_WEAPON_ENERGY - 1u + w) & 0x40u) {
                    switched_special = true;
                    break;
                }
            }
        } else {
            return;
        }
    }

    if (reset_to_buster) {
        mmx_dp_w8(s, PLAYER_WEAPON, 0x00u);
        mmx_wram_w8(s, 0x1F12u, 0x04u);
    } else if (switched_special) {
        uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(0x02u | mmx_rom_r8(s, s->db, (uint16_t)(0xBAC2u + lvl))));
        mmx_wram_w8(s, 0x1F12u, 0x00u);
        s->y = (uint8_t)(mmx_dp_r8(s, PLAYER_WEAPON) + 0x3Eu);
        vram_dma_list_queue_long(s);
    }

    uint8_t w = mmx_dp_r8(s, PLAYER_WEAPON);
    mmx_dp_w8(s, PLAYER_SHOT_LIMIT, mmx_rom_r8(s, s->db, (uint16_t)(0xBAB8u + (w >> 1))));
    s->x = 0x30u;
    s->y = (uint8_t)(w + 0x40u);
    palette_load_set_at(s);
    s->y = (uint16_t)(0x0100u + w);
    palette_load_set(s);
    s->m8 = true;
    s->x8 = true;
}

void player_test_shot_blocked(MmxState *s) {
    uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
    s->z = (sub == 0x0Eu || sub == 0x16u || sub == 0x18u || sub == 0x22u ||
            sub == 0x2Eu || sub == 0x36u || sub == 0x42u);
}

void player_charge_wait_hold(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x40u) {
        mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0x02u);
        mmx_dp_w8(s, PLAYER_CHARGE_TIMER, 0xB4u);
    }
}

void player_charge_level_2(MmxState *s) {
    if (!(mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x40u)) {
        mmx_dp_w8(s, 0x87u, (uint8_t)(mmx_dp_r8(s, 0x87u) & (uint8_t)(~0x40u)));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x17u);
        apu_queue_sound_long(s);
        player_test_shot_blocked(s);
        if (!s->z) {
            if (mmx_dp_r8(s, PLAYER_CHARGE_SHOT_COUNT) != 0u) {
                mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x04u);
            }
            uint8_t lvl = mmx_dp_r8(s, PLAYER_CHARGE_LEVEL);
            mmx_dp_w8(s, PLAYER_SHOT_LEVEL, mmx_rom_r8(s, s->db, (uint16_t)(0xBA71u + lvl)));
        }
        mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0x00u);
        player_load_weapon_palette(s);
        mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x00u);
        mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x00u);
        return;
    }
    uint8_t timer = mmx_dp_r8(s, PLAYER_CHARGE_TIMER);
    if (timer == 0u) {
        return;
    }
    mmx_dp_w8(s, PLAYER_CHARGE_TIMER, (uint8_t)(timer - 1u));
    if (timer == 0x50u) {
        mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x02u);
        mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x02u);
        mmx_dp_w8(s, 0x82u, 0x00u);
        return;
    }
    if (mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x02u) {
        if (mmx_dp_r8(s, PLAYER_CHARGE_TIMER) == 0x01u) {
            mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x01u);
            mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x01u);
            mmx_dp_w8(s, 0x82u, 0x04u);
        }
    }
}

void player_charge_level_1(MmxState *s) {
    if (!(mmx_dp_r8(s, PLAYER_PAD + 1u) & 0x40u)) {
        mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0x00u);
        player_load_weapon_palette(s);
        mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x00u);
        mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x00u);
        return;
    }
    uint8_t timer = (uint8_t)(mmx_dp_r8(s, PLAYER_CHARGE_TIMER) - 1u);
    mmx_dp_w8(s, PLAYER_CHARGE_TIMER, timer);
    if (timer != 0x96u) {
        return;
    }
    mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0x04u);
    mmx_dp_w8(s, 0x87u, (uint8_t)(mmx_dp_r8(s, 0x87u) | 0x40u));
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
    apu_queue_sound_long(s);
    mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x03u);
    mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x03u);
    mmx_dp_w8(s, 0x82u, 0x00u);
    player_spawn_charge_effect(s);
    player_charge_level_2(s);
}

void player_charge_update(MmxState *s) {
    if (mmx_dp_r8(s, PLAYER_CHARGE_SHOT_COUNT) != 0u || mmx_dp_r8(s, PLAYER_HEALTH) == 0u) {
        return;
    }
    bool allowed = true;
    if (!(mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x02u) && mmx_dp_r8(s, PLAYER_WEAPON) != 0u) {
        allowed = false;
    } else if (mmx_dp_r8(s, 0x7Cu) != 0u || mmx_wram_r8(s, WRAM_STAGE_EXIT) != 0u) {
        allowed = false;
    }
    if (!allowed) {
        if (mmx_dp_r8(s, 0x87u) & 0x40u) {
            mmx_dp_w8(s, 0x87u, (uint8_t)(mmx_dp_r8(s, 0x87u) & (uint8_t)(~0x40u)));
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x17u);
            apu_queue_sound_long(s);
        }
        mmx_dp_w8(s, PLAYER_CHARGE_STATE, 0x00u);
        mmx_dp_w8(s, PLAYER_CHARGE_LEVEL, 0x00u);
        mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x00u);
        return;
    }

    if (mmx_dp_r8(s, PLAYER_CHARGE_LEVEL) != 0u && mmx_dp_r8(s, OBJ_SCREEN_FLAGS) != 0u) {
        uint8_t ft = (uint8_t)(mmx_dp_r8(s, PLAYER_CHARGE_FLASH_TIMER) - 1u);
        mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, ft);
        if (ft == 0u) {
            mmx_dp_w8(s, PLAYER_CHARGE_FLASH_TIMER, 0x02u);
            uint8_t idx = mmx_dp_r8(s, 0x82u);
            uint16_t pal = mmx_rom_r16(s, s->db, (uint16_t)(0xBAD2u + idx));
            if (pal != 0u) {
                s->x = 0x0010u;
                s->y = pal;
                palette_load_set_at(s);
            } else {
                s->y = (uint16_t)(0x0100u + mmx_dp_r8(s, PLAYER_WEAPON));
                palette_load_set(s);
            }
            mmx_dp_w8(s, 0x82u, (uint8_t)(idx ^ 0x02u));
        }
    }

    if (mmx_dp_r8(s, PLAYER_SCRIPT_HOLD) != 0u) {
        return;
    }
    switch (mmx_dp_r8(s, PLAYER_CHARGE_STATE)) {
        case 0x00u:
            player_charge_wait_hold(s);
            break;
        case 0x02u:
            player_charge_level_1(s);
            break;
        case 0x04u:
            player_charge_level_2(s);
            break;
    }
}
