#include "mmx_routines.h"

static uint16_t bg_read24_u16(const MmxState *s, uint8_t bank, uint16_t addr) {
    if (bank == 0x7Eu) {
        return mmx_wram_r16(s, addr);
    }
    if (bank == 0x7Fu) {
        return mmx_wram_r16(s, 0x10000u + addr);
    }
    return mmx_rom_r16(s, bank, addr);
}

void bg_draw_select_layer1(MmxState *s) {
    mmx_wram_w16(s, WRAM_BG_DRAW_VRAM_BASE, 0x5000u);
    mmx_wram_w16(s, WRAM_BG_DRAW_X, mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    mmx_wram_w16(s, WRAM_BG_DRAW_Y, mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    mmx_wram_w16(s, WRAM_BG_DRAW_PREV_X, mmx_wram_r16(s, WRAM_CAMERA_PREV_X));
    mmx_wram_w16(s, WRAM_BG_DRAW_PREV_Y, mmx_wram_r16(s, WRAM_CAMERA_PREV_Y));
    mmx_wram_w16(s, WRAM_BG_DRAW_SCREEN_MAP, 0xE800u);
    mmx_wram_w16(s, WRAM_BG_DRAW_BLOCK_MAP, 0x2000u);
    mmx_wram_w16(s, WRAM_BG_DRAW_BLOCK_DATA, mmx_wram_r16(s, WRAM_STAGE_LAYER1_BLOCKS_PTR));
    mmx_wram_w16(s, WRAM_BG_DRAW_BLOCK_DATA + 1u, mmx_wram_r16(s, WRAM_STAGE_LAYER1_BLOCKS_PTR + 1u));
}

void bg_draw_select_layer2(MmxState *s) {
    mmx_wram_w16(s, WRAM_BG_DRAW_VRAM_BASE, 0x5800u);
    mmx_wram_w16(s, WRAM_BG_DRAW_X, mmx_wram_r16(s, WRAM_BG2_CAMERA_X));
    mmx_wram_w16(s, WRAM_BG_DRAW_Y, mmx_wram_r16(s, WRAM_BG2_CAMERA_Y));
    mmx_wram_w16(s, WRAM_BG_DRAW_PREV_X, mmx_wram_r16(s, 0x1EAAu));
    mmx_wram_w16(s, WRAM_BG_DRAW_PREV_Y, mmx_wram_r16(s, 0x1EACu));
    mmx_wram_w16(s, WRAM_BG_DRAW_SCREEN_MAP, 0xEC00u);
    mmx_wram_w16(s, WRAM_BG_DRAW_BLOCK_MAP, 0xA600u);
    mmx_wram_w16(s, WRAM_BG_DRAW_BLOCK_DATA, mmx_wram_r16(s, WRAM_STAGE_LAYER2_BLOCKS_PTR));
    mmx_wram_w16(s, WRAM_BG_DRAW_BLOCK_DATA + 1u, mmx_wram_r16(s, WRAM_STAGE_LAYER2_BLOCKS_PTR + 1u));
}

void bg_draw_locate(MmxState *s) {
    uint16_t wx = mmx_dp_r16(s, 0x00u);
    uint16_t wy = mmx_dp_r16(s, 0x02u);
    uint16_t vram = (uint16_t)(((wx & 0x0100u) << 2) + mmx_wram_r16(s, WRAM_BG_DRAW_VRAM_BASE));
    uint16_t bx = (uint16_t)((wx & 0x00F0u) >> 3);
    mmx_dp_w16(s, 0x0Eu, bx);
    uint16_t by = (uint16_t)((wy & 0x00F0u) << 2);
    mmx_dp_w16(s, 0x10u, (uint16_t)(by + bx + vram));

    uint16_t sx = (uint16_t)((wx >> 8) & 0x001Fu);
    mmx_dp_w16(s, 0x0Eu, sx);
    uint16_t sy = (uint16_t)((wy & 0x1F00u) >> 3);
    mmx_dp_w16(s, 0x14u, (uint16_t)(sy + sx + mmx_wram_r16(s, WRAM_BG_DRAW_SCREEN_MAP)));
}

void bg_draw_column_queue(MmxState *s) {
    bg_draw_locate(s);
    uint16_t vram = (uint16_t)(mmx_dp_r16(s, 0x10u) & 0xFC1Fu);
    uint16_t qx = mmx_wram_r16(s, WRAM_VRAM_WRAM_QUEUE_SIZE);
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 0u, 0x81u);
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 1u, (uint8_t)(vram & 0xFFu));
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 2u, (uint8_t)(vram >> 8));
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 3u, 0x40u);
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 68u, 0x81u);
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 69u, (uint8_t)((vram & 0xFFu) + 1u));
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 70u, (uint8_t)(vram >> 8));
    mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 71u, 0x40u);
    qx = (uint16_t)(qx + 4u);

    uint16_t y_off = (uint16_t)((mmx_dp_r16(s, WRAM_SCRATCH + 2u) & 0x00F0u) >> 2);
    mmx_dp_w16(s, WRAM_SCRATCH + 14u, y_off);
    qx = (uint16_t)(qx + y_off);
    uint16_t first_cnt = (uint16_t)(0x0010u - (y_off >> 2));
    mmx_dp_w16(s, WRAM_SCRATCH + 4u, first_cnt);
    mmx_dp_w16(s, WRAM_SCRATCH + 6u, 0x0010u);

    uint16_t blk_map_base = mmx_wram_r16(s, WRAM_BG_DRAW_BLOCK_MAP);
    uint16_t blk_data_lo = mmx_wram_r16(s, WRAM_BG_DRAW_BLOCK_DATA);
    uint8_t blk_data_bank = mmx_wram_r8(s, WRAM_BG_DRAW_BLOCK_DATA + 2u);
    uint16_t scr_map_base = mmx_wram_r16(s, WRAM_BG_DRAW_SCREEN_MAP);

    for (;;) {
        uint16_t scr_id = mmx_wram_r8(s, mmx_dp_r16(s, 0x14u));
        uint16_t b14 = (uint16_t)(((scr_id << 9) & 0xFFFFu) + blk_map_base);
        b14 = (uint16_t)(b14 + ((mmx_dp_r16(s, WRAM_SCRATCH) & 0x00F0u) >> 3));
        mmx_dp_w16(s, WRAM_SCRATCH + 14u, b14);
        uint16_t b18 = (uint16_t)(b14 + ((mmx_dp_r16(s, WRAM_SCRATCH + 2u) & 0x00F0u) << 1));
        mmx_dp_w16(s, 0x18u, b18);

        for (;;) {
            uint16_t blk = mmx_wram_r16(s, b18);
            uint16_t p1c = (uint16_t)((blk << 3) + blk_data_lo);
            mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE + qx, bg_read24_u16(s, blk_data_bank, p1c));
            p1c = (uint16_t)(p1c + 2u);
            mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE + qx + 68u, bg_read24_u16(s, blk_data_bank, p1c));
            p1c = (uint16_t)(p1c + 2u);
            qx = (uint16_t)(qx + 2u);
            mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE + qx, bg_read24_u16(s, blk_data_bank, p1c));
            p1c = (uint16_t)(p1c + 2u);
            mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE + qx + 68u, bg_read24_u16(s, blk_data_bank, p1c));
            p1c = (uint16_t)(p1c + 2u);
            mmx_dp_w16(s, 0x1Cu, p1c);
            qx = (uint16_t)(qx + 2u);

            b18 = (uint16_t)(b18 + 0x20u);
            mmx_dp_w16(s, 0x18u, b18);
            uint16_t rem_total = (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH + 6u) - 1u);
            mmx_dp_w16(s, WRAM_SCRATCH + 6u, rem_total);
            if (rem_total == 0u) {
                mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE_SIZE, (uint16_t)(mmx_wram_r16(s, WRAM_VRAM_WRAM_QUEUE_SIZE) + 0x0088u));
                return;
            }
            uint16_t rem_scr = (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH + 4u) - 1u);
            mmx_dp_w16(s, WRAM_SCRATCH + 4u, rem_scr);
            if (rem_scr == 0u) {
                qx = (uint16_t)(qx - 0x40u);
                uint16_t p14 = mmx_dp_r16(s, 0x14u);
                p14 = (uint16_t)((((p14 - scr_map_base) + 0x20u) & 0x03FFu) + scr_map_base);
                mmx_dp_w16(s, 0x14u, p14);
                uint16_t ny = (uint16_t)((mmx_dp_r16(s, WRAM_SCRATCH + 2u) & 0xFF00u) + 0x0100u);
                mmx_dp_w16(s, WRAM_SCRATCH + 2u, ny);
                break;
            }
        }
    }
}

void bg_draw_row_queue(MmxState *s) {
    bg_draw_locate(s);
    uint16_t col_in_scr = (uint16_t)((mmx_dp_r16(s, 0x00u) & 0x00F0u) >> 4);
    uint16_t cnt4 = (uint16_t)(0x0010u - col_in_scr);
    uint16_t cnt6 = (uint16_t)(0x0012u - cnt4);
    mmx_dp_w16(s, 0x04u, cnt4);
    mmx_dp_w16(s, 0x06u, cnt6);

    uint16_t p20 = (uint16_t)((mmx_wram_r16(s, WRAM_VRAM_WRAM_QUEUE_SIZE) & 0x07FFu) + 0xF000u);
    uint16_t p24 = (uint16_t)((cnt4 << 2) + 4u + p20);
    mmx_dp_w16(s, 0x20u, p20);
    mmx_dp_w16(s, 0x22u, 0x007Eu);
    mmx_dp_w16(s, 0x24u, p24);
    mmx_dp_w16(s, 0x26u, 0x007Eu);

    uint16_t blk_map_base = mmx_wram_r16(s, WRAM_BG_DRAW_BLOCK_MAP);
    uint16_t blk_data_lo = mmx_wram_r16(s, WRAM_BG_DRAW_BLOCK_DATA);
    uint8_t blk_data_bank = mmx_wram_r8(s, WRAM_BG_DRAW_BLOCK_DATA + 2u);

    for (;;) {
        mmx_wram_w8(s, p20, 0x80u);
        mmx_wram_w8(s, p24, 0x80u);
        uint16_t vram = mmx_dp_r16(s, 0x10u);
        mmx_wram_w16(s, (uint16_t)(p20 + 1u), vram);
        mmx_wram_w16(s, (uint16_t)(p24 + 1u), (uint16_t)(vram + 0x20u));
        uint8_t len = (uint8_t)((cnt4 & 0xFFu) << 2);
        mmx_wram_w8(s, (uint16_t)(p20 + 3u), len);
        mmx_wram_w8(s, (uint16_t)(p24 + 3u), len);

        uint16_t scr_id = mmx_wram_r8(s, mmx_dp_r16(s, 0x14u));
        uint16_t b0e = (uint16_t)(((scr_id << 9) & 0xFFFFu) + blk_map_base);
        b0e = (uint16_t)(b0e + ((mmx_dp_r16(s, 0x00u) & 0x00F0u) >> 3));
        mmx_dp_w16(s, 0x0Eu, b0e);
        uint16_t b18 = (uint16_t)(b0e + ((mmx_dp_r16(s, 0x02u) & 0x00F0u) << 1));
        mmx_dp_w16(s, 0x18u, b18);

        uint8_t y = 4u;
        do {
            uint16_t blk = mmx_wram_r16(s, b18);
            uint16_t p1c = (uint16_t)((blk << 3) + blk_data_lo);
            mmx_wram_w16(s, (uint16_t)(p20 + y), bg_read24_u16(s, blk_data_bank, p1c));
            p1c = (uint16_t)(p1c + 2u);
            mmx_wram_w16(s, (uint16_t)(p20 + y + 2u), bg_read24_u16(s, blk_data_bank, p1c));
            p1c = (uint16_t)(p1c + 2u);
            mmx_wram_w16(s, (uint16_t)(p24 + y), bg_read24_u16(s, blk_data_bank, p1c));
            p1c = (uint16_t)(p1c + 2u);
            mmx_wram_w16(s, (uint16_t)(p24 + y + 2u), bg_read24_u16(s, blk_data_bank, p1c));
            p1c = (uint16_t)(p1c + 2u);
            mmx_dp_w16(s, 0x1Cu, p1c);
            y = (uint8_t)(y + 4u);
            b18 = (uint16_t)(b18 + 2u);
            mmx_dp_w16(s, 0x18u, b18);
            cnt4--;
            mmx_dp_w16(s, 0x04u, cnt4);
        } while (cnt4 != 0u);

        cnt6 = mmx_dp_r16(s, 0x06u);
        if (cnt6 == 0u) {
            mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE_SIZE, (uint16_t)((uint16_t)(y + p24) - 0xF000u));
            return;
        }
        p20 = (uint16_t)(y + p24);
        mmx_dp_w16(s, 0x20u, p20);
        if (cnt6 >= 0x0010u) {
            cnt6 = (uint16_t)(cnt6 - 0x0010u);
            cnt4 = 0x0010u;
        } else {
            cnt4 = cnt6;
            cnt6 = 0u;
        }
        mmx_dp_w16(s, 0x06u, cnt6);
        mmx_dp_w16(s, 0x04u, cnt4);
        p24 = (uint16_t)((cnt4 << 2) + 4u + p20);
        mmx_dp_w16(s, 0x24u, p24);

        uint16_t p14 = mmx_dp_r16(s, 0x14u);
        uint16_t low5 = (uint16_t)((p14 + 1u) & 0x001Fu);
        mmx_dp_w16(s, 0x0Eu, low5);
        mmx_dp_w16(s, 0x14u, (uint16_t)((p14 & 0xFFE0u) | low5));
        mmx_dp_w16(s, 0x00u, (uint16_t)((mmx_dp_r16(s, 0x00u) | 0x00FFu) + 1u));
        mmx_dp_w16(s, 0x10u, (uint16_t)((mmx_dp_r16(s, 0x10u) ^ 0x0400u) & 0xFFE0u));
    }
}

void bg_draw_column(MmxState *s) {
    bg_draw_column_queue(s);
}

void bg_draw_row(MmxState *s) {
    bg_draw_row_queue(s);
}

void bg_draw_row_at_offset(MmxState *s) {
    uint16_t off = s->a;
    mmx_dp_w16(s, 0x02u, (uint16_t)(off + mmx_wram_r16(s, WRAM_BG_DRAW_Y)));
    mmx_dp_w16(s, 0x00u, mmx_wram_r16(s, WRAM_BG_DRAW_X));
    bg_draw_row(s);
    s->a = (uint16_t)(off - 0x0010u);
    s->n = (s->a & 0x8000u) != 0u;
    s->z = (s->a == 0u);
}

void bg2_draw_row_at(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    bg_draw_select_layer2(s);
    bg_draw_row(s);
    s->dp = saved_dp;
    s->z = (s->db == 0u);
    s->n = ((s->db & 0x80u) != 0u);
}

void bg2_draw_column_at(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    bg_draw_select_layer2(s);
    bg_draw_column(s);
    s->dp = saved_dp;
    s->z = (s->db == 0u);
    s->n = ((s->db & 0x80u) != 0u);
}

void bg_draw_x_moved(MmxState *s) {
    uint16_t cur = (uint16_t)(mmx_wram_r16(s, WRAM_BG_DRAW_X) & 0xFFF8u);
    mmx_dp_w16(s, WRAM_SCRATCH, cur);
    uint16_t prev = (uint16_t)(mmx_wram_r16(s, WRAM_BG_DRAW_PREV_X) & 0xFFF8u);
    uint16_t diff = (uint16_t)(prev - cur);
    s->z = (diff == 0u);
    s->n = ((diff & 0x8000u) != 0u);
    s->c = (prev >= cur);
}

void bg_draw_y_moved(MmxState *s) {
    uint16_t cur = (uint16_t)(mmx_wram_r16(s, WRAM_BG_DRAW_Y) & 0xFFF8u);
    mmx_dp_w16(s, WRAM_SCRATCH, cur);
    uint16_t prev = (uint16_t)(mmx_wram_r16(s, WRAM_BG_DRAW_PREV_Y) & 0xFFF8u);
    uint16_t diff = (uint16_t)(prev - cur);
    s->z = (diff == 0u);
    s->n = ((diff & 0x8000u) != 0u);
    s->c = (prev >= cur);
}

void bg_draw_edge_column(MmxState *s) {
    uint16_t x = mmx_wram_r16(s, WRAM_BG_DRAW_X);
    if (s->n) {
        x = (uint16_t)(x + 0x0100u);
    }
    mmx_dp_w16(s, WRAM_SCRATCH, x);
    mmx_dp_w16(s, WRAM_SCRATCH + 2u, mmx_wram_r16(s, WRAM_BG_DRAW_Y));
    bg_draw_column(s);
}

void bg_draw_edge_row(MmxState *s) {
    uint16_t y = mmx_wram_r16(s, WRAM_BG_DRAW_Y);
    if (s->n) {
        y = (uint16_t)(y + 0x00E8u);
    }
    mmx_dp_w16(s, WRAM_SCRATCH + 2u, y);
    mmx_dp_w16(s, WRAM_SCRATCH, mmx_wram_r16(s, WRAM_BG_DRAW_X));
    bg_draw_row(s);
}

static void bg_draw_scroll_edges_core(MmxState *s, bool layer2) {
    uint16_t saved_dp = s->dp;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;

    s->dp = 0x0000u;
    if (layer2) {
        bg_draw_select_layer2(s);
    } else {
        bg_draw_select_layer1(s);
    }
    bg_draw_x_moved(s);
    if (!s->z) {
        bg_draw_edge_column(s);
    }
    bg_draw_y_moved(s);
    if (!s->z) {
        bg_draw_edge_row(s);
    }

    s->dp = saved_dp;
    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void bg1_draw_scroll_edges(MmxState *s) {
    bg_draw_scroll_edges_core(s, false);
}

void bg2_draw_scroll_edges(MmxState *s) {
    bg_draw_scroll_edges_core(s, true);
}

void bg1_draw_block(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    bg_draw_select_layer1(s);

    uint16_t dx = (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH) - mmx_wram_r16(s, WRAM_BG_DRAW_X) + 0x0010u);
    uint16_t dy = (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH + 2u) - mmx_wram_r16(s, WRAM_BG_DRAW_Y) + 0x0010u);
    if ((dx & 0x8000u) == 0u && (((uint16_t)(dx - 0x0120u)) & 0x8000u) != 0u &&
        (dy & 0x8000u) == 0u && (((uint16_t)(dy - 0x0100u)) & 0x8000u) != 0u) {
        bg_draw_locate(s);
        uint16_t qx = mmx_wram_r16(s, WRAM_VRAM_WRAM_QUEUE_SIZE);
        uint16_t vram = mmx_dp_r16(s, 0x10u);
        mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 0u, 0x80u);
        mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE + qx + 1u, vram);
        mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 3u, 0x04u);
        mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 8u, 0x80u);
        mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE + qx + 9u, (uint16_t)(vram + 0x20u));
        mmx_wram_w8(s, WRAM_VRAM_WRAM_QUEUE + qx + 11u, 0x04u);
        qx = (uint16_t)(qx + 4u);

        uint16_t scr_id = mmx_wram_r8(s, mmx_dp_r16(s, 0x14u));
        uint16_t b14 = (uint16_t)(((scr_id << 9) & 0xFFFFu) + mmx_wram_r16(s, WRAM_BG_DRAW_BLOCK_MAP));
        b14 = (uint16_t)(b14 + ((mmx_dp_r16(s, WRAM_SCRATCH) & 0x00F0u) >> 3));
        mmx_dp_w16(s, WRAM_SCRATCH + 14u, b14);
        uint16_t b18 = (uint16_t)(b14 + ((mmx_dp_r16(s, WRAM_SCRATCH + 2u) & 0x00F0u) << 1));
        mmx_dp_w16(s, 0x18u, b18);

        uint16_t blk = mmx_wram_r16(s, b18);
        uint16_t p1c = (uint16_t)((blk << 3) + mmx_wram_r16(s, WRAM_BG_DRAW_BLOCK_DATA));
        uint8_t blk_bank = mmx_wram_r8(s, WRAM_BG_DRAW_BLOCK_DATA + 2u);
        mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE + qx + 0u, bg_read24_u16(s, blk_bank, p1c));
        p1c = (uint16_t)(p1c + 2u);
        mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE + qx + 2u, bg_read24_u16(s, blk_bank, p1c));
        p1c = (uint16_t)(p1c + 2u);
        mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE + qx + 8u, bg_read24_u16(s, blk_bank, p1c));
        p1c = (uint16_t)(p1c + 2u);
        mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE + qx + 10u, bg_read24_u16(s, blk_bank, p1c));
        p1c = (uint16_t)(p1c + 2u);
        mmx_dp_w16(s, 0x1Cu, p1c);

        mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE_SIZE, (uint16_t)(mmx_wram_r16(s, WRAM_VRAM_WRAM_QUEUE_SIZE) + 0x0010u));
    }

    s->dp = saved_dp;
    s->z = (s->db == 0u);
    s->n = ((s->db & 0x80u) != 0u);
}

void bg1_draw_block_long(MmxState *s) {
    bg1_draw_block(s);
}
