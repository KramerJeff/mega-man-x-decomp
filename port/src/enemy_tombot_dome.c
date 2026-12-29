#include "mmx_enemy.h"

static void enemy_tombot_dome_start_cooldown(MmxState *s) {
    mmx_dp_w16(s, 0x33u, 0x0120u);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
}

void enemy_tombot_dome(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_tombot_dome_state_init(s); break;
    case 0x02u: enemy_tombot_dome_state_wait(s); break;
    case 0x04u: enemy_tombot_dome_state_active(s); break;
    case 0x06u: enemy_tombot_dome_state_cooldown(s); break;
    case 0x08u: enemy_tombot_dome_state_die(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, 0x3Au) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_HP) != 0u) {
        if (!enemy_shots_hit(s)) {
            dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x37u));
        } else if (enemy_out_of_hp(s)) {
            mmx_dp_w8(s, OBJ_STATE, 0x08u);
            return;
        } else {
            dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        }
    }
    object_update_visibility(s);
}

void enemy_tombot_dome_state_init(MmxState *s) {
    enemy_init_common(s);
    enemy_remember_palette(s, 0x37u);
    mmx_dp_w8(s, 0x3Au, 0x00u);
    mmx_dp_w8(s, OBJ_HP, 0x10u);
    mmx_dp_w8(s, 0x28u, 0x11u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x08u);
    mmx_dp_w8(s, 0x3Bu, 0xCBu);
    mmx_dp_w16(s, 0x33u, 0x003Cu);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD465u);
    enemy_anim_start(s, 0x06u);
}

void enemy_tombot_dome_state_wait(MmxState *s) {
    if (enemy_timer16_done(s, 0x33u)) {
        mmx_dp_w16(s, 0x33u, 0x0120u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x35u, 0x60u);
    }
}

void enemy_tombot_dome_state_active(MmxState *s) {
    if (enemy_timer16_done(s, 0x33u)) {
        enemy_tombot_dome_start_cooldown(s);
        return;
    }
    uint8_t count = enemy_count_type(s, 0x3Au);
    mmx_wram_w8(s, WRAM_SCRATCH, 0x0Cu);
    if (((count - 0x0Cu) & 0x80u) == 0u) {
        enemy_tombot_dome_start_cooldown(s);
        return;
    }
    if (dp_dec8(s, 0x35u) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x35u, 0x60u);
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = enemy_spawn(s, 0x3Au);
        enemy_place(s, slot, 0x0000u, 0x0026u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x12u);
    }
}

void enemy_tombot_dome_state_cooldown(MmxState *s) {
    if (enemy_timer16_done(s, 0x33u)) {
        mmx_dp_w16(s, 0x33u, 0x0180u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x28u, 0x11u);
        mmx_dp_w8(s, 0x35u, 0x60u);
    }
}

void enemy_tombot_dome_state_die(MmxState *s) {
    enemy_start_shake_x(s, 0x10u, 0x03u, 0x01u);
    enemy_tombot_dome_spawn_large_debris(s);
    enemy_tombot_dome_spawn_small_debris(s);
    mmx_dp_w8(s, OBJ_PARAM, 0x00u);
    enemy_patch_tiles_at(s, 0x00u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0030u), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0020u));
    mmx_dp_w8(s, 0x3Au, 0x01u);
    object_spawn_effect_here(s);
    dp_add16(s, OBJ_X_POS, 0xFFE0u);
    object_spawn_effect_here(s);
}

void enemy_tombot_dome_spawn_large_debris(MmxState *s) {
    for (uint32_t i = 0; i < 2u; i++) {
        uint16_t dx = (i == 0u) ? 0xFFDCu : 0x0024u;
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = enemy_spawn(s, 0x2Bu);
        mmx_wram_w16(s, WRAM_SCRATCH, dx);
        mmx_wram_w8(s, slot + 0x0Bu, (i == 0u) ? 0xD3u : 0xD4u);
        enemy_place(s, slot, dx, 0xFFEEu);
        mmx_wram_w16(s, slot + 0x0Cu, 0x0000u);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
    }
}

void enemy_tombot_dome_spawn_small_debris(MmxState *s) {
    for (uint32_t i = 0; i < 0x19u; i++) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = enemy_spawn(s, 0x2Bu);
        enemy_place(s, slot, 0x0000u, 0x0000u);
        mmx_wram_w16(s, slot + 0x0Cu, 0x0000u);
        mmx_wram_w8(s, slot + 0x0Bu, enemy_data_r8(s, (uint16_t)(0xD46Au + enemy_random(s, 0x000Fu))));
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
    }
}
