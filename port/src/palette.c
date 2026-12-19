#include "mmx_routines.h"

void stage_palettes_load(MmxState *s) {
    uint16_t extra = 0u;
    uint16_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    if (lvl == 0x0004u) {
        if (mmx_wram_r16(s, WRAM_WEAPON_ENERGY + 14u) & 0x4000u) {
            extra = 0x000Au;
        }
    } else if (lvl == 0x0006u) {
        if (mmx_wram_r16(s, WRAM_WEAPON_ENERGY + 8u) & 0x4000u) {
            extra = 0x000Au;
        }
    }
    mmx_dp_w16(s, 0x02u, extra);

    uint16_t var_off = (uint16_t)(((uint16_t)mmx_wram_r8(s, WRAM_STAGE_PALETTE_VARIANT) << 1) + extra);
    mmx_dp_w16(s, 0x00u, var_off);

    uint16_t y = mmx_rom_r16(s, s->db, (uint16_t)(0xA260u + (lvl << 1)));
    y = mmx_rom_r16(s, s->db, (uint16_t)(0xA260u + (uint16_t)(y + var_off)));

    for (;;) {
        uint16_t src = mmx_rom_r16(s, s->db, (uint16_t)(0xA260u + y));
        if (src == 0xFFFFu) {
            break;
        }
        mmx_dp_w16(s, 0x10u, src);
        mmx_dp_w16(s, 0x12u, 0x0085u);
        uint16_t dst_off = (uint16_t)((uint16_t)mmx_rom_r8(s, s->db, (uint16_t)(0xA262u + y)) << 1);
        for (uint16_t k = 0u; k < 32u; k += 2u) {
            mmx_wram_w16(s, WRAM_PALETTE_BUFFER + (uint16_t)(dst_off + k), mmx_rom_r16(s, 0x85u, (uint16_t)(src + k)));
        }
        mmx_dp_w16(s, 0x02u, 0x0000u);
        y = (uint16_t)(y + 3u);
    }
    mmx_wram_w16(s, WRAM_PALETTE_UPLOAD_FLAG, (uint16_t)(mmx_wram_r16(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
}

void stage_palettes_load_long(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    stage_palettes_load(s);
    s->dp = saved_dp;
}
