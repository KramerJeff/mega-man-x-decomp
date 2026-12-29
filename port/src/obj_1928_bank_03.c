#include "mmx_routines.h"

void text_box_task_start(MmxState *s) {
    uint16_t saved_dp = s->dp;
    uint16_t saved_x = s->x;
    uint16_t saved_y = s->y;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_n = s->n;
    bool saved_v = s->v;
    mmx_wram_w8(s, 0x1F32u, get_a8(s));
    mmx_wram_w8(s, 0x1F35u, 0x00u);
    mmx_wram_w8(s, 0x1F37u, 0x00u);
    mmx_wram_w8(s, 0x1F33u, 0x01u);
    mmx_wram_w8(s, 0x1F34u, 0x02u);
    s->dp = 0x0000u;
    s->x = 0x0030u;
    mmx_wram_w8(s, 0x0060u, 0x30u);
    s->a = 0xE6B1u;
    task_create(s);
    s->dp = saved_dp;
    s->x = saved_x;
    s->y = saved_y;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
    s->c = saved_c;
    s->z = saved_z;
    s->n = saved_n;
    s->v = saved_v;
}

void effect_scrap_robo_piece(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
        mmx_dp_w8(s, OBJ_ANIM, (sub == 0u) ? 0x42u : 0x45u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        uint8_t anim = mmx_rom_r8(s, s->db, (uint16_t)(0xDFB1u + p));
        if (sub != 0u) {
            anim = (uint8_t)(anim - 0x04u);
            if (anim == 0x01u) {
                anim = 0x02u;
            }
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | anim);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_GRAVITY, mmx_rom_r8(s, s->db, (uint16_t)(0xE006u + p)));
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, mmx_rom_r8(s, s->db, (uint16_t)(0xDFE4u + p)));
        mmx_dp_w8(s, OBJ_X_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, mmx_rom_r8(s, s->db, (uint16_t)(0xDFF5u + p)));
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
        uint16_t dx = (uint16_t)(int16_t)(int8_t)mmx_rom_r8(s, s->db, (uint16_t)(0xDFC2u + p));
        dp_add16(s, OBJ_X_POS, dx);
        uint16_t dy = (uint16_t)(int16_t)(int8_t)mmx_rom_r8(s, s->db, (uint16_t)(0xDFD3u + p));
        dp_add16(s, OBJ_Y_POS, dy);
    }
    object_anim_advance(s);
    object_apply_accel_down(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) ^ mmx_dp_r8(s, OBJ_PARAM)) & 1u) {
        object_update_visibility(s);
    }
}

void effect_storm_eagle_debris_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0x17u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
    uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x34u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    if ((attr & 0x40u) == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC00u);
        prng_next(s);
        uint16_t rx = (uint16_t)(0u - (s->a & 0x00FFu));
        dp_add16(s, OBJ_X_POS, rx);
    } else {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0400u);
        prng_next(s);
        uint16_t rx = s->a & 0x00FFu;
        dp_add16(s, OBJ_X_POS, rx);
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x20u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
    object_update_visibility(s);
}

void effect_storm_eagle_debris_state_anim(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_keep_record(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
        object_apply_accel_up_left(s);
    } else {
        object_apply_accel_up_right(s);
    }
    object_update_visibility(s);
}

void effect_storm_eagle_debris(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: effect_storm_eagle_debris_state_init(s); break;
        case 0x02u: effect_storm_eagle_debris_state_anim(s); break;
        default: break;
    }
}

void hdma_table_split_long_run(MmxState *s) {
    uint8_t x = (uint8_t)(s->x & 0xFFu);
    uint8_t len = get_a8(s);
    mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
    mmx_wram_w8(s, 0x0B23u + x, mmx_wram_r8(s, WRAM_SCRATCH + 0u));
    x = (uint8_t)(x + 2u);
    s->x = (uint16_t)((s->x & 0xFF00u) | x);
    set_a8(s, (uint8_t)(len - 0x7Fu));
}

void effect_dialogue_window_build_window_hdma(MmxState *s) {
    uint8_t x = 0u;
    uint8_t xpos = mmx_dp_r8(s, OBJ_X_POS);
    uint8_t xsub = mmx_dp_r8(s, OBJ_X_SUB);
    uint8_t w = mmx_dp_r8(s, OBJ_X_SPEED);
    uint8_t h = mmx_dp_r8(s, OBJ_X_SPEED + 1u);

    uint8_t top = (uint8_t)(xpos - h);
    if (top >= 0x80u) {
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, 0xFFu);
        mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
        mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
        x = (uint8_t)(x + 2u);
        top = (uint8_t)(top - 0x7Fu);
    }
    mmx_wram_w8(s, 0x0B22u + x, top);
    mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
    x = (uint8_t)(x + 2u);

    uint8_t mid = (uint8_t)(h << 1);
    if (mid >= 0x80u) {
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, 0xFFu);
        mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
        mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
        x = (uint8_t)(x + 2u);
        mid = (uint8_t)(mid - 0x7Fu);
    }
    mmx_wram_w8(s, 0x0B22u + x, mid);
    mmx_wram_w8(s, 0x0B23u + x, (uint8_t)(xsub - w));
    x = (uint8_t)(x + 2u);

    uint8_t bot = (uint8_t)(0xE0u - xpos - h);
    if (bot >= 0x80u) {
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, 0xFFu);
        mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
        mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
        x = (uint8_t)(x + 2u);
        bot = (uint8_t)(bot - 0x7Fu);
    }
    mmx_wram_w8(s, 0x0B22u + x, bot);
    mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
    x = (uint8_t)(x + 2u);
    mmx_wram_w8(s, 0x0B22u + x, 0x00u);
    x = (uint8_t)(x + 1u);

    mmx_wram_w16(s, 0x0AA1u + 10u, (uint16_t)(0x0AD2u + x));

    top = (uint8_t)(xpos - h);
    if (top >= 0x80u) {
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, 0x00u);
        mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
        mmx_wram_w8(s, 0x0B23u + x, 0x00u);
        x = (uint8_t)(x + 2u);
        top = (uint8_t)(top - 0x7Fu);
    }
    mmx_wram_w8(s, 0x0B22u + x, top);
    mmx_wram_w8(s, 0x0B23u + x, 0x00u);
    x = (uint8_t)(x + 2u);

    mid = (uint8_t)(h << 1);
    if (mid >= 0x80u) {
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, 0x00u);
        mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
        mmx_wram_w8(s, 0x0B23u + x, 0x00u);
        x = (uint8_t)(x + 2u);
        mid = (uint8_t)(mid - 0x7Fu);
    }
    mmx_wram_w8(s, 0x0B22u + x, mid);
    mmx_wram_w8(s, 0x0B23u + x, (uint8_t)(xsub + w));
    x = (uint8_t)(x + 2u);

    bot = (uint8_t)(0xE0u - xpos - h);
    if (bot >= 0x80u) {
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, 0x00u);
        mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
        mmx_wram_w8(s, 0x0B23u + x, 0x00u);
        x = (uint8_t)(x + 2u);
        bot = (uint8_t)(bot - 0x7Fu);
    }
    mmx_wram_w8(s, 0x0B22u + x, bot);
    mmx_wram_w8(s, 0x0B23u + x, 0x00u);
    x = (uint8_t)(x + 2u);
    mmx_wram_w8(s, 0x0B22u + x, 0x00u);
}

void effect_dialogue_window_sub_open(MmxState *s) {
    uint8_t moved = 0u;
    uint8_t w = mmx_dp_r8(s, OBJ_X_SPEED);
    if (mmx_dp_r8(s, OBJ_Y_SUB) != w) {
        moved++;
        mmx_dp_w8(s, OBJ_X_SPEED, (uint8_t)(w + 1u));
    }
    uint8_t h = mmx_dp_r8(s, OBJ_X_SPEED + 1u);
    if (mmx_dp_r8(s, OBJ_Y_POS) != h) {
        moved++;
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, (uint8_t)(h + 1u));
    }
    mmx_wram_w8(s, WRAM_SCRATCH + 0u, moved);
    if (moved == 0u) {
        set_a8(s, mmx_dp_r8(s, OBJ_X_POS + 1u));
        text_box_task_start(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
    effect_dialogue_window_build_window_hdma(s);
}

void effect_dialogue_window_sub_wait(MmxState *s) {
    if (mmx_wram_r8(s, 0x0060u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
}

void effect_dialogue_window_sub_close(MmxState *s) {
    uint8_t moved = 0u;
    uint8_t w = mmx_dp_r8(s, OBJ_X_SPEED);
    if (w != 0u) {
        moved++;
        mmx_dp_w8(s, OBJ_X_SPEED, (uint8_t)(w - 1u));
    }
    uint8_t h = mmx_dp_r8(s, OBJ_X_SPEED + 1u);
    if (h != 0u) {
        moved++;
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, (uint8_t)(h - 1u));
    }
    mmx_wram_w8(s, WRAM_SCRATCH + 0u, moved);
    if (moved != 0u) {
        effect_dialogue_window_build_window_hdma(s);
        return;
    }
    if (mmx_wram_r8(s, WRAM_VRAM_DMA_LOAD) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    mmx_wram_w8(s, WRAM_VRAM_CLEAR_MASK, (uint8_t)(mmx_wram_r8(s, WRAM_VRAM_CLEAR_MASK) | 0x04u));
    mmx_wram_w8(s, 0x1F2Cu, (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) & (uint8_t)~0x80u));
    mmx_reg_w8(s, HW_BGMODE, 0x09u);
    if (mmx_wram_r8(s, WRAM_SIGMA_PROGRESS) != 0x04u) {
        mmx_wram_w8(s, 0x00C6u, 0x00u);
        mmx_reg_w8(s, HW_W12SEL, 0x00u);
        mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x00u);
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x00u);
        mmx_reg_w8(s, HW_COLDATA, 0xE0u);
        mmx_wram_w8(s, WRAM_COLDATA_RED, 0x20u);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x40u);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x80u);
    }
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) != 0u) {
        mmx_wram_w8(s, 0x1F3Bu, 0x00u);
        mmx_wram_w8(s, 0x1F31u, 0x00u);
    }
    mmx_wram_w8(s, 0x0AA1u, 0x00u);
    mmx_wram_w8(s, 0x0AA8u, 0x00u);
}

void effect_dialogue_window_sub_restore_palettes(MmxState *s) {
    s->y = (uint16_t)(((mmx_wram_r8(s, WRAM_LEVEL_ID) << 1) + 0x60u) & 0xFFu);
    palette_load_set(s);
    stage_palettes_load_long(s);
    object_delete_keep_record(s);
}

void effect_dialogue_window(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
            if (mmx_wram_r8(s, WRAM_VRAM_DMA_LOAD) == 0u) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
                mmx_wram_w8(s, WRAM_VRAM_CLEAR_MASK, (uint8_t)(mmx_wram_r8(s, WRAM_VRAM_CLEAR_MASK) | 0x04u));
            }
            return;
        }
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        if (mmx_wram_r8(s, WRAM_LEVEL_ID) != 0x05u) {
            s->y = 0x0012u;
            palette_load_set(s);
        }
        mmx_reg_w8(s, HW_BGMODE, 0x01u);
        mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, (uint8_t)(mmx_wram_r8(s, WRAM_MAIN_SCREEN_LAYERS) | 0x04u));
        mmx_wram_w8(s, 0x00C6u, 0x22u);
        mmx_reg_w8(s, HW_W12SEL, 0x22u);
        mmx_wram_w8(s, 0x00C7u, 0x00u);
        mmx_reg_w8(s, HW_W34SEL, 0x00u);
        mmx_wram_w8(s, 0x00C8u, 0x00u);
        mmx_reg_w8(s, HW_WOBJSEL, 0x00u);
        mmx_reg_w8(s, HW_WBGLOG, 0x00u);
        mmx_reg_w8(s, HW_WOBJLOG, 0x00u);
        mmx_reg_w8(s, HW_WH0, 0xFFu);
        mmx_reg_w8(s, HW_WH1, 0x00u);
        mmx_wram_w8(s, 0x00CEu, 0x03u);
        mmx_reg_w8(s, HW_TMW, 0x03u);
        mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x80u);
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, (mmx_wram_r8(s, WRAM_SIGMA_PROGRESS) == 0x04u) ? 0x13u : 0xA0u);
        mmx_wram_w8(s, WRAM_COLDATA_RED, 0x3Fu);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x5Fu);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x9Fu);
        mmx_dp_w8(s, OBJ_X_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, 0x00u);
        wram_inc8(s, 0x1F31u);
        for (uint32_t i = 0; i < 14u; i++) {
            mmx_wram_w8(s, 0x0AA1u + i, mmx_rom_r8(s, 0x86u, (uint16_t)(0xE017u + i)));
        }
        effect_dialogue_window_build_window_hdma(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: effect_dialogue_window_sub_open(s); break;
        case 0x02u: effect_dialogue_window_sub_wait(s); break;
        case 0x04u: effect_dialogue_window_sub_close(s); break;
        case 0x06u: effect_dialogue_window_sub_restore_palettes(s); break;
        default: break;
    }
}

void effect_dialogue_window_spawn_long(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x2Au);
        mmx_wram_w8(s, 0x1F3Bu, 0x2Au);
        mmx_wram_w8(s, 0x1F2Cu, (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) | 0x80u));
        mmx_wram_w8(s, (uint32_t)(slot + 0x04u), mmx_wram_r8(s, WRAM_SCRATCH + 0u));
        mmx_wram_w8(s, (uint32_t)(slot + 0x05u), mmx_wram_r8(s, WRAM_SCRATCH + 2u));
        mmx_wram_w8(s, (uint32_t)(slot + 0x07u), mmx_wram_r8(s, WRAM_SCRATCH + 4u));
        mmx_wram_w8(s, (uint32_t)(slot + 0x08u), mmx_wram_r8(s, WRAM_SCRATCH + 6u));
        mmx_wram_w8(s, (uint32_t)(slot + 0x06u), mmx_wram_r8(s, WRAM_SCRATCH + 8u));
    }
}

void effect_ending_window_build_window_hdma(MmxState *s) {
    uint8_t x = 0u;
    mmx_dp_w8(s, OBJ_ANIM_STEP, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM_STEP + 1u, 0x00u);
    uint8_t ypos = mmx_dp_r8(s, OBJ_Y_POS);
    uint8_t ysub = mmx_dp_r8(s, OBJ_Y_SUB);
    uint16_t attr16 = mmx_dp_r16(s, OBJ_ATTR);
    uint8_t cap = (attr16 < 0x00E0u) ? (uint8_t)(attr16 & 0xFFu) : 0xDFu;

    mmx_wram_w8(s, 0x0B22u + x, ypos);
    mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
    x = (uint8_t)(x + 2u);

    uint8_t mid = (uint8_t)(cap - ypos);
    uint8_t w_l = (uint8_t)(0x80u - ysub);
    if (mid >= 0x80u) {
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, w_l);
        mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
        mmx_wram_w8(s, 0x0B23u + x, w_l);
        x = (uint8_t)(x + 2u);
        mid = (uint8_t)(mid - 0x7Fu);
    }
    mmx_wram_w8(s, 0x0B22u + x, mid);
    mmx_wram_w8(s, 0x0B23u + x, w_l);
    x = (uint8_t)(x + 2u);

    if (0x00E0u >= attr16) {
        uint8_t rem = (uint8_t)((0x00E0u - attr16) & 0xFFu);
        if (rem >= 0x80u) {
            mmx_wram_w8(s, WRAM_SCRATCH + 0u, 0xFFu);
            mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
            mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
            x = (uint8_t)(x + 2u);
            rem = (uint8_t)(rem - 0x7Fu);
        }
        mmx_wram_w8(s, 0x0B22u + x, rem);
        mmx_wram_w8(s, 0x0B23u + x, 0xFFu);
        x = (uint8_t)(x + 2u);
    }
    mmx_wram_w8(s, 0x0B22u + x, 0x00u);
    x = (uint8_t)(x + 1u);

    mmx_wram_w16(s, 0x0AA1u + 10u, (uint16_t)(0x0AD2u + x));

    mmx_wram_w8(s, 0x0B22u + x, ypos);
    mmx_wram_w8(s, 0x0B23u + x, 0x00u);
    x = (uint8_t)(x + 2u);

    mid = (uint8_t)(cap - ypos);
    uint8_t w_r = (uint8_t)(0x80u + ysub);
    if (mid >= 0x80u) {
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, w_r);
        mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
        mmx_wram_w8(s, 0x0B23u + x, w_r);
        x = (uint8_t)(x + 2u);
        mid = (uint8_t)(mid - 0x7Fu);
    }
    mmx_wram_w8(s, 0x0B22u + x, mid);
    mmx_wram_w8(s, 0x0B23u + x, w_r);
    x = (uint8_t)(x + 2u);

    if (0x00E0u >= attr16) {
        uint8_t rem = (uint8_t)((0x00E0u - attr16) & 0xFFu);
        if (rem >= 0x80u) {
            mmx_wram_w8(s, WRAM_SCRATCH + 0u, 0x00u);
            mmx_wram_w8(s, 0x0B22u + x, 0x7Fu);
            mmx_wram_w8(s, 0x0B23u + x, 0x00u);
            x = (uint8_t)(x + 2u);
            rem = (uint8_t)(rem - 0x7Fu);
        }
        mmx_wram_w8(s, 0x0B22u + x, rem);
        mmx_wram_w8(s, 0x0B23u + x, 0x00u);
        x = (uint8_t)(x + 2u);
    }
    mmx_wram_w8(s, 0x0B22u + x, 0x00u);
}

void effect_ending_window_sub_open(MmxState *s) {
    uint8_t moved = 0u;
    uint8_t y = mmx_dp_r8(s, OBJ_Y_POS);
    if (y != 0x60u) {
        moved++;
        mmx_dp_w8(s, OBJ_Y_POS, (uint8_t)(y + 1u));
    }
    uint16_t a = mmx_dp_r16(s, OBJ_ATTR);
    if (a != 0x00A0u) {
        moved++;
        mmx_dp_w16(s, OBJ_ATTR, (uint16_t)(a - 1u));
    }
    uint8_t ys = mmx_dp_r8(s, OBJ_Y_SUB);
    if (ys != 0x30u) {
        moved++;
        mmx_dp_w8(s, OBJ_Y_SUB, (uint8_t)(ys - 1u));
    }
    mmx_wram_w8(s, WRAM_SCRATCH + 0u, moved);
    if (moved == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_ANIM, 0x1Eu);
    }
    effect_ending_window_build_window_hdma(s);
}

void effect_ending_window_sub_wait_scroll(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_wram_w16(s, 0x1E68u, 0x0318u);
        mmx_wram_w16(s, 0x1E6Eu, 0x0318u);
        mmx_wram_w16(s, 0x1E52u, 0x0001u);
    }
}

void effect_ending_window_sub_close_to_text(MmxState *s) {
    dp_dec8(s, OBJ_Y_POS);
    uint16_t a = (uint16_t)(mmx_dp_r16(s, OBJ_ATTR) - 1u);
    mmx_dp_w16(s, OBJ_ATTR, a);
    if (a == 0x0088u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        set_a8(s, 0x96u);
        text_box_task_start(s);
    }
    effect_ending_window_build_window_hdma(s);
}

void effect_ending_window_sub_wait_text(MmxState *s) {
    if (mmx_wram_r8(s, 0x0060u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_ANIM, 0x58u);
        mmx_dp_w8(s, OBJ_FRAME, 0x02u);
    }
}

void effect_ending_window_sub_finish_ending(MmxState *s) {
    uint16_t t = (uint16_t)(mmx_dp_r16(s, OBJ_ANIM) - 1u);
    mmx_dp_w16(s, OBJ_ANIM, t);
    if (t == 0u) {
        mmx_wram_w8(s, WRAM_ENDING_FLAG, 0x80u);
    }
}

void effect_ending_window(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_wram_w8(s, 0x00C6u, 0x33u);
        mmx_reg_w8(s, HW_W12SEL, 0x33u);
        mmx_wram_w8(s, 0x00C7u, 0x00u);
        mmx_reg_w8(s, HW_W34SEL, 0x00u);
        mmx_wram_w8(s, 0x00C8u, 0x00u);
        mmx_reg_w8(s, HW_WOBJSEL, 0x00u);
        mmx_reg_w8(s, HW_WBGLOG, 0x00u);
        mmx_reg_w8(s, HW_WOBJLOG, 0x00u);
        mmx_reg_w8(s, HW_WH0, 0x00u);
        mmx_reg_w8(s, HW_WH1, 0xFFu);
        mmx_wram_w8(s, 0x00CEu, 0x03u);
        mmx_reg_w8(s, HW_TMW, 0x03u);
        mmx_dp_w8(s, OBJ_Y_SUB, 0x7Fu);
        mmx_dp_w8(s, OBJ_Y_POS, 0x01u);
        mmx_dp_w16(s, OBJ_ATTR, 0x0100u);
        for (uint32_t i = 0; i < 14u; i++) {
            mmx_wram_w8(s, 0x0AA1u + i, mmx_rom_r8(s, 0x86u, (uint16_t)(0xE017u + i)));
        }
        effect_ending_window_build_window_hdma(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: effect_ending_window_sub_open(s); break;
        case 0x02u: effect_ending_window_sub_wait_scroll(s); break;
        case 0x04u: effect_ending_window_sub_close_to_text(s); break;
        case 0x06u: effect_ending_window_sub_wait_text(s); break;
        case 0x08u: effect_ending_window_sub_finish_ending(s); break;
        default: break;
    }
}

void effect_debris(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        uint16_t y = (uint16_t)((uint16_t)(p & 0x7Fu) << 2);
        uint8_t gfx = mmx_rom_r8(s, s->db, (uint16_t)(0xE025u + y));
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + gfx));
        uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x70u) | (mmx_wram_r8(s, WRAM_GFX_SET_ATTR + gfx) & 0x0Fu));
        mmx_dp_w8(s, OBJ_ATTR, attr);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, mmx_rom_r8(s, s->db, (uint16_t)(0xE028u + y)));
        mmx_dp_w8(s, OBJ_ANIM, mmx_rom_r8(s, s->db, (uint16_t)(0xE026u + y)));
        mmx_dp_w8(s, 0x10u, 0x00u);
        if (p & 0x80u) {
            mmx_dp_w16(s, OBJ_GRAVITY, 0x0030u);
            prng_next(s);
            mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xE1D5u + (s->a & 0x000Eu))));
            prng_next(s);
            mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xE1E5u + (s->a & 0x000Eu))));
        }
        uint16_t rel = (uint16_t)(s->dp - 0x1928u);
        mmx_dp_w8(s, OBJ_PARAM, (uint8_t)(rel & 0x20u));
        s->a = (uint16_t)((rel & 0xFF00u) | mmx_rom_r8(s, s->db, (uint16_t)(0xE027u + y)));
        object_anim_start(s);
        return;
    }
    uint16_t floor_y = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (floor_y != 0u && floor_y < mmx_dp_r16(s, OBJ_Y_POS)) {
        mmx_dp_w16(s, OBJ_Y_POS, floor_y);
        mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, 0x0000u);
        uint16_t vy = (uint16_t)((uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)) >> 1);
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    }
    uint8_t f = (uint8_t)(mmx_dp_r8(s, 0x10u) + 1u);
    mmx_dp_w8(s, 0x10u, f);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
        return;
    }
    object_apply_accel_down_left(s);
    object_anim_advance(s);
    bool show = (mmx_dp_r8(s, OBJ_PARAM) != 0u) ? ((f & 1u) == 0u) : ((f & 1u) != 0u);
    if (show) {
        object_update_visibility(s);
    }
}

void effect_armor_spark(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 73u));
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 73u)));
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        mmx_dp_w8(s, OBJ_ANIM, 0x4Fu);
        set_a8(s, mmx_dp_r8(s, OBJ_PARAM));
        object_anim_start(s);
        return;
    }
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)));
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_keep_record(s);
        return;
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void effect_death_rogumer_smoke_sub_descend(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
    mmx_dp_w8(s, 0x10u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
    object_apply_speed_y(s);
}

void effect_death_rogumer_smoke_sub_open_anim(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x10u, 0x3Cu);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    object_anim_advance(s);
}

void effect_death_rogumer_smoke_sub_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
    mmx_dp_w8(s, 0x10u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        set_a8(s, 0x02u);
        object_anim_start(s);
    }
}

void effect_death_rogumer_smoke_sub_close_anim(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x10u, 0x2Au);
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
    }
    object_anim_advance(s);
}

void effect_death_rogumer_smoke_sub_ascend(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x10u) - 1u);
    mmx_dp_w8(s, 0x10u, t);
    if (t == 0u) {
        object_delete_keep_record(s);
    }
    object_apply_speed_y(s);
}

void effect_death_rogumer_smoke(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 38u));
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 38u));
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
        mmx_dp_w8(s, OBJ_Y_SUB, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF80u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
        mmx_dp_w8(s, 0x10u, 0x54u);
        mmx_dp_w8(s, OBJ_ANIM, 0x29u);
        s->a = 0xFF00u;
        object_anim_start(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: effect_death_rogumer_smoke_sub_descend(s); break;
        case 0x02u: effect_death_rogumer_smoke_sub_open_anim(s); break;
        case 0x04u: effect_death_rogumer_smoke_sub_wait(s); break;
        case 0x06u: effect_death_rogumer_smoke_sub_close_anim(s); break;
        case 0x08u: effect_death_rogumer_smoke_sub_ascend(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void effect_background_wave_clear_7fd084(MmxState *s) {
    for (int16_t x = 0x60; x >= 0; x -= 3) {
        mmx_wram_w16(s, 0x1D085u + (uint32_t)x, 0x0000u);
        mmx_wram_w16(s, 0x1D084u + (uint32_t)x, 0x0000u);
    }
}

void effect_background_wave_copy_wave_pos(MmxState *s) {
    for (int16_t x = 0x3E; x >= 0; x -= 2) {
        mmx_wram_w16(s, 0x1D0E7u + (uint32_t)x, mmx_rom_r16(s, s->db, (uint16_t)(0xE26Au + (uint16_t)x)));
    }
}

void effect_background_wave_set_x_speed(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0100u);
}

void effect_background_wave_wave_mode_pos(MmxState *s) {
    effect_background_wave_set_x_speed(s);
    effect_background_wave_copy_wave_pos(s);
}

void effect_background_wave_wave_mode_neg(MmxState *s) {
    effect_background_wave_set_x_speed(s);
    for (int16_t x = 0x3E; x >= 0; x -= 2) {
        uint16_t v = mmx_rom_r16(s, s->db, (uint16_t)(0xE26Au + (uint16_t)x));
        mmx_wram_w16(s, 0x1D0E7u + (uint32_t)x, (uint16_t)(0u - v));
    }
}

void effect_background_wave_wave_mode_flat(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0100u);
    for (int16_t x = 0x3E; x >= 0; x -= 2) {
        mmx_wram_w16(s, 0x1D0E7u + (uint32_t)x, 0x0000u);
    }
}

void effect_background_wave_update_bg2_scroll(MmxState *s) {
    uint32_t sx = (uint32_t)mmx_wram_r16(s, 0x1E8Cu) + (uint32_t)mmx_dp_r16(s, OBJ_X_SPEED);
    mmx_wram_w16(s, 0x1E8Cu, (uint16_t)(sx & 0xFFFFu));
    mmx_wram_w8(s, WRAM_BG2_CAMERA_X + 1u, (uint8_t)(mmx_wram_r8(s, WRAM_BG2_CAMERA_X + 1u) + (uint8_t)(sx >> 16)));
    uint16_t bg2x = (uint16_t)((uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) - mmx_wram_r16(s, WRAM_CAMERA_PREV_X)) + mmx_wram_r16(s, WRAM_BG2_CAMERA_X));
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, bg2x);
    mmx_wram_w16(s, WRAM_BG2_HSCROLL, bg2x);
    uint16_t bg2y = (uint16_t)((mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) >> 2) - mmx_dp_r16(s, OBJ_Y_POS));
    mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, bg2y);
    mmx_wram_w16(s, WRAM_BG2_VSCROLL, bg2y);
    uint32_t sy = (uint32_t)mmx_dp_r16(s, OBJ_Y_SUB) + (uint32_t)mmx_dp_r16(s, OBJ_Y_SPEED);
    mmx_dp_w16(s, OBJ_Y_SUB, (uint16_t)(sy & 0xFFFFu));
    mmx_dp_w8(s, OBJ_Y_POS + 1u, (uint8_t)(mmx_dp_r8(s, OBJ_Y_POS + 1u) + (uint8_t)(sy >> 16)));
}

void effect_background_wave_write_scroll_table(MmxState *s) {
    uint16_t dst_base = (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) ? 0xD042u : 0xD000u;
    mmx_dp_w16(s, OBJ_X_POS, 0x7F00u);
    mmx_dp_w16(s, OBJ_X_SUB, dst_base);
    uint16_t idx0 = mmx_wram_r16(s, WRAM_BG2_CAMERA_Y) & 0x001Fu;
    uint16_t y = (uint16_t)(idx0 << 1);
    uint16_t x = (uint16_t)(y + idx0);
    mmx_dp_w16(s, OBJ_ANIM, 0x0000u);
    for (uint16_t cnt = 0x20u; cnt > 0u; cnt--) {
        uint16_t sign = 0x0000u;
        uint16_t vel = mmx_wram_r16(s, 0x1D0E7u + y);
        if (vel & 0x8000u) {
            sign = 0xFFFFu;
        }
        mmx_wram_w16(s, 0x1D129u, sign);
        uint32_t acc = (uint32_t)vel + (uint32_t)mmx_wram_r16(s, 0x1D084u + x);
        mmx_wram_w16(s, 0x1D084u + x, (uint16_t)(acc & 0xFFFFu));
        uint8_t hi = (uint8_t)(mmx_wram_r8(s, 0x1D086u + x) + (uint8_t)(sign & 0xFFu) + (uint8_t)(acc >> 16));
        mmx_wram_w8(s, 0x1D086u + x, hi);
        uint16_t val = (uint16_t)(mmx_wram_r16(s, 0x1D085u + x) + mmx_wram_r16(s, WRAM_BG2_CAMERA_X));
        uint16_t out_off = mmx_dp_r16(s, OBJ_ANIM);
        mmx_wram_w16(s, 0x10000u + dst_base + out_off, val);
        mmx_dp_w16(s, OBJ_ANIM, (uint16_t)(out_off + 2u));
        x = (uint16_t)(x + 3u);
        if (x >= 0x0060u) {
            x = (uint16_t)(x - 0x0060u);
        }
        y = (uint16_t)((y + 2u) & 0x003Eu);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, 0x0000u);
}

void effect_background_wave_build_hdma_table(MmxState *s) {
    uint16_t off = (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) ? 0x0042u : 0x0000u;
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, off);
    uint16_t x = 0x0030u;
    for (int i = 0; i < 7; i++) {
        mmx_wram_w16(s, 0x0B22u + x, 0x00A0u);
        mmx_wram_w16(s, 0x0B23u + x, (uint16_t)(0xD000u + off));
        x = (uint16_t)(x + 3u);
    }
    mmx_wram_w16(s, 0x0B22u + x, 0x0001u);
    mmx_wram_w16(s, 0x0B23u + x, 0xD040u);
    x = (uint16_t)(x + 3u);
    mmx_wram_w16(s, 0x0B22u + x, 0x0000u);
}

void effect_background_wave_advance_script(MmxState *s) {
    uint16_t a = (uint16_t)(mmx_dp_r16(s, OBJ_ATTR) - 1u);
    mmx_dp_w16(s, OBJ_ATTR, a);
    if (a != 0u) {
        return;
    }
    while (true) {
        uint8_t idx = mmx_dp_r8(s, OBJ_SCREEN_FLAGS);
        mmx_dp_w8(s, OBJ_SCREEN_FLAGS, (uint8_t)(idx + 2u));
        uint8_t b = mmx_rom_r8(s, s->db, (uint16_t)(0xE2AAu + idx));
        if (b == 0xFFu) {
            mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x00u);
            continue;
        }
        uint8_t mode = (uint8_t)(b & 0x0Fu);
        mmx_dp_w8(s, OBJ_PARAM, mode);
        mmx_dp_w16(s, OBJ_ATTR, (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xE2AAu + idx)) & 0xFFF0u));
        switch (mode) {
            case 0x00u: effect_background_wave_wave_mode_pos(s); break;
            case 0x02u: effect_background_wave_wave_mode_neg(s); break;
            case 0x04u: effect_background_wave_wave_mode_flat(s); break;
            default: break;
        }
        return;
    }
}

void effect_background_wave_check_quake_trigger(MmxState *s) {
    if (0x1650u >= mmx_wram_r16(s, WRAM_PLAYER_X_POS) || 0x1650u < mmx_wram_r16(s, 0x0BCAu)) {
        return;
    }
    if (mmx_wram_r8(s, 0x1F45u) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_wram_w8(s, 0x1F45u, 0x02u);
    set_a8(s, 0xFFu);
    camera_shake_x_start(s);
    mmx_wram_w16(s, 0x1E5Eu, 0x15D0u);
}

void effect_background_wave_quake_nop(MmxState *s) {
    (void)s;
}

void effect_background_wave_quake_accel_up(MmxState *s) {
    uint16_t vy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) + 0x0004u);
    if (vy >= 0x0800u) {
        prng_next(s);
        if ((s->a & 0x007Fu) == 0u && mmx_wram_r16(s, 0x1E58u) == mmx_wram_r16(s, 0x1E60u)) {
            s->x = 0x0001u;
            s->y = 0x0002u;
            prng_next(s);
            s->a = (uint16_t)((s->a & 0x007Fu) + 0x001Eu);
            camera_shake_x_start_at(s);
        }
        vy = 0x0800u;
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
}

void effect_background_wave_quake_accel_down(MmxState *s) {
    uint16_t vy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - 0x0008u);
    if ((int16_t)(vy - 0xF000u) < 0) {
        vy = 0xF000u;
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
}

void effect_background_wave_quake_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: effect_background_wave_quake_nop(s); break;
        case 0x02u: effect_background_wave_quake_accel_up(s); break;
        case 0x04u: effect_background_wave_quake_accel_down(s); break;
        default: break;
    }
}

void effect_background_wave_check_flag_1f42(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F42u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void effect_background_wave_tick_quake_sound(MmxState *s) {
    (void)s;
}

void effect_background_wave(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        obj_list_1928_collect_same_type(s);
        if ((s->y & 0xFFu) != 0u) {
            object_delete(s);
            return;
        }
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x00u);
        mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x00u);
        mmx_dp_w8(s, OBJ_PARAM, 0x00u);
        for (uint32_t i = 0; i < 7u; i++) {
            mmx_wram_w8(s, 0x0ABDu + i, mmx_rom_r8(s, 0x86u, (uint16_t)(0xE263u + i)));
        }
        effect_background_wave_clear_7fd084(s);
        effect_background_wave_copy_wave_pos(s);
        mmx_dp_w16(s, OBJ_ATTR, 0x0080u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0100u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0080u);
        mmx_dp_w16(s, OBJ_Y_SUB, 0x0000u);
    }
    if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) < 0x0320u && mmx_wram_r16(s, WRAM_PLAYER_Y_POS) >= 0x049Fu) {
        mmx_wram_w16(s, 0x0AA1u + 28u, 0x0000u);
        object_delete(s);
        return;
    }
    effect_background_wave_update_bg2_scroll(s);
    effect_background_wave_write_scroll_table(s);
    effect_background_wave_build_hdma_table(s);
    effect_background_wave_advance_script(s);
    effect_background_wave_check_quake_trigger(s);
    effect_background_wave_quake_dispatch(s);
    effect_background_wave_tick_quake_sound(s);
    effect_background_wave_check_flag_1f42(s);
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) ^ 0x40u));
}
