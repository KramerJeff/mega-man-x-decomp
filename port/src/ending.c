#include "mmx_scene.h"

#define ENDING_PAGE 0x1E48u
#define ENDING_TIMER 0x10u

static bool timer_done(MmxState *s) {
    return dp_dec8(s, ENDING_TIMER) == 0u;
}

static void next_state(MmxState *s, uint8_t state, uint8_t timer) {
    mmx_dp_w8(s, SCENE_STATE, state);
    mmx_dp_w8(s, ENDING_TIMER, timer);
}

void ending_setup(MmxState *s) {
    static const uint8_t lists[] = { 0x72u, 0x74u, 0x76u, 0x20u };
    mmx_dp_w8(s, SCENE_STATE, 0x02u);
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x00u);
    uint16_t dp = scene_page_zero(s);
    for (size_t i = 0; i < sizeof(lists); i++) {
        scene_graphics_and_yield(s, lists[i]);
    }
    s->y = 0x006Au;
    vram_dma_list_queue(s);
    scene_palette(s, 0x0012u);
    scene_palette(s, 0x01F4u);
    scene_palette(s, 0x0024u);
    scene_palette(s, 0x001Au);
    scene_song(s, 0x30u);
    scene_color(s, 0x1Fu);
    scene_color_math(s, 0x00u, 0x81u);
    fade_in(s);
    scene_text(s, 0xE2u);
    mmx_wram_w8(s, 0x1F34u, 0x01u);
    s->dp = dp;
}

void ending_state_wait_text(MmxState *s) {
    if (mmx_wram_r8(s, SCENE_TEXT_TASK) == 0u) {
        scene_fade_music(s, 0x02u);
        next_state(s, 0x04u, 0x3Cu);
    }
}

void ending_state_start_music(MmxState *s) {
    if (timer_done(s)) {
        scene_song(s, 0x1Du);
        s->a = 0x00F5u;
        apu_queue_command_long(s);
        next_state(s, 0x06u, 0x3Cu);
        scene_set_bits(s, WRAM_VRAM_CLEAR_MASK, 0x04u);
    }
}

void ending_state_palette_2a(MmxState *s) {
    if (timer_done(s)) {
        scene_palette(s, 0x002Au);
        next_state(s, 0x08u, 0x1Eu);
    }
}

void ending_state_palette_28(MmxState *s) {
    if (timer_done(s)) {
        scene_palette(s, 0x0028u);
        next_state(s, 0x0Au, 0x1Eu);
    }
}

void ending_state_palette_24(MmxState *s) {
    if (timer_done(s)) {
        scene_palette(s, 0x0024u);
        next_state(s, 0x0Cu, 0x3Cu);
    }
}

void ending_state_fade_coldata(MmxState *s) {
    uint8_t color = (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_RED) - 1u);
    scene_color(s, color);
    if (color == 0u) {
        scene_text(s, 0x61u);
        mmx_dp_w8(s, SCENE_STATE, 0x0Eu);
    }
}

void ending_loop(MmxState *s) {
    object_ram_clear(s);
    hdma_channels_clear(s);
    screen_clear_and_yield(s);
    screen_registers_reset(s);
    for (;;) {
        s->dp = ENDING_PAGE;
        switch (mmx_dp_r8(s, SCENE_STATE)) {
            case 0x00u: ending_setup(s); break;
            case 0x02u: ending_state_wait_text(s); break;
            case 0x04u: ending_state_start_music(s); break;
            case 0x06u: ending_state_palette_2a(s); break;
            case 0x08u: ending_state_palette_28(s); break;
            case 0x0Au: ending_state_palette_24(s); break;
            case 0x0Cu: ending_state_fade_coldata(s); break;
            default: break;
        }
        s->dp = 0x0000u;
        task_yield(s);
    }
}
