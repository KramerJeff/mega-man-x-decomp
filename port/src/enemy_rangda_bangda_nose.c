#include "mmx_enemy.h"

#define WRAM_SENTRY_STATUS 0x1F41u
#define SENTRY_FLAGS 0x33u
#define HIT_TIMER 0x34u
#define ROUTE 0x35u
#define HOME_X 0x1480u
#define HOME_Y 0x0090u
#define FLAG_BOUNCED 0x80u
#define FLAG_HIDDEN 0x40u

static bool enemy_rangda_bangda_nose_near(uint16_t pos, uint16_t home) {
    return (uint16_t)(pos - home + 0x0008u) < 0x0010u;
}

static void enemy_rangda_bangda_nose_bounce(MmxState *s, uint8_t sides, uint8_t speed) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & sides) != 0u) {
        dp_set_bits(s, SENTRY_FLAGS, FLAG_BOUNCED);
        dp_negate16(s, speed);
    }
}

static void enemy_rangda_bangda_nose_spawn_trail(MmxState *s) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x3Bu);
    mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)(mmx_dp_r8(s, ROUTE) + 0x02u));
    mmx_wram_w16(s, slot + 0x0Cu, s->dp);
    enemy_place(s, slot, 0x0000u, 0x0000u);
}

void enemy_rangda_bangda_nose(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_rangda_bangda_nose_state_init(s); break;
    case 0x02u: enemy_rangda_bangda_nose_state_active(s); break;
    case 0x04u: enemy_rangda_bangda_nose_state_die(s); break;
    default: break;
    }
}

void enemy_rangda_bangda_nose_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x28u, 0x07u);
    mmx_dp_w8(s, OBJ_HP, 0x0Cu);
    mmx_dp_w8(s, 0x26u, 0x06u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD55Bu);
    mmx_dp_w8(s, SENTRY_FLAGS, 0x00u);
    mmx_dp_w8(s, 0x36u, mmx_dp_r8(s, OBJ_ATTR));
}

void enemy_rangda_bangda_nose_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, mmx_dp_r8(s, 0x36u));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_rangda_bangda_nose_sub_idle(s); break;
    case 0x02u: enemy_rangda_bangda_nose_sub_rise_dispatch(s); break;
    case 0x04u: enemy_rangda_bangda_nose_sub_attack(s); break;
    case 0x06u: enemy_rangda_bangda_nose_sub_sink_dispatch(s); break;
    default: break;
    }
    bool hidden = (mmx_dp_r8(s, SENTRY_FLAGS) & FLAG_HIDDEN) != 0u;
    mmx_dp_w8(s, 0x30u, hidden ? 0x01u : 0x00u);
    if (!hidden) {
        if (enemy_shots_hit(s)) {
            if ((get_a8(s) & 0x80u) != 0u) {
                mmx_dp_w8(s, OBJ_STATE, 0x04u);
                enemy_rangda_bangda_nose_spawn_effect(s);
                object_spawn_effect_here(s);
            }
            dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
            enemy_sound(s, 0x13u);
            mmx_dp_w8(s, 0x28u, 0x05u);
            mmx_dp_w8(s, HIT_TIMER, 0x3Cu);
        }
        enemy_contact_damage(s);
    }
    if (mmx_dp_r8(s, HIT_TIMER) != 0u && dp_dec8(s, HIT_TIMER) == 0u) {
        mmx_dp_w8(s, 0x28u, 0x07u);
    }
    object_collide_terrain(s);
    object_update_visibility(s);
}

void enemy_rangda_bangda_nose_sub_idle(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STEP, 0x01u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_wram_w8(s, WRAM_SENTRY_STATUS, 0x00u);
    dp_set_bits(s, SENTRY_FLAGS, FLAG_HIDDEN);
    enemy_anim_start(s, 0x02u);
}

void enemy_rangda_bangda_nose_sub_rise_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_rangda_bangda_nose_rise_init(s); break;
    case 0x02u: enemy_rangda_bangda_nose_rise_windup(s); break;
    case 0x04u: enemy_rangda_bangda_nose_rise_move(s); break;
    default: break;
    }
}

void enemy_rangda_bangda_nose_rise_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_wram_w8(s, WRAM_SENTRY_STATUS, 0x01u);
    enemy_anim_start(s, 0x03u);
}

void enemy_rangda_bangda_nose_rise_windup(MmxState *s) {
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF00u);
    }
    object_anim_advance(s);
}

void enemy_rangda_bangda_nose_rise_move(MmxState *s) {
    object_apply_speed_y(s);
    if (mmx_dp_r16(s, OBJ_Y_POS) > HOME_Y) {
        mmx_dp_w16(s, OBJ_Y_POS, HOME_Y);
        enemy_set_sub(s, 0x04u);
    }
}

void enemy_rangda_bangda_nose_sub_attack(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        dp_clear_bits(s, SENTRY_FLAGS, FLAG_HIDDEN);
        uint8_t route = (uint8_t)enemy_random(s, 0x0001u);
        mmx_dp_w8(s, ROUTE, route);
        mmx_dp_w16(s, OBJ_X_SPEED, enemy_data_r16(s, (uint16_t)(0xD565u + route * 4u)));
        mmx_dp_w16(s, OBJ_Y_SPEED, enemy_data_r16(s, (uint16_t)(0xD567u + route * 4u)));
        dp_clear_bits(s, SENTRY_FLAGS, FLAG_BOUNCED);
        enemy_rangda_bangda_nose_spawn_trail(s);
        return;
    }
    enemy_rangda_bangda_nose_bounce(s, 0x03u, OBJ_X_SPEED);
    enemy_rangda_bangda_nose_bounce(s, 0x0Cu, OBJ_Y_SPEED);
    if ((mmx_dp_r8(s, SENTRY_FLAGS) & FLAG_BOUNCED) != 0u &&
        enemy_rangda_bangda_nose_near(mmx_dp_r16(s, OBJ_X_POS), HOME_X) && enemy_rangda_bangda_nose_near(mmx_dp_r16(s, OBJ_Y_POS), HOME_Y)) {
        mmx_dp_w16(s, OBJ_X_POS, HOME_X);
        mmx_dp_w16(s, OBJ_Y_POS, HOME_Y);
        enemy_set_sub(s, 0x06u);
        dp_set_bits(s, SENTRY_FLAGS, FLAG_HIDDEN);
        return;
    }
    object_apply_speed(s);
}

void enemy_rangda_bangda_nose_sub_sink_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STEP)) {
    case 0x00u: enemy_rangda_bangda_nose_sink_init(s); break;
    case 0x02u: enemy_rangda_bangda_nose_sink_move(s); break;
    case 0x04u: enemy_rangda_bangda_nose_sink_end(s); break;
    default: break;
    }
}

void enemy_rangda_bangda_nose_sink_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STEP, 0x02u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0080u);
    enemy_anim_start(s, 0x04u);
}

void enemy_rangda_bangda_nose_sink_move(MmxState *s) {
    object_apply_speed_y(s);
    if (mmx_dp_r16(s, OBJ_Y_POS) <= 0x0088u) {
        mmx_dp_w16(s, OBJ_Y_POS, 0x0088u);
        mmx_dp_w8(s, OBJ_STEP, 0x04u);
    }
}

void enemy_rangda_bangda_nose_sink_end(MmxState *s) {
    if (enemy_anim_ended(s)) {
        enemy_set_sub(s, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_rangda_bangda_nose_state_die(MmxState *s) {
    mmx_wram_w8(s, WRAM_SENTRY_STATUS, 0x80u);
    object_delete_keep_record(s);
}

void enemy_rangda_bangda_nose_spawn_effect(MmxState *s) {
    mmx_wram_w8(s, WRAM_GFX_SET_ATTR + 143u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x20u));
    for (uint32_t i = 0; i < 16u; i++) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = enemy_spawn(s, 0x2Bu);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        dp_flip_bits(s, OBJ_ATTR, 0x40u);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)((enemy_random(s, 0x0003u) + 0x5Du) | 0x80u));
        enemy_place(s, slot, 0x0000u, 0x0000u);
    }
}
