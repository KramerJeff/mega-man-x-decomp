#include <string.h>

#include "mmx_enemy.h"

#define SELECT_CURSOR_SLOT 0x0E68u
#define SELECT_MARKER_SLOT 0x1428u
#define SELECT_STATE 0x1E4Bu
#define SELECT_COLUMN 0x1E4Cu
#define SELECT_ROW 0x1E4Fu
#define SELECT_ANIM_HOLD 0x1E5Du
#define SCREEN 0x1E48u
#define SCREEN_STATE 0x01u
#define CHOSEN_STEP 0x02u
#define SCREEN_PAGE 0x03u
#define COLUMN 0x04u
#define ROW 0x07u
#define CURSOR_MOVED 0x0Au
#define SCREEN_TIMER 0x0Cu
#define BEATEN_CELLS 0x0Du
#define CENTER_MASK 0x0Eu
#define SCROLL_STEP 0x0Fu
#define SCROLL_CHANNELS 0x10u
#define OLD_PAGE 0x14u
#define LEVEL_CHOSEN 0x15u
#define TEXT_STATE 0x16u
#define TEXT_BOSS 0x17u
#define TEXT_CLEAR 0x18u
#define TEXT_TIMER 0x19u
#define TEXT_COLUMN 0x1Au
#define TEXT_ROW 0x1Bu
#define TEXT_POINTER 0x1Cu
#define SHOWN_LEVEL 0x1Du
#define SIGMA_OPEN 0x1Eu
#define OLD_COLUMN 0x22u
#define OLD_ROW 0x24u

#define PAGE_BOSSES 0x00u
#define PAGE_2 0x02u
#define PAGE_NAMES 0x04u
#define SIGMA_LEVEL 0x09u
#define HDMA_CHANNEL_SIZE 7u
#define SCROLL_TABLE 0x1D000u
#define SAVED_COLORS 0x1E000u
#define COLORS_SIZE 0x200u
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

static uint8_t select_data_r8(const MmxState *s, uint16_t table, uint8_t index) {
    return mmx_rom_r8(s, s->db, (uint16_t)(table + index));
}

static uint8_t cursor_cell(const MmxState *s) {
    return (uint8_t)((mmx_dp_r8(s, ROW) << 2) + mmx_dp_r8(s, COLUMN));
}

static void draw_rect(MmxState *s, uint8_t rect) {
    s->y = rect;
    vram_tilemap_rect_queue_long(s);
}

static void load_palette(MmxState *s, uint16_t set) {
    s->x8 = false;
    s->y = set;
    palette_load_set(s);
    s->m8 = true;
    s->x8 = true;
}

static void play_sound(MmxState *s, uint8_t sound) {
    s->a = sound;
    apu_queue_sound_long(s);
}

static void draw_picture(MmxState *s, uint8_t picture) {
    if (picture == 0x0Fu && (mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 9u) & 0x40u) != 0u) {
        picture = 0x13u;
    }
    draw_rect(s, (uint8_t)(picture << 1));
}

static bool timer_done(MmxState *s) {
    uint8_t timer = (uint8_t)(mmx_dp_r8(s, SCREEN_TIMER) - 1u);
    mmx_dp_w8(s, SCREEN_TIMER, timer);
    return timer == 0u;
}

static void next_step(MmxState *s, uint8_t field) {
    mmx_dp_w8(s, field, (uint8_t)(mmx_dp_r8(s, field) + 2u));
}

static uint8_t free_hdma_channel(const MmxState *s) {
    uint8_t channel = 0u;
    while (mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE + channel) != 0u) {
        channel = (uint8_t)(channel + HDMA_CHANNEL_SIZE);
    }
    return channel;
}

void stage_select_hdma_scroll_set(MmxState *s) {
    uint8_t step = (uint8_t)s->a;
    for (uint32_t i = 0; i < 14u; i++) {
        mmx_wram_w16(s, SCROLL_TABLE + 1u + i * 3u, (uint16_t)(0x9EA2u + step * 0x20u));
        mmx_wram_w16(s, SCROLL_TABLE + 0x101u + i * 3u, (uint16_t)(0x9FA2u + step * 0x10u));
    }
    s->m8 = true;
    s->x8 = true;
}

static void scroll_to_step(MmxState *s, uint8_t step) {
    s->a = step;
    stage_select_hdma_scroll_set(s);
}

void stage_select_hdma_channels_add(MmxState *s) {
    for (uint8_t i = 0u; i < 4u; i++) {
        uint8_t channel = free_hdma_channel(s);
        uint32_t entry = WRAM_HDMA_CHANNEL_TABLE + channel;
        mmx_dp_w8(s, (uint8_t)(SCROLL_CHANNELS + i), channel);
        mmx_wram_w8(s, entry, 0x01u);
        for (uint32_t byte = 0; byte < 6u; byte++) {
            mmx_wram_w8(s, entry + 1u + byte, mmx_rom_r8(s, 0x06u, (uint16_t)(0xA022u + i * 6u + byte)));
        }
    }
    for (uint32_t i = 0; i < 14u; i++) {
        mmx_wram_w8(s, SCROLL_TABLE + i * 3u, 0x90u);
        mmx_wram_w8(s, SCROLL_TABLE + 0x100u + i * 3u, 0x90u);
    }
    mmx_wram_w8(s, SCROLL_TABLE + 0x2Au, 0x00u);
    mmx_wram_w8(s, SCROLL_TABLE + 0x12Au, 0x00u);
}

void stage_select_hdma_table_build(MmxState *s) {
    uint8_t beaten = mmx_dp_r8(s, BEATEN_CELLS);
    uint8_t mask = mmx_dp_r8(s, CENTER_MASK);
    const struct {
        uint8_t lines;
        uint16_t table;
    } bands[] = {
        { 0x10u, 0x9BA3u },
        { 0x30u, (uint16_t)(0x9BA7u + ((beaten & 0x03u) << 2)) },
        { 0x30u, (uint16_t)(0x9BB7u + ((beaten & 0x0Cu) | mask)) },
        { 0x30u, (uint16_t)(0x9BB7u + (((beaten & 0x30u) >> 2) | mask)) },
        { 0x30u, (uint16_t)(0x9BA7u + ((beaten & 0xC0u) >> 4)) },
        { 0x10u, 0x9BA3u },
    };
    for (uint32_t i = 0; i < sizeof(bands) / sizeof(bands[0]); i++) {
        mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i * 3u, bands[i].lines);
        mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + i * 3u + 1u, bands[i].table);
    }
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + 18u, 0x0000u);
}

void stage_select_init_beaten_hdma(MmxState *s) {
    static const uint8_t entry[] = { 0x44u, 0x26u, 0xD2u, 0x0Au, 0x00u, 0x86u };
    uint8_t beaten = 0u;
    for (uint8_t level = 0u; level < 8u; level++) {
        if (mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 1u + level * 2u) & 0x40u) {
            beaten |= select_data_r8(s, 0x9B8Bu, level);
        }
    }
    mmx_dp_w8(s, BEATEN_CELLS, beaten);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x01u);
    for (uint32_t i = 0; i < sizeof(entry); i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 1u + i, entry[i]);
    }
    mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT, 0x00u);
    if (beaten == 0xFFu) {
        mmx_dp_w8(s, SIGMA_OPEN, (uint8_t)(mmx_dp_r8(s, SIGMA_OPEN) + 1u));
    }
}

void stage_select_init_windows(MmxState *s) {
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
    mmx_reg_w8(s, HW_W12SEL, 0x00u);
    mmx_reg_w8(s, HW_W34SEL, 0x00u);
    mmx_wram_w8(s, WRAM_W12SEL_SHADOW, 0x00u);
    mmx_wram_w8(s, WRAM_W34SEL_SHADOW, 0x00u);
    mmx_reg_w8(s, HW_WOBJSEL, 0xA0u);
    mmx_wram_w8(s, 0x00C8u, 0xA0u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x10u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x83u);
    mmx_wram_w8(s, WRAM_COLDATA_RED, 0x08u);
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x08u);
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x08u);
}

void stage_select_update_center_mask(MmxState *s) {
    uint8_t level = mmx_dp_r8(s, SHOWN_LEVEL);
    bool beaten = mmx_dp_r8(s, SCREEN_PAGE) == PAGE_BOSSES && level != SIGMA_LEVEL &&
        (select_data_r8(s, 0x9B8Bu, (uint8_t)(level - 1u)) & mmx_dp_r8(s, BEATEN_CELLS)) != 0u;
    mmx_dp_w8(s, CENTER_MASK, beaten ? 0x10u : 0x00u);
}

void stage_select_redraw_cursor(MmxState *s) {
    uint8_t page = (uint8_t)s->a;
    uint8_t old_page = mmx_dp_r8(s, SCREEN_PAGE);
    mmx_dp_w8(s, OLD_PAGE, old_page);
    draw_rect(s, (uint8_t)((old_page + 1u) << 1));
    mmx_dp_w8(s, SCREEN_PAGE, page);
    draw_rect(s, (uint8_t)(page << 1));
    mmx_dp_w8(s, TEXT_STATE, 0x00u);
}

static void load_graphics(MmxState *s, uint8_t list) {
    s->y = list;
    gfx_list_load_inline(s);
}

static void load_screen_graphics(MmxState *s) {
    static const uint8_t lists[] = { 0x2Eu, 0x40u, 0x42u, 0x20u };
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    s->a = mmx_wram_r8(s, SCREEN + SIGMA_OPEN) != 0u ? 0x29u : 0x20u;
    apu_play_song_long(s);
    for (size_t i = 0; i < sizeof(lists); i++) {
        load_graphics(s, lists[i]);
        task_yield(s);
    }
    load_graphics(s, 0x24u);
    s->y = 0x0068u;
    vram_dma_list_queue_long(s);
    task_yield(s);
    s->dp = saved_dp;
}

void stage_select_init(MmxState *s) {
    static const uint8_t cleared[] = {
        LEVEL_CHOSEN, SIGMA_OPEN, CENTER_MASK, TEXT_CLEAR, TEXT_STATE, TEXT_BOSS, SCREEN_PAGE, OLD_PAGE
    };
    mmx_dp_w8(s, SCREEN_STATE, 0x02u);
    for (size_t i = 0; i < sizeof(cleared); i++) {
        mmx_dp_w8(s, cleared[i], 0x00u);
    }
    mmx_dp_w8(s, SCROLL_STEP, 0x07u);
    stage_select_init_beaten_hdma(s);
    stage_select_init_windows(s);
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) == 0u) {
        mmx_wram_w8(s, WRAM_LEVEL_ID, 0x01u);
    }
    bool sigma_open = mmx_dp_r8(s, SIGMA_OPEN) != 0u;
    uint8_t level = sigma_open ? SIGMA_LEVEL : mmx_wram_r8(s, WRAM_LEVEL_ID);
    mmx_dp_w8(s, SHOWN_LEVEL, level);
    mmx_dp_w8(s, COLUMN, select_data_r8(s, 0x9B79u, (uint8_t)(level - 1u)));
    mmx_dp_w8(s, ROW, select_data_r8(s, 0x9B82u, (uint8_t)(level - 1u)));
    s->x = 0x0040u;
    s->y = 0x00CAu;
    palette_load_set_at(s);
    load_palette(s, 0x0018u);
    mmx_wram_w8(s, 0x1F11u, 0x04u);
    mmx_wram_w8(s, 0x1F12u, 0x04u);
    mmx_dp_w16(s, 0x05u, 0x0000u);
    mmx_dp_w16(s, 0x08u, 0x0000u);
    mmx_wram_w16(s, WRAM_CAMERA_Y, 0x0000u);
    mmx_wram_w16(s, WRAM_CAMERA_X, 0x0000u);
    load_screen_graphics(s);
    load_palette(s, 0x00CEu);
    draw_rect(s, 0x00u);
    draw_rect(s, 0x06u);
    task_yield(s);
    draw_rect(s, 0x0Au);
    stage_select_hdma_table_build(s);
    stage_select_hdma_channels_add(s);
    scroll_to_step(s, 0x07u);
    task_yield(s);
    stage_select_update_center_mask(s);
    if (sigma_open) {
        load_palette(s, 0x000Au);
        draw_rect(s, 0x0Cu);
        task_yield(s);
    }
    draw_picture(s, select_data_r8(s, 0x9BD7u, cursor_cell(s)));
    load_palette(s, (uint8_t)(select_data_r8(s, 0x9C07u, cursor_cell(s)) << 1));
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x0Fu);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x07u);
    mmx_dp_w8(s, SCREEN_TIMER, 0x03u);
}

void stage_select_state_open(MmxState *s) {
    stage_select_hdma_table_build(s);
    if (!timer_done(s)) {
        return;
    }
    mmx_dp_w8(s, SCREEN_TIMER, 0x03u);
    uint8_t step = mmx_dp_r8(s, SCROLL_STEP);
    if (step != 0u) {
        mmx_dp_w8(s, SCROLL_STEP, (uint8_t)(step - 1u));
        scroll_to_step(s, (uint8_t)(step - 1u));
        return;
    }
    mmx_dp_w8(s, SCREEN_STATE, 0x04u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    for (uint8_t i = 0u; i < 4u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + mmx_dp_r8(s, (uint8_t)(SCROLL_CHANNELS + i)), 0x00u);
    }
}

static bool on_edge(uint8_t position) {
    return position == 0u || position == 3u;
}

static uint8_t step_position(uint8_t position, bool forward, bool skip_center) {
    uint8_t next = (uint8_t)((forward ? position + 1u : position - 1u) & 0x03u);
    if (skip_center && next == (forward ? 2u : 1u)) {
        next = forward ? 3u : 0u;
    }
    return next;
}

void stage_select_move_cursor(MmxState *s) {
    uint8_t pressed = mmx_wram_r8(s, WRAM_PAD1_PRESSED_HI);
    uint8_t column = mmx_dp_r8(s, COLUMN);
    uint8_t row = mmx_dp_r8(s, ROW);
    if (pressed & 0x03u) {
        column = step_position(column, (pressed & 0x01u) != 0u, !on_edge(row));
        mmx_dp_w8(s, COLUMN, column);
    }
    if (pressed & 0x0Cu) {
        row = step_position(row, (pressed & 0x08u) == 0u, !on_edge(column));
        mmx_dp_w8(s, ROW, row);
    }
    if (column != mmx_dp_r8(s, OLD_COLUMN) || row != mmx_dp_r8(s, OLD_ROW)) {
        play_sound(s, 0x2Cu);
        mmx_dp_w8(s, CURSOR_MOVED, (uint8_t)(mmx_dp_r8(s, CURSOR_MOVED) + 1u));
        uint8_t level = select_data_r8(s, 0x9B93u, cursor_cell(s));
        bool hidden = level == SIGMA_LEVEL && mmx_dp_r8(s, SIGMA_OPEN) == 0u;
        if ((level & 0x80u) == 0u && !hidden) {
            mmx_dp_w8(s, SHOWN_LEVEL, level);
        }
    }
    stage_select_update_center_mask(s);
    stage_select_hdma_table_build(s);
}

void stage_select_set_level(MmxState *s) {
    mmx_wram_w8(s, WRAM_LEVEL_ID, (uint8_t)s->a);
    next_step(s, SCREEN_STATE);
    mmx_dp_w8(s, CHOSEN_STEP, 0x00u);
    mmx_dp_w8(s, LEVEL_CHOSEN, (uint8_t)(mmx_dp_r8(s, LEVEL_CHOSEN) + 1u));
}

static bool open_page(MmxState *s, uint8_t page) {
    if (mmx_dp_r8(s, SCREEN_PAGE) == page) {
        return false;
    }
    s->a = page;
    stage_select_redraw_cursor(s);
    task_yield(s);
    return true;
}

static void finish_page(MmxState *s) {
    play_sound(s, 0x27u);
    mmx_dp_w8(s, TEXT_CLEAR, (uint8_t)(mmx_dp_r8(s, TEXT_CLEAR) + 1u));
}

void stage_select_cell_0(MmxState *s) {
    if (open_page(s, PAGE_BOSSES)) {
        draw_rect(s, 0x14u);
        load_palette(s, 0x00CEu);
        finish_page(s);
        mmx_dp_w8(s, SHOWN_LEVEL, 0x01u);
    }
}

void stage_select_cell_3(MmxState *s) {
    if (open_page(s, PAGE_2)) {
        draw_rect(s, 0x10u);
        load_palette(s, 0x0190u);
        finish_page(s);
    }
}

void stage_select_cell_12(MmxState *s) {
    if (open_page(s, PAGE_NAMES)) {
        draw_rect(s, 0x12u);
        finish_page(s);
    }
}

void stage_select_pick_sigma_level(MmxState *s) {
    if (mmx_dp_r8(s, SIGMA_OPEN) != 0u) {
        s->a = (uint8_t)(mmx_wram_r8(s, WRAM_SIGMA_PROGRESS) + SIGMA_LEVEL);
        stage_select_set_level(s);
    }
}

void stage_select_cell_center(MmxState *s) {
    if (mmx_dp_r8(s, SCREEN_PAGE) != PAGE_BOSSES) {
        return;
    }
    s->a = mmx_dp_r8(s, SHOWN_LEVEL);
    if (s->a == SIGMA_LEVEL) {
        stage_select_pick_sigma_level(s);
    } else {
        stage_select_set_level(s);
    }
}

void stage_select_confirm(MmxState *s) {
    static const uint8_t levels[] = {
        0x00u, 0x01u, 0x08u, 0x00u, 0x03u, 0x00u, 0x00u, 0x04u, 0x05u, 0x00u, 0x00u, 0x07u, 0x00u, 0x06u, 0x02u, 0x00u
    };
    uint8_t cell = cursor_cell(s) & 0x0Fu;
    if (levels[cell] != 0u) {
        s->a = levels[cell];
        stage_select_set_level(s);
        return;
    }
    switch (cell) {
        case 0u: stage_select_cell_0(s); break;
        case 3u: stage_select_cell_3(s); break;
        case 12u: stage_select_cell_12(s); break;
        case 15u: stage_select_pick_sigma_level(s); break;
        default: stage_select_cell_center(s); break;
    }
}

static void start_boss_text(MmxState *s) {
    mmx_dp_w8(s, TEXT_CLEAR, (uint8_t)(mmx_dp_r8(s, TEXT_CLEAR) + 1u));
    mmx_dp_w8(s, TEXT_STATE, 0x00u);
    uint8_t level = select_data_r8(s, 0x9B93u, cursor_cell(s));
    if ((level & 0x80u) == 0u && level != SIGMA_LEVEL) {
        mmx_dp_w8(s, TEXT_BOSS, (uint8_t)(level - 1u));
        mmx_dp_w8(s, TEXT_STATE, 0x01u);
        mmx_dp_w8(s, TEXT_TIMER, 0x01u);
    }
}

void stage_select_show_boss_info(MmxState *s) {
    if (mmx_dp_r8(s, CURSOR_MOVED) == 0u) {
        return;
    }
    uint8_t page = mmx_dp_r8(s, SCREEN_PAGE);
    if (page == PAGE_NAMES) {
        start_boss_text(s);
    }
    mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(mmx_dp_r8(s, ROW) << 2));
    uint8_t picture = select_data_r8(s, 0x9BD7u, (uint8_t)((page << 3) + cursor_cell(s)));
    if (picture == 0x00u || (picture == 0x12u && mmx_dp_r8(s, SIGMA_OPEN) == 0u)) {
        return;
    }
    draw_picture(s, picture);
    if (page == PAGE_BOSSES) {
        uint8_t palette = select_data_r8(s, 0x9C07u, cursor_cell(s));
        if (palette != 0u) {
            load_palette(s, (uint8_t)(palette << 1));
        }
    }
}

void stage_select_state_input(MmxState *s) {
    mmx_dp_w8(s, CURSOR_MOVED, 0x00u);
    stage_select_move_cursor(s);
    if (mmx_wram_r8(s, WRAM_PAD1_PRESSED_HI) & 0xC0u) {
        stage_select_confirm(s);
    }
    stage_select_show_boss_info(s);
    stage_select_cursor_update(s);
}

void stage_select_chosen_init(MmxState *s) {
    mmx_dp_w8(s, CHOSEN_STEP, 0x02u);
    play_sound(s, 0x2Du);
    s->y = 0x0004u;
    apu_queue_command_f6(s);
    mmx_dp_w8(s, SCREEN_TIMER, 0x04u);
}

void stage_select_chosen_flash_white(MmxState *s) {
    if (!timer_done(s)) {
        return;
    }
    next_step(s, CHOSEN_STEP);
    mmx_dp_w8(s, SCREEN_TIMER, 0x01u);
    memcpy(&s->wram[SAVED_COLORS], &s->wram[WRAM_PALETTE_BUFFER], COLORS_SIZE);
    memset(&s->wram[WRAM_PALETTE_BUFFER], 0xFF, COLORS_SIZE);
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, 0x01u);
}

void stage_select_chosen_restore_palette(MmxState *s) {
    if (!timer_done(s)) {
        return;
    }
    next_step(s, CHOSEN_STEP);
    memcpy(&s->wram[WRAM_PALETTE_BUFFER], &s->wram[SAVED_COLORS], COLORS_SIZE);
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, 0x01u);
    mmx_dp_w8(s, SCREEN_TIMER, mmx_dp_r8(s, CHOSEN_STEP) < 0x12u ? 0x04u : 0x18u);
}

void stage_select_chosen_start_close(MmxState *s) {
    stage_select_hdma_table_build(s);
    if (!timer_done(s)) {
        return;
    }
    mmx_dp_w8(s, SCROLL_STEP, 0x00u);
    stage_select_hdma_channels_add(s);
    scroll_to_step(s, 0x00u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x07u);
    mmx_dp_w8(s, SCREEN_TIMER, 0x03u);
    next_step(s, CHOSEN_STEP);
}

void stage_select_chosen_close_step(MmxState *s) {
    stage_select_hdma_table_build(s);
    if (!timer_done(s)) {
        return;
    }
    mmx_dp_w8(s, SCREEN_TIMER, 0x03u);
    uint8_t step = mmx_dp_r8(s, SCROLL_STEP);
    if (step < 0x07u) {
        mmx_dp_w8(s, SCROLL_STEP, (uint8_t)(step + 1u));
        scroll_to_step(s, (uint8_t)(step + 1u));
        return;
    }
    mmx_wram_w8(s, WRAM_PLAY_SUBSTATE, (uint8_t)(mmx_wram_r8(s, WRAM_PLAY_SUBSTATE) + 2u));
    mmx_wram_w8(s, WRAM_PLAY_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAY_SUBSTEP, 0x00u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x00u);
}

void stage_select_state_chosen(MmxState *s) {
    stage_select_cursor_update(s);
    switch (mmx_dp_r8(s, CHOSEN_STEP)) {
        case 0x00u: stage_select_chosen_init(s); break;
        case 0x02u:
        case 0x06u:
        case 0x0Au:
        case 0x0Eu: stage_select_chosen_flash_white(s); break;
        case 0x04u:
        case 0x08u:
        case 0x0Cu:
        case 0x10u: stage_select_chosen_restore_palette(s); break;
        case 0x12u: stage_select_chosen_start_close(s); break;
        case 0x14u: stage_select_chosen_close_step(s); break;
        default: break;
    }
}

static void type_character(MmxState *s, uint8_t character) {
    uint8_t at = mmx_wram_r8(s, WRAM_VRAM_INLINE_QUEUE_SIZE);
    uint8_t column = mmx_dp_r8(s, TEXT_COLUMN);
    mmx_wram_w16(s, WRAM_SCRATCH, column);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + at, 0x80u);
    mmx_wram_w16(s, WRAM_VRAM_INLINE_QUEUE + 1u + at, (uint16_t)(0x0800u + (mmx_dp_r8(s, TEXT_ROW) << 5) + column));
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + 3u + at, 0x02u);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + 4u + at, character);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + 5u + at, 0x2Cu);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE_SIZE, (uint8_t)(at + 6u));
    mmx_dp_w8(s, TEXT_COLUMN, (uint8_t)(column + 1u));
    mmx_dp_w8(s, TEXT_TIMER, 0x03u);
}

void stage_select_type_boss_text(MmxState *s) {
    if (mmx_dp_r8(s, TEXT_CLEAR) != 0u) {
        uint16_t saved_dp = s->dp;
        s->dp = 0x0000u;
        s->a = 0x0036u;
        text_print(s);
        s->dp = saved_dp;
        mmx_dp_w8(s, TEXT_CLEAR, 0x00u);
        return;
    }
    uint8_t state = mmx_dp_r8(s, TEXT_STATE);
    if (state == 0u) {
        return;
    }
    if ((state & 0x80u) == 0u) {
        uint8_t boss = (uint8_t)(mmx_dp_r8(s, TEXT_BOSS) << 1);
        mmx_dp_w8(s, TEXT_STATE, 0x81u);
        mmx_dp_w8(s, TEXT_TIMER, 0x03u);
        mmx_dp_w16(s, TEXT_POINTER, mmx_rom_r16(s, s->db, (uint16_t)(0x9C17u + boss)));
        mmx_dp_w8(s, TEXT_ROW, 0x09u);
        mmx_dp_w8(s, TEXT_COLUMN, 0x0Bu);
    }
    uint8_t timer = (uint8_t)(mmx_dp_r8(s, TEXT_TIMER) - 1u);
    mmx_dp_w8(s, TEXT_TIMER, timer);
    if (timer != 0u) {
        return;
    }
    uint16_t pointer = mmx_dp_r16(s, TEXT_POINTER);
    uint8_t character = mmx_bus_r8(s, s->db, pointer);
    if (character == 0xFFu) {
        mmx_dp_w8(s, TEXT_TIMER, 0xFFu);
        return;
    }
    mmx_dp_w16(s, TEXT_POINTER, (uint16_t)(pointer + 1u));
    if (character == 0xFEu) {
        mmx_dp_w8(s, TEXT_ROW, (uint8_t)(mmx_dp_r8(s, TEXT_ROW) + 1u));
        mmx_dp_w8(s, TEXT_COLUMN, 0x0Bu);
        mmx_dp_w8(s, TEXT_TIMER, 0x02u);
        return;
    }
    type_character(s, character);
}

void stage_select_frame(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = SCREEN;
    mmx_dp_w8(s, OLD_COLUMN, mmx_dp_r8(s, COLUMN));
    mmx_dp_w8(s, OLD_ROW, mmx_dp_r8(s, ROW));
    switch (mmx_dp_r8(s, SCREEN_STATE)) {
        case 0x00u: stage_select_init(s); break;
        case 0x02u: stage_select_state_open(s); break;
        case 0x04u: stage_select_state_input(s); break;
        case 0x06u: stage_select_state_chosen(s); break;
        default: break;
    }
    stage_select_type_boss_text(s);
    s->dp = saved_dp;
    stage_select_marker_update(s);
    oam_build(s);
}
