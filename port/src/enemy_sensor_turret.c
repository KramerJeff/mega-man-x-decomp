#include "mmx_enemy.h"

static uint16_t enemy_sensor_turret_shot_speed(const MmxState *s, uint16_t addr) {
    uint16_t v = enemy_data_r16(s, addr);
    uint16_t scaled = (uint16_t)(v << 3);
    return ((v & 0x8000u) != 0u) ? (uint16_t)(scaled | 0xF000u) : scaled;
}

void enemy_sensor_turret(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_sensor_turret_state_init(s); break;
    case 0x02u: enemy_sensor_turret_state_idle(s); break;
    case 0x04u: enemy_sensor_turret_state_aim(s); break;
    case 0x06u: enemy_sensor_turret_state_fire(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_HP) != 0u && enemy_shots_hit(s) && enemy_out_of_hp(s)) {
        object_spawn_effect_here(s);
        object_delete(s);
        return;
    }
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    object_solid_push_player(s);
    object_update_visibility(s);
    if (enemy_left_area(s)) {
        object_delete(s);
    }
}

void enemy_sensor_turret_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD221u);
    enemy_anim_start(s, 0x00u);
}

void enemy_sensor_turret_state_idle(MmxState *s) {
    if (mmx_dp_r8(s, 0x36u) == 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    enemy_anim_start(s, 0x01u);
    mmx_dp_w8(s, 0x33u, 0x20u);
}

void enemy_sensor_turret_state_aim(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0x04u) {
        enemy_sensor_turret_pick_angle_dir(s);
    }
    if (mmx_dp_r8(s, 0x33u) != 0u) {
        object_anim_advance(s);
        return;
    }
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
}

void enemy_sensor_turret_pick_angle_dir(MmxState *s) {
    object_angle_to_player(s);
    uint8_t angle = (uint8_t)(get_a8(s) & 0xFEu);
    bool left = angle >= 0x10u;
    uint8_t slope = (uint8_t)((left ? 0x20u - angle : angle) >> 1);
    uint16_t entry = (uint16_t)(angle * 4u);
    mmx_dp_w8(s, 0x34u, angle);
    mmx_dp_w8(s, OBJ_PARAM, enemy_data_r8(s, (uint16_t)(0xD226u + slope)));
    uint8_t attr = mmx_dp_r8(s, OBJ_ATTR);
    mmx_dp_w8(s, 0x35u, left ? (uint8_t)(attr & 0xBFu) : (uint8_t)(attr | 0x40u));
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_sensor_turret_shot_speed(s, (uint16_t)(0xEE37u + entry)));
    mmx_dp_w16(s, OBJ_Y_SPEED, enemy_sensor_turret_shot_speed(s, (uint16_t)(0xEE39u + entry)));
}

void enemy_sensor_turret_state_fire(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = enemy_spawn(s, 0x1Cu);
        mmx_dp_w8(s, 0x36u, 0x00u);
        mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, 0x35u));
        mmx_wram_w8(s, slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
        mmx_wram_w8(s, slot + 0x0Bu, mmx_dp_r8(s, OBJ_PARAM));
        enemy_place(s, slot, 0x0000u, 0x0000u);
        mmx_wram_w16(s, slot + 0x1Au, mmx_dp_r16(s, OBJ_X_SPEED));
        mmx_wram_w16(s, slot + 0x1Cu, mmx_dp_r16(s, OBJ_Y_SPEED));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
        enemy_sound(s, 0x55u);
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
}
