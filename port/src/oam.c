#include "mmx_routines.h"

void oam_piece_position(MmxState *s) {
    uint16_t ptr = mmx_dp_r16(s, 0x18u);
    uint8_t bank = mmx_dp_r8(s, 0x1Au);
    uint8_t attr = mmx_rom_r8(s, bank, (uint16_t)(ptr + 4u));
    uint8_t size_bit = (uint8_t)((attr & 0x20u) << 2);
    mmx_dp_w8(s, 0x0Du, size_bit);
    mmx_dp_w16(s, 0x08u, size_bit != 0u ? 0xFFF0u : 0xFFF8u);

    uint16_t dx = (uint16_t)(int16_t)(int8_t)mmx_rom_r8(s, bank, (uint16_t)(ptr + 1u));
    if ((mmx_dp_r8(s, 0x0Bu) & 0x40u) != 0u) {
        dx = (uint16_t)((dx ^ 0xFFFFu) + mmx_dp_r16(s, 0x08u) + 1u);
    }
    uint16_t px = (uint16_t)(dx + mmx_dp_r16(s, 0x00u));
    mmx_wram_w16(s, WRAM_OAM_BUFFER + s->x, px);
    mmx_dp_w16(s, 0x04u, px);
    uint16_t cx = (uint16_t)(px + 0x0010u);
    s->a = cx;
    s->m8 = false;
    if (cx >= 0x010Fu) {
        s->c = true;
        s->z = (cx == 0x010Fu);
        s->n = (((uint16_t)(cx - 0x010Fu)) & 0x8000u) != 0u;
        return;
    }

    uint16_t dy = (uint16_t)(int16_t)(int8_t)mmx_rom_r8(s, bank, (uint16_t)(ptr + 2u));
    uint16_t py = (uint16_t)(dy + mmx_dp_r16(s, 0x02u));
    mmx_wram_w16(s, WRAM_OAM_BUFFER + 1u + s->x, py);
    uint16_t cy = (uint16_t)(py + 0x000Fu);
    s->a = cy;
    s->c = (cy >= 0x00EFu);
    s->z = (cy == 0x00EFu);
    s->n = (((uint16_t)(cy - 0x00EFu)) & 0x8000u) != 0u;
}

static bool oam_draw_object_core(MmxState *s) {
    uint16_t obj = s->x;
    uint8_t attr = mmx_wram_r8(s, (uint16_t)(s->dp + 0x11u + obj));
    mmx_dp_w8(s, 0x0Bu, (uint8_t)(attr & 0x40u));
    mmx_dp_w8(s, 0x0Fu, (uint8_t)(attr & 0x3Fu));
    mmx_dp_w8(s, 0x10u, mmx_wram_r8(s, (uint16_t)(s->dp + 0x18u + obj)));

    int8_t yoff = (int8_t)mmx_wram_r8(s, (uint16_t)(s->dp + 0x19u + obj));
    mmx_dp_w16(s, 0x18u, (uint16_t)(int16_t)yoff);

    uint16_t oy = (uint16_t)(mmx_wram_r16(s, (uint16_t)(s->dp + 0x08u + obj)) + mmx_dp_r16(s, 0x18u) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    mmx_dp_w16(s, 0x02u, oy);
    uint16_t ox = (uint16_t)(mmx_wram_r16(s, (uint16_t)(s->dp + 0x05u + obj)) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    mmx_dp_w16(s, 0x00u, ox);

    uint16_t anim = mmx_wram_r8(s, (uint16_t)(s->dp + 0x16u + obj));
    mmx_dp_w16(s, 0x14u, anim);
    uint16_t aidx = (uint16_t)(anim * 3u);
    mmx_dp_w16(s, 0x1Cu, mmx_rom_r16(s, 0x8Du, (uint16_t)(0x8000u + aidx)));
    mmx_dp_w16(s, 0x1Eu, mmx_rom_r16(s, 0x8Du, (uint16_t)(0x8002u + aidx)));

    uint16_t frame = (uint16_t)(mmx_wram_r8(s, (uint16_t)(s->dp + 0x17u + obj)) & 0x7Fu);
    mmx_dp_w16(s, 0x14u, frame);
    uint16_t fidx = (uint16_t)(frame * 3u);
    uint16_t list_addr = mmx_dp_r16(s, 0x1Cu);
    uint8_t list_bank = mmx_dp_r8(s, 0x1Eu);
    uint16_t frame_lo = mmx_rom_r16(s, list_bank, (uint16_t)(list_addr + fidx));
    uint16_t frame_hi = mmx_rom_r16(s, list_bank, (uint16_t)(list_addr + fidx + 1u));
    mmx_dp_w16(s, 0x18u, frame_lo);
    mmx_dp_w16(s, 0x19u, frame_hi);

    uint16_t oam_x = (uint16_t)((mmx_dp_r8(s, 0xE4u) & 0x7Fu) << 2);
    uint8_t count = mmx_rom_r8(s, mmx_dp_r8(s, 0x1Au), mmx_dp_r16(s, 0x18u));
    mmx_dp_w8(s, 0x0Cu, count);
    s->m8 = true;

    do {
        s->x = oam_x;
        oam_piece_position(s);
        s->m8 = true;
        if (!s->c) {
            uint16_t ptr = mmx_dp_r16(s, 0x18u);
            uint8_t bank = mmx_dp_r8(s, 0x1Au);
            uint8_t tile = (uint8_t)(mmx_rom_r8(s, bank, (uint16_t)(ptr + 3u)) + mmx_dp_r8(s, 0x10u));
            mmx_wram_w8(s, WRAM_OAM_BUFFER + 2u + oam_x, tile);
            uint8_t pattr = mmx_rom_r8(s, bank, (uint16_t)(ptr + 4u));
            pattr = (uint8_t)(((pattr & 0xCEu) | mmx_dp_r8(s, 0x0Fu)) ^ mmx_dp_r8(s, 0x0Bu));
            mmx_wram_w8(s, WRAM_OAM_BUFFER + 3u + oam_x, pattr);
            oam_x = (uint16_t)(oam_x + 4u);

            uint8_t hi = mmx_dp_r8(s, 0xE6u);
            uint8_t xbit = mmx_dp_r8(s, 0x05u) & 1u;
            hi = (uint8_t)((hi >> 1) | (xbit << 7));
            uint8_t d0 = mmx_dp_r8(s, 0x0Du);
            uint8_t sbit = (d0 >> 7) & 1u;
            mmx_dp_w8(s, 0x0Du, (uint8_t)(d0 << 1));
            hi = (uint8_t)((hi >> 1) | (sbit << 7));
            mmx_dp_w8(s, 0xE6u, hi);

            uint8_t e4 = (uint8_t)(mmx_dp_r8(s, 0xE4u) + 1u);
            mmx_dp_w8(s, 0xE4u, e4);
            if ((e4 & 0x03u) == 0u) {
                uint8_t e5 = mmx_dp_r8(s, 0xE5u);
                mmx_wram_w8(s, WRAM_OAM_BUFFER + 512u + e5, hi);
                mmx_dp_w8(s, 0xE5u, (uint8_t)(e5 + 1u));
                if (e5 >= 0x1Fu) {
                    s->x = oam_x;
                    return true;
                }
            }
        }
        uint16_t next_ptr = (uint16_t)(mmx_dp_r16(s, 0x18u) + 4u);
        mmx_dp_w16(s, 0x18u, next_ptr);
        count = (uint8_t)(mmx_dp_r8(s, 0x0Cu) - 1u);
        mmx_dp_w8(s, 0x0Cu, count);
    } while (count != 0u);

    s->x = oam_x;
    return false;
}

void oam_draw_object(MmxState *s) {
    (void)oam_draw_object_core(s);
}

static bool oam_draw_list_range(MmxState *s, uint8_t count_dp, uint16_t list_addr) {
    mmx_dp_w8(s, 0x0Eu, 0u);
    while (mmx_dp_r8(s, 0x0Eu) < mmx_dp_r8(s, count_dp)) {
        uint16_t idx = (uint16_t)(mmx_dp_r8(s, 0x0Eu) << 1);
        s->x = mmx_wram_r16(s, list_addr + idx);
        if (oam_draw_object_core(s)) {
            return true;
        }
        mmx_dp_w8(s, 0x0Eu, (uint8_t)(mmx_dp_r8(s, 0x0Eu) + 1u));
    }
    return false;
}

static bool oam_draw_lists_front_core(MmxState *s) {
    if (oam_draw_list_range(s, 0xE7u, WRAM_SPRITE_LISTS)) {
        return true;
    }
    if (oam_draw_list_range(s, 0xE8u, WRAM_SPRITE_LISTS + 64u)) {
        return true;
    }
    if (oam_draw_list_range(s, 0xE9u, WRAM_SPRITE_LISTS + 128u)) {
        return true;
    }
    return false;
}

void oam_draw_lists_front(MmxState *s) {
    (void)oam_draw_lists_front_core(s);
}

static bool oam_draw_lists_back_core(MmxState *s) {
    if (oam_draw_list_range(s, 0xEAu, WRAM_SPRITE_LISTS + 192u)) {
        return true;
    }
    if (oam_draw_list_range(s, 0xEBu, WRAM_SPRITE_LISTS + 256u)) {
        return true;
    }
    if (oam_draw_list_range(s, 0xECu, WRAM_SPRITE_LISTS + 320u)) {
        return true;
    }
    return false;
}

void oam_draw_lists_back(MmxState *s) {
    (void)oam_draw_lists_back_core(s);
}

static bool oam_draw_obj_list_0c38_core(MmxState *s) {
    static const uint16_t slots[3] = { 0x0C38u, 0x0C58u, 0x0C78u };
    for (int i = 0; i < 3; i++) {
        uint16_t base = slots[i];
        if (mmx_wram_r8(s, base) != 0u && mmx_wram_r8(s, base + 14u) != 0u) {
            s->x = base;
            if (oam_draw_object_core(s)) {
                return true;
            }
        }
    }
    return false;
}

void oam_draw_obj_list_0c38(MmxState *s) {
    (void)oam_draw_obj_list_0c38_core(s);
}

static bool oam_draw_player_core(MmxState *s) {
    s->x = 0x0BA8u;
    if (mmx_wram_r8(s, (uint16_t)(s->dp + 0x0Eu + s->x)) != 0u) {
        return oam_draw_object_core(s);
    }
    return false;
}

void oam_draw_player(MmxState *s) {
    (void)oam_draw_player_core(s);
}

static void hud_draw_bar_segments(MmxState *s, uint16_t oam_base, uint8_t filled, uint8_t empty) {
    mmx_dp_w8(s, 0x00u, filled);
    mmx_dp_w8(s, 0x01u, 0x40u);
    uint16_t x = 0x0004u;
    while (mmx_dp_r8(s, 0x00u) != 0u) {
        uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x00u) - 8u);
        mmx_dp_w8(s, 0x00u, rem);
        if ((rem & 0x80u) == 0u) {
            uint8_t y = mmx_dp_r8(s, 0x01u);
            mmx_wram_w8(s, oam_base + 1u + x, y);
            mmx_dp_w8(s, 0x01u, (uint8_t)(y - 0x10u));
            mmx_wram_w8(s, oam_base + 2u + x, 0x80u);
            x = (uint16_t)(x + 4u);
        } else {
            uint8_t shift = (uint8_t)(rem << 1);
            mmx_dp_w8(s, 0x00u, shift);
            uint8_t y = (uint8_t)(mmx_dp_r8(s, 0x01u) - shift);
            mmx_wram_w8(s, oam_base + 1u + x, y);
            mmx_dp_w8(s, 0x01u, (uint8_t)(y - 0x10u));
            mmx_wram_w8(s, oam_base + 2u + x, 0x80u);
            x = (uint16_t)(x + 4u);
            break;
        }
    }

    mmx_dp_w8(s, 0x00u, empty);
    for (;;) {
        uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x00u) - 8u);
        mmx_dp_w8(s, 0x00u, rem);
        if ((rem & 0x80u) == 0u) {
            uint8_t y = mmx_dp_r8(s, 0x01u);
            mmx_wram_w8(s, oam_base + 1u + x, y);
            mmx_dp_w8(s, 0x01u, (uint8_t)(y - 0x10u));
            mmx_wram_w8(s, oam_base + 2u + x, 0x82u);
            x = (uint16_t)(x + 4u);
        } else {
            uint8_t shift = (uint8_t)(rem << 1);
            mmx_dp_w8(s, 0x00u, shift);
            uint8_t y = (uint8_t)(mmx_dp_r8(s, 0x01u) - shift);
            mmx_wram_w8(s, oam_base + 1u + x, y);
            mmx_dp_w8(s, 0x01u, (uint8_t)(y - 0x10u));
            mmx_wram_w8(s, oam_base + 2u + x, 0x82u);
            x = (uint16_t)(x + 4u);
            break;
        }
    }
    mmx_wram_w8(s, oam_base + 1u + x, mmx_dp_r8(s, 0x01u));
    mmx_wram_w8(s, oam_base + 2u + x, 0x84u);
}

void hud_health_bar_hidden(MmxState *s) {
    mmx_dp_w8(s, 0xE4u, 0x10u);
    mmx_dp_w8(s, 0xE5u, 0x04u);
}

void hud_health_bar_draw(MmxState *s) {
    mmx_dp_w8(s, 0xE4u, 0x10u);
    mmx_dp_w8(s, 0xE5u, 0x04u);
    uint8_t hp = mmx_wram_r8(s, WRAM_PLAYER_HEALTH);
    if ((hp & 0x80u) == 0u) {
        hud_health_bar_hidden(s);
        return;
    }
    uint8_t val = (uint8_t)(hp & 0x7Fu);
    uint8_t max_hp = mmx_wram_r8(s, WRAM_MAX_HEALTH);
    if (val >= max_hp) {
        val = max_hp;
        mmx_wram_w8(s, WRAM_PLAYER_HEALTH, max_hp);
    }
    mmx_wram_w8(s, WRAM_PLAYER_HEALTH, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu));
    uint8_t empty = (uint8_t)(max_hp - mmx_wram_r8(s, WRAM_PLAYER_HEALTH));
    hud_draw_bar_segments(s, WRAM_OAM_BUFFER, val, empty);
}

void hud_health_bar_init(MmxState *s) {
    mmx_wram_w8(s, 0x1F11u, 0x02u);
    mmx_dp_w8(s, 0xE4u, 0x10u);
    mmx_dp_w8(s, 0xE5u, 0x04u);
    mmx_wram_w8(s, WRAM_PLAYER_HEALTH, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HEALTH) | 0x80u));
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 512u, 0xAAu);
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 513u, 0xAAu);
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 514u, 0xAAu);
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 515u, 0xAAu);
    for (uint16_t x = 0u; x < 0x1Cu; x += 4u) {
        mmx_wram_w8(s, WRAM_OAM_BUFFER + x, 0x08u);
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 1u + x, 0xE0u);
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 2u + x, 0x80u);
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 3u + x, 0x34u);
    }
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 1u, 0x50u);
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 2u, 0x86u);
    hud_health_bar_draw(s);
}

void hud_health_bar_hide(MmxState *s) {
    for (int16_t x = 0x18; x >= 0; x -= 4) {
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 1u + (uint16_t)x, 0xE0u);
    }
    mmx_wram_w8(s, 0x1F11u, 0x06u);
    hud_health_bar_hidden(s);
}

void hud_health_bar_update(MmxState *s) {
    switch (mmx_wram_r8(s, 0x1F11u)) {
        case 0u:
            hud_health_bar_init(s);
            break;
        case 2u:
            hud_health_bar_draw(s);
            break;
        case 4u:
            hud_health_bar_hide(s);
            break;
        case 6u:
            hud_health_bar_hidden(s);
            break;
        default:
            break;
    }
}

void hud_weapon_bar_hidden(MmxState *s) {
    (void)s;
}

void hud_weapon_bar_draw(MmxState *s) {
    uint16_t w = mmx_wram_r8(s, WRAM_PLAYER_WEAPON);
    uint8_t energy = mmx_wram_r8(s, WRAM_SUB_TANKS + 3u + w);
    if ((energy & 0x80u) == 0u) {
        hud_weapon_bar_hidden(s);
        return;
    }
    uint8_t val = (uint8_t)(energy & 0x3Fu);
    if (val >= 0x1Cu) {
        mmx_wram_w8(s, WRAM_SUB_TANKS + 3u + w, 0x5Cu);
        val = 0x1Cu;
    }
    uint8_t cleared = (uint8_t)((mmx_wram_r8(s, WRAM_SUB_TANKS + 3u + w) & 0x7Fu) | 0x40u);
    mmx_wram_w8(s, WRAM_SUB_TANKS + 3u + w, cleared);
    uint8_t cur = (uint8_t)(cleared & 0x3Fu);
    mmx_dp_w8(s, 0x02u, cur);
    hud_draw_bar_segments(s, WRAM_OAM_BUFFER + 28u, val, (uint8_t)(0x1Cu - cur));
}

void hud_weapon_bar_init(MmxState *s) {
    mmx_wram_w8(s, 0x1F12u, 0x02u);
    uint8_t w = mmx_wram_r8(s, WRAM_PLAYER_WEAPON);
    if (w == 0u) {
        mmx_wram_w8(s, 0x1F12u, 0x06u);
        return;
    }
    uint16_t addr = (uint16_t)(WRAM_WEAPON_ENERGY - 1u + w);
    mmx_wram_w8(s, addr, (uint8_t)(mmx_wram_r8(s, addr) | 0x80u));
    for (uint16_t x = 0u; x < 0x24u; x += 4u) {
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 28u + x, 0x18u);
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 29u + x, 0xE0u);
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 30u + x, 0x80u);
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 31u + x, 0x36u);
    }
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 29u, 0x50u);
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 30u, 0x20u);
    hud_weapon_bar_draw(s);
}

void hud_weapon_bar_hide(MmxState *s) {
    for (int16_t x = 0x1C; x >= 0; x -= 4) {
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 29u + (uint16_t)x, 0xE0u);
    }
    mmx_wram_w8(s, 0x1F12u, 0x06u);
}

void hud_weapon_bar_update(MmxState *s) {
    switch (mmx_wram_r8(s, 0x1F12u)) {
        case 0u:
            hud_weapon_bar_init(s);
            break;
        case 2u:
            hud_weapon_bar_draw(s);
            break;
        case 4u:
            hud_weapon_bar_hide(s);
            break;
        case 6u:
            hud_weapon_bar_hidden(s);
            break;
        default:
            break;
    }
}

void hud_boss_bar_hidden(MmxState *s) {
    (void)s;
}

void hud_boss_bar_draw(MmxState *s) {
    uint16_t boss = mmx_wram_r16(s, 0x1F0Eu);
    uint8_t hp = mmx_wram_r8(s, boss + 0x27u);
    if ((hp & 0x80u) == 0u) {
        return;
    }
    uint8_t val = (uint8_t)(hp & 0x7Fu);
    mmx_wram_w8(s, boss + 0x27u, val);
    hud_draw_bar_segments(s, WRAM_OAM_BUFFER + 64u, val, (uint8_t)(0x20u - val));
}

void hud_boss_bar_init(MmxState *s) {
    mmx_wram_w8(s, 0x1F10u, 0x02u);
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 515u, 0xAAu);
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 516u, 0xAAu);
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 517u, 0xAAu);
    for (uint16_t x = 0u; x < 0x20u; x += 4u) {
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 64u + x, 0xE8u);
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 65u + x, 0xE0u);
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 66u + x, 0x80u);
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 67u + x, 0x34u);
    }
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 65u, 0x50u);
    mmx_wram_w8(s, WRAM_OAM_BUFFER + 66u, 0xAAu);
    uint16_t boss = mmx_wram_r16(s, 0x1F0Eu);
    mmx_wram_w8(s, boss + 0x27u, (uint8_t)(mmx_wram_r8(s, boss + 0x27u) | 0x80u));
    hud_boss_bar_draw(s);
}

void hud_boss_bar_clear(MmxState *s) {
    for (int16_t x = 0x18; x >= 0; x -= 4) {
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 65u + (uint16_t)x, 0xE0u);
    }
    mmx_wram_w8(s, 0x1F10u, 0u);
    mmx_wram_w8(s, 0x1F0Eu, 0u);
    mmx_wram_w8(s, 0x1F0Fu, 0u);
}

void hud_boss_bar_hide(MmxState *s) {
    for (int16_t x = 0x18; x >= 0; x -= 4) {
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 65u + (uint16_t)x, 0xE0u);
    }
    mmx_wram_w8(s, 0x1F10u, 0x08u);
}

void hud_boss_bar_update(MmxState *s) {
    if (mmx_wram_r16(s, 0x1F0Eu) == 0u) {
        hud_boss_bar_hidden(s);
        return;
    }
    mmx_dp_w8(s, 0xE4u, 0x18u);
    mmx_dp_w8(s, 0xE5u, 0x06u);
    switch (mmx_wram_r8(s, 0x1F10u)) {
        case 0u:
            hud_boss_bar_init(s);
            break;
        case 2u:
            hud_boss_bar_draw(s);
            break;
        case 4u:
            hud_boss_bar_clear(s);
            break;
        case 6u:
            hud_boss_bar_hide(s);
            break;
        case 8u:
            hud_boss_bar_hidden(s);
            break;
        default:
            break;
    }
}

void oam_build(MmxState *s) {
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    uint8_t saved_db = s->db;

    s->m8 = true;
    s->x8 = false;
    hud_health_bar_update(s);
    hud_weapon_bar_update(s);
    hud_boss_bar_update(s);

    s->db = 0x8Du;
    bool overflow = oam_draw_lists_front_core(s);
    if (!overflow) {
        overflow = oam_draw_obj_list_0c38_core(s);
    }
    if (!overflow) {
        overflow = oam_draw_player_core(s);
    }
    if (!overflow) {
        overflow = oam_draw_lists_back_core(s);
    }

    if (!overflow) {
        uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0xE4u) & 0x03u);
        if (rem != 0u) {
            uint8_t hi = mmx_dp_r8(s, 0xE6u);
            do {
                hi >>= 2;
                rem = (uint8_t)((rem + 1u) & 0x03u);
            } while (rem != 0u);
            mmx_dp_w8(s, 0xE6u, hi);
            mmx_wram_w8(s, WRAM_OAM_BUFFER + 512u + mmx_dp_r8(s, 0xE5u), hi);
        }
        uint8_t e3 = mmx_dp_r8(s, 0xE3u);
        uint8_t e4 = mmx_dp_r8(s, 0xE4u);
        uint8_t cnt = (e3 > e4) ? (uint8_t)(e3 - e4) : 1u;
        mmx_dp_w8(s, 0x00u, cnt);
        uint16_t x = (uint16_t)((e4 & 0x7Fu) << 2);
        while (cnt != 0u) {
            mmx_wram_w8(s, WRAM_OAM_BUFFER + 1u + x, 0xE0u);
            x = (uint16_t)(x + 4u);
            cnt--;
            mmx_dp_w8(s, 0x00u, cnt);
        }
    }

    mmx_dp_w8(s, 0xE3u, mmx_dp_r8(s, 0xE4u));
    mmx_dp_w16(s, 0xE4u, 0u);
    mmx_dp_w16(s, 0xE6u, 0u);
    mmx_dp_w16(s, 0xE8u, 0u);
    mmx_dp_w16(s, 0xEAu, 0u);
    mmx_dp_w16(s, 0xEBu, 0u);

    s->db = saved_db;
    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}
