#include "mmx_routines.h"

#define OPTION_ROW 0xFF80u
#define OPTION_OLD_ROW 0xFF81u
#define OPTION_REPEAT_STATE 0xFF84u
#define OPTION_REPEAT_TIMER 0xFF85u
#define OPTION_SOUND_DELAY 0xFF86u

#define ROW_COUNT 0x0Au
#define ROW_STEREO 0x06u
#define ROW_TEXTS 0xBCDBu
#define BUTTON_LABELS 0xBCE5u
#define HEX_DIGITS 0xEE10u
#define STEREO_ON 0xF7u
#define STEREO_OFF 0xF8u
#define LABEL_LENGTH 6u

static void show_text(MmxState *s, uint8_t text) {
    s->a = text;
    text_print(s);
}

static uint8_t row_text(const MmxState *s, uint8_t row) {
    if (row == ROW_STEREO) {
        return mmx_wram_r8(s, WRAM_STEREO_COMMAND) == STEREO_ON ? 0x40u : 0x42u;
    }
    return mmx_rom_r8(s, s->db, (uint16_t)(ROW_TEXTS + row));
}

static bool confirm_pressed(const MmxState *s, uint8_t high_buttons) {
    return (mmx_dp_r8(s, WRAM_PAD1_PRESSED_HI) & high_buttons) != 0u || (mmx_dp_r8(s, WRAM_PAD1_PRESSED) & 0x80u) != 0u;
}

static uint8_t begin_label(MmxState *s, uint16_t vram, uint8_t size) {
    uint8_t at = mmx_dp_r8(s, WRAM_VRAM_INLINE_QUEUE_SIZE);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + at, 0x80u);
    mmx_wram_w16(s, WRAM_VRAM_INLINE_QUEUE + 1u + at, vram);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + 3u + at, size);
    mmx_dp_w8(s, WRAM_VRAM_INLINE_QUEUE_SIZE, (uint8_t)(at + 4u + size));
    return at;
}

static void label_character(MmxState *s, uint8_t at, uint8_t position, uint8_t tile) {
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + 4u + at + position * 2u, tile);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + 5u + at + position * 2u, 0x20u);
}

void option_draw_button_label(MmxState *s) {
    uint8_t button = (uint8_t)s->a;
    uint8_t label = 0u;
    while (label < 8u && (button & (0x80u >> label)) == 0u) {
        label++;
    }
    mmx_dp_w8(s, 0x00u, label);
    uint8_t at = begin_label(s, mmx_dp_r16(s, 0x10u), LABEL_LENGTH * 2u);
    for (uint8_t i = 0u; i < LABEL_LENGTH; i++) {
        label_character(s, at, i, mmx_rom_r8(s, s->db, (uint16_t)(BUTTON_LABELS + label * LABEL_LENGTH + i)));
    }
}

void option_draw_button_config(MmxState *s) {
    for (uint32_t i = 0; i < 6u; i++) {
        mmx_dp_w16(s, 0x10u, (uint16_t)(0x0953u + i * 0x20u));
        s->a = mmx_wram_r8(s, WRAM_BUTTON_CONFIG + i);
        option_draw_button_label(s);
    }
}

static void draw_number(MmxState *s, uint16_t vram, uint8_t value) {
    uint8_t at = begin_label(s, vram, 0x04u);
    label_character(s, at, 0u, mmx_rom_r8(s, s->db, (uint16_t)(HEX_DIGITS + (value >> 4))));
    label_character(s, at, 1u, mmx_rom_r8(s, s->db, (uint16_t)(HEX_DIGITS + (value & 0x0Fu))));
}

void option_draw_music_test(MmxState *s) {
    draw_number(s, 0x0AD3u, mmx_wram_r8(s, WRAM_MUSIC_TEST));
}

void option_draw_sound_test(MmxState *s) {
    draw_number(s, 0x0AF3u, mmx_wram_r8(s, WRAM_SOUND_TEST));
}

void option_mode_repeat_idle(MmxState *s) {
    if (mmx_dp_r8(s, WRAM_PAD1_HELD_HI) & 0x0Cu) {
        mmx_wram_w8(s, OPTION_REPEAT_STATE, 0x02u);
        mmx_wram_w8(s, OPTION_REPEAT_TIMER, 0x28u);
    }
}

void option_mode_repeat_hold(MmxState *s) {
    uint8_t held = mmx_dp_r8(s, WRAM_PAD1_HELD_HI);
    if ((held & mmx_dp_r8(s, WRAM_PAD1_PREV_HI) & 0x0Cu) == 0u) {
        mmx_wram_w8(s, OPTION_REPEAT_STATE, 0x00u);
        return;
    }
    uint8_t timer = (uint8_t)(mmx_wram_r8(s, OPTION_REPEAT_TIMER) - 1u);
    if (timer == 0u) {
        uint8_t row = mmx_wram_r8(s, OPTION_ROW);
        mmx_wram_w8(s, OPTION_ROW, (uint8_t)((held & 0x08u) ? row - 1u : row + 1u));
        timer = 0x04u;
    }
    mmx_wram_w8(s, OPTION_REPEAT_TIMER, timer);
}

void option_mode_repeat_up_down(MmxState *s) {
    if (mmx_wram_r8(s, OPTION_REPEAT_STATE) == 0x00u) {
        option_mode_repeat_idle(s);
    } else {
        option_mode_repeat_hold(s);
    }
}

static uint8_t chosen_button(const MmxState *s) {
    uint8_t low = mmx_dp_r8(s, WRAM_PAD1_PRESSED);
    uint8_t high = mmx_dp_r8(s, WRAM_PAD1_PRESSED_HI);
    uint8_t button = (uint8_t)(((low & 0xF0u) >> 2) | (high & 0xC0u) | ((high >> 4) & 0x03u));
    if (button != 0u || (high & 0x03u) == 0u) {
        return button;
    }
    bool left = (high & 0x02u) != 0u;
    uint8_t current = mmx_wram_r8(s, WRAM_BUTTON_CONFIG + mmx_wram_r8(s, OPTION_ROW));
    if (current == 0u) {
        return left ? 0x01u : 0x80u;
    }
    return (uint8_t)(left ? current << 1 : current >> 1);
}

static uint8_t highest_bit(uint8_t value) {
    uint8_t bit = 0x80u;
    while (bit != 0u && (value & bit) == 0u) {
        bit >>= 1;
    }
    return bit;
}

void option_mode_edit_button(MmxState *s) {
    uint8_t choice = chosen_button(s);
    uint32_t row = WRAM_BUTTON_CONFIG + mmx_wram_r8(s, OPTION_ROW);
    mmx_dp_w8(s, 0x00u, choice);
    if (choice != 0u || (mmx_dp_r8(s, WRAM_PAD1_PRESSED_HI) & 0x03u) != 0u) {
        uint8_t button = highest_bit(choice);
        mmx_dp_w8(s, 0x01u, button);
        for (int i = 5; button != 0u && i >= 0; i--) {
            if (mmx_wram_r8(s, WRAM_BUTTON_CONFIG + (uint32_t)i) == button) {
                mmx_wram_w8(s, WRAM_BUTTON_CONFIG + (uint32_t)i, mmx_wram_r8(s, row));
                break;
            }
        }
        mmx_wram_w8(s, row, button);
    }
    option_draw_button_config(s);
    task_yield(s);
}

void option_mode_toggle_stereo(MmxState *s) {
    if (mmx_dp_r8(s, WRAM_PAD1_PRESSED_HI) & 0x03u) {
        bool on = mmx_wram_r8(s, WRAM_STEREO_COMMAND) != STEREO_ON;
        show_text(s, on ? 0x41u : 0x43u);
        apu_queue_stop_all(s);
        task_yield(s);
        mmx_wram_w8(s, WRAM_STEREO_COMMAND, on ? STEREO_ON : STEREO_OFF);
        s->a = on ? STEREO_ON : STEREO_OFF;
        apu_queue_sound(s);
    }
    task_yield(s);
}

static void change_number(MmxState *s, uint32_t number, uint8_t last) {
    uint8_t pressed = mmx_dp_r8(s, WRAM_PAD1_PRESSED_HI);
    uint8_t value = mmx_wram_r8(s, number);
    if (pressed & 0x02u) {
        mmx_wram_w8(s, number, value == 0u ? last : (uint8_t)(value - 1u));
    } else if (pressed & 0x01u) {
        mmx_wram_w8(s, number, value >= last ? 0u : (uint8_t)(value + 1u));
    }
}

void option_mode_music_test(MmxState *s) {
    change_number(s, WRAM_MUSIC_TEST, 0x20u);
    if (confirm_pressed(s, 0x40u)) {
        s->a = (uint16_t)(mmx_wram_r8(s, WRAM_MUSIC_TEST) + 0x10u);
        apu_play_song_long(s);
    }
    option_draw_music_test(s);
    task_yield(s);
}

void option_mode_sound_test(MmxState *s) {
    change_number(s, WRAM_SOUND_TEST, 0xA2u);
    if (mmx_wram_r8(s, OPTION_SOUND_DELAY) == 0u && confirm_pressed(s, 0x40u)) {
        s->a = 0x00F1u;
        apu_queue_sound(s);
        task_yield(s);
        uint8_t sound = mmx_wram_r8(s, WRAM_SOUND_TEST);
        s->a = sound == 0x00u || sound == 0x17u ? 0x01u : sound;
        apu_queue_sound_long(s);
        mmx_wram_w8(s, OPTION_SOUND_DELAY, 0x3Cu);
    }
    option_draw_sound_test(s);
    task_yield(s);
}

static bool option_mode_exit(MmxState *s) {
    if (!confirm_pressed(s, 0x50u)) {
        task_yield(s);
        return false;
    }
    s->y = 0x0004u;
    apu_queue_command_f6(s);
    s->a = 0x00F1u;
    apu_queue_sound(s);
    return true;
}

static void move_row(MmxState *s) {
    uint8_t pressed = mmx_dp_r8(s, WRAM_PAD1_PRESSED_HI);
    if (pressed & 0x04u) {
        mmx_wram_w8(s, OPTION_ROW, (uint8_t)(mmx_wram_r8(s, OPTION_ROW) + 1u));
    } else if (pressed & 0x08u) {
        mmx_wram_w8(s, OPTION_ROW, (uint8_t)(mmx_wram_r8(s, OPTION_ROW) - 1u));
    } else {
        option_mode_repeat_up_down(s);
    }
    uint8_t row = mmx_wram_r8(s, OPTION_ROW);
    if (row & 0x80u) {
        mmx_wram_w8(s, OPTION_ROW, ROW_COUNT - 1u);
    } else if (row >= ROW_COUNT) {
        mmx_wram_w8(s, OPTION_ROW, 0x00u);
    }
}

static bool run_row(MmxState *s, uint8_t row) {
    switch (row) {
        case 0x06u: option_mode_toggle_stereo(s); break;
        case 0x07u: option_mode_music_test(s); break;
        case 0x08u: option_mode_sound_test(s); break;
        case 0x09u: return option_mode_exit(s);
        default: option_mode_edit_button(s); break;
    }
    return false;
}

static void set_up_screen(MmxState *s) {
    screen_clear_and_yield(s);
    hdma_channels_clear(s);
    mmx_wram_w8(s, WRAM_MUSIC_TEST, 0x00u);
    mmx_wram_w8(s, WRAM_SOUND_TEST, 0x00u);
    mmx_wram_w8(s, OPTION_REPEAT_STATE, 0x00u);
    mmx_wram_w8(s, OPTION_REPEAT_TIMER, 0x00u);
    mmx_wram_w8(s, OPTION_SOUND_DELAY, 0x00u);
    init_bg_registers(s);
    show_text(s, 0x1Cu);
    for (uint8_t row = ROW_COUNT; row != 0u; row--) {
        show_text(s, mmx_rom_r8(s, s->db, (uint16_t)(ROW_TEXTS + row - 1u)));
    }
    mmx_dp_w8(s, WRAM_VRAM_CLEAR_MASK, (uint8_t)(mmx_dp_r8(s, WRAM_VRAM_CLEAR_MASK) | 0x07u));
    task_yield(s);
    option_draw_button_config(s);
    show_text(s, 0x20u);
    s->y = 0x004Eu;
    gfx_list_load_inline(s);
    task_yield(s);
    s->y = 0x0050u;
    gfx_list_load_inline(s);
    task_yield(s);
    s->y = 0x0132u;
    palette_load_set(s);
    s->x8 = true;
    option_draw_music_test(s);
    option_draw_sound_test(s);
    task_yield(s);
    show_text(s, row_text(s, ROW_STEREO));
    fade_in(s);
    mmx_wram_w8(s, OPTION_ROW, 0x00u);
}

void option_mode_screen(MmxState *s) {
    uint16_t saved_dp = s->dp;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    s->dp = 0x0000u;
    s->m8 = true;
    s->x8 = true;
    set_up_screen(s);
    for (bool done = false; !done;) {
        uint8_t old_row = mmx_wram_r8(s, OPTION_ROW);
        uint8_t delay = mmx_wram_r8(s, OPTION_SOUND_DELAY);
        mmx_wram_w8(s, OPTION_OLD_ROW, old_row);
        if (delay != 0u) {
            mmx_wram_w8(s, OPTION_SOUND_DELAY, (uint8_t)(delay - 1u));
        }
        move_row(s);
        uint8_t row = mmx_wram_r8(s, OPTION_ROW);
        if (row == old_row) {
            done = run_row(s, row);
        } else {
            show_text(s, row_text(s, old_row));
            show_text(s, (uint8_t)(row_text(s, row) + 1u));
            task_yield(s);
        }
    }
    s->dp = saved_dp;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
    fade_out(s);
}
