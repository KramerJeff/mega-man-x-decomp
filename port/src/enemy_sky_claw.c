#include "mmx_enemy.h"

static void enemy_sky_claw_delete_by_param(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        object_delete_keep_record(s);
    } else {
        object_delete(s);
    }
}

static void enemy_sky_claw_negate_x_speed(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED)));
}

static void enemy_sky_claw_check_grab_player(MmxState *s) {
    if ((uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0010u) >= mmx_wram_r16(s, WRAM_PLAYER_Y_POS)) {
        return;
    }
    mmx_dp_w8(s, 0x26u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD2EDu);
    enemy_contact_damage(s);
    if ((s->a & 0xFFu) != 0u && (mmx_wram_r8(s, 0x0C26u) & 0x01u) == 0u) {
        mmx_wram_w8(s, 0x0C26u, (uint8_t)(mmx_wram_r8(s, 0x0C26u) | 0x01u));
        dp_set_bits(s, 0x37u, 0x01u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD2E8u);
}

static void enemy_sky_claw_carry_player(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0010u));
    uint16_t dx = ((mmx_wram_r8(s, 0x0BB9u) & 0x40u) != 0u) ? 0xFFFAu : 0x0006u;
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w8(s, 0x0BC1u, (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u));
}

void enemy_sky_claw(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_sky_claw_state_init(s); break;
    case 0x02u: enemy_sky_claw_state_active(s); break;
    case 0x04u: enemy_sky_claw_state_die(s); break;
    default: break;
    }
}

void enemy_sky_claw_state_init(MmxState *s) {
    enemy_table_collect_same_type(s);
    if ((s->y & 0xFFu) >= 0x04u) {
        enemy_sky_claw_delete_by_param(s);
        return;
    }
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x37u, mmx_dp_r8(s, OBJ_X_POS));
    mmx_dp_w8(s, 0x38u, mmx_dp_r8(s, OBJ_X_POS + 1u));
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
}

void enemy_sky_claw_state_active(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        enemy_sky_claw_delete_by_param(s);
        return;
    }
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 120u));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_sky_claw_sub_patrol_dispatch(s); break;
    case 0x02u: enemy_sky_claw_sub_swoop_dispatch(s); break;
    case 0x04u: enemy_sky_claw_sub_grab_dispatch(s); break;
    case 0x06u: enemy_sky_claw_sub_rise_away(s); break;
    default: break;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD2F1u);
    enemy_test_player_shots(s);
    if ((s->a & 0xFFu) != 0u) {
        if ((s->a & 0x80u) != 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        }
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xD2E8u);
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_sky_claw_sub_patrol_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_sky_claw_patrol_init(s); break;
    case 0x02u: enemy_sky_claw_patrol_chase(s); break;
    case 0x04u: enemy_sky_claw_patrol_wait_drop(s); break;
    default: break;
    }
}

void enemy_sky_claw_patrol_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t spd = (px >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x0180u : 0xFE80u;
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
    s->a = (uint16_t)(px & 0xFF00u);
    object_anim_start(s);
}

void enemy_sky_claw_patrol_chase(MmxState *s) {
    uint16_t d = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS) + 0x0004u);
    if (d < 0x0008u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    enemy_sky_claw_move_and_animate(s);
    enemy_sky_claw_bounce_x_range(s);
}

void enemy_sky_claw_patrol_wait_drop(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x02u);
        enemy_sky_claw_negate_x_speed(s);
        return;
    }
    enemy_sky_claw_move_and_animate(s);
}

void enemy_sky_claw_sub_swoop_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_sky_claw_swoop_init(s); break;
    case 0x02u: enemy_sky_claw_swoop_descend(s); break;
    case 0x04u: enemy_sky_claw_swoop_hold(s); break;
    case 0x06u: enemy_sky_claw_swoop_ascend(s); break;
    default: break;
    }
}

void enemy_sky_claw_swoop_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
    mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0xFEu);
    mmx_dp_w8(s, 0x33u, 0x15u);
    enemy_anim_start(s, 0x01u);
}

void enemy_sky_claw_swoop_descend(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        enemy_anim_start(s, 0x02u);
        mmx_dp_w8(s, 0x33u, 0x1Eu);
        return;
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
    enemy_sky_claw_check_grab_player(s);
}

void enemy_sky_claw_swoop_hold(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x33u, 0x15u);
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0x02u);
        return;
    }
    object_anim_advance(s);
    enemy_sky_claw_check_grab_player(s);
}

void enemy_sky_claw_swoop_ascend(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void enemy_sky_claw_sub_grab_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_sky_claw_grab_init(s); break;
    case 0x02u: enemy_sky_claw_grab_lift(s); break;
    case 0x04u: enemy_sky_claw_grab_carry(s); break;
    case 0x06u: enemy_sky_claw_grab_release_die(s); break;
    case 0x08u: enemy_sky_claw_grab_release_reset(s); break;
    default: break;
    }
}

void enemy_sky_claw_grab_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x33u, ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) ? 0x08u : 0x01u);
    mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
    mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x00u);
    enemy_anim_start(s, 0x02u);
    enemy_sky_claw_carry_player(s);
}

void enemy_sky_claw_grab_lift(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        uint16_t spd = ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u) ? 0xFE80u : 0x0180u;
        mmx_dp_w16(s, OBJ_X_SPEED, spd);
        mmx_dp_w8(s, 0x33u, 0x3Cu);
        mmx_dp_w8(s, 0x36u, 0x0Fu);
        mmx_dp_w8(s, 0x34u, 0x08u);
        mmx_dp_w8(s, 0x35u, 0x08u);
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
    enemy_sky_claw_carry_player(s);
}

void enemy_sky_claw_grab_carry(MmxState *s) {
    uint8_t t34 = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t34);
    if (t34 == 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
        uint8_t p = mmx_dp_r8(s, 0x35u);
        mmx_dp_w8(s, 0x34u, p);
        p--;
        if (p == 0x01u) {
            p++;
        }
        mmx_dp_w8(s, 0x35u, p);
    }
    uint8_t t33 = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t33);
    if (t33 == 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x33u, 0x04u);
        object_spawn_enemy_explosion(s);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 4u) | mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 5u)) != 0u) {
        uint8_t cnt = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
        mmx_dp_w8(s, 0x36u, cnt);
        if (cnt == 0u) {
            mmx_dp_w8(s, 0x03u, 0x08u);
            mmx_dp_w8(s, 0x33u, 0x1Eu);
            mmx_dp_w8(s, 0x26u, 0x02u);
            enemy_anim_start(s, 0x01u);
        }
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x03u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x33u, 0x04u);
        object_spawn_enemy_explosion(s);
        return;
    }
    enemy_sky_claw_move_and_animate(s);
    enemy_sky_claw_bounce_x_range(s);
    enemy_sky_claw_carry_player(s);
}

void enemy_sky_claw_grab_release_die(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_wram_w8(s, 0x0C26u, (uint8_t)(mmx_wram_r8(s, 0x0C26u) & (uint8_t)~0x01u));
        mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) & (uint8_t)~0x01u));
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    enemy_sky_claw_carry_player(s);
}

void enemy_sky_claw_grab_release_reset(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_wram_w8(s, 0x0C26u, (uint8_t)(mmx_wram_r8(s, 0x0C26u) & (uint8_t)~0x01u));
        mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) & (uint8_t)~0x01u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_sky_claw_sub_rise_away(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x80u);
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0x01u);
        mmx_dp_w8(s, 0x33u, 0x20u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void enemy_sky_claw_state_die(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        object_spawn_effect_here(s);
    }
    enemy_sky_claw_spawn_debris(s);
    if ((mmx_dp_r8(s, 0x37u) & 0x01u) != 0u) {
        mmx_wram_w8(s, 0x0C26u, (uint8_t)(mmx_wram_r8(s, 0x0C26u) & (uint8_t)~0x01u));
    }
    enemy_sky_claw_delete_by_param(s);
}

void enemy_sky_claw_move_and_animate(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void enemy_sky_claw_spawn_debris(MmxState *s) {
    for (int y = 1; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        mmx_wram_w8(s, slot + 0x0Bu, 0xBBu);
        uint8_t attr = (y == 0) ? 0x30u : 0x70u;
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(attr | mmx_dp_r8(s, OBJ_ATTR)));
        enemy_sky_claw_place_child(s);
    }
    for (int y = 5; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        mmx_wram_w8(s, slot + 0x11u, 0x30u);
        prng_next(s);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)(((s->a & 0x01u) + 0x39u) | 0x80u));
        s->x = slot;
        enemy_sky_claw_place_child(s);
    }
}

void enemy_sky_claw_place_child(MmxState *s) {
    uint16_t slot = s->x;
    mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_wram_w16(s, slot + 0x0Cu, 0x0000u);
}

void enemy_sky_claw_bounce_x_range(MmxState *s) {
    uint16_t diff = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_dp_r16(s, 0x37u));
    if ((diff & 0x8000u) != 0u) {
        diff = (uint16_t)(0u - diff);
    }
    if (diff >= 0x0040u) {
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED)));
        object_apply_speed_x(s);
    }
}
