#include "mmx_routines.h"

void enemy_type_27(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x33u)));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_27_state_init(s); break;
    case 0x02u: enemy_27_state_drop_dispatch(s); break;
    case 0x04u: enemy_27_state_climb(s); break;
    case 0x06u: enemy_27_state_crawl_dispatch(s); break;
    default: break;
    }

    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            enemy_drop_item(s);
            object_spawn_effect_here(s);
            if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
                object_delete(s);
            } else {
                object_delete_keep_record(s);
            }
            return;
        }
    }
    if (mmx_dp_r8(s, 0x34u) != 0u) {
        object_spawn_effect_here(s);
        if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
            object_delete(s);
        } else {
            object_delete_keep_record(s);
        }
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
            object_delete_keep_record(s);
        } else {
            object_delete(s);
        }
        return;
    }
    object_update_visibility(s);
}

void enemy_27_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x34u, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, 0x27u, 0x04u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCD48u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint16_t diff = (uint16_t)(px - ox);
        if (px >= ox) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u));
        }
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
            s->a = (uint16_t)(diff & 0xFF00u);
            object_anim_start(s);
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            mmx_dp_w8(s, 0x2Fu, 0x00u);
            mmx_dp_w8(s, 0x28u, 0x01u);
            mmx_dp_w16(s, OBJ_HITBOX, 0xCD52u);
        }
    }
}

void enemy_27_state_drop_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_27_drop_fall(s); break;
    case 0x02u: enemy_27_drop_slide(s); break;
    default: break;
    }
}

void enemy_27_drop_fall(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        enemy_27_test_in_wall(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
        if ((uint16_t)(vy - 0xFD80u) >= 0x8000u) {
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            return;
        }
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0180u : 0xFE80u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x06u);
    }
}

void enemy_27_drop_slide(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        object_apply_accel_down_left(s);
    } else {
        object_apply_accel_down_right(s);
    }
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED)));
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        return;
    }
    if (mmx_dp_r16(s, OBJ_X_SPEED) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        s->a = 0x0001u;
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(mmx_dp_r8(s, OBJ_FRAME) & 0x7Fu));
    }
    object_anim_advance(s);
}

void enemy_27_state_climb(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        uint8_t px1 = mmx_rom_r8(s, 0x86u, 0xCD6Cu);
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
            px1 = (uint8_t)(0u - px1);
        }
        mmx_dp_w8(s, OBJ_PROBE_X, px1);
        mmx_dp_w8(s, OBJ_PROBE_Y, mmx_rom_r8(s, 0x86u, 0xCD73u));
        object_probe_tile_long(s);
        bool flip = false;
        if ((s->a & 0xFFu) < 0x34u) {
            flip = true;
        } else {
            uint8_t px2 = mmx_rom_r8(s, 0x86u, 0xCD6Du);
            if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
                px2 = (uint8_t)(0u - px2);
            }
            mmx_dp_w8(s, OBJ_PROBE_X, px2);
            mmx_dp_w8(s, OBJ_PROBE_Y, mmx_rom_r8(s, 0x86u, 0xCD74u));
            object_probe_tile_long(s);
            if ((s->a & 0xFFu) < 0x34u) {
                flip = true;
            }
        }
        if (flip) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
        }
    }
    object_anim_advance(s);
    uint8_t f = mmx_dp_r8(s, OBJ_FRAME);
    if ((f & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(f & 0x7Fu));
        uint8_t af_lo = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu);
        if (af_lo != 0u) {
            uint8_t vx_hi = mmx_rom_r8(s, 0x86u, (uint16_t)(0xCD5Fu + af_lo));
            if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
                vx_hi = (uint8_t)(0u - vx_hi);
            }
            mmx_dp_w8(s, OBJ_X_SPEED + 1u, vx_hi);
            mmx_dp_w8(s, OBJ_Y_SPEED + 1u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCD65u + af_lo)));
            mmx_dp_w8(s, OBJ_X_SPEED, 0x00u);
            mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
            object_apply_speed(s);
            object_collide_terrain(s);
            enemy_27_test_in_wall(s);
        }
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) != 0u) {
            mmx_dp_w16(s, OBJ_HITBOX, 0xCD5Cu);
            enemy_contact_damage(s);
            mmx_dp_w16(s, OBJ_HITBOX, 0xCD48u);
        }
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            mmx_dp_w16(s, OBJ_HITBOX, 0xCD52u);
            s->a = 0xCD00u;
            object_anim_start(s);
            mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(mmx_dp_r8(s, OBJ_FRAME) & 0x7Fu));
            mmx_dp_w8(s, 0x28u, 0x01u);
            return;
        }
    }
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu);
    uint8_t px = mmx_rom_r8(s, 0x86u, (uint16_t)(0xCD6Cu + idx));
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        px = (uint8_t)(0u - px);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, px);
    mmx_dp_w8(s, OBJ_PROBE_Y, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCD73u + idx)));
    object_probe_tile_long(s);
    uint8_t tile = (uint8_t)(s->a & 0xFFu);
    if (tile == 0x00u || (tile >= 0x0Du && tile < 0x34u)) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_anim_start(s);
    }
}

void enemy_27_state_crawl_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_27_crawl_step(s); break;
    case 0x02u: enemy_27_crawl_turn_init(s); break;
    case 0x04u: enemy_27_crawl_turn_wait(s); break;
    default: break;
    }
}

void enemy_27_crawl_step(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_FRAME) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(mmx_dp_r8(s, OBJ_FRAME) & 0x7Fu));
        uint8_t step = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu);
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
            step = (uint8_t)(0u - step);
        }
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, step);
        mmx_dp_w8(s, OBJ_X_SPEED, 0x00u);
        object_apply_speed_x(s);
    }
    object_collide_terrain(s);
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x28u, 0x03u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xCD48u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        s->a = 0xCD04u;
        object_anim_start(s);
        return;
    }
    bool turn = false;
    if ((tf & 0x03u) != 0u) {
        turn = true;
    } else {
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x38u);
        mmx_dp_w8(s, OBJ_PROBE_X, ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x10u : 0xF0u);
        object_probe_tile_long(s);
        uint8_t tile = (uint8_t)(s->a & 0xFFu);
        if (tile == 0x00u || tile == 0x0Eu) {
            turn = true;
        }
    }
    if (turn) {
        mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x10u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) >= 0x34u) {
            mmx_dp_w8(s, 0x34u, 0x01u);
            return;
        }
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x20u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) >= 0x34u) {
            mmx_dp_w8(s, 0x34u, 0x01u);
            return;
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
}

void enemy_27_crawl_turn_init(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
}

void enemy_27_crawl_turn_wait(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(mmx_dp_r8(s, OBJ_FRAME) & 0x7Fu));
    }
}

void enemy_27_test_in_wall(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, 0x34u, 0x01u);
    }
}
