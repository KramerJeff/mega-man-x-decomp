#include "mmx_enemy.h"

#define SELECT_CURSOR_SLOT 0x0E68u
#define SELECT_MARKER_SLOT 0x1428u
#define SELECT_STATE 0x1E4Bu
#define SELECT_COLUMN 0x1E4Cu
#define SELECT_ROW 0x1E4Fu
#define SELECT_ANIM_HOLD 0x1E5Du
#define SELECT_CENTER_X 0x80u
#define SELECT_CENTER_Y 0x70u

static void set_low_position(MmxState *s, uint8_t x, uint8_t y) {
    mmx_dp_w8(s, OBJ_X_POS, x);
    mmx_dp_w8(s, OBJ_Y_POS, y);
}

static void set_up_sprite(MmxState *s, uint8_t anim) {
    mmx_dp_w8(s, OBJ_ATTR, 0x38u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_X_POS + 1u, 0x00u);
    mmx_dp_w8(s, OBJ_Y_POS + 1u, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0x40u);
    enemy_anim_start(s, anim);
}

static bool within_center(uint8_t position, uint8_t center) {
    uint8_t distance = position > center ? (uint8_t)(position - center) : (uint8_t)(center - position);
    return distance < 0x20u;
}

static void place_cursor(MmxState *s) {
    uint8_t x = enemy_data_r8(s, (uint16_t)(0xA6B6u + mmx_wram_r8(s, SELECT_COLUMN)));
    uint8_t y = enemy_data_r8(s, (uint16_t)(0xA6BAu + mmx_wram_r8(s, SELECT_ROW)));
    if (within_center(x, SELECT_CENTER_X) && within_center(y, SELECT_CENTER_Y)) {
        set_low_position(s, SELECT_CENTER_X, SELECT_CENTER_Y);
        enemy_anim_start(s, 0x01u);
    } else {
        set_low_position(s, x, y);
        enemy_anim_start(s, 0x00u);
    }
}

void stage_select_cursor_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    set_up_sprite(s, 0x00u);
    place_cursor(s);
}

void stage_select_cursor_move(MmxState *s) {
    if (mmx_wram_r8(s, SELECT_COLUMN) != mmx_wram_r8(s, WRAM_CAMERA_PREV_X) ||
        mmx_wram_r8(s, SELECT_ROW) != mmx_wram_r8(s, WRAM_CAMERA_PREV_Y)) {
        place_cursor(s);
    }
}

void stage_select_cursor_update(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = SELECT_CURSOR_SLOT;
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        stage_select_cursor_init(s);
    } else {
        stage_select_cursor_move(s);
    }
    if (mmx_wram_r8(s, SELECT_ANIM_HOLD) == 0u || !enemy_anim_ended(s)) {
        object_anim_advance(s);
    }
    object_update_visibility(s);
    s->dp = saved_dp;
}

void stage_select_marker_update(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = SELECT_MARKER_SLOT;
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        set_up_sprite(s, 0x02u);
    }
    if (mmx_wram_r8(s, SELECT_STATE) == 0x02u) {
        uint8_t row = mmx_wram_r8(s, SELECT_ROW);
        uint8_t cell = (uint8_t)((row << 2) + mmx_wram_r8(s, SELECT_COLUMN) + ((row >> 6) & 1u));
        uint8_t level = enemy_data_r8(s, (uint16_t)(0xA6BEu + cell));
        if ((level & 0x80u) == 0u) {
            set_low_position(s, enemy_data_r8(s, (uint16_t)(0xA6CEu + level)), enemy_data_r8(s, (uint16_t)(0xA6D6u + level)));
            object_update_visibility(s);
        }
    }
    if (mmx_wram_r8(s, SELECT_ANIM_HOLD) == 0u || enemy_anim_ended(s)) {
        object_anim_advance(s);
    }
    s->dp = saved_dp;
}
