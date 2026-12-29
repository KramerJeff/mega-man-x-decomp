#include "mmx_enemy.h"

static void enemy_flame_mammoth_trunk_follow_parent(MmxState *s) {
    enemy_flame_mammoth_trunk_anim_start_unless_parent_bit7(s);
    enemy_flame_mammoth_trunk_copy_parent_state(s);
    enemy_flame_mammoth_trunk_copy_parent_position(s);
    object_anim_advance(s);
}

void enemy_flame_mammoth_trunk(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_flame_mammoth_trunk_state_init(s); break;
    case 0x02u: enemy_flame_mammoth_trunk_state_follow_a(s); break;
    case 0x04u: enemy_flame_mammoth_trunk_state_follow_b(s); break;
    case 0x06u:
    case 0x08u: enemy_flame_mammoth_trunk_state_follow_c(s); break;
    case 0x0Au: enemy_flame_mammoth_trunk_state_fall(s); break;
    default: break;
    }
}

void enemy_flame_mammoth_trunk_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w8(s, 0x33u, 0x3Cu);
    }
    if (dp_dec8(s, 0x33u) != 0u) {
        return;
    }
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    enemy_anim_start(s, 0x06u);
}

void enemy_flame_mammoth_trunk_state_follow_a(MmxState *s) {
    enemy_flame_mammoth_trunk_follow_parent(s);
    object_update_visibility(s);
}

void enemy_flame_mammoth_trunk_state_follow_b(MmxState *s) {
    enemy_flame_mammoth_trunk_follow_parent(s);
    object_update_visibility(s);
}

void enemy_flame_mammoth_trunk_state_follow_c(MmxState *s) {
    enemy_flame_mammoth_trunk_follow_parent(s);
    if (mmx_dp_r8(s, OBJ_STEP) >= 0x14u) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_flame_mammoth_trunk_state_fall(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
        enemy_anim_start(s, 0x12u);
    }
    object_apply_accel_down(s);
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            object_delete_keep_record(s);
        }
    }
}

void enemy_flame_mammoth_trunk_copy_parent_state(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, parent + 0x36u) == 0u) {
        enemy_set_state(s, 0x0Au);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, mmx_wram_r8(s, parent + 0x01u));
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_wram_r8(s, parent + 0x02u));
    mmx_dp_w8(s, OBJ_STEP, mmx_wram_r8(s, parent + 0x03u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, parent + 0x11u));
}

void enemy_flame_mammoth_trunk_copy_parent_position(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, parent + 0x05u));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, parent + 0x08u));
}

void enemy_flame_mammoth_trunk_anim_start_unless_parent_bit7(MmxState *s) {
    uint8_t anim = mmx_wram_r8(s, (uint32_t)mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR) + 0x37u);
    if ((anim & 0x80u) == 0u) {
        enemy_anim_start(s, anim);
    }
}
