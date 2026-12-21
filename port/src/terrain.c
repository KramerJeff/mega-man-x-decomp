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

void player_test_ceiling(MmxState *s) {
    uint16_t hb = mmx_dp_r16(s, OBJ_HITBOX);
    uint8_t bank = s->db;
    uint8_t y6 = read_bus24_u8(s, bank, (uint16_t)(hb + 6u));
    uint8_t y8 = read_bus24_u8(s, bank, (uint16_t)(hb + 8u));
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(y6 - y8 - 2u));

    uint8_t x5 = read_bus24_u8(s, bank, (uint16_t)(hb + 5u));
    uint8_t x7 = read_bus24_u8(s, bank, (uint16_t)(hb + 7u));
    const uint8_t xs[3] = { x5, (uint8_t)(x5 + x7), (uint8_t)(x5 - x7) };

    uint8_t tile = 0u;
    bool hit = false;
    for (int i = 0; i < 3; i++) {
        mmx_dp_w8(s, OBJ_PROBE_X, xs[i]);
        object_probe_tile(s);
        tile = (uint8_t)(s->a & 0x3Fu);
        if (tile >= 0x34u) {
            hit = true;
            break;
        }
    }

    s->x8 = true;
    if (!hit) {
        s->c = false;
        return;
    }
    if (tile == 0x3Cu && (mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x01u) != 0u) {
        s->c = false;
        return;
    }
    s->c = true;
}

static void terrain_set_ret8(MmxState *s, uint8_t v) {
    s->a = (uint16_t)((s->a & 0xFF00u) | v);
    s->z = (v == 0u);
    s->n = ((v & 0x80u) != 0u);
}

static uint8_t terrain_signed_hb5(const MmxState *s, uint16_t obj, uint16_t hb) {
    uint8_t v = read_bus24_u8(s, s->db, (uint16_t)(hb + 5u));
    if ((mmx_wram_r8(s, obj + OBJ_ATTR) & 0x40u) != 0u) {
        v = (uint8_t)(0u - v);
    }
    return v;
}

void terrain_tile_empty(MmxState *s) {
    terrain_set_ret8(s, 0x00u);
}

void terrain_apply_push(MmxState *s) {
    if (mmx_dp_r8(s, 0x14u) != 0u) {
        mmx_wram_w16(s, s->x + OBJ_X_POS, mmx_dp_r16(s, 0x10u));
        mmx_wram_w16(s, s->x + OBJ_Y_POS, mmx_dp_r16(s, 0x12u));
    }
}

void terrain_wall_solid(MmxState *s) {
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    mmx_dp_w8(s, WRAM_SCRATCH + 1u, 0u);
    uint8_t dx = (uint8_t)(0x11u - mmx_dp_r8(s, WRAM_SCRATCH + 12u));
    uint8_t hi = 0u;
    if ((mmx_wram_r8(s, obj + OBJ_PROBE_X) & 0x80u) == 0u) {
        hi = 0xFFu;
        mmx_dp_w8(s, WRAM_SCRATCH + 1u, 0xFFu);
        dx = (uint8_t)(0u - mmx_dp_r8(s, WRAM_SCRATCH + 12u));
    }
    uint16_t cur = mmx_wram_r16(s, obj + OBJ_X_POS);
    uint16_t delta = (uint16_t)(dx | ((uint16_t)hi << 8));
    mmx_wram_w16(s, obj + OBJ_X_POS, (uint16_t)(cur + delta));
    terrain_set_ret8(s, 0x01u);
}

void terrain_wall_ladder(MmxState *s) {
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    uint16_t prev = mmx_wram_r16(s, obj + OBJ_PREV_X);
    uint16_t cur = mmx_wram_r16(s, obj + OBJ_X_POS);
    uint16_t round_up = (prev >= cur) ? 1u : 0u;
    mmx_dp_w16(s, WRAM_SCRATCH + 6u, round_up);
    uint16_t sum = (uint16_t)(prev + cur);
    uint16_t mid = (uint16_t)((sum >> 1) + ((sum & 1u) ? round_up : 0u));
    mmx_wram_w16(s, obj + OBJ_X_POS, mid);
    if (mmx_wram_r16(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, 0x0C26u, (uint8_t)(mmx_wram_r8(s, 0x0C26u) | 0x08u));
    }
    terrain_set_ret8(s, 0xFFu);
}

static void terrain_wall_spike_finish(MmxState *s) {
    terrain_wall_solid(s);
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, 0x1F1Bu, (uint8_t)(mmx_wram_r8(s, 0x0BB9u) & 0x40u));
        if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) == 0u) {
            player_take_damage(s);
            s->x8 = false;
        }
    }
    terrain_set_ret8(s, 0x01u);
}

void terrain_wall_spike_armored(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        if ((mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 15u) & 0x40u) != 0u) {
            terrain_wall_solid(s);
            return;
        }
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x08u);
    }
    terrain_wall_spike_finish(s);
}

void terrain_wall_hazard_8(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x08u);
    }
    terrain_wall_spike_finish(s);
}

void terrain_wall_spike_fatal(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x7Fu);
    }
    terrain_wall_spike_finish(s);
}

void terrain_wall_probe(MmxState *s) {
    terrain_probe_tile(s);
    uint16_t obj = s->x;
    mmx_dp_w16(s, 0x10u, mmx_wram_r16(s, obj + OBJ_X_POS));
    mmx_dp_w16(s, 0x12u, mmx_wram_r16(s, obj + OBJ_Y_POS));
    uint8_t tile = (uint8_t)(s->a & 0xFFu);
    mmx_wram_w8(s, obj + OBJ_WALL_TILE, tile);
    mmx_dp_w16(s, 0x2Cu, obj);

    uint8_t t = (uint8_t)(tile & 0x3Fu);
    if (t == 0x11u) {
        terrain_wall_ladder(s);
    } else if (t == 0x33u) {
        terrain_wall_spike_armored(s);
    } else if (t >= 0x34u && t <= 0x3Du) {
        terrain_wall_solid(s);
    } else if (t == 0x3Eu) {
        terrain_wall_hazard_8(s);
    } else if (t == 0x3Fu) {
        terrain_wall_spike_fatal(s);
    } else {
        terrain_tile_empty(s);
    }

    bool res_z = s->z;
    bool res_n = s->n;
    s->x = mmx_dp_r16(s, 0x2Cu);
    uint8_t bit = ((mmx_wram_r8(s, s->x + OBJ_PROBE_X) & 0x80u) != 0u) ? 0x02u : 0x01u;
    uint8_t flags = mmx_wram_r8(s, s->x + OBJ_TERRAIN_FLAGS);
    if (res_z) {
        mmx_wram_w8(s, s->x + OBJ_TERRAIN_FLAGS, (uint8_t)(flags & (uint8_t)(~bit)));
        terrain_apply_push(s);
        terrain_set_ret8(s, 0x00u);
    } else if (res_n) {
        mmx_wram_w8(s, s->x + OBJ_TERRAIN_FLAGS, (uint8_t)(flags & (uint8_t)(~bit)));
        terrain_apply_push(s);
        terrain_set_ret8(s, 0x01u);
    } else {
        mmx_wram_w8(s, s->x + OBJ_TERRAIN_FLAGS, (uint8_t)(flags | bit));
        terrain_apply_push(s);
        terrain_set_ret8(s, 0x01u);
    }
}

void terrain_test_walls(MmxState *s) {
    uint16_t obj = s->x;
    uint16_t dx = (uint16_t)(mmx_wram_r16(s, obj + OBJ_X_POS) - mmx_wram_r16(s, obj + OBJ_PREV_X));
    mmx_dp_w16(s, WRAM_SCRATCH, dx);
    if (dx == 0u) {
        s->m8 = false;
        s->x8 = false;
        return;
    }
    uint16_t hb = mmx_wram_r16(s, obj + OBJ_HITBOX);
    uint8_t px = terrain_signed_hb5(s, obj, hb);
    uint8_t hw = read_bus24_u8(s, s->db, (uint16_t)(hb + 7u));
    if ((dx & 0x0080u) != 0u) {
        px = (uint8_t)(px - hw);
    } else {
        px = (uint8_t)(px + hw);
    }
    mmx_wram_w8(s, obj + OBJ_PROBE_X, px);

    uint8_t y6 = read_bus24_u8(s, s->db, (uint16_t)(hb + 6u));
    mmx_wram_w8(s, obj + OBJ_PROBE_Y, y6);
    terrain_wall_probe(s);
    if (!s->z) {
        s->m8 = false;
        s->x8 = false;
        return;
    }

    hb = mmx_wram_r16(s, obj + OBJ_HITBOX);
    y6 = read_bus24_u8(s, s->db, (uint16_t)(hb + 6u));
    uint8_t y8 = read_bus24_u8(s, s->db, (uint16_t)(hb + 8u));
    uint8_t y9 = read_bus24_u8(s, s->db, (uint16_t)(hb + 9u));
    mmx_wram_w8(s, obj + OBJ_PROBE_Y, (uint8_t)(y6 - y8 + y9));
    terrain_wall_probe(s);
    if (!s->z) {
        s->m8 = false;
        s->x8 = false;
        return;
    }

    hb = mmx_wram_r16(s, obj + OBJ_HITBOX);
    y6 = read_bus24_u8(s, s->db, (uint16_t)(hb + 6u));
    y8 = read_bus24_u8(s, s->db, (uint16_t)(hb + 8u));
    y9 = read_bus24_u8(s, s->db, (uint16_t)(hb + 9u));
    mmx_wram_w8(s, obj + OBJ_PROBE_Y, (uint8_t)(y6 + y8 - y9));
    terrain_wall_probe(s);
    s->m8 = false;
    s->x8 = false;
}

void terrain_ceiling_air(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_UNDERWATER, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_UNDERWATER) & 0xFEu));
        mmx_wram_w16(s, WRAM_PLAYER_GRAVITY, 0x0040u);
        mmx_wram_w16(s, WRAM_PLAYER_MAX_FALL_SPEED, 0xFA80u);
    }
    terrain_set_ret8(s, 0x00u);
}

void terrain_ceiling_solid(MmxState *s) {
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    uint8_t dy = (uint8_t)(0x11u - mmx_dp_r8(s, WRAM_SCRATCH + 14u));
    mmx_wram_w16(s, obj + OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, obj + OBJ_Y_POS) + dy));
    terrain_set_ret8(s, 0x01u);
}

void terrain_ceiling_water(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_UNDERWATER, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_UNDERWATER) | 0x01u));
        mmx_wram_w8(s, WRAM_PLAYER_GRAVITY, 0x21u);
        mmx_wram_w16(s, WRAM_PLAYER_MAX_FALL_SPEED, 0xFD40u);
        mmx_wram_w16(s, 0x0C09u, 0xFF00u);
    }
    terrain_set_ret8(s, 0x00u);
}

void terrain_ceiling_tile_11(MmxState *s) {
    mmx_dp_w8(s, 0x1Eu, 0x63u);
    terrain_set_ret8(s, 0x00u);
}

static void terrain_ceiling_spike_finish(MmxState *s) {
    terrain_ceiling_solid(s);
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, 0x1F1Bu, (uint8_t)(mmx_wram_r8(s, 0x0BB9u) & 0x40u));
        if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) == 0u) {
            player_take_damage(s);
            s->x8 = false;
        }
    }
    terrain_set_ret8(s, 0x01u);
}

void terrain_ceiling_spike_armored(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        if ((mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 15u) & 0x40u) != 0u) {
            terrain_ceiling_solid(s);
            return;
        }
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x08u);
    }
    terrain_ceiling_spike_finish(s);
}

void terrain_ceiling_hazard_8(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x08u);
    }
    terrain_ceiling_spike_finish(s);
}

void terrain_ceiling_spike_fatal(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x7Fu);
    }
    terrain_ceiling_spike_finish(s);
}

void terrain_ceiling_probe(MmxState *s) {
    uint16_t obj = s->x;
    mmx_wram_w8(s, obj + OBJ_TERRAIN_FLAGS, (uint8_t)(mmx_wram_r8(s, obj + OBJ_TERRAIN_FLAGS) & 0xF7u));
    terrain_probe_tile(s);
    mmx_dp_w16(s, 0x10u, mmx_wram_r16(s, obj + OBJ_X_POS));
    mmx_dp_w16(s, 0x12u, mmx_wram_r16(s, obj + OBJ_Y_POS));
    uint8_t tile = (uint8_t)(s->a & 0xFFu);
    mmx_wram_w8(s, obj + OBJ_VERTICAL_TILE, tile);
    mmx_dp_w16(s, 0x2Cu, obj);

    uint8_t t = (uint8_t)(tile & 0x3Fu);
    if (t == 0x00u || t == 0x0Fu || t == 0x10u) {
        terrain_ceiling_air(s);
    } else if (t == 0x0Du || t == 0x0Eu) {
        terrain_ceiling_water(s);
    } else if (t == 0x11u) {
        terrain_ceiling_tile_11(s);
    } else if (t == 0x33u) {
        terrain_ceiling_spike_armored(s);
    } else if (t >= 0x34u && t <= 0x3Du) {
        terrain_ceiling_solid(s);
    } else if (t == 0x3Eu) {
        terrain_ceiling_hazard_8(s);
    } else if (t == 0x3Fu) {
        terrain_ceiling_spike_fatal(s);
    } else {
        terrain_tile_empty(s);
    }

    s->x = mmx_dp_r16(s, 0x2Cu);
    if (!s->z) {
        mmx_wram_w8(s, s->x + OBJ_TERRAIN_FLAGS, (uint8_t)(mmx_wram_r8(s, s->x + OBJ_TERRAIN_FLAGS) | 0x08u));
        terrain_apply_push(s);
        terrain_set_ret8(s, 0x01u);
    } else {
        terrain_apply_push(s);
    }
}

void terrain_floor_clear_player_flags(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F1Cu) & 0x80u) != 0u) {
        mmx_wram_w8(s, 0x0C21u, 0u);
        mmx_wram_w8(s, 0x0C22u, 0u);
    }
}

void terrain_floor_air(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_UNDERWATER, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_UNDERWATER) & 0xFEu));
        mmx_wram_w16(s, WRAM_PLAYER_GRAVITY, 0x0040u);
        mmx_wram_w16(s, WRAM_PLAYER_MAX_FALL_SPEED, 0xFA80u);
    }
    terrain_set_ret8(s, 0x00u);
}

void terrain_floor_solid(MmxState *s) {
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    uint16_t y14 = mmx_dp_r8(s, WRAM_SCRATCH + 14u);
    mmx_dp_w16(s, WRAM_SCRATCH, y14);
    uint16_t snap = (uint16_t)(mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x7Fu);
    uint16_t y = (uint16_t)(snap + mmx_wram_r16(s, obj + OBJ_Y_POS) - y14);
    mmx_wram_w16(s, obj + OBJ_Y_POS, y);
    s->a = y;
    mmx_wram_w8(s, obj + 0x2Fu, 0u);
    terrain_set_ret8(s, 0x01u);
}

static void terrain_slope_slide_x(MmxState *s, uint16_t obj, uint16_t sub_add, uint8_t hi_add) {
    uint32_t sub = (uint32_t)mmx_wram_r16(s, obj + OBJ_X_SUB) + (uint32_t)sub_add;
    mmx_wram_w16(s, obj + OBJ_X_SUB, (uint16_t)sub);
    uint8_t carry = (sub > 0xFFFFu) ? 1u : 0u;
    uint8_t xhi = (uint8_t)(mmx_wram_r8(s, obj + OBJ_X_POS + 1u) + hi_add + carry);
    mmx_wram_w8(s, obj + OBJ_X_POS + 1u, xhi);
    s->x = obj;
    terrain_test_walls(s);
}

static void terrain_slope_up_half_finish(MmxState *s) {
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    uint16_t y = (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH + 10u) + 0x000Fu - mmx_dp_r16(s, WRAM_SCRATCH) - mmx_dp_r16(s, WRAM_SCRATCH + 2u));
    mmx_wram_w16(s, obj + OBJ_Y_POS, y);
    s->a = y;
    if ((mmx_dp_r8(s, 0x18u) & 0x40u) != 0u) {
        terrain_slope_slide_x(s, obj, 0xFEE0u, 0xFFu);
    }
    terrain_set_ret8(s, 0x01u);
}

void terrain_floor_slope_up_half_lo(MmxState *s) {
    if ((mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x80u) == 0u) {
        terrain_tile_empty(s);
        return;
    }
    uint8_t h = (uint8_t)(mmx_dp_r8(s, WRAM_SCRATCH + 12u) >> 1);
    mmx_dp_w8(s, WRAM_SCRATCH, h);
    if ((uint8_t)(0x10u - h) < mmx_dp_r8(s, WRAM_SCRATCH + 14u)) {
        terrain_slope_up_half_finish(s);
    } else {
        terrain_tile_empty(s);
    }
}

void terrain_floor_slope_up_half_hi(MmxState *s) {
    if ((mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x80u) == 0u) {
        terrain_tile_empty(s);
        return;
    }
    uint8_t h = (uint8_t)((mmx_dp_r8(s, WRAM_SCRATCH + 12u) >> 1) + 8u);
    mmx_dp_w8(s, WRAM_SCRATCH, h);
    if ((uint8_t)(0x10u - h) < mmx_dp_r8(s, WRAM_SCRATCH + 14u)) {
        terrain_slope_up_half_finish(s);
    } else {
        terrain_tile_empty(s);
    }
}

static void terrain_slope_down_half_finish(MmxState *s) {
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    uint32_t sum = (uint32_t)mmx_dp_r16(s, WRAM_SCRATCH + 10u) + (uint32_t)mmx_dp_r16(s, WRAM_SCRATCH);
    uint16_t c = (sum > 0xFFFFu) ? 1u : 0u;
    uint16_t y = (uint16_t)((uint16_t)sum - mmx_dp_r16(s, WRAM_SCRATCH + 2u) - (1u - c));
    mmx_wram_w16(s, obj + OBJ_Y_POS, y);
    s->a = y;
    if ((mmx_dp_r8(s, 0x18u) & 0x40u) != 0u) {
        terrain_slope_slide_x(s, obj, 0x0120u, 0x00u);
    }
    terrain_set_ret8(s, 0x01u);
}

void terrain_floor_slope_down_half_hi(MmxState *s) {
    if ((mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x80u) == 0u) {
        terrain_tile_empty(s);
        return;
    }
    uint8_t h = (uint8_t)((mmx_dp_r8(s, WRAM_SCRATCH + 12u) >> 1) + 8u);
    mmx_dp_w8(s, WRAM_SCRATCH, h);
    if (h >= mmx_dp_r8(s, WRAM_SCRATCH + 14u)) {
        terrain_tile_empty(s);
        return;
    }
    terrain_slope_down_half_finish(s);
}

void terrain_floor_slope_down_half_lo(MmxState *s) {
    if ((mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x80u) == 0u) {
        terrain_tile_empty(s);
        return;
    }
    uint8_t h = (uint8_t)(mmx_dp_r8(s, WRAM_SCRATCH + 12u) >> 1);
    mmx_dp_w8(s, WRAM_SCRATCH, h);
    if (h >= mmx_dp_r8(s, WRAM_SCRATCH + 14u)) {
        terrain_tile_empty(s);
        return;
    }
    terrain_slope_down_half_finish(s);
}

static void terrain_slope_up_quarter_core(MmxState *s, uint8_t base_h) {
    mmx_dp_w16(s, WRAM_SCRATCH + 6u, base_h);
    if ((mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x80u) == 0u) {
        terrain_tile_empty(s);
        return;
    }
    uint8_t h = (uint8_t)(mmx_dp_r8(s, WRAM_SCRATCH + 12u) >> 2);
    mmx_dp_w8(s, WRAM_SCRATCH, h);
    if ((uint8_t)(base_h - h) >= mmx_dp_r8(s, WRAM_SCRATCH + 14u)) {
        terrain_tile_empty(s);
        return;
    }
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    uint32_t sum = (uint32_t)mmx_dp_r16(s, WRAM_SCRATCH + 10u) + (uint32_t)mmx_dp_r16(s, WRAM_SCRATCH + 6u);
    uint16_t c = (sum > 0xFFFFu) ? 1u : 0u;
    uint16_t tmp = (uint16_t)((uint16_t)sum - mmx_dp_r16(s, WRAM_SCRATCH) - (1u - c));
    uint16_t y = (uint16_t)(tmp - mmx_dp_r16(s, WRAM_SCRATCH + 2u));
    mmx_wram_w16(s, obj + OBJ_Y_POS, y);
    s->a = y;
    if ((mmx_dp_r8(s, 0x18u) & 0x40u) != 0u) {
        terrain_slope_slide_x(s, obj, 0xFF00u, 0xFFu);
    }
    terrain_set_ret8(s, 0x01u);
}

void terrain_floor_slope_up_quarter_0(MmxState *s) { terrain_slope_up_quarter_core(s, 0x10u); }
void terrain_floor_slope_up_quarter_1(MmxState *s) { terrain_slope_up_quarter_core(s, 0x0Cu); }
void terrain_floor_slope_up_quarter_2(MmxState *s) { terrain_slope_up_quarter_core(s, 0x08u); }
void terrain_floor_slope_up_quarter_3(MmxState *s) { terrain_slope_up_quarter_core(s, 0x04u); }

static void terrain_slope_down_quarter_core(MmxState *s, uint8_t base_h) {
    mmx_dp_w8(s, WRAM_SCRATCH + 6u, base_h);
    if ((mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x80u) == 0u) {
        terrain_tile_empty(s);
        return;
    }
    uint8_t h = (uint8_t)((mmx_dp_r8(s, WRAM_SCRATCH + 12u) >> 2) + base_h);
    mmx_dp_w8(s, WRAM_SCRATCH, h);
    if (h >= mmx_dp_r8(s, WRAM_SCRATCH + 14u)) {
        terrain_tile_empty(s);
        return;
    }
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    uint32_t sum = (uint32_t)mmx_dp_r16(s, WRAM_SCRATCH + 10u) + (uint32_t)mmx_dp_r16(s, WRAM_SCRATCH);
    uint16_t c = (sum > 0xFFFFu) ? 1u : 0u;
    uint16_t y = (uint16_t)((uint16_t)sum - mmx_dp_r16(s, WRAM_SCRATCH + 2u) - (1u - c));
    mmx_wram_w16(s, obj + OBJ_Y_POS, y);
    s->a = y;
    if ((mmx_dp_r8(s, 0x18u) & 0x40u) != 0u) {
        terrain_slope_slide_x(s, obj, 0x0100u, 0x00u);
    }
    terrain_set_ret8(s, 0x01u);
}

void terrain_floor_slope_down_quarter_3(MmxState *s) { terrain_slope_down_quarter_core(s, 0x0Cu); }
void terrain_floor_slope_down_quarter_2(MmxState *s) { terrain_slope_down_quarter_core(s, 0x08u); }
void terrain_floor_slope_down_quarter_1(MmxState *s) { terrain_slope_down_quarter_core(s, 0x04u); }
void terrain_floor_slope_down_quarter_0(MmxState *s) { terrain_slope_down_quarter_core(s, 0x00u); }

void terrain_floor_conveyor_right(MmxState *s) {
    terrain_floor_solid(s);
    if (s->z) {
        return;
    }
    mmx_dp_w16(s, 0x18u, 0x0000u);
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    terrain_slope_slide_x(s, obj, 0x0080u, 0x00u);
    terrain_set_ret8(s, 0x01u);
}

void terrain_floor_conveyor_left(MmxState *s) {
    terrain_floor_solid(s);
    if (s->z) {
        return;
    }
    mmx_dp_w16(s, 0x18u, 0xFFFFu);
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    terrain_slope_slide_x(s, obj, 0xFF80u, 0xFFu);
    terrain_set_ret8(s, 0x01u);
}

void terrain_floor_reprobe_above(MmxState *s) {
    uint16_t snap = (uint16_t)(mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x7Fu);
    mmx_dp_w16(s, WRAM_SCRATCH, snap);
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    mmx_wram_w16(s, obj + OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, obj + OBJ_Y_POS) + snap - 0x0010u));
    mmx_dp_w8(s, 0x1Au, mmx_dp_r8(s, 0x18u));
    terrain_probe_tile(s);
    uint8_t tile = (uint8_t)(s->a & 0xFFu);
    mmx_wram_w8(s, obj + OBJ_VERTICAL_TILE, tile);
    mmx_dp_w8(s, 0x18u, tile);
    mmx_dp_w16(s, 0x28u, (uint16_t)((tile & 0x3Fu) << 1));
    if ((mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x80u) == 0u) {
        uint16_t snap2 = (uint16_t)(mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x7Fu);
        mmx_dp_w16(s, WRAM_SCRATCH, snap2);
        obj = mmx_dp_r16(s, 0x2Cu);
        s->x = obj;
        mmx_wram_w16(s, obj + OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, obj + OBJ_Y_POS) + 0x0010u - snap2));
        uint8_t orig = mmx_dp_r8(s, 0x1Au);
        if ((orig & 0x40u) != 0u) {
            if ((orig & 0x3Fu) == 0x3Au) {
                terrain_floor_conveyor_right(s);
            } else {
                terrain_floor_conveyor_left(s);
            }
        } else {
            terrain_floor_solid(s);
        }
        return;
    }
    mmx_dp_w8(s, WRAM_SCRATCH + 14u, 0x80u);
    terrain_floor_dispatch(s);
    terrain_set_ret8(s, 0x01u);
}

void terrain_floor_water(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_UNDERWATER, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_UNDERWATER) | 0x01u));
        mmx_wram_w8(s, WRAM_PLAYER_GRAVITY, 0x21u);
        mmx_wram_w16(s, WRAM_PLAYER_MAX_FALL_SPEED, 0xFD40u);
        mmx_wram_w16(s, 0x0C09u, 0xFF00u);
    }
    terrain_set_ret8(s, 0x00u);
}

static void terrain_floor_spike_finish(MmxState *s) {
    uint8_t snap = (uint8_t)(mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x7Fu);
    mmx_dp_w8(s, WRAM_SCRATCH, snap);
    uint8_t diff = (uint8_t)(mmx_dp_r8(s, WRAM_SCRATCH + 14u) - snap);
    if (((uint8_t)(diff - 2u) & 0x80u) != 0u) {
        terrain_tile_empty(s);
        return;
    }
    mmx_dp_w8(s, WRAM_SCRATCH + 14u, (uint8_t)(mmx_dp_r8(s, WRAM_SCRATCH + 14u) - 2u));
    terrain_floor_solid(s);
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, 0x1F1Bu, (uint8_t)(mmx_wram_r8(s, 0x0BB9u) & 0x40u));
        if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) == 0u) {
            player_take_damage(s);
            s->x8 = false;
        }
    }
    terrain_set_ret8(s, 0x01u);
}

void terrain_floor_spike_armored(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        if ((mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 15u) & 0x40u) != 0u) {
            terrain_floor_solid(s);
            return;
        }
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x08u);
    }
    terrain_floor_spike_finish(s);
}

void terrain_floor_hazard_8(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x08u);
    }
    terrain_floor_spike_finish(s);
}

void terrain_floor_spike_fatal(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x7Fu);
    }
    terrain_floor_spike_finish(s);
}

void terrain_floor_tile_11(MmxState *s) {
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    uint32_t sub = (uint32_t)mmx_wram_r16(s, obj + OBJ_Y_SUB) + 0x0020u;
    mmx_wram_w16(s, obj + OBJ_Y_SUB, (uint16_t)sub);
    uint8_t carry = (sub > 0xFFFFu) ? 1u : 0u;
    mmx_wram_w8(s, obj + OBJ_Y_POS + 1u, (uint8_t)(mmx_wram_r8(s, obj + OBJ_Y_POS + 1u) + carry));
    mmx_wram_w8(s, obj + 0x2Fu, 0x08u);
    mmx_dp_w8(s, 0x1Eu, 0x63u);
    terrain_set_ret8(s, 0x01u);
}

void terrain_floor_dispatch(MmxState *s) {
    uint16_t obj = mmx_dp_r16(s, 0x2Cu);
    s->x = obj;
    mmx_wram_w8(s, obj + OBJ_TERRAIN_FLAGS, (uint8_t)(mmx_wram_r8(s, obj + OBJ_TERRAIN_FLAGS) & 0xFBu));
    mmx_dp_w8(s, WRAM_SCRATCH + 1u, 0u);
    mmx_dp_w8(s, WRAM_SCRATCH + 2u, mmx_wram_r8(s, obj + OBJ_PROBE_Y));
    mmx_dp_w8(s, WRAM_SCRATCH + 3u, 0u);
    mmx_dp_w16(s, 0x10u, mmx_wram_r16(s, obj + OBJ_X_POS));
    mmx_dp_w16(s, 0x12u, mmx_wram_r16(s, obj + OBJ_Y_POS));

    uint16_t idx = mmx_dp_r16(s, 0x28u) >> 1;
    switch (idx) {
        case 0x00u: case 0x0Fu: case 0x10u: terrain_floor_air(s); break;
        case 0x01u: terrain_floor_slope_up_half_lo(s); break;
        case 0x02u: terrain_floor_slope_up_half_hi(s); break;
        case 0x03u: terrain_floor_slope_down_half_hi(s); break;
        case 0x04u: terrain_floor_slope_down_half_lo(s); break;
        case 0x05u: terrain_floor_slope_up_quarter_0(s); break;
        case 0x06u: terrain_floor_slope_up_quarter_1(s); break;
        case 0x07u: terrain_floor_slope_up_quarter_2(s); break;
        case 0x08u: terrain_floor_slope_up_quarter_3(s); break;
        case 0x09u: terrain_floor_slope_down_quarter_3(s); break;
        case 0x0Au: terrain_floor_slope_down_quarter_2(s); break;
        case 0x0Bu: terrain_floor_slope_down_quarter_1(s); break;
        case 0x0Cu: terrain_floor_slope_down_quarter_0(s); break;
        case 0x0Du: case 0x0Eu: terrain_floor_water(s); break;
        case 0x11u: terrain_floor_tile_11(s); break;
        case 0x13u:
        case 0x34u: case 0x35u: case 0x36u:
        case 0x3Bu: case 0x3Cu: case 0x3Du:
            terrain_floor_solid(s); break;
        case 0x33u: terrain_floor_spike_armored(s); break;
        case 0x37u: terrain_floor_conveyor_left(s); break;
        case 0x38u: terrain_floor_conveyor_right(s); break;
        case 0x39u: case 0x3Au: terrain_floor_reprobe_above(s); break;
        case 0x3Eu: terrain_floor_hazard_8(s); break;
        case 0x3Fu: terrain_floor_spike_fatal(s); break;
        default: terrain_tile_empty(s); break;
    }

    s->x = mmx_dp_r16(s, 0x2Cu);
    if (!s->z) {
        mmx_wram_w8(s, s->x + OBJ_TERRAIN_FLAGS, (uint8_t)(mmx_wram_r8(s, s->x + OBJ_TERRAIN_FLAGS) | 0x04u));
        terrain_floor_clear_player_flags(s);
        terrain_apply_push(s);
        terrain_set_ret8(s, 0x01u);
    } else {
        terrain_apply_push(s);
    }
}

void terrain_floor_probe(MmxState *s) {
    uint16_t obj = s->x;
    uint8_t saved_py = mmx_wram_r8(s, obj + OBJ_PROBE_Y);
    uint8_t snap = (uint8_t)(mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x7Fu);
    mmx_wram_w8(s, obj + OBJ_PROBE_Y, (uint8_t)(snap + saved_py));
    terrain_probe_tile(s);
    uint8_t tile = (uint8_t)(s->a & 0xFFu);
    mmx_wram_w8(s, obj + OBJ_VERTICAL_TILE, tile);
    mmx_dp_w8(s, 0x18u, tile);
    mmx_dp_w16(s, 0x28u, (uint16_t)((tile & 0x3Fu) << 1));
    mmx_dp_w16(s, 0x2Cu, obj);
    mmx_wram_w8(s, obj + OBJ_PROBE_Y, saved_py);
    terrain_floor_dispatch(s);
}

void terrain_test_vertical(MmxState *s) {
    uint16_t obj = s->x;
    uint16_t cy = mmx_wram_r16(s, obj + OBJ_Y_POS);
    uint16_t py = mmx_wram_r16(s, obj + OBJ_PREV_Y);
    bool do_ceiling = false;
    if (cy == py) {
        uint16_t vy = mmx_wram_r16(s, obj + OBJ_Y_SPEED);
        if (vy == 0u) {
            do_ceiling = false;
        } else if ((vy & 0x8000u) == 0u) {
            do_ceiling = true;
        }
    } else if (((uint16_t)(cy - py) & 0x8000u) != 0u) {
        do_ceiling = true;
    }

    if (do_ceiling) {
        uint16_t hb = mmx_wram_r16(s, obj + OBJ_HITBOX);
        uint8_t y6 = read_bus24_u8(s, s->db, (uint16_t)(hb + 6u));
        uint8_t y8 = read_bus24_u8(s, s->db, (uint16_t)(hb + 8u));
        mmx_wram_w8(s, obj + OBJ_PROBE_Y, (uint8_t)(y6 - y8));
        mmx_wram_w8(s, obj + OBJ_PROBE_X, terrain_signed_hb5(s, obj, hb));
        terrain_ceiling_probe(s);
        if (s->z) {
            hb = mmx_wram_r16(s, obj + OBJ_HITBOX);
            uint8_t x5 = terrain_signed_hb5(s, obj, hb);
            uint8_t x7 = read_bus24_u8(s, s->db, (uint16_t)(hb + 7u));
            mmx_wram_w8(s, obj + OBJ_PROBE_X, (uint8_t)(x5 - x7));
            terrain_ceiling_probe(s);
            if (s->z) {
                hb = mmx_wram_r16(s, obj + OBJ_HITBOX);
                x5 = terrain_signed_hb5(s, obj, hb);
                x7 = read_bus24_u8(s, s->db, (uint16_t)(hb + 7u));
                mmx_wram_w8(s, obj + OBJ_PROBE_X, (uint8_t)(x5 + x7));
                terrain_ceiling_probe(s);
            }
        }
        s->m8 = false;
        s->x8 = false;
        return;
    }

    uint8_t snap = 0x04u;
    if (mmx_wram_r8(s, 0x1F1Cu) != 0u) {
        snap = 0x06u;
    }
    if (mmx_wram_r8(s, obj + 0x2Fu) != 0u) {
        snap = 0x00u;
    }
    mmx_dp_w8(s, WRAM_SCRATCH + 8u, (uint8_t)(snap | 0x80u));

    uint16_t hb = mmx_wram_r16(s, obj + OBJ_HITBOX);
    uint8_t y6 = read_bus24_u8(s, s->db, (uint16_t)(hb + 6u));
    uint8_t y8 = read_bus24_u8(s, s->db, (uint16_t)(hb + 8u));
    mmx_wram_w8(s, obj + OBJ_PROBE_Y, (uint8_t)(y6 + y8));
    mmx_wram_w8(s, obj + OBJ_PROBE_X, terrain_signed_hb5(s, obj, hb));
    terrain_floor_probe(s);
    if (s->z) {
        mmx_dp_w8(s, WRAM_SCRATCH + 8u, (uint8_t)(mmx_dp_r8(s, WRAM_SCRATCH + 8u) & 0x7Fu));
        hb = mmx_wram_r16(s, obj + OBJ_HITBOX);
        uint8_t x5 = terrain_signed_hb5(s, obj, hb);
        uint8_t x7 = read_bus24_u8(s, s->db, (uint16_t)(hb + 7u));
        mmx_wram_w8(s, obj + OBJ_PROBE_X, (uint8_t)(x5 - x7));
        terrain_floor_probe(s);
        if (s->z) {
            hb = mmx_wram_r16(s, obj + OBJ_HITBOX);
            x5 = terrain_signed_hb5(s, obj, hb);
            x7 = read_bus24_u8(s, s->db, (uint16_t)(hb + 7u));
            mmx_wram_w8(s, obj + OBJ_PROBE_X, (uint8_t)(x5 + x7));
            terrain_floor_probe(s);
        }
    }
    s->m8 = false;
    s->x8 = false;
}

void object_collide_terrain(MmxState *s) {
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    uint16_t saved_dp = s->dp;

    if (mmx_dp_r16(s, OBJ_HITBOX) != 0u) {
        s->x = saved_dp;
        s->dp = 0x0000u;
        mmx_dp_w16(s, 0x14u, 0u);
        mmx_wram_w8(s, s->x + OBJ_TERRAIN_FLAGS, 0u);
        terrain_test_walls(s);
        terrain_test_vertical(s);
    }

    s->dp = saved_dp;
    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void player_collide_terrain(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0BA8u;
    s->m8 = true;
    if (mmx_dp_r8(s, PLAYER_TERRAIN_OFF) == 0u) {
        object_collide_terrain(s);
    }
    s->dp = saved_dp;
}
