#include "mmx_enemy.h"

static void enemy_axe_max_tick_respawn(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u || dp_dec8(s, OBJ_PARAM) != 0u) {
        return;
    }
    uint16_t home_y = mmx_dp_r16(s, 0x35u);
    mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, 0x33u));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0203u);
    if (mmx_dp_r16(s, 0x37u) != 0u) {
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(home_y - 0x0010u));
        enemy_axe_max_spawn_shot(s);
        mmx_dp_w16(s, 0x39u, s->a);
    } else {
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, home_y);
        enemy_axe_max_spawn_shot(s);
        mmx_dp_w16(s, 0x37u, s->a);
        mmx_dp_w8(s, OBJ_PARAM, 0x10u);
    }
}

void enemy_axe_max(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x3Cu));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u:
        enemy_axe_max_state_init(s);
        if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
            return;
        }
        break;
    case 0x02u: enemy_axe_max_state_active_dispatch(s); break;
    case 0x04u: enemy_axe_max_state_active(s); break;
    case 0x06u: enemy_axe_max_state_idle(s); break;
    default: break;
    }
    if (!enemy_out_of_hp(s)) {
        enemy_contact_damage(s);
    }
    if (enemy_shots_hit(s)) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        if (enemy_out_of_hp(s)) {
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            object_spawn_effect_here(s);
            mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
            mmx_dp_w16(s, OBJ_Y_POS, mmx_dp_r16(s, 0x35u));
        }
    }
    enemy_axe_max_delete_if_home_out_of_range(s);
    if (!enemy_out_of_hp(s)) {
        object_update_visibility(s);
    }
}

void enemy_axe_max_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x3Cu, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_HP, 0x08u);
    mmx_dp_w8(s, 0x3Du, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC82Fu);
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_dp_w16(s, 0x33u, x);
    mmx_dp_w16(s, 0x35u, y);
    mmx_wram_w16(s, WRAM_SCRATCH, x);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, y);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0402u);
    enemy_axe_max_spawn_shot(s);
    if (s->a == 0u) {
        object_delete(s);
        return;
    }
    mmx_wram_w16(s, WRAM_SCRATCH, x);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(y - 0x0010u));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0403u);
    enemy_axe_max_spawn_shot(s);
    mmx_dp_w16(s, 0x37u, s->a);
    mmx_wram_w16(s, WRAM_SCRATCH, x);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(y - 0x0020u));
    enemy_axe_max_spawn_shot(s);
    mmx_dp_w16(s, 0x39u, s->a);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(x + 0x0020u));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(y - 0x000Eu));
    mmx_dp_w8(s, OBJ_PARAM, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x3Bu, 0x1Eu);
    enemy_anim_start(s, 0x05u);
}

void enemy_axe_max_state_active_dispatch(MmxState *s) {
    enemy_axe_max_update_shot_links(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u:
    case 0x02u: enemy_axe_max_sub_wait_ready(s); break;
    case 0x04u: enemy_axe_max_sub_wait_anim_5(s); break;
    default: break;
    }
    enemy_axe_max_tick_respawn(s);
}

void enemy_axe_max_sub_wait_ready(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, 0x3Du) != 0u) {
        mmx_dp_w8(s, 0x3Bu, 0x78u);
        enemy_anim_start(s, 0x00u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x3Du, 0x00u);
        return;
    }
    if (dp_dec8(s, 0x3Bu) != 0u) {
        return;
    }
    uint16_t shot = mmx_dp_r16(s, 0x39u);
    if (shot != 0u && mmx_wram_r8(s, shot + 1u) == 0x04u) {
        enemy_set_state(s, 0x04u);
        return;
    }
    mmx_dp_w8(s, 0x3Bu, 0x01u);
}

void enemy_axe_max_sub_wait_anim_5(MmxState *s) {
    object_anim_advance(s);
    if (dp_dec8(s, 0x3Bu) == 0u) {
        enemy_anim_start(s, 0x05u);
        mmx_dp_w8(s, 0x3Bu, 0x20u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
}

void enemy_axe_max_state_active(MmxState *s) {
    enemy_axe_max_update_shot_links(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u:
    case 0x06u: enemy_axe_max_sub_windup(s); break;
    case 0x02u:
    case 0x08u: enemy_axe_max_sub_release_shot(s); break;
    case 0x04u:
    case 0x0Au: enemy_axe_max_sub_wait_timer_2(s); break;
    case 0x0Cu: enemy_axe_max_sub_reset_cycle(s); break;
    default: break;
    }
}

void enemy_axe_max_sub_windup(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) + 2u));
    enemy_anim_start(s, 0x01u);
    mmx_dp_w8(s, 0x3Bu, 0x24u);
    enemy_axe_max_sub_release_shot(s);
}

void enemy_axe_max_sub_release_shot(MmxState *s) {
    object_anim_advance(s);
    if (dp_dec8(s, 0x3Bu) != 0u) {
        return;
    }
    uint16_t shot = mmx_dp_r16(s, 0x37u);
    if (shot == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
        return;
    }
    mmx_wram_w8(s, shot + 1u, 0x06u);
    mmx_wram_w8(s, shot + 2u, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) + 2u));
    mmx_dp_w16(s, 0x37u, 0x0000u);
}

void enemy_axe_max_sub_wait_timer_2(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s) && mmx_dp_r8(s, OBJ_ANIM_TIMER) == 0x02u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) + 2u));
    }
}

void enemy_axe_max_sub_reset_cycle(MmxState *s) {
    object_anim_advance(s);
    if (enemy_anim_ended(s) && mmx_dp_r8(s, OBJ_ANIM_TIMER) == 0x01u) {
        enemy_anim_start(s, 0x05u);
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x3Bu, 0x20u);
        mmx_dp_w8(s, OBJ_PARAM, 0x28u);
    }
}

void enemy_axe_max_state_idle(MmxState *s) {
    enemy_axe_max_update_shot_links(s);
    enemy_axe_max_tick_respawn(s);
}

void enemy_axe_max_spawn_shot(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        s->a = 0u;
        return;
    }
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x08u);
    mmx_wram_w16(s, slot + 0x05u, mmx_wram_r16(s, WRAM_SCRATCH));
    mmx_wram_w16(s, slot + 0x08u, mmx_wram_r16(s, WRAM_SCRATCH + 2u));
    mmx_wram_w16(s, slot + 0x0Cu, mmx_wram_r16(s, WRAM_SCRATCH + 4u));
    mmx_wram_w16(s, slot + 0x3Au, (uint16_t)(mmx_dp_r16(s, 0x35u) - 0x0010u));
    mmx_wram_w16(s, slot + 0x37u, s->dp);
    s->a = slot;
}

void enemy_axe_max_update_shot_links(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, OBJ_PARAM, 0x10u);
    }
    uint16_t lower = mmx_dp_r16(s, 0x37u);
    uint16_t upper = mmx_dp_r16(s, 0x39u);
    bool lower_live = lower != 0u && mmx_wram_r8(s, lower) != 0u;
    bool upper_live = upper != 0u && mmx_wram_r8(s, upper) != 0u;
    if (lower_live && upper_live) {
        mmx_dp_w8(s, OBJ_PARAM, 0x00u);
        return;
    }
    if (!lower_live) {
        if (upper_live) {
            mmx_dp_w16(s, 0x37u, upper);
            mmx_wram_w8(s, upper + 1u, 0x08u);
            mmx_wram_w8(s, upper + 2u, 0x00u);
        } else {
            mmx_dp_w16(s, 0x37u, 0x0000u);
        }
    }
    mmx_dp_w16(s, 0x39u, 0x0000u);
}

void enemy_axe_max_delete_if_home_out_of_range(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_dp_r16(s, 0x35u));
    object_test_out_of_range(s);
    mmx_dp_w16(s, OBJ_Y_POS, y);
    mmx_dp_w16(s, OBJ_X_POS, x);
    if (s->c) {
        object_delete(s);
    }
}
