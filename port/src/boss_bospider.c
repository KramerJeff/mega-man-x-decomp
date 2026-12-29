#include "mmx_boss.h"

#define PALETTE 0x34u
#define TIMER 0x35u
#define WINDOW_COLUMN 0x3Au
#define WINDOWS_LEFT 0x3Bu
#define LAST_COLUMN 0x3Cu
#define LAST_TILE 0x3Du
#define SPEED_LEVEL 0x3Eu
#define HIT_TIMER 0x3Fu
#define FADE_LEVEL OBJ_SPAWN_FLAG_ADDR
#define ATTACKED (OBJ_SPAWN_FLAG_ADDR + 1u)
#define FADE_TABLE 0x1D000u
#define SHOT_TYPE 0x2Bu
#define MAX_SHOTS 4u
#define SPEEDS 0xD6A2u

static uint16_t bospider_speed(const MmxState *s) {
    return enemy_data_r16(s, (uint16_t)(SPEEDS + mmx_dp_r8(s, SPEED_LEVEL)));
}

static uint16_t bospider_speed_down(const MmxState *s) {
    return (uint16_t)(0u - bospider_speed(s));
}

static uint8_t bospider_shot_count(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, SHOT_TYPE);
    enemy_shot_table_collect_same_type(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x63u);
    return (uint8_t)(s->y >> 1);
}

static bool bospider_above(const MmxState *s, uint16_t y) {
    return ((mmx_dp_r16(s, OBJ_Y_POS) - y) & 0x8000u) != 0u;
}

static void bospider_hum(MmxState *s) {
    if (mmx_dp_r8(s, 0x2Fu) == 0u) {
        boss_sound(s, 0x43u);
        mmx_dp_w8(s, 0x2Fu, 0x04u);
    }
    dp_dec8(s, 0x2Fu);
}

static void bospider_hold_objects(MmxState *s, uint8_t hold) {
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, hold);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, hold);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, hold);
}

void boss_bospider(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: bospider_state_init(s); break;
    case 0x02u: bospider_state_intro(s); break;
    case 0x04u: bospider_state_active(s); break;
    case 0x06u: bospider_state_defeat(s); break;
    default: break;
    }
}

void bospider_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        boss_exit_if_beaten(s);
        if (!s->z) {
            object_delete_keep_record(s);
            return;
        }
        player_set_sub_state_1e(s);
        dp_inc8(s, OBJ_SUB_STATE);
        mmx_dp_w8(s, TIMER, 0x3Cu);
        boss_play_song_if_on(s, 0x23u);
    }
    if (dp_dec8(s, TIMER) != 0u) {
        return;
    }
    enemy_init_common(s);
    mmx_dp_w8(s, 0x28u, 0x00u);
    enemy_remember_palette(s, PALETTE);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x26u, 0x08u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD652u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFD80u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    enemy_set_state(s, 0x02u);
    mmx_dp_w8(s, LAST_TILE, 0x00u);
    mmx_dp_w8(s, SPEED_LEVEL, 0x00u);
    mmx_dp_w8(s, HIT_TIMER, 0x00u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, ATTACKED, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x04u);
    mmx_dp_w8(s, 0x36u, 0x10u);
}

void bospider_state_intro(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: bospider_intro_setup(s); break;
    case 0x02u: bospider_intro_fill_health(s); break;
    case 0x04u: bospider_intro_wait(s); break;
    default: break;
    }
}

void bospider_intro_setup(MmxState *s) {
    mmx_wram_w16(s, WRAM_BOSS_SLOT, s->dp);
    mmx_dp_w8(s, OBJ_HP, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
}

void bospider_intro_fill_health(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        return;
    }
    if (boss_hp(s) != BOSS_FULL_HP) {
        mmx_dp_w8(s, OBJ_HP, (uint8_t)((boss_hp(s) + 1u) | 0x80u));
        boss_sound(s, 0x0Cu);
        return;
    }
    enemy_anim_start(s, 0x00u);
    player_clear_sub_state(s);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, TIMER, 0x10u);
    if (mmx_wram_r8(s, WRAM_MUSIC_ON) != 0u) {
        boss_play_song(s, 0x24u);
        object_update_visibility(s);
    }
}

void bospider_intro_wait(MmxState *s) {
    if (mmx_dp_r8(s, TIMER) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, TIMER, 0x30u);
        return;
    }
    dp_dec8(s, TIMER);
    object_apply_speed_y(s);
    object_anim_advance(s);
    object_update_visibility(s);
}

static void bospider_start_defeat(MmxState *s) {
    enemy_sound(s, 0x13u);
    enemy_set_state(s, 0x06u);
    mmx_dp_w8(s, OBJ_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x01u);
    mmx_wram_w8(s, WRAM_BOSS_DEFEATED, 0x01u);
    mmx_dp_w8(s, TIMER, 0x28u);
    bospider_hold_objects(s, 0x01u);
    player_freeze(s);
}

static void bospider_take_shots(MmxState *s) {
    if (!enemy_shots_hit(s)) {
        dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, PALETTE));
        enemy_contact_damage(s);
        return;
    }
    if (boss_hp(s) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    } else if (!boss_player_dead(s)) {
        bospider_start_defeat(s);
        return;
    }
    enemy_sound(s, 0x13u);
    mmx_dp_w8(s, HIT_TIMER, 0x18u);
    mmx_dp_w8(s, 0x28u, 0x05u);
    enemy_contact_damage(s);
}

void bospider_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: bospider_sub_choose_phase(s); break;
    case 0x02u: bospider_sub_aim_attack(s); break;
    case 0x04u: bospider_sub_descend(s); break;
    case 0x06u: bospider_sub_move_rail(s); break;
    case 0x08u: bospider_sub_lower_to_y100(s); break;
    case 0x0Au: bospider_sub_attack_hold(s); break;
    case 0x0Cu: bospider_sub_rise_to_y0e0(s); break;
    case 0x0Eu: bospider_sub_wait_timer(s); break;
    case 0x10u: bospider_sub_open_core(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_HP) != 0u) {
        if (mmx_dp_r8(s, HIT_TIMER) != 0u) {
            dp_dec8(s, HIT_TIMER);
        }
        bospider_take_shots(s);
    }
    object_update_visibility(s);
}

void bospider_sub_choose_phase(MmxState *s) {
    uint8_t hp = boss_hp(s);
    if (((hp - 0x10u) & 0x80u) == 0u) {
        mmx_dp_w8(s, SPEED_LEVEL, 0x00u);
    } else {
        mmx_dp_w8(s, SPEED_LEVEL, (((hp - 0x08u) & 0x80u) == 0u) ? 0x02u : 0x04u);
    }
    uint16_t column = enemy_random(s, 0x0003u);
    mmx_dp_w16(s, OBJ_X_POS, enemy_data_r16(s, (uint16_t)(0xD65Cu + column * 2u)));
    mmx_dp_w16(s, OBJ_Y_SPEED, bospider_speed_down(s));
    mmx_dp_w8(s, TIMER, 0x30u);
    mmx_dp_w8(s, 0x36u, 0x20u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
}

static uint8_t bospider_next_column(MmxState *s) {
    uint8_t mask = ((mmx_dp_r8(s, WINDOW_COLUMN) & 0x80u) != 0u) ? 0x03u : 0x01u;
    uint8_t last = mmx_dp_r8(s, LAST_COLUMN);
    mmx_wram_w8(s, WRAM_SCRATCH, mask);
    uint8_t pick = (uint8_t)enemy_random(s, mask);
    if (pick == 0x03u) {
        pick = 0x00u;
    }
    if (last == 0x00u) {
        return (pick != 0u) ? 0x02u : 0x01u;
    }
    if (last == 0x01u) {
        return (pick != 0u) ? 0x00u : 0x02u;
    }
    return pick;
}

void bospider_sub_aim_attack(MmxState *s) {
    while ((mmx_dp_r8(s, WINDOWS_LEFT) & 0x80u) == 0u) {
        dp_dec8(s, WINDOWS_LEFT);
        uint8_t column = bospider_next_column(s);
        mmx_dp_w8(s, WINDOW_COLUMN, column);
        mmx_dp_w8(s, LAST_COLUMN, column);
        bospider_spawn_effect_bospider_door(s);
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Eu);
    mmx_dp_w8(s, TIMER, 0x3Cu);
}

void bospider_sub_wait_timer(MmxState *s) {
    if (mmx_dp_r8(s, TIMER) != 0u) {
        dp_dec8(s, TIMER);
    } else {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
}

void bospider_sub_descend(MmxState *s) {
    bospider_hum(s);
    object_apply_speed_y(s);
    object_anim_advance(s);
    if (bospider_above(s, 0x01B0u)) {
        bospider_follow_rail(s);
    } else {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x10u);
        enemy_anim_start(s, 0x09u);
        mmx_dp_w8(s, TIMER, 0x18u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
    }
    bospider_test_attack(s);
}

void bospider_sub_move_rail(MmxState *s) {
    bospider_hum(s);
    object_apply_speed_x(s);
    object_anim_advance(s);
    bospider_follow_rail(s);
    bospider_test_attack(s);
}

static bool bospider_try_early_attack(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_X_ACCEL) != 0u || mmx_dp_r8(s, OBJ_GRAVITY) != 0u) {
        return false;
    }
    if (mmx_dp_r8(s, ATTACKED) != 0u) {
        mmx_dp_w8(s, ATTACKED, 0x00u);
        return false;
    }
    if (enemy_random(s, 0x0003u) != 0u) {
        return false;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(s, OBJ_STEP, 0x0Cu);
    mmx_dp_w8(s, TIMER, 0x20u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x01u);
    mmx_dp_w8(s, ATTACKED, 0x01u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
    return true;
}

void bospider_sub_lower_to_y100(MmxState *s) {
    if (bospider_above(s, 0x0100u)) {
        object_apply_speed_y(s);
        object_anim_advance(s);
        return;
    }
    if (bospider_try_early_attack(s)) {
        return;
    }
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x01u);
    if (dp_dec8(s, TIMER) != 0u) {
        object_anim_advance(s);
        return;
    }
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
    mmx_dp_w8(s, WINDOW_COLUMN, 0x80u);
    mmx_dp_w8(s, LAST_COLUMN, 0x80u);
    mmx_dp_w8(s, WINDOWS_LEFT, 0x08u);
}

static void bospider_fire_volley(MmxState *s) {
    for (uint16_t entry = 0x0026u; entry != 0xFFFEu; entry = (uint16_t)(entry - 0x000Au)) {
        uint16_t row = (uint16_t)(0xD664u + entry);
        mmx_dp_w16(s, 0x37u, entry);
        if (bospider_shot_count(s) >= MAX_SHOTS) {
            return;
        }
        enemy_shot_table_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = enemy_spawn(s, SHOT_TYPE);
        uint16_t dx = enemy_data_r16(s, (uint16_t)(row - 2u));
        uint16_t dy = enemy_data_r16(s, (uint16_t)(row - 4u));
        enemy_copy_look(s, slot, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, PALETTE)));
        mmx_wram_w16(s, slot + OBJ_PARAM, enemy_data_r16(s, row));
        mmx_wram_w16(s, WRAM_SCRATCH, dx);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, dy);
        mmx_wram_w16(s, slot + OBJ_X_SPEED, enemy_data_r16(s, (uint16_t)(row - 6u)));
        mmx_wram_w16(s, slot + OBJ_Y_SPEED, enemy_data_r16(s, (uint16_t)(row - 8u)));
        enemy_place(s, slot, dx, dy);
        mmx_wram_w16(s, slot + OBJ_SPAWN_FLAG_ADDR, s->dp);
    }
    mmx_dp_w16(s, 0x37u, 0xFFFEu);
}

void bospider_sub_attack_hold(MmxState *s) {
    uint8_t left = dp_dec8(s, TIMER);
    if (left == 0u) {
        mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
        mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, OBJ_STEP));
        enemy_anim_start(s, 0x00u);
    } else if (left == 0x10u) {
        bospider_fire_volley(s);
    }
}

void bospider_sub_rise_to_y0e0(MmxState *s) {
    if (bospider_above(s, 0x00E0u)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    } else {
        object_apply_speed_y(s);
    }
    object_anim_advance(s);
}

void bospider_sub_open_core(MmxState *s) {
    if (enemy_anim_ended(s)) {
        enemy_anim_start(s, 0x01u);
    }
    if (mmx_dp_r8(s, TIMER) != 0u) {
        dp_dec8(s, TIMER);
        if (mmx_dp_r8(s, HIT_TIMER) == 0u) {
            mmx_dp_w8(s, 0x28u, 0x0Au);
        }
    } else {
        mmx_dp_w8(s, TIMER, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
        mmx_dp_w8(s, 0x28u, 0x00u);
        enemy_anim_start(s, 0x00u);
    }
    object_anim_advance(s);
}

void bospider_state_defeat(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: bospider_defeat_hold(s); break;
    case 0x02u: bospider_defeat_shake(s); break;
    case 0x04u: bospider_defeat_fade_setup(s); break;
    case 0x06u: bospider_defeat_fade_white(s); break;
    case 0x08u: bospider_defeat_fade_out(s); break;
    case 0x0Au: bospider_defeat_finish(s); break;
    default: break;
    }
}

void bospider_defeat_hold(MmxState *s) {
    if (mmx_dp_r8(s, TIMER) != 0u) {
        mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
        dp_dec8(s, TIMER);
    } else {
        bospider_hold_objects(s, 0x00u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        boss_command(s, 0xF6u, 0x02u);
        player_set_sub_state_1e(s);
        mmx_wram_w8(s, 0x0BB9u, (uint8_t)(mmx_wram_r8(s, 0x0BB9u) | 0x30u));
        mmx_dp_w8(s, TIMER, 0xFFu);
    }
    object_update_visibility(s);
}

void bospider_defeat_shake(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x1Fu) == 0u) {
        set_a8(s, 0x20u);
        camera_shake_y_start(s);
    }
    if (dp_dec8(s, TIMER) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFC0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFC0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x007Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x007Fu);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x03u);
    object_update_visibility(s);
    object_spawn_effect_random(s);
}

void bospider_defeat_fade_setup(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    for (uint16_t i = 0; i < 7u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + i, enemy_data_r8(s, (uint16_t)(0xD6A8u + i)));
    }
    for (uint16_t i = 0; i < 10u; i++) {
        mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + i, enemy_data_r8(s, (uint16_t)(0xD6AFu + i)));
    }
    bospider_table_7fd000_clear(s);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x3Fu);
    mmx_wram_w8(s, WRAM_COLDATA_RED, 0x00u);
    mmx_dp_w8(s, FADE_LEVEL, 0x01u);
    bospider_spread_from_middle(s);
    mmx_dp_w8(s, TIMER, 0xC0u);
    object_update_visibility(s);
}

void bospider_defeat_fade_white(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u && mmx_dp_r8(s, FADE_LEVEL) != 0x1Fu) {
        dp_inc8(s, FADE_LEVEL);
    }
    if (mmx_dp_r8(s, TIMER) == 0xB0u) {
        boss_sound(s, 0x21u);
    }
    uint8_t left = dp_dec8(s, TIMER);
    if (left == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_wram_w8(s, WRAM_COLDATA_RED, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x1Fu);
        mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x1Fu);
        mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, 0x00u);
        return;
    }
    if (left >= 0xB0u) {
        bospider_spread_from_middle(s);
    } else {
        bospider_spread_from_middle_by_8(s);
    }
    object_update_visibility(s);
}

static uint8_t bospider_darken(MmxState *s, uint32_t addr) {
    uint8_t level = (uint8_t)(mmx_wram_r8(s, addr) - 1u);
    mmx_wram_w8(s, addr, level);
    return level;
}

void bospider_defeat_fade_out(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        return;
    }
    bospider_darken(s, WRAM_COLDATA_RED);
    bospider_darken(s, WRAM_COLDATA_GREEN);
    if (bospider_darken(s, WRAM_COLDATA_BLUE) == 0u) {
        mmx_wram_w8(s, WRAM_STAGE_EXIT, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    }
}

void bospider_defeat_finish(MmxState *s) {
    mmx_wram_w8(s, WRAM_BOSS_DEFEATED, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x00u);
    player_clear_sub_state(s);
    mmx_wram_w8(s, 0x1F10u, 0x04u);
    mmx_wram_w8(s, WRAM_SIGMA_PROGRESS, 0x01u);
    object_delete_keep_record(s);
}

void bospider_test_attack(MmxState *s) {
    if (bospider_shot_count(s) >= MAX_SHOTS || !bospider_above(s, 0x017Au)) {
        return;
    }
    if (enemy_abs_diff(mmx_wram_r16(s, WRAM_PLAYER_Y_POS), mmx_dp_r16(s, OBJ_Y_POS)) < 0x0020u) {
        mmx_dp_w8(s, OBJ_STEP, mmx_dp_r8(s, OBJ_SUB_STATE));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, TIMER, 0x20u);
    }
}

void bospider_follow_rail(MmxState *s) {
    uint8_t behind = 0x00u;
    if (dp_minus16(s, OBJ_X_SPEED)) {
        behind = 0x08u;
    } else if (mmx_dp_r16(s, OBJ_X_SPEED) != 0u) {
        behind = 0xF8u;
    }
    uint8_t tile = enemy_probe(s, behind, 0xF0u);
    uint8_t last = mmx_dp_r8(s, LAST_TILE);
    mmx_dp_w8(s, LAST_TILE, tile);
    if (tile == last || (tile != 0x14u && tile != 0x16u)) {
        return;
    }
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0x04u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w16(s, OBJ_X_SPEED, (tile == 0x14u) ? bospider_speed(s) : bospider_speed_down(s));
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, bospider_speed_down(s));
}

void bospider_spawn_effect_bospider_door(MmxState *s) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x3Cu);
    mmx_wram_w16(s, slot + OBJ_X_POS, enemy_data_r16(s, (uint16_t)(0xD68Cu + mmx_dp_r8(s, WINDOW_COLUMN) * 2u)));
    mmx_wram_w16(s, slot + OBJ_Y_POS, enemy_data_r16(s, (uint16_t)(0xD692u + mmx_dp_r8(s, WINDOWS_LEFT) * 2u)));
    mmx_wram_w16(s, slot + OBJ_SPAWN_FLAG_ADDR, s->dp);
    enemy_copy_look(s, slot, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, PALETTE) | 0x0Au));
    mmx_wram_w8(s, slot + OBJ_SPRITE_LIST, 0x06u);
}

static void bospider_set_middle(MmxState *s, uint32_t first, uint32_t count) {
    uint8_t color = (uint8_t)(mmx_dp_r8(s, FADE_LEVEL) | 0xE0u);
    for (uint32_t i = 0; i < count; i++) {
        mmx_wram_w8(s, FADE_TABLE + first + i, color);
    }
}

void bospider_spread_from_middle(MmxState *s) {
    for (uint32_t i = 0; i < 0x70u; i++) {
        mmx_wram_w8(s, FADE_TABLE + i, mmx_wram_r8(s, FADE_TABLE + 1u + i));
    }
    for (uint32_t i = 0; i < 0x6Fu; i++) {
        mmx_wram_w8(s, FADE_TABLE + 0xDFu - i, mmx_wram_r8(s, FADE_TABLE + 0xDEu - i));
    }
    bospider_set_middle(s, 0x70u, 1u);
}

void bospider_spread_from_middle_by_8(MmxState *s) {
    for (uint32_t i = 0; i < 0x6Du; i++) {
        mmx_wram_w8(s, FADE_TABLE + i, mmx_wram_r8(s, FADE_TABLE + 8u + i));
    }
    for (uint32_t i = 0; i < 0x6Du; i++) {
        mmx_wram_w8(s, FADE_TABLE + 0xDFu - i, mmx_wram_r8(s, FADE_TABLE + 0xD5u - i));
    }
    bospider_set_middle(s, 0x6Cu, 8u);
}

void bospider_table_7fd000_clear(MmxState *s) {
    for (uint32_t i = 0; i < 0xE0u; i++) {
        mmx_wram_w8(s, FADE_TABLE + i, 0x00u);
    }
}
