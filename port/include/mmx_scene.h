#ifndef MMX_SCENE_H
#define MMX_SCENE_H

#include "mmx_enemy.h"

#define SCENE_STATE 0x01u
#define SCENE_STEP 0x02u
#define SCENE_DONE 0x35u
#define SCENE_DRAW_BG1 0x1E9Au
#define SCENE_CAMERA_ON 0x1E48u
#define SCENE_CAMERA_STATE 0x1E49u
#define SCENE_BG2_ON 0x1E88u
#define SCENE_OBJ_TILES 0x1F11u
#define SCENE_OBJ_SETS 0x1F12u
#define SCENE_TEXT_TASK 0x0060u
#define SCENE_GFX_TASK 0x0040u
#define SCENE_VRAM_TASK 0x0050u

static inline uint16_t scene_page_zero(MmxState *s) {
    uint16_t dp = s->dp;
    s->dp = 0x0000u;
    return dp;
}

static inline void scene_palette(MmxState *s, uint16_t set) {
    s->x8 = false;
    s->y = set;
    palette_load_set(s);
    s->m8 = true;
    s->x8 = true;
}

static inline void scene_palette_at(MmxState *s, uint8_t color, uint16_t set) {
    s->x8 = false;
    s->x = color;
    s->y = set;
    palette_load_set_at(s);
    s->m8 = true;
    s->x8 = true;
}

static inline void scene_graphics(MmxState *s, uint8_t list) {
    s->y = list;
    gfx_list_load_inline(s);
}

static inline void scene_graphics_and_yield(MmxState *s, uint8_t list) {
    scene_graphics(s, list);
    task_yield(s);
}

static inline void scene_sound(MmxState *s, uint8_t sound) {
    s->a = sound;
    apu_queue_sound_long(s);
}

static inline void scene_song(MmxState *s, uint8_t song) {
    s->a = song;
    apu_play_song_long(s);
}

static inline void scene_fade_music(MmxState *s, uint8_t speed) {
    s->a = 0x00F6u;
    s->y = speed;
    apu_queue_command_long(s);
}

static inline void scene_text(MmxState *s, uint8_t text) {
    s->a = text;
    text_box_task_start(s);
}

static inline void scene_print(MmxState *s, uint8_t text) {
    s->a = text;
    text_print(s);
}

static inline void scene_queue_sound(MmxState *s, uint8_t sound) {
    s->a = sound;
    apu_queue_sound(s);
}

static inline void scene_fade_music_f6(MmxState *s, uint8_t speed) {
    s->y = speed;
    apu_queue_command_f6(s);
}

static inline void scene_shift_level(MmxState *s, uint8_t amount) {
    mmx_wram_w8(s, WRAM_LEVEL_ID, (uint8_t)(mmx_wram_r8(s, WRAM_LEVEL_ID) + amount));
}

static inline void scene_next_step(MmxState *s, uint8_t step) {
    mmx_dp_w8(s, SCENE_STEP, step);
}

static inline void scene_wait_clear(MmxState *s, uint16_t flag) {
    do {
        task_yield(s);
    } while (mmx_wram_r8(s, flag) != 0u);
}

static inline void scene_color(MmxState *s, uint8_t value) {
    mmx_wram_w8(s, WRAM_COLDATA_RED, value);
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, value);
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, value);
}

static inline void scene_color_math(MmxState *s, uint8_t window, uint8_t math) {
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, window);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, math);
}

static inline void scene_set_bits(MmxState *s, uint32_t addr, uint8_t bits) {
    mmx_wram_w8(s, addr, (uint8_t)(mmx_wram_r8(s, addr) | bits));
}

static inline void scene_solid_tiles(MmxState *s) {
    s->x = 0x0000u;
    vram_write_solid_tiles(s);
    s->x = 0x0001u;
    vram_write_solid_tiles(s);
}

static inline void scene_clear_screen(MmxState *s) {
    screen_registers_reset(s);
    object_ram_clear(s);
    hdma_channels_clear(s);
    screen_clear_and_yield(s);
}

static inline void scene_start_cameras(MmxState *s) {
    wram_inc8(s, SCENE_CAMERA_ON);
    wram_inc8(s, SCENE_BG2_ON);
    mmx_wram_w8(s, SCENE_CAMERA_STATE, 0x04u);
    mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, 0x0Cu);
}

static inline void scene_remember_camera(MmxState *s) {
    mmx_wram_w16(s, WRAM_CAMERA_PREV_X, mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    mmx_wram_w16(s, WRAM_CAMERA_PREV_Y, mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
}

static inline void scene_scroll(MmxState *s, uint32_t position, uint16_t speed) {
    uint32_t sum = (uint32_t)mmx_wram_r16(s, position) + speed;
    uint8_t sign = (speed & 0x8000u) ? 0xFFu : 0x00u;
    mmx_wram_w16(s, position, (uint16_t)sum);
    mmx_wram_w8(s, position + 2u, (uint8_t)(mmx_wram_r8(s, position + 2u) + sign + (sum >> 16)));
}

static inline bool scene_skipped(const MmxState *s) {
    return (mmx_wram_r8(s, WRAM_PAD1_HELD) | mmx_wram_r8(s, WRAM_PAD1_HELD_HI)) != 0u;
}

static inline void scene_yield_on_page_zero(MmxState *s) {
    uint16_t dp = scene_page_zero(s);
    task_yield(s);
    s->dp = dp;
}

#endif
