#include "mmx_routines.h"

void prng_next(MmxState *s) {
    uint16_t v = mmx_wram_r16(s, WRAM_PRNG);
    uint16_t t = (uint16_t)((v << 1) + v);
    uint8_t hi = (uint8_t)(t >> 8);
    uint8_t lo = (uint8_t)(t & 0xFFu);
    mmx_wram_w8(s, WRAM_PRNG + 1u, hi);
    uint8_t next_lo = (uint8_t)(hi + mmx_wram_r8(s, WRAM_PRNG));
    mmx_wram_w8(s, WRAM_PRNG, next_lo);
    s->a = (uint16_t)(((uint16_t)lo << 8) | next_lo);
}
