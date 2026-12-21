#include "mmx_enemy.h"

#define WRAM_BG2_LIMIT_FLAG 0x1E9Au
#define WRAM_BG2_REDRAW 0x1E88u
#define CHILD_SLOT OBJ_SUB_STATE

static bool signed_below(uint16_t a, uint16_t b) {
    return ((a - b) & 0x8000u) != 0u;
}

void obj_1d08_type_0b(MmxState *s) {
    uint8_t param = mmx_dp_r8(s, OBJ_PARAM);
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        if ((param & 0x3Fu) <= mmx_wram_r8(s, WRAM_CHECKPOINT)) {
            object_delete(s);
            return;
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(param & 0x40u));
    }
    bool vertical = mmx_dp_r8(s, OBJ_SUB_STATE) != 0u;
    uint16_t own = mmx_dp_r16(s, vertical ? OBJ_Y_POS : OBJ_X_POS);
    uint16_t player = mmx_wram_r16(s, vertical ? WRAM_PLAYER_Y_POS : WRAM_PLAYER_X_POS);
    if ((own >= player) == ((param & 0x80u) != 0u)) {
        mmx_wram_w8(s, WRAM_CHECKPOINT, (uint8_t)(param & 0x3Fu));
        object_delete(s);
    } else if (enemy_left_area(s)) {
        object_delete(s);
    }
}

void obj_1d08_type_0d(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_X_SUB, 0x04u);
    }
    uint16_t player = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if (player >= 0x0C20u) {
        object_delete_keep_record(s);
        return;
    }
    if (player < 0x0B00u) {
        object_delete(s);
        return;
    }
    mmx_dp_w8(s, OBJ_X_POS, mmx_dp_r8(s, OBJ_X_SUB));
    obj_1d08_0d_check_player_y(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: obj_1d08_0d_state_init(s); break;
    case 0x02u: obj_1d08_0d_state_slide_dispatch(s); break;
    case 0x04u: obj_1d08_0d_state_nop(s); break;
    default: break;
    }
}

void obj_1d08_0d_state_init(MmxState *s) {
    mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, 0x02u);
    mmx_wram_w8(s, WRAM_BG2_LIMIT_FLAG, 0x00u);
    wram_inc8(s, WRAM_BG2_REDRAW);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
}

void obj_1d08_0d_state_slide_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: obj_1d08_0d_slide_start(s); break;
    case 0x02u: obj_1d08_0d_slide_step(s); break;
    case 0x04u: obj_1d08_0d_slide_finish(s); break;
    default: break;
    }
}

void obj_1d08_0d_slide_start(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0000u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, 0x0400u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, (uint8_t)(mmx_wram_r8(s, WRAM_MAIN_SCREEN_LAYERS) & 0xFDu));
    bg2_scroll_slide_in_long(s);
}

void obj_1d08_0d_state_nop(MmxState *s) {
    (void)s;
}

void obj_1d08_0d_slide_step(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
        mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0100u);
        bg2_scroll_slide_in_long(s);
    }
}

void obj_1d08_0d_slide_finish(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, (uint8_t)(mmx_wram_r8(s, WRAM_MAIN_SCREEN_LAYERS) | 0x02u));
        bg2_scroll_stop_long(s);
    }
}

void obj_1d08_0d_check_player_y(MmxState *s) {
    bool below = mmx_wram_r16(s, WRAM_PLAYER_Y_POS) >= enemy_data_r16(s, 0xE479u);
    uint8_t zone = below ? 0x02u : 0x00u;
    mmx_dp_w8(s, OBJ_X_SUB, zone);
    if (zone != mmx_dp_r8(s, OBJ_X_POS)) {
        enemy_set_sub(s, zone);
    }
}

void obj_1d08_type_1c(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: obj_1d08_1c_state_init(s); break;
    case 0x02u: obj_1d08_1c_state_spawn(s); break;
    default: break;
    }
    if (enemy_left_area(s)) {
        object_delete(s);
    }
}

void obj_1d08_1c_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(s, OBJ_TYPE, 0x1Cu);
}

static uint16_t obj_1d08_1c_pause(uint8_t param) {
    switch (param) {
    case 0x00u: return 0x00F0u;
    case 0x01u: return 0x00C0u;
    case 0x02u: return 0x00B8u;
    default: return 0x008Fu;
    }
}

void obj_1d08_1c_state_spawn(MmxState *s) {
    obj_1d08_1c_test_player_near(s);
    if (get_a8(s) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_TYPE, 0x2Au);
    enemy_table_collect_same_type(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x1Cu);
    if ((s->y & 0x00FFu) >= 0x08u || !enemy_timer16_done(s, OBJ_SUB_STATE)) {
        return;
    }
    mmx_dp_w16(s, OBJ_SUB_STATE, obj_1d08_1c_pause(mmx_dp_r8(s, OBJ_PARAM)));
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = enemy_spawn(s, 0x2Au);
        enemy_place(s, slot, 0x0000u, 0x0000u);
        mmx_wram_w8(s, slot + OBJ_PARAM, (enemy_random(s, 0x0002u) != 0u) ? 0x01u : 0x00u);
    }
}

void obj_1d08_1c_test_player_near(MmxState *s) {
    bool near_x = enemy_abs_diff(mmx_dp_r16(s, OBJ_X_POS), mmx_wram_r16(s, WRAM_PLAYER_X_POS)) < 0x0028u;
    bool near_y = enemy_abs_diff(mmx_dp_r16(s, OBJ_Y_POS), mmx_wram_r16(s, WRAM_PLAYER_Y_POS)) < 0x0028u;
    set_a8(s, (near_x || near_y) ? 0x01u : 0x00u);
}

static void obj_1d08_21_clear_child(MmxState *s, uint8_t param) {
    uint16_t slot = mmx_dp_r16(s, CHILD_SLOT);
    if (mmx_wram_r8(s, slot + (uint32_t)OBJ_TYPE) != 0x3Au || mmx_wram_r8(s, slot + (uint32_t)OBJ_PARAM) != param) {
        return;
    }
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x00u);
    mmx_wram_w16(s, slot + (uint32_t)OBJ_ACTIVE, 0x0000u);
    mmx_wram_w16(s, slot + (uint32_t)OBJ_SUB_STATE, 0x0000u);
    mmx_wram_w16(s, slot + (uint32_t)OBJ_SCREEN_FLAGS, 0x0000u);
}

static void obj_1d08_21_spawn_child(MmxState *s, uint8_t param, uint16_t x, uint16_t y) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x3Au);
    mmx_wram_w8(s, slot + OBJ_PARAM, param);
    mmx_wram_w16(s, slot + OBJ_X_POS, x);
    mmx_wram_w16(s, slot + OBJ_Y_POS, y);
    mmx_dp_w16(s, CHILD_SLOT, slot);
}

void obj_1d08_type_21(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PARAM) == 0x01u) {
        obj_list_1d08_collect_same_type(s);
        if ((s->y & 0x00FFu) != 0u) {
            object_delete_keep_record(s);
            return;
        }
    }
    mmx_dp_w8(s, OBJ_TYPE, 0x3Au);
    obj_list_1928_collect_same_type(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x21u);
    bool have_child = (s->y & 0x00FFu) != 0u;
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, have_child ? 0x01u : 0x00u);
    uint16_t player = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if (!signed_below(player, 0x0130u) && signed_below(player, 0x0B33u)) {
        if (!have_child) {
            mmx_dp_w16(s, CHILD_SLOT, 0x0000u);
            obj_1d08_21_spawn_child_00(s);
        }
        return;
    }
    obj_1d08_21_clear_child_00(s);
    if (!signed_below(player, 0x0D7Cu) && signed_below(player, 0x1BE2u)) {
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            mmx_dp_w16(s, CHILD_SLOT, 0x0000u);
            obj_1d08_21_spawn_child_04(s);
        }
        return;
    }
    obj_1d08_21_clear_child_04(s);
}

void obj_1d08_21_clear_child_00(MmxState *s) {
    obj_1d08_21_clear_child(s, 0x00u);
}

void obj_1d08_21_clear_child_04(MmxState *s) {
    obj_1d08_21_clear_child(s, 0x04u);
}

void obj_1d08_21_spawn_child_00(MmxState *s) {
    obj_1d08_21_spawn_child(s, 0x00u, 0x0145u, 0x03F7u);
}

void obj_1d08_21_spawn_child_04(MmxState *s) {
    obj_1d08_21_spawn_child(s, 0x04u, 0x0E00u, 0x03A9u);
}

void obj_1d08_type_22(MmxState *s) {
    uint16_t passed = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS));
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        if (mmx_dp_r16(s, OBJ_X_POS) < mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_STEP, 0xA6u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        return;
    }
    if ((passed & 0x8000u) != 0u) {
        return;
    }
    uint8_t reached = (uint8_t)((uint16_t)(passed << 1) >> 8);
    uint8_t stage = mmx_dp_r8(s, OBJ_SUB_STATE);
    if (((reached - stage) & 0x80u) != 0u) {
        return;
    }
    s->y = mmx_dp_r8(s, OBJ_STEP);
    palette_load_set(s);
    mmx_dp_w8(s, OBJ_STEP, (uint8_t)(mmx_dp_r8(s, OBJ_STEP) + 2u));
    if (stage == 0x09u) {
        object_delete_keep_record(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(stage + 1u));
}
