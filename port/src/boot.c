#include <string.h>

#include "mmx_scene.h"

#define ROM_HEADER 0xFFC0u
#define HEADER_COPY 0xFFA0u
#define HEADER_SIZE 0x20u
#define DEFAULT_BUTTONS 0xEE20u
#define DEFAULT_BUTTONS_SIZE 0x17u
#define BOOT_SOUND 0xFFCAu
#define LOGO_PALETTES 0x8075u
#define FULL_COLOR 0x1Fu
#define ALL_COLORS 0xE0u

static void show_text(MmxState *s, uint8_t text) {
    s->a = text;
    text_print(s);
}

static void sleep_frames(MmxState *s, uint8_t frames) {
    s->a = frames;
    task_sleep(s);
}

static void upload(MmxState *s, uint8_t part) {
    s->a = part;
    apu_upload(s);
}

void boot_check_skip(MmxState *s) {
    uint8_t skip = mmx_wram_r8(s, WRAM_LEVEL_ID);
    if (skip == 0u) {
        skip = (uint8_t)((mmx_wram_r8(s, WRAM_PAD1_HELD) | mmx_wram_r8(s, WRAM_PAD1_HELD_HI)) & 0xF0u);
        if (skip != 0u) {
            mmx_wram_w8(s, WRAM_LEVEL_ID, skip);
            apu_queue_stop_all(s);
            mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x00u);
            skip = 0x01u;
        }
    }
    s->a = skip;
    s->z = skip == 0u;
}

static bool skipped(MmxState *s, uint8_t stop_parameter) {
    s->y = stop_parameter;
    boot_check_skip(s);
    return !s->z;
}

static void load_sound_driver(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_SOUND_DRIVER_LOADED) == 0u) {
        screen_clear_and_yield(s);
        scene_palette(s, 0x0012u);
        task_yield(s);
        show_text(s, 0x06u);
        fade_in(s);
        sleep_frames(s, 0x78u);
    }
    if (mmx_wram_r8(s, WRAM_SOUND_DRIVER_LOADED) == 0u) {
        upload(s, 0x00u);
        mmx_wram_w8(s, WRAM_SOUND_DRIVER_LOADED, 0x01u);
        s->y = 0x00F9u;
        upload(s, 0x01u);
        s->y = 0x00F9u;
        upload(s, 0x02u);
        mmx_wram_w8(s, 0xFFFCu, 0xFFu);
        mmx_wram_w8(s, WRAM_APU_LOADED_SONG, 0xFFu);
    }
}

static void check_saved_settings(MmxState *s) {
    bool same = true;
    for (uint16_t i = 0u; i < HEADER_SIZE; i++) {
        uint8_t value = mmx_rom_r8(s, 0x80u, (uint16_t)(ROM_HEADER + i));
        same = same && mmx_wram_r8(s, HEADER_COPY + i) == value;
        mmx_wram_w8(s, HEADER_COPY + i, value);
    }
    if (same) {
        return;
    }
    for (uint16_t i = 0u; i < DEFAULT_BUTTONS_SIZE; i++) {
        mmx_wram_w8(s, WRAM_BUTTON_CONFIG + i, mmx_rom_r8(s, 0x86u, (uint16_t)(DEFAULT_BUTTONS + i)));
    }
    sleep_frames(s, 0x1Eu);
}

static void fade_from_white(MmxState *s) {
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x0Fu);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0xBFu);
    for (uint8_t level = FULL_COLOR; level != 0u; level--) {
        scene_color(s, (uint8_t)(level | ALL_COLORS));
        sleep_frames(s, 0x02u);
        if (skipped(s, level)) {
            return;
        }
    }
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x00u);
}

static bool cycle_logo_palettes(MmxState *s) {
    for (int step = 5; step >= 0; step--) {
        uint8_t entry = mmx_rom_r8(s, s->db, (uint16_t)(LOGO_PALETTES + step));
        mmx_wram_w8(s, WRAM_SCRATCH, entry);
        memcpy(&s->wram[WRAM_PALETTE_BUFFER + 0x40u], &s->wram[WRAM_PALETTE_BUFFER + (entry & 0xF0u)], 0x20u);
        mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, 0x20u);
        sleep_frames(s, entry & 0x0Fu);
        if (skipped(s, 0x20u)) {
            return false;
        }
    }
    return true;
}

static void fade_to_white(MmxState *s) {
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0xBFu);
    for (uint8_t level = 0u; level < FULL_COLOR; level++) {
        scene_color(s, (uint8_t)(level | ALL_COLORS));
        task_yield(s);
        if (skipped(s, level)) {
            return;
        }
    }
}

static void show_region_warning(MmxState *s) {
    scene_palette(s, 0x0012u);
    show_text(s, 0x15u);
    task_yield(s);
    show_text(s, 0x16u);
    fade_in(s);
    sleep_frames(s, 0x78u);
    fade_out(s);
}

void boot_task(MmxState *s) {
    scene_graphics_and_yield(s, 0x20u);
    scene_graphics_and_yield(s, 0x2Cu);
    scene_palette(s, 0x005Eu);
    scene_solid_tiles(s);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    screen_clear_and_yield(s);
    task_yield(s);
    if (mmx_reg_r8(s, HW_STAT78) & 0x10u) {
        show_region_warning(s);
    }
    load_sound_driver(s);
    fade_out(s);
    apu_queue_stop_all(s);
    sleep_frames(s, 0x1Eu);
    scene_solid_tiles(s);
    screen_clear_and_yield(s);
    show_text(s, 0x05u);
    check_saved_settings(s);
    s->a = mmx_wram_r8(s, BOOT_SOUND);
    apu_queue_sound(s);
    task_yield(s);
    s->a = 0x0010u;
    apu_play_song(s);
    s->y = 0x00FFu;
    apu_queue_command_fe(s);
    sleep_frames(s, 0x1Eu);
    fade_from_white(s);
    sleep_frames(s, 0x1Cu);
    if (cycle_logo_palettes(s)) {
        sleep_frames(s, 0x32u);
        fade_to_white(s);
    }
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x80u);
    task_yield(s);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x00u);
    scene_color(s, ALL_COLORS);
    mmx_wram_w8(s, WRAM_LEVEL_ID, 0x00u);
    main_task_loop(s);
}
