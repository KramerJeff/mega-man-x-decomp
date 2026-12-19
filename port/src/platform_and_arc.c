#include "mmx_routines.h"

void object_mark_player_contact(MmxState *s) {
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;

    if ((mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) & 0x80u) == 0u) {
        s->x = 0x0BA8u;
        object_test_hitbox_overlap(s);
        if (s->c) {
            if ((mmx_wram_r8(s, WRAM_SCRATCH + 1u) & 0x80u) == 0u) {
                mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x40u));
            } else {
                mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) & 0xBFu));
            }
            mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x80u));
        }
    }

    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void object_platform_collide_player(MmxState *s) {
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;

    if (mmx_dp_r8(s, 0x2Cu) != 0u) {
        if (((mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS)) & 0x04u) == 0u) {
            uint16_t dx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_dp_r16(s, OBJ_PREV_X));
            mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + dx));
            uint16_t dy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_dp_r16(s, OBJ_PREV_Y));
            mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + dy));
        }
    }
    mmx_dp_w8(s, 0x2Cu, 0u);

    if ((mmx_wram_r8(s, 0x0E22u) & 0x40u) == 0u) {
        s->x = 0x0BA8u;
        object_test_hitbox_overlap(s);
        if (s->c) {
            uint16_t ox = mmx_wram_r16(s, WRAM_SCRATCH + 4u);
            uint16_t oy = mmx_wram_r16(s, WRAM_SCRATCH + 6u);
            if (ox >= oy) {
                uint16_t dy = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
                if ((dy & 0x8000u) != 0u) {
                    uint16_t step = (uint16_t)(dy + 1u);
                    if (((uint16_t)(step - 0xFFF8u) & 0x8000u) != 0u) {
                        step = 0xFFF8u;
                    }
                    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + step));
                }
                if ((mmx_wram_r8(s, WRAM_SCRATCH + 3u) & 0x80u) != 0u) {
                    mmx_dp_w8(s, 0x2Cu, 1u);
                    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x04u));
                } else {
                    if (((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) | mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS)) & 0x04u) == 0u) {
                        mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x08u));
                    }
                }
            } else {
                uint16_t dx = mmx_wram_r16(s, WRAM_SCRATCH);
                uint16_t step;
                if ((dx & 0x8000u) == 0u) {
                    step = (uint16_t)(dx - 1u);
                    if (step >= 0x0009u) {
                        step = 0x0008u;
                    }
                } else {
                    step = (uint16_t)(dx + 1u);
                    if (((uint16_t)(step - 0xFFF8u) & 0x8000u) != 0u) {
                        step = 0xFFF8u;
                    }
                }
                mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + step));
                uint8_t bit = ((mmx_wram_r8(s, WRAM_SCRATCH + 1u) & 0x80u) != 0u) ? 0x01u : 0x02u;
                mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | bit));
            }
        }
    }

    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void prng_step_signed_count(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    uint8_t v = (uint8_t)(s->a & 0xFFu);
    uint8_t mask = (uint8_t)(s->y & 0xFFu);
    mmx_dp_w8(s, WRAM_SCRATCH, v);
    mmx_dp_w8(s, WRAM_SCRATCH + 2u, mask);

    if (v == 0u) {
        v = 0x81u;
        mmx_dp_w8(s, WRAM_SCRATCH, v);
    } else {
        prng_next(s);
        if (((uint8_t)(s->a & 0xFFu) & mask) != 0u) {
            if ((v & 0x80u) != 0u) {
                v = 0u;
            }
            v++;
            mmx_dp_w8(s, WRAM_SCRATCH, v);
            if (v >= 3u) {
                v = 0x81u;
                mmx_dp_w8(s, WRAM_SCRATCH, v);
            }
        } else {
            if ((v & 0x80u) == 0u) {
                v = 0x80u;
            }
            v++;
            mmx_dp_w8(s, WRAM_SCRATCH, v);
            if ((v & 0x7Fu) >= 3u) {
                v = 1u;
                mmx_dp_w8(s, WRAM_SCRATCH, v);
            }
        }
    }

    s->dp = saved_dp;
    s->a = (uint16_t)((s->a & 0xFF00u) | mmx_wram_r8(s, WRAM_SCRATCH));
}

void item_table_collect_pickups(MmxState *s) {
    uint16_t y = 0u;
    for (uint16_t x = 0x1628u; x < 0x1928u; x = (uint16_t)(x + 0x30u)) {
        if (mmx_wram_r16(s, x + OBJ_ACTIVE) != 0u) {
            uint8_t t = mmx_wram_r8(s, x + OBJ_TYPE);
            if (t != 0u && t != 3u && (t < 6u || t == 0x0Bu)) {
                mmx_wram_w16(s, y, x);
                y = (uint16_t)(y + 2u);
            }
        }
    }
    s->y = y;
    s->m8 = true;
    s->x8 = true;
}

void arc_solver_lookup_velocity(MmxState *s) {
    uint16_t idx = (uint16_t)(((mmx_dp_r8(s, 0x10u) + 1u) & 0xFFu) << 2);
    int16_t vx_tbl = (int16_t)mmx_rom_r16(s, 0x86u, (uint16_t)(0xBBD7u + idx));
    int8_t scale = (int8_t)mmx_dp_r8(s, WRAM_SCRATCH + 8u);
    int32_t prod_x = (int32_t)vx_tbl * (int32_t)scale;
    mmx_dp_w16(s, WRAM_SCRATCH, (uint16_t)((uint32_t)prod_x >> 8));

    int16_t vy_tbl = (int16_t)mmx_rom_r16(s, 0x86u, (uint16_t)(0xBBD9u + idx));
    int32_t prod_y = (int32_t)vy_tbl * (int32_t)scale;
    mmx_dp_w16(s, WRAM_SCRATCH + 2u, (uint16_t)((uint32_t)prod_y >> 8));
}

void arc_solver_flight_time(MmxState *s) {
    mmx_dp_w16(s, 0x14u, 0u);
    mmx_dp_w16(s, 0x1Au, 0u);
    uint16_t vy = mmx_dp_r16(s, WRAM_SCRATCH + 2u);
    mmx_dp_w16(s, 0x16u, vy);
    uint16_t acc = 0u;
    uint16_t target = mmx_dp_r16(s, WRAM_SCRATCH + 14u);
    uint8_t dy_neg = mmx_dp_r8(s, 0x13u);

    for (;;) {
        uint32_t next_acc = (uint32_t)acc + (uint32_t)vy;
        if (next_acc > 0xFFFFu || (uint16_t)next_acc >= target) {
            break;
        }
        acc = (uint16_t)next_acc;
        mmx_dp_w16(s, 0x14u, (uint16_t)(mmx_dp_r16(s, 0x14u) + 1u));
        if (dy_neg != 0u) {
            uint16_t nv = (uint16_t)(vy + 0x0040u);
            if (nv >= 0x2000u) {
                break;
            }
            vy = nv;
            mmx_dp_w16(s, 0x16u, vy);
        } else {
            if (vy < 0x0040u) {
                mmx_dp_w16(s, 0x1Au, (uint16_t)(mmx_dp_r16(s, 0x1Au) + 1u));
                break;
            }
            vy = (uint16_t)(vy - 0x0040u);
            mmx_dp_w16(s, 0x16u, vy);
        }
    }

    uint16_t apex_t = (uint16_t)((mmx_dp_r16(s, WRAM_SCRATCH + 2u) / 0x0040u) << 1);
    uint16_t t14 = mmx_dp_r16(s, 0x14u);
    if (dy_neg != 0u) {
        mmx_dp_w16(s, 0x14u, (uint16_t)(apex_t + t14));
    } else {
        mmx_dp_w16(s, 0x14u, (uint16_t)(apex_t - t14));
    }
}

void arc_solver_test_x_reach(MmxState *s) {
    int16_t vx = (int16_t)mmx_dp_r16(s, WRAM_SCRATCH);
    int8_t t = (int8_t)mmx_dp_r8(s, 0x14u);
    int32_t prod = (int32_t)vx * (int32_t)t;
    uint16_t reach = (uint16_t)((uint32_t)prod >> 8);
    s->c = (reach >= mmx_dp_r16(s, WRAM_SCRATCH + 10u));
}

void object_solve_arc_speed(MmxState *s) {
    uint16_t saved_dp = s->dp;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;

    s->dp = 0x0000u;
    mmx_dp_w16(s, 0x12u, 0u);
    mmx_dp_w16(s, 0x10u, 0xFFFFu);

    uint16_t dx = (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH) - mmx_dp_r16(s, WRAM_SCRATCH + 4u));
    if ((dx & 0x8000u) != 0u) {
        mmx_dp_w16(s, 0x12u, (uint16_t)(mmx_dp_r16(s, 0x12u) + 1u));
        dx = (uint16_t)(0u - dx);
    }
    mmx_dp_w16(s, WRAM_SCRATCH + 10u, dx);

    uint16_t dy = (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH + 6u) - mmx_dp_r16(s, WRAM_SCRATCH + 2u));
    if (((uint16_t)(dy - 0x0100u) & 0x8000u) == 0u) {
        dy = 0x00FFu;
    }
    if ((dy & 0x8000u) != 0u) {
        mmx_dp_w16(s, 0x13u, (uint16_t)(mmx_dp_r16(s, 0x13u) + 1u));
        dy = (uint16_t)(0u - dy);
    }
    mmx_dp_w16(s, WRAM_SCRATCH + 12u, dy);
    mmx_dp_w16(s, WRAM_SCRATCH + 14u, (uint16_t)((dy << 8) | (dy >> 8)));
    mmx_dp_w16(s, WRAM_SCRATCH + 8u, (uint16_t)(mmx_dp_r16(s, WRAM_SCRATCH + 8u) >> 5));

    arc_solver_lookup_velocity(s);
    arc_solver_flight_time(s);
    bool need_search = (mmx_dp_r8(s, 0x1Au) != 0u);
    if (!need_search) {
        arc_solver_test_x_reach(s);
        need_search = s->c;
    }

    if (need_search) {
        mmx_dp_w8(s, 0x18u, 0x10u);
        mmx_dp_w8(s, 0x10u, 0x20u);
        do {
            arc_solver_lookup_velocity(s);
            arc_solver_flight_time(s);
            bool increase = (mmx_dp_r8(s, 0x1Au) != 0u);
            if (!increase) {
                arc_solver_test_x_reach(s);
                increase = s->c;
            }
            uint8_t step = mmx_dp_r8(s, 0x18u);
            uint8_t angle = mmx_dp_r8(s, 0x10u);
            mmx_dp_w8(s, 0x10u, increase ? (uint8_t)(angle + step) : (uint8_t)(angle - step));
            step >>= 1;
            mmx_dp_w8(s, 0x18u, step);
        } while (mmx_dp_r8(s, 0x18u) != 0u);
        arc_solver_lookup_velocity(s);
    }

    if (mmx_dp_r8(s, 0x12u) != 0u) {
        mmx_dp_w16(s, WRAM_SCRATCH, (uint16_t)(0u - mmx_dp_r16(s, WRAM_SCRATCH)));
    }

    s->dp = saved_dp;
    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}
