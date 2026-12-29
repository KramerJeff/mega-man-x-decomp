#include "mmx_routines.h"

void task_create(MmxState *s) {
    uint16_t x = (uint16_t)(s->x & 0xFFu);
    mmx_dp_w16(s, (uint8_t)(0x32u + x), s->a);
    mmx_dp_w16(s, (uint8_t)(0x30u + x), 0x0101u);
}

void task_kill(MmxState *s) {
    uint16_t x = (uint16_t)(s->x & 0xFFu);
    mmx_dp_w16(s, (uint8_t)(0x30u + x), 0x0000u);
}

void task_kill_mask(MmxState *s) {
    uint16_t mask = s->a;
    for (uint16_t x = 0u; x < 0x0070u; x = (uint16_t)(x + 0x0010u)) {
        if (mask & 1u) {
            mmx_dp_w16(s, (uint8_t)(0x30u + x), 0x0000u);
        }
        mask >>= 1;
    }
}

void stage_gfx_load_task_start(MmxState *s) {
    uint16_t saved_dp = s->dp;
    uint16_t saved_x = s->x;
    uint16_t saved_y = s->y;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_n = s->n;
    bool saved_v = s->v;
    s->dp = 0x0000u;
    s->a = 0xB091u;
    s->x = 0x0010u;
    mmx_wram_w8(s, 0x0040u, 0x10u);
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

void stage_gfx_load_task_start_long(MmxState *s) {
    stage_gfx_load_task_start(s);
}

void stage_vram_upload_task_start(MmxState *s) {
    uint16_t saved_dp = s->dp;
    uint16_t saved_x = s->x;
    uint16_t saved_y = s->y;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_n = s->n;
    bool saved_v = s->v;
    s->dp = 0x0000u;
    s->a = 0xB436u;
    s->x = 0x0020u;
    mmx_wram_w8(s, 0x0050u, 0x20u);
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

void stage_vram_upload_task_start_long(MmxState *s) {
    stage_vram_upload_task_start(s);
}

void trigger_hideout_graphics(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= 0x0A80u) {
        mmx_wram_w16(s, 0x1E60u, 0x0F00u);
        object_delete_keep_record(s);
        return;
    }
    if (mmx_wram_r8(s, 0x1F7Du) == 0x02u && mmx_dp_r8(s, OBJ_STATE) == 0x00u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_wram_w8(s, 0x1F08u, 0x0Au);
        stage_gfx_load_task_start_long(s);
    }
}

void trigger_stage_graphics_switch_compare_player_byte(MmxState *s) {
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, OBJ_TYPE) - 0x15u);
    uint8_t off = mmx_rom_r8(s, s->db, (uint16_t)(0xE4DCu + idx));
    uint16_t pv = mmx_wram_r16(s, (uint32_t)(0x0BA8u + off));
    uint16_t ov = mmx_dp_r16(s, off);
    uint16_t diff = (uint16_t)(pv - ov);
    s->n = ((diff & 0x8000u) != 0u);
    s->z = (diff == 0u);
    s->c = (pv >= ov);
}

void trigger_stage_graphics_switch_param_high(MmxState *s) {
    uint8_t v = (uint8_t)((mmx_dp_r8(s, OBJ_PARAM) & 0xF0u) >> 4);
    s->a = (uint16_t)((s->a & 0xFF00u) | v);
}

void trigger_stage_graphics_switch_load_gfx_hi(MmxState *s) {
    trigger_stage_graphics_switch_param_high(s);
    mmx_wram_w8(s, 0x1F08u, get_a8(s));
    stage_gfx_load_task_start_long(s);
}

void trigger_stage_graphics_switch_load_gfx_lo(MmxState *s) {
    mmx_wram_w8(s, 0x1F08u, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu));
    stage_gfx_load_task_start_long(s);
}

void trigger_stage_graphics_switch_load_vram_hi(MmxState *s) {
    trigger_stage_graphics_switch_param_high(s);
    mmx_wram_w8(s, 0x1F09u, get_a8(s));
    stage_vram_upload_task_start_long(s);
}

void trigger_stage_graphics_switch_load_vram_lo(MmxState *s) {
    mmx_wram_w8(s, 0x1F09u, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu));
    stage_vram_upload_task_start_long(s);
}

void trigger_stage_graphics_switch_load_pal_hi(MmxState *s) {
    trigger_stage_graphics_switch_param_high(s);
    mmx_wram_w8(s, WRAM_STAGE_PALETTE_VARIANT, get_a8(s));
    stage_palettes_load_long(s);
}

void trigger_stage_graphics_switch_load_pal_lo(MmxState *s) {
    mmx_wram_w8(s, WRAM_STAGE_PALETTE_VARIANT, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu));
    stage_palettes_load_long(s);
}

void trigger_stage_graphics_switch_sub_wait_cross_in(MmxState *s) {
    trigger_stage_graphics_switch_compare_player_byte(s);
    if (!s->n) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    uint8_t idx = (uint8_t)((mmx_dp_r8(s, OBJ_TYPE) - 0x15u) << 1);
    switch (idx) {
        case 0x00u: case 0x06u: trigger_stage_graphics_switch_load_gfx_hi(s); break;
        case 0x02u: case 0x08u: trigger_stage_graphics_switch_load_vram_hi(s); break;
        case 0x04u: case 0x0Au: trigger_stage_graphics_switch_load_pal_hi(s); break;
        default: break;
    }
}

void trigger_stage_graphics_switch_sub_wait_cross_out(MmxState *s) {
    trigger_stage_graphics_switch_compare_player_byte(s);
    if (s->n) {
        return;
    }
    mmx_dp_w16(s, OBJ_SUB_STATE, 0x0000u);
    uint8_t idx = (uint8_t)((mmx_dp_r8(s, OBJ_TYPE) - 0x15u) << 1);
    switch (idx) {
        case 0x00u: case 0x06u: trigger_stage_graphics_switch_load_gfx_lo(s); break;
        case 0x02u: case 0x08u: trigger_stage_graphics_switch_load_vram_lo(s); break;
        case 0x04u: case 0x0Au: trigger_stage_graphics_switch_load_pal_lo(s); break;
        default: break;
    }
}

void trigger_stage_graphics_switch_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: trigger_stage_graphics_switch_sub_wait_cross_in(s); break;
        case 0x02u: trigger_stage_graphics_switch_sub_wait_cross_out(s); break;
        default: break;
    }
}

void trigger_stage_graphics_switch_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    trigger_stage_graphics_switch_compare_player_byte(s);
    if (s->n) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
    trigger_stage_graphics_switch_state_active(s);
}

void trigger_stage_graphics_switch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: trigger_stage_graphics_switch_state_init(s); break;
        case 0x02u: trigger_stage_graphics_switch_state_active(s); break;
        default: break;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void trigger_boss_gate_blocks_state_init(MmxState *s) {
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    if (mmx_wram_r8(s, WRAM_CHECKPOINT) >= mmx_rom_r8(s, s->db, (uint16_t)(0xE452u + p))) {
        mmx_wram_w16(s, 0x1E5Eu, (uint16_t)((mmx_dp_r16(s, OBJ_X_POS) + 0x0010u) & 0xFFF0u));
        object_delete(s);
        return;
    }
    for (uint16_t x = 0x0E68u; x < 0x1228u; x = (uint16_t)(x + 0x0040u)) {
        if (mmx_wram_r16(s, x) != 0u) {
            return;
        }
    }
    uint16_t ptr = (uint16_t)(0xE41Au + (uint16_t)p * 6u);
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, ptr);
    mmx_dp_w8(s, 0x03u, 0x3Cu);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
}

void trigger_boss_gate_blocks_state_patch_1(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
    mmx_dp_w8(s, 0x03u, t);
    if (t != 0u) {
        return;
    }
    object_spawn_effect_here(s);
    uint16_t ptr = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, s->db, ptr));
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, mmx_dp_r16(s, OBJ_X_POS));
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, y);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(y + 0x0010u));
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, (uint16_t)(ptr + 2u));
    block_map_write_long(s);
    bg1_draw_block_long(s);
    mmx_dp_w8(s, 0x03u, 0x0Au);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
}

void trigger_boss_gate_blocks_state_patch_2(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
    mmx_dp_w8(s, 0x03u, t);
    if (t != 0u) {
        return;
    }
    object_spawn_effect_here(s);
    uint16_t ptr = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, s->db, ptr));
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, mmx_dp_r16(s, OBJ_X_POS));
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, y);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(y + 0x0010u));
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, (uint16_t)(ptr + 2u));
    block_map_write_long(s);
    bg1_draw_block_long(s);
    mmx_dp_w8(s, 0x03u, 0x0Au);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
}

void trigger_boss_gate_blocks_state_patch_3(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
    mmx_dp_w8(s, 0x03u, t);
    if (t != 0u) {
        return;
    }
    object_spawn_effect_here(s);
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    mmx_wram_w16(s, 0x1E60u, mmx_rom_r16(s, s->db, (uint16_t)(0xE444u + (uint16_t)p * 2u)));
    uint16_t ptr = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, s->db, ptr));
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
    block_map_write_long(s);
    bg1_draw_block_long(s);
    uint8_t cp = mmx_rom_r8(s, s->db, (uint16_t)(0xE452u + p));
    if ((cp & 0x80u) == 0u) {
        mmx_wram_w8(s, WRAM_CHECKPOINT, cp);
    }
    object_delete_keep_record(s);
}

void trigger_boss_gate_blocks(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: trigger_boss_gate_blocks_state_init(s); break;
        case 0x02u: trigger_boss_gate_blocks_state_patch_1(s); break;
        case 0x04u: trigger_boss_gate_blocks_state_patch_2(s); break;
        case 0x06u: trigger_boss_gate_blocks_state_patch_3(s); break;
        default: break;
    }
}

void trigger_empty_init_hdma_table(MmxState *s) {
    for (uint32_t i = 0; i < 0x0800u; i += 2u) {
        mmx_wram_w8(s, 0x1D000u + i, 0x17u);
        mmx_wram_w8(s, 0x1D001u + i, 0x30u);
    }
    uint8_t q = mmx_wram_r8(s, WRAM_VRAM_QUEUE_SIZE);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE + q + 0u, 0x00u);
    mmx_wram_w16(s, WRAM_VRAM_QUEUE + q + 1u, 0x0800u);
    mmx_wram_w16(s, WRAM_VRAM_QUEUE + q + 3u, 0x0800u);
    mmx_wram_w16(s, WRAM_VRAM_QUEUE + q + 5u, 0xD000u);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE + q + 7u, 0x7Fu);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE_SIZE, (uint8_t)(q + 8u));
}

void trigger_empty_test_camera_range(MmxState *s) {
    uint16_t cx = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    uint16_t cy = mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y);
    uint16_t x1 = mmx_rom_r16(s, s->db, 0xE471u);
    uint16_t x2 = mmx_rom_r16(s, s->db, 0xE473u);
    uint16_t y1 = mmx_rom_r16(s, s->db, 0xE475u);
    uint16_t y2 = mmx_rom_r16(s, s->db, 0xE477u);
    uint16_t t;
    t = (uint16_t)(cx - 0x0040u);
    if (t >= x1) { s->c = true; return; }
    t = (uint16_t)(x2 - 0x0140u);
    if (t >= cx) { s->c = true; return; }
    t = (uint16_t)(cy - 0x0040u);
    if (t >= y1) { s->c = true; return; }
    t = (uint16_t)(y2 - 0x0140u);
    if (t >= cy) { s->c = true; return; }
    s->c = false;
}

static void trigger_empty_hdma_off(MmxState *s) {
    mmx_wram_w16(s, 0x0B22u + 16u, 0x0000u);
    mmx_wram_w16(s, 0x0B22u + 0u, 0x0001u);
    mmx_wram_w16(s, 0x0B22u + 1u, 0x00E2u);
    mmx_wram_w16(s, 0x0B22u + 2u, 0x000Au);
}

void trigger_empty_state_active(MmxState *s) {
    uint16_t cx = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    uint16_t cy = mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y);
    uint16_t x1 = mmx_rom_r16(s, s->db, 0xE471u);
    uint16_t x2 = mmx_rom_r16(s, s->db, 0xE473u);
    uint16_t y1 = mmx_rom_r16(s, s->db, 0xE475u);
    uint16_t y2 = mmx_rom_r16(s, s->db, 0xE477u);
    if (x1 <= cx) {
        trigger_empty_hdma_off(s);
        return;
    }
    uint16_t r = (uint16_t)(x1 - cx);
    if (r >= 0x0100u) {
        r = 0x00FFu;
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, r);

    uint16_t cx2 = (uint16_t)(cx + 0x0100u);
    if (cx2 <= x2) {
        trigger_empty_hdma_off(s);
        return;
    }
    uint16_t l = (uint16_t)(cx2 - x2);
    if (l >= 0x0100u) {
        l = 0x0000u;
    } else {
        l = (uint16_t)(0x0100u - l);
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, l);

    uint16_t top = (uint16_t)(y2 - cy);
    if (top & 0x8000u) {
        top = 0x0000u;
    } else if (top >= 0x00E0u) {
        trigger_empty_hdma_off(s);
        return;
    }
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, top);

    if (cy >= y1) {
        trigger_empty_hdma_off(s);
        return;
    }
    uint16_t cy2 = (uint16_t)(cy + 0x00E0u);
    uint16_t h;
    if (cy2 < y1) {
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x00F0u);
        h = 0x00F0u;
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, h);
    } else {
        uint16_t bot = (uint16_t)(0x00E0u - (uint16_t)(cy2 - y1));
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, bot);
        h = (uint16_t)(bot - top);
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, h);
    }
    mmx_wram_w16(s, 0x0B22u + 16u, 0x0000u);
    mmx_wram_w8(s, 0x0B22u + 18u, (uint8_t)(l & 0xFFu));
    mmx_wram_w8(s, 0x0B22u + 19u, (uint8_t)(r & 0xFFu));

    uint16_t y = 0u;
    uint8_t top8 = (uint8_t)(top & 0xFFu);
    if (top8 != 0u) {
        if (top8 & 0x80u) {
            mmx_wram_w8(s, 0x0B22u + y, 0x7Fu);
            mmx_wram_w8(s, 0x0B23u + y, 0xE2u);
            mmx_wram_w8(s, 0x0B24u + y, 0x0Au);
            y += 3u;
            top8 = (uint8_t)(top8 - 0x7Fu);
        }
        mmx_wram_w8(s, 0x0B22u + y, top8);
        mmx_wram_w8(s, 0x0B23u + y, 0xE2u);
        mmx_wram_w8(s, 0x0B24u + y, 0x0Au);
        y += 3u;
    }
    uint8_t h8 = (uint8_t)(h & 0xFFu);
    if (h8 & 0x80u) {
        mmx_wram_w8(s, 0x0B22u + y, 0x7Fu);
        mmx_wram_w8(s, 0x0B23u + y, 0xE4u);
        mmx_wram_w8(s, 0x0B24u + y, 0x0Au);
        y += 3u;
        h8 = (uint8_t)(h8 - 0x7Fu);
    }
    mmx_wram_w8(s, 0x0B22u + y, h8);
    mmx_wram_w8(s, 0x0B23u + y, 0xE4u);
    mmx_wram_w8(s, 0x0B24u + y, 0x0Au);
    y += 3u;
    mmx_wram_w8(s, 0x0B22u + y, 0x01u);
    mmx_wram_w8(s, 0x0B23u + y, 0xE2u);
    mmx_wram_w8(s, 0x0B24u + y, 0x0Au);
    mmx_wram_w8(s, 0x0B25u + y, 0x00u);
}

void trigger_empty_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_wram_w8(s, 0x1F2Cu, (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) | 0x80u));
    trigger_empty_init_hdma_table(s);
    mmx_reg_w8(s, HW_COLDATA, 0xE0u);
    mmx_wram_w8(s, WRAM_COLDATA_RED, 0xE0u);
    mmx_reg_w8(s, HW_WH0, 0x01u);
    mmx_reg_w8(s, HW_WH1, 0x00u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x13u);
    mmx_wram_w8(s, 0x00C7u, 0x03u);
    mmx_reg_w8(s, HW_W34SEL, 0x03u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x02u);
    mmx_reg_w8(s, HW_CGWSEL, 0x02u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x7Fu);
    mmx_reg_w8(s, HW_CGADSUB, 0x7Fu);
    mmx_wram_w8(s, 0x00CEu, 0x04u);
    mmx_reg_w8(s, HW_TMW, 0x04u);
    mmx_wram_w16(s, WRAM_BG3_VSCROLL, 0x0000u);
    mmx_wram_w16(s, WRAM_BG3_HSCROLL, 0x0000u);
    uint8_t x = 0u;
    while (mmx_wram_r8(s, 0x0AA1u + x) != 0u) {
        x = (uint8_t)(x + 7u);
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, x);
    mmx_wram_w8(s, 0x0AA2u + x, 0x41u);
    mmx_wram_w8(s, 0x0AA3u + x, 0x26u);
    mmx_wram_w8(s, 0x0AA4u + x, 0xD2u);
    mmx_wram_w8(s, 0x0AA5u + x, 0x0Au);
    mmx_wram_w8(s, 0x0AA6u + x, 0x00u);
    mmx_wram_w8(s, 0x0AA7u + x, 0x00u);
    mmx_wram_w8(s, 0x0AA1u + x, 0x01u);
    trigger_empty_state_active(s);
}

void trigger_empty(MmxState *s) {
    uint8_t st = mmx_dp_r8(s, OBJ_STATE);
    if (st == 0u && (mmx_wram_r8(s, 0x1F2Cu) & 0x80u) != 0u) {
        object_delete(s);
        return;
    }
    switch (st) {
        case 0x00u: trigger_empty_state_init(s); break;
        case 0x02u: trigger_empty_state_active(s); break;
        default: break;
    }
    trigger_empty_test_camera_range(s);
    if (!s->c) {
        return;
    }
    object_test_out_of_range(s);
    if (!s->c) {
        return;
    }
    mmx_wram_w8(s, 0x1F2Cu, (uint8_t)(mmx_wram_r8(s, 0x1F2Cu) & (uint8_t)~0x80u));
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x13u);
    mmx_reg_w8(s, HW_TM, 0x13u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
    mmx_reg_w8(s, HW_TS, 0x00u);
    mmx_wram_w8(s, 0x00C7u, 0x00u);
    mmx_reg_w8(s, HW_W34SEL, 0x00u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x00u);
    mmx_reg_w8(s, HW_CGWSEL, 0x00u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x00u);
    mmx_reg_w8(s, HW_CGADSUB, 0x00u);
    mmx_wram_w8(s, 0x00CEu, 0x00u);
    mmx_reg_w8(s, HW_TMW, 0x00u);
    mmx_wram_w8(s, 0x0AA1u + mmx_dp_r8(s, OBJ_SUB_STATE), 0x00u);
    object_delete(s);
}

void trigger_rt_55j_arena_state_wait_player(MmxState *s) {
    uint16_t px = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - 0x0030u);
    if (px < mmx_dp_r16(s, OBJ_X_POS)) {
        object_test_out_of_range(s);
        if (s->c) {
            object_delete(s);
        }
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    wram_inc8(s, 0x1F49u);
    player_set_sub_state_1e(s);
    mmx_wram_w16(s, 0x1E6Eu, 0x0100u);
    mmx_wram_w16(s, 0x1E68u, 0x0100u);
    mmx_wram_w16(s, 0x1E60u, 0x0600u);
    mmx_wram_w16(s, 0x1E5Eu, 0x0600u);
}

void trigger_rt_55j_arena_state_wait_camera(MmxState *s) {
    if (mmx_wram_r16(s, 0x1E60u) != mmx_wram_r16(s, WRAM_OBJ_CAMERA_X)) {
        return;
    }
    mmx_dp_w16(s, OBJ_STATE, 0x0004u);
    mmx_wram_w16(s, 0x1F49u, 0x0000u);
    mmx_dp_w16(s, OBJ_X_SUB, 0x0006u);
    mmx_dp_w16(s, OBJ_Y_SUB, 0x003Cu);
}

void trigger_rt_55j_arena_state_spawn_item(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_Y_SUB) - 1u);
    mmx_dp_w8(s, OBJ_Y_SUB, t);
    if (t != 0u) {
        return;
    }
    item_table_find_free(s);
    if (!s->z) {
        mmx_dp_w8(s, OBJ_Y_SUB, 0x01u);
        return;
    }
    uint16_t islot = s->x;
    wram_inc8(s, (uint32_t)(islot + OBJ_ACTIVE));
    mmx_wram_w8(s, (uint32_t)(islot + OBJ_TYPE), 0x11u);
    mmx_wram_w16(s, (uint32_t)(islot + OBJ_X_POS), 0x0610u);
    mmx_wram_w16(s, (uint32_t)(islot + OBJ_Y_POS), 0x0100u);
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, OBJ_X_SUB) - 1u);
    mmx_dp_w8(s, OBJ_X_SUB, rem);
    if (rem != 0u) {
        mmx_dp_w8(s, OBJ_Y_SUB, 0x3Cu);
        return;
    }
    player_clear_sub_state(s);
    enemy_table_find_free(s);
    if (!s->z) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Cu);
        return;
    }
    uint16_t eslot = s->x;
    wram_inc8(s, (uint32_t)(eslot + OBJ_ACTIVE));
    mmx_wram_w8(s, (uint32_t)(eslot + OBJ_TYPE), 0x09u);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    mmx_wram_w16(s, (uint32_t)(eslot + OBJ_X_POS), 0x06D0u);
    mmx_wram_w16(s, (uint32_t)(eslot + OBJ_Y_POS), 0x00E0u);
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, eslot);
}

void trigger_rt_55j_arena_state_wait_item(MmxState *s) {
    uint16_t ptr = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, ptr) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    mmx_dp_w8(s, OBJ_Y_SUB, 0x60u);
    mmx_wram_w8(s, 0x1F08u, 0x09u);
    stage_gfx_load_task_start_long(s);
}

void trigger_rt_55j_arena_state_spawn_capsule(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_Y_SUB) - 1u);
    mmx_dp_w8(s, OBJ_Y_SUB, t);
    if (t != 0u) {
        return;
    }
    enemy_table_find_free(s);
    if (!s->z) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Cu);
        mmx_dp_w8(s, OBJ_X_SUB, 0x06u);
        mmx_dp_w8(s, OBJ_Y_SUB, 0x02u);
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x4Du);
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, slot);
    mmx_dp_w8(s, OBJ_STATE, 0x0Au);
}

void trigger_rt_55j_arena_state_wait_upgrade(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x04u) == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x0Cu);
    mmx_dp_w8(s, OBJ_X_SUB, 0x06u);
    mmx_dp_w8(s, OBJ_Y_SUB, 0xB4u);
    mmx_dp_w16(s, OBJ_X_POS, 0x0610u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0110u);
}

void trigger_rt_55j_arena_spawn_wall_debris(MmxState *s) {
    for (int8_t y = 7; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x2Bu);
        prng_next(s);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), (uint8_t)((s->a & 0x03u) + 0xC4u));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
    }
}

void trigger_rt_55j_arena_state_break_wall(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_Y_SUB) - 1u);
    mmx_dp_w8(s, OBJ_Y_SUB, t);
    if (t != 0u) {
        return;
    }
    set_a8(s, mmx_dp_r8(s, OBJ_X_SUB));
    tile_patch_apply(s);
    object_spawn_effect_here(s);
    trigger_rt_55j_arena_spawn_wall_debris(s);
    dp_add16(s, OBJ_Y_POS, 0x0020u);
    mmx_dp_w8(s, OBJ_Y_SUB, 0x14u);
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, OBJ_X_SUB) - 1u);
    mmx_dp_w8(s, OBJ_X_SUB, rem);
    if (rem == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Eu);
        mmx_dp_w8(s, OBJ_Y_SUB, 0xFFu);
    }
}

void trigger_rt_55j_arena_state_unlock_camera(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_Y_SUB) - 1u);
    mmx_dp_w8(s, OBJ_Y_SUB, t);
    if (t != 0u) {
        return;
    }
    mmx_wram_w8(s, 0x1F3Fu, (uint8_t)(mmx_wram_r8(s, 0x1F3Fu) | 0x01u));
    mmx_wram_w16(s, 0x1E5Eu, 0x0000u);
    mmx_wram_w16(s, 0x1E60u, 0x1D00u);
    mmx_wram_w16(s, 0x1E68u, 0x0100u);
    mmx_wram_w16(s, 0x1E6Eu, 0x021Fu);
    object_delete_keep_record(s);
}

void trigger_rt_55j_arena(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: trigger_rt_55j_arena_state_wait_player(s); break;
        case 0x02u: trigger_rt_55j_arena_state_wait_camera(s); break;
        case 0x04u: trigger_rt_55j_arena_state_spawn_item(s); break;
        case 0x06u: trigger_rt_55j_arena_state_wait_item(s); break;
        case 0x08u: trigger_rt_55j_arena_state_spawn_capsule(s); break;
        case 0x0Au: trigger_rt_55j_arena_state_wait_upgrade(s); break;
        case 0x0Cu: trigger_rt_55j_arena_state_break_wall(s); break;
        case 0x0Eu: trigger_rt_55j_arena_state_unlock_camera(s); break;
        default: break;
    }
}

void trigger_travelling_spark_spawner_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
}

void trigger_travelling_spark_spawner_state_spawn(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) - 1u);
    mmx_dp_w8(s, OBJ_SUB_STATE, t);
    if (t != 0u) {
        return;
    }
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), ox);
    mmx_wram_w16(s, (uint32_t)(slot + 0x35u), ox);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), oy);
    mmx_wram_w16(s, (uint32_t)(slot + 0x37u), oy);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x45u);
    wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), p);
    mmx_dp_w8(s, OBJ_SUB_STATE, (p & 0x10u) ? 0x40u : 0x20u);
}

void trigger_travelling_spark_spawner(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: trigger_travelling_spark_spawner_state_init(s); break;
        case 0x02u: trigger_travelling_spark_spawner_state_spawn(s); break;
        default: break;
    }
    if (mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 9u) & 0x40u) {
        object_delete_keep_record(s);
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void trigger_storm_eagle_start_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    if (mmx_dp_r16(s, OBJ_X_POS) < mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        object_delete_keep_record(s);
    }
}

void trigger_storm_eagle_start_state_spawn_boss(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) != mmx_wram_r16(s, 0x1E60u)) {
        return;
    }
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x52u);
    mmx_wram_w8(s, 0x1F49u, 0x00u);
    object_delete_keep_record(s);
}

void trigger_storm_eagle_start_state_wait_player(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_X_POS) >= mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        return;
    }
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) < 0x09u) {
        mmx_wram_w16(s, 0x1E60u, 0x1B60u);
        mmx_wram_w16(s, 0x1E5Eu, 0x1B60u);
        mmx_wram_w16(s, 0x1E6Eu, 0x002Fu);
        mmx_wram_w16(s, 0x1E68u, 0x002Fu);
    } else {
        mmx_wram_w16(s, 0x1E60u, 0x1060u);
        mmx_wram_w16(s, 0x1E5Eu, 0x1060u);
    }
    player_set_sub_state_1e(s);
    wram_inc8(s, 0x1F49u);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    trigger_storm_eagle_start_state_spawn_boss(s);
}

void trigger_storm_eagle_start(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: trigger_storm_eagle_start_state_init(s); break;
        case 0x02u: trigger_storm_eagle_start_state_wait_player(s); break;
        case 0x04u: trigger_storm_eagle_start_state_spawn_boss(s); break;
        default: break;
    }
}
