#include "mmx_enemy.h"

static void enemy_spring_launcher_settle_anim(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x81u) {
        enemy_anim_start(s, 0x00u);
    }
}

static bool enemy_spring_launcher_player_released(MmxState *s) {
    if (dp_minus16(s, OBJ_Y_SPEED) && enemy_overlaps_player(s)) {
        return true;
    }
    return mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) != 0u || mmx_wram_r8(s, WRAM_PLAYER_SOLID_FLAGS) != 0u;
}

static void enemy_spring_launcher_launch_player(MmxState *s) {
    uint16_t speed = (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - mmx_dp_r8(s, OBJ_GRAVITY));
    uint8_t sign = ((speed & 0x8000u) != 0u) ? 0xFFu : 0x00u;
    uint32_t height = mmx_dp_r16(s, 0x33u) | ((uint32_t)mmx_dp_r8(s, 0x35u) << 16);
    mmx_dp_w16(s, OBJ_Y_SPEED, speed);
    mmx_wram_w8(s, WRAM_SCRATCH, sign);
    height -= speed | ((uint32_t)sign << 16);
    mmx_dp_w16(s, 0x33u, (uint16_t)height);
    mmx_dp_w8(s, 0x35u, (uint8_t)(height >> 16));
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, mmx_dp_r16(s, 0x34u));
}

void enemy_spring_launcher(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_spring_launcher_state_init(s); break;
    case 0x02u: enemy_spring_launcher_state_wait_player(s); break;
    case 0x04u: enemy_spring_launcher_state_active(s); break;
    default: break;
    }
    enemy_test_player_shots(s);
    object_update_visibility(s);
    if (enemy_left_area(s)) {
        object_delete(s);
    }
}

void enemy_spring_launcher_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD1CBu);
    enemy_anim_start(s, 0x00u);
}

void enemy_spring_launcher_state_wait_player(MmxState *s) {
    enemy_spring_launcher_settle_anim(s);
    if (enemy_overlaps_player(s)) {
        enemy_anim_start(s, 0x01u);
        set_a8(s, 0x70u);
        apu_queue_sound_long(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x36u, 0x04u);
        mmx_dp_w16(s, 0x34u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0007u));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0800u);
        mmx_dp_w8(s, 0x33u, mmx_dp_r8(s, OBJ_Y_SUB));
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    }
    object_anim_advance(s);
}

void enemy_spring_launcher_state_active(MmxState *s) {
    enemy_spring_launcher_settle_anim(s);
    bool first = mmx_dp_r8(s, 0x36u) != 0u;
    if (first) {
        mmx_dp_w8(s, 0x36u, 0x00u);
    }
    if (!first && enemy_spring_launcher_player_released(s)) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
    } else {
        enemy_spring_launcher_launch_player(s);
    }
    object_anim_advance(s);
}
