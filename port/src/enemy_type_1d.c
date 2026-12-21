#include "mmx_routines.h"

void enemy_type_1d(MmxState *s) {
    uint8_t attr = mmx_dp_r8(s, OBJ_ATTR);
    attr |= mmx_dp_r8(s, 0x3Cu);
    mmx_dp_w8(s, OBJ_ATTR, attr);

    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_1d_state_init(s); break;
    case 0x02u: enemy_1d_state_approach(s); break;
    case 0x04u: enemy_1d_state_idle_dispatch(s); break;
    case 0x06u: enemy_1d_state_patrol(s); break;
    case 0x08u: enemy_1d_state_turn_walk(s); break;
    case 0x0Au: enemy_1d_state_die(s); break;
    default: break;
    }

    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }

    bool hit = false;
    if (mmx_dp_r8(s, 0x3Du) != 0u && mmx_wram_r8(s, WRAM_SHOT_FIRED_TYPE) != 0u) {
        object_take_hit_from_fired_shot(s);
        hit = true;
    } else {
        enemy_test_player_shots(s);
        if ((s->a & 0xFFu) != 0u) {
            hit = true;
        }
    }

    if (hit) {
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x0Au);
            mmx_dp_w8(s, 0x03u, 0x00u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x07u);
            object_anim_start(s);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x23u);
            apu_queue_sound_at_object_long(s);
            if (mmx_dp_r8(s, 0x3Eu) != 0u) {
                player_unfreeze(s);
                mmx_dp_w8(s, 0x3Eu, 0x00u);
            }
            if (mmx_dp_r8(s, 0x3Bu) != 0u) {
                mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x00u);
            }
            if (mmx_dp_r8(s, 0x3Du) != 0u) {
                mmx_wram_w8(s, 0x0BB6u, 0x01u);
                mmx_dp_w8(s, 0x3Du, 0x00u);
                mmx_wram_w8(s, 0x0BE5u, 0x00u);
            }
        }
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
    }

    object_update_visibility(s);
}

void enemy_1d_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, 0x3Du, 0x00u);
    mmx_dp_w8(s, 0x3Eu, 0x00u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w8(s, 0x3Cu, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, 0x27u, 0x0Au);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCB2Eu);
    uint16_t x = mmx_dp_r16(s, OBJ_X_POS);
    mmx_dp_w16(s, 0x31u, x);
    s->a = x;
}

void enemy_1d_state_approach(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint8_t bit = (px >= ox) ? 0x40u : 0x00u;
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | bit));
        uint16_t spd = (bit != 0u) ? 0x0080u : 0xFF80u;
        mmx_dp_w16(s, OBJ_X_SPEED, spd);
        s->a = (uint16_t)((spd & 0xFF00u) | 0x1Eu);
        mmx_dp_w8(s, 0x33u, 0x1Eu);
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        enemy_1d_spawn_obj_1928_17(s);
    }
    enemy_contact_damage(s);
}

void enemy_1d_state_idle_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_1d_idle_init(s); break;
    case 0x02u: enemy_1d_idle_wait(s); break;
    case 0x04u: enemy_1d_state_grab_player(s); break;
    default: break;
    }
}

void enemy_1d_idle_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x33u, 0xB4u);
    enemy_1d_idle_wait(s);
}

void enemy_1d_idle_wait(MmxState *s) {
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x34u, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }

    if ((mmx_wram_r8(s, WRAM_PLAYER_INVULNERABLE) | mmx_wram_r8(s, 0x1F0Cu)) != 0u ||
        mmx_wram_r8(s, WRAM_PLAYER_HEALTH) == 0u ||
        mmx_wram_r8(s, 0x0BB6u) == 0u) {
        enemy_contact_damage(s);
        return;
    }

    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t diff = (uint16_t)(px - ox);
    if (px >= ox) {
        if (diff >= 0x0060u) {
            enemy_contact_damage(s);
            return;
        }
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
            enemy_contact_damage(s);
            return;
        }
        object_angle_to_player(s);
        uint8_t ang = (uint8_t)(s->a & 0xFFu);
        if (ang < 0x06u || ang >= 0x0Bu) {
            enemy_contact_damage(s);
            return;
        }
        mmx_dp_w8(s, 0x35u, ang);
        enemy_1d_move_player(s);
    } else {
        if (diff < 0xFFA0u) {
            enemy_contact_damage(s);
            return;
        }
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
            enemy_contact_damage(s);
            return;
        }
        object_angle_to_player(s);
        uint8_t ang = (uint8_t)(s->a & 0xFFu);
        if (ang < 0x16u || ang >= 0x1Bu) {
            enemy_contact_damage(s);
            return;
        }
        mmx_dp_w8(s, 0x35u, ang);
        enemy_1d_move_player(s);
    }

    uint16_t saved_hb = mmx_dp_r16(s, OBJ_HITBOX);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCB38u);
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    mmx_dp_w16(s, OBJ_HITBOX, saved_hb);
    s->a = saved_hb;
    if (!s->c) {
        enemy_contact_damage(s);
        return;
    }

    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x01u);
    mmx_dp_w8(s, 0x3Bu, 0x01u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_wram_w8(s, WRAM_SCRATCH, 0x10u);
    mmx_wram_w8(s, WRAM_SCRATCH + 1u, 0x00u);
    enemy_1d_spawn_obj_1928_17_at(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x3Eu, (uint8_t)(mmx_dp_r8(s, 0x3Eu) + 1u));
    player_freeze(s);
}

void enemy_1d_state_grab_player(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS,
        (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x03u));
    object_angle_to_player(s);
    mmx_dp_w8(s, 0x35u, (uint8_t)(s->a & 0xFFu));
    enemy_1d_move_player(s);
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        player_unfreeze(s);
        mmx_dp_w8(s, 0x3Eu, 0x00u);
        mmx_wram_w8(s, 0x0BB6u, 0x00u);
        mmx_dp_w8(s, 0x3Du, (uint8_t)(mmx_dp_r8(s, 0x3Du) + 1u));
        mmx_wram_w8(s, 0x0BE5u, 0x01u);
        mmx_dp_w8(s, 0x33u, 0xB4u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xCB3Cu);
        s->a = 0xCB3Cu;
    }
}

void enemy_1d_state_patrol(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        uint8_t cnt = (uint8_t)(mmx_dp_r8(s, 0x34u) + 1u);
        mmx_dp_w8(s, 0x34u, cnt);
        if (cnt >= 0x08u) {
            prng_next(s);
            if ((s->a & 0x01u) != 0u) {
                enemy_1d_spawn_obj_1928_17(s);
                return;
            }
        }
        mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_dp_r8(s, 0x34u) + 1u));
        mmx_dp_w8(s, 0x33u, 0x1Eu);
        object_angle_to_player(s);
        uint8_t idx = (uint8_t)((s->a & 0xFFu) << 2);
        if ((idx & 0x40u) != 0u) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x40u));
        } else {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u));
        }
        uint16_t vx = (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)) >> 2);
        if ((vx & 0x2000u) != 0u) {
            vx |= 0xC000u;
        }
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        uint16_t vy = (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx)) >> 2);
        if ((vy & 0x2000u) != 0u) {
            vy |= 0xC000u;
        }
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        s->a = vy;
        mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) + 1u));
    }

    enemy_1d_turn_at_range(s);
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        object_apply_speed(s);
    } else {
        mmx_dp_w8(s, OBJ_PROBE_Y, 0xE8u);
        mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) == 0x0Du) {
            object_apply_speed(s);
        } else {
            object_apply_speed_x(s);
        }
    }

    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    } else {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
        mmx_dp_w8(s, 0x33u, t);
        if (t == 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        }
    }
    object_anim_advance(s);
    enemy_contact_damage(s);
}

void enemy_1d_state_turn_walk(MmxState *s) {
    object_anim_advance(s);
    enemy_1d_turn_at_range(s);
    mmx_wram_w8(s, 0x0C19u, 0x00u);
    uint16_t spd = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0080u : 0xFF80u;
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
    object_apply_speed_x(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u ||
        (mmx_dp_r8(s, OBJ_X_POS + 1u) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
    }
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, ox);
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, oy);
    s->a = oy;
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_HIT_DAMAGE, 0x02u);
        player_apply_hit_damage(s);
        mmx_dp_w8(s, 0x33u, 0xB4u);
    }

    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_1d_grab_struggle_a(s); break;
    case 0x02u: enemy_1d_grab_struggle_b(s); break;
    case 0x04u: enemy_1d_grab_wait_anim(s); break;
    default: break;
    }
}

void enemy_1d_grab_struggle_a(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS,
        (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x07u));
    if ((mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 5u) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_anim_start(s);
        enemy_1d_take_damage(s);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 1u) & 0x03u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
    }
}

void enemy_1d_grab_struggle_b(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS,
        (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x07u));
    if ((mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 5u) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_anim_start(s);
        enemy_1d_take_damage(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u &&
        (mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 1u) & 0x03u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_anim_start(s);
    }
}

void enemy_1d_grab_wait_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        return;
    }
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS,
        (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x08u));
}

void enemy_1d_state_die(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        object_delete(s);
        mmx_wram_w8(s, WRAM_SCRATCH, 0x00u);
        mmx_wram_w8(s, WRAM_SCRATCH + 1u, 0x00u);
        enemy_1d_spawn_obj_1928_17_at(s);
    }
}

void enemy_1d_move_player(MmxState *s) {
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, 0x35u) << 2);
    mmx_dp_w16(s, 0x37u, mmx_wram_r16(s, WRAM_PLAYER_X_SPEED));
    mmx_dp_w16(s, 0x39u, mmx_wram_r16(s, WRAM_PLAYER_Y_SPEED));
    uint16_t vx = (uint16_t)(0u - mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)));
    mmx_wram_w16(s, WRAM_PLAYER_X_SPEED, vx);
    uint16_t vy = (uint16_t)(0u - mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx)));
    mmx_wram_w16(s, WRAM_PLAYER_Y_SPEED, vy);
    uint16_t saved_dp = s->dp;
    s->dp = 0x0BA8u;
    object_apply_speed(s);
    s->dp = saved_dp;
    mmx_wram_w16(s, WRAM_PLAYER_X_SPEED, mmx_dp_r16(s, 0x37u));
    uint16_t sy = mmx_dp_r16(s, 0x39u);
    if ((sy & 0x8000u) != 0u) {
        sy = 0x0000u;
    }
    mmx_wram_w16(s, WRAM_PLAYER_Y_SPEED, sy);
    s->a = sy;
}

void enemy_1d_take_damage(MmxState *s) {
    uint8_t hp = (uint8_t)((mmx_dp_r8(s, 0x27u) & 0x7Fu) - 2u);
    mmx_dp_w8(s, 0x27u, hp);
    if (hp == 0u || (hp & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x27u, 0x80u);
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
        object_anim_start(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x23u);
        apu_queue_sound_at_object_long(s);
        if (mmx_dp_r8(s, 0x3Eu) != 0u) {
            player_unfreeze(s);
            mmx_dp_w8(s, 0x3Eu, 0x00u);
        }
        if (mmx_dp_r8(s, 0x3Bu) != 0u) {
            mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x00u);
            mmx_dp_w8(s, 0x3Bu, 0x00u);
        }
        if (mmx_dp_r8(s, 0x3Du) != 0u) {
            mmx_wram_w8(s, 0x0BB6u, 0x01u);
            mmx_wram_w8(s, 0x0BE5u, 0x00u);
            mmx_dp_w8(s, 0x3Du, 0x00u);
        }
    }
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
}

void enemy_1d_spawn_obj_1928_17(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 1u));
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x17u);
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
        s->a = s->dp;
    }
}

void enemy_1d_spawn_obj_1928_17_at(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x17u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x01u);
        uint8_t flip = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u);
        mmx_wram_w8(s, slot + 0x11u, flip);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint16_t off = mmx_wram_r16(s, WRAM_SCRATCH);
        uint16_t nx = (flip == 0u) ? (uint16_t)(ox - off) : (uint16_t)(ox + off);
        mmx_wram_w16(s, slot + 0x05u, nx);
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
        s->a = s->dp;
    }
}

void enemy_1d_turn_at_range(MmxState *s) {
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t home = mmx_dp_r16(s, 0x31u);
    uint16_t diff = (uint16_t)(ox - home);
    bool flip = false;
    if (ox >= home) {
        if (diff >= 0x0080u) {
            if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
                flip = true;
            }
        }
    } else {
        uint16_t neg = (uint16_t)(0u - diff);
        if (neg >= 0x0080u) {
            if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
                flip = true;
            }
        }
    }
    if (flip) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
        uint16_t vx = (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED));
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        s->a = vx;
    }
}
