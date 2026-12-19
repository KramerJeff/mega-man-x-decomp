#include "mmx_routines.h"

static uint16_t sign_extend_u8(uint8_t v) {
    return (v & 0x80u) ? (uint16_t)(0xFF00u | v) : (uint16_t)v;
}

void object_test_hitbox_overlap(MmxState *s) {
    uint16_t hb_a = mmx_dp_r16(s, OBJ_HITBOX);
    if (hb_a == 0u) {
        s->c = false;
        return;
    }
    uint16_t hb_b = mmx_wram_r16(s, (uint32_t)(s->x + OBJ_HITBOX));
    if (hb_b == 0u) {
        s->c = false;
        return;
    }

    uint16_t bx = mmx_wram_r16(s, (uint32_t)(s->x + OBJ_X_POS));
    uint16_t by = mmx_wram_r16(s, (uint32_t)(s->x + OBJ_Y_POS));
    uint16_t ax = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t ay = mmx_dp_r16(s, OBJ_Y_POS);
    uint8_t b_attr = mmx_wram_r8(s, (uint32_t)(s->x + OBJ_ATTR));
    uint8_t a_attr = mmx_dp_r8(s, OBJ_ATTR);

    mmx_wram_w16(s, WRAM_SCRATCH + 4u, bx);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, by);
    mmx_wram_w16(s, WRAM_SCRATCH + 12u, ax);
    mmx_wram_w16(s, WRAM_SCRATCH + 14u, ay);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, b_attr);
    mmx_wram_w8(s, WRAM_SCRATCH + 9u, a_attr);

    uint8_t bank = s->db;
    uint16_t sum_w = (uint8_t)(mmx_rom_r8(s, bank, (uint16_t)(hb_a + 2u)) + mmx_rom_r8(s, bank, (uint16_t)(hb_b + 2u)));
    uint16_t sum_h = (uint8_t)(mmx_rom_r8(s, bank, (uint16_t)(hb_a + 3u)) + mmx_rom_r8(s, bank, (uint16_t)(hb_b + 3u)));
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, sum_w);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, sum_h);

    uint16_t off_bx = sign_extend_u8(mmx_rom_r8(s, bank, hb_b));
    if (b_attr & 0x40u) {
        off_bx = (uint16_t)(0u - off_bx);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 10u, off_bx);
    mmx_wram_w16(s, 0x0010u, 0u);

    uint16_t off_ax = sign_extend_u8(mmx_rom_r8(s, bank, hb_a));
    if (a_attr & 0x40u) {
        off_ax = (uint16_t)(0u - off_ax);
    }
    uint16_t dx = (uint16_t)(off_ax + ax - bx - off_bx);
    uint16_t sign_flag = 0u;
    if (dx & 0x8000u) {
        sign_flag = 0xFFFFu;
        mmx_wram_w16(s, 0x0010u, sign_flag);
        dx = (uint16_t)(0u - dx);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, dx);

    bool overlap_x = (sum_w >= dx);
    uint16_t pen_x = (uint16_t)(sum_w - dx + 1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, pen_x);
    if (!(sign_flag & 0x0080u)) {
        pen_x = (uint16_t)(0u - pen_x);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, pen_x);
    if (!overlap_x) {
        s->c = false;
        s->m8 = true;
        return;
    }

    uint16_t off_by = sign_extend_u8(mmx_rom_r8(s, bank, (uint16_t)(hb_b + 1u)));
    mmx_wram_w16(s, WRAM_SCRATCH + 10u, off_by);
    mmx_wram_w16(s, 0x0010u, 0u);

    uint16_t off_ay = sign_extend_u8(mmx_rom_r8(s, bank, (uint16_t)(hb_a + 1u)));
    uint16_t dy = (uint16_t)(off_ay + ay - by - off_by);
    sign_flag = 0u;
    if (dy & 0x8000u) {
        sign_flag = 0xFFFFu;
        mmx_wram_w16(s, 0x0010u, sign_flag);
        dy = (uint16_t)(0u - dy);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, dy);

    bool overlap_y = (sum_h >= dy);
    uint16_t pen_y = (uint16_t)(sum_h - dy + 1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, pen_y);
    if (!(sign_flag & 0x0080u)) {
        pen_y = (uint16_t)(0u - pen_y);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, pen_y);
    s->c = overlap_y;
    s->m8 = true;
}

void enemy_test_other_enemies(MmxState *s) {
    uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
    mmx_dp_w8(s, 0x27u, hp);
    if (hp == 0u || mmx_dp_r8(s, 0x30u) != 0u || mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        s->m8 = true;
        s->x8 = true;
        s->z = true;
        return;
    }
    for (uint16_t x = 0x0E68u; x < 0x1228u; x = (uint16_t)(x + 0x0040u)) {
        mmx_wram_w16(s, WRAM_SCRATCH, s->dp);
        if (x == s->dp) {
            continue;
        }
        if (mmx_wram_r8(s, x) == 0u || mmx_wram_r8(s, (uint32_t)(x + 0x30u)) != 0u) {
            continue;
        }
        s->x = x;
        object_test_hitbox_overlap(s);
        if (s->c) {
            s->a = (uint16_t)((s->a & 0xFF00u) | mmx_wram_r8(s, (uint32_t)(x + OBJ_TYPE)));
            mmx_wram_w16(s, WRAM_SCRATCH, x);
            s->x8 = true;
            return;
        }
    }
    s->m8 = true;
    s->x8 = true;
    s->z = true;
}

void object_test_enemy_shots(MmxState *s) {
    if (mmx_dp_r8(s, 0x30u) != 0u || mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        s->m8 = true;
        s->x8 = true;
        return;
    }
    for (uint16_t x = 0x1428u; x < 0x1628u; x = (uint16_t)(x + 0x0040u)) {
        if (mmx_wram_r8(s, x) == 0u) {
            continue;
        }
        s->x = x;
        object_test_hitbox_overlap(s);
        if (s->c) {
            if (mmx_wram_r8(s, (uint32_t)(x + 0x28u)) != 0u) {
                mmx_wram_w16(s, (uint32_t)(x + OBJ_ACTIVE), 0u);
                mmx_wram_w16(s, (uint32_t)(x + OBJ_SUB_STATE), 0u);
                mmx_wram_w16(s, (uint32_t)(x + OBJ_SCREEN_FLAGS), 0u);
                mmx_wram_w16(s, (uint32_t)(x + 0x2Cu), 0u);
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
                s->m8 = true;
                s->x8 = true;
                return;
            }
            s->n = true;
            s->m8 = true;
            s->x8 = true;
            return;
        }
    }
    s->a = (uint16_t)(s->a & 0xFF00u);
    s->m8 = true;
    s->x8 = true;
}
