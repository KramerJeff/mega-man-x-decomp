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
