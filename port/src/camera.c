#include "mmx_routines.h"

void camera_shake_x_start_at(MmxState *s) {
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_X_TIME, (uint8_t)(s->a & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_X_AMOUNT, (uint8_t)(s->x & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_X_PERIOD, (uint8_t)(s->y & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_X_COUNT, (uint8_t)(s->y & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_X_SIGN, 0x00u);
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_CAMERA_SHAKE_FLAGS) | 0x01u));
}

void camera_shake_x_start(MmxState *s) {
    uint16_t saved_x = s->x;
    uint16_t saved_y = s->y;
    s->x = 0x03u;
    s->y = 0x01u;
    camera_shake_x_start_at(s);
    s->x = saved_x;
    s->y = saved_y;
}

void camera_shake_y_start_at(MmxState *s) {
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_Y_TIME, (uint8_t)(s->a & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_Y_AMOUNT, (uint8_t)(s->x & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_Y_PERIOD, (uint8_t)(s->y & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_Y_COUNT, (uint8_t)(s->y & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_Y_SIGN, 0x00u);
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_CAMERA_SHAKE_FLAGS) | 0x02u));
}

void camera_shake_y_start(MmxState *s) {
    uint16_t saved_x = s->x;
    uint16_t saved_y = s->y;
    s->x = 0x03u;
    s->y = 0x01u;
    camera_shake_y_start_at(s);
    s->x = saved_x;
    s->y = saved_y;
}

void camera_state_frozen(MmxState *s) {
    (void)s;
}

void camera_state_init(MmxState *s) {
    mmx_dp_w16(s, 0x22u, mmx_dp_r16(s, 0x05u));
    mmx_dp_w16(s, 0x24u, mmx_dp_r16(s, 0x08u));
    mmx_dp_w16(s, 0x18u, mmx_dp_r16(s, 0x10u));
    mmx_dp_w16(s, 0x16u, mmx_dp_r16(s, 0x0Eu));
    mmx_dp_w16(s, 0x26u, mmx_dp_r16(s, 0x14u));
    mmx_dp_w16(s, 0x20u, mmx_dp_r16(s, 0x12u));
    mmx_dp_w16(s, 0x0Au, 0x0002u);
    mmx_dp_w16(s, 0x0Cu, 0x0008u);
    mmx_dp_w8(s, 0x01u, 0x02u);
}

void camera_follow_player_x(MmxState *s) {
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t cx = mmx_dp_r16(s, 0x05u);
    int16_t d_lo = (int16_t)(px - cx - mmx_dp_r16(s, 0x2Cu));
    if (d_lo < 0) {
        mmx_dp_w16(s, 0x05u, (uint16_t)(cx + (uint16_t)d_lo));
        return;
    }
    int16_t d_hi = (int16_t)(px - cx - mmx_dp_r16(s, 0x2Eu));
    if (d_hi > 0) {
        mmx_dp_w16(s, 0x05u, (uint16_t)(cx + (uint16_t)d_hi));
    }
}

void camera_follow_player_y(MmxState *s) {
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    uint16_t cy = mmx_dp_r16(s, 0x08u);
    int16_t d_lo = (int16_t)(py - cy - mmx_dp_r16(s, 0x28u));
    if (d_lo < 0) {
        mmx_dp_w16(s, 0x08u, (uint16_t)(cy + (uint16_t)d_lo));
        return;
    }
    int16_t d_hi = (int16_t)(py - cy - mmx_dp_r16(s, 0x2Au));
    if (d_hi > 0) {
        mmx_dp_w16(s, 0x08u, (uint16_t)(cy + (uint16_t)d_hi));
    }
}

void camera_limit_step_x(MmxState *s) {
    uint16_t prev = mmx_dp_r16(s, 0x22u);
    int16_t diff = (int16_t)(mmx_dp_r16(s, 0x05u) - prev);
    int16_t lim = (int16_t)mmx_dp_r16(s, 0x0Cu);
    int16_t neg_lim = (int16_t)mmx_dp_r16(s, 0x1Au);
    if (diff >= 0) {
        if ((int16_t)(diff - lim) >= 0) {
            diff = lim;
        }
    } else if ((int16_t)(diff - neg_lim) < 0) {
        diff = neg_lim;
    }
    mmx_dp_w16(s, 0x05u, (uint16_t)(prev + (uint16_t)diff));
}

void camera_limit_step_y(MmxState *s) {
    uint16_t prev = mmx_dp_r16(s, 0x24u);
    int16_t diff = (int16_t)(mmx_dp_r16(s, 0x08u) - prev);
    int16_t lim = (int16_t)mmx_dp_r16(s, 0x0Cu);
    int16_t neg_lim = (int16_t)mmx_dp_r16(s, 0x1Au);
    if (diff >= 0) {
        if ((int16_t)(diff - lim) >= 0) {
            diff = lim;
        }
    } else if ((int16_t)(diff - neg_lim) < 0) {
        diff = neg_lim;
    }
    mmx_dp_w16(s, 0x08u, (uint16_t)(prev + (uint16_t)diff));
}

void camera_clamp_to_area(MmxState *s) {
    uint16_t max_x = mmx_dp_r16(s, 0x10u);
    if ((int16_t)(max_x - mmx_dp_r16(s, 0x05u)) < 0) {
        mmx_dp_w16(s, 0x05u, max_x);
        uint16_t edge = (uint16_t)(max_x + 0x0100u);
        mmx_wram_w16(s, WRAM_SCRATCH, edge);
        if ((int16_t)((uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0x0008u) - edge) >= 0) {
            mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(max_x + 0x00F8u));
        }
    }
    uint16_t min_x = mmx_dp_r16(s, 0x0Eu);
    if ((int16_t)(min_x - mmx_dp_r16(s, 0x05u)) >= 0) {
        mmx_dp_w16(s, 0x05u, min_x);
        if ((int16_t)((uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - 0x0008u) - min_x) < 0) {
            mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(min_x + 0x0008u));
        }
    }
    uint16_t max_y = mmx_dp_r16(s, 0x14u);
    if ((int16_t)(max_y - mmx_dp_r16(s, 0x08u)) < 0) {
        mmx_dp_w16(s, 0x08u, max_y);
        uint16_t pit = (uint16_t)(max_y + 0x00E0u);
        mmx_wram_w16(s, WRAM_SCRATCH, pit);
        if ((int16_t)((uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + 0xFFE0u) - pit) < 0) {
            return;
        }
        if ((mmx_wram_r16(s, WRAM_PLAYER_HEALTH) & 0x007Fu) == 0u) {
            return;
        }
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x7Fu);
        player_take_damage(s);
    }
    uint16_t min_y = mmx_dp_r16(s, 0x12u);
    if ((int16_t)(min_y - mmx_dp_r16(s, 0x08u)) >= 0) {
        mmx_dp_w16(s, 0x08u, min_y);
    }
}

void camera_state_follow(MmxState *s) {
    mmx_dp_w16(s, 0x22u, mmx_dp_r16(s, 0x05u));
    mmx_dp_w16(s, 0x24u, mmx_dp_r16(s, 0x08u));
    mmx_dp_w16(s, 0x1Au, (uint16_t)(0u - mmx_dp_r16(s, 0x0Cu)));
    camera_follow_player_y(s);
    camera_follow_player_x(s);
    camera_limit_step_x(s);
    camera_limit_step_y(s);
    camera_clamp_to_area(s);
}

void camera_shake_x(MmxState *s) {
    uint8_t time = (uint8_t)(mmx_dp_r8(s, 0x31u) - 1u);
    mmx_dp_w8(s, 0x31u, time);
    if (time == 0u) {
        mmx_dp_w8(s, 0x30u, (uint8_t)(mmx_dp_r8(s, 0x30u) & (uint8_t)(~0x01u)));
        s->m8 = false;
        return;
    }
    uint8_t cnt = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, cnt);
    if (cnt == 0u) {
        mmx_dp_w8(s, 0x3Cu, (uint8_t)(mmx_dp_r8(s, 0x3Cu) ^ 0x80u));
        mmx_dp_w8(s, 0x38u, mmx_dp_r8(s, 0x36u));
    }
    if (!(mmx_dp_r8(s, 0x3Cu) & 0x80u)) {
        uint16_t amt = mmx_dp_r8(s, 0x3Au);
        mmx_wram_w16(s, WRAM_SCRATCH, amt);
        mmx_dp_w16(s, 0x05u, (uint16_t)(mmx_dp_r16(s, 0x05u) + amt));
    }
    s->m8 = false;
}

void camera_shake_y(MmxState *s) {
    uint8_t time = (uint8_t)(mmx_dp_r8(s, 0x32u) - 1u);
    mmx_dp_w8(s, 0x32u, time);
    if (time == 0u) {
        mmx_dp_w8(s, 0x30u, (uint8_t)(mmx_dp_r8(s, 0x30u) & (uint8_t)(~0x02u)));
        s->m8 = false;
        return;
    }
    uint8_t cnt = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
    mmx_dp_w8(s, 0x39u, cnt);
    if (cnt == 0u) {
        mmx_dp_w8(s, 0x3Du, (uint8_t)(mmx_dp_r8(s, 0x3Du) ^ 0x80u));
        mmx_dp_w8(s, 0x39u, mmx_dp_r8(s, 0x37u));
    }
    if (!(mmx_dp_r8(s, 0x3Du) & 0x80u)) {
        uint16_t amt = mmx_dp_r8(s, 0x3Bu);
        mmx_wram_w16(s, WRAM_SCRATCH, amt);
        mmx_dp_w16(s, 0x08u, (uint16_t)(mmx_dp_r16(s, 0x08u) + amt));
    }
    s->m8 = false;
}

void camera_approach_target_bounds(MmxState *s) {
    uint16_t step = mmx_dp_r16(s, 0x0Au);
    uint16_t cx = mmx_dp_r16(s, 0x05u);
    uint16_t cy = mmx_dp_r16(s, 0x08u);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);

    uint16_t tgt = mmx_dp_r16(s, 0x16u);
    if (tgt != mmx_dp_r16(s, 0x0Eu)) {
        uint16_t nv;
        if ((int16_t)(tgt - cx) >= 0) {
            nv = (uint16_t)(cx + step);
            if ((int16_t)(nv - tgt) >= 0) {
                nv = tgt;
            }
        } else {
            uint16_t diff = (uint16_t)(px - cx - mmx_dp_r16(s, 0x2Cu));
            uint16_t c = ((uint32_t)(uint16_t)(px - cx) >= mmx_dp_r16(s, 0x2Cu)) ? 1u : 0u;
            if ((uint16_t)(diff + 0x0002u + c) < 0x0004u) {
                nv = tgt;
            } else {
                int16_t dp = (int16_t)(px - mmx_wram_r16(s, 0x0BCAu));
                if (dp >= 0) {
                    dp = 0;
                }
                nv = (uint16_t)(cx + (uint16_t)dp - step);
                if ((int16_t)(nv - tgt) < 0) {
                    nv = tgt;
                }
            }
        }
        mmx_dp_w16(s, 0x0Eu, nv);
    }

    tgt = mmx_dp_r16(s, 0x18u);
    if (tgt != mmx_dp_r16(s, 0x10u)) {
        uint16_t nv;
        if ((int16_t)(tgt - cx) < 0) {
            nv = (uint16_t)(cx - step);
            if ((int16_t)(nv - tgt) < 0) {
                nv = tgt;
            }
        } else {
            uint16_t diff = (uint16_t)(px - cx - mmx_dp_r16(s, 0x2Eu));
            uint16_t c = ((uint32_t)(uint16_t)(px - cx) >= mmx_dp_r16(s, 0x2Eu)) ? 1u : 0u;
            if ((uint16_t)(diff + 0x0002u + c) < 0x0004u) {
                nv = tgt;
            } else {
                int16_t dp = (int16_t)(px - mmx_wram_r16(s, 0x0BCAu));
                if (dp < 0) {
                    dp = 0;
                }
                nv = (uint16_t)(cx + (uint16_t)dp + step);
                if ((int16_t)(nv - tgt) >= 0) {
                    nv = tgt;
                }
            }
        }
        mmx_dp_w16(s, 0x10u, nv);
    }

    tgt = mmx_dp_r16(s, 0x20u);
    if (tgt != mmx_dp_r16(s, 0x12u)) {
        uint16_t nv;
        if ((int16_t)(tgt - cy) >= 0) {
            nv = (uint16_t)(cy + step);
            if ((int16_t)(nv - tgt) >= 0) {
                nv = tgt;
            }
        } else {
            uint16_t diff = (uint16_t)(py - cy - mmx_dp_r16(s, 0x28u));
            uint16_t c = ((uint32_t)(uint16_t)(py - cy) >= mmx_dp_r16(s, 0x28u)) ? 1u : 0u;
            mmx_wram_w16(s, WRAM_SCRATCH, diff);
            if ((uint16_t)(diff + 0x0002u + c) < 0x0004u) {
                nv = tgt;
            } else {
                int16_t dp = (int16_t)(py - mmx_wram_r16(s, 0x0BCCu));
                if (dp >= 0) {
                    dp = 0;
                }
                nv = (uint16_t)(cy + (uint16_t)dp - step);
                if ((int16_t)(nv - tgt) < 0) {
                    nv = tgt;
                }
            }
        }
        mmx_dp_w16(s, 0x12u, nv);
    }

    tgt = mmx_dp_r16(s, 0x26u);
    if (tgt != mmx_dp_r16(s, 0x14u)) {
        uint16_t nv;
        if ((int16_t)(tgt - cy) < 0) {
            nv = (uint16_t)(cy - step);
            if ((int16_t)(nv - tgt) < 0) {
                nv = tgt;
            }
        } else {
            uint16_t diff = (uint16_t)(py - cy - mmx_dp_r16(s, 0x2Au));
            uint16_t c = ((uint32_t)(uint16_t)(py - cy) >= mmx_dp_r16(s, 0x2Au)) ? 1u : 0u;
            mmx_wram_w16(s, WRAM_SCRATCH, diff);
            if ((uint16_t)(diff + 0x0002u + c) < 0x0004u) {
                nv = tgt;
            } else {
                int16_t dp = (int16_t)(py - mmx_wram_r16(s, 0x0BCCu));
                if (dp < 0) {
                    dp = 0;
                }
                nv = (uint16_t)(cy + (uint16_t)dp + step);
                if ((int16_t)(nv - tgt) >= 0) {
                    nv = tgt;
                }
            }
        }
        mmx_dp_w16(s, 0x14u, nv);
    }
}

void bg2_scroll_state_frozen(MmxState *s) {
    (void)s;
}

void bg2_scroll_state_init(MmxState *s) {
    mmx_dp_w8(s, 0x01u, 0x02u);
    s->m8 = false;
}

void bg2_parallax_x(MmxState *s) {
    mmx_dp_w16(s, 0x05u, (uint16_t)((mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) >> 1) + mmx_dp_r16(s, 0x0Au)));
}

void bg2_parallax_y(MmxState *s) {
    mmx_dp_w16(s, 0x08u, (uint16_t)((mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) >> 1) + mmx_dp_r16(s, 0x0Cu)));
}

static void limit_bg2_axis(MmxState *s, uint8_t cur_off, uint8_t prev_off) {
    uint16_t cur = mmx_dp_r16(s, cur_off);
    uint16_t prev = mmx_dp_r16(s, prev_off);
    int16_t diff = (int16_t)(cur - prev);
    if (diff >= 0) {
        if (diff >= 0x0010) {
            if (diff >= 0x0108) {
                mmx_dp_w16(s, cur_off, (uint16_t)(cur - 0x0100u));
            } else {
                mmx_dp_w16(s, cur_off, (uint16_t)(prev + 0x0010u));
            }
        }
    } else {
        uint16_t adiff = (uint16_t)(0u - (uint16_t)diff);
        if ((int16_t)adiff >= 0x0010) {
            if ((int16_t)adiff >= 0x0108) {
                mmx_dp_w16(s, cur_off, (uint16_t)(cur + 0x0100u));
            } else {
                mmx_dp_w16(s, cur_off, (uint16_t)(prev - 0x0010u));
            }
        }
    }
}

void bg2_scroll_limit_step(MmxState *s) {
    limit_bg2_axis(s, 0x05u, 0x22u);
    limit_bg2_axis(s, 0x08u, 0x24u);
}

void bg2_scroll_state_parallax(MmxState *s) {
    bg2_parallax_y(s);
    bg2_parallax_x(s);
    bg2_scroll_limit_step(s);
}

void bg2_scroll_state_offset(MmxState *s) {
    mmx_dp_w16(s, 0x05u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + mmx_dp_r16(s, 0x0Au)));
    mmx_dp_w16(s, 0x08u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + mmx_dp_r16(s, 0x0Cu)));
    bg2_scroll_limit_step(s);
}

void bg2_scroll_state_parallax_x(MmxState *s) {
    bg2_parallax_x(s);
    mmx_dp_w16(s, 0x08u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + mmx_dp_r16(s, 0x0Cu)));
    bg2_scroll_limit_step(s);
}

void bg2_scroll_state_parallax_y(MmxState *s) {
    mmx_dp_w16(s, 0x05u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + mmx_dp_r16(s, 0x0Au)));
    bg2_parallax_y(s);
    bg2_scroll_limit_step(s);
}

void bg2_scroll_slide_in_init(MmxState *s) {
    uint16_t cy = mmx_dp_r16(s, 0x08u);
    mmx_dp_w16(s, 0x1Cu, cy);
    mmx_dp_w16(s, 0x08u, (uint16_t)(cy + 0x0100u));
    mmx_dp_w8(s, 0x02u, 0x02u);
}

void bg2_scroll_slide_in_step(MmxState *s) {
    uint16_t cy = (uint16_t)(mmx_dp_r16(s, 0x08u) - 0x0010u);
    mmx_dp_w16(s, 0x08u, cy);
    if (cy == mmx_dp_r16(s, 0x1Cu)) {
        mmx_dp_w8(s, 0x01u, mmx_dp_r8(s, 0x03u));
        mmx_dp_w16(s, 0x02u, 0x0000u);
        mmx_wram_w16(s, WRAM_BG2_SLIDE_ACTIVE, 0x0000u);
    }
}

void bg2_scroll_state_slide_in(MmxState *s) {
    if (mmx_dp_r8(s, 0x02u) == 0u) {
        bg2_scroll_slide_in_init(s);
    } else {
        bg2_scroll_slide_in_step(s);
    }
}

void bg2_scroll_stop_long(MmxState *s) {
    mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, 0x0Cu);
    mmx_wram_w8(s, 0x1E9Au, 0x0Cu);
    mmx_wram_w8(s, 0x1E88u, 0x00u);
}

void bg2_scroll_slide_in(MmxState *s) {
    uint8_t cur = mmx_wram_r8(s, WRAM_BG2_CAMERA_STATE);
    if (cur != 0x06u) {
        mmx_wram_w8(s, 0x1E8Bu, cur);
    }
    mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, 0x06u);
    mmx_wram_w8(s, 0x1E8Au, 0x00u);
    mmx_wram_w8(s, WRAM_BG2_SLIDE_ACTIVE, 0x06u);
}

void bg2_scroll_slide_in_long(MmxState *s) {
    bg2_scroll_slide_in(s);
}

void bg2_scroll_redraw_rows_init(MmxState *s) {
    mmx_dp_w16(s, 0x1Cu, 0x0000u);
    mmx_dp_w16(s, 0x0Eu, mmx_dp_r16(s, 0x05u));
    mmx_dp_w16(s, 0x10u, mmx_dp_r16(s, 0x08u));
    mmx_dp_w8(s, 0x02u, 0x02u);
}

void bg2_scroll_redraw_columns_track(MmxState *s) {
    mmx_dp_w16(s, 0x05u, (uint16_t)((mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) & 0x01FFu) + mmx_dp_r16(s, 0x0Au)));
    mmx_dp_w16(s, 0x08u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + mmx_dp_r16(s, 0x0Cu)));
}

void camera_update(MmxState *s) {
    uint16_t saved_dp = s->dp;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    s->m8 = false;
    s->dp = 0x1E48u;
    switch (mmx_dp_r8(s, 0x01u)) {
    case 0x00u: camera_state_init(s); break;
    case 0x02u: camera_state_follow(s); break;
    case 0x04u: camera_state_frozen(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, 0x30u) & 0x01u) {
        camera_shake_x(s);
    }
    if (mmx_dp_r8(s, 0x30u) & 0x02u) {
        camera_shake_y(s);
    }
    camera_approach_target_bounds(s);
    if (mmx_dp_r8(s, 0x00u) != 0u) {
        bg1_draw_scroll_edges(s);
    }
    mmx_wram_w16(s, WRAM_CAMERA_X, mmx_dp_r16(s, 0x05u));
    mmx_wram_w16(s, WRAM_CAMERA_Y, mmx_dp_r16(s, 0x08u));
    s->dp = saved_dp;
    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
}

static void bg2_scroll_run_state(MmxState *s, uint8_t state) {
    switch (state) {
    case 0x00u: bg2_scroll_state_init(s); break;
    case 0x02u: bg2_scroll_state_parallax(s); break;
    case 0x04u: bg2_scroll_state_offset(s); break;
    case 0x06u: bg2_scroll_state_slide_in(s); break;
    case 0x08u: bg2_scroll_state_redraw_rows(s); break;
    case 0x0Au: bg2_scroll_state_redraw_columns(s); break;
    case 0x0Cu: bg2_scroll_state_frozen(s); break;
    case 0x0Eu: bg2_scroll_state_parallax_x(s); break;
    case 0x10u: bg2_scroll_state_parallax_y(s); break;
    default: break;
    }
}

void bg2_scroll_redraw_rows_step(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, 0x0Eu));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, 0x10u) + mmx_dp_r16(s, 0x1Cu)));
    bg2_draw_row_at(s);
    bg2_scroll_run_state(s, mmx_dp_r8(s, 0x03u));
    uint16_t drawn = (uint16_t)(mmx_dp_r16(s, 0x1Cu) + 0x0010u);
    mmx_dp_w16(s, 0x1Cu, drawn);
    if (drawn >= 0x0100u) {
        mmx_dp_w8(s, 0x01u, mmx_dp_r8(s, 0x03u));
        mmx_dp_w16(s, 0x02u, 0x0000u);
    }
}

void bg2_scroll_state_redraw_rows(MmxState *s) {
    if (mmx_dp_r8(s, 0x02u) == 0x00u) {
        bg2_scroll_redraw_rows_init(s);
    } else {
        bg2_scroll_redraw_rows_step(s);
    }
}

void bg2_scroll_redraw_columns_step(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, 0x0Eu) + mmx_dp_r16(s, 0x1Au)));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, 0x10u));
    bg2_draw_column_at(s);
    uint16_t drawn = (uint16_t)(mmx_dp_r16(s, 0x1Au) + 0x0010u);
    mmx_dp_w16(s, 0x1Au, drawn);
    if (drawn >= 0x0200u) {
        mmx_dp_w8(s, 0x02u, 0x04u);
    }
    bg2_scroll_redraw_columns_track(s);
}

void bg2_scroll_redraw_columns_init(MmxState *s) {
    mmx_dp_w16(s, 0x1Au, 0x0000u);
    mmx_dp_w16(s, 0x0Eu, mmx_dp_r16(s, 0x05u));
    mmx_dp_w16(s, 0x10u, mmx_dp_r16(s, 0x08u));
    mmx_dp_w8(s, 0x02u, 0x02u);
    mmx_wram_w8(s, 0x1E88u, 0x00u);
    bg2_scroll_redraw_columns_step(s);
}

void bg2_scroll_state_redraw_columns(MmxState *s) {
    switch (mmx_dp_r8(s, 0x02u)) {
    case 0x00u: bg2_scroll_redraw_columns_init(s); break;
    case 0x02u: bg2_scroll_redraw_columns_step(s); break;
    case 0x04u: bg2_scroll_redraw_columns_track(s); break;
    default: break;
    }
}

void bg2_scroll_update(MmxState *s) {
    uint16_t saved_dp = s->dp;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    s->m8 = false;
    s->dp = 0x1E88u;
    if (mmx_dp_r8(s, 0x12u) == 0u) {
        mmx_dp_w16(s, 0x22u, mmx_dp_r16(s, 0x05u));
        mmx_dp_w16(s, 0x24u, mmx_dp_r16(s, 0x08u));
    }
    bg2_scroll_run_state(s, mmx_dp_r8(s, 0x01u));
    if (mmx_dp_r8(s, 0x00u) != 0u) {
        bg2_draw_scroll_edges(s);
    }
    mmx_wram_w16(s, WRAM_BG2_HSCROLL, mmx_dp_r16(s, 0x05u));
    mmx_wram_w16(s, WRAM_BG2_VSCROLL, mmx_dp_r16(s, 0x08u));
    s->dp = saved_dp;
    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
}
