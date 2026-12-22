#include "mmx_scene.h"

#define SCENE_PAGE 0x0E68u
#define COLOR_LEVEL 0x33u
#define PRESS_TIMER 0x33u
#define DEMO_TIMER 0x34u
#define FLASH_SIDE 0x36u
#define FLASH_TIMER 0x37u
#define SCROLL_SPEED 0x1Au
#define SCROLL_SPEED_BG2 0x1Cu
#define SCENE_LEVEL_OFFSET 0x1Au
#define FLASH_PALETTES 0x01C0u
#define SHOT_LIMITS 0xBAB8u

static void next_step(MmxState *s, uint8_t step) {
    mmx_dp_w8(s, SCENE_STEP, step);
}

static void shift_level(MmxState *s, uint8_t amount) {
    mmx_wram_w8(s, WRAM_LEVEL_ID, (uint8_t)(mmx_wram_r8(s, WRAM_LEVEL_ID) + amount));
}

static bool text_done(const MmxState *s) {
    return mmx_wram_r8(s, SCENE_TEXT_TASK) == 0u;
}

static void set_scroll_speeds(MmxState *s) {
    mmx_dp_w16(s, SCROLL_SPEED, 0x0800u);
    mmx_dp_w16(s, SCROLL_SPEED_BG2, 0xF800u);
}

static void scroll_layer(MmxState *s, uint32_t position, uint8_t speed, uint8_t sign) {
    uint32_t sum = (uint32_t)mmx_wram_r16(s, position) + mmx_dp_r16(s, speed);
    mmx_wram_w16(s, position, (uint16_t)sum);
    mmx_wram_w8(s, position + 2u, (uint8_t)(mmx_wram_r8(s, position + 2u) + sign + (sum >> 16)));
}

void weapon_get_scroll_layers(MmxState *s) {
    scroll_layer(s, WRAM_OBJ_CAMERA_Y - 1u, SCROLL_SPEED, 0x00u);
    scroll_layer(s, WRAM_BG2_CAMERA_Y - 1u, SCROLL_SPEED_BG2, 0xFFu);
}

static void flash_weapon_palette(MmxState *s) {
    if (dp_dec8(s, FLASH_TIMER) != 0u) {
        return;
    }
    mmx_dp_w8(s, FLASH_TIMER, 0x08u);
    dp_flip_bits(s, FLASH_SIDE, 0x80u);
    bool weapon = (mmx_dp_r8(s, FLASH_SIDE) & 0x80u) != 0u;
    scene_palette(s, (uint16_t)(FLASH_PALETTES + (weapon ? mmx_wram_r8(s, WRAM_LEVEL_ID) * 2u : 0u)));
}

static void show_upgrade_parts(MmxState *s) {
    uint8_t parts = mmx_wram_r8(s, WRAM_UPGRADE_FLAGS);
    uint16_t slot = 0x1928u;
    for (uint8_t part = 0u; part < 4u; part++, slot = (uint16_t)(slot + 0x20u)) {
        if ((parts & (1u << part)) == 0u) {
            continue;
        }
        uint8_t number = (uint8_t)(3u - part);
        wram_inc8(s, slot + OBJ_ACTIVE);
        mmx_wram_w8(s, slot + OBJ_TYPE, 0x10u);
        mmx_wram_w8(s, slot + OBJ_SUB_STATE, 0x06u);
        mmx_wram_w8(s, slot + OBJ_PARAM, (uint8_t)(0x21u + number));
        mmx_wram_w8(s, slot + OBJ_ATTR, 0x20u);
        mmx_wram_w16(s, slot + OBJ_X_POS, 0x0148u);
        mmx_wram_w16(s, slot + OBJ_Y_POS, number == 0u ? 0x019Eu : 0x016Eu);
    }
    mmx_wram_w8(s, WRAM_SCRATCH, 0x00u);
}

static void choose_weapon(MmxState *s, uint8_t level) {
    uint8_t weapon = (uint8_t)(level << 1);
    mmx_wram_w8(s, WRAM_PLAYER_WEAPON, weapon);
    mmx_wram_w8(s, WRAM_WEAPON_ENERGY - 1u + weapon, 0xFFu);
    mmx_wram_w8(s, WRAM_LEVEL_ID, level);
    s->y = (uint8_t)(weapon + 0x3Eu);
    vram_dma_list_queue_long(s);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_LIMIT, mmx_rom_r8(s, s->db, (uint16_t)(SHOT_LIMITS + (weapon >> 1))));
    scene_palette_at(s, 0x30u, (uint8_t)(weapon + 0x40u));
    scene_palette(s, (uint16_t)(0x0100u + weapon));
}

void weapon_get_setup_player(MmxState *s) {
    uint8_t level = mmx_wram_r8(s, WRAM_LEVEL_ID);
    mmx_dp_w8(s, 0x33u, level);
    mmx_wram_w8(s, WRAM_LEVEL_ID, 0x00u);
    mmx_wram_w8(s, 0x0BA9u, 0x00u);
    scene_set_bits(s, 0x0C26u, 0x10u);
    player_update(s);
    mmx_wram_w8(s, WRAM_PLAYER_FACING, 0x40u);
    mmx_wram_w8(s, 0x0BB9u, 0x72u);
    mmx_wram_w8(s, 0x0BD7u, 0x00u);
    mmx_wram_w8(s, 0x0C0Cu, 0x01u);
    mmx_wram_w8(s, WRAM_PLAYER_HEALTH, 0x10u);
    choose_weapon(s, level);
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, 0x0100u);
}

void weapon_get_sub_init_scroll(MmxState *s) {
    next_step(s, 0x02u);
    mmx_dp_w8(s, FLASH_TIMER, 0x08u);
    mmx_dp_w8(s, FLASH_SIDE, 0x00u);
    set_scroll_speeds(s);
}

void weapon_get_sub_scroll_in(MmxState *s) {
    weapon_get_scroll_layers(s);
    if (mmx_wram_r16(s, WRAM_BG2_CAMERA_Y) > 0x0100u) {
        return;
    }
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, 0x0100u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, 0x0100u);
    next_step(s, 0x04u);
    mmx_dp_w8(s, COLOR_LEVEL, 0xE0u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x37u);
    scene_sound(s, 0x2Du);
}

void weapon_get_sub_fade_white(MmxState *s) {
    uint8_t level = dp_inc8(s, COLOR_LEVEL);
    if (level == 0xFFu) {
        next_step(s, 0x06u);
    }
    scene_color(s, level);
}

void weapon_get_sub_slide_bg2(MmxState *s) {
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0200u);
    bg2_scroll_slide_in_long(s);
    next_step(s, 0x08u);
    show_upgrade_parts(s);
}

void weapon_get_sub_wait_slide(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) != 0u) {
        mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x10u));
        return;
    }
    next_step(s, 0x0Au);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, 0x0100u);
}

void weapon_get_sub_fade_in_text(MmxState *s) {
    uint8_t level = dp_dec8(s, COLOR_LEVEL);
    if (level == 0xE0u) {
        next_step(s, 0x0Cu);
        scene_text(s, 0xC2u);
    }
    scene_color(s, level);
    flash_weapon_palette(s);
}

void weapon_get_sub_weapon_name(MmxState *s) {
    if (text_done(s)) {
        next_step(s, 0x0Eu);
        scene_text(s, (uint8_t)((mmx_wram_r8(s, WRAM_LEVEL_ID) + 2u) | 0xC0u));
    }
    flash_weapon_palette(s);
}

void weapon_get_sub_flash_start(MmxState *s) {
    if (text_done(s)) {
        next_step(s, 0x1Cu);
        mmx_dp_w8(s, COLOR_LEVEL, 0x04u);
        scene_color(s, 0x1Fu);
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x37u);
    }
    flash_weapon_palette(s);
}

void weapon_get_sub_load_palette(MmxState *s) {
    if (dp_dec8(s, COLOR_LEVEL) == 0u) {
        next_step(s, 0x1Eu);
        scene_palette(s, (uint16_t)(0x01AEu + mmx_wram_r8(s, WRAM_LEVEL_ID) * 2u));
        mmx_dp_w8(s, COLOR_LEVEL, 0x3Cu);
        scene_color(s, 0x00u);
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0xB5u);
    }
    flash_weapon_palette(s);
}

void weapon_get_sub_pause_demo(MmxState *s) {
    if (dp_dec8(s, COLOR_LEVEL) == 0u) {
        next_step(s, 0x10u);
        mmx_dp_w8(s, COLOR_LEVEL, 0xE0u);
    }
    flash_weapon_palette(s);
}

void weapon_get_sub_dim_screen(MmxState *s) {
    uint8_t level = dp_inc8(s, COLOR_LEVEL);
    if (level == 0xF0u) {
        mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x13u);
        next_step(s, 0x12u);
    }
    scene_color(s, level);
    flash_weapon_palette(s);
}

void weapon_get_sub_scroll_bg2_left(MmxState *s) {
    uint16_t x = (uint16_t)(mmx_wram_r16(s, WRAM_BG2_CAMERA_X) - 0x10u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, x);
    if (x < 0x0100u) {
        next_step(s, 0x14u);
        mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0100u);
        weapon_get_setup_player(s);
    }
}

void weapon_get_sub_drop_player(MmxState *s) {
    player_update(s);
    if (mmx_wram_r16(s, WRAM_PLAYER_Y_POS) > 0x0180u) {
        mmx_wram_w16(s, WRAM_PLAYER_Y_POS, 0x0180u);
        mmx_wram_w8(s, WRAM_PLAYER_TERRAIN_FLAGS, 0x04u);
        next_step(s, 0x16u);
        mmx_dp_w8(s, PRESS_TIMER, 0x14u);
        mmx_dp_w8(s, DEMO_TIMER, 0xF0u);
    }
}

void weapon_get_sub_demo_player(MmxState *s) {
    if (dp_dec8(s, DEMO_TIMER) == 0u) {
        next_step(s, 0x18u);
        mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x34u);
        mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
        scene_fade_music(s, 0x02u);
        return;
    }
    mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA + 5u, 0x00u);
    if (dp_dec8(s, PRESS_TIMER) == 0u && mmx_dp_r8(s, DEMO_TIMER) >= 0x78u) {
        mmx_dp_w8(s, PRESS_TIMER, mmx_wram_r8(s, WRAM_LEVEL_ID) == 0x04u ? 0x02u : 0x14u);
        mmx_wram_w8(s, WRAM_PLAYER_PAD_DATA + 5u, 0x40u);
    }
    player_update(s);
}

void weapon_get_sub_teleport_out(MmxState *s) {
    player_update(s);
    if (mmx_wram_r16(s, WRAM_PLAYER_Y_POS) < 0x0100u) {
        next_step(s, 0x1Au);
        mmx_dp_w8(s, DEMO_TIMER, 0x20u);
        set_scroll_speeds(s);
    }
}

void weapon_get_sub_finish_wait(MmxState *s) {
    if (dp_dec8(s, DEMO_TIMER) == 0u) {
        mmx_dp_w8(s, SCENE_STATE, 0x04u);
    }
    weapon_get_scroll_layers(s);
}

static void add_upgraded_capsule_tiles(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x02u) {
        mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + 1366u, 0x006Au);
        mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + 1370u, 0x006Bu);
        mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + 1398u, 0x0068u);
        mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + 1402u, 0x0069u);
    }
}

void weapon_get_scene_setup(MmxState *s) {
    mmx_dp_w8(s, SCENE_STATE, 0x02u);
    s->dp = 0x0000u;
    mmx_reg_w8(s, HW_BGMODE, 0x09u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x13u);
    mmx_wram_w8(s, SCENE_OBJ_SETS, 0x04u);
    mmx_wram_w8(s, SCENE_OBJ_TILES, 0x04u);
    s->a = 0x0027u;
    apu_play_song(s);
    scene_palette(s, 0x0170u);
    scene_palette(s, 0x0012u);
    scene_graphics_and_yield(s, 0x20u);
    scene_graphics_and_yield(s, 0x54u);
    scene_graphics_and_yield(s, (uint8_t)(mmx_wram_r8(s, WRAM_LEVEL_ID) * 2u + 0x56u));
    shift_level(s, SCENE_LEVEL_OFFSET);
    stage_layout_load(s);
    shift_level(s, (uint8_t)(0u - SCENE_LEVEL_OFFSET));
    add_upgraded_capsule_tiles(s);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, 0x0000u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0000u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, 0x0200u);
    wram_inc8(s, SCENE_DRAW_BG1);
    bg1_draw_screen(s);
    bg2_draw_screen(s);
    scene_start_cameras(s);
    scene_color_math(s, 0x00u, 0x00u);
    scene_color(s, 0x00u);
    mmx_wram_w8(s, WRAM_STAGE_GFX_VARIANT, 0x00u);
    shift_level(s, SCENE_LEVEL_OFFSET);
    stage_gfx_load_task_start(s);
    scene_wait_clear(s, SCENE_GFX_TASK);
    shift_level(s, (uint8_t)(0u - SCENE_LEVEL_OFFSET));
    fade_in(s);
    s->dp = SCENE_PAGE;
}

void weapon_get_scene_objects_update(MmxState *s) {
    uint16_t dp = s->dp;
    player_shot_table_update(s);
    obj_list_1928_update(s);
    camera_update(s);
    bg2_scroll_update(s);
    obj_list_0c38_update(s);
    obj_list_0c98_update(s);
    s->dp = 0x0000u;
    oam_build(s);
    s->dp = dp;
    s->m8 = true;
    s->x8 = true;
    mmx_wram_w8(s, WRAM_SHOT_FIRED_TYPE, 0x00u);
}

static void run_step(MmxState *s) {
    switch (mmx_dp_r8(s, SCENE_STEP)) {
        case 0x00u: weapon_get_sub_init_scroll(s); break;
        case 0x02u: weapon_get_sub_scroll_in(s); break;
        case 0x04u: weapon_get_sub_fade_white(s); break;
        case 0x06u: weapon_get_sub_slide_bg2(s); break;
        case 0x08u: weapon_get_sub_wait_slide(s); break;
        case 0x0Au: weapon_get_sub_fade_in_text(s); break;
        case 0x0Cu: weapon_get_sub_weapon_name(s); break;
        case 0x0Eu: weapon_get_sub_flash_start(s); break;
        case 0x10u: weapon_get_sub_dim_screen(s); break;
        case 0x12u: weapon_get_sub_scroll_bg2_left(s); break;
        case 0x14u: weapon_get_sub_drop_player(s); break;
        case 0x16u: weapon_get_sub_demo_player(s); break;
        case 0x18u: weapon_get_sub_teleport_out(s); break;
        case 0x1Au: weapon_get_sub_finish_wait(s); break;
        case 0x1Cu: weapon_get_sub_load_palette(s); break;
        case 0x1Eu: weapon_get_sub_pause_demo(s); break;
        default: break;
    }
    s->m8 = true;
    s->x8 = true;
}

void weapon_get_scene_state_play(MmxState *s) {
    scene_remember_camera(s);
    mmx_wram_w16(s, 0x1EAAu, mmx_wram_r16(s, WRAM_BG2_CAMERA_X));
    mmx_wram_w16(s, 0x1EACu, mmx_wram_r16(s, WRAM_BG2_CAMERA_Y));
    run_step(s);
    if (scene_skipped(s)) {
        mmx_dp_w8(s, SCENE_STATE, 0x04u);
        scene_fade_music(s, 0x04u);
    }
    weapon_get_scene_objects_update(s);
}

void weapon_get_scene_finish(MmxState *s) {
    dp_inc8(s, SCENE_DONE);
    uint16_t dp = scene_page_zero(s);
    fade_out(s);
    s->x = 0x0030u;
    task_kill(s);
    s->dp = dp;
}

void weapon_get_scene(MmxState *s) {
    s->dp = SCENE_PAGE;
    for (;;) {
        wram_inc8(s, WRAM_FRAME_COUNTER_EFFECTIVE);
        switch (mmx_dp_r8(s, SCENE_STATE)) {
            case 0x00u: weapon_get_scene_setup(s); break;
            case 0x02u: weapon_get_scene_state_play(s); break;
            case 0x04u: weapon_get_scene_finish(s); break;
            default: break;
        }
        if (mmx_dp_r8(s, SCENE_DONE) != 0u) {
            break;
        }
        scene_yield_on_page_zero(s);
    }
    s->dp = 0x0000u;
}
