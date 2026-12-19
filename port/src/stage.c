#include "mmx_routines.h"

static uint8_t stage_read24_u8(const MmxState *s, uint8_t bank, uint16_t addr) {
    if (bank == 0x7Eu) {
        return mmx_wram_r8(s, addr);
    }
    if (bank == 0x7Fu) {
        return mmx_wram_r8(s, 0x10000u + addr);
    }
    return mmx_rom_r8(s, bank, addr);
}

static uint16_t stage_read24_u16(const MmxState *s, uint8_t bank, uint16_t addr) {
    uint16_t lo = stage_read24_u8(s, bank, addr);
    uint16_t hi = stage_read24_u8(s, bank, (uint16_t)(addr + 1u));
    return (uint16_t)(lo | (hi << 8));
}

void object_ram_clear(MmxState *s) {
    uint16_t x = 0x0BA8u;
    for (uint16_t cnt = 0x09D1u; cnt != 0u; cnt--) {
        mmx_wram_w16(s, x, 0u);
        x = (uint16_t)(x + 2u);
    }
    s->z = (s->db == 0u);
    s->n = ((s->db & 0x80u) != 0u);
}

void stage_object_records_clear(MmxState *s) {
    for (int32_t x = 0x03FE; x >= 0; x -= 2) {
        mmx_wram_w16(s, WRAM_STAGE_OBJECT_RECORDS + (uint32_t)x, 0u);
    }
}

void stage_object_lists_load(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;

    uint16_t lvl_idx = (uint16_t)(mmx_wram_r8(s, WRAM_LEVEL_ID) << 1);
    uint16_t ptr10 = mmx_rom_r16(s, 0x85u, (uint16_t)(0x82C2u + lvl_idx));
    uint16_t ptr14 = 0xF800u;
    uint16_t ptr18 = 0xFA02u;
    uint16_t col = 0xFFFFu;

    mmx_dp_w16(s, 0x10u, ptr10);
    mmx_dp_w16(s, 0x14u, ptr14);
    mmx_dp_w16(s, 0x18u, ptr18);
    mmx_dp_w16(s, WRAM_SCRATCH, col);

    for (;;) {
        uint16_t target_col = mmx_rom_r8(s, 0x85u, ptr10);
        mmx_dp_w16(s, WRAM_SCRATCH + 2u, target_col);
        ptr10++;
        mmx_dp_w16(s, 0x10u, ptr10);
        if (target_col == col) {
            break;
        }
        do {
            mmx_wram_w16(s, ptr14, ptr18);
            ptr14 = (uint16_t)(ptr14 + 2u);
            col = (uint16_t)(col + 1u);
        } while (col != target_col);
        mmx_dp_w16(s, 0x14u, ptr14);
        mmx_dp_w16(s, WRAM_SCRATCH, col);

        for (;;) {
            uint16_t rec_rom = ptr10;
            uint16_t b0 = mmx_rom_r8(s, 0x85u, ptr10);
            mmx_dp_w16(s, WRAM_SCRATCH + 4u, b0);
            ptr10++;
            uint16_t ypos = mmx_rom_r16(s, 0x85u, ptr10);
            mmx_dp_w16(s, WRAM_SCRATCH + 6u, ypos);
            ptr10 = (uint16_t)(ptr10 + 2u);
            mmx_dp_w16(s, 0x10u, ptr10);

            if (mmx_wram_r8(s, ptr18) != 0x87u) {
                mmx_wram_w16(s, ptr18, 0u);
            }
            ptr18++;
            mmx_wram_w16(s, ptr18, ypos);
            ptr18 = (uint16_t)(ptr18 + 2u);
            mmx_wram_w16(s, ptr18, rec_rom);
            ptr18 = (uint16_t)(ptr18 + 2u);
            mmx_dp_w16(s, 0x18u, ptr18);

            ptr10 = (uint16_t)(ptr10 + 3u);
            uint8_t flags = mmx_rom_r8(s, 0x85u, ptr10);
            ptr10++;
            mmx_dp_w16(s, 0x10u, ptr10);
            if ((flags & 0x80u) != 0u) {
                break;
            }
        }
    }

    do {
        mmx_wram_w16(s, ptr14, ptr18);
        ptr14 = (uint16_t)(ptr14 + 2u);
        col = (uint16_t)(col + 1u);
    } while (col != 0x0100u);
    mmx_dp_w16(s, 0x14u, ptr14);
    mmx_dp_w16(s, WRAM_SCRATCH, col);

    s->dp = saved_dp;
    s->z = (s->db == 0u);
    s->n = ((s->db & 0x80u) != 0u);
}

void stage_objects_spawn_column(MmxState *s) {
    uint16_t x_masked = (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH) & 0xFFE0u);
    if ((x_masked & 0xE000u) != 0u) {
        return;
    }
    uint16_t idx_ptr = (uint16_t)((x_masked >> 4) + 0xF800u);
    uint16_t rec = mmx_wram_r16(s, idx_ptr);
    uint16_t end = mmx_wram_r16(s, (uint16_t)(idx_ptr + 2u));
    mmx_dp_w16(s, 0x14u, rec);
    mmx_dp_w16(s, 0x10u, end);

    uint16_t y_min = mmx_dp_r16(s, WRAM_SCRATCH + 2u);
    uint16_t y_span = mmx_dp_r16(s, WRAM_SCRATCH + 4u);

    while (rec != end) {
        uint16_t ry = mmx_wram_r16(s, (uint16_t)(rec + 1u));
        if ((uint16_t)(ry - y_min) < y_span) {
            for (;;) {
                if (mmx_wram_r8(s, rec) == 0u) {
                    uint16_t rom_ptr = mmx_wram_r16(s, (uint16_t)(rec + 3u));
                    mmx_dp_w16(s, 0x18u, rom_ptr);
                    uint8_t hdr = mmx_rom_r8(s, 0x85u, rom_ptr);
                    if ((hdr & 0xF8u) <= mmx_wram_r8(s, 0x1FFEu)) {
                        s->x = (uint16_t)((hdr & 0x0Fu) << 1);
                        object_find_free_indexed(s);
                        if (s->z) {
                            uint16_t slot = s->x;
                            mmx_wram_w8(s, rec, 0x01u);
                            mmx_wram_w8(s, slot + 0x08u, mmx_rom_r8(s, 0x85u, (uint16_t)(rom_ptr + 1u)));
                            mmx_wram_w8(s, slot + 0x09u, mmx_rom_r8(s, 0x85u, (uint16_t)(rom_ptr + 2u)));
                            mmx_wram_w8(s, slot + 0x0Au, mmx_rom_r8(s, 0x85u, (uint16_t)(rom_ptr + 3u)));
                            mmx_wram_w8(s, slot + 0x0Bu, mmx_rom_r8(s, 0x85u, (uint16_t)(rom_ptr + 4u)));
                            mmx_wram_w8(s, slot + 0x05u, mmx_rom_r8(s, 0x85u, (uint16_t)(rom_ptr + 5u)));
                            mmx_wram_w8(s, slot + 0x06u, (uint8_t)(mmx_rom_r8(s, 0x85u, (uint16_t)(rom_ptr + 6u)) & 0x1Fu));
                            mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
                            mmx_wram_w16(s, slot + 0x0Cu, rec);
                        }
                    }
                }
                rec = (uint16_t)(rec + 5u);
                mmx_dp_w16(s, 0x14u, rec);
                if (rec == end) {
                    return;
                }
                uint16_t ry2 = mmx_wram_r16(s, (uint16_t)(rec + 1u));
                if ((uint16_t)(ry2 - y_min) >= y_span) {
                    return;
                }
            }
        }
        rec = (uint16_t)(rec + 5u);
        mmx_dp_w16(s, 0x14u, rec);
    }
}

void stage_objects_spawn_scroll(MmxState *s) {
    uint16_t saved_dp = s->dp;
    uint8_t saved_db = s->db;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;

    mmx_wram_w8(s, 0x1FFEu, (uint8_t)(mmx_wram_r8(s, 0x1F20u) << 4));
    s->dp = 0x0000u;

    uint16_t prev_x = mmx_wram_r16(s, WRAM_CAMERA_PREV_X);
    uint16_t cur_x = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    bool scrolled_right = (((uint16_t)(prev_x - cur_x)) & 0x8000u) != 0u;
    mmx_dp_w16(s, WRAM_SCRATCH, (uint16_t)(prev_x & 0xFFE0u));
    if ((cur_x & 0xFFE0u) != (prev_x & 0xFFE0u)) {
        mmx_dp_w16(s, WRAM_SCRATCH, scrolled_right ? (uint16_t)(cur_x + 0x0100u) : cur_x);
        mmx_dp_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - 0x0020u));
        mmx_dp_w16(s, WRAM_SCRATCH + 4u, 0x0120u);
        stage_objects_spawn_column(s);
    }

    uint16_t cur_y = mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y);
    uint16_t prev_y = mmx_wram_r16(s, WRAM_CAMERA_PREV_Y);
    if (cur_y != prev_y) {
        if ((((uint16_t)(cur_y - prev_y)) & 0x8000u) != 0u) {
            mmx_dp_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(cur_y - 0x0020u));
        } else {
            mmx_dp_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(cur_y + 0x00F0u));
        }
        mmx_dp_w16(s, WRAM_SCRATCH + 4u, 0x0020u);
        mmx_dp_w16(s, WRAM_SCRATCH, (uint16_t)(cur_x - 0x0020u));
        mmx_dp_w16(s, WRAM_SCRATCH + 6u, 0x000Au);
        do {
            stage_objects_spawn_column(s);
            mmx_dp_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH) + 0x0020u));
            mmx_dp_w16(s, WRAM_SCRATCH + 6u, (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH + 6u) - 1u));
        } while (mmx_dp_r16(s, WRAM_SCRATCH + 6u) != 0u);
    }

    s->dp = saved_dp;
    s->db = saved_db;
    s->c = saved_c;
    s->v = saved_v;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
    s->z = (s->db == 0u);
    s->n = ((s->db & 0x80u) != 0u);
}

void stage_screen_maps_clear(MmxState *s) {
    for (int32_t x = 0x03FE; x >= 0; x -= 2) {
        mmx_wram_w16(s, WRAM_LAYER1_SCREEN_MAP + (uint32_t)x, 0u);
        mmx_wram_w16(s, WRAM_LAYER2_SCREEN_MAP + (uint32_t)x, 0u);
    }
}

void stage_layout_unpack(MmxState *s) {
    uint16_t src = mmx_dp_r16(s, 0x10u);
    uint8_t bank = mmx_dp_r8(s, 0x12u);
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + 0u, stage_read24_u8(s, bank, (uint16_t)(src + 0u)));
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + 1u, stage_read24_u8(s, bank, (uint16_t)(src + 1u)));
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + 2u, stage_read24_u8(s, bank, (uint16_t)(src + 2u)));

    uint16_t y = 3u;
    uint16_t x = 0u;
    for (;;) {
        uint8_t hdr = stage_read24_u8(s, bank, (uint16_t)(src + y));
        if (hdr == 0xFFu) {
            break;
        }
        mmx_dp_w8(s, 0x01u, hdr);
        uint8_t cnt = (uint8_t)(hdr & 0x7Fu);
        mmx_dp_w8(s, 0x00u, cnt);
        y++;
        uint8_t val = stage_read24_u8(s, bank, (uint16_t)(src + y));
        y++;
        do {
            mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + 3u + x, val);
            if ((hdr & 0x80u) == 0u) {
                val++;
            }
            x++;
            cnt--;
            mmx_dp_w8(s, 0x00u, cnt);
        } while (cnt != 0u);
    }

    mmx_dp_w8(s, 0x10u, 0x00u);
    mmx_dp_w8(s, 0x11u, 0xF0u);
    mmx_dp_w8(s, 0x12u, 0x7Eu);
}

void stage_layer_unpack(MmxState *s) {
    stage_layout_unpack(s);
    uint16_t src = mmx_dp_r16(s, 0x10u);
    uint8_t bank = mmx_dp_r8(s, 0x12u);

    uint8_t w = stage_read24_u8(s, bank, src);
    uint8_t h = stage_read24_u8(s, bank, (uint16_t)(src + 1u));
    mmx_dp_w8(s, 0x00u, w);
    mmx_dp_w8(s, 0x01u, h);

    uint16_t d7 = mmx_dp_r8(s, 0xD7u);
    uint16_t row_off = mmx_rom_r16(s, 0x86u, (uint16_t)(0x8D1Cu + d7));
    mmx_dp_w16(s, 0x04u, row_off);

    uint16_t y = 3u;
    do {
        uint16_t dst = row_off;
        uint8_t rem_w = w;
        mmx_dp_w8(s, 0x02u, rem_w);
        do {
            mmx_wram_w8(s, WRAM_LAYER1_SCREEN_MAP + dst, stage_read24_u8(s, bank, (uint16_t)(src + y)));
            y++;
            dst++;
            rem_w--;
            mmx_dp_w8(s, 0x02u, rem_w);
        } while (rem_w != 0u);
        row_off = (uint16_t)(row_off + 0x20u);
        mmx_dp_w16(s, 0x04u, row_off);
        h--;
        mmx_dp_w8(s, 0x01u, h);
    } while (h != 0u);

    uint16_t scr_cnt = stage_read24_u8(s, bank, (uint16_t)(src + 2u));
    mmx_dp_w16(s, 0x00u, scr_cnt);
    uint16_t blk_x = mmx_rom_r16(s, 0x86u, (uint16_t)(0x8D20u + d7));
    uint16_t scr_ptr = mmx_dp_r16(s, 0x18u);
    uint8_t scr_bank = mmx_dp_r8(s, 0x1Au);
    uint16_t chk_ptr = mmx_dp_r16(s, 0x20u);
    uint8_t chk_bank = mmx_dp_r8(s, 0x22u);

    uint16_t scr_y = 0u;
    do {
        uint16_t saved_scr_y = scr_y;
        uint16_t rows = 8u;
        mmx_dp_w16(s, 0x02u, rows);
        do {
            uint16_t cols = 8u;
            mmx_dp_w16(s, 0x04u, cols);
            do {
                uint16_t chk_off = (uint16_t)(stage_read24_u16(s, scr_bank, (uint16_t)(scr_ptr + scr_y)) << 3);
                mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + blk_x, stage_read24_u16(s, chk_bank, (uint16_t)(chk_ptr + chk_off)));
                mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + blk_x + 2u, stage_read24_u16(s, chk_bank, (uint16_t)(chk_ptr + chk_off + 2u)));
                mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + blk_x + 32u, stage_read24_u16(s, chk_bank, (uint16_t)(chk_ptr + chk_off + 4u)));
                mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + blk_x + 34u, stage_read24_u16(s, chk_bank, (uint16_t)(chk_ptr + chk_off + 6u)));
                scr_y = (uint16_t)(scr_y + 2u);
                blk_x = (uint16_t)(blk_x + 4u);
                cols--;
                mmx_dp_w16(s, 0x04u, cols);
            } while (cols != 0u);
            blk_x = (uint16_t)(blk_x + 0x20u);
            rows--;
            mmx_dp_w16(s, 0x02u, rows);
        } while (rows != 0u);
        scr_y = (uint16_t)(saved_scr_y + 0x80u);
        scr_cnt--;
        mmx_dp_w16(s, 0x00u, scr_cnt);
    } while (scr_cnt != 0u);
}

void stage_layout_apply_boss_changes(MmxState *s) {
    uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    if (lvl == 0x02u) {
        if ((mmx_wram_r16(s, WRAM_WEAPON_ENERGY) & 0x4000u) != 0u) {
            mmx_wram_w16(s, WRAM_LAYER1_SCREEN_MAP + 100u, mmx_wram_r16(s, WRAM_LAYER1_SCREEN_MAP + 160u));
            mmx_wram_w16(s, WRAM_LAYER1_SCREEN_MAP + 102u, mmx_wram_r16(s, WRAM_LAYER1_SCREEN_MAP + 162u));
            mmx_wram_w16(s, WRAM_LAYER1_SCREEN_MAP + 65u, mmx_wram_r16(s, WRAM_LAYER1_SCREEN_MAP + 164u));
            mmx_wram_w16(s, WRAM_LAYER1_SCREEN_MAP + 67u, mmx_wram_r16(s, WRAM_LAYER1_SCREEN_MAP + 166u));
        }
    } else if (lvl == 0x06u) {
        if ((mmx_wram_r16(s, WRAM_WEAPON_ENERGY + 8u) & 0x4000u) != 0u) {
            mmx_wram_w8(s, WRAM_LAYER1_SCREEN_MAP + 96u, mmx_wram_r8(s, WRAM_LAYER1_SCREEN_MAP + 128u));
        }
    } else if (lvl == 0x04u) {
        if ((mmx_wram_r16(s, WRAM_WEAPON_ENERGY + 14u) & 0x4000u) != 0u) {
            mmx_wram_w8(s, WRAM_LAYER1_SCREEN_MAP + 64u, mmx_wram_r8(s, WRAM_LAYER1_SCREEN_MAP + 96u));
        }
    }
}

void stage_layout_load(MmxState *s) {
    stage_screen_maps_clear(s);
    uint16_t idx = (uint16_t)(mmx_wram_r8(s, WRAM_LEVEL_ID) * 3u);

    mmx_dp_w16(s, 0xD7u, 0u);
    mmx_dp_w16(s, 0x10u, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8D24u + idx)));
    mmx_dp_w16(s, 0x12u, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8D26u + idx)));
    mmx_dp_w16(s, 0x18u, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8D93u + idx)));
    mmx_dp_w16(s, 0x1Au, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8D95u + idx)));
    mmx_dp_w16(s, 0x20u, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8E02u + idx)));
    mmx_dp_w16(s, 0x22u, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8E04u + idx)));
    mmx_wram_w16(s, WRAM_STAGE_LAYER1_BLOCKS_PTR, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8E71u + idx)));
    mmx_wram_w8(s, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u, mmx_rom_r8(s, 0x86u, (uint16_t)(0x8E73u + idx)));
    mmx_wram_w16(s, WRAM_STAGE_COLLISION_PTR, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8EE0u + idx)));
    mmx_wram_w8(s, WRAM_STAGE_COLLISION_PTR + 2u, mmx_rom_r8(s, 0x86u, (uint16_t)(0x8EE2u + idx)));

    stage_layer_unpack(s);
    stage_layout_apply_boss_changes(s);

    idx = (uint16_t)(mmx_wram_r8(s, WRAM_LEVEL_ID) * 3u);
    mmx_dp_w16(s, 0xD7u, (uint16_t)(mmx_dp_r16(s, 0xD7u) + 2u));
    mmx_dp_w16(s, 0x10u, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8F4Fu + idx)));
    mmx_dp_w16(s, 0x12u, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8F51u + idx)));
    mmx_dp_w16(s, 0x18u, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8FBEu + idx)));
    mmx_dp_w16(s, 0x1Au, mmx_rom_r16(s, 0x86u, (uint16_t)(0x8FC0u + idx)));
    mmx_dp_w16(s, 0x20u, mmx_rom_r16(s, 0x86u, (uint16_t)(0x902Du + idx)));
    mmx_dp_w16(s, 0x22u, mmx_rom_r16(s, 0x86u, (uint16_t)(0x902Fu + idx)));
    mmx_wram_w16(s, WRAM_STAGE_LAYER2_BLOCKS_PTR, mmx_rom_r16(s, 0x86u, (uint16_t)(0x909Cu + idx)));
    mmx_wram_w8(s, WRAM_STAGE_LAYER2_BLOCKS_PTR + 2u, mmx_rom_r8(s, 0x86u, (uint16_t)(0x909Eu + idx)));

    stage_layer_unpack(s);
}
