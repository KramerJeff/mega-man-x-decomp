#include "mmx_boss.h"

#define TIMER 0x34u
#define HIT_FLASH 0x35u
#define SHOTS_LEFT 0x36u
#define SLIDE_TIMER 0x37u
#define FLINCHES 0x38u
#define SLIDING 0x39u
#define STAGE_LEFT 0x1E60u
#define ICE_BLOCK 0x1Au
#define CHUNK_TYPE 0x08u
#define LOW_RAM_END 0x2000u

static void chill_penguin_wait_then_pick(MmxState *s) {
    object_anim_advance(s);
    if (dp_dec8(s, TIMER) == 0u) {
        chill_penguin_pick_next_action(s);
    }
}

static void chill_penguin_land(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        boss_change_step(s, 0x0Au, 0x00u);
        mmx_dp_w8(s, TIMER, 0x1Eu);
    }
}

static bool chill_penguin_spit(MmxState *s, uint8_t type, uint16_t reach, uint16_t rise) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return false;
    }
    uint16_t slot = enemy_spawn(s, type);
    mmx_wram_w8(s, slot + OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));
    enemy_place(s, slot, enemy_faces_right(s) ? reach : (uint16_t)(0u - reach), (uint16_t)(0u - rise));
    mmx_wram_w16(s, slot + OBJ_SPAWN_FLAG_ADDR, s->dp);
    s->x = slot;
    return true;
}

void boss_chill_penguin(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: chill_penguin_state_init(s); break;
    case 0x02u: chill_penguin_state_intro(s); break;
    case 0x04u: chill_penguin_state_active(s); break;
    case 0x06u: chill_penguin_state_defeat(s); break;
    default: break;
    }
}

void chill_penguin_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        boss_exit_if_beaten(s);
        if (!s->z) {
            object_delete_keep_record(s);
            return;
        }
        player_set_sub_state_1e(s);
        dp_inc8(s, OBJ_SUB_STATE);
        mmx_dp_w8(s, TIMER, 0x3Cu);
        boss_play_song_if_on(s, 0x2Eu);
    }
    if (dp_dec8(s, TIMER) != 0u) {
        return;
    }
    enemy_init_common(s);
    enemy_remember_palette(s, 0x33u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, HIT_FLASH, 0x00u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, SLIDING, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x06u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC42Du);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    enemy_anim_start(s, 0x07u);
    enemy_set_state(s, 0x02u);
}

void chill_penguin_state_intro(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: chill_penguin_intro_fall(s); break;
    case 0x02u: chill_penguin_intro_land(s); break;
    case 0x04u: chill_penguin_intro_spawn_item(s); break;
    case 0x06u: chill_penguin_intro_fill_health(s); break;
    case 0x08u: chill_penguin_intro_finish(s); break;
    default: break;
    }
    object_update_visibility(s);
}

void chill_penguin_intro_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        enemy_anim_start(s, 0x08u);
    }
}

void chill_penguin_intro_land(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        enemy_anim_start(s, 0x10u);
        mmx_wram_w16(s, WRAM_BOSS_SLOT, s->dp);
        mmx_dp_w8(s, OBJ_HP, 0x00u);
    }
}

void chill_penguin_intro_spawn_item(MmxState *s) {
    object_anim_advance(s);
    if (!enemy_anim_ended(s)) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    item_table_find_free(s);
    if (s->z) {
        uint16_t slot = enemy_spawn(s, 0x12u);
        mmx_wram_w16(s, slot + OBJ_SPAWN_FLAG_ADDR, s->dp);
        mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, slot);
    }
}

void chill_penguin_intro_fill_health(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        return;
    }
    boss_sound(s, 0x0Cu);
    mmx_dp_w8(s, OBJ_HP, (uint8_t)((mmx_dp_r8(s, OBJ_HP) + 1u) | 0x80u));
    if (boss_hp(s) >= BOSS_FULL_HP) {
        enemy_anim_start(s, 0x00u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        boss_play_song_if_on(s, 0x1Eu);
    }
}

void chill_penguin_intro_finish(MmxState *s) {
    enemy_set_state(s, 0x04u);
    player_clear_sub_state(s);
}

static void chill_penguin_react_to_hit(MmxState *s) {
    mmx_dp_w8(s, HIT_FLASH, 0x46u);
    if (mmx_dp_r8(s, FLINCHES) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x40u);
        dp_set_bits(s, OBJ_ATTR, mmx_wram_r8(s, 0x1F1Bu));
        enemy_set_sub(s, 0x0Au);
    }
    uint8_t kind = mmx_wram_r8(s, WRAM_SHOT_HIT_KIND);
    if (kind == 0x0Au || kind == 0x13u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, OBJ_STEP, 0x02u);
        enemy_sound(s, 0x4Au);
    } else {
        enemy_sound(s, 0x13u);
    }
}

static void chill_penguin_flash(MmxState *s) {
    if (mmx_dp_r8(s, HIT_FLASH) == 0u) {
        return;
    }
    uint8_t left = dp_dec8(s, HIT_FLASH);
    bool burning = mmx_dp_r8(s, OBJ_SUB_STATE) == 0x0Au && mmx_dp_r8(s, OBJ_STEP) >= 0x08u;
    if (!burning && (left & 0x02u) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
}

void chill_penguin_state_active(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x33u));
    mmx_dp_w16(s, OBJ_HITBOX, 0xC42Du);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: chill_penguin_sub_idle(s); break;
    case 0x02u: chill_penguin_sub_action_1(s); break;
    case 0x04u: chill_penguin_sub_action_2(s); break;
    case 0x06u: chill_penguin_sub_action_3(s); break;
    case 0x08u: chill_penguin_sub_action_4(s); break;
    case 0x0Au: chill_penguin_sub_action_5(s); break;
    default: break;
    }
    uint8_t defence = (mmx_dp_r8(s, HIT_FLASH) != 0u) ? 0x05u : 0x09u;
    mmx_dp_w8(s, 0x28u, (mmx_dp_r8(s, SLIDING) != 0u) ? 0x00u : defence);
    uint8_t box = enemy_data_r8(s, (uint16_t)(0xC4ABu + (mmx_dp_r8(s, OBJ_FRAME) & 0x7Fu)));
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(0xC437u + (uint8_t)(box << 2)));
    if (enemy_shots_hit(s) && mmx_dp_r8(s, HIT_FLASH) == 0u) {
        chill_penguin_react_to_hit(s);
        if (boss_hp(s) == 0u) {
            enemy_set_state(s, 0x06u);
            mmx_dp_w8(s, OBJ_STEP, 0x00u);
            mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x01u);
            mmx_wram_w8(s, WRAM_BOSS_DEFEATED, 0x01u);
            enemy_anim_start(s, 0x04u);
            object_update_visibility(s);
            return;
        }
    }
    chill_penguin_flash(s);
    enemy_contact_damage(s);
    if (boss_player_dead(s)) {
        mmx_dp_w8(s, 0x30u, 0x01u);
    }
    object_update_visibility(s);
}

void chill_penguin_sub_idle(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: chill_penguin_idle_init(s); break;
    case 0x02u: chill_penguin_idle_step(s); break;
    case 0x04u: chill_penguin_idle_wait(s); break;
    default: break;
    }
}

void chill_penguin_idle_init(MmxState *s) {
    boss_change_step(s, 0x02u, 0x01u);
    mmx_dp_w8(s, SHOTS_LEFT, 0x04u);
    object_face_player(s);
    mmx_dp_w8(s, FLINCHES, 0x01u);
}

void chill_penguin_idle_step(MmxState *s) {
    object_anim_advance(s);
    if (boss_take_frame_event(s) && (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) != 0u) {
        chill_penguin_spit(s, 0x06u, 0x001Au, 0x0002u);
        dp_dec8(s, SHOTS_LEFT);
    }
    if (!enemy_anim_ended(s)) {
        return;
    }
    object_face_player(s);
    if (mmx_dp_r8(s, SHOTS_LEFT) == 0u) {
        boss_change_step(s, 0x04u, 0x00u);
        mmx_dp_w8(s, TIMER, 0x78u);
    }
}

void chill_penguin_idle_wait(MmxState *s) {
    object_anim_advance(s);
    object_face_player(s);
    if (dp_dec8(s, TIMER) == 0u) {
        chill_penguin_pick_next_action(s);
    }
}

void chill_penguin_sub_action_1(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: chill_penguin_action_1_init(s); break;
    case 0x02u: chill_penguin_action_1_rise(s); break;
    case 0x04u: chill_penguin_action_1_wait_jump(s); break;
    case 0x06u: chill_penguin_action_1_fall(s); break;
    case 0x08u: chill_penguin_action_1_land(s); break;
    case 0x0Au: chill_penguin_action_1_wait(s); break;
    default: break;
    }
}

void chill_penguin_action_1_init(MmxState *s) {
    boss_change_step(s, 0x02u, 0x05u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x07DEu);
    uint16_t middle = (uint16_t)(mmx_wram_r16(s, STAGE_LEFT) + 0x0080u);
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    bool right = middle >= x;
    uint16_t target = (uint16_t)(right ? middle - 0x000Au : middle + 0x000Au);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)((target - x) << 3));
    dp_clear_bits(s, OBJ_ATTR, 0x40u);
    dp_set_bits(s, OBJ_ATTR, right ? 0x40u : 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
}

void chill_penguin_action_1_rise(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
        return;
    }
    object_apply_accel_down(s);
    if (!dp_minus16(s, OBJ_Y_SPEED)) {
        return;
    }
    boss_change_step(s, 0x04u, 0x09u);
    uint16_t hook = enemy_faces_right(s) ? 0xFFF6u : 0x000Au;
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(hook + 0x0080u + mmx_wram_r16(s, STAGE_LEFT)));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w8(s, TIMER, 0x00u);
}

void chill_penguin_action_1_wait_jump(MmxState *s) {
    if (mmx_dp_r8(s, TIMER) != 0u) {
        if (dp_dec8(s, TIMER) == 0u) {
            boss_change_step(s, 0x06u, 0x07u);
        }
        return;
    }
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, TIMER, 0x1Eu);
        uint32_t item_flag = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR) + 0x1Bu;
        if (item_flag < LOW_RAM_END) {
            mmx_wram_w8(s, item_flag, 0x01u);
        }
    }
}

void chill_penguin_action_1_fall(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        boss_change_step(s, 0x08u, 0x08u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
    }
}

void chill_penguin_action_1_land(MmxState *s) {
    chill_penguin_land(s);
}

void chill_penguin_action_1_wait(MmxState *s) {
    chill_penguin_wait_then_pick(s);
}

void chill_penguin_sub_action_2(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: chill_penguin_action_2_init(s); break;
    case 0x02u: chill_penguin_action_2_anim(s); break;
    case 0x04u: chill_penguin_action_2_slide(s); break;
    case 0x06u: chill_penguin_action_2_wait(s); break;
    default: break;
    }
}

void chill_penguin_action_2_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w8(s, FLINCHES, 0x00u);
    object_face_player(s);
    enemy_anim_start(s, 0x02u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x10u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_faces_right(s) ? 0x0600u : 0xFA00u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, SLIDING, 0x01u);
}

void chill_penguin_action_2_anim(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) != 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
        enemy_sound(s, 0x49u);
    }
}

void chill_penguin_action_2_slide(MmxState *s) {
    object_anim_advance(s);
    if (enemy_faces_right(s)) {
        object_apply_accel_down_left(s);
    } else {
        object_apply_accel_down_right(s);
    }
    object_collide_terrain(s);
    if (mmx_dp_r16(s, OBJ_X_SPEED) == 0u) {
        boss_change_step(s, 0x06u, 0x00u);
        mmx_dp_w8(s, FLINCHES, 0x01u);
        mmx_dp_w8(s, TIMER, 0x1Eu);
        mmx_dp_w8(s, SLIDING, 0x00u);
    } else if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        dp_negate16(s, OBJ_X_SPEED);
        dp_flip_bits(s, OBJ_ATTR, 0x40u);
    }
}

void chill_penguin_action_2_wait(MmxState *s) {
    object_anim_advance(s);
    if (dp_dec8(s, TIMER) != 0u) {
        chill_penguin_pick_next_action(s);
    }
}

void chill_penguin_sub_action_3(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: chill_penguin_action_3_jump_init(s); break;
    case 0x02u: chill_penguin_action_3_anim(s); break;
    case 0x04u: chill_penguin_action_3_jump_rise(s); break;
    case 0x06u: chill_penguin_action_3_fall(s); break;
    case 0x08u: chill_penguin_action_3_land(s); break;
    case 0x0Au: chill_penguin_action_3_wait(s); break;
    default: break;
    }
}

void chill_penguin_action_3_jump_init(MmxState *s) {
    object_face_player(s);
    mmx_dp_w8(s, FLINCHES, 0x01u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)((mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS)) << 2));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x087Eu);
    boss_change_step(s, 0x02u, 0x05u);
}

void chill_penguin_action_3_anim(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) != 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
    }
}

void chill_penguin_action_3_jump_rise(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    object_anim_advance(s);
    if (dp_minus16(s, OBJ_Y_SPEED)) {
        boss_change_step(s, 0x06u, 0x07u);
    }
}

void chill_penguin_action_3_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    object_anim_advance(s);
    if (((mmx_dp_r16(s, OBJ_Y_SPEED) - 0xF900u) & 0x8000u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xF900u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
    }
    if (enemy_on_floor(s)) {
        boss_change_step(s, 0x08u, 0x08u);
    }
}

void chill_penguin_action_3_land(MmxState *s) {
    chill_penguin_land(s);
}

void chill_penguin_action_3_wait(MmxState *s) {
    chill_penguin_wait_then_pick(s);
}

void chill_penguin_sub_action_4(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: chill_penguin_action_4_init(s); break;
    case 0x02u: chill_penguin_action_4_start_breath(s); break;
    case 0x04u: chill_penguin_action_4_breath_1(s); break;
    case 0x06u: chill_penguin_action_4_breath_2(s); break;
    case 0x08u: chill_penguin_action_4_wait(s); break;
    default: break;
    }
}

static bool chill_penguin_is_statue(const MmxState *s, uint32_t slot) {
    return mmx_wram_r8(s, slot + OBJ_ACTIVE) != 0u && mmx_wram_r8(s, slot + OBJ_TYPE) == ICE_BLOCK &&
        mmx_wram_r8(s, slot + OBJ_PARAM) != 0u;
}

void chill_penguin_action_4_init(MmxState *s) {
    object_face_player(s);
    mmx_dp_w8(s, FLINCHES, 0x00u);
    for (uint32_t slot = 0x1428u; slot < 0x1628u; slot += 0x40u) {
        if (chill_penguin_is_statue(s, slot)) {
            enemy_set_sub(s, 0x00u);
            mmx_dp_w8(s, FLINCHES, 0x01u);
            return;
        }
    }
    boss_change_step(s, 0x02u, 0x01u);
}

void chill_penguin_action_4_start_breath(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        boss_change_step(s, 0x04u, 0x0Eu);
        mmx_dp_w8(s, TIMER, 0x3Cu);
        enemy_sound(s, 0x72u);
    }
}

void chill_penguin_action_4_breath_1(MmxState *s) {
    object_anim_advance(s);
    chill_penguin_fire_on_frame(s);
    if (dp_dec8(s, TIMER) != 0u) {
        return;
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0030u);
    chill_penguin_spawn_shot(s);
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0050u);
    chill_penguin_spawn_shot(s);
    mmx_dp_w8(s, OBJ_STEP, 0x06u);
    mmx_dp_w8(s, TIMER, 0x3Cu);
}

void chill_penguin_action_4_breath_2(MmxState *s) {
    object_anim_advance(s);
    chill_penguin_fire_on_frame(s);
    if (dp_dec8(s, TIMER) == 0u) {
        mmx_dp_w8(s, TIMER, 0x1Eu);
        boss_change_step(s, 0x08u, 0x00u);
        mmx_dp_w8(s, FLINCHES, 0x01u);
    }
}

void chill_penguin_action_4_wait(MmxState *s) {
    chill_penguin_wait_then_pick(s);
}

void chill_penguin_sub_action_5(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: chill_penguin_action_5_init(s); break;
    case 0x02u: chill_penguin_action_5_hop_init(s); break;
    case 0x04u:
    case 0x08u: chill_penguin_action_5_hop_fall(s); break;
    case 0x06u:
    case 0x0Au: chill_penguin_action_5_slide(s); break;
    default: break;
    }
}

static void chill_penguin_start_hop(MmxState *s, uint8_t step, uint8_t time, uint8_t anim) {
    mmx_dp_w8(s, SLIDE_TIMER, time);
    boss_change_step(s, step, anim);
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_faces_right(s) ? 0xFF00u : 0x0100u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0221u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
}

void chill_penguin_action_5_init(MmxState *s) {
    chill_penguin_start_hop(s, 0x04u, 0x14u, 0x04u);
}

void chill_penguin_action_5_hop_init(MmxState *s) {
    chill_penguin_start_hop(s, 0x08u, 0x3Cu, 0x0Du);
}

void chill_penguin_action_5_hop_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        dp_inc8(s, OBJ_STEP);
        dp_inc8(s, OBJ_STEP);
        uint16_t speed = mmx_dp_r16(s, OBJ_X_SPEED);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)((speed >> 1) | (speed & 0x8000u)));
    }
    if (mmx_dp_r8(s, SLIDE_TIMER) != 0u) {
        dp_dec8(s, SLIDE_TIMER);
    }
}

void chill_penguin_action_5_slide(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, SLIDE_TIMER) != 0u) {
        dp_dec8(s, SLIDE_TIMER);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    chill_penguin_pick_next_action(s);
    enemy_anim_start(s, 0x00u);
    object_face_player(s);
}

void chill_penguin_state_defeat(MmxState *s) {
    boss_defeat_step(s);
    if (s->n) {
        boss_leave_after_defeat(s, 0x1Bu);
    } else if (mmx_dp_r8(s, OBJ_STEP) < 0x14u) {
        object_update_visibility(s);
    }
}

void chill_penguin_fire_on_frame(MmxState *s) {
    if (boss_take_frame_event(s) && enemy_anim_ended(s) && chill_penguin_spit(s, ICE_BLOCK, 0x001Au, 0x0002u)) {
        mmx_wram_w8(s, s->x + OBJ_PARAM, 0x00u);
    }
}

void chill_penguin_spawn_shot(MmxState *s) {
    if (chill_penguin_spit(s, ICE_BLOCK, mmx_wram_r16(s, WRAM_SCRATCH), 0x0010u)) {
        mmx_wram_w8(s, s->x + OBJ_PARAM, 0x01u);
    }
}

void chill_penguin_pick_next_action(MmxState *s) {
    uint8_t row = (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) << 3);
    mmx_wram_w8(s, WRAM_SCRATCH, row);
    uint8_t pick = (uint8_t)(enemy_random(s, 0x000Fu) + row);
    enemy_set_sub(s, enemy_data_r8(s, (uint16_t)(0xC45Bu + pick)));
}

static bool chill_penguin_shot_owner_dead(const MmxState *s) {
    return (mmx_wram_r8(s, mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR) + (uint32_t)OBJ_HP) & 0x7Fu) == 0u;
}

static void chill_penguin_shot_break(MmxState *s) {
    object_spawn_debris_burst(s);
    object_delete_clear_2c(s);
}

static void enemy_shot_chill_penguin_ice_break(MmxState *s) {
    enemy_sound(s, 0x78u);
    chill_penguin_shot_break(s);
}

static bool enemy_shot_chill_penguin_ice_hits_statue(MmxState *s) {
    for (uint32_t slot = 0x1428u; slot < 0x1628u; slot += 0x40u) {
        if (chill_penguin_is_statue(s, slot)) {
            s->x = (uint16_t)slot;
            object_test_hitbox_overlap(s);
            if (s->c) {
                return true;
            }
        }
    }
    return false;
}

void enemy_shot_chill_penguin_ice(MmxState *s) {
    if (chill_penguin_shot_owner_dead(s)) {
        object_delete_clear_2c(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_shot_chill_penguin_ice_state_init(s); break;
    case 0x02u:
    case 0x04u: enemy_shot_chill_penguin_ice_fall_bounce(s); break;
    case 0x06u: enemy_shot_chill_penguin_ice_move_x(s); break;
    default: break;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        enemy_shot_chill_penguin_ice_break(s);
        return;
    }
    enemy_contact_damage(s);
    if (get_a8(s) != 0u) {
        enemy_shot_chill_penguin_ice_break(s);
        return;
    }
    enemy_test_player_shots(s);
    if ((get_a8(s) & 0x80u) != 0u || enemy_shot_chill_penguin_ice_hits_statue(s)) {
        enemy_shot_chill_penguin_ice_break(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_shot_chill_penguin_ice_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 97u));
    dp_set_bits(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 98u) | 0x01u));
    mmx_dp_w8(s, OBJ_ANIM, 0x67u);
    mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, 0x00u);
    mmx_dp_w8(s, OBJ_HP, 0x03u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    bool right = enemy_faces_right(s);
    mmx_dp_w16(s, OBJ_X_SPEED, right ? 0x0400u : 0xFC00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC447u);
    enemy_anim_start(s, 0x0Au);
    if (enemy_random(s, 0x000Fu) < 0x000Au) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        return;
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0221u);
    mmx_dp_w16(s, OBJ_X_SPEED, right ? 0x0200u : 0xFE00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
}

void enemy_shot_chill_penguin_ice_fall_bounce(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        mmx_dp_w8(s, OBJ_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_STATE) + 2u));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x018Bu);
    }
}

void enemy_shot_chill_penguin_ice_move_x(MmxState *s) {
    object_apply_speed_x(s);
    object_collide_terrain(s);
}

void enemy_shot_ice_breath(MmxState *s) {
    if (chill_penguin_shot_owner_dead(s)) {
        object_delete_clear_2c(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_shot_ice_breath_state_init(s); break;
    case 0x02u: enemy_shot_ice_breath_state_fly(s); break;
    case 0x04u: enemy_shot_ice_breath_state_grow(s); break;
    case 0x06u:
    case 0x08u: enemy_shot_ice_breath_state_fall(s); break;
    case 0x0Au: enemy_shot_ice_breath_state_slide(s); break;
    default: break;
    }
}

void enemy_shot_ice_breath_state_init(MmxState *s) {
    uint8_t attr = mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 98u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 97u));
        dp_set_bits(s, OBJ_ATTR, (uint8_t)(attr | 0x01u));
        mmx_dp_w8(s, OBJ_ANIM, 0x67u);
        enemy_anim_start(s, 0x0Fu);
        mmx_dp_w16(s, OBJ_X_SPEED, enemy_faces_right(s) ? 0x0200u : 0xFE00u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC447u);
        mmx_dp_w8(s, TIMER, 0x28u);
    } else {
        mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 98u));
        dp_set_bits(s, OBJ_ATTR, attr);
        mmx_dp_w8(s, OBJ_ANIM, 0x68u);
        enemy_anim_start(s, 0x00u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC451u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x28u, 0x03u);
        mmx_dp_w8(s, OBJ_HP, 0x08u);
        mmx_dp_w8(s, 0x26u, 0x04u);
        mmx_dp_w8(s, 0x30u, 0x00u);
    }
    object_update_visibility(s);
}

void enemy_shot_ice_breath_state_fly(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
    if (dp_dec8(s, TIMER) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    if (mmx_wram_r8(s, WRAM_PLAYER_SCRIPT_HOLD) == 0u && enemy_overlaps_player(s)) {
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t slot = enemy_spawn(s, CHUNK_TYPE);
            mmx_wram_w8(s, slot + OBJ_PARAM, 0x00u);
            mmx_wram_w16(s, slot + OBJ_SPAWN_FLAG_ADDR, mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR));
        }
    }
    object_update_visibility(s);
}

void enemy_shot_ice_breath_state_grow(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        object_collide_terrain(s);
        if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u) {
            chill_penguin_shot_break(s);
            return;
        }
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
    }
    object_update_visibility(s);
}

static void enemy_shot_ice_breath_crash(MmxState *s) {
    enemy_sound(s, 0x4Cu);
    chill_penguin_shot_break(s);
}

void enemy_shot_ice_breath_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    if ((get_a8(s) & 0x80u) != 0u) {
        chill_penguin_shot_break(s);
        return;
    }
    if (enemy_on_floor(s)) {
        mmx_dp_w8(s, OBJ_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_STATE) + 2u));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        enemy_shot_ice_breath_crash(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_shot_ice_breath_state_slide(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Fu) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, ((mmx_wram_r8(s, 0x1F40u) & 0x40u) != 0u) ? 0x0200u : 0xFE00u);
        object_apply_speed_x(s);
    }
    object_collide_terrain(s);
    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    bool crash = (get_a8(s) & 0x80u) != 0u || (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u ||
        chill_penguin_shot_owner_dead(s);
    if (!crash) {
        s->x = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        object_test_hitbox_overlap(s);
        crash = s->c;
    }
    if (crash) {
        enemy_shot_ice_breath_crash(s);
        return;
    }
    object_update_visibility(s);
}

void effect_ice(MmxState *s) {
    if (chill_penguin_shot_owner_dead(s)) {
        object_delete_keep_record(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: effect_ice_state_init(s); break;
    case 0x02u: effect_ice_state_follow_player(s); break;
    case 0x04u: effect_ice_fall_and_delete(s); break;
    default: break;
    }
}

void effect_ice_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 98u));
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 97u));
        dp_set_bits(s, OBJ_ATTR, 0x01u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_ANIM, 0x67u);
        enemy_anim_start(s, 0x0Bu);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        object_update_visibility(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 98u));
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    if (mmx_wram_r8(s, WRAM_PLAYER_SCRIPT_HOLD) != 0u || mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) != 0u ||
        boss_player_dead(s) || mmx_wram_r8(s, WRAM_BOSS_DEFEATED) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    player_set_sub_state_1e(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x68u);
    enemy_anim_start(s, 0x01u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x012Cu);
    effect_ice_state_follow_player(s);
}

static void effect_ice_shatter(MmxState *s) {
    enemy_sound(s, 0x4Cu);
    object_spawn_debris_burst(s);
    object_delete_keep_record(s);
}

void effect_ice_state_follow_player(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    dp_clear_bits(s, OBJ_ATTR, 0x40u);
    dp_set_bits(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, 0x0BB9u) & 0x40u));
    if (mmx_wram_r8(s, WRAM_PLAYER_SCRIPT_HOLD) == 0u || boss_player_dead(s)) {
        effect_ice_shatter(s);
        return;
    }
    uint16_t frozen = mmx_dp_r16(s, OBJ_X_SPEED);
    if (mmx_wram_r16(s, WRAM_PLAYER_PAD_DATA + 5u) != 0u) {
        frozen = (uint16_t)(frozen - 0x000Au);
        if (frozen == 0u || (frozen & 0x8000u) != 0u) {
            frozen = 0x0001u;
        }
    }
    frozen = (uint16_t)(frozen - 1u);
    mmx_dp_w16(s, OBJ_X_SPEED, frozen);
    if (frozen == 0u) {
        if (mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) == 0u) {
            player_clear_sub_state(s);
        }
        effect_ice_shatter(s);
        return;
    }
    object_update_visibility(s);
}

void effect_ice_fall_and_delete(MmxState *s) {
    object_apply_accel_down(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
    }
}

void object_spawn_debris_burst(MmxState *s) {
    for (uint8_t left = 4u; left != 0u; left--) {
        mmx_wram_w8(s, WRAM_SCRATCH, left);
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = enemy_spawn(s, CHUNK_TYPE);
        bool right = ((left - 1u) & 0x01u) != 0u;
        bool lower = ((left - 1u) & 0x02u) != 0u;
        mmx_wram_w8(s, slot + OBJ_PARAM, left);
        mmx_wram_w16(s, slot + OBJ_SPAWN_FLAG_ADDR, mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR));
        enemy_place(s, slot, right ? 0x0008u : 0xFFF8u, lower ? 0x0004u : 0xFFFCu);
        uint16_t speed = (uint16_t)(enemy_random(s, 0x01FFu) + 0x0080u);
        mmx_wram_w16(s, slot + OBJ_X_SPEED, right ? speed : (uint16_t)(0u - speed));
        mmx_wram_w16(s, slot + OBJ_Y_SPEED, enemy_random(s, lower ? 0x03FFu : 0x01FFu));
    }
    mmx_wram_w8(s, WRAM_SCRATCH, 0x00u);
}
