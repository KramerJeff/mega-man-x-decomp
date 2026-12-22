#include "mmx_routines.h"

#define TEXT_MESSAGE 0x1F32u
#define TEXT_CHAR_DELAY 0x1F33u
#define TEXT_SCROLL_STEP 0x1F34u
#define TEXT_CURSOR 0x1F35u
#define TEXT_DELAY_LEFT 0x1F36u
#define TEXT_SLOW_SCROLL 0x1F37u
#define TEXT_SCROLL_DRAWN 0x1F38u
#define TEXT_ROWS_LEFT 0x1F3Au
#define TEXT_SCENE_STEP 0x1F3Cu
#define TEXT_WAITING 0x1F3Du
#define TEXT_SCRIPT 0x68u
#define TEXT_ROW_ADDR 0x6Au
#define TEXT_COLUMN 0x6Cu
#define TEXT_ATTR 0x6Eu
#define TEXT_SOUND 0x6Fu
#define PAD_START 0x10u
#define CURSOR_TILE 0x2Bu
#define SPACE_TILE 0x20u
#define TILE_ROW 0x0020u

static uint16_t bg3_address(uint16_t offset) {
    return (uint16_t)((offset & 0x07FFu) | 0x0800u);
}

static uint16_t print_position(const MmxState *s) {
    return (uint16_t)(mmx_dp_r16(s, TEXT_ROW_ADDR) + mmx_dp_r16(s, TEXT_COLUMN));
}

static void add_wram(MmxState *s, uint32_t addr, uint8_t amount) {
    mmx_wram_w8(s, addr, (uint8_t)(mmx_wram_r8(s, addr) + amount));
}

static void queue_tile(MmxState *s, uint8_t tile, uint8_t attr) {
    uint32_t entry = WRAM_VRAM_INLINE_QUEUE + mmx_dp_r8(s, WRAM_VRAM_INLINE_QUEUE_SIZE);
    mmx_wram_w8(s, entry, 0x80u);
    mmx_wram_w16(s, entry + 1u, bg3_address((uint16_t)(print_position(s) + TILE_ROW)));
    mmx_wram_w8(s, entry + 3u, 0x02u);
    mmx_wram_w8(s, entry + 4u, tile);
    mmx_wram_w8(s, entry + 5u, attr);
    add_wram(s, WRAM_VRAM_INLINE_QUEUE_SIZE, 6u);
}

uint8_t player_pad_action_held(MmxState *s) {
    uint8_t held = (uint8_t)((mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA) | mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 1u)) & 0xF0u);
    s->a = (uint16_t)((s->a & 0xFF00u) | held);
    s->z = held == 0u;
    s->n = (held & 0x80u) != 0u;
    return held;
}

void vram_dma_load_wait(MmxState *s) {
    while (mmx_wram_r8(s, WRAM_VRAM_DMA_LOAD) >= 0x40u) {
        task_yield(s);
    }
}

uint8_t text_box_read_byte(MmxState *s) {
    uint8_t value = mmx_rom_r8(s, 0x84u, (uint16_t)(mmx_dp_r16(s, TEXT_SCRIPT) + (s->y & 0xFFu)));
    s->a = (uint16_t)((s->a & 0xFF00u) | value);
    s->y = (uint16_t)((s->y + 1u) & 0xFFu);
    s->db = 0x86u;
    return value;
}

static void draw_prompt(MmxState *s, uint8_t tile) {
    mmx_dp_w8(s, 0x00u, tile);
    mmx_dp_w8(s, 0x01u, 0x20u);
    queue_tile(s, tile, 0x20u);
}

void text_box_prompt_hide(MmxState *s) {
    draw_prompt(s, 0x00u);
}

void text_box_prompt_show(MmxState *s) {
    draw_prompt(s, 0x25u);
}

void text_box_op_newline(MmxState *s) {
    uint32_t row = (uint32_t)mmx_dp_r16(s, TEXT_ROW_ADDR) + TILE_ROW;
    mmx_dp_w16(s, TEXT_ROW_ADDR, bg3_address((uint16_t)row));
    mmx_dp_w16(s, TEXT_COLUMN, 0u);
    mmx_dp_w16(s, TEXT_SCRIPT, (uint16_t)(mmx_dp_r16(s, TEXT_SCRIPT) + s->y + (row >> 16)));
    s->y = 0u;
}

void text_box_op_wait_button(MmxState *s) {
    add_wram(s, TEXT_WAITING, 1u);
    task_yield(s);
    while (player_pad_action_held(s) == 0u) {
        if (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x10u) {
            text_box_prompt_show(s);
        } else {
            text_box_prompt_hide(s);
        }
        task_yield(s);
    }
    mmx_wram_w8(s, TEXT_WAITING, 0u);
    text_box_prompt_hide(s);
}

void text_box_op_end(MmxState *s) {
    mmx_wram_w8(s, 0x0060u, 0u);
    mmx_wram_w8(s, TEXT_SCENE_STEP, 0u);
    mmx_wram_w8(s, TEXT_WAITING, 1u);
    task_exit(s);
}

void text_box_op_skip_cols(MmxState *s) {
    uint8_t count = text_box_read_byte(s);
    mmx_dp_w16(s, TEXT_COLUMN, (uint16_t)(mmx_dp_r16(s, TEXT_COLUMN) + count));
}

static void draw_two_tiles(MmxState *s, uint8_t top) {
    mmx_dp_w8(s, 0x00u, top);
    uint32_t entry = WRAM_VRAM_INLINE_QUEUE + mmx_dp_r8(s, WRAM_VRAM_INLINE_QUEUE_SIZE);
    uint16_t address = bg3_address(print_position(s));
    uint8_t attr = mmx_dp_r8(s, TEXT_ATTR);
    mmx_dp_w16(s, TEXT_COLUMN, (uint16_t)(mmx_dp_r16(s, TEXT_COLUMN) + 1u));
    mmx_wram_w8(s, entry, 0x81u);
    mmx_wram_w16(s, entry + 1u, address);
    mmx_wram_w8(s, entry + 3u, 0x02u);
    mmx_wram_w8(s, entry + 4u, top);
    mmx_wram_w8(s, entry + 5u, attr);
    mmx_wram_w8(s, entry + 6u, 0x81u);
    mmx_wram_w16(s, entry + 7u, bg3_address((uint16_t)(address + TILE_ROW)));
    mmx_wram_w8(s, entry + 9u, 0x02u);
    mmx_wram_w8(s, entry + 10u, text_box_read_byte(s));
    mmx_wram_w8(s, entry + 11u, attr);
    add_wram(s, WRAM_VRAM_INLINE_QUEUE_SIZE, 12u);
}

void text_box_op_draw_tile_49(MmxState *s) {
    draw_two_tiles(s, 0x49u);
}

void text_box_op_draw_tile_47(MmxState *s) {
    draw_two_tiles(s, 0x47u);
}

static bool scroll_reached_row(MmxState *s) {
    if (mmx_wram_r8(s, TEXT_SLOW_SCROLL) != 0u && (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x07u) != 0u) {
        return false;
    }
    uint16_t scroll = (uint16_t)(mmx_dp_r16(s, WRAM_BG3_VSCROLL) + mmx_wram_r8(s, TEXT_SCROLL_STEP));
    mmx_dp_w16(s, WRAM_BG3_VSCROLL, scroll);
    mmx_dp_w16(s, 0x00u, (uint16_t)(scroll & 0xFFF8u));
    return (mmx_wram_r16(s, TEXT_SCROLL_DRAWN) & 0xFFF8u) != (scroll & 0xFFF8u);
}

static void queue_blank_row(MmxState *s) {
    uint16_t scroll = mmx_dp_r16(s, WRAM_BG3_VSCROLL);
    uint8_t size = mmx_dp_r8(s, WRAM_VRAM_INLINE_QUEUE_SIZE);
    uint32_t entry = WRAM_VRAM_INLINE_QUEUE + size;
    mmx_wram_w16(s, TEXT_SCROLL_DRAWN, scroll);
    mmx_wram_w8(s, entry, 0x80u);
    mmx_wram_w16(s, entry + 1u, bg3_address((uint16_t)(((scroll + 0x00E0u) & 0xFFF8u) << 2)));
    mmx_wram_w8(s, entry + 3u, 0x40u);
    for (uint8_t column = 0u; column < 0x20u; column++) {
        mmx_wram_w16(s, WRAM_VRAM_INLINE_QUEUE + 4u + (uint8_t)(size + column * 2u), 0u);
    }
    mmx_dp_w16(s, 0x04u, 0u);
    add_wram(s, WRAM_VRAM_INLINE_QUEUE_SIZE, 0x44u);
}

void text_box_op_scroll_bg3(MmxState *s) {
    add_wram(s, TEXT_WAITING, 1u);
    mmx_wram_w8(s, TEXT_ROWS_LEFT, text_box_read_byte(s));
    do {
        while (!scroll_reached_row(s)) {
            task_yield(s);
        }
        queue_blank_row(s);
        task_yield(s);
        add_wram(s, TEXT_ROWS_LEFT, 0xFFu);
    } while (mmx_wram_r8(s, TEXT_ROWS_LEFT) != 0u);
    mmx_wram_w8(s, TEXT_WAITING, 0u);
    if (mmx_wram_r8(s, WRAM_ENDING_FLAG) == 0u) {
        task_yield(s);
    }
}

void text_box_op_sleep(MmxState *s) {
    add_wram(s, TEXT_WAITING, 1u);
    task_yield(s);
    bool skip = player_pad_action_held(s) != 0u;
    text_box_read_byte(s);
    if (!skip) {
        task_sleep(s);
    }
    mmx_wram_w8(s, TEXT_WAITING, 0u);
    mmx_wram_w8(s, TEXT_DELAY_LEFT, mmx_wram_r8(s, TEXT_CHAR_DELAY));
}

void text_box_op_set_attr(MmxState *s) {
    mmx_dp_w8(s, TEXT_SOUND, text_box_read_byte(s));
}

void text_box_op_set_pos(MmxState *s) {
    mmx_dp_w8(s, TEXT_ROW_ADDR, text_box_read_byte(s));
    mmx_dp_w8(s, TEXT_ROW_ADDR + 1u, text_box_read_byte(s));
    uint16_t scroll_rows = (uint16_t)((mmx_dp_r16(s, WRAM_BG3_VSCROLL) & 0x01F8u) << 2);
    mmx_dp_w16(s, TEXT_ROW_ADDR, (uint16_t)(scroll_rows + mmx_dp_r16(s, TEXT_ROW_ADDR)));
    mmx_dp_w16(s, TEXT_COLUMN, 0u);
}

void text_box_op_step_scene(MmxState *s) {
    add_wram(s, TEXT_SCENE_STEP, 1u);
    task_yield(s);
}

static void play_text_sound(MmxState *s) {
    uint16_t saved_y = s->y;
    if (mmx_wram_r8(s, TEXT_CURSOR) != 0u) {
        prng_next(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | ((s->a & 0x03u) + 0x81u));
    } else {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Bu);
    }
    apu_queue_sound(s);
    s->y = saved_y;
}

static void print_char(MmxState *s, uint8_t tile) {
    queue_tile(s, tile, mmx_dp_r8(s, TEXT_ATTR));
    mmx_dp_w16(s, TEXT_COLUMN, (uint16_t)(mmx_dp_r16(s, TEXT_COLUMN) + 1u));
    uint8_t size = mmx_dp_r8(s, WRAM_VRAM_INLINE_QUEUE_SIZE);
    if (mmx_wram_r8(s, TEXT_CURSOR) != 0u && mmx_wram_r8(s, WRAM_VRAM_INLINE_QUEUE - 2u + size) != SPACE_TILE) {
        queue_tile(s, CURSOR_TILE, mmx_dp_r8(s, TEXT_ATTR));
    }
    uint8_t delay = mmx_wram_r8(s, TEXT_DELAY_LEFT);
    if ((delay & 0x80u) == 0u) {
        mmx_wram_w8(s, TEXT_DELAY_LEFT, (uint8_t)(delay - 1u));
        if (delay != 1u) {
            return;
        }
    }
    if (mmx_dp_r8(s, TEXT_SOUND) != 0u) {
        if (mmx_wram_r8(s, WRAM_ENDING_FLAG) == 0u) {
            play_text_sound(s);
        }
        uint8_t frames = mmx_dp_r8(s, TEXT_SOUND);
        s->a = player_pad_action_held(s) != 0u ? 1u : frames;
        task_sleep(s);
    }
    bool fast = (mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 1u) & PAD_START) != 0u;
    mmx_wram_w8(s, TEXT_DELAY_LEFT, fast ? 0x08u : mmx_wram_r8(s, TEXT_CHAR_DELAY));
}

void text_box_task(MmxState *s) {
    static void (*const ops[])(MmxState *) = {
        text_box_op_newline,
        text_box_op_wait_button,
        text_box_op_end,
        text_box_op_skip_cols,
        text_box_op_draw_tile_49,
        text_box_op_draw_tile_47,
        text_box_op_scroll_bg3,
        text_box_op_sleep,
        text_box_op_set_attr,
        text_box_op_set_pos,
        text_box_op_step_scene,
    };
    s->m8 = true;
    s->x8 = true;
    vram_dma_load_wait(s);
    task_yield(s);
    mmx_dp_w8(s, WRAM_MAIN_SCREEN_LAYERS, (uint8_t)(mmx_dp_r8(s, WRAM_MAIN_SCREEN_LAYERS) | 0x04u));
    uint8_t message = (uint8_t)(mmx_wram_r8(s, TEXT_MESSAGE) & 0x3Fu);
    mmx_dp_w16(s, TEXT_SCRIPT, mmx_rom_r16(s, 0x84u, (uint16_t)(0xC890u + message * 2u)));
    mmx_dp_w16(s, TEXT_COLUMN, 0u);
    mmx_dp_w8(s, TEXT_ATTR, 0u);
    mmx_dp_w8(s, TEXT_SOUND, 1u);
    mmx_dp_w16(s, WRAM_BG3_HSCROLL, 0u);
    mmx_dp_w16(s, WRAM_BG3_VSCROLL, 0u);
    mmx_wram_w16(s, TEXT_SCROLL_DRAWN, 0u);
    mmx_wram_w8(s, TEXT_SCENE_STEP, 0u);
    mmx_wram_w8(s, TEXT_WAITING, 0u);
    s->y = 0u;
    mmx_wram_w8(s, TEXT_DELAY_LEFT, mmx_wram_r8(s, TEXT_CHAR_DELAY));
    for (;;) {
        uint8_t code = text_box_read_byte(s);
        if ((code & 0x80u) == 0u) {
            print_char(s, code);
        } else if (code & 0x40u) {
            mmx_dp_w8(s, TEXT_ATTR, (uint8_t)(((code << 2) & 0x1Cu) | ((mmx_wram_r8(s, TEXT_MESSAGE) & 0x40u) >> 1)));
        } else if ((code & 0x0Fu) < sizeof(ops) / sizeof(ops[0])) {
            ops[code & 0x0Fu](s);
        }
    }
}
