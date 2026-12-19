#include "mmx_routines.h"

static uint8_t read_bus24_u8(const MmxState *s, uint8_t bank, uint16_t addr) {
    if (bank == 0x7Eu) {
        return mmx_wram_r8(s, addr);
    }
    if (bank == 0x7Fu) {
        return mmx_wram_r8(s, 0x10000u + addr);
    }
    return mmx_rom_r8(s, bank, addr);
}

static void block_map_offset_core(MmxState *s, uint16_t layout_base) {
    mmx_dp_w16(s, 0x10u, layout_base);
    mmx_dp_w16(s, 0x12u, 0x007Eu);

    uint16_t sx = mmx_dp_r16(s, WRAM_SCRATCH + 0u);
    uint16_t sy = mmx_dp_r16(s, WRAM_SCRATCH + 2u);

    uint16_t row = (uint16_t)((sy & 0x00F0u) << 1);
    mmx_dp_w16(s, WRAM_SCRATCH + 4u, row);
    uint16_t col = (uint16_t)(((sx & 0x00FFu) >> 3) & 0xFFFEu);
    uint16_t intra = (uint16_t)(col + row);
    mmx_dp_w16(s, WRAM_SCRATCH + 6u, intra);

    uint16_t scr_x = (uint16_t)((sx >> 8) & 0x001Fu);
    mmx_dp_w16(s, WRAM_SCRATCH + 4u, scr_x);
    uint16_t scr_y = (uint16_t)((sy & 0x1F00u) >> 3);
    uint16_t layout_idx = (uint16_t)(scr_y + scr_x);

    uint16_t screen_id = mmx_wram_r8(s, (uint32_t)(layout_base + layout_idx));
    uint16_t offset = (uint16_t)(((screen_id << 9) & 0xFFFFu) + intra);
    s->x = offset;
}

void block_map_offset_at(MmxState *s) {
    block_map_offset_core(s, 0xE800u);
}

void block_map_offset_at_long(MmxState *s) {
    block_map_offset_core(s, 0xE800u);
}

void block_map_layer2_offset_at(MmxState *s) {
    block_map_offset_core(s, 0xEC00u);
}

void terrain_probe_tile(MmxState *s) {
    uint16_t obj = s->x;
    uint16_t saved_dp = s->dp;
    uint16_t saved_x = s->x;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;

    int16_t px = (int8_t)mmx_wram_r8(s, (uint32_t)(obj + OBJ_PROBE_X));
    uint16_t wx = (uint16_t)(mmx_wram_r16(s, (uint32_t)(obj + OBJ_X_POS)) + (uint16_t)px);
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, wx);

    int16_t py = (int8_t)mmx_wram_r8(s, (uint32_t)(obj + OBJ_PROBE_Y));
    uint16_t wy = (uint16_t)(mmx_wram_r16(s, (uint32_t)(obj + OBJ_Y_POS)) + (uint16_t)py);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, wy);
    mmx_wram_w16(s, WRAM_SCRATCH + 10u, (uint16_t)(wy & 0xFFF0u));
    mmx_wram_w8(s, WRAM_SCRATCH + 12u, (uint8_t)((wx & 0x0Fu) + 1u));
    mmx_wram_w8(s, WRAM_SCRATCH + 14u, (uint8_t)((wy & 0x0Fu) + 1u));

    s->dp = 0x0000u;
    block_map_offset_at(s);
    uint16_t block_id = mmx_wram_r16(s, WRAM_LAYER1_BLOCK_MAP + s->x);
    uint16_t col_lo = mmx_wram_r16(s, WRAM_STAGE_COLLISION_PTR);
    uint8_t col_bank = mmx_wram_r8(s, WRAM_STAGE_COLLISION_PTR + 2u);
    mmx_wram_w16(s, 0x0010u, col_lo);
    mmx_wram_w16(s, 0x0012u, mmx_wram_r16(s, WRAM_STAGE_COLLISION_PTR + 2u));

    uint8_t tile = read_bus24_u8(s, col_bank, (uint16_t)(col_lo + block_id));
    s->a = (uint16_t)tile;

    s->dp = saved_dp;
    s->x = saved_x;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void object_probe_tile(MmxState *s) {
    uint16_t saved_x = s->x;
    s->x = s->dp;
    terrain_probe_tile(s);
    s->x = saved_x;
}

void object_probe_tile_long(MmxState *s) {
    object_probe_tile(s);
}

void block_map_write(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    block_map_offset_at(s);
    mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + s->x, mmx_wram_r16(s, WRAM_SCRATCH + 8u));
    s->dp = saved_dp;
}

void block_map_write_long(MmxState *s) {
    block_map_write(s);
}

void block_map_inc(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    block_map_offset_at(s);
    uint16_t val = (uint16_t)(mmx_wram_r16(s, WRAM_LAYER1_BLOCK_MAP + s->x) + 1u);
    mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + s->x, val);
    s->dp = saved_dp;
}

void block_map_inc_long(MmxState *s) {
    block_map_inc(s);
}

void player_test_wall_ahead(MmxState *s) {
    uint16_t hb = mmx_dp_r16(s, OBJ_HITBOX);
    uint8_t bank = s->db;
    uint8_t attr = mmx_dp_r8(s, OBJ_ATTR);
    uint8_t w = (uint8_t)(mmx_rom_r8(s, bank, (uint16_t)(hb + 7u)) + 1u);
    if (!(attr & 0x40u)) {
        w = (uint8_t)(0u - w);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(w + mmx_rom_r8(s, bank, (uint16_t)(hb + 5u))));

    uint8_t y6 = mmx_rom_r8(s, bank, (uint16_t)(hb + 6u));
    uint8_t y8 = mmx_rom_r8(s, bank, (uint16_t)(hb + 8u));
    uint8_t y9 = mmx_rom_r8(s, bank, (uint16_t)(hb + 9u));

    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(y6 + y8 - y9));
    object_probe_tile(s);
    if ((s->a & 0x3Fu) >= 0x34u) {
        s->c = true;
        s->x8 = true;
        return;
    }

    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(y6 - y8 + y9));
    object_probe_tile(s);
    if ((s->a & 0x3Fu) >= 0x34u) {
        s->c = true;
        s->x8 = true;
        return;
    }

    uint8_t mask = (attr & 0x40u) ? 0x01u : 0x02u;
    s->c = ((mmx_dp_r8(s, PLAYER_CONTACT_FLAGS) & mask) != 0u);
    s->x8 = true;
}
