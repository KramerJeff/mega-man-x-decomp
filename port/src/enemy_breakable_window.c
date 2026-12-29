#include "mmx_enemy.h"

#define WRAM_WINDOW_BROKEN 0x1F3Fu
#define LEFT_COLUMNS 0xD1E5u
#define RIGHT_COLUMNS 0xD1F5u
#define LEFT_WINDOW_X 0xD1F3u
#define RIGHT_WINDOW_X 0xD203u

static void enemy_breakable_window_window_frame(MmxState *s) {
    uint8_t window = mmx_dp_r8(s, OBJ_PARAM);
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_HP, 0x02u);
        mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x02u);
        mmx_dp_w8(s, 0x28u, 0x03u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xD1D0u);
        return;
    }
    if (enemy_left_area(s)) {
        object_delete(s);
        return;
    }
    if (mmx_wram_r8(s, (uint32_t)(WRAM_WINDOW_BROKEN + window)) == 0u) {
        if (!enemy_shots_hit(s)) {
            return;
        }
        enemy_patch_tiles_at(s, window, enemy_data_r16(s, (window != 0u) ? RIGHT_WINDOW_X : LEFT_WINDOW_X), 0x0230u);
        set_a8(s, window);
        enemy_breakable_window_spawn_obj_1928_10(s);
        wram_inc8(s, (uint32_t)(WRAM_WINDOW_BROKEN + window));
    }
    object_delete_keep_record(s);
}

static uint16_t enemy_breakable_window_init_effect(MmxState *s, uint8_t param, uint8_t attr) {
    uint16_t slot = enemy_spawn(s, 0x10u);
    mmx_wram_w8(s, slot + 0x0Bu, param);
    mmx_wram_w8(s, slot + 0x11u, attr);
    return slot;
}

static void enemy_breakable_window_put_effect(MmxState *s, uint16_t slot, uint16_t x, uint16_t y) {
    mmx_wram_w16(s, slot + 0x05u, x);
    mmx_dp_w16(s, OBJ_X_POS, x);
    mmx_wram_w16(s, slot + 0x08u, y);
    mmx_dp_w16(s, OBJ_Y_POS, y);
}

void enemy_breakable_window(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
        enemy_breakable_window_window_frame(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w16(s, 0x38u, 0x0000u);
        enemy_breakable_window_spawn_enemy_gun_volt(s);
        return;
    }
    if (mmx_dp_r16(s, 0x33u) != 0u && enemy_left_area(s)) {
        enemy_breakable_window_clear_child(s);
        object_delete(s);
        return;
    }
    enemy_breakable_window_check_child_alive(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_breakable_window_sub_nop(s); break;
    case 0x02u: enemy_breakable_window_sub_start_burst(s); break;
    case 0x04u: enemy_breakable_window_sub_step_burst(s); break;
    default: break;
    }
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_breakable_window_sub_explode_nop(s); break;
    case 0x02u: enemy_breakable_window_sub_explode_init(s); break;
    case 0x04u: enemy_breakable_window_sub_explode_step(s); break;
    default: break;
    }
}

void enemy_breakable_window_sub_start_burst(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x36u, 0x06u);
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = enemy_breakable_window_init_effect(s, 0x12u, 0x30u);
        enemy_breakable_window_save_position(s);
        enemy_breakable_window_put_effect(s, slot, 0x0680u, 0x0260u);
        enemy_breakable_window_restore_position(s);
    }
}

void enemy_breakable_window_sub_step_burst(MmxState *s) {
    if (dp_dec8(s, 0x36u) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x36u, 0x06u);
    enemy_breakable_window_spawn_effects_step(s);
    if (dp_inc8(s, 0x37u) == 0x08u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void enemy_breakable_window_sub_nop(MmxState *s) {
    (void)s;
}

void enemy_breakable_window_sub_explode_init(MmxState *s) {
    if (dp_dec8(s, 0x10u) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STEP, 0x04u);
    mmx_dp_w8(s, 0x10u, 0x06u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    enemy_patch_tiles_at(s, enemy_data_r8(s, 0xD1DCu), 0x0670u, 0x0230u);
    set_a8(s, 0x14u);
    camera_shake_x_start(s);
}

void enemy_breakable_window_sub_explode_step(MmxState *s) {
    if (dp_dec8(s, 0x10u) != 0u) {
        return;
    }
    uint8_t column = mmx_dp_r8(s, 0x35u);
    mmx_dp_w8(s, 0x10u, 0x06u);
    enemy_patch_tiles_at(s, enemy_data_r8(s, (uint16_t)(0xD1D4u + column)), enemy_data_r16(s, (uint16_t)(LEFT_COLUMNS + column * 2u)), 0x0230u);
    enemy_patch_tiles_at(s, enemy_data_r8(s, (uint16_t)(0xD1DDu + column)), enemy_data_r16(s, (uint16_t)(RIGHT_COLUMNS + column * 2u)), 0x0230u);
    if (dp_inc8(s, 0x35u) == 0x08u) {
        object_delete_keep_record(s);
    }
}

void enemy_breakable_window_sub_explode_nop(MmxState *s) {
    (void)s;
}

void enemy_breakable_window_spawn_enemy_gun_volt(MmxState *s) {
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x29u);
    mmx_wram_w8(s, slot + 0x0Bu, 0x80u);
    mmx_dp_w16(s, 0x33u, slot);
    enemy_place(s, slot, 0x0000u, 0xFFFAu);
    mmx_wram_w16(s, slot + 0x0Cu, 0x0000u);
}

void enemy_breakable_window_spawn_obj_1928_10(MmxState *s) {
    uint8_t window = get_a8(s);
    mmx_wram_w16(s, WRAM_SCRATCH, window);
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_breakable_window_init_effect(s, 0x13u, (window != 0u) ? 0x70u : 0x30u);
    enemy_breakable_window_save_position(s);
    uint16_t table = (mmx_wram_r16(s, WRAM_SCRATCH) != 0u) ? RIGHT_WINDOW_X : LEFT_WINDOW_X;
    enemy_breakable_window_put_effect(s, slot, (uint16_t)(enemy_data_r16(s, table) + 0x0008u), 0x025Cu);
    enemy_breakable_window_restore_position(s);
}

void enemy_breakable_window_spawn_effects_step(MmxState *s) {
    if (mmx_dp_r8(s, 0x37u) == 0x07u) {
        for (uint8_t window = 0u; window < 2u; window++) {
            if (mmx_wram_r8(s, (uint32_t)(WRAM_WINDOW_BROKEN + window)) == 0u) {
                wram_inc8(s, (uint32_t)(WRAM_WINDOW_BROKEN + window));
                set_a8(s, window);
                enemy_breakable_window_spawn_obj_1928_10(s);
            }
        }
        return;
    }
    for (uint16_t side = 2u; side-- > 0u;) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = enemy_breakable_window_init_effect(s, 0x12u, 0x30u);
        enemy_breakable_window_save_position(s);
        s->x = slot;
        s->y = side;
        enemy_breakable_window_load_effect_x(s);
        mmx_wram_w16(s, slot + 0x08u, 0x0260u);
        mmx_dp_w16(s, OBJ_Y_POS, 0x0260u);
        if (side == mmx_dp_r16(s, 0x38u)) {
            enemy_sound(s, 0x1Bu);
        }
        mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_SCRATCH));
        mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_SCRATCH + 2u));
    }
    dp_flip_bits(s, 0x38u, 0x01u);
}

void enemy_breakable_window_load_effect_x(MmxState *s) {
    uint16_t table = (s->y != 0u) ? RIGHT_COLUMNS : LEFT_COLUMNS;
    uint16_t x = (uint16_t)(enemy_data_r16(s, (uint16_t)(table + mmx_dp_r8(s, 0x37u) * 2u)) + 0x0010u);
    mmx_wram_w16(s, s->x + 0x05u, x);
    mmx_dp_w16(s, OBJ_X_POS, x);
}

void enemy_breakable_window_restore_position(MmxState *s) {
    enemy_sound(s, 0x1Bu);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_SCRATCH));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_SCRATCH + 2u));
}

void enemy_breakable_window_save_position(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
}

void enemy_breakable_window_check_child_alive(MmxState *s) {
    uint32_t child = mmx_dp_r16(s, 0x33u);
    if (child == 0u || (mmx_wram_r8(s, child + OBJ_HP) != 0x80u && mmx_wram_r8(s, child + OBJ_TYPE) == 0x29u)) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w8(s, 0x10u, 0x08u);
    mmx_dp_w16(s, 0x33u, 0x0000u);
}

void enemy_breakable_window_clear_child(MmxState *s) {
    uint32_t child = mmx_dp_r16(s, 0x33u);
    if (child == 0u) {
        return;
    }
    mmx_wram_w16(s, child, 0x0000u);
    mmx_wram_w16(s, child + 0x02u, 0x0000u);
    mmx_wram_w16(s, child + 0x0Eu, 0x0000u);
    mmx_dp_w16(s, 0x33u, 0x0000u);
}
