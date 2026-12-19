#include "mmx_routines.h"

static uint8_t test_button_mask(uint8_t mask, uint8_t raw) {
    if (mask == 0u) {
        return 0u;
    }
    return ((raw & mask) == mask) ? 1u : 0u;
}

void player_pad_map_buttons(MmxState *s) {
    uint8_t raw = mmx_dp_r8(s, 0x02u);
    uint8_t b0 = 0u;
    uint8_t b1 = 0u;

    b0 = (uint8_t)((b0 >> 1) | (test_button_mask(mmx_wram_r8(s, WRAM_BUTTON_CONFIG + 4u), raw) << 7));
    b0 = (uint8_t)((b0 >> 1) | (test_button_mask(mmx_wram_r8(s, WRAM_BUTTON_CONFIG + 3u), raw) << 7));
    b0 >>= 1;
    mmx_dp_w8(s, 0x00u, b0);
    uint8_t out_lo = (uint8_t)((b0 >> 1) | (test_button_mask(mmx_wram_r8(s, WRAM_BUTTON_CONFIG + 2u), raw) << 7));
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA, out_lo);

    b1 = (uint8_t)((b1 >> 1) | (test_button_mask(mmx_wram_r8(s, WRAM_BUTTON_CONFIG + 5u), raw) << 7));
    b1 >>= 1;
    b1 = (uint8_t)((b1 >> 1) | (test_button_mask(mmx_wram_r8(s, WRAM_BUTTON_CONFIG + 0u), raw) << 7));
    mmx_dp_w8(s, 0x01u, b1);
    uint8_t out_hi = (uint8_t)((b1 >> 1) | (test_button_mask(mmx_wram_r8(s, WRAM_BUTTON_CONFIG + 1u), raw) << 7));
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA + 1u, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 1u) | out_hi));
}

void player_pad_update(MmxState *s) {
    uint16_t prev = mmx_wram_r16(s, WRAM_PLAYER_PAD_DATA);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 2u, prev);

    uint8_t a7 = mmx_dp_r8(s, 0xA7u);
    uint8_t a8 = mmx_dp_r8(s, 0xA8u);
    uint8_t raw = (uint8_t)(((a7 >> 2) & 0x3Cu) | (a8 & 0xC0u) | ((a8 >> 4) & 0x03u));
    mmx_dp_w8(s, 0x02u, raw);
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA + 1u, (uint8_t)(a8 & 0x0Fu));

    player_pad_map_buttons(s);

    uint16_t cur = mmx_wram_r16(s, WRAM_PLAYER_PAD_DATA);
    uint16_t pressed = (uint16_t)((~prev) & cur);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 4u, pressed);
    s->m8 = true;
    s->x8 = true;
}
