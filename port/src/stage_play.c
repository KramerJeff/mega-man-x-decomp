#include <string.h>

#include "mmx_scene.h"

#define GOAL_Y 0x00D7u
#define INTRO_TIMER 0x00D7u
#define INTRO_STEP 0x00D9u
#define SCROLL_SPEED 0x00D9u
#define SCROLL_SPEED_BG2 0x00DBu
#define SCROLL_ACCEL 0x00DDu
#define SCROLL_ACCEL_BG2 0x00DFu
#define OBJ_LIST 0x1928u
#define READY_OBJECT (OBJ_LIST + 0x3C0u)
#define PLAYER_PAGE 0x0BA8u
#define CONTINUE_FLAG 0x1F82u
#define SECRET_FLAGS 0x1F7Cu
#define NO_PAUSE 0x1F3Bu
#define NO_CONTROL 0x1F31u
#define PLAYER_GONE 0x1F0Bu
#define BLINK 0x1F30u
#define SPRITE_COPY 0x1B400u
#define SIGMA_BEATEN 0x04u
#define BOSS_INTRO_LEVEL 0x0Du

static void set_step(MmxState *s, uint8_t step) {
    mmx_wram_w8(s, WRAM_PLAY_STEP, step);
}

static void set_state(MmxState *s, uint8_t substate, uint8_t step) {
    mmx_wram_w8(s, WRAM_PLAY_SUBSTATE, substate);
    mmx_wram_w8(s, WRAM_PLAY_STEP, step);
    mmx_wram_w8(s, WRAM_PLAY_SUBSTEP, 0x00u);
}

static void queue_sound(MmxState *s, uint8_t sound) {
    s->a = sound;
    apu_queue_sound(s);
}

static void play_song(MmxState *s, uint8_t song) {
    s->a = song;
    apu_play_song(s);
}

static void fade_music(MmxState *s, uint8_t speed) {
    s->y = speed;
    apu_queue_command_f6(s);
}

static uint8_t level_data(const MmxState *s, uint16_t table) {
    return mmx_rom_r8(s, s->db, (uint16_t)(table + mmx_wram_r8(s, WRAM_LEVEL_ID)));
}

static void shift_level(MmxState *s, uint8_t amount) {
    mmx_wram_w8(s, WRAM_LEVEL_ID, (uint8_t)(mmx_wram_r8(s, WRAM_LEVEL_ID) + amount));
}

static void level_graphics(MmxState *s, uint8_t first) {
    scene_graphics(s, (uint8_t)((mmx_wram_r8(s, WRAM_LEVEL_ID) << 1) + first));
}

static void update_effects(MmxState *s) {
    uint16_t dp = s->dp;
    obj_list_1928_update(s);
    s->dp = dp;
    s->m8 = true;
    s->x8 = true;
}

static void place_player(MmxState *s) {
    uint16_t dp = s->dp;
    s->dp = PLAYER_PAGE;
    checkpoint_place_object_long(s);
    s->dp = dp;
    s->m8 = true;
    s->x8 = true;
}

void stage_scroll_in_start(MmxState *s) {
    uint16_t goal = mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y);
    mmx_wram_w16(s, GOAL_Y, goal);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, (uint16_t)(goal - 0x0100u));
    mmx_wram_w16(s, WRAM_CAMERA_PREV_Y, (uint16_t)(goal - 0x0120u));
}

bool stage_scroll_in_step(MmxState *s) {
    uint16_t goal = mmx_wram_r16(s, GOAL_Y);
    uint16_t y = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0020u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, y);
    if (y == goal || ((y - goal) & 0x8000u) != 0u) {
        stage_objects_spawn_scroll(s);
        return false;
    }
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, goal);
    mmx_wram_w16(s, WRAM_CAMERA_PREV_Y, goal);
    return true;
}

void weapon_energy_clear_all(MmxState *s) {
    memset(&s->wram[WRAM_WEAPON_ENERGY], 0, 18u);
}

void weapon_energy_refill_all_owned(MmxState *s) {
    for (uint32_t weapon = 0u; weapon < 18u; weapon += 2u) {
        if (mmx_wram_r16(s, WRAM_WEAPON_ENERGY + weapon) & 0x4000u) {
            mmx_wram_w16(s, WRAM_WEAPON_ENERGY + weapon, 0xDC00u);
        }
    }
}

void weapons_all_owned(MmxState *s) {
    uint8_t owned = 0u;
    for (uint32_t weapon = 0u; weapon < 8u; weapon++) {
        if (mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 1u + weapon * 2u) & 0x40u) {
            owned = (uint8_t)(owned | (1u << weapon));
        }
    }
    mmx_wram_w8(s, WRAM_SCRATCH, owned);
    s->a = owned;
    s->z = owned == 0xFFu;
}

void sprite_state_save(MmxState *s) {
    memcpy(&s->wram[SPRITE_COPY], &s->wram[0x00E3u], 0x000Au);
    memcpy(&s->wram[SPRITE_COPY + 0x000Au], &s->wram[WRAM_SPRITE_LISTS], 0x0180u);
}

void sprite_state_restore(MmxState *s) {
    memcpy(&s->wram[0x00E3u], &s->wram[SPRITE_COPY], 0x000Au);
    memcpy(&s->wram[WRAM_SPRITE_LISTS], &s->wram[SPRITE_COPY + 0x000Au], 0x0180u);
}

void shots_push_off_screen(MmxState *s) {
    uint16_t x = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0180u);
    mmx_wram_w16(s, WRAM_SCRATCH, x);
    for (uint32_t entry = 0x40u; entry < 0xC0u; entry += 2u) {
        uint16_t slot = mmx_wram_r16(s, WRAM_SPRITE_LISTS + entry);
        bool player_shot = slot >= 0x1228u && slot < 0x1428u;
        bool effect = slot >= 0x0C98u && slot < 0x0E18u;
        if (player_shot || effect) {
            mmx_wram_w16(s, slot + OBJ_X_POS, x);
        }
    }
}

void boss_intro_palette_backup(MmxState *s) {
    memcpy(&s->wram[WRAM_PALETTE_BUFFER + 0x1C0u], &s->wram[WRAM_PALETTE_BUFFER + 0x1A0u], 0x20u);
}

void boss_intro_palette_restore(MmxState *s) {
    memcpy(&s->wram[WRAM_PALETTE_BUFFER + 0x1A0u], &s->wram[WRAM_PALETTE_BUFFER + 0x1C0u], 0x20u);
    wram_inc8(s, WRAM_PALETTE_UPLOAD_FLAG);
}

void boss_intro_objects_update(MmxState *s) {
    uint16_t dp = s->dp;
    obj_list_1928_update(s);
    camera_update(s);
    bg2_scroll_update(s);
    s->dp = dp;
    s->m8 = true;
    s->x8 = true;
}

static void scroll_faster(MmxState *s, uint32_t position, uint32_t speed_at, uint32_t accel_at) {
    uint16_t speed = (uint16_t)(mmx_wram_r16(s, speed_at) + mmx_wram_r16(s, accel_at));
    mmx_wram_w16(s, speed_at, speed);
    scene_scroll(s, position, speed);
    mmx_wram_w8(s, WRAM_SCRATCH, (speed & 0x8000u) ? 0xFFu : 0x00u);
}

void boss_intro_scroll_y(MmxState *s) {
    scroll_faster(s, WRAM_OBJ_CAMERA_Y - 1u, SCROLL_SPEED, SCROLL_ACCEL);
    scroll_faster(s, WRAM_BG2_CAMERA_Y - 1u, SCROLL_SPEED_BG2, SCROLL_ACCEL_BG2);
}

void stage_load_at_checkpoint(MmxState *s) {
    s->x8 = false;
    mmx_wram_w8(s, WRAM_NMI_FRAME_MODE, 0x00u);
    checkpoint_record_offset(s);
    uint16_t record = s->x;
    mmx_wram_w8(s, WRAM_STAGE_GFX_VARIANT, mmx_rom_r8(s, s->db, (uint16_t)(0xA780u + record)));
    mmx_wram_w8(s, WRAM_STAGE_VRAM_VARIANT, mmx_rom_r8(s, s->db, (uint16_t)(0xA781u + record)));
    mmx_wram_w8(s, WRAM_STAGE_PALETTE_VARIANT, mmx_rom_r8(s, s->db, (uint16_t)(0xA782u + record)));
    s->x8 = true;
    mmx_wram_w8(s, PLAYER_GONE, 0x00u);
    mmx_wram_w8(s, SCENE_OBJ_SETS, 0x04u);
    mmx_wram_w8(s, SCENE_OBJ_TILES, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_HEALTH, 0xA0u);
    mmx_wram_w8(s, 0x1F0Eu, 0x00u);
    mmx_wram_w8(s, 0x1F0Fu, 0x00u);
    gfx_set_tables_clear(s);
    scene_palette(s, 0x0012u);
    scene_palette(s, (uint8_t)((mmx_wram_r8(s, WRAM_LEVEL_ID) << 1) + 0x60u));
    stage_layout_load(s);
    s->x = 0x0000u;
    vram_write_solid_tiles(s);
    task_yield(s);
    checkpoint_place_cameras(s);
    bg1_draw_screen(s);
    bg2_draw_screen(s);
    task_yield(s);
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) == 0x05u && mmx_wram_r8(s, WRAM_STAGE_GFX_VARIANT) != 0u) {
        mmx_wram_w16(s, WRAM_BG2_CAMERA_X, (uint16_t)(mmx_wram_r16(s, WRAM_BG2_CAMERA_X) + 0x0100u));
        bg2_draw_screen(s);
        task_yield(s);
    }
    scene_palette_at(s, 0x10u, 0x0000u);
    scene_palette_at(s, 0x30u, 0x0040u);
    scene_graphics(s, 0x00u);
    scene_palette_at(s, 0x20u, 0x001Cu);
    scene_palette(s, 0x00A0u);
    task_yield(s);
    stage_gfx_load_task_start(s);
    scene_wait_clear(s, SCENE_GFX_TASK);
    stage_vram_upload_task_start(s);
    scene_wait_clear(s, SCENE_VRAM_TASK);
    stage_palettes_load(s);
    wram_inc8(s, SCENE_CAMERA_ON);
    wram_inc8(s, SCENE_BG2_ON);
    stage_object_lists_load(s);
}

void stage_check_pause(MmxState *s) {
    if (mmx_wram_r8(s, NO_PAUSE) != 0u || (mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u ||
        (mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 5u) & 0x10u) == 0u) {
        return;
    }
    queue_sound(s, 0xF1u);
    mmx_wram_w8(s, WRAM_PAUSE_REQUEST, 0x01u);
    sprite_state_save(s);
    oam_build(s);
    queue_sound(s, 0xF1u);
    s->x = 0x0001u;
    s->y = 0x0002u;
    fade_out_steps(s);
    s->a = 0x0042u;
    task_kill_mask(s);
    mmx_wram_w8(s, GOAL_Y, mmx_wram_r8(s, WRAM_NMI_FRAME_MODE));
    mmx_wram_w8(s, WRAM_NMI_FRAME_MODE, 0x00u);
    s->y = 0x0080u;
    apu_queue_command_ff(s);
    pause_menu_state_reset(s);
}

static void skip_boss_intro(MmxState *s) {
    set_step(s, 0x16u);
    mmx_wram_w8(s, WRAM_BOSS_INTRO_SKIPPED, 0x16u);
}

static void place_intro_objects(MmxState *s) {
    static const uint8_t params[] = { 0x04u, 0x05u, 0x04u };
    for (uint32_t i = 0; i < 4u; i++) {
        uint32_t slot = OBJ_LIST + i * 0x20u;
        wram_inc8(s, slot + OBJ_ACTIVE);
        mmx_wram_w8(s, slot + OBJ_TYPE, 0x10u);
        mmx_wram_w8(s, slot + OBJ_ATTR, 0x30u);
        mmx_wram_w8(s, slot + OBJ_PARAM, i < 3u ? params[i] : level_data(s, 0x88D6u));
        mmx_wram_w16(s, slot + OBJ_X_POS, 0x0080u);
        mmx_wram_w16(s, slot + OBJ_Y_POS, 0x0070u);
    }
    mmx_wram_w8(s, OBJ_LIST + 0x60u + OBJ_SUB_STATE, 0x02u);
}

void stage_intro_check(MmxState *s) {
    mmx_wram_w8(s, WRAM_BOSS_INTRO_SKIPPED, 0x00u);
    uint8_t level = mmx_wram_r8(s, WRAM_LEVEL_ID);
    if (level == 0u || level_data(s, 0x88C0u) == 0u || level >= 0x09u) {
        skip_boss_intro(s);
        return;
    }
    weapons_all_owned(s);
    if ((s->a & level_data(s, 0x88CDu)) != 0u) {
        skip_boss_intro(s);
        return;
    }
    set_step(s, 0x02u);
    scene_solid_tiles(s);
    scene_palette(s, 0x0012u);
    mmx_wram_w16(s, WRAM_PALETTE_BUFFER, 0x0000u);
    wram_inc8(s, WRAM_PALETTE_UPLOAD_FLAG);
    scene_clear_screen(s);
    mmx_reg_w8(s, HW_BGMODE, 0x01u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x10u);
    mmx_wram_w8(s, SCENE_OBJ_SETS, 0x04u);
    mmx_wram_w8(s, SCENE_OBJ_TILES, 0x04u);
    gfx_set_tables_clear(s);
    task_yield(s);
    scene_palette(s, 0x00A2u);
    level_graphics(s, 0x2Eu);
    task_yield(s);
    shift_level(s, BOSS_INTRO_LEVEL);
    stage_layout_load(s);
    shift_level(s, (uint8_t)(0u - BOSS_INTRO_LEVEL));
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, 0x0000u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0000u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, 0x0200u);
    wram_inc8(s, SCENE_DRAW_BG1);
    bg1_draw_screen(s);
    bg2_draw_screen(s);
    scene_start_cameras(s);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x10u);
    scene_color_math(s, 0x00u, 0x00u);
    scene_color(s, 0x00u);
    mmx_wram_w8(s, WRAM_STAGE_GFX_VARIANT, 0x00u);
    shift_level(s, BOSS_INTRO_LEVEL);
    stage_gfx_load_task_start(s);
    scene_wait_clear(s, SCENE_GFX_TASK);
    shift_level(s, (uint8_t)(0u - BOSS_INTRO_LEVEL));
    boss_intro_palette_backup(s);
    scene_palette_at(s, 0x50u, 0x0154u);
    place_intro_objects(s);
    play_song(s, 0x22u);
    mmx_wram_w8(s, INTRO_TIMER, 0x58u);
    mmx_wram_w8(s, INTRO_STEP, 0x00u);
    update_effects(s);
    scene_set_bits(s, OBJ_LIST + 0x40u + OBJ_ATTR, 0x40u);
    fade_in(s);
}

void boss_intro_step_2_wait_flash(MmxState *s) {
    boss_intro_objects_update(s);
    uint8_t cue = mmx_wram_r8(s, INTRO_STEP);
    if (mmx_rom_r8(s, s->db, (uint16_t)(0x88BDu + cue)) == mmx_wram_r8(s, INTRO_TIMER)) {
        wram_inc8(s, INTRO_STEP);
        queue_sound(s, 0x1Fu);
    }
    uint8_t timer = (uint8_t)(mmx_wram_r8(s, INTRO_TIMER) - 1u);
    mmx_wram_w8(s, INTRO_TIMER, timer);
    if (timer == 0u) {
        set_step(s, 0x04u);
        queue_sound(s, 0x1Fu);
        mmx_wram_w8(s, INTRO_TIMER, 0xE0u);
        mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x37u);
    }
    oam_build(s);
}

void boss_intro_step_4_fade_white(MmxState *s) {
    uint8_t color = (uint8_t)(mmx_wram_r8(s, INTRO_TIMER) + 1u);
    mmx_wram_w8(s, INTRO_TIMER, color);
    if (color == 0xFFu) {
        set_step(s, 0x06u);
        mmx_wram_w8(s, INTRO_STEP, 0x10u);
    }
    scene_color(s, color);
    boss_intro_objects_update(s);
    oam_build(s);
}

void boss_intro_step_6_show_boss(MmxState *s) {
    uint8_t wait = (uint8_t)(mmx_wram_r8(s, INTRO_STEP) - 1u);
    mmx_wram_w8(s, INTRO_STEP, wait);
    if (wait != 0u) {
        return;
    }
    uint32_t boss = OBJ_LIST + 0x60u;
    set_step(s, 0x08u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    boss_intro_palette_restore(s);
    wram_inc8(s, boss + OBJ_ACTIVE);
    mmx_wram_w8(s, boss + OBJ_STATE, 0x00u);
    mmx_wram_w8(s, boss + OBJ_PARAM, level_data(s, 0x88D6u));
    mmx_wram_w8(s, boss + OBJ_SUB_STATE, 0x04u);
    mmx_wram_w16(s, WRAM_PALETTE_BUFFER, 0x4D43u);
    wram_inc8(s, WRAM_PALETTE_UPLOAD_FLAG);
    boss_intro_objects_update(s);
    boss_intro_objects_update(s);
    oam_build(s);
}

void boss_intro_step_8_fade_back(MmxState *s) {
    uint8_t color = (uint8_t)(mmx_wram_r8(s, INTRO_TIMER) - 1u);
    mmx_wram_w8(s, INTRO_TIMER, color);
    if (color == 0xE0u) {
        set_step(s, 0x0Au);
        mmx_wram_w16(s, SCROLL_SPEED, 0x0200u);
        mmx_wram_w16(s, SCROLL_SPEED_BG2, 0xFE00u);
        mmx_wram_w16(s, SCROLL_ACCEL, 0x00C0u);
        mmx_wram_w16(s, SCROLL_ACCEL_BG2, 0xFF40u);
    }
    scene_color(s, color);
}

void boss_intro_step_a_scroll_accel(MmxState *s) {
    boss_intro_scroll_y(s);
    if ((int16_t)mmx_wram_r16(s, SCROLL_SPEED) > 0x0400) {
        mmx_wram_w16(s, SCROLL_SPEED, 0x0400u);
    }
    if ((int16_t)mmx_wram_r16(s, SCROLL_SPEED_BG2) <= -0x0400) {
        mmx_wram_w16(s, SCROLL_SPEED_BG2, 0xFC00u);
    }
    if (mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) >= 0x00E0u) {
        mmx_wram_w16(s, SCROLL_ACCEL, 0xFFD8u);
        mmx_wram_w16(s, SCROLL_ACCEL_BG2, 0x0028u);
        set_step(s, 0x0Cu);
    }
    boss_intro_objects_update(s);
}

void boss_intro_step_c_scroll_decel(MmxState *s) {
    boss_intro_scroll_y(s);
    if (mmx_wram_r16(s, SCROLL_SPEED) & 0x8000u) {
        set_step(s, 0x0Eu);
        mmx_wram_w16(s, SCROLL_SPEED, 0xFC00u);
        mmx_wram_w16(s, SCROLL_SPEED_BG2, 0x0400u);
        mmx_wram_w16(s, SCROLL_ACCEL, 0x0000u);
        mmx_wram_w16(s, SCROLL_ACCEL_BG2, 0x0000u);
    }
    boss_intro_objects_update(s);
}

void boss_intro_step_e_show_name(MmxState *s) {
    boss_intro_scroll_y(s);
    if (mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) <= 0x0100u) {
        uint32_t boss = OBJ_LIST;
        uint32_t name = OBJ_LIST + 0xA0u;
        mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, 0x0100u);
        mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, 0x0100u);
        queue_sound(s, 0x20u);
        s->a = (uint8_t)(mmx_wram_r8(s, WRAM_LEVEL_ID) + 0x37u);
        text_print(s);
        set_step(s, 0x10u);
        wram_inc8(s, boss + OBJ_ACTIVE);
        wram_inc8(s, name + OBJ_ACTIVE);
        mmx_wram_w8(s, boss + OBJ_STATE, 0x00u);
        mmx_wram_w8(s, boss + OBJ_SUB_STATE, 0x02u);
        mmx_wram_w8(s, boss + OBJ_TYPE, 0x10u);
        mmx_wram_w8(s, name + OBJ_TYPE, 0x33u);
        mmx_wram_w8(s, boss + OBJ_PARAM, (uint8_t)(level_data(s, 0x88D6u) + 1u));
        mmx_wram_w8(s, INTRO_TIMER, level_data(s, 0x88DFu));
        mmx_wram_w8(s, name + OBJ_PARAM, 0x13u);
        mmx_wram_w8(s, WRAM_PLAYER_HEALTH, 0x13u);
        mmx_wram_w16(s, boss + OBJ_X_POS, 0x0080u);
        mmx_wram_w16(s, name + OBJ_X_POS, 0x0080u);
        mmx_wram_w16(s, boss + OBJ_Y_POS, 0x0170u);
        mmx_wram_w16(s, name + OBJ_Y_POS, 0x0170u);
    }
    boss_intro_objects_update(s);
}

void boss_intro_step_10_clear_bar(MmxState *s) {
    uint8_t timer = (uint8_t)(mmx_wram_r8(s, INTRO_TIMER) - 1u);
    mmx_wram_w8(s, INTRO_TIMER, timer);
    if (timer != 0u) {
        boss_intro_objects_update(s);
        oam_build(s);
        return;
    }
    mmx_wram_w8(s, INTRO_TIMER, 0x21u);
    set_step(s, 0x12u);
    for (uint32_t i = 0; i < 4u; i++) {
        uint32_t slot = OBJ_LIST + 0x20u + i * 0x20u;
        mmx_wram_w8(s, slot + OBJ_ACTIVE, 0x00u);
        mmx_wram_w16(s, slot + OBJ_STATE, 0x0000u);
        mmx_wram_w8(s, slot + OBJ_TYPE, 0x1Du);
        mmx_wram_w8(s, slot + OBJ_ATTR, 0x00u);
        mmx_wram_w8(s, slot + OBJ_PARAM, (uint8_t)i);
    }
}

void boss_intro_wait_exit(MmxState *s) {
    uint8_t timer = (uint8_t)(mmx_wram_r8(s, INTRO_TIMER) - 1u);
    mmx_wram_w8(s, INTRO_TIMER, timer);
    if (timer == 0u) {
        set_step(s, 0x14u);
        mmx_wram_w8(s, INTRO_TIMER, 0x78u);
        return;
    }
    boss_intro_objects_update(s);
    oam_build(s);
}

void boss_intro_wait_end(MmxState *s) {
    if (((mmx_wram_r8(s, WRAM_PAD1_HELD) | mmx_wram_r8(s, WRAM_PAD1_HELD_HI)) & 0xF0u) == 0u) {
        uint8_t timer = (uint8_t)(mmx_wram_r8(s, INTRO_TIMER) - 1u);
        mmx_wram_w8(s, INTRO_TIMER, timer);
        if (timer != 0u) {
            return;
        }
    }
    set_step(s, 0x16u);
    fade_out(s);
}

void stage_load(MmxState *s) {
    mmx_reg_w8(s, HW_BGMODE, 0x09u);
    mmx_wram_w8(s, 0xFFC6u, 0x01u);
    scene_solid_tiles(s);
    scene_clear_screen(s);
    scene_palette(s, 0x0012u);
    task_yield(s);
    s->x = 0x0001u;
    vram_write_solid_tiles(s);
    scene_graphics_and_yield(s, 0x20u);
    level_graphics(s, 0x04u);
    mmx_wram_w8(s, WRAM_CHECKPOINT, mmx_wram_r8(s, WRAM_ENDING_FLAG) != 0u ? 0x03u : 0x00u);
    weapon_energy_refill_all_owned(s);
    set_state(s, 0x04u, 0x00u);
}

void play_stage_intro(MmxState *s) {
    mmx_wram_w16(s, WRAM_CAMERA_PREV_Y, mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    mmx_wram_w16(s, 0x1EACu, mmx_wram_r16(s, WRAM_BG2_CAMERA_Y));
    switch (mmx_wram_r8(s, WRAM_PLAY_STEP)) {
        case 0x00u: stage_intro_check(s); break;
        case 0x02u: boss_intro_step_2_wait_flash(s); break;
        case 0x04u: boss_intro_step_4_fade_white(s); break;
        case 0x06u: boss_intro_step_6_show_boss(s); break;
        case 0x08u: boss_intro_step_8_fade_back(s); break;
        case 0x0Au: boss_intro_step_a_scroll_accel(s); break;
        case 0x0Cu: boss_intro_step_c_scroll_decel(s); break;
        case 0x0Eu: boss_intro_step_e_show_name(s); break;
        case 0x10u: boss_intro_step_10_clear_bar(s); break;
        case 0x12u: boss_intro_wait_exit(s); break;
        case 0x14u: boss_intro_wait_end(s); break;
        case 0x16u: stage_load(s); break;
        default: break;
    }
}

void stage_start(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_PLAY_SUBSTEP) == 0u) {
        wram_inc8(s, WRAM_PLAY_SUBSTEP);
        scene_solid_tiles(s);
        scene_graphics(s, 0x20u);
        screen_clear_and_yield(s);
        task_yield(s);
        mmx_wram_w8(s, WRAM_DEMO_STATE, 0x00u);
        scene_graphics(s, 0x2Au);
        if (mmx_wram_r8(s, CONTINUE_FLAG) == 0u) {
            stage_object_records_clear(s);
        }
        stage_load_at_checkpoint(s);
        mmx_wram_w8(s, CONTINUE_FLAG, 0x01u);
        stage_scroll_in_start(s);
        return;
    }
    if (!stage_scroll_in_step(s)) {
        return;
    }
    place_player(s);
    set_step(s, 0x02u);
    mmx_wram_w8(s, WRAM_PLAY_SUBSTEP, 0x00u);
    uint8_t song = level_data(s, 0x88B0u);
    if (mmx_wram_r8(s, WRAM_ENDING_FLAG) != 0u) {
        scene_palette(s, 0x01F4u);
        mmx_wram_w8(s, SCENE_OBJ_TILES, 0x04u);
        mmx_wram_w8(s, SCENE_OBJ_SETS, 0x04u);
        song = 0x2Du;
        mmx_wram_w8(s, NO_CONTROL, song);
        mmx_wram_w8(s, NO_PAUSE, song);
    }
    play_song(s, song);
}

void stage_ready(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_PLAY_SUBSTEP) == 0u) {
        wram_inc8(s, WRAM_PLAY_SUBSTEP);
        mmx_wram_w8(s, SCENE_OBJ_SETS, 0x04u);
        oam_build(s);
        wram_inc8(s, READY_OBJECT);
        mmx_wram_w8(s, READY_OBJECT + OBJ_TYPE, 0x0Au);
        if (mmx_wram_r8(s, WRAM_ENDING_FLAG) != 0u) {
            mmx_wram_w8(s, READY_OBJECT, 0x00u);
        }
        fade_in_task_start(s);
        return;
    }
    update_effects(s);
    oam_build(s);
    if (mmx_wram_r8(s, READY_OBJECT) == 0u) {
        set_step(s, 0x04u);
        mmx_wram_w8(s, WRAM_PLAY_SUBSTEP, 0x00u);
        wram_inc8(s, 0x1F26u);
    }
}

void stage_unpause(MmxState *s) {
    bool new_weapon = (mmx_wram_r8(s, WRAM_PAUSE_REQUEST) & 0x40u) != 0u;
    sprite_state_restore(s);
    if (new_weapon) {
        mmx_wram_w8(s, 0x0BB6u, 0x01u);
        shots_push_off_screen(s);
    }
    oam_build(s);
    mmx_wram_w8(s, WRAM_PAUSE_REQUEST, 0x00u);
}

void stage_paused_frame(MmxState *s) {
    uint8_t request = mmx_wram_r8(s, WRAM_PAUSE_REQUEST);
    if ((request & 0x80u) == 0u) {
        pause_menu_frame(s);
        return;
    }
    if (request & 0x01u) {
        set_step(s, 0x0Au);
        mmx_wram_w8(s, WRAM_PLAY_SUBSTEP, 0x00u);
        mmx_wram_w8(s, WRAM_BOSS_INTRO_SKIPPED, 0x0Au);
        return;
    }
    stage_unpause(s);
    mmx_wram_w8(s, WRAM_NMI_FRAME_MODE, mmx_wram_r8(s, GOAL_Y));
    s->x = 0x0001u;
    s->y = 0x0002u;
    fade_in_steps(s);
}

static void press_random_buttons(MmxState *s) {
    static const uint8_t offsets[] = { 0u, 1u, 4u, 5u };
    prng_next(s);
    for (size_t i = 0; i < sizeof(offsets); i++) {
        scene_set_bits(s, WRAM_PLAYER_PAD_DATA + offsets[i], (uint8_t)s->a);
    }
}

static void blink_screen(MmxState *s) {
    uint8_t blink = mmx_wram_r8(s, BLINK);
    if (blink == 0u) {
        return;
    }
    mmx_wram_w8(s, BLINK, blink == 0x80u ? 0x00u : 0x80u);
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, blink == 0x80u ? 0x0Fu : 0x0Eu);
}

void stage_play_frame(MmxState *s) {
    wram_inc8(s, WRAM_FRAME_COUNTER_EFFECTIVE);
    if (mmx_wram_r8(s, WRAM_ENDING_FLAG) == 0u) {
        player_pad_update(s);
    }
    if ((mmx_wram_r8(s, WRAM_COPY_CHECK_DAMAGE_COUNT) & mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x80u) != 0u) {
        press_random_buttons(s);
    }
    if (mmx_wram_r8(s, WRAM_PAUSE_REQUEST) != 0u) {
        stage_paused_frame(s);
        return;
    }
    prng_next(s);
    objects_update_all(s);
    stage_objects_spawn_scroll(s);
    stage_check_pause(s);
    oam_build(s);
    blink_screen(s);
    if (mmx_wram_r8(s, WRAM_PLAYER_HEALTH) == 0u) {
        set_step(s, 0x06u);
        memset(&s->wram[WRAM_PLAYER_PAD_DATA], 0, 6u);
    } else if (mmx_wram_r8(s, WRAM_ENDING_FLAG) & 0x80u) {
        set_step(s, 0x0Cu);
        mmx_wram_w8(s, WRAM_PLAY_SUBSTEP, 0x00u);
    } else if (mmx_wram_r8(s, WRAM_STAGE_EXIT) != 0u) {
        set_step(s, 0x08u);
    }
}

void stage_player_dead(MmxState *s) {
    wram_inc8(s, WRAM_FRAME_COUNTER_EFFECTIVE);
    objects_update_all(s);
    stage_objects_spawn_scroll(s);
    oam_build(s);
    if (mmx_wram_r8(s, PLAYER_GONE) == 0u) {
        return;
    }
    fade_music(s, 0x04u);
    queue_sound(s, 0xF1u);
    uint8_t lives = mmx_wram_r8(s, WRAM_LIVES);
    if (lives == 0u) {
        set_state(s, 0x0Au, 0x00u);
        return;
    }
    mmx_wram_w8(s, WRAM_LIVES, (uint8_t)(lives - 1u));
    set_state(s, 0x04u, 0x00u);
    fade_out(s);
    scene_solid_tiles(s);
    scene_clear_screen(s);
}

void stage_clear_wait(MmxState *s) {
    objects_update_all(s);
    oam_build(s);
    if ((mmx_wram_r8(s, WRAM_STAGE_EXIT) & 0x80u) == 0u) {
        return;
    }
    if (mmx_reg_r8(s, HW_STAT78) & 0x10u) {
        game_restart(s);
        return;
    }
    set_step(s, 0x0Au);
    mmx_wram_w8(s, WRAM_PLAY_SUBSTEP, 0x00u);
}

void stage_clear_fade_music(MmxState *s) {
    mmx_wram_w8(s, CONTINUE_FLAG, 0x00u);
    mmx_wram_w8(s, WRAM_PLAY_SUBSTEP, 0x02u);
    fade_music(s, 0x02u);
    mmx_wram_w8(s, GOAL_Y, 0x3Cu);
}

static void back_to_stage_select(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAY_SUBSTATE, 0x00u);
    mmx_wram_w8(s, WRAM_PLAY_STEP, 0x00u);
}

static void load_all_weapons_scene(MmxState *s) {
    mmx_wram_w8(s, WRAM_LEVEL_ID, 0x09u);
    scene_set_bits(s, SECRET_FLAGS, 0x40u);
    mmx_wram_w8(s, WRAM_STAGE_GFX_VARIANT, 0x00u);
    scene_solid_tiles(s);
    scene_palette(s, 0x0012u);
    scene_graphics(s, 0x20u);
    scene_clear_screen(s);
    task_yield(s);
    level_graphics(s, 0x04u);
    mmx_wram_w8(s, WRAM_CHECKPOINT, 0x03u);
    task_yield(s);
    stage_object_records_clear(s);
    stage_load_at_checkpoint(s);
    mmx_wram_w8(s, SCENE_OBJ_SETS, 0x04u);
    mmx_wram_w8(s, SCENE_OBJ_TILES, 0x04u);
    task_yield(s);
    stage_scroll_in_start(s);
}

void stage_clear_show_scenes(MmxState *s) {
    uint8_t timer = (uint8_t)(mmx_wram_r8(s, GOAL_Y) - 1u);
    mmx_wram_w8(s, GOAL_Y, timer);
    if (timer != 0u) {
        return;
    }
    mmx_wram_w8(s, WRAM_PLAY_SUBSTEP, 0x04u);
    mmx_wram_w8(s, GOAL_Y, 0x3Cu);
    fade_out(s);
    mmx_wram_w8(s, WRAM_NMI_FRAME_MODE, 0x00u);
    scene_solid_tiles(s);
    scene_clear_screen(s);
    if (mmx_wram_r8(s, WRAM_BOSS_INTRO_SKIPPED) == 0u) {
        weapon_get_scene(s);
    }
    scene_clear_screen(s);
    bool sigma_beaten = mmx_wram_r8(s, WRAM_SIGMA_PROGRESS) == SIGMA_BEATEN;
    if (!sigma_beaten) {
        password_display_screen(s);
    }
    weapons_all_owned(s);
    if (!s->z) {
        back_to_stage_select(s);
    } else if (sigma_beaten) {
        final_stage_clear_scene(s);
        mmx_wram_w8(s, WRAM_ENDING_FLAG, 0x01u);
        mmx_wram_w8(s, WRAM_LEVEL_ID, 0x00u);
        mmx_wram_w8(s, WRAM_PLAY_SUBSTATE, 0x02u);
        set_step(s, 0x16u);
    } else if (mmx_wram_r8(s, SECRET_FLAGS) & 0x40u) {
        back_to_stage_select(s);
    } else {
        load_all_weapons_scene(s);
    }
}

void stage_clear_scene_scroll_in(MmxState *s) {
    if (!stage_scroll_in_step(s)) {
        return;
    }
    place_player(s);
    mmx_wram_w8(s, WRAM_PLAY_SUBSTEP, 0x06u);
    mmx_wram_w8(s, NO_CONTROL, 0x06u);
    mmx_wram_w8(s, NO_PAUSE, 0x06u);
    play_song(s, 0x25u);
    fade_in(s);
}

void stage_clear_scene_play(MmxState *s) {
    wram_inc8(s, WRAM_FRAME_COUNTER_EFFECTIVE);
    mmx_wram_w8(s, 0x1E68u, 0x00u);
    mmx_wram_w8(s, 0x1E69u, 0x05u);
    player_pad_update(s);
    objects_update_all(s);
    oam_build(s);
    if ((mmx_wram_r8(s, WRAM_STAGE_EXIT) & 0x80u) == 0u) {
        return;
    }
    fade_music(s, 0x02u);
    fade_out(s);
    mmx_wram_w8(s, WRAM_NMI_FRAME_MODE, 0x00u);
    mmx_wram_w8(s, WRAM_LEVEL_ID, 0x08u);
    mmx_wram_w8(s, NO_CONTROL, 0x00u);
    mmx_wram_w8(s, NO_PAUSE, 0x00u);
    back_to_stage_select(s);
}

void stage_clear_return_to_title(MmxState *s) {
    uint8_t timer = (uint8_t)(mmx_wram_r8(s, GOAL_Y) - 1u);
    mmx_wram_w8(s, GOAL_Y, timer);
    if (timer == 0u) {
        fade_out(s);
        main_task_loop(s);
    }
}

void stage_clear(MmxState *s) {
    switch (mmx_wram_r8(s, WRAM_PLAY_SUBSTEP)) {
        case 0x00u: stage_clear_fade_music(s); break;
        case 0x02u: stage_clear_show_scenes(s); break;
        case 0x04u: stage_clear_scene_scroll_in(s); break;
        case 0x06u: stage_clear_scene_play(s); break;
        case 0x08u: stage_clear_return_to_title(s); break;
        default: break;
    }
}

void stage_go_to_ending(MmxState *s) {
    fade_out(s);
    scene_solid_tiles(s);
    scene_clear_screen(s);
    ending_loop(s);
}

void play_stage(MmxState *s) {
    switch (mmx_wram_r8(s, WRAM_PLAY_STEP)) {
        case 0x00u: stage_start(s); break;
        case 0x02u: stage_ready(s); break;
        case 0x04u: stage_play_frame(s); break;
        case 0x06u: stage_player_dead(s); break;
        case 0x08u: stage_clear_wait(s); break;
        case 0x0Au: stage_clear(s); break;
        case 0x0Cu: stage_go_to_ending(s); break;
        default: break;
    }
}

void play_stage_select(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_PLAY_STEP) == 0u) {
        wram_inc8(s, WRAM_PLAY_STEP);
        scene_clear_screen(s);
        if (mmx_wram_r8(s, WRAM_INTRO_STAGE_DONE) == 0u) {
            mmx_wram_w8(s, WRAM_LEVEL_ID, 0x00u);
            mmx_wram_w8(s, WRAM_UPGRADE_FLAGS, 0x00u);
            set_state(s, 0x02u, 0x00u);
            return;
        }
    }
    stage_select_frame(s);
}

void play_game_over(MmxState *s) {
    fade_out(s);
    mmx_wram_w8(s, WRAM_NMI_FRAME_MODE, 0x00u);
    mmx_wram_w8(s, CONTINUE_FLAG, 0x00u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    screen_registers_reset(s);
    hdma_channels_clear(s);
    scene_palette_at(s, 0x10u, 0x0000u);
    scene_palette(s, 0x0012u);
    task_yield(s);
    scene_solid_tiles(s);
    scene_clear_screen(s);
    password_display_screen(s);
    mmx_wram_w8(s, WRAM_LIVES, 0x02u);
    set_state(s, 0x00u, 0x00u);
}

void play_new_game_init(MmxState *s) {
    static const uint16_t cleared[] = {
        WRAM_LEVEL_ID, WRAM_SIGMA_PROGRESS, SECRET_FLAGS, SECRET_FLAGS + 1u, WRAM_CAPSULE_VISIT_COUNT,
        WRAM_ENDING_FLAG, WRAM_UPGRADE_FLAGS, WRAM_INTRO_STAGE_DONE, CONTINUE_FLAG, WRAM_HEART_TANK_FLAGS,
    };
    for (size_t i = 0; i < sizeof(cleared) / sizeof(cleared[0]); i++) {
        mmx_wram_w8(s, cleared[i], 0x00u);
    }
    mmx_wram_w8(s, WRAM_LIVES, 0x02u);
    mmx_wram_w8(s, WRAM_MAX_HEALTH, 0x10u);
    memset(&s->wram[WRAM_SUB_TANKS], 0, 4u);
    weapon_energy_clear_all(s);
    mmx_wram_w8(s, 0x1F98u, 0x40u);
    mmx_wram_w8(s, WRAM_PLAY_STATE, 0x02u);
    mmx_wram_w8(s, WRAM_PLAY_SUBSTATE, 0x00u);
    mmx_wram_w8(s, WRAM_PLAY_STEP, 0x00u);
    scene_solid_tiles(s);
    scene_clear_screen(s);
}

void play_in_game(MmxState *s) {
    switch (mmx_wram_r8(s, WRAM_PLAY_SUBSTATE)) {
        case 0x00u: play_stage_select(s); break;
        case 0x02u: play_stage_intro(s); break;
        case 0x04u: play_stage(s); break;
        case 0x0Au: play_game_over(s); break;
        default: break;
    }
}

void play_loop(MmxState *s) {
    for (;;) {
        if (mmx_wram_r8(s, WRAM_PLAY_STATE) == 0x00u) {
            play_new_game_init(s);
        } else {
            play_in_game(s);
        }
        task_yield(s);
    }
}

void play_loop_start(MmxState *s) {
    memset(&s->wram[WRAM_PLAY_STATE], 0, 4u);
    play_loop(s);
}
