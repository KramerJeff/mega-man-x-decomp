#include "mmx_scene.h"

#define SCENE_PAGE 0x0E68u
#define TEXT_CUE 0x1F3Cu
#define PALETTE_STEP 0x33u
#define PALETTE_TIMER 0x34u
#define GLOW_STEP 0x33u

static bool text_reached(const MmxState *s, uint8_t cue) {
    return mmx_wram_r8(s, TEXT_CUE) == cue;
}

static void next_step(MmxState *s, uint8_t step) {
    mmx_dp_w8(s, SCENE_STEP, step);
}

static void step_with_beep(MmxState *s, uint8_t cue, uint8_t step) {
    if (text_reached(s, cue)) {
        next_step(s, step);
        scene_sound(s, 0x89u);
    }
}

static void fade_out_on_page_zero(MmxState *s) {
    uint16_t dp = scene_page_zero(s);
    fade_out(s);
    s->dp = dp;
}

static void spawn_window_object(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + OBJ_TYPE, 0x3Du);
    }
    s->x8 = true;
}

void opening_sub_start_text_8f(MmxState *s) {
    next_step(s, 0x16u);
    scene_text(s, 0x8Fu);
    spawn_window_object(s);
}

void opening_sub_wait_step_2(MmxState *s) {
    step_with_beep(s, 0x02u, 0x18u);
}

void opening_sub_wait_step_3(MmxState *s) {
    step_with_beep(s, 0x03u, 0x1Au);
}

void opening_sub_wait_step_4(MmxState *s) {
    step_with_beep(s, 0x04u, 0x0Eu);
}

void opening_sub_wait_step_5(MmxState *s) {
    if (text_reached(s, 0x05u)) {
        fade_out_on_page_zero(s);
        next_step(s, 0x10u);
        scene_set_bits(s, WRAM_VRAM_CLEAR_MASK, 0x04u);
    }
}

void opening_sub_show_screen(MmxState *s) {
    next_step(s, 0x02u);
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x0Fu);
}

void opening_sub_wait_step_6(MmxState *s) {
    if (text_reached(s, 0x06u)) {
        next_step(s, 0x04u);
        scene_set_bits(s, WRAM_MAIN_SCREEN_LAYERS, 0x01u);
        mmx_dp_w8(s, PALETTE_TIMER, 0x1Eu);
        mmx_dp_w8(s, PALETTE_STEP, 0x00u);
    }
}

void opening_sub_cycle_palettes(MmxState *s) {
    if (dp_dec8(s, PALETTE_TIMER) != 0u) {
        return;
    }
    mmx_dp_w8(s, PALETTE_TIMER, 0x1Eu);
    uint8_t step = mmx_dp_r8(s, PALETTE_STEP);
    scene_palette(s, (uint16_t)(0x0176u + step));
    step = (uint8_t)(step + 2u);
    mmx_dp_w8(s, PALETTE_STEP, step);
    if (step >= 0x08u) {
        next_step(s, 0x06u);
    }
}

void opening_sub_pan_camera(MmxState *s) {
    if (!text_reached(s, 0x09u)) {
        return;
    }
    scene_set_bits(s, WRAM_VRAM_CLEAR_MASK, 0x04u);
    mmx_wram_w16(s, WRAM_BG3_VSCROLL, 0x0000u);
    uint16_t x = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) - 8u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, x);
    if (x == 0x0080u) {
        next_step(s, 0x08u);
    }
}

void opening_sub_flash_screen(MmxState *s) {
    if (!text_reached(s, 0x0Cu)) {
        return;
    }
    next_step(s, 0x0Au);
    mmx_wram_w16(s, WRAM_BG3_VSCROLL, 0x0000u);
    scene_color_math(s, 0x00u, 0x84u);
    scene_color(s, 0x1Fu);
    scene_sound(s, 0x86u);
    s->y = 0x0018u;
    vram_dma_list_queue_long(s);
}

void opening_sub_fade_coldata(MmxState *s) {
    static const uint16_t colors[] = { WRAM_COLDATA_RED, WRAM_COLDATA_GREEN, WRAM_COLDATA_BLUE };
    for (size_t i = 0; i < sizeof(colors) / sizeof(colors[0]); i++) {
        mmx_wram_w8(s, colors[i], (uint8_t)(mmx_wram_r8(s, colors[i]) - 1u));
    }
    if (mmx_wram_r8(s, WRAM_COLDATA_BLUE) == 0u) {
        next_step(s, 0x0Cu);
    }
}

static void load_room(MmxState *s, uint8_t room) {
    mmx_wram_w8(s, WRAM_LEVEL_ID, room);
    stage_layout_load(s);
}

void opening_sub_load_room_24(MmxState *s) {
    if (!text_reached(s, 0x0Du)) {
        return;
    }
    fade_out_on_page_zero(s);
    next_step(s, 0x12u);
    s->dp = 0x0000u;
    scene_palette(s, 0x007Cu);
    scene_graphics_and_yield(s, 0x68u);
    load_room(s, 0x24u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, 0x0000u);
    wram_inc8(s, SCENE_DRAW_BG1);
    bg1_draw_screen(s);
    s->dp = SCENE_PAGE;
    scene_set_bits(s, WRAM_VRAM_CLEAR_MASK, 0x04u);
}

void opening_sub_start_text_90(MmxState *s) {
    next_step(s, 0x14u);
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x0Fu);
    scene_color_math(s, 0x02u, 0x20u);
    scene_color(s, 0x00u);
    mmx_dp_w8(s, GLOW_STEP, 0x01u);
    scene_text(s, 0x90u);
    mmx_wram_w8(s, 0x1F35u, 0x01u);
}

void opening_sub_wait_end(MmxState *s) {
    uint8_t frame = mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE);
    if ((frame & 0x1Fu) == 0u) {
        scene_sound(s, 0x85u);
    }
    if (text_reached(s, 0x01u)) {
        mmx_dp_w8(s, SCENE_STATE, 0x04u);
        return;
    }
    if (frame & 0x01u) {
        uint8_t step = mmx_dp_r8(s, GLOW_STEP);
        uint8_t red = (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_RED) + step);
        mmx_wram_w8(s, WRAM_COLDATA_RED, red);
        if (red == 0x00u || red == 0x0Fu) {
            mmx_dp_w8(s, GLOW_STEP, (uint8_t)(0u - step));
        }
    }
    camera_update(s);
}

void opening_scene_setup(MmxState *s) {
    mmx_dp_w8(s, SCENE_STATE, 0x02u);
    s->dp = 0x0000u;
    mmx_reg_w8(s, HW_BGMODE, 0x09u);
    mmx_wram_w8(s, SCENE_OBJ_SETS, 0x04u);
    mmx_wram_w8(s, SCENE_OBJ_TILES, 0x04u);
    scene_palette(s, 0x0174u);
    scene_palette(s, 0x0012u);
    scene_graphics_and_yield(s, 0x20u);
    scene_graphics_and_yield(s, 0x58u);
    load_room(s, 0x23u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, 0x0000u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0000u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, 0x0000u);
    wram_inc8(s, SCENE_DRAW_BG1);
    bg1_draw_screen(s);
    bg2_draw_screen(s);
    scene_start_cameras(s);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x04u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x10u);
    scene_color_math(s, 0x02u, 0x41u);
    scene_color(s, 0x00u);
    mmx_wram_w8(s, WRAM_STAGE_GFX_VARIANT, 0x00u);
    mmx_wram_w8(s, WRAM_LEVEL_ID, 0x23u);
    stage_gfx_load_task_start(s);
    scene_wait_clear(s, SCENE_GFX_TASK);
    mmx_dp_w8(s, WRAM_DECOMPRESS_SET, 0x9Du);
    mmx_dp_w16(s, WRAM_DECOMPRESS_DEST, 0x0000u);
    decompress_task_start(s);
    s->a = 0x0080u;
    apu_queue_sound(s);
    fade_in(s);
    s->dp = SCENE_PAGE;
}

static void update_objects(MmxState *s) {
    uint16_t dp = s->dp;
    obj_list_1928_update(s);
    camera_update(s);
    bg2_scroll_update(s);
    s->dp = 0x0000u;
    oam_build(s);
    s->dp = dp;
    s->m8 = true;
    s->x8 = true;
}

static void run_step(MmxState *s) {
    switch (mmx_dp_r8(s, SCENE_STEP)) {
        case 0x00u: opening_sub_start_text_8f(s); break;
        case 0x02u: opening_sub_wait_step_6(s); break;
        case 0x04u: opening_sub_cycle_palettes(s); break;
        case 0x06u: opening_sub_pan_camera(s); break;
        case 0x08u: opening_sub_flash_screen(s); break;
        case 0x0Au: opening_sub_fade_coldata(s); break;
        case 0x0Cu: opening_sub_load_room_24(s); break;
        case 0x0Eu: opening_sub_wait_step_5(s); break;
        case 0x10u: opening_sub_show_screen(s); break;
        case 0x12u: opening_sub_start_text_90(s); break;
        case 0x14u: opening_sub_wait_end(s); break;
        case 0x16u: opening_sub_wait_step_2(s); break;
        case 0x18u: opening_sub_wait_step_3(s); break;
        case 0x1Au: opening_sub_wait_step_4(s); break;
        default: break;
    }
}

void opening_scene_state_play(MmxState *s) {
    scene_remember_camera(s);
    run_step(s);
    if (scene_skipped(s)) {
        mmx_dp_w8(s, SCENE_STATE, 0x04u);
        scene_fade_music(s, 0x04u);
    }
    update_objects(s);
}

void opening_scene_finish(MmxState *s) {
    dp_inc8(s, SCENE_DONE);
    uint16_t dp = scene_page_zero(s);
    fade_out(s);
    mmx_wram_w8(s, WRAM_GAME_SUBMODE, 0x04u);
    s->x = 0x0030u;
    task_kill(s);
    s->dp = dp;
}

void opening_scene_run(MmxState *s) {
    s->dp = SCENE_PAGE;
    for (;;) {
        wram_inc8(s, WRAM_FRAME_COUNTER_EFFECTIVE);
        switch (mmx_dp_r8(s, SCENE_STATE)) {
            case 0x00u: opening_scene_setup(s); break;
            case 0x02u: opening_scene_state_play(s); break;
            case 0x04u: opening_scene_finish(s); break;
            default: break;
        }
        if (mmx_dp_r8(s, SCENE_DONE) != 0u) {
            break;
        }
        scene_yield_on_page_zero(s);
    }
    s->dp = 0x0000u;
}
