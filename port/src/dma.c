#include "mmx_routines.h"

void dma_read_record_split_bank(MmxState *s) {
    uint16_t ptr = mmx_dp_r16(s, 0x10u);
    uint16_t y = s->y;
    uint16_t len = s->a;
    mmx_dp_w16(s, 0x00u, len);
    y = (uint16_t)(y + 2u);
    uint16_t vram = mmx_rom_r16(s, s->db, (uint16_t)(ptr + y));
    mmx_dp_w16(s, 0x14u, vram);
    y = (uint16_t)(y + 2u);
    uint16_t src = mmx_rom_r16(s, s->db, (uint16_t)(ptr + y));
    mmx_dp_w16(s, 0x18u, src);
    y = (uint16_t)(y + 2u);
    uint16_t bank_word = mmx_rom_r16(s, s->db, (uint16_t)(ptr + y));
    mmx_dp_w16(s, 0x1Au, bank_word);
    y = (uint16_t)(y + 1u);
    s->y = y;

    uint32_t end = (uint32_t)src + (uint32_t)len;
    if (end <= 0x10000u) {
        s->c = false;
        return;
    }
    uint16_t second_len = (uint16_t)(end & 0xFFFFu);
    mmx_dp_w16(s, 0x02u, second_len);
    uint16_t first_len = (uint16_t)(len - second_len);
    mmx_dp_w16(s, 0x00u, first_len);
    mmx_dp_w16(s, 0x1Cu, (uint16_t)((first_len >> 1) + vram));
    s->c = true;
}

void vram_dma_list_queue(MmxState *s) {
    uint16_t ptr = mmx_rom_r16(s, s->db, (uint16_t)(0x98C5u + s->y));
    mmx_dp_w16(s, 0x10u, ptr);
    s->y = 0u;
    uint8_t x = mmx_dp_r8(s, WRAM_VRAM_QUEUE_SIZE);
    for (;;) {
        uint16_t len = mmx_rom_r16(s, s->db, (uint16_t)(ptr + s->y));
        if (len & 0x0001u) {
            break;
        }
        s->a = len;
        dma_read_record_split_bank(s);
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + 3u + x, mmx_dp_r16(s, 0x00u));
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + 1u + x, mmx_dp_r16(s, 0x14u));
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + 5u + x, mmx_dp_r16(s, 0x18u));
        uint8_t bank = mmx_dp_r8(s, 0x1Au);
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + 7u + x, bank);
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + x, 0x80u);
        if (s->c) {
            x = (uint8_t)(x + 8u);
            mmx_wram_w16(s, WRAM_VRAM_QUEUE + 3u + x, mmx_dp_r16(s, 0x02u));
            mmx_wram_w16(s, WRAM_VRAM_QUEUE + 1u + x, mmx_dp_r16(s, 0x1Cu));
            mmx_wram_w16(s, WRAM_VRAM_QUEUE + 5u + x, 0x8000u);
            mmx_wram_w8(s, WRAM_VRAM_QUEUE + 7u + x, (uint8_t)(bank + 1u));
            mmx_wram_w8(s, WRAM_VRAM_QUEUE + x, 0x80u);
        }
        uint16_t next_x = (uint16_t)x + 8u;
        x = (uint8_t)next_x;
        if (next_x >= 0x100u) {
            break;
        }
    }
    mmx_dp_w8(s, WRAM_VRAM_QUEUE_SIZE, x);
    s->m8 = true;
    s->x8 = true;
}

void vram_dma_list_queue_long(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    vram_dma_list_queue(s);
    s->dp = saved_dp;
}

void oam_clear(MmxState *s) {
    for (uint32_t sprite = 0; sprite < 128u; sprite++) {
        mmx_wram_w8(s, WRAM_OAM_BUFFER + sprite * 4u + 1u, 0xE0u);
    }
    for (uint32_t i = 0; i < 0x20u; i++) {
        mmx_wram_w8(s, WRAM_OAM_BUFFER + 0x0200u + i, 0u);
    }
    mmx_dp_w8(s, 0xE4u, 0u);
    mmx_dp_w8(s, 0xE5u, 0u);
    s->x = 0x00FFu;
}

void screen_clear_and_yield(MmxState *s) {
    oam_clear(s);
    mmx_dp_w8(s, WRAM_VRAM_CLEAR_MASK, (uint8_t)(mmx_dp_r8(s, WRAM_VRAM_CLEAR_MASK) | 0x07u));
    task_yield(s);
}

void bg2_tilemap_clear_request(MmxState *s) {
    mmx_dp_w8(s, WRAM_VRAM_CLEAR_MASK, (uint8_t)(mmx_dp_r8(s, WRAM_VRAM_CLEAR_MASK) | 0x02u));
}

static uint8_t read_text_byte(const MmxState *s, uint8_t *y) {
    uint8_t value = mmx_rom_r8(s, s->db, (uint16_t)(mmx_dp_r16(s, 0x10u) + *y));
    (*y)++;
    return value;
}

void text_print(MmxState *s) {
    uint8_t text = (uint8_t)s->a;
    bool erase = (text & 0x80u) != 0u;
    s->m8 = true;
    s->x8 = true;
    mmx_dp_w8(s, 0x02u, text);
    mmx_dp_w16(s, 0x10u, mmx_rom_r16(s, s->db, (uint16_t)(0x910Bu + (text & 0x7Fu) * 2u)));
    uint8_t x = mmx_dp_r8(s, WRAM_VRAM_INLINE_QUEUE_SIZE);
    uint8_t y = 0u;
    for (;;) {
        uint8_t length = read_text_byte(s, &y);
        if (length == 0u) {
            break;
        }
        uint8_t attr = read_text_byte(s, &y);
        mmx_dp_w8(s, 0x01u, attr);
        mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + x + 3u, (uint8_t)(length << 1));
        mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + x, 0x80u);
        x++;
        mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + x, read_text_byte(s, &y));
        x++;
        mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + x, read_text_byte(s, &y));
        x = (uint8_t)(x + 2u);
        for (; length != 0u; length--) {
            uint8_t tile = read_text_byte(s, &y);
            mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + x, erase ? 0u : tile);
            x++;
            mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + x, erase ? 0u : attr);
            x++;
        }
        mmx_dp_w8(s, 0x00u, 0u);
    }
    mmx_dp_w8(s, WRAM_VRAM_INLINE_QUEUE_SIZE, x);
    s->x = x;
    s->y = (uint8_t)(y - 1u);
}

void vram_tilemap_rect_queue_long(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    uint16_t record = mmx_rom_r16(s, s->db, (uint16_t)(0x9AB4u + s->y));
    uint8_t width = (uint8_t)(mmx_rom_r8(s, s->db, record) << 1);
    uint8_t rows = mmx_rom_r8(s, s->db, (uint16_t)(record + 1u));
    uint16_t vram = mmx_rom_r16(s, s->db, (uint16_t)(record + 2u));
    uint16_t source = mmx_rom_r16(s, s->db, (uint16_t)(record + 4u));
    uint8_t bank = mmx_rom_r8(s, s->db, (uint16_t)(record + 6u));
    uint8_t x = mmx_dp_r8(s, WRAM_VRAM_QUEUE_SIZE);
    do {
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + x, 0x80u);
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + x + 1u, vram);
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + x + 3u, width);
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + x + 5u, source);
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + x + 7u, bank);
        x = (uint8_t)(x + 8u);
        vram = (uint16_t)(vram + 0x0020u);
        source = (uint16_t)(source + width);
        rows--;
    } while (rows != 0u);
    mmx_dp_w16(s, 0x10u, record);
    mmx_dp_w16(s, 0x14u, width);
    mmx_dp_w16(s, 0x18u, vram);
    mmx_dp_w16(s, 0x1Cu, source);
    mmx_dp_w8(s, 0x1Eu, bank);
    mmx_dp_w8(s, WRAM_VRAM_QUEUE_SIZE, x);
    s->x = x;
    s->y = 0u;
    s->m8 = true;
    s->dp = saved_dp;
}

static uint16_t solid_plane_pair(uint8_t color, unsigned plane) {
    uint16_t low = (color >> plane) & 1u ? 0x00FFu : 0x0000u;
    uint16_t high = (color >> (plane + 1u)) & 1u ? 0xFF00u : 0x0000u;
    return (uint16_t)(high | low);
}

void vram_write_solid_tiles(MmxState *s) {
    mmx_reg_w8(s, HW_VMAIN, 0x80u);
    mmx_reg_w8(s, HW_VMADDL, 0x00u);
    mmx_reg_w8(s, HW_VMADDH, mmx_rom_r8(s, s->db, (uint16_t)(0x812Fu + s->x)));
    for (uint8_t color = 0u; color < 16u; color++) {
        for (unsigned plane = 0; plane < 4u; plane += 2u) {
            for (unsigned row = 0; row < 8u; row++) {
                mmx_reg_w16(s, HW_VMDATAL, solid_plane_pair(color, plane));
            }
        }
    }
    mmx_dp_w8(s, 0x02u, 0x00u);
}

void hdma_channels_clear(MmxState *s) {
    for (uint32_t channel = 0; channel < 7u; channel++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + channel * 7u, 0x00u);
    }
    mmx_reg_w8(s, HW_HDMAEN, 0x00u);
}
