#include "mmx_routines.h"

void enemy_type_2d(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_2d_state_init(s); break;
    case 0x02u: enemy_2d_state_wait_player(s); break;
    case 0x04u: enemy_2d_state_active(s); break;
    case 0x06u: enemy_2d_state_rise_dispatch(s); break;
    default: break;
    }

    if (mmx_dp_r8(s, 0x27u) != 0u) {
        enemy_test_player_shots(s);
        if ((s->a & 0xFFu) != 0u) {
            if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
                object_spawn_effect_here(s);
                object_delete(s);
                s->a = (uint16_t)((s->a & 0xFF00u) | ((mmx_dp_r8(s, OBJ_PARAM) != 0u) ? 0x01u : 0x06u));
                enemy_drop_item(s);
                return;
            }
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xF1u));
        } else {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x36u)));
        }
        if (mmx_dp_r8(s, 0x35u) != 0u) {
            uint8_t hp = (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu);
            mmx_dp_w8(s, 0x35u, hp);
            bool retreat = false;
            if (hp == 0u) {
                retreat = true;
            } else {
                enemy_contact_damage(s);
                uint8_t new_hp = (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu);
                if ((uint8_t)(new_hp - hp) >= 0x80u) {
                    retreat = true;
                }
            }
            if (retreat) {
                if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x02u) != 0u) {
                    s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
                    object_anim_start(s);
                }
                mmx_dp_w8(s, OBJ_STATE, 0x06u);
                mmx_dp_w8(s, 0x37u, 0x01u);
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                mmx_dp_w16(s, OBJ_Y_SPEED, 0x0280u);
            }
        }
    }
    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void enemy_2d_state_init(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) == 0u) {
        enemy_init_common(s);
        mmx_dp_w8(s, 0x28u, 0x00u);
    } else {
        mmx_dp_w8(s, OBJ_ANIM, 0x4Bu);
        mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 74u));
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 74u));
        mmx_dp_w8(s, 0x30u, 0x00u);
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, 0x28u, 0x01u);
    }
    mmx_dp_w8(s, 0x36u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x35u, 0xFFu);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, 0x3Au, 0x08u);
    mmx_dp_w8(s, 0x2Fu, 0x01u);
    mmx_dp_w8(s, 0x37u, 0x01u);
    enemy_2d_set_timer(s);
    mmx_dp_w16(s, 0x33u, 0x0001u);
    mmx_dp_w16(s, 0x3Cu, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w16(s, 0x3Eu, mmx_dp_r16(s, OBJ_Y_POS));
    uint16_t hb = ((mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu) == 0u) ? 0xCEFBu : 0xCF0Fu;
    mmx_dp_w16(s, OBJ_HITBOX, hb);
    s->a = (uint16_t)(hb & 0xFF00u);
    object_anim_start(s);
}

void enemy_2d_state_wait_player(MmxState *s) {
    s->x = 0x02u;
    s->y = 0x00u;
    object_test_player_in_range_long(s);
    if (s->z) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) == 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            object_anim_start(s);
            return;
        }
    }
    object_anim_advance(s);
}

void enemy_2d_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_2d_sub_emerge(s); break;
    case 0x02u: enemy_2d_sub_walk(s); break;
    default: break;
    }
}

void enemy_2d_sub_emerge(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        if (mmx_dp_r8(s, 0x3Bu) == 0u && (mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u) {
            mmx_dp_w8(s, 0x3Bu, 0x01u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            object_anim_start(s);
            object_anim_advance(s);
            return;
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x28u, 0x01u);
        mmx_dp_w16(s, 0x33u, 0x0258u);
        uint16_t hb = ((mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu) == 0u) ? 0xCF05u : 0xCF19u;
        mmx_dp_w16(s, OBJ_HITBOX, hb);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = (uint16_t)((hb & 0xFF00u) | 0x02u);
        object_anim_start(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_2d_sub_walk(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) == 0u) {
        enemy_2d_play_step_sound(s);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0128u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, 0x3Cu));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x00C0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_dp_r16(s, 0x3Eu));
    object_test_near_point_long(s);
    enemy_2d_start_rise(s);
    if (!s->z) {
        return;
    }
    uint16_t rem = (uint16_t)(mmx_dp_r16(s, 0x33u) - 1u);
    mmx_dp_w16(s, 0x33u, rem);
    if (rem == 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0280u);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    } else {
        uint8_t t37 = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
        mmx_dp_w8(s, 0x37u, t37);
        if (t37 == 0u) {
            mmx_dp_w8(s, 0x37u, mmx_dp_r8(s, 0x38u));
            mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
            object_angle_to_player(s);
            uint8_t ang = (uint8_t)(s->a & 0xFFu);
            mmx_dp_w8(s, 0x39u, ang);
            uint8_t idx = (uint8_t)(ang << 2);
            if ((uint8_t)(idx - 0x40u) < 0x80u) {
                mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xBFu));
            } else {
                mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u));
            }
            uint16_t vx = mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx));
            vx = ((vx & 0x8000u) != 0u) ? (uint16_t)((vx >> 1) | 0xF000u) : (uint16_t)(vx >> 1);
            mmx_dp_w16(s, OBJ_X_SPEED, vx);
            uint16_t vy = mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx));
            vy = ((vy & 0x8000u) != 0u) ? (uint16_t)((vy >> 1) | 0xF000u) : (uint16_t)(vy >> 1);
            mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        }
        object_apply_speed(s);
        object_anim_advance(s);
    }
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u) {
        uint8_t t3a = (uint8_t)(mmx_dp_r8(s, 0x3Au) - 1u);
        mmx_dp_w8(s, 0x3Au, t3a);
        if (t3a == 0u) {
            mmx_dp_w8(s, 0x3Au, 0x08u);
            enemy_2d_spawn_obj_1928_10(s);
        }
    }
}

void enemy_2d_state_rise_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_2d_rise_move(s); break;
    case 0x02u: enemy_2d_rise_anim(s); break;
    case 0x04u: enemy_2d_rise_wait(s); break;
    default: break;
    }
}

void enemy_2d_rise_move(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) == 0u) {
        enemy_2d_play_step_sound(s);
    }
    object_apply_speed_y(s);
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u) {
        uint8_t t3a = (uint8_t)(mmx_dp_r8(s, 0x3Au) - 1u);
        mmx_dp_w8(s, 0x3Au, t3a);
        if (t3a == 0u) {
            mmx_dp_w8(s, 0x3Au, 0x08u);
            enemy_2d_spawn_obj_1928_10(s);
        }
    }
    if ((mmx_dp_r8(s, 0x3Bu) & 0x80u) != 0u) {
        object_anim_advance(s);
        return;
    }
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, OBJ_PROBE_Y, 0xF0u);
        mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) != 0u) {
            object_anim_advance(s);
            return;
        }
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x10u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) != 0u) {
            object_anim_advance(s);
            return;
        }
        mmx_dp_w8(s, OBJ_PROBE_X, 0x10u);
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) != 0u) {
            object_anim_advance(s);
            return;
        }
        mmx_dp_w8(s, OBJ_PROBE_X, 0xF0u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) != 0u) {
            object_anim_advance(s);
            return;
        }
        mmx_dp_w8(s, 0x03u, 0x01u);
    }
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) == 0x08u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) == 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
            object_anim_start(s);
            mmx_dp_w8(s, 0x28u, 0x00u);
        } else {
            mmx_dp_w8(s, 0x28u, 0x01u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            object_anim_start(s);
        }
        return;
    }
    object_anim_advance(s);
}

void enemy_2d_rise_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w16(s, 0x33u, 0x003Cu);
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu) == 0u) {
            mmx_dp_w16(s, OBJ_HITBOX, 0xCEFBu);
        } else {
            mmx_dp_w16(s, OBJ_HITBOX, 0xCF0Fu);
            s->a = 0xCF00u;
            object_anim_start(s);
        }
    }
    object_anim_advance(s);
}

void enemy_2d_rise_wait(MmxState *s) {
    uint16_t rem = (uint16_t)(mmx_dp_r16(s, 0x33u) - 1u);
    mmx_dp_w16(s, 0x33u, rem);
    if (rem == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x01u);
        enemy_2d_set_timer(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_2d_set_timer(MmxState *s) {
    uint16_t t = (uint16_t)((((s->dp >> 5) + mmx_wram_r16(s, WRAM_FRAME_COUNTER_EFFECTIVE)) & 0x0003u) + 0x0014u);
    mmx_dp_w8(s, 0x38u, (uint8_t)(t & 0xFFu));
    mmx_dp_w8(s, 0x39u, 0x00u);
}

void enemy_2d_spawn_obj_1928_10(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x10u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x0Cu);
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
    }
}

void enemy_2d_start_rise(MmxState *s) {
    if (s->z) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x3Bu, 0x80u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0280u);
    s->a = 0x0201u;
    s->z = false;
}

void enemy_2d_play_step_sound(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x01u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x43u);
        apu_queue_sound_at_object_long(s);
    }
}
