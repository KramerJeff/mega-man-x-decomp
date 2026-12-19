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

void demo_load_progress(MmxState *s) {
    mmx_wram_w8(s, 0x1F83u, mmx_wram_r8(s, 0x18410u));
    mmx_wram_w8(s, 0x1F84u, mmx_wram_r8(s, 0x18411u));
    mmx_wram_w8(s, 0x1F85u, mmx_wram_r8(s, 0x18412u));
    mmx_wram_w8(s, 0x1F86u, mmx_wram_r8(s, 0x18413u));
    mmx_wram_w8(s, 0x1F9Au, mmx_wram_r8(s, 0x18414u));
    mmx_wram_w8(s, 0x1F99u, mmx_wram_r8(s, 0x18415u));
    mmx_wram_w8(s, 0x1F9Cu, mmx_wram_r8(s, 0x18428u));
    for (uint32_t k = 0; k <= 0x11u; k++) {
        mmx_wram_w8(s, 0x1F87u + k, mmx_wram_r8(s, 0x18416u + k));
    }
    mmx_wram_w8(s, 0x11F7Bu, 0x00u);
    mmx_wram_w8(s, 0x11F7Eu, 0x00u);
}

void demo_pad_clear(MmxState *s) {
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 0u, 0x0000u);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 2u, 0x0000u);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 4u, 0x0000u);
}

static void demo_decode_buttons(MmxState *s, uint32_t pair_off) {
    uint8_t b0 = mmx_wram_r8(s, pair_off);
    uint8_t b1 = mmx_wram_r8(s, pair_off + 1u);
    uint8_t tmp = (uint8_t)(b0 & 0xCFu);
    mmx_dp_w8(s, 0x00u, tmp);
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA + 1u, (uint8_t)(((b1 >> 2) & 0x10u) | tmp));
    tmp = (uint8_t)(b0 & 0x30u);
    mmx_dp_w8(s, 0x00u, tmp);
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA + 0u, (uint8_t)((b1 & 0x80u) | tmp));
}

void demo_pad_state_init(MmxState *s) {
    mmx_wram_w8(s, 0x1F26u, 0x00u);
    mmx_wram_w8(s, WRAM_DEMO_STATE, 0x02u);
    demo_load_progress(s);
    mmx_wram_w8(s, WRAM_FRAME_COUNTER_EFFECTIVE, mmx_wram_r8(s, 0x1840Au));
    mmx_wram_w8(s, WRAM_LEVEL_ID, mmx_wram_r8(s, 0x1840Bu));
    mmx_wram_w8(s, WRAM_CHECKPOINT, mmx_wram_r8(s, 0x1840Cu));
    mmx_wram_w8(s, 0x18401u, (uint8_t)(mmx_wram_r8(s, 0x18441u) & 0x3Fu));
    demo_decode_buttons(s, 0x18440u);
    mmx_wram_w16(s, 0x18402u, mmx_wram_r16(s, WRAM_PRNG));
    mmx_wram_w16(s, WRAM_PRNG, mmx_wram_r16(s, 0x18406u));
    mmx_wram_w16(s, 0x18408u, 0x0000u);
    uint16_t init_pad = (uint16_t)(mmx_wram_r16(s, 0x1843Fu) & 0xFF00u);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 0u, init_pad);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 2u, init_pad);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 4u, init_pad);
}

void demo_pad_state_play(MmxState *s) {
    uint8_t cnt = (uint8_t)(mmx_wram_r8(s, 0x18401u) - 1u);
    if (cnt != 0u) {
        mmx_wram_w8(s, 0x18401u, cnt);
    } else {
        uint16_t idx = (uint16_t)(mmx_wram_r16(s, 0x18408u) + 2u);
        mmx_wram_w16(s, 0x18408u, idx);
        mmx_wram_w8(s, 0x18401u, (uint8_t)(mmx_wram_r8(s, 0x18441u + idx) & 0x3Fu));
        if (idx == 0x1BFEu || idx >= mmx_wram_r16(s, 0x1840Du)) {
            mmx_wram_w8(s, WRAM_DEMO_STATE, 0x04u);
            mmx_wram_w8(s, WRAM_PRNG, mmx_wram_r8(s, 0x18402u));
            mmx_wram_w8(s, WRAM_PRNG + 1u, mmx_wram_r8(s, 0x18403u));
            demo_pad_clear(s);
            return;
        }
    }
    uint16_t idx = mmx_wram_r16(s, 0x18408u);
    demo_decode_buttons(s, 0x18440u + idx);
    uint16_t prev = mmx_wram_r16(s, WRAM_PLAYER_PAD_DATA + 2u);
    uint16_t cur = mmx_wram_r16(s, WRAM_PLAYER_PAD_DATA + 0u);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 4u, (uint16_t)((~prev) & cur));
}

void demo_pad_update(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA + 2u, mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 0u));
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA + 3u, mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 1u));
    switch (mmx_wram_r8(s, WRAM_DEMO_STATE)) {
        case 0x00u:
            demo_pad_state_init(s);
            break;
        case 0x02u:
            demo_pad_state_play(s);
            break;
        case 0x04u:
            demo_pad_clear(s);
            break;
    }
}
