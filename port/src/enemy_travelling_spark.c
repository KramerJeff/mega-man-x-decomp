#include "mmx_enemy.h"

static bool enemy_travelling_spark_moves_vertically(const MmxState *s) {
    return (mmx_dp_r8(s, OBJ_PARAM) & 0x0Cu) != 0u;
}

void enemy_travelling_spark(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_travelling_spark_state_init(s); break;
    case 0x02u: enemy_travelling_spark_state_wait(s); break;
    case 0x04u: enemy_travelling_spark_state_move(s); break;
    default: break;
    }
    uint8_t health = mmx_wram_r8(s, WRAM_PLAYER_HEALTH);
    mmx_dp_w8(s, 0x34u, health);
    enemy_contact_damage(s);
    if (mmx_wram_r8(s, WRAM_PLAYER_HEALTH) == health) {
        object_update_visibility_wide(s);
        bool vertical = enemy_travelling_spark_moves_vertically(s);
        uint16_t pos = mmx_dp_r16(s, vertical ? OBJ_Y_POS : OBJ_X_POS);
        if (enemy_abs_diff(pos, mmx_dp_r16(s, vertical ? 0x37u : 0x35u)) < 0x0140u) {
            return;
        }
    }
    object_delete_keep_record(s);
}

void enemy_travelling_spark_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, 0x30u, 0x01u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD22Fu);
    switch (mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu) {
    case 0x01u: mmx_dp_w16(s, OBJ_X_SPEED, 0x0300u); break;
    case 0x02u: mmx_dp_w16(s, OBJ_X_SPEED, 0xFD00u); break;
    case 0x04u: mmx_dp_w16(s, OBJ_Y_SPEED, 0xFD00u); break;
    default: mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u); break;
    }
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, 0x33u, 0x40u);
}

void enemy_travelling_spark_state_wait(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    object_anim_advance(s);
}

void enemy_travelling_spark_state_move(MmxState *s) {
    if (enemy_travelling_spark_moves_vertically(s)) {
        object_apply_speed_y(s);
    } else {
        object_apply_speed_x(s);
    }
    object_anim_advance(s);
}
