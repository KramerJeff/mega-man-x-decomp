#include "mmx_routines.h"

void object_mark_player_contact_always(MmxState *s) {
    uint16_t saved_x = s->x;
    bool saved_c = s->c;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;

    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (s->c) {
        uint8_t flags = (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0xC0u);
        s->y = mmx_wram_r16(s, WRAM_SCRATCH);
        if (s->y & 0x8000u) {
            flags &= (uint8_t)(~0x40u);
        }
        mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, flags);
    }

    s->x = saved_x;
    s->y &= saved_x8 ? 0x00FFu : 0xFFFFu;
    s->c = saved_c;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

static void player_test_wall_common(MmxState *s, uint8_t probe_x_off) {
    uint16_t hb = mmx_dp_r16(s, OBJ_HITBOX);
    uint8_t bank = s->db;
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(probe_x_off + mmx_rom_r8(s, bank, (uint16_t)(hb + 5u))));
    mmx_dp_w8(s, 0x81u, 0x00u);

    uint8_t y6 = mmx_rom_r8(s, bank, (uint16_t)(hb + 6u));
    uint8_t y8 = mmx_rom_r8(s, bank, (uint16_t)(hb + 8u));
    uint8_t y9 = mmx_rom_r8(s, bank, (uint16_t)(hb + 9u));

    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(y6 + y8 - y9));
    object_probe_tile(s);
    uint8_t t = (uint8_t)(s->a & 0x3Fu);
    if (t == 0x3Cu) {
        s->c = true;
        s->v = true;
        s->x8 = true;
        return;
    }
    if (t >= 0x34u) {
        s->x8 = true;
        if (t == 0x36u) {
            s->c = false;
            return;
        }
        s->c = true;
        s->v = false;
        return;
    }

    mmx_dp_w8(s, 0x81u, 0x01u);
    mmx_dp_w8(s, OBJ_PROBE_Y, y6);
    object_probe_tile(s);
    t = (uint8_t)(s->a & 0x3Fu);
    if (t >= 0x34u) {
        s->x8 = true;
        if (t == 0x36u) {
            s->c = false;
            return;
        }
        s->c = true;
        s->v = false;
        return;
    }

    mmx_dp_w8(s, 0x81u, 0x02u);
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(y6 - y8));
    object_probe_tile(s);
    t = (uint8_t)(s->a & 0x3Fu);
    s->x8 = true;
    if (t < 0x34u || t == 0x36u) {
        s->c = false;
        return;
    }
    s->c = true;
    s->v = false;
}

void player_test_wall_right(MmxState *s) {
    uint16_t hb = mmx_dp_r16(s, OBJ_HITBOX);
    uint8_t w = (uint8_t)(mmx_rom_r8(s, s->db, (uint16_t)(hb + 7u)) + 0x08u);
    player_test_wall_common(s, w);
}

void player_test_wall_left(MmxState *s) {
    uint16_t hb = mmx_dp_r16(s, OBJ_HITBOX);
    uint8_t w = (uint8_t)((uint8_t)(0u - mmx_rom_r8(s, s->db, (uint16_t)(hb + 7u))) - 0x08u);
    player_test_wall_common(s, w);
}

void player_test_wall_near(MmxState *s) {
    player_test_wall_right(s);
    if (s->c) {
        s->y = 0x00u;
        return;
    }
    player_test_wall_left(s);
    if (s->c) {
        s->y = 0x40u;
    }
}

void object_floor_slope_class(MmxState *s) {
    uint8_t vt = mmx_dp_r8(s, OBJ_VERTICAL_TILE);
    uint8_t cls;
    if (vt == 0u) {
        cls = 4u;
    } else if ((int8_t)(vt - 3u) < 0) {
        cls = 0u;
    } else if ((int8_t)(vt - 5u) < 0) {
        cls = 1u;
    } else if ((int8_t)(vt - 9u) < 0) {
        cls = 2u;
    } else if ((int8_t)(vt - 13u) < 0) {
        cls = 3u;
    } else {
        cls = 4u;
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | cls);
}

void object_floor_slope_index(MmxState *s) {
    uint16_t xspd = mmx_dp_r16(s, OBJ_X_SPEED);
    object_floor_slope_class(s);
    uint8_t cls = get_a8(s);
    if (xspd != 0u) {
        if (cls == 4u) {
            if (xspd & 0x8000u) {
                cls = 5u;
            }
        } else if (!(xspd & 0x8000u)) {
            cls = mmx_rom_r8(s, s->db, (uint16_t)(0xBB9Au + cls));
        }
    } else {
        uint8_t attr = mmx_dp_r8(s, OBJ_ATTR);
        if (cls == 4u) {
            if (!(attr & 0x40u)) {
                cls = 5u;
            }
        } else if (attr & 0x40u) {
            cls = mmx_rom_r8(s, s->db, (uint16_t)(0xBB9Au + cls));
        }
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | cls);
}
