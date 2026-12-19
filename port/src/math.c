#include "mmx_routines.h"

void distance_long(MmxState *s) {
    uint16_t dx = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 0u) - mmx_wram_r16(s, WRAM_SCRATCH + 4u));
    if (dx & 0x8000u) {
        dx = (uint16_t)(0u - dx);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, dx);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, dx);

    uint16_t dy = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 2u) - mmx_wram_r16(s, WRAM_SCRATCH + 6u));
    if (dy & 0x8000u) {
        dy = (uint16_t)(0u - dy);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, dy);

    if (!((uint16_t)(dy - dx) & 0x8000u)) {
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, dy);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, dx);
    }

    uint16_t shift = 0u;
    uint16_t major = mmx_wram_r16(s, WRAM_SCRATCH + 0u);
    uint16_t minor = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
    while (major & 0xFF00u) {
        minor >>= 1;
        major >>= 1;
        shift++;
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, major);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, minor);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, shift);

    uint16_t maj_sq = (uint16_t)((uint16_t)(major & 0xFFu) * (uint16_t)(major & 0xFFu));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, maj_sq);
    uint16_t min_sq = (uint16_t)((uint16_t)(minor & 0xFFu) * (uint16_t)(minor & 0xFFu));
    uint16_t target = (uint16_t)(min_sq + maj_sq);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, target);

    uint16_t cur = maj_sq;
    uint16_t r = major;
    do {
        uint32_t t1 = (uint32_t)cur + r;
        uint16_t c1 = (t1 > 0xFFFFu) ? 1u : 0u;
        cur = (uint16_t)((t1 & 0xFFFFu) + r + c1 + 1u);
        r++;
    } while (cur < target);
    r--;
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, r);

    if (shift != 0u) {
        r = (uint16_t)(r << shift);
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, r);
    }
}

void angle_between_points(MmxState *s) {
    uint8_t idx = 0u;
    uint16_t dx = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 4u) - mmx_wram_r16(s, WRAM_SCRATCH + 0u));
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, dx);
    if (dx & 0x8000u) {
        dx = (uint16_t)(0u - dx);
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, dx);
        idx = (uint8_t)(idx + 0x20u);
    }

    uint16_t dy = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 2u) - mmx_wram_r16(s, WRAM_SCRATCH + 6u));
    mmx_wram_w16(s, WRAM_SCRATCH + 10u, dy);
    if (dy & 0x8000u) {
        dy = (uint16_t)(0u - dy);
        mmx_wram_w16(s, WRAM_SCRATCH + 10u, dy);
        idx = (uint8_t)(idx + 0x10u);
    }

    if (dy < dx) {
        uint16_t tmp = dy;
        dy = dx;
        dx = tmp;
        mmx_wram_w16(s, WRAM_SCRATCH + 10u, dy);
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, dx);
        idx = (uint8_t)(idx + 0x08u);
    }

    uint16_t dx8 = (uint16_t)(dx << 3);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, dx8);
    uint16_t dy2 = (uint16_t)(dy << 1);
    mmx_wram_w16(s, WRAM_SCRATCH + 12u, dy2);

    for (uint8_t k = 0u; k < 4u; k++) {
        if (dy >= dx8) {
            break;
        }
        dy = (uint16_t)(dy + dy2);
        mmx_wram_w16(s, WRAM_SCRATCH + 10u, dy);
        idx++;
    }

    uint8_t angle = mmx_rom_r8(s, s->db, (uint16_t)(0xBB5Au + idx));
    s->a = (uint16_t)((s->a & 0xFF00u) | angle);
}

void object_angle_to_player(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    angle_between_points(s);
}
