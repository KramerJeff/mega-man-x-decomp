#include "mmx_boss.h"

#define TENTACLES_LEFT OBJ_SPAWN_FLAG_ADDR
#define SAVED_FRAME 0x2Cu
#define TIMER 0x34u
#define TENTACLES_LOST 0x36u
#define PICK_BASE 0x37u
#define WHIRLPOOL 0x39u
#define UNTOUCHABLE 0x3Au
#define DRAIN_TIMER 0x3Bu
#define HIT_FLASH 0x3Cu
#define RESUME_SUB 0x3Du
#define SAVED_TIMER 0x3Eu
#define GRAVITY 0x2Cu

static void launch_octopus_anim(MmxState *s, uint8_t anim) {
    set_a8(s, anim);
    launch_octopus_anim_start(s);
}

static void launch_octopus_step(MmxState *s, uint8_t step, uint8_t anim) {
    mmx_dp_w8(s, OBJ_STEP, step);
    launch_octopus_anim(s, anim);
}

static void launch_octopus_save_anim(MmxState *s) {
    mmx_dp_w8(s, SAVED_FRAME, mmx_dp_r8(s, OBJ_FRAME));
    mmx_dp_w8(s, OBJ_GFX_SET, mmx_dp_r8(s, OBJ_ANIM_FLAGS));
    mmx_dp_w8(s, SAVED_TIMER, mmx_dp_r8(s, OBJ_ANIM_TIMER));
    mmx_dp_w16(s, OBJ_SPRITE_SET, mmx_dp_r16(s, OBJ_ANIM_STEP));
}

static uint16_t launch_octopus_player_distance(const MmxState *s) {
    return enemy_abs_diff(mmx_dp_r16(s, OBJ_X_POS), mmx_wram_r16(s, WRAM_PLAYER_X_POS));
}

static void launch_octopus_pick_action(MmxState *s) {
    uint16_t distance = launch_octopus_player_distance(s);
    uint8_t row = 0x00u;
    if (distance >= 0x0080u) {
        row = 0x20u;
    } else if (distance >= 0x0050u) {
        row = 0x40u;
    }
    if (mmx_dp_r8(s, TENTACLES_LOST) != 0u) {
        row = (uint8_t)(row + 0x60u);
    }
    mmx_dp_w8(s, PICK_BASE, row);
    uint8_t pick = (uint8_t)(enemy_random(s, 0x001Fu) + row);
    enemy_set_sub(s, enemy_data_r8(s, (uint16_t)(0xC625u + pick)));
}

static void launch_octopus_wait_then_pick(MmxState *s) {
    if (dp_dec8(s, TIMER) == 0u) {
        launch_octopus_pick_action(s);
    }
}

void boss_launch_octopus(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: launch_octopus_state_init(s); break;
    case 0x02u: launch_octopus_state_intro(s); break;
    case 0x04u: launch_octopus_state_active(s); break;
    case 0x06u: launch_octopus_state_defeat(s); break;
    default: break;
    }
}

void launch_octopus_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        boss_exit_if_beaten(s);
        if (!s->z) {
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w8(s, TIMER, 0x3Cu);
        dp_inc8(s, OBJ_SUB_STATE);
        player_set_sub_state_1e(s);
        boss_play_song_if_on(s, 0x2Eu);
    }
    if (dp_dec8(s, TIMER) != 0u) {
        return;
    }
    enemy_init_common(s);
    enemy_remember_palette(s, 0x33u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, TENTACLES_LOST, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w8(s, WHIRLPOOL, 0x00u);
    mmx_dp_w8(s, UNTOUCHABLE, 0x00u);
    mmx_dp_w8(s, HIT_FLASH, 0x00u);
    mmx_dp_w8(s, TENTACLES_LEFT, 0x03u);
    mmx_dp_w8(s, DRAIN_TIMER, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC607u);
}

void launch_octopus_state_intro(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: launch_octopus_intro_init(s); break;
    case 0x02u: launch_octopus_intro_descend(s); break;
    case 0x04u: launch_octopus_intro_fill_bar(s); break;
    case 0x06u: launch_octopus_intro_finish(s); break;
    default: break;
    }
    object_update_visibility(s);
}

void launch_octopus_intro_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    launch_octopus_anim(s, 0x01u);
    dp_add16(s, OBJ_Y_POS, 0xFFF0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF00u);
    mmx_dp_w8(s, TIMER, 0x28u);
}

void launch_octopus_intro_descend(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
    if (mmx_dp_r8(s, TIMER) != 0u && dp_dec8(s, TIMER) != 0u) {
        return;
    }
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        enemy_anim_start(s, 0x02u);
        mmx_wram_w16(s, WRAM_BOSS_SLOT, s->dp);
    }
}

void launch_octopus_intro_fill_bar(MmxState *s) {
    object_anim_advance(s);
    if ((dp_inc8(s, TIMER) & 0x01u) != 0u) {
        boss_sound(s, 0x0Cu);
        uint8_t hp = (uint8_t)(boss_hp(s) + 1u);
        mmx_dp_w8(s, OBJ_HP, hp);
        if (hp >= BOSS_FULL_HP) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        }
    }
    dp_set_bits(s, OBJ_HP, 0x80u);
}

void launch_octopus_intro_finish(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        player_clear_sub_state(s);
        enemy_set_state(s, 0x04u);
        mmx_dp_w8(s, OBJ_STEP, 0x00u);
        boss_play_song_if_on(s, 0x1Eu);
    }
}

static void launch_octopus_flinch(MmxState *s) {
    mmx_dp_w8(s, HIT_FLASH, 0x3Cu);
    mmx_dp_w8(s, RESUME_SUB, mmx_dp_r8(s, OBJ_SUB_STATE));
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
    launch_octopus_save_anim(s);
    launch_octopus_anim(s, 0x04u);
    enemy_sound(s, 0x13u);
    uint8_t kind = mmx_wram_r8(s, WRAM_SHOT_HIT_KIND);
    if (kind == 0x0Du || kind == 0x16u) {
        launch_octopus_tick_phase_timer(s);
    }
}

static void launch_octopus_start_defeat(MmxState *s) {
    enemy_set_state(s, 0x06u);
    mmx_dp_w8(s, OBJ_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_INVULNERABLE) | 0x01u));
    mmx_wram_w8(s, WRAM_BOSS_DEFEATED, (uint8_t)(mmx_wram_r8(s, WRAM_BOSS_DEFEATED) | 0x01u));
    launch_octopus_anim(s, 0x04u);
    enemy_sound(s, 0x13u);
    object_update_visibility(s);
}

void launch_octopus_state_active(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x33u));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: launch_octopus_sub_action_1(s); break;
    case 0x02u: launch_octopus_sub_action_2(s); break;
    case 0x04u: launch_octopus_sub_action_3(s); break;
    case 0x06u: launch_octopus_sub_action_4(s); break;
    case 0x08u: launch_octopus_intro_restore_anim(s); break;
    case 0x0Au: launch_octopus_intro_drop(s); break;
    default: break;
    }
    uint8_t defence = (mmx_dp_r8(s, HIT_FLASH) != 0u) ? 0x05u : 0x0Cu;
    mmx_dp_w8(s, 0x28u, (mmx_dp_r8(s, UNTOUCHABLE) != 0u) ? 0x00u : defence);
    if (enemy_shots_hit(s)) {
        if ((get_a8(s) & 0x80u) != 0u) {
            launch_octopus_start_defeat(s);
            return;
        }
        if (mmx_dp_r8(s, HIT_FLASH) == 0u) {
            launch_octopus_flinch(s);
        }
    }
    if (mmx_dp_r8(s, HIT_FLASH) != 0u && (dp_dec8(s, HIT_FLASH) & 0x03u) == 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    dp_set_bits(s, OBJ_HP, 0x80u);
    if (mmx_dp_r8(s, DRAIN_TIMER) == 0u) {
        enemy_contact_damage(s);
    }
    if (boss_player_dead(s)) {
        mmx_dp_w8(s, 0x30u, 0x01u);
    }
    object_update_visibility(s);
}

void launch_octopus_sub_action_1(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: launch_octopus_action_1_init(s); break;
    case 0x02u: launch_octopus_action_1_fire_1(s); break;
    case 0x04u: launch_octopus_action_1_fall(s); break;
    case 0x06u: launch_octopus_action_1_land(s); break;
    case 0x08u: launch_octopus_action_1_wait(s); break;
    default: break;
    }
}

void launch_octopus_action_1_init(MmxState *s) {
    uint16_t jump = enemy_random(s, 0x0003u);
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_faces_right(s) ? 0x0180u : 0xFE80u);
    mmx_dp_w16(s, OBJ_Y_SPEED, enemy_data_r16(s, (uint16_t)(0xC6F5u + jump * 2u)));
    mmx_dp_w8(s, OBJ_GRAVITY, GRAVITY);
    launch_octopus_step(s, 0x02u, 0x02u);
}

void launch_octopus_action_1_fire_1(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        launch_octopus_spawn_torpedoes(s);
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
        dp_clear_bits(s, OBJ_FRAME, 0x80u);
    }
}

void launch_octopus_action_1_fall(MmxState *s) {
    object_face_player(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    object_anim_advance(s);
    if (!boss_take_frame_event(s) || mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
        return;
    }
    if (enemy_anim_ended(s)) {
        launch_octopus_step(s, 0x06u, 0x01u);
    } else {
        launch_octopus_spawn_torpedoes(s);
    }
}

void launch_octopus_action_1_land(MmxState *s) {
    object_face_player(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        launch_octopus_step(s, 0x08u, 0x00u);
        mmx_dp_w8(s, TIMER, 0x1Eu);
    }
}

void launch_octopus_action_1_wait(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    launch_octopus_wait_then_pick(s);
}

void launch_octopus_sub_action_2(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: launch_octopus_action_2_init(s); break;
    case 0x02u: launch_octopus_action_2_rise(s); break;
    case 0x04u: launch_octopus_action_2_pull(s); break;
    case 0x06u: launch_octopus_action_2_drain(s); break;
    case 0x08u: launch_octopus_action_2_ascend(s); break;
    case 0x0Au: launch_octopus_action_2_fall(s); break;
    default: break;
    }
}

void launch_octopus_action_2_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    object_face_player(s);
    launch_octopus_anim(s, 0x01u);
    uint16_t speed = (uint16_t)((uint16_t)(launch_octopus_player_distance(s) << 8) / 0x002Au);
    mmx_reg_w8(s, HW_HTIMEL, 0x00u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0720u);
    mmx_dp_w8(s, OBJ_GRAVITY, GRAVITY);
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_faces_right(s) ? speed : (uint16_t)(0u - speed));
}

static void launch_octopus_drop_down(MmxState *s) {
    mmx_dp_w8(s, WHIRLPOOL, 0x00u);
    mmx_dp_w8(s, UNTOUCHABLE, 0x00u);
    launch_octopus_step(s, 0x0Au, 0x01u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_GRAVITY, GRAVITY);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC607u);
}

void launch_octopus_action_2_rise(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (!dp_minus16(s, OBJ_Y_SPEED)) {
        return;
    }
    boss_change_step(s, 0x04u, 0x07u);
    mmx_dp_w8(s, TIMER, 0x48u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF00u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC611u);
    mmx_dp_w8(s, WHIRLPOOL, 0x01u);
    mmx_dp_w8(s, UNTOUCHABLE, 0x01u);
    enemy_shot_table_find_free(s);
    if (!s->z) {
        launch_octopus_drop_down(s);
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x1Du);
    mmx_wram_w8(s, slot + OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));
    mmx_wram_w16(s, slot + OBJ_X_POS, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, slot + OBJ_SPAWN_FLAG_ADDR, s->dp);
}

void launch_octopus_action_2_pull(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed_y(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        boss_change_step(s, 0x08u, 0x08u);
        return;
    }
    if (boss_player_dead(s) || mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) != 0u || mmx_wram_r8(s, WRAM_BOSS_DEFEATED) != 0u) {
        return;
    }
    if (!enemy_overlaps_player(s) || mmx_wram_r16(s, WRAM_PLAYER_Y_POS) < mmx_dp_r16(s, OBJ_Y_POS)) {
        return;
    }
    mmx_dp_w8(s, OBJ_STEP, 0x06u);
    player_set_sub_state_16(s);
    enemy_anim_start(s, 0x09u);
    mmx_dp_w16(s, TIMER, 0x01E1u);
    mmx_dp_w8(s, DRAIN_TIMER, 0x20u);
    mmx_dp_w8(s, WHIRLPOOL, 0x00u);
}

static void launch_octopus_load_glow(MmxState *s, uint16_t set) {
    s->y = set;
    s->x = 0x0040u;
    palette_load_set_at(s);
}

static void launch_octopus_let_go(MmxState *s) {
    enemy_anim_start(s, 0x08u);
    mmx_dp_w8(s, DRAIN_TIMER, 0x00u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
    mmx_dp_w8(s, OBJ_STEP, 0x08u);
    launch_octopus_load_glow(s, 0x013Eu);
}

void launch_octopus_action_2_drain(MmxState *s) {
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0020u));
    object_anim_advance(s);
    uint8_t pad = (uint8_t)((mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 5u) & 0xEFu) | mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 4u));
    uint16_t left = mmx_dp_r16(s, TIMER);
    if (pad != 0u) {
        left = (left >= 0x0010u) ? (uint16_t)(left - 0x0010u) : 0x0001u;
    }
    left = (uint16_t)(left - 1u);
    mmx_dp_w16(s, TIMER, left);
    if (left == 0u) {
        player_set_sub_state_8(s);
        dp_add16(s, OBJ_Y_POS, 0xFFF8u);
        launch_octopus_let_go(s);
        return;
    }
    if (dp_dec8(s, DRAIN_TIMER) == 0u) {
        uint8_t health = (uint8_t)((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) - 1u);
        if (health == 0u) {
            mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x02u);
            player_take_damage(s);
            launch_octopus_let_go(s);
            return;
        }
        mmx_wram_w8(s, WRAM_PLAYER_HEALTH, (uint8_t)(health | 0x80u));
        player_set_sub_state_16(s);
        uint8_t hp = (uint8_t)(boss_hp(s) + 1u);
        mmx_dp_w8(s, OBJ_HP, (uint8_t)(((hp > BOSS_FULL_HP) ? hp - 1u : hp) | 0x80u));
        boss_sound(s, 0x4Fu);
        mmx_dp_w8(s, DRAIN_TIMER, 0x20u);
    }
    if (boss_take_frame_event(s)) {
        uint16_t glow = (uint16_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu);
        launch_octopus_load_glow(s, (uint16_t)((glow + 0x009Fu) << 1));
    }
}

void launch_octopus_action_2_ascend(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x08u) != 0u) {
        launch_octopus_drop_down(s);
    }
}

void launch_octopus_action_2_fall(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        launch_octopus_pick_action(s);
    }
}

void launch_octopus_sub_action_3(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: launch_octopus_action_3_init(s); break;
    case 0x02u: launch_octopus_action_3_spawn(s); break;
    case 0x04u: launch_octopus_action_3_wait(s); break;
    default: break;
    }
}

void launch_octopus_action_3_init(MmxState *s) {
    boss_change_step(s, 0x02u, 0x03u);
}

void launch_octopus_action_3_spawn(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_PARAM, 0x03u);
    mmx_dp_w8(s, OBJ_STEP, 0x04u);
    enemy_sound(s, 0x1Eu);
    do {
        enemy_table_find_free(s);
        if (!s->z) {
            return;
        }
        uint8_t fish = mmx_dp_r8(s, OBJ_PARAM);
        uint16_t entry = (uint16_t)((fish & 0x03u) * 4u);
        uint16_t slot = enemy_spawn(s, 0x08u);
        mmx_wram_w8(s, slot + OBJ_PARAM, fish);
        mmx_wram_w16(s, slot + OBJ_SPAWN_FLAG_ADDR, s->dp);
        enemy_place(s, slot, enemy_data_r16(s, (uint16_t)(0xC6E5u + entry)), enemy_data_r16(s, (uint16_t)(0xC6E7u + entry)));
    } while ((dp_dec8(s, OBJ_PARAM) & 0x80u) == 0u);
}

void launch_octopus_action_3_wait(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        launch_octopus_pick_action(s);
    }
}

void launch_octopus_sub_action_4(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: launch_octopus_action_4_init(s); break;
    case 0x02u: launch_octopus_action_4_fire(s); break;
    case 0x04u: launch_octopus_action_4_wait(s); break;
    default: break;
    }
}

void launch_octopus_action_4_init(MmxState *s) {
    object_face_player(s);
    launch_octopus_step(s, 0x02u, 0x03u);
}

void launch_octopus_action_4_fire(MmxState *s) {
    object_anim_advance(s);
    if (!boss_take_frame_event(s) || mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
        return;
    }
    if (enemy_anim_ended(s)) {
        launch_octopus_step(s, 0x04u, 0x00u);
        mmx_dp_w8(s, TIMER, 0x1Eu);
    } else {
        launch_octopus_spawn_torpedoes(s);
    }
}

void launch_octopus_action_4_wait(MmxState *s) {
    object_anim_advance(s);
    launch_octopus_wait_then_pick(s);
}

void launch_octopus_intro_restore_anim(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, RESUME_SUB));
        mmx_dp_w8(s, OBJ_FRAME, mmx_dp_r8(s, SAVED_FRAME));
        mmx_dp_w16(s, OBJ_ANIM_STEP, mmx_dp_r16(s, OBJ_SPRITE_SET));
        mmx_dp_w8(s, OBJ_ANIM_TIMER, mmx_dp_r8(s, SAVED_TIMER));
        mmx_dp_w8(s, OBJ_ANIM_FLAGS, mmx_dp_r8(s, OBJ_GFX_SET));
    }
}

void launch_octopus_intro_drop(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        launch_octopus_anim(s, 0x01u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, GRAVITY);
        dp_inc8(s, OBJ_STEP);
    }
    object_anim_advance(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        launch_octopus_pick_action(s);
    }
}

void launch_octopus_state_defeat(MmxState *s) {
    boss_defeat_step(s);
    if (s->n) {
        boss_leave_after_defeat(s, 0x1Cu);
        return;
    }
    if (mmx_wram_r8(s, WRAM_OBJ_HOLD_ENEMIES) == 0u) {
        object_anim_advance(s);
    }
    if (mmx_dp_r8(s, OBJ_STEP) < 0x14u) {
        object_update_visibility(s);
    }
}

void launch_octopus_anim_start(MmxState *s) {
    uint8_t anim = (uint8_t)(get_a8(s) + ((mmx_dp_r8(s, TENTACLES_LOST) != 0u) ? 0x05u : 0x00u));
    enemy_anim_start(s, enemy_data_r8(s, (uint16_t)(0xC61Bu + anim)));
}

void launch_octopus_spawn_torpedoes(MmxState *s) {
    uint16_t reach = ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u) != 0u) ? 0xFFF5u : 0x0006u;
    uint16_t left = 0x0002u;
    mmx_wram_w16(s, WRAM_SCRATCH, left);
    mmx_dp_w16(s, PICK_BASE, reach);
    do {
        enemy_shot_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = enemy_spawn(s, 0x1Eu);
        mmx_wram_w8(s, slot + OBJ_PARAM, (uint8_t)left);
        mmx_wram_w8(s, slot + OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));
        enemy_place(s, slot, enemy_faces_right(s) ? (uint16_t)(0u - reach) : reach, 0xFFF9u);
        left = (uint16_t)(left - 1u);
        mmx_wram_w16(s, WRAM_SCRATCH, left);
    } while ((left & 0x8000u) == 0u);
    if (left != 0x0002u) {
        enemy_sound(s, 0x1Eu);
    }
}

void launch_octopus_tick_phase_timer(MmxState *s) {
    if (mmx_dp_r8(s, TENTACLES_LEFT) == 0u || dp_dec8(s, TENTACLES_LEFT) != 0u) {
        return;
    }
    dp_inc8(s, TENTACLES_LOST);
    launch_octopus_anim(s, 0x04u);
    launch_octopus_save_anim(s);
    mmx_dp_w8(s, RESUME_SUB, 0x0Au);
    mmx_dp_w8(s, OBJ_STEP, 0x00u);
    for (uint8_t i = 4u; i-- > 0u;) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = enemy_spawn(s, 0x07u);
        mmx_wram_w8(s, slot + OBJ_PARAM, i);
        enemy_place(s, slot, 0x0000u, 0x0000u);
    }
}
