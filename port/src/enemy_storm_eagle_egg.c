#include "mmx_enemy.h"

void enemy_storm_eagle_egg(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x30u);
        enemy_init_common(s);
        dp_set_bits(s, OBJ_ATTR, attr);
        mmx_dp_w16(s, OBJ_X_SPEED, ((attr & 0x40u) != 0u) ? 0x0200u : 0xFE00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xD457u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        enemy_anim_start(s, 0x07u);
        object_update_visibility(s);
        return;
    }
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        mmx_dp_w8(s, 0x33u, 0x03u);
        do {
            enemy_table_find_free(s);
            if (!s->z) {
                break;
            }
            uint16_t slot = enemy_spawn(s, 0x56u);
            mmx_wram_w8(s, slot + 0x0Bu, mmx_dp_r8(s, 0x33u));
            enemy_place(s, slot, 0x0000u, 0x0000u);
        } while ((dp_dec8(s, 0x33u) & 0x80u) == 0u);
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
    }
}
