#include "mmx_enemy.h"

static void enemy_death_rogumer_arm_finish_frame(MmxState *s) {
    enemy_death_rogumer_arm_follow_parent(s);
    object_update_visibility(s);
}

void enemy_death_rogumer_arm(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_death_rogumer_arm_state_init(s); break;
    case 0x02u: enemy_death_rogumer_arm_state_extend(s); break;
    case 0x04u: enemy_death_rogumer_arm_state_hold(s); break;
    case 0x06u: enemy_death_rogumer_arm_state_retract(s); break;
    default: break;
    }
}

void enemy_death_rogumer_arm_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x30u);
    mmx_dp_w16(s, 0x33u, 0x0000u);
    mmx_dp_w16(s, 0x35u, 0x0000u);
    enemy_death_rogumer_arm_finish_frame(s);
}

void enemy_death_rogumer_arm_state_extend(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        dp_inc8(s, 0x35u);
        if (dp_dec8(s, 0x37u) == 0u) {
            dp_inc8(s, OBJ_SUB_STATE);
        }
    } else {
        object_anim_advance(s);
        if (enemy_anim_ended(s)) {
            enemy_set_state(s, 0x04u);
            enemy_anim_start(s, 0x01u);
        }
    }
    enemy_death_rogumer_arm_finish_frame(s);
}

void enemy_death_rogumer_arm_state_hold(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        enemy_anim_start(s, 0x02u);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
    }
    enemy_death_rogumer_arm_finish_frame(s);
}

void enemy_death_rogumer_arm_state_retract(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        object_anim_advance(s);
        if (!enemy_anim_ended(s)) {
            enemy_death_rogumer_arm_finish_frame(s);
            return;
        }
        dp_inc8(s, OBJ_SUB_STATE);
        mmx_dp_w8(s, 0x37u, 0x30u);
    }
    dp_dec8(s, 0x35u);
    if (dp_dec8(s, 0x37u) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    enemy_death_rogumer_arm_finish_frame(s);
}

void enemy_death_rogumer_arm_follow_parent(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, parent + 0x05u));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, parent + 0x08u) - 0x0021u + mmx_dp_r16(s, 0x35u)));
}
