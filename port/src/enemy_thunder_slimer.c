#include "mmx_enemy.h"

void enemy_thunder_slimer_random_16(MmxState *s) {
    prng_next(s);
    s->a = (s->a & 0xFF00u) | (s->a & 0x000Fu);
}

void enemy_thunder_slimer_test_half_health(MmxState *s) {
    uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
    s->c = (hp >= 0x18u);
}

void enemy_thunder_slimer_set_sub_state(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, get_a8(s));
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void enemy_thunder_slimer_set_child_state(MmxState *s) {
    uint16_t child = mmx_dp_r16(s, OBJ_SPRITE_SET);
    mmx_wram_w8(s, (uint32_t)child + 0x10u, get_a8(s));
    mmx_wram_w8(s, (uint32_t)child + 0x02u, 0x00u);
}

void enemy_thunder_slimer_anchor_bg2(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) != 0u) {
        return;
    }
    if (mmx_wram_r8(s, WRAM_BG2_CAMERA_STATE) != 0x0Cu) {
        return;
    }
    mmx_wram_w16(s, 0x1EAAu, mmx_wram_r16(s, WRAM_BG2_CAMERA_X));
    mmx_wram_w16(s, 0x1EACu, mmx_wram_r16(s, WRAM_BG2_CAMERA_Y));
    mmx_wram_w16(s, 0x1F2Eu, s->dp);
}

void enemy_thunder_slimer_spawn_child(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x32u);
        mmx_wram_w8(s, (uint32_t)slot + 0x11u, 0x30u);
        mmx_dp_w16(s, OBJ_SPRITE_SET, slot);
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
    }
}

void enemy_thunder_slimer_aim_x_speed(MmxState *s) {
    uint16_t neg = 0x0000u;
    uint16_t dx = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS));
    if ((dx & 0x8000u) != 0u) {
        neg = 0xFFFFu;
        dx = (uint16_t)(0u - dx);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, neg);
    uint16_t spd = (uint16_t)(((uint16_t)((dx << 8) | (dx >> 8))) >> 6);
    if (spd >= 0x0500u) {
        spd = 0x0500u;
    }
    if ((neg & 0x8000u) != 0u) {
        spd = (uint16_t)(0u - spd);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
}

void enemy_thunder_slimer_spawn_thunder_slimer_lightning(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x18u);
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0023u));
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    }
}

void enemy_thunder_slimer_spawn_effect_dust(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x10u);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, 0x10u);
        mmx_wram_w8(s, (uint32_t)slot + 0x11u, 0x30u);
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
}

void enemy_thunder_slimer_spawn_shots_19(MmxState *s) {
    for (int i = 3; i >= 0; i--) {
        enemy_shot_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        dp_inc8(s, 0x37u);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x19u);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, (uint8_t)i);
        uint16_t off = (uint16_t)((uint8_t)i << 2);
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + mmx_rom_r16(s, 0x06u, (uint16_t)(0xC537u + off))));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + mmx_rom_r16(s, 0x06u, (uint16_t)(0xC539u + off))));
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
    }
}

void enemy_thunder_slimer_check_spawn_shots_19(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x3Fu) != 0u) {
        return;
    }
    prng_next(s);
    bool do_spawn = ((s->a & 0x03u) == 0u);
    if (!do_spawn) {
        uint8_t cur = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
        mmx_wram_w8(s, WRAM_SCRATCH, cur);
        if ((uint8_t)(mmx_dp_r8(s, 0x36u) - cur) >= 0x03u) {
            do_spawn = true;
        }
    }
    if (do_spawn && mmx_dp_r8(s, 0x37u) == 0u) {
        enemy_thunder_slimer_spawn_shots_19(s);
    }
    mmx_dp_w8(s, 0x36u, (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu));
}

void enemy_thunder_slimer_hdma_emit_span(MmxState *s) {
    uint16_t a = s->a;
    uint16_t x = s->x;
    uint16_t base = (uint16_t)(0xD0C0u + mmx_wram_r16(s, WRAM_SCRATCH));
    if (a >= 0x007Fu) {
        if (a >= 0x00E0u) {
            a = 0x00E0u;
        }
        uint16_t rem = (uint16_t)(a - 0x007Fu);
        mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + x, 0x007Fu);
        mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + x + 1u, base);
        x = (uint16_t)(x + 3u);
        a = rem;
    }
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + x, a);
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + x + 1u, base);
    s->x = (uint16_t)(x + 3u);
}

void enemy_thunder_slimer_build_hdma_table(MmxState *s) {
    uint16_t frame = mmx_dp_r8(s, OBJ_FRAME);
    uint16_t val = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC4F7u + frame));
    mmx_wram_w16(s, WRAM_SCRATCH, val);
    uint16_t x = ((mmx_dp_r8(s, 0x33u) & 0x40u) != 0u) ? 0x00C2u : 0x0000u;
    uint16_t bg_y = mmx_wram_r16(s, WRAM_BG2_CAMERA_Y);
    mmx_wram_w16(s, 0x1D0C0u + x, bg_y);
    for (uint16_t i = 0u; i < val; i++) {
        mmx_wram_w16(s, 0x1D000u + x, bg_y);
        x = (uint16_t)(x + 2u);
    }
    mmx_dp_w16(s, OBJ_TILE_BASE, val);
    uint16_t cur = (uint16_t)(bg_y - val);
    for (uint16_t i = 0u; i < val; i++) {
        for (int j = 0; j < 7; j++) {
            mmx_wram_w16(s, 0x1D000u + x, cur);
            x = (uint16_t)(x + 2u);
        }
        cur = (uint16_t)(cur + 1u);
    }
    uint16_t mid = (uint16_t)((0x0006u - val) << 1);
    mmx_dp_w16(s, OBJ_TILE_BASE, mid);
    for (uint16_t i = 0u; i < mid; i++) {
        for (int j = 0; j < 8; j++) {
            mmx_wram_w16(s, 0x1D000u + x, bg_y);
            x = (uint16_t)(x + 2u);
        }
    }
    mmx_dp_w16(s, OBJ_TILE_BASE, val);
    cur = (uint16_t)(bg_y + 1u);
    for (uint16_t i = 0u; i < val; i++) {
        for (int j = 0; j < 7; j++) {
            mmx_wram_w16(s, 0x1D000u + x, cur);
            x = (uint16_t)(x + 2u);
        }
        cur = (uint16_t)(cur + 1u);
    }
    mmx_dp_w16(s, OBJ_TILE_BASE, 0xFFFFu);
    for (uint16_t i = 0u; i < val; i++) {
        mmx_wram_w16(s, 0x1D000u + x, bg_y);
        x = (uint16_t)(x + 2u);
    }
}

static void enemy_thunder_slimer_build_hdma_indirect(MmxState *s) {
    uint16_t off = ((mmx_dp_r8(s, 0x33u) & 0x40u) != 0u) ? 0x00C2u : 0x0000u;
    mmx_wram_w16(s, WRAM_SCRATCH, off);
    s->x = 0x0000u;
    uint16_t top = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0030u - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    if ((top & 0x8000u) != 0u) {
        top = 0x0000u;
    }
    s->a = top;
    enemy_thunder_slimer_hdma_emit_span(s);
    uint16_t x = s->x;
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + x, 0x00E0u);
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + x + 1u, (uint16_t)(0xD000u + off));
    s->x = (uint16_t)(x + 3u);
    uint16_t bot_y = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0030u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, bot_y);
    uint16_t rem = (uint16_t)((uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x00E0u) - bot_y);
    if ((rem & 0x8000u) == 0u) {
        s->a = rem;
        enemy_thunder_slimer_hdma_emit_span(s);
    }
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + s->x, 0x0000u);
}

void enemy_thunder_slimer_hdma_idle(MmxState *s) {
    (void)s;
}

void enemy_thunder_slimer_hdma_step(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_ANIM, 0x02u);
        uint8_t f = (uint8_t)(mmx_dp_r8(s, OBJ_FRAME) + 1u);
        mmx_dp_w8(s, OBJ_FRAME, f);
        if ((mmx_rom_r8(s, 0x06u, (uint16_t)(0xC4F7u + f)) & 0x80u) != 0u) {
            mmx_dp_w8(s, 0x10u, 0x00u);
            mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x00u);
            return;
        }
    }
    enemy_thunder_slimer_build_hdma_table(s);
    enemy_thunder_slimer_build_hdma_indirect(s);
}

void enemy_thunder_slimer_hdma_start(MmxState *s) {
    mmx_dp_w8(s, 0x10u, 0x04u);
    mmx_dp_w8(s, OBJ_FRAME, 0xFFu);
    wram_inc8(s, WRAM_HDMA_CHANNEL_TABLE);
    mmx_dp_w8(s, OBJ_ANIM, 0x01u);
    enemy_sound(s, 0x45u);
    enemy_thunder_slimer_hdma_step(s);
}

void enemy_thunder_slimer_hdma_update(MmxState *s) {
    switch (mmx_dp_r8(s, 0x10u)) {
    case 0x00u: enemy_thunder_slimer_hdma_idle(s); break;
    case 0x02u: enemy_thunder_slimer_hdma_start(s); break;
    case 0x04u: enemy_thunder_slimer_hdma_step(s); break;
    default: break;
    }
}

void enemy_thunder_slimer_init_wave_hdma(MmxState *s) {
    mmx_dp_w16(s, OBJ_PREV_X, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, OBJ_ANIM) << 1);
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, 0x06u, (uint16_t)(0xC547u + idx)));
    mmx_dp_w16(s, OBJ_X_SUB, 0x0000u);
    uint16_t bg_x = mmx_wram_r16(s, WRAM_BG2_CAMERA_X);
    mmx_dp_w16(s, OBJ_X_POS, bg_x);
    mmx_wram_w16(s, 0x1D2EEu, bg_x);
    for (int x = 0x012A; x >= 0; x -= 2) {
        mmx_wram_w16(s, 0x1D1C2u + (uint32_t)x, mmx_dp_r16(s, OBJ_X_POS));
        uint16_t xs = mmx_dp_r16(s, OBJ_X_SPEED);
        uint16_t ext = ((xs & 0x8000u) != 0u) ? 0xFFFFu : 0x0000u;
        mmx_wram_w16(s, WRAM_SCRATCH, ext);
        uint32_t sum = (uint32_t)xs + (uint32_t)mmx_dp_r16(s, OBJ_X_SUB);
        mmx_dp_w16(s, OBJ_X_SUB, (uint16_t)(sum & 0xFFFFu));
        uint8_t carry = (uint8_t)((sum >> 16) & 1u);
        mmx_dp_w8(s, OBJ_X_POS + 1u, (uint8_t)(mmx_dp_r8(s, OBJ_X_POS + 1u) + (uint8_t)(ext & 0xFFu) + carry));
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(xs + mmx_dp_r16(s, OBJ_Y_SPEED)));
    }
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, OBJ_PREV_X));
    for (uint16_t i = 0u; i < 7u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 7u + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC4DCu + i)));
    }
    for (uint16_t i = 0u; i < 20u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC4E3u + i)));
    }
    for (int x = 0x0092; x >= 0; x -= 2) {
        mmx_wram_w16(s, 0x1D2F0u + (uint32_t)x, bg_x);
    }
    uint16_t bg_y = mmx_wram_r16(s, WRAM_BG2_CAMERA_Y);
    mmx_wram_w16(s, 0x1D1C0u, bg_y);
    uint16_t a = bg_y;
    for (uint16_t x = 0x01BEu; x != 0x00ECu; x = (uint16_t)(x - 2u)) {
        mmx_wram_w16(s, 0x1D000u + x, a);
    }
    uint16_t cnt = 0x0000u;
    for (uint16_t x = 0x00ECu; x != 0x0014u; x = (uint16_t)(x - 2u)) {
        a = (uint16_t)(a + 1u);
        mmx_wram_w16(s, 0x1D000u + x, a);
        cnt = (uint16_t)(cnt + 1u);
        if (cnt == 0x0008u) {
            cnt = 0x0000u;
            a = (uint16_t)(a - 1u);
        }
    }
    mmx_wram_w16(s, WRAM_SCRATCH, cnt);
    for (int x = 0x0014; x >= 0; x -= 2) {
        mmx_wram_w16(s, 0x1D000u + (uint32_t)x, a);
    }
}

void enemy_thunder_slimer_decay_wave_hdma(MmxState *s) {
    uint16_t tgt = mmx_wram_r16(s, 0x1D202u);
    mmx_wram_w16(s, WRAM_SCRATCH, tgt);
    for (int x = 0x01C0; x >= 0; x -= 2) {
        uint16_t v = mmx_wram_r16(s, 0x1D1C2u + (uint32_t)x);
        if (v != tgt) {
            if (((uint16_t)(v - tgt) & 0x8000u) != 0u) {
                v = (uint16_t)(v + 1u);
            } else {
                v = (uint16_t)(v - 1u);
            }
        }
        mmx_wram_w16(s, 0x1D1C2u + (uint32_t)x, v);
    }
}

void enemy_thunder_slimer_sync_x_to_wave(MmxState *s) {
    uint16_t x = (uint16_t)((mmx_dp_r16(s, OBJ_Y_POS) - 0x0300u) << 1);
    uint16_t nx = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_SPRITE_LIST) + 0x0C00u) - mmx_wram_r16(s, 0x1D1C2u + x));
    mmx_dp_w16(s, OBJ_X_POS, nx);
}

void enemy_thunder_slimer_spawn_debris(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x003Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x07u);
    object_spawn_effect_random(s);
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x2Bu);
    mmx_wram_w8(s, (uint32_t)slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x32u));
    mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, 0x23u);
    mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, 0x03B8u);
    prng_next(s);
    uint16_t y = (uint16_t)(s->a & 0x000Cu);
    mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xC537u + y)) + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xC539u + y)) + mmx_dp_r16(s, OBJ_Y_POS)));
    mmx_wram_w16(s, (uint32_t)slot + 0x1Eu, 0x0040u);
    uint16_t y2 = (uint16_t)(y >> 1);
    prng_next(s);
    uint16_t rnd = (uint16_t)(s->a & 0x00FFu);
    uint16_t base = mmx_rom_r16(s, 0x06u, (uint16_t)(0xC311u + y2));
    if ((base & 0x8000u) != 0u) {
        rnd = (uint16_t)(0u - rnd);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, rnd);
    mmx_wram_w16(s, (uint32_t)slot + 0x1Au, (uint16_t)(rnd + base));
    mmx_wram_w16(s, (uint32_t)slot + 0x1Cu, 0x02F5u);
}

void enemy_thunder_slimer_build_defeat_stretch_hdma(MmxState *s) {
    uint16_t step = mmx_dp_r16(s, OBJ_TILE_BASE);
    uint16_t cnt = step;
    uint16_t mid = (uint16_t)((mmx_dp_r16(s, OBJ_Y_POS) - 0x0300u) << 1);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mid);
    uint16_t bg_y = mmx_wram_r16(s, WRAM_BG2_CAMERA_Y);
    mmx_wram_w16(s, 0x1D1C0u, bg_y);
    uint16_t a = bg_y;
    for (int x = (int)mid; x >= 0; x -= 2) {
        a = (uint16_t)(a + 1u);
        mmx_wram_w16(s, 0x1D000u + (uint32_t)x, a);
        cnt = (uint16_t)(cnt - 1u);
        if (cnt == 0u) {
            cnt = step;
            a = (uint16_t)(a + 1u);
        }
    }
    cnt = step;
    a = bg_y;
    for (uint16_t x = (uint16_t)(mid + 2u); x != 0x01C0u; x = (uint16_t)(x + 2u)) {
        a = (uint16_t)(a - 1u);
        mmx_wram_w16(s, 0x1D000u + x, a);
        cnt = (uint16_t)(cnt - 1u);
        if (cnt == 0u) {
            cnt = step;
            a = (uint16_t)(a - 1u);
        }
    }
    mmx_wram_w16(s, WRAM_SCRATCH, cnt);
}

void enemy_thunder_slimer_build_defeat_collapse_hdma(MmxState *s) {
    for (uint16_t x = mmx_dp_r16(s, OBJ_TILE_BASE); x < 0x01C0u; x = (uint16_t)(x + 0x0010u)) {
        mmx_wram_w16(s, 0x1D000u + x, (uint16_t)(0u - (uint16_t)(x >> 1)));
    }
}

void enemy_thunder_slimer_intro_patch_start(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    mmx_dp_w8(s, OBJ_FRAME, 0x08u);
    mmx_dp_w8(s, OBJ_ANIM, 0x04u);
    set_a8(s, 0x04u);
    tile_patch_apply(s);
}

void enemy_thunder_slimer_intro_patch_step(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_FRAME) - 1u);
    mmx_dp_w8(s, OBJ_FRAME, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_FRAME, 0x08u);
    uint8_t a = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) + 1u);
    mmx_dp_w8(s, OBJ_ANIM, a);
    if (a < 0x07u) {
        s->a = (s->a & 0xFF00u) | a;
        tile_patch_apply(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    set_a8(s, 0x20u);
    apu_queue_sound_long(s);
}

void enemy_thunder_slimer_intro_setup(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x30u);
    mmx_dp_w8(s, 0x36u, 0x30u);
    if ((mmx_wram_r8(s, WRAM_COPY_CHECK_STATE_COUNT) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) << 1));
    }
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x0Au);
    mmx_dp_w8(s, 0x26u, 0x05u);
    mmx_dp_w8(s, OBJ_ATTR, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x38u, 0x00u);
    mmx_dp_w8(s, 0x33u, 0x00u);
    mmx_dp_w8(s, 0x10u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x10u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x02u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x42u);
    mmx_wram_w16(s, 0x1D384u, mmx_wram_r16(s, 0x1E56u));
    mmx_wram_w16(s, 0x1D386u, mmx_wram_r16(s, 0x1E58u));
    mmx_wram_w16(s, 0x1D388u, mmx_wram_r16(s, 0x1E5Au));
    mmx_wram_w16(s, 0x1D38Au, mmx_wram_r16(s, 0x1E5Cu));
    mmx_dp_w16(s, OBJ_X_POS, 0x0C80u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0340u);
    mmx_dp_w16(s, OBJ_SPRITE_LIST, 0x0048u);
    mmx_dp_w16(s, OBJ_ANIM_STEP, 0x0458u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC4CBu);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0020u);
    for (uint16_t i = 0u; i < 7u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC4D5u + i)));
    }
    enemy_thunder_slimer_spawn_child(s);
    s->a = s->a & 0xFF00u;
    enemy_thunder_slimer_set_child_state(s);
    enemy_thunder_slimer_state_active(s);
}

void enemy_thunder_slimer_state_intro(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_thunder_slimer_intro_patch_start(s); break;
    case 0x02u: enemy_thunder_slimer_intro_patch_step(s); break;
    case 0x04u: enemy_thunder_slimer_intro_setup(s); break;
    default: break;
    }
}

void enemy_thunder_slimer_sub_wave_drop(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_ANIM, 0x00u);
        prng_next(s);
        if ((s->a & 0x03u) != 0u) {
            uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
            uint8_t idx = 1u;
            if (ox >= 0x0C40u) {
                idx++;
                if (ox >= 0x0C80u) {
                    idx++;
                    if (ox >= 0x0CC0u) {
                        idx++;
                    }
                }
            }
            mmx_dp_w8(s, OBJ_ANIM, idx);
        }
        enemy_thunder_slimer_init_wave_hdma(s);
        wram_inc8(s, WRAM_HDMA_CHANNEL_TABLE);
        wram_inc8(s, WRAM_HDMA_CHANNEL_TABLE + 7u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0800u);
        mmx_dp_w8(s, OBJ_TILE_BASE, 0x5Bu);
        enemy_sound(s, 0x46u);
    }
    if (mmx_dp_r8(s, OBJ_TILE_BASE) < 0x40u) {
        enemy_thunder_slimer_decay_wave_hdma(s);
    }
    if (mmx_dp_r8(s, OBJ_TILE_BASE) < 0x4Bu) {
        object_apply_speed_y(s);
        enemy_thunder_slimer_sync_x_to_wave(s);
    }
    uint8_t tb = (uint8_t)(mmx_dp_r8(s, OBJ_TILE_BASE) - 1u);
    mmx_dp_w8(s, OBJ_TILE_BASE, tb);
    if (tb == 0u) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x00u);
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 7u, 0x00u);
        uint8_t next = 0x06u;
        enemy_thunder_slimer_random_16(s);
        uint8_t r = get_a8(s);
        if (r >= 0x08u) {
            if (r < 0x0Au) {
                next = 0x08u;
            } else {
                enemy_thunder_slimer_aim_x_speed(s);
                next = 0x02u;
            }
        }
        s->a = (s->a & 0xFF00u) | next;
        enemy_thunder_slimer_set_sub_state(s);
        return;
    }
    for (uint32_t i = 0u; i < 0x01BCu; i++) {
        mmx_wram_w8(s, 0x1D1BEu - i, mmx_wram_r8(s, 0x1D1BCu - i));
    }
}

void enemy_thunder_slimer_rise_move(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_PREV_Y, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0020u);
        mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) & (uint8_t)~0x80u));
        mmx_dp_w8(s, 0x35u, 0x72u);
        return;
    }
    object_apply_accel_up_left(s);
}

void enemy_thunder_slimer_rise_start(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x10u, 0x02u);
    dp_set_bits(s, 0x33u, 0x80u);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
    } else {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE85u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    }
    mmx_dp_w8(s, 0x35u, 0x18u);
    set_a8(s, 0x04u);
    enemy_thunder_slimer_set_child_state(s);
    enemy_thunder_slimer_rise_move(s);
}

void enemy_thunder_slimer_rise_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t != 0u) {
        return;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        enemy_thunder_slimer_random_16(s);
        uint8_t next = ((s->a & 0xFFu) < 0x04u) ? 0x04u : 0x0Au;
        s->a = (s->a & 0xFF00u) | next;
        enemy_thunder_slimer_set_sub_state(s);
        return;
    }
    enemy_thunder_slimer_random_16(s);
    uint8_t next = 0x06u;
    if ((s->a & 0xFFu) >= 0x0Cu) {
        enemy_thunder_slimer_aim_x_speed(s);
        next = 0x02u;
    }
    s->a = (s->a & 0xFF00u) | next;
    enemy_thunder_slimer_set_sub_state(s);
}

void enemy_thunder_slimer_sub_rise_pause(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_thunder_slimer_rise_start(s); break;
    case 0x02u: enemy_thunder_slimer_rise_move(s); break;
    case 0x04u: enemy_thunder_slimer_rise_wait(s); break;
    default: break;
    }
}

static void enemy_thunder_slimer_hover_exit(MmxState *s) {
    enemy_thunder_slimer_random_16(s);
    uint8_t next = 0x08u;
    if ((s->a & 0xFFu) < 0x0Au) {
        enemy_thunder_slimer_aim_x_speed(s);
        next = 0x02u;
    }
    s->a = (s->a & 0xFF00u) | next;
    enemy_thunder_slimer_set_sub_state(s);
}

static void enemy_thunder_slimer_hover_resume_track(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x0Au);
    mmx_dp_w8(s, OBJ_FRAME, 0x08u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x42u);
}

void enemy_thunder_slimer_hover_center(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_X_POS) == 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, OBJ_ANIM, 0x20u);
        set_a8(s, 0x01u);
        enemy_thunder_slimer_set_child_state(s);
        return;
    }
    object_apply_speed_x(s);
}

void enemy_thunder_slimer_hover_start(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t vx = (0x0C80u >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0100u : 0xFF00u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    enemy_thunder_slimer_hover_center(s);
}

void enemy_thunder_slimer_hover_pause(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t == 0u) {
        set_a8(s, 0x10u);
        s->x = 0x01u;
        s->y = 0x04u;
        camera_shake_y_start_at(s);
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, OBJ_ANIM, 0x3Cu);
    }
}

void enemy_thunder_slimer_hover_charge(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, OBJ_ANIM, 0x1Eu);
        set_a8(s, 0x03u);
        enemy_thunder_slimer_set_child_state(s);
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x42u);
        uint16_t vx = (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0100u : 0xFF00u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        enemy_thunder_slimer_random_16(s);
        mmx_dp_w8(s, OBJ_TILE_BASE, ((s->a & 0xFFu) < 0x09u) ? 0x03u : 0x02u);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 9u) & 0x40u) == 0u) {
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, (uint8_t)(mmx_wram_r8(s, WRAM_CGADSUB_SHADOW) ^ 0x40u));
        if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x07u) == 0u) {
            enemy_thunder_slimer_spawn_effect_dust(s);
        }
    }
}

void enemy_thunder_slimer_hover_ready(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        s->a = s->a & 0xFF00u;
        enemy_thunder_slimer_set_child_state(s);
    }
}

void enemy_thunder_slimer_hover_track_player(MmxState *s) {
    object_apply_speed_x(s);
    uint16_t dir = (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0100u : 0xFF00u;
    if (dir != mmx_dp_r16(s, OBJ_X_SPEED)) {
        enemy_thunder_slimer_hover_exit(s);
        return;
    }
    uint16_t rel = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0x000Cu);
    if (rel < 0x0018u) {
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        mmx_dp_w8(s, OBJ_ANIM, 0x1Eu);
    }
    enemy_thunder_slimer_test_half_health(s);
    uint8_t mask = s->c ? 0x1Fu : 0x07u;
    if ((mmx_wram_r8(s, 0x0C2Bu) & 0x80u) != 0u) {
        mask = 0x03u;
    }
    mmx_wram_w8(s, WRAM_SCRATCH, mask);
    if ((mmx_dp_r8(s, OBJ_X_POS) & mask) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Eu);
        mmx_dp_w8(s, OBJ_ANIM, 0x1Eu);
    }
}

void enemy_thunder_slimer_hover_fire_repeat(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t == 0u) {
        uint8_t rem = (uint8_t)(mmx_dp_r8(s, OBJ_TILE_BASE) - 1u);
        mmx_dp_w8(s, OBJ_TILE_BASE, rem);
        if (rem != 0u) {
            enemy_thunder_slimer_hover_resume_track(s);
            return;
        }
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x42u);
        enemy_thunder_slimer_hover_exit(s);
        return;
    }
    if (t == 0x0Fu) {
        enemy_thunder_slimer_spawn_thunder_slimer_lightning(s);
    }
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, (uint8_t)(mmx_wram_r8(s, WRAM_CGADSUB_SHADOW) ^ 0x40u));
}

void enemy_thunder_slimer_hover_fire_once(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t == 0u) {
        enemy_thunder_slimer_hover_resume_track(s);
        return;
    }
    if (t == 0x0Fu) {
        enemy_thunder_slimer_spawn_thunder_slimer_lightning(s);
    }
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, (uint8_t)(mmx_wram_r8(s, WRAM_CGADSUB_SHADOW) ^ 0x40u));
}

void enemy_thunder_slimer_sub_hover_attack(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_thunder_slimer_hover_start(s); break;
    case 0x02u: enemy_thunder_slimer_hover_center(s); break;
    case 0x04u: enemy_thunder_slimer_hover_pause(s); break;
    case 0x06u: enemy_thunder_slimer_hover_charge(s); break;
    case 0x08u: enemy_thunder_slimer_hover_ready(s); break;
    case 0x0Au: enemy_thunder_slimer_hover_track_player(s); break;
    case 0x0Cu: enemy_thunder_slimer_hover_fire_repeat(s); break;
    case 0x0Eu: enemy_thunder_slimer_hover_fire_once(s); break;
    default: break;
    }
}

void enemy_thunder_slimer_wait_player_x(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= 0x0C20u) {
        mmx_wram_w16(s, 0x1E5Eu, 0x0C00u);
        mmx_wram_w16(s, 0x1E60u, 0x0C00u);
        mmx_wram_w16(s, 0x1E68u, 0x0300u);
        mmx_wram_w16(s, 0x1E6Eu, 0x0300u);
        mmx_dp_w8(s, 0x03u, 0x02u);
        player_set_sub_state_1e(s);
    }
}

void enemy_thunder_slimer_wait_camera_lock(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) == mmx_wram_r16(s, 0x1E56u)) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, OBJ_ANIM, 0x00u);
        mmx_dp_w8(s, OBJ_FRAME, 0x08u);
        s->a = s->a & 0xFF00u;
        tile_patch_apply(s);
    }
}

void enemy_thunder_slimer_wait_close_door(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_FRAME) - 1u);
    mmx_dp_w8(s, OBJ_FRAME, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_FRAME, 0x08u);
    uint8_t a = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) + 1u);
    mmx_dp_w8(s, OBJ_ANIM, a);
    if (a < 0x03u) {
        s->a = (s->a & 0xFF00u) | a;
        tile_patch_apply(s);
        return;
    }
    mmx_dp_w8(s, 0x30u, 0x00u);
    set_a8(s, 0x20u);
    apu_queue_sound_long(s);
    player_clear_sub_state(s);
    set_a8(s, 0x06u);
    enemy_thunder_slimer_set_sub_state(s);
}

void enemy_thunder_slimer_sub_wait_player(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_thunder_slimer_wait_player_x(s); break;
    case 0x02u: enemy_thunder_slimer_wait_camera_lock(s); break;
    case 0x04u: enemy_thunder_slimer_wait_close_door(s); break;
    default: break;
    }
}

void enemy_thunder_slimer_sub_fall(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x10u, 0x02u);
        enemy_thunder_slimer_random_16(s);
        uint8_t next = ((s->a & 0xFFu) < 0x0Au) ? 0x08u : 0x04u;
        s->a = (s->a & 0xFF00u) | next;
        enemy_thunder_slimer_set_sub_state(s);
        return;
    }
    object_apply_accel_down_left(s);
}

void enemy_thunder_slimer_sub_jump(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        uint16_t dx = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS));
        if ((dx & 0x8000u) != 0u) {
            dx = (uint16_t)(0u - dx);
        }
        uint16_t thresh = (dx < 0x0080u) ? 0x0006u : 0x000Au;
        mmx_wram_w16(s, WRAM_SCRATCH, thresh);
        uint16_t vy = ((mmx_dp_r8(s, 0x27u) & 0x7Fu) < 0x18u) ? 0x0600u : 0x0421u;
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        uint16_t vx = (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0100u : 0xFF00u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        enemy_thunder_slimer_random_16(s);
        if ((s->a & 0xFFu) < (uint8_t)(thresh & 0xFFu)) {
            enemy_thunder_slimer_test_half_health(s);
            mmx_dp_w16(s, OBJ_Y_SPEED, s->c ? 0x0507u : 0x0800u);
            enemy_thunder_slimer_aim_x_speed(s);
        }
        s->a = s->a & 0xFF00u;
        enemy_thunder_slimer_set_child_state(s);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x08u) != 0u || (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        set_a8(s, 0x02u);
        enemy_thunder_slimer_set_sub_state(s);
        return;
    }
    object_apply_accel_down_left(s);
}

void enemy_thunder_slimer_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_thunder_slimer_sub_wait_player(s); break;
    case 0x02u: enemy_thunder_slimer_sub_fall(s); break;
    case 0x04u: enemy_thunder_slimer_sub_jump(s); break;
    case 0x06u: enemy_thunder_slimer_sub_hover_attack(s); break;
    case 0x08u: enemy_thunder_slimer_sub_rise_pause(s); break;
    case 0x0Au: enemy_thunder_slimer_sub_wave_drop(s); break;
    default: break;
    }
    enemy_thunder_slimer_check_spawn_shots_19(s);
    enemy_thunder_slimer_anchor_bg2(s);
    enemy_thunder_slimer_hdma_update(s);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) ^ 0x40u));
    enemy_test_player_shots(s);
    if (!s->z) {
        if (s->n) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            return;
        }
        mmx_dp_w8(s, 0x38u, 0x08u);
        mmx_dp_w8(s, 0x28u, 0x05u);
    }
    uint8_t inv = mmx_dp_r8(s, 0x38u);
    if (inv != 0u) {
        inv = (uint8_t)(inv - 1u);
        mmx_dp_w8(s, 0x38u, inv);
        if (inv == 0u) {
            mmx_dp_w8(s, 0x28u, 0x03u);
        }
    }
    if ((mmx_dp_r8(s, 0x33u) & 0x80u) == 0u) {
        object_collide_terrain(s);
    }
    enemy_contact_damage(s);
}

void enemy_thunder_slimer_defeat_finish(MmxState *s) {
    mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x00u);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x00u);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 7u, 0x00u);
    mmx_wram_w8(s, 0x1E9Au, 0x00u);
    wram_inc8(s, 0x1E88u);
    set_a8(s, 0x03u);
    tile_patch_apply(s);
    enemy_drop(s, 0x05u);
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0CF8u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0508u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0x0390u);
    effect_explosion_spawn_at(s);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0x03A0u);
    effect_explosion_spawn_at(s);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0x03B0u);
    effect_explosion_spawn_at(s);
    mmx_wram_w16(s, 0x1E5Eu, mmx_wram_r16(s, 0x1D384u));
    mmx_wram_w16(s, 0x1E60u, mmx_wram_r16(s, 0x1D386u));
    mmx_wram_w16(s, 0x1E68u, mmx_wram_r16(s, 0x1D388u));
    mmx_wram_w16(s, 0x1E6Eu, mmx_wram_r16(s, 0x1D38Au));
    object_delete_keep_record(s);
}

void enemy_thunder_slimer_defeat_linger(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_TILE_BASE) - 1u);
    mmx_dp_w8(s, OBJ_TILE_BASE, t);
    if (t == 0u) {
        enemy_thunder_slimer_defeat_finish(s);
        return;
    }
    enemy_thunder_slimer_spawn_debris(s);
}

void enemy_thunder_slimer_defeat_collapse(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_TILE_BASE) - 2u);
    mmx_dp_w8(s, OBJ_TILE_BASE, t);
    if ((t & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_TILE_BASE, 0xF0u);
        enemy_thunder_slimer_defeat_linger(s);
        return;
    }
    enemy_thunder_slimer_build_defeat_collapse_hdma(s);
    enemy_thunder_slimer_spawn_debris(s);
}

void enemy_thunder_slimer_defeat_stretch(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_TILE_BASE) + 1u);
        mmx_dp_w8(s, OBJ_TILE_BASE, t);
        if (t == 0x10u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
            mmx_dp_w8(s, OBJ_TILE_BASE, 0x10u);
            mmx_dp_w8(s, 0x19u, 0x00u);
            enemy_thunder_slimer_defeat_collapse(s);
            return;
        }
        enemy_thunder_slimer_build_defeat_stretch_hdma(s);
    }
    enemy_thunder_slimer_spawn_debris(s);
}

void enemy_thunder_slimer_defeat_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_TILE_BASE) - 1u);
    mmx_dp_w8(s, OBJ_TILE_BASE, t);
    if (t != 0u) {
        enemy_thunder_slimer_spawn_debris(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    wram_inc8(s, WRAM_HDMA_CHANNEL_TABLE);
    for (uint16_t i = 0u; i < 10u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC4E3u + i)));
    }
    mmx_dp_w16(s, OBJ_TILE_BASE, 0x0001u);
    enemy_thunder_slimer_defeat_stretch(s);
}

void enemy_thunder_slimer_defeat_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0xFFu);
    dp_inc8(s, 0x30u);
    enemy_sound(s, 0x21u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x01u);
    enemy_thunder_slimer_defeat_wait(s);
}

void enemy_thunder_slimer_state_defeat(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_thunder_slimer_defeat_init(s); break;
    case 0x02u: enemy_thunder_slimer_defeat_wait(s); break;
    case 0x04u: enemy_thunder_slimer_defeat_stretch(s); break;
    case 0x06u: enemy_thunder_slimer_defeat_collapse(s); break;
    case 0x08u: enemy_thunder_slimer_defeat_linger(s); break;
    case 0x0Au: enemy_thunder_slimer_defeat_finish(s); break;
    default: break;
    }
}

void enemy_thunder_slimer(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_thunder_slimer_state_intro(s); break;
    case 0x02u: enemy_thunder_slimer_state_active(s); break;
    case 0x04u: enemy_thunder_slimer_state_defeat(s); break;
    default: break;
    }
}
