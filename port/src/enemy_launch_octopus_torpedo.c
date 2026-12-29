#include "mmx_enemy.h"

static void enemy_launch_octopus_torpedo_finish_frame(MmxState *s) {
    if (enemy_shots_hit(s)) {
        object_spawn_effect_here(s);
        object_delete_keep_record(s);
        return;
    }
    enemy_contact_damage(s);
    if (get_a8(s) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
    }
}

static void enemy_launch_octopus_torpedo_set_speed_from_heading(MmxState *s) {
    uint16_t entry = (uint16_t)(0xEE37u + (uint8_t)(mmx_dp_r8(s, 0x33u) << 2));
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_data_r16(s, entry));
    mmx_dp_w16(s, OBJ_Y_SPEED, enemy_data_r16(s, (uint16_t)(entry + 2u)));
}

static uint8_t enemy_launch_octopus_torpedo_speed_sixteenth(const MmxState *s, uint8_t off) {
    uint16_t v = mmx_dp_r16(s, off);
    if ((v & 0x8000u) != 0u) {
        v = (uint16_t)(0u - v);
    }
    return (uint8_t)(v >> 4);
}

void enemy_launch_octopus_torpedo(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)parent + OBJ_HP) & 0x7Fu) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_launch_octopus_torpedo_state_init(s); break;
    case 0x02u: enemy_launch_octopus_torpedo_state_homing(s); break;
    case 0x04u: enemy_launch_octopus_torpedo_accel_up_right(s); break;
    case 0x06u: enemy_launch_octopus_torpedo_accel_down_right(s); break;
    case 0x08u: enemy_launch_octopus_torpedo_accel_down_left(s); break;
    case 0x0Au: enemy_launch_octopus_torpedo_accel_up_left(s); break;
    default: break;
    }
}

void enemy_launch_octopus_torpedo_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) + 0x02u));
    bool odd = (mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u;
    mmx_dp_w8(s, 0x33u, odd ? 0x08u : 0x18u);
    enemy_anim_start(s, odd ? 0x21u : 0x19u);
    enemy_launch_octopus_torpedo_set_speed_from_heading(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC6FDu);
    object_update_visibility(s);
}

void enemy_launch_octopus_torpedo_state_homing(MmxState *s) {
    object_apply_speed(s);
    if (((mmx_dp_r8(s, OBJ_PARAM) ^ mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE)) & 0x01u) != 0u) {
        object_angle_to_player(s);
        uint8_t diff = (uint8_t)(get_a8(s) - mmx_dp_r8(s, 0x33u));
        if (diff != 0u) {
            uint8_t heading = (uint8_t)(mmx_dp_r8(s, 0x33u) + (((diff & 0x10u) != 0u) ? 0xFFu : 0x01u));
            mmx_dp_w8(s, 0x33u, (uint8_t)(heading & 0x1Fu));
            enemy_launch_octopus_torpedo_set_speed_from_heading(s);
            enemy_anim_start(s, (uint8_t)(((mmx_dp_r8(s, 0x33u) ^ 0x1Fu) >> 1) + 0x15u));
        } else {
            mmx_dp_w8(s, OBJ_X_ACCEL, enemy_launch_octopus_torpedo_speed_sixteenth(s, OBJ_X_SPEED));
            mmx_dp_w8(s, OBJ_GRAVITY, enemy_launch_octopus_torpedo_speed_sixteenth(s, OBJ_Y_SPEED));
            mmx_dp_w8(s, OBJ_STATE, (uint8_t)(((mmx_dp_r8(s, 0x33u) >> 2) & 0x06u) + 0x04u));
        }
    }
    enemy_launch_octopus_torpedo_finish_frame(s);
}

void enemy_launch_octopus_torpedo_accel_up_right(MmxState *s) {
    object_apply_accel_up_right(s);
    enemy_launch_octopus_torpedo_finish_frame(s);
}

void enemy_launch_octopus_torpedo_accel_down_right(MmxState *s) {
    object_apply_accel_down_right(s);
    enemy_launch_octopus_torpedo_finish_frame(s);
}

void enemy_launch_octopus_torpedo_accel_down_left(MmxState *s) {
    object_apply_accel_down_left(s);
    enemy_launch_octopus_torpedo_finish_frame(s);
}

void enemy_launch_octopus_torpedo_accel_up_left(MmxState *s) {
    object_apply_accel_up_left(s);
    enemy_launch_octopus_torpedo_finish_frame(s);
}
