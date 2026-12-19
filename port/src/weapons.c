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
