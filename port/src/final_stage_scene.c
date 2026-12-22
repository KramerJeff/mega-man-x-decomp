#include "mmx_scene.h"

#define SCENE_PAGE 0x1E48u
#define PLAYER_PAGE 0x1428u
#define FORTRESS_PAGE 0x0E68u
#define BG_OBJ_PAGE 0x0EA8u
#define CLIFF_PAGE 0x0EE8u
#define SCENE_TIMER 0x10u
#define SCENE_COLOR_STEP 0x12u
#define SCENE_CHANNEL 0x13u
#define SPRITE_SET_PLAYER 0xA597u

static void next_state(MmxState *s, uint8_t state, uint8_t timer_field, uint8_t timer) {
    mmx_dp_w8(s, SCENE_STATE, state);
    mmx_dp_w8(s, timer_field, timer);
}

static bool every_fourth_frame(const MmxState *s) {
    return (mmx_wram_r8(s, WRAM_FRAME_COUNTER_LOADING) & 0x03u) == 0u;
}

void hdma_channel_add_coldata(MmxState *s) {
    static const uint8_t entry[] = { 0x00u, 0x32u, 0xB0u, 0x89u, 0x86u, 0x86u };
    uint8_t channel = 0u;
    while (mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE + channel) != 0u) {
        channel = (uint8_t)(channel + 7u);
    }
    mmx_dp_w8(s, SCENE_CHANNEL, channel);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + channel, 0x01u);
    for (uint32_t i = 0; i < sizeof(entry); i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + channel + 1u + i, entry[i]);
    }
}

void final_stage_clear_set_hdma_table(MmxState *s) {
    uint8_t step = (uint8_t)(mmx_dp_r8(s, SCENE_COLOR_STEP) << 1);
    uint16_t table = mmx_rom_r16(s, s->db, (uint16_t)(0x8988u + step));
    mmx_wram_w16(s, WRAM_HDMA_CHANNEL_TABLE + 3u + mmx_dp_r8(s, SCENE_CHANNEL), table);
}

void final_stage_clear_scene_setup(MmxState *s) {
    static const uint8_t lists[] = { 0x6Au, 0x6Cu, 0x6Eu, 0x70u };
    object_ram_clear(s);
    hdma_channels_clear(s);
    screen_registers_reset(s);
    dp_inc8(s, OBJ_ACTIVE);
    mmx_dp_w8(s, SCENE_STATE, 0x02u);
    mmx_wram_w8(s, SCENE_OBJ_SETS, 0x04u);
    mmx_wram_w8(s, SCENE_OBJ_TILES, 0x04u);
    uint16_t dp = scene_page_zero(s);
    for (size_t i = 0; i < sizeof(lists); i++) {
        scene_graphics_and_yield(s, lists[i]);
    }
    scene_palette(s, 0x01F6u);
    scene_palette_at(s, 0x40u, 0x01F2u);
    scene_palette(s, 0x0000u);
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x00u);
    fade_in_task_start(s);
    s->dp = dp;
    mmx_dp_w16(s, SCENE_TIMER, 0x02D0u);
}

void final_stage_clear_flash_palette(MmxState *s) {
    if (!enemy_timer16_done(s, SCENE_TIMER)) {
        scene_palette(s, (uint16_t)(0x01F6u + (mmx_wram_r8(s, WRAM_FRAME_COUNTER_LOADING) & 0x02u)));
        return;
    }
    scene_palette(s, 0x01F8u);
    mmx_dp_w8(s, SCENE_STATE, 0x04u);
    scene_color_math(s, 0x00u, 0x32u);
    mmx_dp_w8(s, SCENE_COLOR_STEP, 0x00u);
    hdma_channel_add_coldata(s);
    scene_sound(s, 0x21u);
}

void final_stage_clear_hdma_step(MmxState *s) {
    if (!every_fourth_frame(s)) {
        return;
    }
    final_stage_clear_set_hdma_table(s);
    if (dp_inc8(s, SCENE_COLOR_STEP) < 0x14u) {
        return;
    }
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + mmx_dp_r8(s, SCENE_CHANNEL), 0x00u);
    scene_color(s, 0x1Fu);
    next_state(s, 0x06u, SCENE_TIMER, 0x3Cu);
}

void final_stage_clear_fade_coldata(MmxState *s) {
    if (dp_dec8(s, SCENE_TIMER) != 0u) {
        return;
    }
    mmx_dp_w8(s, SCENE_TIMER, 0x02u);
    uint8_t color = (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_RED) - 1u);
    scene_color(s, color);
    if (color == 0u) {
        scene_color_math(s, 0x00u, 0x00u);
        next_state(s, 0x08u, SCENE_TIMER, 0x3Cu);
    }
}

void final_stage_clear_play_music(MmxState *s) {
    if (dp_dec8(s, SCENE_TIMER) == 0u) {
        scene_song(s, 0x2Cu);
        next_state(s, 0x0Au, SCENE_TIMER, 0x3Cu);
    }
}

void final_stage_clear_start_text(MmxState *s) {
    if (dp_dec8(s, SCENE_TIMER) == 0u) {
        scene_text(s, 0x60u);
        mmx_wram_w8(s, 0x1F34u, 0x01u);
        mmx_wram_w8(s, 0x1F37u, 0x01u);
        mmx_dp_w8(s, SCENE_STATE, 0x0Cu);
    }
}

void final_stage_clear_wait_text(MmxState *s) {
    wram_inc8(s, WRAM_FRAME_COUNTER_EFFECTIVE);
    if (mmx_wram_r8(s, SCENE_TEXT_TASK) == 0u) {
        mmx_dp_w8(s, OBJ_ACTIVE, 0x00u);
        scene_fade_music(s, 0x03u);
    }
}

void final_stage_clear_queue_armor_tiles(MmxState *s) {
    uint8_t parts = (uint8_t)(mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x05u);
    uint16_t source = (uint16_t)(0x88E8u + ((parts >> 1) | (parts & 0x01u)) * 0x28u);
    uint16_t vram = 0x5172u;
    uint8_t at = mmx_wram_r8(s, WRAM_VRAM_QUEUE_SIZE);
    for (uint32_t row = 0; row < 5u; row++) {
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + at, 0x80u);
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + 1u + at, vram);
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + 3u + at, 0x0008u);
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + 5u + at, source);
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + 7u + at, 0x86u);
        vram = (uint16_t)(vram + 0x20u);
        source = (uint16_t)(source + 8u);
        at = (uint8_t)(at + 8u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, source);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, vram);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0000u);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE_SIZE, at);
}

void final_stage_clear_player_init(MmxState *s) {
    mmx_dp_w8(s, SCENE_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, 0x20u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    mmx_dp_w8(s, OBJ_GFX_SET, 0xFFu);
    mmx_dp_w8(s, OBJ_ANIM, 0x00u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, SPRITE_SET_PLAYER);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0000u);
    mmx_dp_w16(s, OBJ_X_POS, 0x00A0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xF800u);
    enemy_anim_start(s, 0x47u);
    object_queue_sprite_tiles(s);
    mmx_dp_w8(s, 0x1Fu, 0x0Au);
    scene_sound(s, 0x0Eu);
}

void final_stage_clear_player_fall(MmxState *s) {
    object_apply_speed_y(s);
    if (dp_dec8(s, 0x1Fu) == 0u) {
        next_state(s, 0x04u, 0x1Eu, 0x1Eu);
        final_stage_clear_queue_armor_tiles(s);
    }
    object_update_visibility(s);
}

void final_stage_clear_player_wait(MmxState *s) {
    if (dp_dec8(s, 0x1Eu) == 0u) {
        next_state(s, 0x06u, 0x1Fu, 0x40u);
    }
}

void final_stage_clear_player_pan(MmxState *s) {
    if (every_fourth_frame(s)) {
        mmx_wram_w16(s, WRAM_CAMERA_X, (uint16_t)(mmx_wram_r16(s, WRAM_CAMERA_X) - 1u));
        if (dp_dec8(s, 0x1Fu) == 0u) {
            mmx_dp_w8(s, SCENE_STATE, 0x08u);
        }
    }
}

void final_stage_clear_player_update(MmxState *s) {
    s->dp = PLAYER_PAGE;
    switch (mmx_dp_r8(s, SCENE_STATE)) {
        case 0x00u: final_stage_clear_player_init(s); break;
        case 0x02u: final_stage_clear_player_fall(s); break;
        case 0x04u: final_stage_clear_player_wait(s); break;
        case 0x06u: final_stage_clear_player_pan(s); break;
        default: break;
    }
}

void final_stage_clear_spawn_explosion(MmxState *s) {
    if (!every_fourth_frame(s)) {
        return;
    }
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    uint8_t kind = (uint8_t)(enemy_random(s, 0x0001u) << 1);
    mmx_wram_w8(s, WRAM_SCRATCH, kind);
    mmx_wram_w8(s, slot + OBJ_TYPE, (uint8_t)(kind * 3u));
    uint16_t up = enemy_random(s, 0x001Fu);
    mmx_wram_w16(s, slot + OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - up));
    uint16_t across = enemy_random(s, 0x003Fu);
    uint16_t distance = (uint16_t)(across >> 1);
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    mmx_wram_w16(s, slot + OBJ_X_POS, (uint16_t)((across & 0x01u) ? x - distance : x + distance));
    scene_sound(s, (uint8_t)(0x93u + enemy_random(s, 0x0003u)));
}

void final_stage_clear_fortress_init(MmxState *s) {
    mmx_dp_w8(s, SCENE_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, 0x2Bu);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0xADu);
    enemy_anim_start(s, 0x07u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w16(s, OBJ_X_POS, 0x0070u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0070u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0xFFF8u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFFE0u);
    mmx_dp_w16(s, 0x0Cu, 0x02D0u);
    object_update_visibility(s);
}

void final_stage_clear_fortress_sink(MmxState *s) {
    object_update_visibility(s);
    object_apply_speed(s);
    if (enemy_timer16_done(s, 0x0Cu)) {
        next_state(s, 0x04u, 0x0Cu, 0x3Cu);
    }
    final_stage_clear_spawn_explosion(s);
}

void final_stage_clear_fortress_hold(MmxState *s) {
    object_update_visibility(s);
    if (dp_dec8(s, 0x0Cu) == 0u) {
        mmx_dp_w8(s, SCENE_STATE, 0x06u);
    }
}

void final_stage_clear_fortress_update(MmxState *s) {
    s->dp = FORTRESS_PAGE;
    switch (mmx_dp_r8(s, SCENE_STATE)) {
        case 0x00u: final_stage_clear_fortress_init(s); break;
        case 0x02u: final_stage_clear_fortress_sink(s); break;
        case 0x04u: final_stage_clear_fortress_hold(s); break;
        default: break;
    }
}

void final_stage_clear_effect_step(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        dp_inc8(s, OBJ_STATE);
        mmx_dp_w8(s, OBJ_ATTR, 0x29u);
        mmx_dp_w8(s, OBJ_ANIM, 0xADu);
        enemy_anim_start(s, mmx_dp_r8(s, OBJ_TYPE));
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    }
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        object_delete_keep_record(s);
    } else {
        object_update_visibility(s);
    }
}

void final_stage_clear_effects_update(MmxState *s) {
    for (uint16_t slot = 0x1928u; slot < 0x1D08u; slot = (uint16_t)(slot + 0x20u)) {
        s->dp = slot;
        if (mmx_dp_r16(s, OBJ_ACTIVE) != 0u) {
            final_stage_clear_effect_step(s);
        }
    }
}

void final_stage_clear_bg_obj_init(MmxState *s) {
    mmx_dp_w8(s, SCENE_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, 0x29u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0xADu);
    enemy_anim_start(s, 0x01u);
    mmx_dp_w8(s, 0x1Fu, 0xFFu);
    mmx_dp_w16(s, OBJ_Y_POS, 0x00D0u);
    mmx_dp_w16(s, OBJ_X_POS, 0x0060u);
}

void final_stage_clear_bg_obj_wait(MmxState *s) {
    if (dp_dec8(s, 0x1Fu) == 0u) {
        next_state(s, 0x04u, 0x1Fu, 0x7Fu);
    }
}

static void bg_obj_step(MmxState *s, uint8_t timer, uint8_t anim, uint8_t state) {
    object_anim_advance(s);
    if (dp_dec8(s, 0x1Fu) == 0u) {
        mmx_dp_w8(s, 0x1Fu, timer);
        enemy_anim_start(s, anim);
        mmx_dp_w8(s, SCENE_STATE, state);
    }
    object_update_visibility(s);
}

void final_stage_clear_bg_obj_step_1(MmxState *s) {
    bg_obj_step(s, 0x7Fu, 0x02u, 0x06u);
}

void final_stage_clear_bg_obj_step_2(MmxState *s) {
    bg_obj_step(s, 0x5Au, 0x03u, 0x08u);
}

void final_stage_clear_bg_obj_step_3(MmxState *s) {
    bg_obj_step(s, 0x5Au, 0x04u, 0x0Au);
}

void final_stage_clear_bg_obj_step_4(MmxState *s) {
    bg_obj_step(s, 0x00u, 0x05u, 0x0Cu);
}

void final_stage_clear_bg_obj_anim(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, SCENE_STATE, 0x0Eu);
    }
    object_update_visibility(s);
}

void final_stage_clear_bg_obj_update(MmxState *s) {
    s->dp = BG_OBJ_PAGE;
    switch (mmx_dp_r8(s, SCENE_STATE)) {
        case 0x00u: final_stage_clear_bg_obj_init(s); break;
        case 0x02u: final_stage_clear_bg_obj_wait(s); break;
        case 0x04u: final_stage_clear_bg_obj_step_1(s); break;
        case 0x06u: final_stage_clear_bg_obj_step_2(s); break;
        case 0x08u: final_stage_clear_bg_obj_step_3(s); break;
        case 0x0Au: final_stage_clear_bg_obj_step_4(s); break;
        case 0x0Cu: final_stage_clear_bg_obj_anim(s); break;
        default: break;
    }
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, FORTRESS_PAGE + OBJ_X_POS));
}

void final_stage_clear_cliff_update(MmxState *s) {
    s->dp = CLIFF_PAGE;
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        dp_inc8(s, OBJ_STATE);
        mmx_dp_w8(s, OBJ_ATTR, 0x01u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
        mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
        mmx_dp_w8(s, OBJ_ANIM, 0xADu);
        enemy_anim_start(s, 0x08u);
        mmx_dp_w16(s, OBJ_X_POS, 0x005Du);
        mmx_dp_w16(s, OBJ_Y_POS, 0x00DFu);
    }
    object_update_visibility(s);
}

static void run_scene_state(MmxState *s) {
    s->dp = SCENE_PAGE;
    switch (mmx_dp_r8(s, SCENE_STATE)) {
        case 0x00u: final_stage_clear_scene_setup(s); break;
        case 0x02u: final_stage_clear_flash_palette(s); break;
        case 0x04u: final_stage_clear_hdma_step(s); break;
        case 0x06u: final_stage_clear_fade_coldata(s); break;
        case 0x08u: final_stage_clear_play_music(s); break;
        case 0x0Au: final_stage_clear_start_text(s); break;
        case 0x0Cu: final_stage_clear_wait_text(s); break;
        default: break;
    }
}

void final_stage_clear_scene(MmxState *s) {
    uint16_t saved_dp = s->dp;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    s->m8 = true;
    s->x8 = true;
    mmx_wram_w8(s, SCENE_PAGE + SCENE_STATE, 0x00u);
    for (;;) {
        run_scene_state(s);
        final_stage_clear_player_update(s);
        final_stage_clear_fortress_update(s);
        final_stage_clear_effects_update(s);
        final_stage_clear_bg_obj_update(s);
        final_stage_clear_cliff_update(s);
        s->dp = 0x0000u;
        s->m8 = true;
        s->x8 = true;
        oam_build(s);
        if (mmx_wram_r8(s, SCENE_PAGE + OBJ_ACTIVE) == 0u) {
            break;
        }
        task_yield(s);
    }
    fade_out(s);
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x80u);
    mmx_reg_w8(s, HW_INIDISP, 0x80u);
    object_ram_clear(s);
    hdma_channels_clear(s);
    screen_clear_and_yield(s);
    screen_registers_reset(s);
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x00u);
    s->dp = saved_dp;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}
