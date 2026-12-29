#include "mmx_enemy.h"

void enemy_explosion(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        enemy_init_common(s);
        uint8_t priority = (uint8_t)(mmx_wram_r8(s, 0x0BB9u) & 0x30u);
        mmx_wram_w8(s, WRAM_SCRATCH, priority);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x01u) | priority | 0x04u));
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        mmx_dp_w8(s, 0x26u, 0x03u);
        mmx_dp_w8(s, OBJ_HP, 0x03u);
        enemy_anim_start(s, 0x00u);
        if (!enemy_left_area(s)) {
            enemy_sound(s, 0x23u);
        }
        mmx_dp_w16(s, OBJ_HITBOX, 0xD2F5u);
        return;
    }
    if (enemy_anim_ended(s)) {
        object_delete_keep_record(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u) != 0u) {
        enemy_contact_damage(s);
    }
    object_anim_advance(s);
    object_update_visibility(s);
}
