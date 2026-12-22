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

void tile_patch_vram_addr(MmxState *s) {
    uint16_t sx = mmx_dp_r16(s, WRAM_SCRATCH);
    uint16_t sy = mmx_dp_r16(s, WRAM_SCRATCH + 2u);
    uint16_t base = (uint16_t)(((sx & 0x0100u) << 2) + mmx_wram_r16(s, WRAM_BG_DRAW_VRAM_BASE));
    uint16_t x_off = (uint16_t)((sx & 0x00F0u) >> 3);
    mmx_dp_w16(s, WRAM_SCRATCH + 14u, x_off);
    uint16_t addr = (uint16_t)(((sy & 0x00F0u) << 2) + x_off + base);
    mmx_dp_w16(s, WRAM_SCRATCH + 12u, addr);
}

void tile_patch_block_on_screen(MmxState *s) {
    uint16_t cam_x_addr = (mmx_dp_r16(s, 0x28u) == 0u) ? 0x1E4Du : 0x1E8Du;
    uint16_t cam_y_addr = (mmx_dp_r16(s, 0x28u) == 0u) ? 0x1E50u : 0x1E90u;
    mmx_dp_w16(s, 0x14u, cam_x_addr);
    mmx_dp_w16(s, 0x18u, cam_y_addr);
    uint16_t cx = (uint16_t)(mmx_wram_r16(s, cam_x_addr) + 0x0080u);
    mmx_dp_w16(s, 0x22u, cx);
    uint16_t dx = (uint16_t)((uint16_t)((uint16_t)((mmx_dp_r16(s, WRAM_SCRATCH) & 0xFFF0u) + 0x0008u) - cx) + 0x0098u);
    if (dx >= 0x0130u) {
        s->z = (dx == 0x0130u);
        s->c = true;
        return;
    }
    uint16_t cy = (uint16_t)(mmx_wram_r16(s, cam_y_addr) + 0x0070u);
    mmx_dp_w16(s, 0x22u, cy);
    uint16_t dy = (uint16_t)((uint16_t)((uint16_t)((mmx_dp_r16(s, WRAM_SCRATCH + 2u) & 0xFFF0u) + 0x0008u) - cy) + 0x0078u);
    s->z = (dy == 0x00F0u);
    s->c = (dy >= 0x00F0u);
}

void tile_patch_track_visible(MmxState *s) {
    tile_patch_block_on_screen(s);
    if (!s->z && s->c) {
        return;
    }
    mmx_wram_w16(s, WRAM_BG_DRAW_X, (uint16_t)(mmx_wram_r16(s, WRAM_BG_DRAW_X) + 1u));
    if (mmx_wram_r16(s, WRAM_BG_DRAW_Y) != 0u) {
        return;
    }
    mmx_wram_w16(s, WRAM_BG_DRAW_Y, 1u);
    mmx_dp_w16(s, 0x1Cu, mmx_dp_r16(s, 0x24u));
    tile_patch_vram_addr(s);
}

void tile_patch_split_row(MmxState *s) {
    uint16_t cnt = mmx_wram_r16(s, WRAM_BG_DRAW_X);
    uint16_t vram = mmx_dp_r16(s, WRAM_SCRATCH + 12u);
    uint16_t end_v = (uint16_t)(((cnt << 1) - 1u) + vram);
    mmx_dp_w16(s, 0x22u, end_v);
    uint16_t row_end = (uint16_t)(vram | 0x001Fu);
    if (row_end >= end_v) {
        s->c = true;
        return;
    }
    mmx_wram_w16(s, 0x0012u, vram);
    mmx_wram_w16(s, 0x001Eu, mmx_dp_r16(s, 0x1Cu));
    uint16_t first = (uint16_t)(((uint16_t)((row_end + 1u) - vram)) >> 1);
    mmx_wram_w16(s, 0x0026u, first);
    mmx_wram_w16(s, WRAM_BG_DRAW_X, (uint16_t)(cnt - first));
    mmx_dp_w16(s, 0x1Cu, (uint16_t)((first << 1) + mmx_dp_r16(s, 0x1Cu)));
    uint16_t lim = (mmx_dp_r16(s, 0x28u) == 0u) ? 0x5800u : 0x6000u;
    mmx_dp_w16(s, 0x22u, lim);
    uint16_t nv = (uint16_t)((vram & 0xFFE0u) + 0x0400u);
    if (nv >= lim) {
        nv = (uint16_t)(nv - 0x0800u);
    }
    mmx_dp_w16(s, WRAM_SCRATCH + 12u, nv);
    s->c = false;
}

void tile_patch_split_column(MmxState *s) {
    uint16_t cnt = mmx_wram_r16(s, WRAM_BG_DRAW_X);
    uint16_t vram = mmx_dp_r16(s, WRAM_SCRATCH + 12u);
    uint16_t end_v = (uint16_t)((((cnt - 1u) << 6) & 0xFFFFu) + vram);
    mmx_dp_w16(s, 0x22u, end_v);
    uint16_t col_end = (uint16_t)(vram | 0x03E0u);
    if (col_end >= end_v) {
        s->c = true;
        return;
    }
    mmx_wram_w16(s, 0x0012u, vram);
    mmx_wram_w16(s, 0x001Eu, mmx_dp_r16(s, 0x1Cu));
    uint16_t first = (uint16_t)(((uint16_t)((col_end + 0x0020u) - vram)) >> 6);
    mmx_wram_w16(s, 0x0026u, first);
    mmx_wram_w16(s, WRAM_BG_DRAW_X, (uint16_t)(cnt - first));
    mmx_dp_w16(s, 0x1Cu, (uint16_t)((first << 1) + mmx_dp_r16(s, 0x1Cu)));
    mmx_dp_w16(s, WRAM_SCRATCH + 12u, (uint16_t)(vram & 0xFC1Fu));
    s->c = false;
}

void tile_patch_copy_block_row(MmxState *s) {
    uint16_t p24 = mmx_dp_r16(s, 0x24u);
    uint16_t p14 = mmx_dp_r16(s, 0x14u);
    uint16_t p18 = mmx_dp_r16(s, 0x18u);
    uint16_t y = s->y;
    mmx_wram_w16(s, (uint16_t)(p14 + y), bg_read24_u16(s, s->db, p24));
    p24 = (uint16_t)(p24 + 2u);
    mmx_wram_w16(s, (uint16_t)(p14 + y + 2u), bg_read24_u16(s, s->db, p24));
    p24 = (uint16_t)(p24 + 2u);
    mmx_wram_w16(s, (uint16_t)(p18 + y), bg_read24_u16(s, s->db, p24));
    p24 = (uint16_t)(p24 + 2u);
    mmx_wram_w16(s, (uint16_t)(p18 + y + 2u), bg_read24_u16(s, s->db, p24));
    p24 = (uint16_t)(p24 + 2u);
    mmx_dp_w16(s, 0x24u, p24);
    s->y = (uint16_t)(y + 4u);
}

void tile_patch_copy_block_column(MmxState *s) {
    uint16_t p24 = mmx_dp_r16(s, 0x24u);
    uint16_t p14 = mmx_dp_r16(s, 0x14u);
    uint16_t p18 = mmx_dp_r16(s, 0x18u);
    uint16_t y = s->y;
    mmx_wram_w16(s, (uint16_t)(p14 + y), bg_read24_u16(s, s->db, p24));
    p24 = (uint16_t)(p24 + 2u);
    mmx_wram_w16(s, (uint16_t)(p18 + y), bg_read24_u16(s, s->db, p24));
    p24 = (uint16_t)(p24 + 2u);
    mmx_wram_w16(s, (uint16_t)(p14 + y + 2u), bg_read24_u16(s, s->db, p24));
    p24 = (uint16_t)(p24 + 2u);
    mmx_wram_w16(s, (uint16_t)(p18 + y + 2u), bg_read24_u16(s, s->db, p24));
    p24 = (uint16_t)(p24 + 2u);
    mmx_dp_w16(s, 0x24u, p24);
    s->y = (uint16_t)(y + 4u);
}

void tile_patch_emit_dma(MmxState *s) {
    uint16_t p14 = (uint16_t)((mmx_wram_r16(s, WRAM_VRAM_WRAM_QUEUE_SIZE) & 0x07FFu) + 0xF000u);
    mmx_dp_w16(s, 0x14u, p14);
    uint16_t cnt = mmx_wram_r16(s, WRAM_BG_DRAW_X);
    uint16_t p18 = (uint16_t)((cnt << 2) + 4u + p14);
    mmx_dp_w16(s, 0x18u, p18);
    mmx_dp_w16(s, 0x16u, 0x007Eu);
    mmx_dp_w16(s, 0x1Au, 0x007Eu);
    uint8_t flags = mmx_wram_r8(s, WRAM_BG_DRAW_PREV_X);
    mmx_wram_w8(s, p14, flags);
    mmx_wram_w8(s, p18, flags);
    uint16_t vram = mmx_dp_r16(s, WRAM_SCRATCH + 12u);
    mmx_wram_w16(s, (uint16_t)(p14 + 1u), vram);
    mmx_wram_w16(s, (uint16_t)(p18 + 1u), (uint16_t)(vram + mmx_dp_r16(s, WRAM_SCRATCH + 8u)));
    uint8_t len = (uint8_t)((cnt << 2) & 0xFFu);
    mmx_wram_w8(s, (uint16_t)(p14 + 3u), len);
    mmx_wram_w8(s, (uint16_t)(p18 + 3u), len);
    s->y = 4u;
    uint8_t saved_db = s->db;
    uint8_t blk_bank = (mmx_dp_r16(s, 0x28u) == 0u)
        ? mmx_wram_r8(s, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u)
        : mmx_wram_r8(s, WRAM_STAGE_LAYER2_BLOCKS_PTR + 2u);
    while (mmx_wram_r16(s, WRAM_BG_DRAW_X) != 0u) {
        uint16_t p1c = mmx_dp_r16(s, 0x1Cu);
        uint16_t blk = mmx_rom_r16(s, 0x84u, p1c);
        mmx_dp_w16(s, 0x24u, (uint16_t)((blk << 3) + mmx_wram_r16(s, WRAM_BG_DRAW_BLOCK_DATA)));
        s->db = blk_bank;
        if (mmx_wram_r16(s, WRAM_BG_DRAW_PREV_Y) != 0u) {
            tile_patch_copy_block_column(s);
        } else {
            tile_patch_copy_block_row(s);
        }
        s->db = saved_db;
        mmx_dp_w16(s, 0x1Cu, (uint16_t)(p1c + 2u));
        mmx_wram_w16(s, WRAM_BG_DRAW_X, (uint16_t)(mmx_wram_r16(s, WRAM_BG_DRAW_X) - 1u));
    }
    mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE_SIZE, (uint16_t)((uint16_t)(s->y + p18) - 0xF000u));
}

void tile_patch_flush_run(MmxState *s) {
    if ((mmx_dp_r16(s, WRAM_SCRATCH + 8u) & 0x0001u) != 0u) {
        tile_patch_split_column(s);
    } else {
        tile_patch_split_row(s);
    }
    if (!s->c) {
        tile_patch_emit_dma(s);
        mmx_dp_w16(s, WRAM_SCRATCH + 12u, mmx_wram_r16(s, 0x0012u));
        mmx_dp_w16(s, 0x1Cu, mmx_wram_r16(s, 0x001Eu));
        mmx_wram_w16(s, WRAM_BG_DRAW_X, mmx_wram_r16(s, 0x0026u));
    }
    tile_patch_emit_dma(s);
}

void tile_patch_apply_at(MmxState *s) {
    uint16_t saved_dp = s->dp;
    uint8_t saved_db = s->db;
    uint8_t idx = (uint8_t)(s->a & 0xFFu);
    uint8_t carry = (uint8_t)((idx & 0x80u) != 0u ? 1u : 0u);
    uint8_t y0 = (uint8_t)(idx << 1);
    s->db = 0x84u;
    s->dp = 0x0000u;
    uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    uint8_t x0 = (uint8_t)(y0 + mmx_rom_r8(s, 0x84u, (uint16_t)(0xB8ACu + lvl)) + carry);
    uint16_t p20 = (uint16_t)(mmx_rom_r8(s, 0x84u, (uint16_t)(0xB8ACu + x0)) |
                              ((uint16_t)mmx_rom_r8(s, 0x84u, (uint16_t)(0xB8ADu + x0)) << 8));
    mmx_dp_w16(s, 0x20u, p20);
    mmx_wram_w16(s, WRAM_BG_DRAW_VRAM_BASE, 0x5000u);
    mmx_wram_w16(s, WRAM_BG_DRAW_BLOCK_DATA, mmx_wram_r16(s, WRAM_STAGE_LAYER1_BLOCKS_PTR));
    uint16_t l2_off = 0x0000u;
    uint8_t hdr0 = mmx_rom_r8(s, 0x84u, p20);
    if (hdr0 != 0u) {
        if ((hdr0 & 0x01u) == 0u) {
            mmx_wram_w16(s, WRAM_BG_DRAW_VRAM_BASE, 0x5800u);
            mmx_wram_w16(s, WRAM_BG_DRAW_BLOCK_DATA, mmx_wram_r16(s, WRAM_STAGE_LAYER2_BLOCKS_PTR));
            l2_off = 0x8600u;
        }
        mmx_dp_w16(s, 0x28u, l2_off);
        uint16_t y = 1u;
        for (;;) {
            mmx_wram_w16(s, WRAM_BG_DRAW_Y, 0u);
            mmx_wram_w16(s, WRAM_BG_DRAW_X, 0u);
            uint16_t step = 0x0020u;
            mmx_wram_w16(s, WRAM_BG_DRAW_PREV_Y, 0u);
            uint16_t w = mmx_rom_r16(s, 0x84u, (uint16_t)(p20 + y));
            uint16_t h = (uint16_t)(w & 0x007Fu);
            if (h == 0u) {
                break;
            }
            if ((h & 0x0001u) != 0u) {
                step = 0x0001u;
                mmx_wram_w16(s, WRAM_BG_DRAW_PREV_Y, 0x0002u);
            }
            mmx_dp_w16(s, WRAM_SCRATCH + 8u, step);
            mmx_dp_w16(s, WRAM_SCRATCH + 10u, (uint16_t)(h >> 1));
            mmx_wram_w16(s, WRAM_BG_DRAW_PREV_X, (uint16_t)(w & 0x0081u));
            y++;
            mmx_dp_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_rom_r16(s, 0x84u, (uint16_t)(p20 + y)) + mmx_dp_r16(s, 0x2Cu)));
            y = (uint16_t)(y + 2u);
            mmx_dp_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_rom_r16(s, 0x84u, (uint16_t)(p20 + y)) + mmx_dp_r16(s, 0x2Eu)));
            y = (uint16_t)(y + 2u);
            mmx_dp_w16(s, 0x24u, (uint16_t)(mmx_rom_r16(s, 0x84u, (uint16_t)(p20 + y)) + p20));
            y = (uint16_t)(y + 2u);
            for (;;) {
                if (mmx_dp_r16(s, 0x28u) == 0u) {
                    block_map_offset_at(s);
                } else {
                    block_map_layer2_offset_at(s);
                }
                uint16_t moff = (uint16_t)(s->x + mmx_dp_r16(s, 0x28u));
                uint16_t p24 = mmx_dp_r16(s, 0x24u);
                mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + (uint32_t)moff, mmx_rom_r16(s, 0x84u, p24));
                tile_patch_track_visible(s);
                mmx_dp_w16(s, 0x24u, (uint16_t)(p24 + 2u));
                uint8_t coff = (uint8_t)mmx_wram_r16(s, WRAM_BG_DRAW_PREV_Y);
                mmx_dp_w16(s, coff, (uint16_t)(mmx_dp_r16(s, coff) + 0x0010u));
                uint16_t rem = (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH + 10u) - 1u);
                mmx_dp_w16(s, WRAM_SCRATCH + 10u, rem);
                if (rem == 0u) {
                    break;
                }
            }
            if (mmx_wram_r16(s, WRAM_BG_DRAW_X) != 0u) {
                tile_patch_flush_run(s);
            }
        }
    }
    s->db = saved_db;
    s->dp = saved_dp;
}

void tile_patch_apply(MmxState *s) {
    mmx_wram_w16(s, 0x002Cu, 0u);
    mmx_wram_w16(s, 0x002Eu, 0u);
    tile_patch_apply_at(s);
}

static void draw_screen(MmxState *s, void (*select_layer)(MmxState *)) {
    uint8_t saved_db = s->db;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    s->m8 = false;
    s->x8 = false;
    select_layer(s);
    s->a = 0x00F0u;
    for (;;) {
        bg_draw_row_at_offset(s);
        if (s->n) {
            break;
        }
        bg_draw_row_at_offset(s);
        if (s->n) {
            break;
        }
        uint16_t offset = s->a;
        s->db = mmx_wram_r8(s, WRAM_BG_DRAW_BLOCK_DATA + 2u);
        task_yield(s);
        s->a = offset;
    }
    s->db = saved_db;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void bg1_draw_screen(MmxState *s) {
    draw_screen(s, bg_draw_select_layer1);
}

void bg2_draw_screen(MmxState *s) {
    draw_screen(s, bg_draw_select_layer2);
}
