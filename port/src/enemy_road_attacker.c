#include "mmx_routines.h"

static void enemy_road_attacker_try_fire(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
    mmx_dp_w8(s, 0x36u, t);
    if (t != 0u) {
        return;
    }
    enemy_shot_table_find_free(s);
    if ((s->a & 0xFFu) == 0u) {
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x0Au);
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        uint8_t attr = mmx_dp_r8(s, OBJ_ATTR);
        mmx_wram_w8(s, slot + 0x11u, attr);
        uint16_t dx = ((attr & 0x40u) != 0u) ? 0x0018u : 0xFFE8u;
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF4u));
        prng_next(s);
        uint8_t idx = (uint8_t)(s->a & 0x0Fu);
        mmx_dp_w8(s, 0x36u, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC91Bu + idx)));
        uint16_t partner = mmx_dp_r16(s, 0x33u);
        wram_inc8(s, partner + 0x3Bu);
    }
    dp_inc8(s, 0x36u);
}

void enemy_road_attacker_test_facing_player(MmxState *s) {
    uint8_t dir = (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x40u : 0x00u;
    uint8_t diff = (uint8_t)((dir ^ mmx_dp_r8(s, OBJ_ATTR)) & 0x40u);
    s->a = diff;
    s->z = (diff == 0u);
}

void enemy_road_attacker_accelerate(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        object_apply_accel_down_right(s);
        uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
        if (vx != 0x0200u && ((uint16_t)(vx - 0x0200u) & 0x8000u) == 0u) {
            mmx_dp_w16(s, OBJ_X_SPEED, 0x0200u);
            mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
        }
    } else {
        object_apply_accel_down_left(s);
        uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
        if (((uint16_t)(vx - 0xFE00u) & 0x8000u) != 0u) {
            mmx_dp_w16(s, OBJ_X_SPEED, 0xFE00u);
            mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
        }
    }
}

void enemy_road_attacker_spawn_pieces_set_0(MmxState *s) {
    for (int32_t y = 5; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if ((s->a & 0xFFu) != 0u) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x0Fu);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC8F5u + (uint16_t)y)));
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
    }
    object_spawn_effect_here(s);
}

void enemy_road_attacker_spawn_pieces_set_1(MmxState *s) {
    for (int32_t y = 5; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if ((s->a & 0xFFu) != 0u) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x0Fu);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC8FBu + (uint16_t)y)));
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
    }
    object_spawn_effect_here(s);
}

void enemy_road_attacker_spawn_pieces_set_2(MmxState *s) {
    for (int32_t y = 11; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if ((s->a & 0xFFu) != 0u) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot + 0x00u);
        mmx_wram_w8(s, slot + 0x0Au, 0x0Fu);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC901u + (uint16_t)y)));
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
    }
}

void enemy_road_attacker_spawn_pieces(MmxState *s) {
    switch ((uint8_t)(mmx_dp_r8(s, OBJ_STATE) - 2u)) {
        case 0x00u: enemy_road_attacker_spawn_pieces_set_0(s); break;
        case 0x02u: enemy_road_attacker_spawn_pieces_set_1(s); break;
        case 0x04u: enemy_road_attacker_spawn_pieces_set_2(s); break;
        default: break;
    }
}

void enemy_road_attacker_check_defeated(MmxState *s) {
    if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) != 0u) {
        return;
    }
    s->a = 0x23u;
    apu_queue_sound_at_object_long(s);
    enemy_road_attacker_spawn_pieces(s);
    mmx_dp_w8(s, OBJ_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_STATE) + 2u));
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_SET + 1u, mmx_dp_r8(s, OBJ_SPRITE_SET));
}

void enemy_road_attacker_check_wall_ahead(MmxState *s) {
    bool right = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u;
    mmx_dp_w8(s, OBJ_PROBE_X, right ? 0x40u : 0xC0u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, OBJ_PROBE_X, right ? 0x20u : 0xE0u);
        object_probe_tile_long(s);
        uint8_t tile = get_a8(s);
        if (tile == 0x00u || tile >= 0x0Du) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            mmx_dp_w8(s, 0x3Au, 0x3Cu);
        }
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_X, right ? 0x20u : 0xE0u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x3Au, 0x3Cu);
    }
}

void enemy_road_attacker_state_init(MmxState *s) {
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    uint8_t param = mmx_dp_r8(s, OBJ_PARAM);
    if ((param & 0x80u) == 0u) {
        if (mmx_dp_r16(s, OBJ_X_POS) < mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
            object_delete(s);
            return;
        }
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x10u);
        mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) < 0x34u) {
            object_delete(s);
            return;
        }
    }
    enemy_table_collect_same_type(s);
    uint8_t count = (uint8_t)(s->y & 0xFFu);
    uint8_t spr_list = 0x06u;
    if (count != 0u) {
        if (count >= 0x04u) {
            if ((param & 0x80u) == 0u) {
                object_delete(s);
            } else {
                object_delete_keep_record(s);
            }
            return;
        }
        uint16_t first = mmx_wram_r16(s, WRAM_SCRATCH);
        if (mmx_wram_r8(s, first + 0x12u) == 0x06u) {
            spr_list = 0x02u;
        }
    }
    mmx_dp_w8(s, OBJ_SPRITE_LIST, spr_list);
    enemy_init_common(s);
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Cu);
        mmx_dp_w8(s, 0x35u, 0x00u);
    }
    mmx_dp_w8(s, 0x3Du, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w8(s, 0x36u, 0x64u);
    s->a = 0x1206u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x05u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x3Au, 0x00u);
    enemy_table_find_free(s);
    if ((s->a & 0xFFu) != 0u) {
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
            object_delete(s);
        } else {
            object_delete_keep_record(s);
        }
        return;
    }
    uint16_t slot = s->x;
    mmx_wram_w16(s, WRAM_SCRATCH, s->dp);
    if (slot < s->dp) {
        for (uint16_t i = 0u; i <= 0x1Fu; i++) {
            mmx_wram_w8(s, slot + i, mmx_wram_r8(s, s->dp + i));
        }
        mmx_wram_w16(s, slot + 0x01u, 0x0000u);
        object_delete_keep_record(s);
        return;
    }
    mmx_wram_w16(s, slot + 0x33u, s->dp);
    mmx_dp_w16(s, 0x33u, slot);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC8DFu);
    mmx_dp_w16(s, 0x38u, 0xC8DFu);
    wram_inc8(s, slot + 0x00u);
    mmx_wram_w8(s, slot + 0x0Au, 0x12u);
    mmx_wram_w8(s, slot + 0x12u, (uint8_t)(mmx_dp_r8(s, OBJ_SPRITE_LIST) - 2u));
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        enemy_table_find_free(s);
        if ((s->a & 0xFFu) != 0u) {
            uint16_t p = mmx_dp_r16(s, 0x33u);
            mmx_wram_w16(s, p + 0x00u, 0x0000u);
            mmx_wram_w16(s, p + 0x02u, 0x0000u);
            object_delete_keep_record(s);
            return;
        }
        uint16_t slot2 = s->x;
        wram_inc8(s, slot2 + 0x00u);
        mmx_wram_w8(s, slot2 + 0x0Au, 0x1Bu);
        mmx_wram_w16(s, slot2 + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot2 + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, slot2 + 0x20u, s->dp);
        mmx_wram_w16(s, slot2 + 0x0Cu, mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR));
    }
}

void enemy_road_attacker_sub_drop(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x01u);
    }
    object_apply_accel_down(s);
    object_collide_terrain(s);
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if (((uint16_t)(vy - 0xF800u) & 0x8000u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xF800u);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        uint16_t partner = mmx_dp_r16(s, 0x33u);
        mmx_wram_w8(s, partner + 0x37u, 0x04u);
    }
    object_anim_advance(s);
    enemy_road_attacker_check_defeated(s);
}

void enemy_road_attacker_sub_charge(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & ~0x40u) | mmx_dp_r8(s, 0x37u));
        mmx_dp_w8(s, OBJ_ATTR, attr);
        s->a = 0x07u;
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x10u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
    }
    enemy_road_attacker_accelerate(s);
    object_collide_terrain(s);
    uint8_t t = mmx_dp_r8(s, 0x3Au);
    bool check_face = true;
    if (t != 0u) {
        t = (uint8_t)(t - 1u);
        mmx_dp_w8(s, 0x3Au, t);
        if (t != 0u) {
            check_face = false;
        }
    }
    if (check_face) {
        enemy_road_attacker_test_facing_player(s);
        if (!s->z) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
            mmx_dp_w8(s, 0x03u, 0x00u);
        }
    }
    enemy_road_attacker_check_wall_ahead(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    object_anim_advance(s);
    enemy_road_attacker_check_defeated(s);
    enemy_road_attacker_try_fire(s);
}

void enemy_road_attacker_sub_pause(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x35u, 0x20u);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t == 0u) {
        enemy_road_attacker_test_facing_player(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, (!s->z) ? 0x06u : 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    enemy_road_attacker_check_wall_ahead(s);
    enemy_road_attacker_accelerate(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    enemy_road_attacker_check_defeated(s);
}

void enemy_road_attacker_sub_brake(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x10u);
        mmx_dp_w8(s, 0x35u, 0x14u);
        s->a = 0x11u;
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        object_apply_accel_down_left(s);
    } else {
        object_apply_accel_down_right(s);
    }
    object_collide_terrain(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x37u, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ^ 0x40u));
    }
}

void enemy_road_attacker_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_road_attacker_sub_drop(s); break;
        case 0x02u: enemy_road_attacker_sub_charge(s); break;
        case 0x04u: enemy_road_attacker_sub_pause(s); break;
        case 0x06u: enemy_road_attacker_sub_brake(s); break;
        default: break;
    }
    enemy_contact_damage(s);
}

void enemy_road_attacker_riding_init(MmxState *s) {
    mmx_dp_w8(s, 0x27u, 0x04u);
    mmx_dp_w8(s, 0x35u, 0xFFu);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    s->a = 0x07u;
    object_anim_start(s);
    mmx_dp_w16(s, 0x38u, 0xC8E9u);
    uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t avx = ((vx & 0x8000u) != 0u) ? (uint16_t)(0u - vx) : vx;
    if (avx == 0x0180u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    } else if (avx < 0x0180u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    } else {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x10u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
}

void enemy_road_attacker_riding_decel(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        object_apply_accel_down_right(s);
    } else {
        object_apply_accel_down_left(s);
    }
    object_collide_terrain(s);
    uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t avx = ((vx & 0x8000u) != 0u) ? (uint16_t)(0u - vx) : vx;
    if (avx >= 0x0180u) {
        mmx_dp_w16(s, OBJ_X_SPEED, ((vx & 0x8000u) != 0u) ? 0xFE80u : 0x0180u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
    }
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        mmx_dp_w8(s, 0x27u, 0x00u);
    }
}

void enemy_road_attacker_riding_accel(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        object_apply_accel_down_left(s);
    } else {
        object_apply_accel_down_right(s);
    }
    object_collide_terrain(s);
    uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t avx = ((vx & 0x8000u) != 0u) ? (uint16_t)(0u - vx) : vx;
    if (avx < 0x0180u) {
        mmx_dp_w16(s, OBJ_X_SPEED, ((vx & 0x8000u) != 0u) ? 0xFE80u : 0x0180u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
    }
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        mmx_dp_w8(s, 0x27u, 0x00u);
    }
}

void enemy_road_attacker_sub_walk(MmxState *s) {
    object_apply_speed_x(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
    }
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        mmx_dp_w8(s, 0x27u, 0x00u);
    }
}

void enemy_road_attacker_riding_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        uint16_t partner = mmx_dp_r16(s, 0x33u);
        mmx_wram_w8(s, partner + 0x37u, 0x04u);
        mmx_dp_w16(s, OBJ_X_SPEED, ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0100u : 0xFF00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
    object_anim_advance(s);
}

void enemy_road_attacker_state_active_riding(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_road_attacker_riding_init(s); break;
        case 0x02u: enemy_road_attacker_riding_decel(s); break;
        case 0x04u: enemy_road_attacker_riding_accel(s); break;
        case 0x06u: enemy_road_attacker_sub_walk(s); break;
        case 0x08u: enemy_road_attacker_riding_fall(s); break;
        default: break;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xC8F1u);
    enemy_contact_damage(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC8DFu);
    uint16_t partner = mmx_dp_r16(s, 0x33u);
    if (mmx_wram_r8(s, partner + 0x2Cu) != 0u) {
        mmx_dp_w8(s, 0x35u, 0xFFu);
    } else {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
        mmx_dp_w8(s, 0x35u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x27u, 0x00u);
        }
    }
    enemy_road_attacker_check_defeated(s);
}

void enemy_road_attacker_carried_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x03u);
    mmx_dp_w8(s, 0x35u, 0xFFu);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u) {
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    } else {
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    s->a = 0x06u;
    object_anim_start(s);
    mmx_dp_w16(s, 0x38u, 0xC8E9u);
}

void enemy_road_attacker_check_floor(MmxState *s) {
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
}

void enemy_road_attacker_sub_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
    }
}

void enemy_road_attacker_state_carried(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_road_attacker_carried_init(s); break;
        case 0x02u: enemy_road_attacker_check_floor(s); break;
        case 0x04u: enemy_road_attacker_sub_fall(s); break;
        default: break;
    }
    uint16_t partner = mmx_dp_r16(s, 0x33u);
    if (mmx_wram_r8(s, partner + 0x2Cu) != 0u) {
        mmx_dp_w8(s, 0x35u, 0xFFu);
    } else {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
        mmx_dp_w8(s, 0x35u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x27u, 0x00u);
        }
    }
    enemy_road_attacker_check_defeated(s);
}

void enemy_road_attacker_state_explode(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        s->a = 0x11u;
        object_anim_start(s);
        object_spawn_effect_here(s);
        mmx_dp_w8(s, 0x35u, 0x05u);
        mmx_dp_w8(s, 0x36u, 0x03u);
    }
    uint8_t t35 = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t35);
    if (t35 != 0u) {
        return;
    }
    uint8_t t36 = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
    mmx_dp_w8(s, 0x36u, t36);
    mmx_dp_w8(s, 0x35u, 0x05u);
    uint8_t idx = (uint8_t)((t36 << 1) & 0xFFu);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0508u);
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xC90Du + idx)) + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
    obj_1928_type_02_spawn_at(s);
    s->a = 0x23u;
    apu_queue_sound_at_object_long(s);
    if (mmx_dp_r8(s, 0x36u) == 0u) {
        s->a = 0x01u;
        enemy_drop_item(s);
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
            object_delete(s);
            return;
        }
        object_delete_keep_record(s);
        if (mmx_dp_r8(s, OBJ_SPRITE_SET + 1u) != 0u) {
            uint16_t sp = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
            wram_inc8(s, sp + 0x0Eu);
        }
    }
}

void enemy_road_attacker_follow_path_down(MmxState *s) {
    uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, 0x35u) << 1);
    uint16_t dy = (uint16_t)(mmx_rom_r16(s, 0x05u, (uint16_t)(0x81F6u + idx)) - 0x0014u);
    uint16_t sp = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(dy + mmx_wram_r16(s, sp + 0x08u)));
    uint16_t sx = mmx_wram_r16(s, sp + 0x05u);
    mmx_dp_w16(s, OBJ_X_POS, sx);
    uint8_t step = (uint8_t)(mmx_dp_r8(s, 0x35u) + 1u);
    mmx_dp_w8(s, 0x35u, step);
    if (step >= 0x44u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Eu);
        mmx_dp_w8(s, 0x35u, 0x00u);
        s->a = (uint16_t)((sx & 0xFF00u) | 0x07u);
        object_anim_start(s);
    }
}

void enemy_road_attacker_follow_path_across(MmxState *s) {
    uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, 0x35u) << 1);
    uint16_t dx = mmx_rom_r16(s, 0x05u, (uint16_t)(0x827Eu + idx));
    uint16_t sp = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(dx + mmx_wram_r16(s, sp + 0x05u)));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, sp + 0x08u) + 0x0014u));
    uint8_t step = (uint8_t)(mmx_dp_r8(s, 0x35u) + 1u);
    mmx_dp_w8(s, 0x35u, step);
    if (step >= 0x22u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFDC6u);
    }
    object_anim_advance(s);
}

void enemy_road_attacker_state_shake(MmxState *s) {
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 1u);
    mmx_dp_w8(s, 0x3Bu, idx);
    uint16_t dx = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC913u + idx));
    if ((dx & 0x0080u) != 0u) {
        dx |= 0xFF00u;
    }
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    if (idx == 0u) {
        mmx_dp_w8(s, OBJ_STATE, mmx_dp_r8(s, 0x3Cu));
    }
}

void enemy_road_attacker(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x3Du)));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_road_attacker_state_init(s); break;
        case 0x02u: enemy_road_attacker_state_active(s); break;
        case 0x04u: enemy_road_attacker_state_active_riding(s); break;
        case 0x06u: enemy_road_attacker_state_carried(s); break;
        case 0x08u: enemy_road_attacker_state_explode(s); break;
        case 0x0Au: enemy_road_attacker_state_shake(s); break;
        case 0x0Cu: enemy_road_attacker_follow_path_down(s); break;
        case 0x0Eu: enemy_road_attacker_follow_path_across(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, mmx_dp_r16(s, 0x38u));
    mmx_dp_w8(s, OBJ_SPRITE_SET, 0x00u);
    enemy_test_player_shots(s);
    if ((s->a & 0xFFu) != 0u) {
        dp_inc8(s, OBJ_SPRITE_SET);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) != 0u) {
            mmx_dp_w8(s, 0x3Bu, 0x04u);
            uint8_t st = mmx_dp_r8(s, OBJ_STATE);
            if (st != 0x0Au) {
                mmx_dp_w8(s, 0x3Cu, st);
                mmx_dp_w8(s, OBJ_STATE, 0x0Au);
            }
        } else if (mmx_dp_r8(s, 0x3Bu) != 0u) {
            mmx_dp_w8(s, OBJ_STATE, mmx_dp_r8(s, 0x3Cu));
            mmx_dp_w8(s, 0x3Bu, 0x00u);
        }
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xC8DFu);
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t dx = (uint16_t)(px - ox);
    if (px < ox) {
        dx = (uint16_t)(0u - dx);
    }
    if (dx >= 0x0180u || mmx_dp_r16(s, OBJ_Y_POS) >= 0x0300u) {
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
            object_delete(s);
        } else {
            object_delete_keep_record(s);
        }
        return;
    }
    object_update_visibility(s);
}
