#include "mmx_routines.h"

void enemy_26_random_timer(MmxState *s) {
    prng_next(s);
    mmx_dp_w8(s, 0x36u, (uint8_t)(s->a & 0x0Fu));
}

void enemy_26_enter_sub_state_0a(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    s->a = s->a & 0xFF00u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x35u, 0x08u);
}

void enemy_26_start_dash(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0610u);
    } else {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xF9F0u);
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t dx = (px >= ox) ? (uint16_t)(px - ox) : (uint16_t)(ox - px);
    if (((uint16_t)(dx - 0x0080u) & 0x8000u) != 0u) {
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
    } else if (((uint16_t)(dx - 0x00A0u) & 0x8000u) != 0u) {
        mmx_dp_w8(s, OBJ_GRAVITY, 0x28u);
    } else {
        mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
    }
}

void enemy_26_spawn_debris(MmxState *s) {
    for (uint16_t y = 0x0010u; y != 0u; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x2Bu);
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, 0x0000u);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, mmx_rom_r8(s, 0x06u, (uint16_t)(0xCD37u + y)));
        mmx_wram_w8(s, (uint32_t)slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
    }
}

void enemy_26_jump_toward_player(MmxState *s) {
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    bool is_hop = (mmx_dp_r16(s, OBJ_SUB_STATE) == 0x000Cu);
    mmx_dp_w16(s, OBJ_X_SPEED, (px < ox) ? 0x0280u : 0xFD80u);
    mmx_dp_w16(s, OBJ_Y_SPEED, is_hop ? 0x0280u : 0x0480u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD1Bu);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
}

void enemy_26_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w8(s, 0x35u, 0x10u);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t != 0u) {
        return;
    }
    enemy_init_common(s);
    mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x06u);
    mmx_dp_w8(s, 0x27u, 0x20u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD11u);
    mmx_dp_w16(s, 0x36u, 0x0000u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    mmx_dp_w8(s, 0x3Au, 0x00u);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
    mmx_dp_w8(s, 0x3Du, 0x00u);
    s->a = 0xCD00u;
    object_anim_start(s);
}

void enemy_26_intro_wait_trigger(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F3Fu) != 0u) {
        player_set_sub_state_1e(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        s->a = (s->a & 0xFF00u) | 0x05u;
        object_anim_start(s);
        s->a = (s->a & 0xFF00u) | 0x7Eu;
        apu_queue_sound_at_object_long(s);
    }
}

void enemy_26_intro_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_wram_w16(s, 0x1F0Eu, s->dp);
    mmx_dp_w8(s, 0x27u, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    s->a = s->dp & 0xFF00u;
    object_anim_start(s);
}

void enemy_26_intro_fill_health(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
        if (hp != 0x20u) {
            mmx_dp_w8(s, 0x27u, (uint8_t)((hp + 1u) | 0x80u));
            s->a = (s->a & 0xFF00u) | 0x0Cu;
            apu_queue_sound_long(s);
        } else {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            mmx_dp_w8(s, 0x38u, 0x00u);
            mmx_wram_w8(s, 0x1F1Du, 0x00u);
            s->a = (s->a & 0xFF00u) | 0x1Eu;
            apu_play_song_long(s);
            player_clear_sub_state(s);
        }
    }
    object_anim_advance(s);
}

void enemy_26_state_intro(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_26_intro_wait_trigger(s); break;
    case 0x02u: enemy_26_intro_anim(s); break;
    case 0x04u: enemy_26_intro_fill_health(s); break;
    default: break;
    }
    object_update_visibility(s);
}

void enemy_26_jump_init(MmxState *s) {
    if (mmx_dp_r8(s, 0x39u) == 0u) {
        s->a = (s->a & 0xFF00u) | 0x02u;
        object_anim_start(s);
    } else {
        uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u);
        mmx_dp_w8(s, OBJ_ATTR, attr);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        ox = ((attr & 0x40u) != 0u) ? (uint16_t)(ox + 0x0010u) : (uint16_t)(ox - 0x0010u);
        mmx_dp_w16(s, OBJ_X_POS, ox);
        s->a = (ox & 0xFF00u) | 0x03u;
        object_anim_start(s);
    }
    if (mmx_dp_r8(s, 0x3Au) != 0u || mmx_dp_r8(s, 0x39u) == 0x03u) {
        mmx_dp_w16(s, OBJ_HITBOX, 0xCD11u);
        mmx_dp_w8(s, 0x03u, 0x06u);
        enemy_26_start_dash(s);
        mmx_dp_w8(s, 0x39u, 0x00u);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x39u, (uint8_t)(mmx_dp_r8(s, 0x39u) + 1u));
    mmx_dp_w16(s, OBJ_X_SPEED, ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0600u : 0xFA00u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0550u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD1Bu);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
}

void enemy_26_jump_rise(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u) != 0u) {
        object_anim_advance(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x02u) != 0u) {
        object_apply_accel_down(s);
    }
    object_collide_terrain(s);
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x03u) != 0u && (tf & 0x04u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = (s->a & 0xFF00u) | 0x09u;
        object_anim_start(s);
        return;
    }
    if ((mmx_dp_r16(s, OBJ_Y_SPEED) & 0x8000u) == 0u) {
        return;
    }
    if (mmx_dp_r8(s, 0x3Au) != 0u) {
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
            s->a = (mmx_dp_r16(s, OBJ_Y_SPEED) & 0xFF00u) | 0x04u;
            object_anim_start(s);
            mmx_dp_w8(s, 0x03u, 0x0Eu);
        }
        return;
    }
    s->a = (mmx_dp_r16(s, OBJ_Y_SPEED) & 0xFF00u) | 0x11u;
    object_anim_start(s);
}

void enemy_26_jump_apex(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        return;
    }
    uint16_t dy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    if ((dy & 0x8000u) != 0u || mmx_dp_r8(s, 0x3Au) != 0u) {
        mmx_dp_w8(s, 0x39u, 0x03u);
    }
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void enemy_26_jump_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) != 0u) {
        s->a = (s->a & 0xFF00u) | 0x04u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x08u);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        s->a = (s->a & 0xFF00u) | 0x0Au;
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x03D5u);
        mmx_dp_w16(s, OBJ_X_SPEED, ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0xFF00u : 0x0100u);
    }
}

void enemy_26_jump_wall_cling(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        return;
    }
    enemy_26_enter_sub_state_0a(s);
}

void enemy_26_jump_drop(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down(s);
    if (((uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - 0xF700u) & 0x8000u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xF700u);
    }
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        s->a = (s->a & 0xFF00u) | 0x0Bu;
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x0Cu);
    }
}

void enemy_26_jump_land_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        return;
    }
    enemy_26_enter_sub_state_0a(s);
}

void enemy_26_jump_land_done(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x35u, 0x01u);
        s->a = s->a & 0xFF00u;
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    object_anim_advance(s);
}

void enemy_26_sub_jump_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_26_jump_init(s); break;
    case 0x02u: enemy_26_jump_rise(s); break;
    case 0x04u: enemy_26_jump_apex(s); break;
    case 0x06u: enemy_26_jump_fall(s); break;
    case 0x08u: enemy_26_jump_wall_cling(s); break;
    case 0x0Au: enemy_26_jump_drop(s); break;
    case 0x0Cu: enemy_26_jump_land_anim(s); break;
    case 0x0Eu: enemy_26_jump_land_done(s); break;
    default: break;
    }
}

void enemy_26_charge_init(MmxState *s) {
    s->a = (s->a & 0xFF00u) | 0x05u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x35u, 0x08u);
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD25u);
}

void enemy_26_charge_step(MmxState *s) {
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (af != 0x80u) {
        if ((af & 0x01u) == 0u) {
            mmx_dp_w8(s, 0x39u, 0x00u);
            object_anim_advance(s);
            return;
        }
        if (mmx_dp_r8(s, 0x39u) != 0u) {
            object_anim_advance(s);
            return;
        }
        uint8_t y = (uint8_t)(mmx_dp_r8(s, 0x35u) - 2u);
        mmx_dp_w8(s, 0x35u, y);
        if (y != 0xFFu) {
            enemy_shot_table_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                mmx_dp_w8(s, 0x39u, 0x01u);
                mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
                mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, 0x13u);
                mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x29u);
                mmx_wram_w8(s, (uint32_t)slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
                mmx_wram_w8(s, (uint32_t)slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
                mmx_wram_w8(s, (uint32_t)slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
                uint16_t vx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xCD2Fu + y));
                uint16_t dx;
                if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
                    dx = 0x0017u;
                } else {
                    vx = (uint16_t)(0u - vx);
                    dx = 0xFFE9u;
                }
                mmx_wram_w16(s, (uint32_t)slot + 0x1Au, vx);
                mmx_wram_w16(s, WRAM_SCRATCH, dx);
                mmx_wram_w16(s, (uint32_t)slot + 0x1Cu, 0x0500u);
                mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFF4u);
                mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + dx));
                mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF4u));
                object_anim_advance(s);
                return;
            }
        }
    }
    mmx_dp_w8(s, 0x35u, 0x0Fu);
    s->a = s->a & 0xFF00u;
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void enemy_26_sub_charge_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_26_charge_init(s); break;
    case 0x02u: enemy_26_charge_step(s); break;
    default: break;
    }
}

void enemy_26_volley_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (s->a & 0xFF00u) | 0x06u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x35u, 0x07u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, 0x3Au, 0x00u);
    mmx_dp_w8(s, 0x3Eu, 0x00u);
    uint16_t dy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    uint16_t dx = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS));
    uint16_t vx;
    if (((uint16_t)(dy - 0x0050u) & 0x8000u) == 0u) {
        if ((dx & 0x8000u) != 0u) {
            if (((uint16_t)(dx - 0xFFE0u) & 0x8000u) == 0u) {
                vx = (uint16_t)((dx >> 1) | 0xF000u);
            } else {
                vx = (uint16_t)(dx << 3);
            }
        } else {
            if (((uint16_t)(dx - 0x0020u) & 0x8000u) != 0u) {
                vx = (uint16_t)(dx >> 1);
            } else {
                vx = (uint16_t)(dx << 3);
            }
        }
    } else {
        vx = (uint16_t)(dx << 3);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFCA0u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD25u);
    prng_next(s);
    if (((s->a & 0x07u) >> 1) == 0u) {
        mmx_dp_w8(s, 0x36u, 0x01u);
    }
}

void enemy_26_volley_fire(MmxState *s) {
    if (mmx_dp_r8(s, 0x3Eu) == 0u) {
        mmx_dp_w8(s, 0x3Eu, 0xFFu);
    } else {
        mmx_dp_w8(s, 0x3Eu, 0x20u);
        s->a = (s->a & 0xFF00u) | 0x77u;
        apu_queue_sound_long(s);
    }
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    bool end_volley = ((af & 0x80u) != 0u && mmx_dp_r8(s, 0x39u) == 0u);
    if (!end_volley) {
        if ((af & 0x01u) == 0u) {
            mmx_dp_w8(s, 0x3Au, 0x00u);
            object_anim_advance(s);
            return;
        }
        if (mmx_dp_r8(s, 0x3Au) != 0u) {
            object_anim_advance(s);
            return;
        }
        uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
        mmx_dp_w8(s, 0x35u, rem);
        if (rem != 0u) {
            enemy_shot_table_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                mmx_dp_w8(s, 0x3Au, (uint8_t)(mmx_dp_r8(s, 0x3Au) + 1u));
                mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
                mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, 0x08u);
                mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x29u);
                mmx_wram_w8(s, (uint32_t)slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
                mmx_wram_w8(s, (uint32_t)slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
                mmx_wram_w8(s, (uint32_t)slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
                uint16_t dx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0017u : 0xFFE9u;
                mmx_wram_w16(s, WRAM_SCRATCH, dx);
                mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0x0010u);
                mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + dx));
                mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0010u));
                mmx_wram_w16(s, (uint32_t)slot + 0x1Au, mmx_dp_r16(s, OBJ_X_SPEED));
                mmx_wram_w16(s, (uint32_t)slot + 0x1Cu, mmx_dp_r16(s, OBJ_Y_SPEED));
                mmx_wram_w8(s, 0x001Eu, 0x40u);
            }
            object_anim_advance(s);
            return;
        }
    }
    if (mmx_dp_r8(s, 0x36u) != 0u) {
        mmx_dp_w8(s, 0x35u, 0x28u);
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = s->a & 0xFF00u;
        object_anim_start(s);
        return;
    }
    mmx_dp_w8(s, 0x35u, 0x0Fu);
    s->a = s->a & 0xFF00u;
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void enemy_26_volley_repeat(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x35u, 0x07u);
        mmx_dp_w8(s, 0x39u, 0x00u);
        mmx_dp_w8(s, 0x3Au, 0x00u);
        mmx_dp_w8(s, 0x36u, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x02u);
        s->a = (s->a & 0xFF00u) | 0x06u;
        object_anim_start(s);
        return;
    }
    object_anim_advance(s);
}

void enemy_26_sub_volley_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_26_volley_init(s); break;
    case 0x02u: enemy_26_volley_fire(s); break;
    case 0x04u: enemy_26_volley_repeat(s); break;
    default: break;
    }
}

void enemy_26_dash_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0260u : 0xFDA0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD25u);
    s->a = 0xCD01u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
}

void enemy_26_dash_windup(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x04u);
}

void enemy_26_dash_move(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    bool stop = ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u);
    if (!stop) {
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        bool right = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u);
        uint16_t target = right ? (uint16_t)(px + 0x0020u) : (uint16_t)(px - 0x0020u);
        uint16_t d = (uint16_t)(target - mmx_dp_r16(s, OBJ_X_POS));
        if (!right) {
            d = (uint16_t)(0u - d);
        }
        mmx_dp_w16(s, 0x36u, d);
        stop = ((d & 0x8000u) != 0u);
    }
    if (stop) {
        mmx_dp_w8(s, 0x35u, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, 0x03u, 0x00u);
        s->a = s->a & 0xFF00u;
        object_anim_start(s);
    }
}

void enemy_26_sub_dash_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_26_dash_init(s); break;
    case 0x02u: enemy_26_dash_windup(s); break;
    case 0x04u: enemy_26_dash_move(s); break;
    default: break;
    }
}

void enemy_26_dash_rebound(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x03C0u : 0xFC40u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x048Au);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD1Bu);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x3Au, 0x01u);
    mmx_dp_w8(s, 0x39u, 0x03u);
    s->a = 0xCD02u;
    object_anim_start(s);
}

void enemy_26_sub_idle(MmxState *s) {
    object_face_player_bank_07(s);
    object_collide_terrain(s);
    uint8_t t = mmx_dp_r8(s, 0x35u);
    if (t != 0u) {
        mmx_dp_w8(s, 0x35u, (uint8_t)(t - 1u));
    } else {
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint16_t dx = (px >= ox) ? (uint16_t)(px - ox) : (uint16_t)(ox - px);
        uint8_t near_x = (((uint16_t)(dx - 0x0080u) & 0x8000u) != 0u) ? 1u : 0u;
        uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
        uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
        uint16_t dy = (py >= oy) ? (uint16_t)(py - oy) : (uint16_t)(oy - py);
        uint8_t far_y = (((uint16_t)(dy - 0x0080u) & 0x8000u) == 0u) ? 1u : 0u;
        enemy_26_random_timer(s);
        uint8_t r = mmx_dp_r8(s, 0x36u);
        uint8_t st;
        if (far_y != 0u) {
            if (near_x != 0u) {
                if (r < 0x05u) st = 0x04u;
                else if (r < 0x0Au) st = 0x06u;
                else if (r < 0x0Eu) st = 0x00u;
                else st = 0x08u;
            } else {
                if (r < 0x04u) st = 0x04u;
                else if (r < 0x06u) st = 0x06u;
                else if (r < 0x08u) st = 0x08u;
                else st = 0x00u;
            }
        } else {
            if (near_x != 0u) {
                if (r < 0x02u) st = 0x02u;
                else if (r < 0x04u) st = 0x04u;
                else if (r < 0x09u) st = 0x06u;
                else if (r < 0x0Eu) st = 0x08u;
                else st = 0x00u;
            } else {
                if (r < 0x02u) st = 0x02u;
                else if (r < 0x04u) st = 0x04u;
                else if (r < 0x0Cu) st = 0x06u;
                else st = 0x08u;
            }
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, st);
    }
    mmx_dp_w8(s, 0x3Au, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
    mmx_wram_w8(s, 0x1F1Du, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD11u);
    object_anim_advance(s);
}

void enemy_26_hop_init(MmxState *s) {
    enemy_26_jump_toward_player(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
}

void enemy_26_hop_air(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x01u) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFF00u);
    } else if ((tf & 0x02u) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0100u);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        s->a = (s->a & 0xFF00u) | 0x0Bu;
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void enemy_26_hop_land(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        object_anim_advance(s);
    }
    mmx_dp_w8(s, 0x35u, 0x01u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->a = s->a & 0xFF00u;
    object_anim_start(s);
}

void enemy_26_sub_hop_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: enemy_26_hop_init(s); break;
    case 0x02u: enemy_26_hop_air(s); break;
    case 0x04u: enemy_26_hop_land(s); break;
    default: break;
    }
}

void enemy_26_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_26_sub_jump_dispatch(s); break;
    case 0x02u: enemy_26_sub_charge_dispatch(s); break;
    case 0x04u: enemy_26_sub_volley_dispatch(s); break;
    case 0x06u: enemy_26_sub_dash_dispatch(s); break;
    case 0x08u: enemy_26_dash_rebound(s); break;
    case 0x0Au: enemy_26_sub_idle(s); break;
    case 0x0Cu: enemy_26_sub_hop_dispatch(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, 0x27u) == 0u) {
        object_update_visibility(s);
        return;
    }
    if (mmx_dp_r8(s, 0x38u) == 0u) {
        mmx_dp_w8(s, 0x28u, 0x0Au);
    }
    enemy_test_player_shots(s);
    if (!s->z) {
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
            if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
                mmx_dp_w8(s, OBJ_STATE, 0x06u);
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                mmx_dp_w8(s, 0x35u, 0x20u);
                mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x01u);
                mmx_wram_w8(s, 0x1F0Cu, 0x01u);
                player_set_sub_state_1e(s);
                mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x01u);
                mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x01u);
                mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x01u);
                object_update_visibility(s);
                return;
            }
        } else {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
        }
        mmx_dp_w8(s, 0x38u, 0x18u);
        mmx_dp_w8(s, 0x28u, 0x05u);
        mmx_dp_w8(s, 0x3Du, 0x01u);
    }
    uint8_t w = mmx_wram_r8(s, 0x1F1Du);
    if ((w == 0x02u || w == 0x1Du || w == 0x03u) && mmx_dp_r8(s, 0x3Cu) == 0u) {
        s->a = (s->a & 0xFF00u) | 0x07u;
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x3Cu, 0x01u);
        mmx_dp_w8(s, 0x38u, 0x22u);
    }
    if (mmx_dp_r8(s, 0x3Du) == 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
    }
    mmx_dp_w8(s, 0x3Du, 0x00u);
    mmx_dp_w8(s, 0x38u, (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u));
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_26_retreat_wait(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
    uint8_t t = mmx_dp_r8(s, 0x35u);
    if (t != 0u) {
        mmx_dp_w8(s, 0x35u, (uint8_t)(t - 1u));
        return;
    }
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0x00u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0x00u);
    s->a = (s->a & 0xFF00u) | 0x07u;
    object_anim_start(s);
    enemy_26_jump_toward_player(s);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x35u, 0x00u);
}

void enemy_26_retreat_fall(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, 0x35u) == 0u) {
        object_apply_accel_down(s);
        object_collide_terrain(s);
        uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
        if ((tf & 0x01u) != 0u) {
            mmx_dp_w16(s, OBJ_X_SPEED, 0xFF00u);
        } else if ((tf & 0x02u) != 0u) {
            mmx_dp_w16(s, OBJ_X_SPEED, 0x0100u);
        }
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
            return;
        }
        enemy_26_spawn_debris(s);
        mmx_dp_w8(s, 0x3Bu, 0x01u);
        mmx_dp_w8(s, 0x35u, 0x50u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFE1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x001Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x001Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, 0x0003u);
    object_spawn_effect_random(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t == 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x00u);
        mmx_wram_w8(s, 0x1F0Cu, 0x00u);
        player_clear_sub_state(s);
        mmx_wram_w8(s, 0x1F3Fu, 0x00u);
        object_delete_keep_record(s);
    }
}

void enemy_26_state_retreat(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_26_retreat_wait(s); break;
    case 0x02u: enemy_26_retreat_fall(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, 0x3Bu) == 0u) {
        object_update_visibility(s);
    }
}

void enemy_type_26(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_26_state_init(s); break;
    case 0x02u: enemy_26_state_intro(s); break;
    case 0x04u: enemy_26_state_active(s); break;
    case 0x06u: enemy_26_state_retreat(s); break;
    default: break;
    }
}
