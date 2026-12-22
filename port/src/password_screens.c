#include <string.h>

#include "mmx_routines.h"

#define SCREEN 0x1E48u
#define SCREEN_ACTIVE 0x00u
#define SCREEN_STATE 0x01u
#define CURSOR_COLUMN 0x04u
#define CURSOR_ROW 0x07u
#define DIGITS 0x18u
#define DIGIT_COUNT 12u
#define ROW_END 0x03u

static uint16_t enter_page_zero(MmxState *s) {
    uint16_t dp = s->dp;
    s->dp = 0x0000u;
    return dp;
}

static void begin_screen(MmxState *s) {
    object_ram_clear(s);
    mmx_dp_w8(s, SCREEN_ACTIVE, (uint8_t)(mmx_dp_r8(s, SCREEN_ACTIVE) + 1u));
    mmx_dp_w8(s, SCREEN_STATE, 0x02u);
    mmx_wram_w8(s, 0x1F12u, 0x04u);
    mmx_wram_w8(s, 0x1F11u, 0x04u);
}

static void load_screen(MmxState *s) {
    static const uint8_t lists[] = { 0x48u, 0x4Au, 0x4Cu, 0x56u };
    s->a = 0x0028u;
    apu_play_song_long(s);
    uint16_t saved_dp = enter_page_zero(s);
    for (size_t i = 0; i < sizeof(lists); i++) {
        s->y = lists[i];
        gfx_list_load_inline(s);
        task_yield(s);
    }
    s->y = 0x00F8u;
    palette_load_set(s);
    s->y = 0x00ECu;
    s->x = 0x0040u;
    palette_load_set_at(s);
    s->dp = saved_dp;
}

static void fade_in_screen(MmxState *s) {
    uint16_t saved_dp = enter_page_zero(s);
    fade_in(s);
    s->dp = saved_dp;
    mmx_dp_w8(s, SCREEN_STATE, 0x04u);
}

static void fade_out_screen(MmxState *s) {
    s->y = 0x0004u;
    apu_queue_command_f6(s);
    uint16_t saved_dp = enter_page_zero(s);
    fade_out(s);
    mmx_dp_w8(s, WRAM_VRAM_CLEAR_MASK, (uint8_t)(mmx_dp_r8(s, WRAM_VRAM_CLEAR_MASK) | 0x07u));
    task_yield(s);
    s->dp = saved_dp;
}

static void draw_and_yield(MmxState *s) {
    s->dp = 0x0000u;
    oam_build(s);
    task_yield(s);
}

void password_entry_setup(MmxState *s) {
    begin_screen(s);
    load_screen(s);
    uint16_t saved_dp = enter_page_zero(s);
    s->a = 0x0035u;
    text_print(s);
    s->dp = saved_dp;
    mmx_dp_w8(s, CURSOR_COLUMN, 0x00u);
    mmx_dp_w8(s, CURSOR_ROW, 0x00u);
    memcpy(&s->wram[SCREEN + DIGITS], &s->wram[WRAM_LAST_PASSWORD], DIGIT_COUNT);
}

void password_entry_fade_in(MmxState *s) {
    fade_in_screen(s);
}

static void keep_cursor_on_grid(MmxState *s) {
    mmx_dp_w8(s, CURSOR_COLUMN, (uint8_t)(mmx_dp_r8(s, CURSOR_COLUMN) & 0x03u));
    uint8_t row = mmx_dp_r8(s, CURSOR_ROW);
    if (row > ROW_END) {
        mmx_dp_w8(s, CURSOR_ROW, ((row - 4u) & 0x80u) ? ROW_END : 0x00u);
    }
}

static void change_digit(MmxState *s, int step) {
    uint8_t digit = (uint8_t)(DIGITS + mmx_dp_r8(s, CURSOR_ROW) * 4u + mmx_dp_r8(s, CURSOR_COLUMN));
    mmx_dp_w8(s, digit, (uint8_t)((mmx_dp_r8(s, digit) + step) & 0x07));
}

void password_entry_input(MmxState *s) {
    password_cursor_move(s);
    keep_cursor_on_grid(s);
    uint8_t pressed = mmx_wram_r8(s, WRAM_PAD1_PRESSED_HI);
    bool on_end = mmx_dp_r8(s, CURSOR_ROW) >= ROW_END;
    bool finish = (pressed & 0x10u) != 0u || (on_end && (pressed & 0x40u) != 0u);
    if (!on_end && (pressed & 0xC0u) != 0u) {
        change_digit(s, (pressed & 0x80u) ? -1 : 1);
    }
    if (!finish) {
        return;
    }
    password_decode(s);
    if (s->z) {
        memcpy(&s->wram[WRAM_LAST_PASSWORD], &s->wram[SCREEN + DIGITS], DIGIT_COUNT);
        mmx_dp_w8(s, SCREEN_STATE, 0x06u);
    }
}

void password_entry_close(MmxState *s) {
    fade_out_screen(s);
    object_ram_clear(s);
}

void password_entry_screen(MmxState *s) {
    uint16_t saved_dp = s->dp;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    s->m8 = true;
    s->x8 = true;
    bool active;
    do {
        s->dp = SCREEN;
        switch (mmx_dp_r8(s, SCREEN_STATE)) {
            case 0x00u: password_entry_setup(s); break;
            case 0x02u: password_entry_fade_in(s); break;
            case 0x04u: password_entry_input(s); break;
            case 0x06u: password_entry_close(s); break;
            default: break;
        }
        password_digits_to_codes(s);
        active = mmx_dp_r8(s, SCREEN_ACTIVE) != 0u;
        if (active) {
            password_items_update_all(s);
            password_cursor_update(s);
            password_digits_update_all(s);
        }
        draw_and_yield(s);
    } while (active);
    s->dp = saved_dp;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void password_display_setup(MmxState *s) {
    begin_screen(s);
    mmx_dp_w8(s, CURSOR_ROW, 0x03u);
    mmx_dp_w8(s, CURSOR_COLUMN, 0x03u);
    password_encode(s);
    load_screen(s);
}

void password_display_fade_in(MmxState *s) {
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x00u);
    fade_in_screen(s);
}

void password_display_wait_button(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PAD1_HELD_HI) & 0xD0u) != 0u || (mmx_wram_r8(s, WRAM_PAD1_HELD) & 0xC0u) != 0u) {
        mmx_dp_w8(s, SCREEN_STATE, 0x06u);
    }
}

void password_display_close(MmxState *s) {
    fade_out_screen(s);
    memset(&s->wram[SCREEN], 0, 4u);
}

void password_display_screen(MmxState *s) {
    uint16_t saved_dp = s->dp;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    bool active;
    do {
        s->m8 = true;
        s->x8 = true;
        s->dp = SCREEN;
        switch (mmx_dp_r8(s, SCREEN_STATE)) {
            case 0x00u: password_display_setup(s); break;
            case 0x02u: password_display_fade_in(s); break;
            case 0x04u: password_display_wait_button(s); break;
            case 0x06u: password_display_close(s); break;
            default: break;
        }
        active = mmx_dp_r8(s, SCREEN_ACTIVE) != 0u;
        s->dp = 0x0000u;
        if (active) {
            password_items_update_all(s);
            password_digits_update_all(s);
        }
        draw_and_yield(s);
    } while (active);
    s->dp = saved_dp;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}
