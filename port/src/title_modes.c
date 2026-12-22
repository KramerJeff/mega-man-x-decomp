#include <string.h>

#include "mmx_scene.h"

#define STEP_TIMER 0x00D7u
#define FLASH_LEVEL 0x00D9u
#define SOURCE_COUNT 0x00DBu
#define DARKEN_AMOUNT 0x00E1u
#define DEMO_RECORD 0x18406u
#define DEMO_LEVEL 0x1840Bu
#define DEMO_CHECKPOINT 0x1840Cu
#define LINE_SCROLL 0x1D000u
#define LINE_SCROLL_SHOWN 0x1D200u
#define LINE_SCROLL_SIZE 0x01C0u
#define LAYER_1_PAGE 0x0BA8u
#define LAYER_2_PAGE 0x0E68u
#define LAYER_SPEED 0x02u
#define LAYER_DARKNESS 0x03u
#define LAYER_X 0x04u
#define LAYER_Y 0x07u
#define LAYER_SCROLL 0x0Fu
#define LAYER_TIMER 0x10u
#define LAYER_STAYS 0x11u
#define LAYER_X_SPEED 0x1Au
#define LAYER_Y_SPEED 0x1Cu
#define LAYER_Y_ACCEL 0x1Eu
#define LAYER_DONE 0x0Au
#define PLAYER_SLOT_SIZE 0x90u

static void clear_mode(MmxState *s, uint8_t mode) {
    mmx_wram_w8(s, WRAM_GAME_MODE, mode);
    mmx_wram_w8(s, WRAM_GAME_SUBMODE, 0x00u);
    mmx_wram_w8(s, WRAM_GAME_MODE_STEP, 0x00u);
    mmx_wram_w8(s, 0x003Bu, 0x00u);
    mmx_wram_w8(s, 0x003Cu, 0x00u);
}

static void next_step(MmxState *s, uint8_t step) {
    mmx_wram_w8(s, WRAM_GAME_MODE_STEP, step);
}

static void queue_sound(MmxState *s, uint8_t sound) {
    s->a = sound;
    apu_queue_sound(s);
}

static void fade_music(MmxState *s, uint8_t speed) {
    s->y = speed;
    apu_queue_command_f6(s);
}

static void show_text(MmxState *s, uint8_t text) {
    s->a = text;
    text_print(s);
}

static void queue_dma_list(MmxState *s, uint8_t list) {
    s->y = list;
    vram_dma_list_queue(s);
}

static void line_scroll(MmxState *s, uint16_t at, uint16_t value) {
    mmx_wram_w16(s, LINE_SCROLL + at, value);
}

void palette_darken(MmxState *s) {
    static const uint8_t shifts[] = { 0u, 5u, 10u };
    uint16_t dp = scene_page_zero(s);
    uint8_t amount = mmx_dp_r8(s, DARKEN_AMOUNT);
    uint8_t at = (uint8_t)s->x;
    uint16_t parts[3] = { 0u };
    for (uint32_t i = 0; i < 16u; i++) {
        uint16_t color = mmx_wram_r16(s, WRAM_PALETTE_BUFFER + at);
        for (uint32_t part = 0; part < 3u; part++) {
            uint16_t level = (uint16_t)(color & (0x1Fu << shifts[part]));
            uint16_t less = (uint16_t)(level - (amount << shifts[part]));
            parts[part] = (less & 0x8000u) ? 0u : less;
        }
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + at, (uint16_t)(parts[0] | parts[1] | parts[2]));
        at = (uint8_t)(at + 2u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, amount);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(amount << 5));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, (uint16_t)(amount << 10));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, parts[0]);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, parts[1]);
    wram_inc8(s, WRAM_PALETTE_UPLOAD_FLAG);
    s->dp = dp;
}

static void darken(MmxState *s, uint8_t at, uint8_t amount) {
    mmx_wram_w8(s, DARKEN_AMOUNT, amount);
    s->x = at;
    palette_darken(s);
}

void title_layer_palette_load(MmxState *s) {
    bool second = mmx_dp_r8(s, LAYER_SCROLL) != 0u;
    scene_palette_at(s, second ? 0x20u : 0x00u, 0x00C4u);
    darken(s, second ? 0x80u : 0x40u, mmx_dp_r8(s, LAYER_DARKNESS));
}

void title_screen_anim_init(MmxState *s) {
    mmx_dp_w8(s, SCENE_STATE, 0x02u);
    mmx_dp_w8(s, LAYER_DARKNESS, 0x1Fu);
    title_layer_palette_load(s);
    uint8_t scroll = mmx_dp_r8(s, LAYER_SCROLL);
    mmx_dp_w16(s, LAYER_X, 0x0000u);
    mmx_dp_w16(s, LAYER_Y, 0x0000u);
    mmx_dp_w16(s, LAYER_X + 1u, 0xFF80u);
    mmx_dp_w16(s, LAYER_Y + 1u, 0x0030u);
    mmx_wram_w16(s, WRAM_CAMERA_X + scroll, 0xFF80u);
    mmx_wram_w16(s, WRAM_CAMERA_Y + scroll, 0x0030u);
    uint8_t path = mmx_wram_r8(s, LAYER_1_PAGE);
    uint8_t speeds = (uint8_t)(path << 2);
    uint8_t accel = (uint8_t)(path << 1);
    mmx_dp_w16(s, LAYER_X_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0x887Cu + speeds)));
    mmx_dp_w16(s, LAYER_Y_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0x887Eu + speeds)));
    mmx_dp_w16(s, LAYER_Y_ACCEL, mmx_rom_r16(s, s->db, (uint16_t)(0x8890u + accel)));
    mmx_dp_w8(s, LAYER_SPEED, mmx_rom_r8(s, s->db, (uint16_t)(0x889Au + path)));
}

void title_screen_wait_logo(MmxState *s) {
    if (dp_dec8(s, LAYER_TIMER) == 0u) {
        mmx_dp_w8(s, SCENE_STATE, 0x04u);
        dp_dec8(s, LAYER_DARKNESS);
        mmx_dp_w8(s, LAYER_TIMER, 0x01u);
    }
}

static bool brighten_layer(MmxState *s) {
    mmx_dp_w8(s, LAYER_TIMER, 0x01u);
    uint8_t darkness = (uint8_t)(mmx_dp_r8(s, LAYER_DARKNESS) - mmx_dp_r8(s, LAYER_SPEED));
    bool finished = (darkness & 0x80u) != 0u;
    mmx_dp_w8(s, LAYER_DARKNESS, finished ? 0u : darkness);
    return finished;
}

static void add_to_position(MmxState *s, uint8_t position, uint16_t speed, uint8_t sign) {
    uint32_t sum = (uint32_t)mmx_dp_r16(s, position) + speed;
    mmx_dp_w16(s, position, (uint16_t)sum);
    mmx_dp_w8(s, (uint8_t)(position + 2u), (uint8_t)(mmx_dp_r8(s, (uint8_t)(position + 2u)) + sign + (sum >> 16)));
}

static void move_layer(MmxState *s) {
    uint16_t speed = (uint16_t)(mmx_dp_r16(s, LAYER_Y_SPEED) + mmx_dp_r16(s, LAYER_Y_ACCEL));
    bool rising = (speed & 0x8000u) != 0u;
    speed = rising ? speed : 0u;
    mmx_wram_w16(s, WRAM_SCRATCH, rising ? 0xFFFFu : 0x0000u);
    mmx_dp_w16(s, LAYER_Y_SPEED, speed);
    add_to_position(s, LAYER_Y, speed, rising ? 0xFFu : 0x00u);
    add_to_position(s, LAYER_X, mmx_dp_r16(s, LAYER_X_SPEED), 0x00u);
    uint8_t scroll = mmx_dp_r8(s, LAYER_SCROLL);
    uint16_t x = mmx_dp_r16(s, LAYER_X + 1u);
    if ((x & 0x8000u) == 0u) {
        mmx_dp_w8(s, SCENE_STATE, 0x06u);
        mmx_dp_w16(s, LAYER_X + 1u, 0x0000u);
        mmx_dp_w16(s, LAYER_Y + 1u, 0x0000u);
        x = 0x0000u;
    }
    mmx_wram_w16(s, WRAM_CAMERA_Y + scroll, mmx_dp_r16(s, LAYER_Y + 1u));
    mmx_wram_w16(s, WRAM_CAMERA_X + scroll, x);
}

void title_screen_anim_move(MmxState *s) {
    if (dp_dec8(s, LAYER_TIMER) == 0u) {
        brighten_layer(s);
        title_layer_palette_load(s);
    }
    move_layer(s);
}

void title_screen_anim_fade_in(MmxState *s) {
    if (dp_dec8(s, LAYER_TIMER) != 0u) {
        move_layer(s);
        return;
    }
    if (brighten_layer(s)) {
        mmx_dp_w8(s, SCENE_STATE, mmx_dp_r8(s, LAYER_STAYS) != 0u ? LAYER_DONE : 0x08u);
    }
}

void title_screen_anim_fade_out(MmxState *s) {
    uint8_t darkness = (uint8_t)(mmx_dp_r8(s, LAYER_DARKNESS) + 2u);
    mmx_dp_w8(s, LAYER_DARKNESS, darkness);
    if (darkness >= 0x1Fu) {
        mmx_dp_w8(s, LAYER_TIMER, 0x01u);
        mmx_dp_w8(s, SCENE_STATE, 0x00u);
    }
    title_layer_palette_load(s);
}

void title_layer_update(MmxState *s) {
    switch (mmx_dp_r8(s, SCENE_STATE)) {
        case 0x00u: title_screen_anim_init(s); break;
        case 0x02u: title_screen_wait_logo(s); break;
        case 0x04u: title_screen_anim_move(s); break;
        case 0x06u: title_screen_anim_fade_in(s); break;
        case 0x08u: title_screen_anim_fade_out(s); break;
        default: break;
    }
}

void title_screen_tilemap_shift_palette(MmxState *s) {
    for (int at = 0x07FE; at >= 0; at -= 2) {
        uint32_t address = 0x10000u + (uint32_t)at;
        uint16_t tile = mmx_wram_r16(s, address);
        if (tile == 0u) {
            continue;
        }
        uint16_t palette = (uint16_t)((tile & 0x1C00u) + 0x0800u);
        mmx_wram_w16(s, WRAM_SCRATCH, tile);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, palette);
        mmx_wram_w16(s, address, (uint16_t)((tile & 0xE3FFu) | palette));
    }
}

void title_screen_build_hdma_vscroll(MmxState *s) {
    uint16_t bottom = mmx_wram_r16(s, WRAM_PLAYER_Y_SUB);
    uint16_t at = LINE_SCROLL_SIZE - 2u;
    uint16_t value = 0xFF10u;
    do {
        line_scroll(s, at, ++value);
        at = (uint16_t)(at - 2u);
    } while (((at - bottom) & 0x8000u) == 0u);
    int16_t gap = (int16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_SUB) - bottom);
    value = (uint16_t)((gap >> 1) - 1);
    do {
        line_scroll(s, at, ++value);
        at = (uint16_t)(at - 2u);
    } while ((at & 0x8000u) == 0u);
}

static void stretch_title(MmxState *s) {
    uint16_t repeat = mmx_wram_r16(s, WRAM_PLAYER_X_SUB);
    uint16_t middle = mmx_wram_r16(s, WRAM_PLAYER_Y_SUB);
    uint16_t left = repeat;
    uint16_t value = 0x0000u;
    for (uint16_t at = middle;;) {
        line_scroll(s, at, value);
        at = (uint16_t)(at + 2u);
        if (((at - LINE_SCROLL_SIZE) & 0x8000u) == 0u) {
            break;
        }
        left--;
        if (left & 0x8000u) {
            left = repeat;
        } else {
            value--;
        }
    }
    left = repeat;
    value = 0x0000u;
    for (uint16_t at = middle;;) {
        line_scroll(s, at, value);
        at = (uint16_t)(at - 2u);
        if (at & 0x8000u) {
            break;
        }
        left--;
        if (left & 0x8000u) {
            left = repeat;
        } else {
            value++;
        }
    }
    mmx_wram_w16(s, SOURCE_COUNT, left);
}

void title_gfx_load(MmxState *s) {
    scene_palette(s, 0x0012u);
    scene_palette(s, 0x002Eu);
    scene_graphics_and_yield(s, 0x26u);
    queue_dma_list(s, 0x12u);
    task_yield(s);
    scene_graphics_and_yield(s, 0x28u);
}

void title_screen_setup(MmxState *s) {
    next_step(s, 0x02u);
    mmx_reg_w8(s, HW_BGMODE, 0x01u);
    scene_clear_screen(s);
    task_yield(s);
    mmx_wram_w16(s, STEP_TIMER, 0x05A0u);
    mmx_wram_w16(s, WRAM_CAMERA_X, 0xFF80u);
    mmx_wram_w16(s, WRAM_BG2_HSCROLL, 0xFF80u);
    mmx_wram_w16(s, WRAM_CAMERA_Y, 0x0030u);
    mmx_wram_w16(s, WRAM_BG2_VSCROLL, 0x0030u);
    scene_graphics_and_yield(s, 0x20u);
    scene_graphics(s, 0x46u);
    scene_palette(s, 0x00CCu);
    task_yield(s);
    title_gfx_load(s);
    bg2_tilemap_clear_request(s);
    task_yield(s);
    title_screen_tilemap_shift_palette(s);
    queue_dma_list(s, 0x0Au);
    scene_palette(s, 0x00C4u);
    darken(s, 0x40u, 0x1Fu);
    scene_palette_at(s, 0x20u, 0x00C4u);
    darken(s, 0x80u, 0x1Fu);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x03u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x02u);
    task_yield(s);
    scene_color(s, 0x00u);
    scene_color_math(s, 0x02u, 0x43u);
    mmx_wram_w8(s, LAYER_1_PAGE + LAYER_TIMER, 0x01u);
    mmx_wram_w8(s, LAYER_2_PAGE + LAYER_TIMER, 0x14u);
    mmx_wram_w8(s, LAYER_1_PAGE + LAYER_SCROLL, 0x00u);
    mmx_wram_w8(s, LAYER_2_PAGE + LAYER_SCROLL, 0x04u);
    mmx_wram_w16(s, WRAM_PALETTE_BUFFER + 2u, 0x0000u);
    wram_inc8(s, WRAM_PALETTE_UPLOAD_FLAG);
    s->a = 0x001Fu;
    apu_play_song(s);
    fade_in(s);
}

void title_screen_slide_in(MmxState *s) {
    static const uint16_t starts[] = { 0x0588u, 0x056Bu, 0x054Cu, 0x0531u };
    uint16_t timer = (uint16_t)(mmx_wram_r16(s, STEP_TIMER) - 1u);
    uint8_t path = 0u;
    while (path < 4u && timer < starts[path]) {
        path++;
    }
    mmx_wram_w16(s, STEP_TIMER, timer);
    if (timer == 0x0530u) {
        mmx_wram_w16(s, LAYER_1_PAGE + LAYER_STAYS, (uint16_t)(mmx_wram_r16(s, LAYER_1_PAGE + LAYER_STAYS) + 1u));
        mmx_wram_w16(s, LAYER_2_PAGE + LAYER_STAYS, (uint16_t)(mmx_wram_r16(s, LAYER_2_PAGE + LAYER_STAYS) + 1u));
    }
    mmx_wram_w8(s, LAYER_1_PAGE, path);
    s->dp = LAYER_1_PAGE;
    title_layer_update(s);
    s->dp = LAYER_2_PAGE;
    title_layer_update(s);
    s->dp = 0x0000u;
    if (mmx_wram_r8(s, LAYER_1_PAGE + SCENE_STATE) == LAYER_DONE && mmx_wram_r8(s, LAYER_2_PAGE + SCENE_STATE) == LAYER_DONE) {
        next_step(s, 0x04u);
    }
}

void title_screen_hdma_setup(MmxState *s) {
    next_step(s, 0x06u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x03u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
    scene_color_math(s, 0x00u, 0x00u);
    scene_palette(s, 0x002Eu);
    mmx_wram_w16(s, WRAM_BG2_HSCROLL, 0x0100u);
    mmx_wram_w16(s, WRAM_BG2_VSCROLL, 0x0000u);
    mmx_wram_w16(s, WRAM_PLAYER_Y_SUB, 0x0002u);
    mmx_wram_w16(s, WRAM_PLAYER_X_SUB, 0x0002u);
    for (uint16_t i = 0u; i < 7u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0x889Fu + i)));
    }
    for (uint16_t i = 0u; i < 10u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, mmx_rom_r8(s, 0x06u, (uint16_t)(0x88A6u + i)));
    }
    mmx_wram_w8(s, STEP_TIMER, 0x01u);
    title_screen_build_hdma_vscroll(s);
    queue_dma_list(s, 0x12u);
}

void title_screen_grow(MmxState *s) {
    if (dp_dec8(s, STEP_TIMER) != 0u) {
        return;
    }
    mmx_wram_w8(s, STEP_TIMER, 0x01u);
    uint16_t bottom = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_SUB) + 4u);
    uint16_t top = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_SUB) + 2u);
    mmx_wram_w16(s, WRAM_PLAYER_Y_SUB, bottom > LINE_SCROLL_SIZE ? LINE_SCROLL_SIZE : bottom);
    mmx_wram_w16(s, WRAM_PLAYER_X_SUB, top);
    if (top > LINE_SCROLL_SIZE) {
        next_step(s, 0x08u);
        mmx_wram_w8(s, WRAM_BG2_HSCROLL + 1u, 0x00u);
        return;
    }
    title_screen_build_hdma_vscroll(s);
}

void title_screen_shrink_setup(MmxState *s) {
    next_step(s, 0x0Au);
    mmx_wram_w16(s, WRAM_PLAYER_X_SUB, 0x00A0u);
    mmx_wram_w16(s, WRAM_PLAYER_Y_SUB, 0x0080u);
    stretch_title(s);
}

void title_screen_shrink(MmxState *s) {
    uint16_t repeat = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_SUB) - 8u);
    mmx_wram_w16(s, WRAM_PLAYER_X_SUB, repeat);
    if (repeat & 0x8000u) {
        next_step(s, 0x0Cu);
        queue_sound(s, 0x2Du);
        return;
    }
    stretch_title(s);
}

static void set_flash(MmxState *s, uint8_t level) {
    mmx_wram_w8(s, FLASH_LEVEL, level);
    mmx_reg_w8(s, HW_COLDATA, level);
}

void title_flash_setup(MmxState *s) {
    next_step(s, 0x0Eu);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x03u);
    set_flash(s, 0xE0u);
    scene_color_math(s, 0x00u, 0x27u);
}

void title_flash_brighten(MmxState *s) {
    uint8_t level = (uint8_t)((mmx_wram_r8(s, FLASH_LEVEL) + 1u) | 0xE0u);
    mmx_wram_w8(s, FLASH_LEVEL, level);
    if (level == 0xFFu) {
        next_step(s, 0x10u);
        mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x07u);
        scene_palette(s, 0x0012u);
        show_text(s, 0x01u);
    }
    set_flash(s, level);
}

void title_flash_darken(MmxState *s) {
    uint8_t level = (uint8_t)(mmx_wram_r8(s, FLASH_LEVEL) - 1u);
    if (level == 0xE0u) {
        next_step(s, 0x16u);
        mmx_wram_w16(s, STEP_TIMER, 0x0438u);
    }
    set_flash(s, level);
}

static void load_demo(MmxState *s) {
    uint16_t source = mmx_rom_r16(s, 0x06u, 0x8878u);
    uint16_t last = mmx_rom_r16(s, 0x06u, 0x887Au);
    for (uint32_t i = 0; i <= last; i++) {
        mmx_wram_w8(s, DEMO_RECORD + i, mmx_bus_r8(s, 0x8Cu, (uint16_t)(source + i)));
    }
    uint8_t next = (uint8_t)(mmx_wram_r8(s, WRAM_DEMO_INDEX) + 1u);
    mmx_wram_w8(s, WRAM_DEMO_INDEX, next < 0x02u ? next : 0x00u);
}

void title_screen_wait_for_demo(MmxState *s) {
    uint16_t timer = (uint16_t)(mmx_wram_r16(s, STEP_TIMER) - 1u);
    mmx_wram_w16(s, STEP_TIMER, timer);
    if (timer != 0u) {
        return;
    }
    mmx_wram_w8(s, WRAM_GAME_SUBMODE, 0x06u);
    next_step(s, 0x00u);
    apu_queue_stop_all(s);
    fade_out(s);
    load_demo(s);
    uint8_t level = mmx_wram_r8(s, DEMO_LEVEL);
    mmx_wram_w8(s, WRAM_LEVEL_ID, level);
    scene_graphics(s, (uint8_t)((level << 1) + 4u));
}

void attract_title_screen(MmxState *s) {
    switch (mmx_wram_r8(s, WRAM_GAME_MODE_STEP)) {
        case 0x00u: title_screen_setup(s); break;
        case 0x02u: title_screen_slide_in(s); break;
        case 0x04u: title_screen_hdma_setup(s); break;
        case 0x06u: title_screen_grow(s); break;
        case 0x08u: title_screen_shrink_setup(s); break;
        case 0x0Au: title_screen_shrink(s); break;
        case 0x0Cu: title_flash_setup(s); break;
        case 0x0Eu: title_flash_brighten(s); break;
        case 0x10u: title_flash_darken(s); break;
        case 0x16u: title_screen_wait_for_demo(s); break;
        default: break;
    }
    memcpy(&s->wram[LINE_SCROLL_SHOWN], &s->wram[LINE_SCROLL], LINE_SCROLL_SIZE);
    s->y = (LINE_SCROLL_SHOWN + LINE_SCROLL_SIZE) & 0x00FFu;
    s->m8 = true;
    s->x8 = true;
}

void demo_start(MmxState *s) {
    if (mmx_wram_r8(s, 0x003Cu) == 0u) {
        wram_inc8(s, 0x003Cu);
        if (mmx_wram_r8(s, 0x1F82u) == 0u) {
            stage_object_records_clear(s);
        }
        stage_load_at_checkpoint(s);
        stage_scroll_in_start(s);
        return;
    }
    if (!stage_scroll_in_step(s)) {
        return;
    }
    mmx_wram_w8(s, 0x003Bu, 0x02u);
    fade_in_task_start(s);
}

static void demo_exit(MmxState *s) {
    clear_mode(s, mmx_wram_r8(s, WRAM_GAME_MODE));
    s->x = 0x0030u;
    task_kill(s);
    s->x = 0x0040u;
    task_kill(s);
    fade_out(s);
}

void demo_play(MmxState *s) {
    mmx_wram_w8(s, 0x1E08u, 0x01u);
    wram_inc8(s, WRAM_FRAME_COUNTER_EFFECTIVE);
    demo_pad_update(s);
    uint8_t request = mmx_wram_r8(s, WRAM_PAUSE_REQUEST);
    if (request & 0x80u) {
        stage_unpause(s);
        s->x = 0x0001u;
        s->y = 0x0002u;
        fade_in_steps(s);
        return;
    }
    if (request != 0u) {
        pause_menu_frame(s);
        return;
    }
    prng_next(s);
    objects_update_all(s);
    stage_objects_spawn_scroll(s);
    stage_check_pause(s);
    oam_build(s);
    if (mmx_wram_r8(s, WRAM_DEMO_STATE) != 0x04u) {
        if (mmx_wram_r8(s, WRAM_STAGE_EXIT) & 0x80u) {
            demo_exit(s);
            return;
        }
        if (mmx_wram_r8(s, WRAM_PLAYER_HEALTH) != 0u) {
            return;
        }
    }
    mmx_wram_w8(s, 0x003Bu, 0x04u);
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA + 2u, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA + 4u, 0x00u);
}

void demo_finish(MmxState *s) {
    wram_inc8(s, WRAM_FRAME_COUNTER_EFFECTIVE);
    objects_update_all(s);
    stage_objects_spawn_scroll(s);
    oam_build(s);
    if (mmx_wram_r8(s, WRAM_DEMO_STATE) == 0x04u || mmx_wram_r8(s, 0x1F0Bu) != 0u) {
        demo_exit(s);
    }
}

void attract_demo(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_GAME_MODE_STEP) == 0u) {
        next_step(s, 0x02u);
        mmx_wram_w8(s, WRAM_UPGRADE_FLAGS, 0x00u);
        mmx_wram_w8(s, WRAM_MAX_HEALTH, 0x0Au);
        mmx_wram_w8(s, WRAM_DEMO_STATE, 0x00u);
        mmx_wram_w8(s, WRAM_CHECKPOINT, mmx_wram_r8(s, DEMO_CHECKPOINT));
        scene_solid_tiles(s);
        scene_clear_screen(s);
        return;
    }
    switch (mmx_wram_r8(s, 0x003Bu)) {
        case 0x00u: demo_start(s); break;
        case 0x02u: demo_play(s); break;
        case 0x04u: demo_finish(s); break;
        default: break;
    }
}

void attract_init(MmxState *s) {
    mmx_wram_w8(s, WRAM_GAME_SUBMODE, 0x02u);
    mmx_wram_w8(s, WRAM_NMI_FRAME_MODE, 0x00u);
    mmx_wram_w8(s, 0x00C3u, 0x00u);
    scene_solid_tiles(s);
    scene_clear_screen(s);
}

void game_mode_attract(MmxState *s) {
    switch (mmx_wram_r8(s, WRAM_GAME_SUBMODE)) {
        case 0x00u: attract_init(s); break;
        case 0x02u: opening_scene_run(s); break;
        case 0x04u: attract_title_screen(s); break;
        case 0x06u: attract_demo(s); break;
        default: break;
    }
    if (mmx_wram_r8(s, WRAM_GAME_SUBMODE) != 0u && (mmx_wram_r8(s, WRAM_PAD1_PRESSED_HI) & 0x10u) != 0u) {
        queue_sound(s, 0xF1u);
        clear_mode(s, 0x02u);
    }
}

void stage_layer1_block_map_clear(MmxState *s) {
    mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + 0x85FEu, 0x0000u);
    s->db = 0x86u;
}

void stage_layer1_screen_map_clear(MmxState *s) {
    memset(&s->wram[WRAM_LAYER1_SCREEN_MAP], 0, 0x0400u);
    s->db = 0x86u;
}

void player_slot_clear(MmxState *s) {
    memset(&s->wram[LAYER_1_PAGE], 0, PLAYER_SLOT_SIZE);
}

static void show_menu_player(MmxState *s) {
    mmx_wram_w8(s, 0x0BA9u, 0x00u);
    scene_set_bits(s, 0x0C26u, 0x10u);
    player_update(s);
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_TERRAIN_FLAGS, 0x04u);
    mmx_wram_w8(s, WRAM_PLAYER_HEALTH, 0x1Eu);
    player_update(s);
    mmx_wram_w8(s, WRAM_PLAYER_FACING, 0x40u);
    mmx_wram_w8(s, 0x0BB9u, 0x72u);
    mmx_wram_w8(s, 0x0BD7u, 0x00u);
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, 0x0020u);
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, 0x00A6u);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA, 0x0000u);
    mmx_wram_w16(s, WRAM_PLAYER_PAD_DATA + 1u, 0x0000u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, 0x0000u);
}

void title_menu_init(MmxState *s) {
    mmx_wram_w8(s, WRAM_GAME_SUBMODE, 0x02u);
    mmx_wram_w8(s, 0x003Cu, 0x00u);
    s->a = 0x001Eu;
    task_kill_mask(s);
    fade_out(s);
    mmx_wram_w8(s, WRAM_NMI_FRAME_MODE, 0x00u);
    scene_solid_tiles(s);
    scene_clear_screen(s);
    mmx_wram_w8(s, WRAM_UPGRADE_FLAGS, 0x00u);
    gfx_set_tables_clear(s);
    stage_layer1_screen_map_clear(s);
    stage_layer1_block_map_clear(s);
    scene_palette_at(s, 0x10u, 0x0000u);
    scene_palette(s, 0x0012u);
    scene_palette_at(s, 0x30u, 0x0040u);
    scene_graphics_and_yield(s, 0x20u);
    show_menu_player(s);
    mmx_wram_w8(s, SCENE_OBJ_TILES, 0x06u);
    mmx_wram_w8(s, SCENE_OBJ_SETS, 0x04u);
    oam_build(s);
    show_text(s, 0x04u);
    show_text(s, 0x10u);
    title_gfx_load(s);
    fade_in(s);
    mmx_wram_w8(s, 0x003Bu, 0xFFu);
}

static void move_menu_cursor(MmxState *s, uint8_t row) {
    mmx_wram_w8(s, 0x003Cu, row);
    mmx_wram_w8(s, WRAM_PLAYER_Y_POS, mmx_rom_r8(s, s->db, (uint16_t)(0x8875u + row)));
    show_text(s, (uint8_t)(0x10u + row));
    mmx_wram_w8(s, 0x003Bu, 0xF0u);
}

void title_menu_input(MmxState *s) {
    uint8_t pressed = mmx_wram_r8(s, WRAM_PAD1_PRESSED_HI);
    uint8_t row = mmx_wram_r8(s, 0x003Cu);
    if (pressed & 0x08u) {
        move_menu_cursor(s, row == 0u ? 0x02u : (uint8_t)(row - 1u));
    } else if (pressed & 0x24u) {
        move_menu_cursor(s, row == 0x02u ? 0x00u : (uint8_t)(row + 1u));
    }
    if (mmx_wram_r8(s, WRAM_PAD1_PRESSED_HI) & 0x10u) {
        mmx_wram_w8(s, WRAM_GAME_SUBMODE, 0x04u);
        mmx_wram_w8(s, 0x003Bu, 0x3Cu);
        mmx_wram_w8(s, 0x0C01u, 0x02u);
        return;
    }
    oam_build(s);
    prng_next(s);
    uint8_t timer = (uint8_t)(mmx_wram_r8(s, 0x003Bu) - 1u);
    mmx_wram_w8(s, 0x003Bu, timer);
    if (timer == 0u) {
        clear_mode(s, 0x00u);
        fade_music(s, 0x04u);
        fade_out(s);
    }
}

void title_menu_game_start(MmxState *s) {
    mmx_wram_w8(s, 0x0BA9u, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
    play_loop_start(s);
}

void title_menu_password(MmxState *s) {
    scene_solid_tiles(s);
    scene_clear_screen(s);
    password_entry_screen(s);
    mmx_wram_w8(s, WRAM_PLAY_STATE, 0x02u);
    mmx_wram_w8(s, WRAM_PLAY_SUBSTATE, 0x00u);
    mmx_wram_w8(s, WRAM_PLAY_STEP, 0x00u);
    play_loop(s);
}

void title_menu_option_mode(MmxState *s) {
    option_mode_screen(s);
    clear_mode(s, 0x00u);
}

void title_menu_confirm(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_TERRAIN_FLAGS, 0x04u);
    player_update(s);
    player_shot_table_update(s);
    obj_list_0c98_update(s);
    s->dp = 0x0000u;
    s->m8 = true;
    s->x8 = true;
    oam_build(s);
    uint8_t timer = mmx_wram_r8(s, 0x003Bu);
    if (timer != 0u) {
        bool skip = (mmx_wram_r8(s, WRAM_PAD1_PRESSED_HI) & 0x10u) != 0u;
        mmx_wram_w8(s, 0x003Bu, skip ? 0x00u : (uint8_t)(timer - 1u));
        return;
    }
    if (mmx_wram_r8(s, WRAM_GAME_MODE_STEP) == 0u) {
        next_step(s, 0x01u);
        fade_out_task_start(s);
        return;
    }
    if (mmx_wram_r8(s, 0x0070u) != 0u) {
        return;
    }
    player_slot_clear(s);
    fade_music(s, 0x02u);
    switch (mmx_wram_r8(s, 0x003Cu)) {
        case 0u: title_menu_game_start(s); break;
        case 1u: title_menu_password(s); break;
        default: title_menu_option_mode(s); break;
    }
}

void game_mode_title_menu(MmxState *s) {
    switch (mmx_wram_r8(s, WRAM_GAME_SUBMODE)) {
        case 0x00u: title_menu_init(s); break;
        case 0x02u: title_menu_input(s); break;
        case 0x04u: title_menu_confirm(s); break;
        default: break;
    }
}

void main_task_loop(MmxState *s) {
    mmx_wram_w8(s, WRAM_GAME_MODE, 0x00u);
    mmx_wram_w8(s, WRAM_GAME_SUBMODE, 0x00u);
    mmx_wram_w8(s, WRAM_GAME_MODE_STEP, 0x00u);
    mmx_wram_w8(s, 0x003Cu, 0x00u);
    for (;;) {
        if (mmx_wram_r8(s, WRAM_GAME_MODE) == 0x00u) {
            game_mode_attract(s);
        } else {
            game_mode_title_menu(s);
        }
        task_yield(s);
    }
}
