#include "mmx_enemy.h"

#define OPENING_SCENE_STEP 0x1F3Cu
#define OBJ_STEP 0x03u

typedef void (*ObjectStep)(MmxState *s);

static void window_sound(MmxState *s, uint8_t sound) {
    set_a8(s, sound);
    apu_queue_sound_long(s);
}

static void window_appear(MmxState *s, uint8_t sub, uint16_t x, uint16_t y) {
    mmx_dp_w8(s, OBJ_SUB_STATE, sub);
    mmx_dp_w16(s, OBJ_X_POS, x);
    mmx_dp_w16(s, OBJ_Y_POS, y);
    window_sound(s, 0x88u);
    enemy_anim_start(s, 0x00u);
}

static void window_open(MmxState *s) {
    uint8_t flags = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (flags & 0x80u) {
        mmx_dp_w8(s, OBJ_STEP, 0x02u);
        enemy_anim_start(s, 0x01u);
        return;
    }
    if (flags & 0x40u) {
        window_sound(s, 0x87u);
        window_sound(s, 0x8Au);
    }
    object_anim_advance(s);
}

static void window_hold(MmxState *s, uint8_t until_step) {
    if (mmx_wram_r8(s, OPENING_SCENE_STEP) == until_step) {
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
        enemy_anim_start(s, 0x02u);
    }
    object_anim_advance(s);
}

static void window_close(MmxState *s, uint8_t next_sub, uint16_t x, uint16_t y) {
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_STEP, 0x00u);
        window_appear(s, next_sub, x, y);
    }
    object_anim_advance(s);
}

static void run_step(MmxState *s, ObjectStep open, ObjectStep hold, ObjectStep close) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: open(s); break;
    case 0x02u: hold(s); break;
    case 0x04u: close(s); break;
    default: break;
    }
}

void effect_opening_window_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 156u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 156u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0xA9u);
}

void effect_opening_window_sub_0_wait(MmxState *s) {
    if (mmx_wram_r8(s, OPENING_SCENE_STEP) == 0x07u) {
        window_appear(s, 0x02u, 0x0148u, 0x002Au);
    }
}

void effect_opening_window_sub_1_open(MmxState *s) {
    window_open(s);
}

void effect_opening_window_sub_1_hold(MmxState *s) {
    window_hold(s, 0x08u);
}

void effect_opening_window_sub_1_close(MmxState *s) {
    window_close(s, 0x04u, 0x0148u, 0x0056u);
}

void effect_opening_window_sub_1(MmxState *s) {
    run_step(s, effect_opening_window_sub_1_open, effect_opening_window_sub_1_hold, effect_opening_window_sub_1_close);
}

void effect_opening_window_sub_2_open(MmxState *s) {
    window_open(s);
}

void effect_opening_window_sub_2_hold(MmxState *s) {
    window_hold(s, 0x09u);
}

void effect_opening_window_sub_2_close(MmxState *s) {
    window_close(s, 0x06u, 0x0128u, 0x006Cu);
}

void effect_opening_window_sub_2(MmxState *s) {
    run_step(s, effect_opening_window_sub_2_open, effect_opening_window_sub_2_hold, effect_opening_window_sub_2_close);
}

void effect_opening_window_sub_3_open(MmxState *s) {
    window_open(s);
}

void effect_opening_window_sub_3_hold(MmxState *s) {
    window_hold(s, 0x0Au);
}

void effect_opening_window_sub_3_close(MmxState *s) {
    window_close(s, 0x08u, 0x015Eu, 0x00AAu);
}

void effect_opening_window_sub_3(MmxState *s) {
    run_step(s, effect_opening_window_sub_3_open, effect_opening_window_sub_3_hold, effect_opening_window_sub_3_close);
}

void effect_opening_window_sub_4_open(MmxState *s) {
    window_open(s);
}

void effect_opening_window_sub_4_hold(MmxState *s) {
    window_hold(s, 0x0Bu);
}

void effect_opening_window_sub_4_end(MmxState *s) {
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_anim_advance(s);
}

void effect_opening_window_sub_4(MmxState *s) {
    run_step(s, effect_opening_window_sub_4_open, effect_opening_window_sub_4_hold, effect_opening_window_sub_4_end);
}

void effect_opening_window_state_run(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: effect_opening_window_sub_0_wait(s); break;
    case 0x02u: effect_opening_window_sub_1(s); break;
    case 0x04u: effect_opening_window_sub_2(s); break;
    case 0x06u: effect_opening_window_sub_3(s); break;
    case 0x08u: effect_opening_window_sub_4(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_SUB_STATE) != 0u) {
        object_update_visibility(s);
    }
}

void effect_opening_window_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void effect_opening_window(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: effect_opening_window_state_init(s); break;
    case 0x02u: effect_opening_window_state_run(s); break;
    case 0x04u: effect_opening_window_state_delete(s); break;
    default: break;
    }
}

void effect_weapon_get_particle_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 155u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 155u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0xA8u);
    enemy_anim_start(s, 0x0Eu);
    uint8_t angle = enemy_data_r8(s, (uint16_t)(0x8D14u + mmx_dp_r8(s, OBJ_PARAM)));
    uint8_t entry = (uint8_t)(angle << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(enemy_data_r16(s, (uint16_t)(0xEEB7u + entry)) << 2));
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(enemy_data_r16(s, (uint16_t)(0xEEB9u + entry)) << 2));
}

void effect_weapon_get_particle_state_move(MmxState *s) {
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_anim_advance(s);
    object_apply_speed(s);
}

void effect_weapon_get_particle_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void effect_weapon_get_particle(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: effect_weapon_get_particle_state_init(s); break;
    case 0x02u: effect_weapon_get_particle_state_move(s); break;
    case 0x04u: effect_weapon_get_particle_state_delete(s); break;
    default: break;
    }
}
