#include "mmx_enemy.h"

void effect_fire_plume_ember(MmxState *s) {
    uint8_t kind = mmx_dp_r8(s, OBJ_PARAM);
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        enemy_anim_start(s, kind);
    }
    if ((kind == 0x04u || kind == 0x06u) && dp_minus16(s, OBJ_Y_SPEED)) {
        enemy_anim_start(s, (uint8_t)(kind + 1u));
    }
    object_apply_accel_down_left(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
    }
}
