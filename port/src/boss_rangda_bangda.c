#include "mmx_boss.h"

void table_7fd000_spread_from_middle(MmxState *s) {
    for (uint32_t i = 0u; i < 0x70u; i++) {
        mmx_wram_w8(s, 0x1D000u + i, mmx_wram_r8(s, 0x1D001u + i));
    }
    for (uint32_t i = 0u; i < 0x6Fu; i++) {
        mmx_wram_w8(s, 0x1D0DFu - i, mmx_wram_r8(s, 0x1D0DEu - i));
    }
    mmx_wram_w8(s, 0x1D070u, (uint8_t)(mmx_dp_r8(s, 0x3Du) | 0xE0u));
}

void table_7fd000_spread_8_from_middle(MmxState *s) {
    for (uint32_t i = 0u; i < 0x6Du; i++) {
        mmx_wram_w8(s, 0x1D000u + i, mmx_wram_r8(s, 0x1D008u + i));
    }
    for (uint32_t i = 0u; i < 0x6Du; i++) {
        mmx_wram_w8(s, 0x1D0DFu - i, mmx_wram_r8(s, 0x1D0D5u - i));
    }
    uint8_t v = (uint8_t)(mmx_dp_r8(s, 0x3Du) | 0xE0u);
    for (uint32_t i = 0u; i < 8u; i++) {
        mmx_wram_w8(s, 0x1D06Cu + i, v);
    }
}

void table_7fd000_clear(MmxState *s) {
    for (uint32_t i = 0u; i < 0xE0u; i += 2u) {
        mmx_wram_w16(s, 0x1D000u + i, 0x0000u);
    }
}

static void rangda_bangda_spawn_walls(MmxState *s, uint8_t sub_state) {
    mmx_wram_w8(s, WRAM_SCRATCH, sub_state);
    for (int i = 1; i >= 0; i--) {
        enemy_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x60u);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, (uint8_t)i);
        mmx_wram_w8(s, (uint32_t)slot + 0x02u, mmx_wram_r8(s, WRAM_SCRATCH));
        mmx_wram_w8(s, (uint32_t)slot + 0x34u, mmx_dp_r8(s, 0x3Au));
    }
}

void rangda_bangda_spawn_part_a(MmxState *s) {
    for (int i = 1; i >= 0; i--) {
        enemy_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x5Eu);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, (uint8_t)i);
        if (i != 0) {
            mmx_dp_w16(s, 0x35u, slot);
        } else {
            mmx_dp_w16(s, 0x33u, slot);
        }
        uint16_t off = (uint16_t)((uint8_t)i << 2);
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xD4ECu + off)));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xD4EEu + off)));
    }
}

void rangda_bangda_spawn_part_b(MmxState *s) {
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x5Fu);
        mmx_dp_w16(s, 0x37u, slot);
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, 0x1480u);
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, 0x0088u);
    }
}

void rangda_bangda_update_part_coords(MmxState *s) {
    uint16_t p0 = mmx_dp_r16(s, 0x33u);
    uint16_t p1 = mmx_dp_r16(s, 0x35u);
    uint16_t p2 = mmx_dp_r16(s, 0x37u);
    uint8_t h0 = (uint8_t)(mmx_wram_r8(s, (uint32_t)p0 + 0x27u) & 0x7Fu);
    mmx_wram_w8(s, WRAM_SCRATCH, h0);
    uint8_t h1 = (uint8_t)(mmx_wram_r8(s, (uint32_t)p1 + 0x27u) & 0x7Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 1u, h1);
    uint8_t h2 = (uint8_t)(mmx_wram_r8(s, (uint32_t)p2 + 0x27u) & 0x7Fu);
    uint8_t total = (uint8_t)((uint8_t)(h2 + h0 + h1) | 0x80u);
    mmx_dp_w8(s, 0x27u, total);
}

void rangda_bangda_intro_setup(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x00u);
    mmx_dp_w8(s, 0x3Eu, 0x00u);
    s->y = 0x0112u;
    palette_load_set(s);
    mmx_wram_w8(s, 0x1F08u, 0x08u);
    player_set_sub_state_1e(s);
    boss_play_song(s, 0x23u);
}

void rangda_bangda_intro_wait_player(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= 0x1400u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_wram_w16(s, 0x1E5Eu, 0x1400u);
        mmx_wram_w16(s, 0x1E60u, 0x1400u);
        mmx_wram_w16(s, 0x1E6Eu, 0x0000u);
    }
}

void rangda_bangda_intro_spawn_parts(MmxState *s) {
    if (mmx_wram_r16(s, 0x1E56u) == 0x1400u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x3Bu, 0x08u);
        rangda_bangda_spawn_part_a(s);
        rangda_bangda_spawn_part_b(s);
    }
}

void rangda_bangda_intro_palette_step(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 1u);
    mmx_dp_w8(s, 0x3Bu, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x3Bu, 0x08u);
    uint8_t e = mmx_dp_r8(s, 0x3Eu);
    s->y = (uint8_t)(e + 0xB8u);
    palette_load_set(s);
    e = (uint8_t)(e + 2u);
    mmx_dp_w8(s, 0x3Eu, e);
    if (e >= 0x08u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
    }
}

void rangda_bangda_intro_wait_start(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(s, 0x3Bu, 0x02u);
    mmx_wram_w16(s, 0x1F0Eu, s->dp);
}

void rangda_bangda_intro_finish(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 1u);
    mmx_dp_w8(s, 0x3Bu, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x3Bu, 0x02u);
    uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
    if (hp != 0x20u) {
        mmx_dp_w8(s, 0x27u, (uint8_t)((hp + 1u) | 0x80u));
        boss_sound(s, 0x0Cu);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    player_clear_sub_state(s);
    boss_play_song(s, 0x24u);
}

void rangda_bangda_state_intro_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: rangda_bangda_intro_setup(s); break;
    case 0x02u: rangda_bangda_intro_wait_player(s); break;
    case 0x04u: rangda_bangda_intro_spawn_parts(s); break;
    case 0x06u: rangda_bangda_intro_palette_step(s); break;
    case 0x08u: rangda_bangda_intro_wait_start(s); break;
    case 0x0Au: rangda_bangda_intro_finish(s); break;
    default: break;
    }
}

void rangda_bangda_sub_freeze_start(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x3Bu, 0x28u);
        player_freeze(s);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x01u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x01u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 1u);
    mmx_dp_w8(s, 0x3Bu, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x00u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x00u);
        mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x00u);
        player_set_sub_state_1e(s);
    }
}

void rangda_bangda_attack_pick(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    prng_next(s);
    uint8_t idx = (uint8_t)(s->a & 0x0Fu);
    mmx_dp_w8(s, 0x39u, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD4F4u + idx)));
}

void rangda_bangda_attack_spawn_wave(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x04u);
    if (((mmx_wram_r8(s, 0x1F3Fu) | mmx_wram_r8(s, 0x1F40u)) & 0x80u) == 0u) {
        prng_next(s);
        uint16_t y = (uint16_t)(s->a & 0x1Eu);
        prng_next(s);
        uint16_t slot;
        uint8_t st;
        if ((s->a & 0x01u) == 0u) {
            slot = mmx_dp_r16(s, 0x33u);
            st = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD504u + y));
        } else {
            slot = mmx_dp_r16(s, 0x35u);
            st = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD505u + y));
        }
        mmx_wram_w8(s, (uint32_t)slot + 0x02u, st);
        mmx_wram_w8(s, (uint32_t)slot + 0x03u, 0x00u);
        prng_next(s);
        uint8_t cnt = (uint8_t)((s->a & 0x03u) + 2u);
        mmx_dp_w8(s, 0x3Au, cnt);
        mmx_wram_w8(s, (uint32_t)slot + 0x3Au, cnt);
        return;
    }
    prng_next(s);
    uint16_t y = (uint16_t)(s->a & 0x01u);
    uint8_t st = mmx_rom_r8(s, 0x06u, (uint16_t)(0xD524u + y));
    uint16_t slot0 = mmx_dp_r16(s, 0x33u);
    mmx_wram_w8(s, (uint32_t)slot0 + 0x02u, st);
    mmx_wram_w8(s, (uint32_t)slot0 + 0x03u, 0x00u);
    prng_next(s);
    uint8_t cnt = (uint8_t)((s->a & 0x03u) + 2u);
    mmx_dp_w8(s, 0x3Au, cnt);
    mmx_wram_w8(s, (uint32_t)slot0 + 0x3Au, cnt);
    uint16_t slot1 = mmx_dp_r16(s, 0x35u);
    mmx_wram_w8(s, (uint32_t)slot1 + 0x02u, st);
    mmx_wram_w8(s, (uint32_t)slot1 + 0x03u, 0x00u);
    mmx_wram_w8(s, (uint32_t)slot1 + 0x3Au, cnt);
}

void rangda_bangda_attack_end(MmxState *s) {
    if (((mmx_wram_r8(s, 0x1F3Fu) | mmx_wram_r8(s, 0x1F40u)) & 0x7Fu) != 0u) {
        return;
    }
    uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
    mmx_dp_w8(s, 0x39u, c);
    if (c == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
}

void rangda_bangda_sub_attack_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: rangda_bangda_attack_pick(s); break;
    case 0x02u: rangda_bangda_attack_spawn_wave(s); break;
    case 0x04u: rangda_bangda_attack_end(s); break;
    default: break;
    }
}

void rangda_bangda_phase_reset(MmxState *s) {
    if ((mmx_wram_r8(s, 0x1F41u) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, 0x1F42u, 0x00u);
    rangda_bangda_spawn_walls(s, 0x02u);
}

void rangda_bangda_phase_step_1(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F42u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        uint16_t slot = mmx_dp_r16(s, 0x37u);
        mmx_wram_w8(s, (uint32_t)slot + 0x02u, 0x02u);
        mmx_wram_w8(s, (uint32_t)slot + 0x03u, 0x00u);
    }
}

void rangda_bangda_phase_step_2(MmxState *s) {
    uint8_t f = mmx_wram_r8(s, 0x1F41u);
    if (f == 0u) {
        if ((mmx_wram_r8(s, 0x1F3Fu) & mmx_wram_r8(s, 0x1F40u)) == 0x80u) {
            mmx_dp_w8(s, 0x03u, 0x02u);
            return;
        }
        mmx_dp_w8(s, 0x03u, 0x06u);
        rangda_bangda_spawn_walls(s, 0x04u);
        return;
    }
    if ((f & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void rangda_bangda_phase_finish(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F42u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void rangda_bangda_sub_phase_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: rangda_bangda_phase_reset(s); break;
    case 0x02u: rangda_bangda_phase_step_1(s); break;
    case 0x04u: rangda_bangda_phase_step_2(s); break;
    case 0x06u: rangda_bangda_phase_finish(s); break;
    default: break;
    }
}

void rangda_bangda_state_active(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) != 0x04u) {
        uint8_t all = (uint8_t)(mmx_wram_r8(s, 0x1F3Fu) & mmx_wram_r8(s, 0x1F40u) & mmx_wram_r8(s, 0x1F41u));
        if (all == 0x80u && (mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x04u);
            set_a8(s, 0x02u);
            tile_patch_apply(s);
            return;
        }
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: rangda_bangda_sub_attack_dispatch(s); break;
    case 0x02u: rangda_bangda_sub_phase_dispatch(s); break;
    case 0x04u: rangda_bangda_sub_freeze_start(s); break;
    default: break;
    }
    rangda_bangda_update_part_coords(s);
}

void rangda_bangda_defeat_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x3Bu, 0xFFu);
    s->y = 0x02u;
    set_a8(s, 0xF6u);
    apu_queue_command_long(s);
    mmx_dp_w16(s, OBJ_X_POS, 0x1480u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0080u);
}

void rangda_bangda_defeat_shake(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x1Fu) == 0u) {
        set_a8(s, 0x20u);
        camera_shake_y_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 1u);
    mmx_dp_w8(s, 0x3Bu, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFC0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFC0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x007Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x007Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x03u);
    object_spawn_effect_random(s);
}

void rangda_bangda_defeat_clear_table(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    for (uint16_t i = 0u; i < 7u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD526u + i)));
    }
    for (uint16_t i = 0u; i < 10u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0xD52Du + i)));
    }
    table_7fd000_clear(s);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x3Fu);
    mmx_wram_w8(s, WRAM_COLDATA_RED, 0x00u);
    mmx_dp_w8(s, 0x3Du, 0x01u);
    table_7fd000_spread_from_middle(s);
    mmx_dp_w8(s, 0x3Bu, 0xC0u);
}

void rangda_bangda_defeat_explode(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        uint8_t d = mmx_dp_r8(s, 0x3Du);
        if (d != 0x1Fu) {
            mmx_dp_w8(s, 0x3Du, (uint8_t)(d + 1u));
        }
    }
    if (mmx_dp_r8(s, 0x3Bu) == 0xB0u) {
        boss_sound(s, 0x21u);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 1u);
    mmx_dp_w8(s, 0x3Bu, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_wram_w8(s, WRAM_COLDATA_RED, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x1Fu);
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x00u);
        return;
    }
    if (t >= 0xB0u) {
        table_7fd000_spread_from_middle(s);
    } else {
        table_7fd000_spread_8_from_middle(s);
    }
}

void rangda_bangda_defeat_fade_exit(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        return;
    }
    mmx_wram_w8(s, WRAM_COLDATA_RED, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_RED) - 1u));
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_GREEN) - 1u));
    uint8_t b = (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_BLUE) - 1u);
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, b);
    if (b == 0u) {
        mmx_wram_w8(s, WRAM_STAGE_EXIT, 0x01u);
        mmx_wram_w8(s, WRAM_SIGMA_PROGRESS, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    }
}

void rangda_bangda_defeat_done(MmxState *s) {
    (void)s;
}

void rangda_bangda_state_defeat_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: rangda_bangda_defeat_init(s); break;
    case 0x02u: rangda_bangda_defeat_shake(s); break;
    case 0x04u: rangda_bangda_defeat_clear_table(s); break;
    case 0x06u: rangda_bangda_defeat_explode(s); break;
    case 0x08u: rangda_bangda_defeat_fade_exit(s); break;
    case 0x0Au: rangda_bangda_defeat_done(s); break;
    default: break;
    }
}

void boss_rangda_bangda(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: rangda_bangda_state_intro_dispatch(s); break;
    case 0x02u: rangda_bangda_state_active(s); break;
    case 0x04u: rangda_bangda_state_defeat_dispatch(s); break;
    default: break;
    }
}
