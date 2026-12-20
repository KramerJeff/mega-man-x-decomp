#include "mmx_routines.h"

static void enemy_shot_09_update_links(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    uint16_t py = mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS));
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    uint16_t l0 = mmx_dp_r16(s, 0x31u);
    uint16_t l1 = mmx_dp_r16(s, 0x33u);
    uint16_t l2 = mmx_dp_r16(s, 0x35u);
    uint16_t l3 = mmx_dp_r16(s, 0x37u);
    uint16_t l4 = mmx_dp_r16(s, 0x39u);
    uint16_t l5 = mmx_dp_r16(s, 0x3Bu);
    uint16_t l6 = mmx_dp_r16(s, 0x3Du);
    uint16_t y3 = (uint16_t)(((uint16_t)(oy + py)) >> 1);
    mmx_wram_w16(s, (uint32_t)(l3 + OBJ_Y_POS), y3);
    uint16_t y5 = (uint16_t)(((uint16_t)(oy + y3)) >> 1);
    mmx_wram_w16(s, (uint32_t)(l5 + OBJ_Y_POS), y5);
    mmx_wram_w16(s, (uint32_t)(l6 + OBJ_Y_POS), (uint16_t)(((uint16_t)(oy + y5)) >> 1));
    mmx_wram_w16(s, (uint32_t)(l4 + OBJ_Y_POS), (uint16_t)(((uint16_t)(y3 + y5)) >> 1));
    uint16_t y1 = (uint16_t)(((uint16_t)(y3 + py)) >> 1);
    mmx_wram_w16(s, (uint32_t)(l1 + OBJ_Y_POS), y1);
    mmx_wram_w16(s, (uint32_t)(l0 + OBJ_Y_POS), (uint16_t)(((uint16_t)(y1 + py)) >> 1));
    mmx_wram_w16(s, (uint32_t)(l2 + OBJ_Y_POS), (uint16_t)(((uint16_t)(y1 + y3)) >> 1));
}

static void enemy_shot_09_clear_links(MmxState *s) {
    if (mmx_dp_r8(s, 0x3Fu) != 0u) {
        for (int y = 12; y >= 0; y -= 2) {
            uint16_t slot = mmx_dp_r16(s, (uint8_t)(0x31u + y));
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_ACTIVE), 0x0000u);
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_SUB_STATE), 0x0000u);
        }
    }
    mmx_dp_w8(s, 0x3Fu, 0x00u);
}

void enemy_shot_09_move_parent_y(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFFFu);
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    uint16_t py_sub = mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_SUB));
    uint16_t nsub = (uint16_t)(py_sub - vy);
    bool borrow = (py_sub < vy);
    mmx_wram_w16(s, (uint32_t)(parent + OBJ_Y_SUB), nsub);
    uint8_t py_hi = mmx_wram_r8(s, (uint32_t)(parent + OBJ_Y_POS + 1u));
    uint8_t nhi = (uint8_t)(py_hi - 0xFFu - (borrow ? 1u : 0u));
    mmx_wram_w8(s, (uint32_t)(parent + OBJ_Y_POS + 1u), nhi);
}

void enemy_shot_09_spawn_obj_1928_11(MmxState *s) {
    int y = 12;
    while (y >= 0) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x11u);
        uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
        uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 30u) | mmx_rom_r8(s, 0x06u, (uint16_t)(0xBAC2u + lvl)));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), attr);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_SPRITE_LIST), mmx_dp_r8(s, OBJ_SPRITE_LIST));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
        mmx_dp_w16(s, (uint8_t)(0x31u + y), slot);
        y -= 2;
    }
    uint8_t y8 = (uint8_t)y;
    mmx_dp_w8(s, 0x3Fu, y8);
    s->n = (y8 & 0x80u) != 0u;
    if (!s->n) {
        mmx_wram_w8(s, 0x003Fu, 0x00u);
        while (y != 12) {
            y += 2;
            uint16_t slot = mmx_dp_r16(s, (uint8_t)(0x31u + y));
            mmx_wram_w8(s, slot, 0x00u);
        }
    }
}

void enemy_shot_09_spawn_obj_1928_12(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x26u);
    apu_queue_sound_at_object_long(s);
    for (int y = 5; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x12u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), (uint8_t)y);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0020u));
    }
}

void enemy_shot_09_redraw_block(MmxState *s) {
    mmx_dp_w8(s, 0x19u, ((s->a & 0xFFu) == 0x10u) ? 0x08u : 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) + 0x10u));
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, 0x19u, (uint8_t)(mmx_dp_r8(s, 0x19u) | 0x01u));
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) - 0x20u));
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, 0x19u, (uint8_t)(mmx_dp_r8(s, 0x19u) | 0x04u));
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) + 0x10u));
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_Y) + 0x10u));
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        mmx_dp_w8(s, 0x19u, (uint8_t)(mmx_dp_r8(s, 0x19u) | 0x02u));
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_Y) - 0x10u));
    int8_t px = (int8_t)mmx_dp_r8(s, OBJ_PROBE_X);
    int8_t py = (int8_t)mmx_dp_r8(s, OBJ_PROBE_Y);
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + (uint16_t)(int16_t)px));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + (uint16_t)(int16_t)py));
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, 0x19u) << 1);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xC0EAu + idx)));
    block_map_write_long(s);
    bg1_draw_block_long(s);
    mmx_dp_w8(s, 0x19u, 0x00u);
}

void enemy_shot_09_probe_sides(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) + 0x10u));
    object_probe_tile_long(s);
    uint8_t t = (uint8_t)(s->a & 0xFFu);
    if (t >= 0x34u) {
        mmx_dp_w8(s, 0x1Fu, (uint8_t)(mmx_dp_r8(s, 0x1Fu) | 0x01u));
    } else if (t == 0x0Fu || t == 0x10u) {
        enemy_shot_09_redraw_block(s);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) - 0x20u));
    object_probe_tile_long(s);
    t = (uint8_t)(s->a & 0xFFu);
    if (t >= 0x34u) {
        mmx_dp_w8(s, 0x1Fu, (uint8_t)(mmx_dp_r8(s, 0x1Fu) | 0x04u));
    } else if (t == 0x0Fu || t == 0x10u) {
        enemy_shot_09_redraw_block(s);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) + 0x10u));
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_Y) + 0x10u));
    object_probe_tile_long(s);
    t = (uint8_t)(s->a & 0xFFu);
    if (t >= 0x34u) {
        mmx_dp_w8(s, 0x1Fu, (uint8_t)(mmx_dp_r8(s, 0x1Fu) | 0x02u));
    } else if (t == 0x0Fu || t == 0x10u) {
        enemy_shot_09_redraw_block(s);
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_Y) - 0x20u));
    object_probe_tile_long(s);
    t = (uint8_t)(s->a & 0xFFu);
    if (t < 0x34u && (t == 0x0Fu || t == 0x10u)) {
        enemy_shot_09_redraw_block(s);
    }
}

void enemy_shot_09_write_floor_blocks(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x18u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x08u);
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x00u);
    mmx_dp_w8(s, 0x1Fu, 0x00u);
    object_probe_tile_long(s);
    uint8_t t = (uint8_t)(s->a & 0xFFu);
    if (t >= 0x34u) {
        if (t == 0x35u) {
            mmx_dp_w8(s, 0x1Fu, 0x08u);
        }
        mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x01u);
        enemy_shot_09_spawn_obj_1928_12(s);
        mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0008u));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0018u));
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, (mmx_dp_r8(s, 0x1Fu) == 0u) ? 0x0307u : 0x0304u);
        block_map_write_long(s);
        enemy_shot_09_probe_sides(s);
        mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0008u));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0018u));
        uint8_t idx = (uint8_t)(mmx_dp_r8(s, 0x1Fu) << 1);
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xC0EAu + idx)));
        block_map_write_long(s);
        bg1_draw_block_long(s);
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x18u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0xF8u);
    mmx_dp_w8(s, 0x1Fu, 0x00u);
    object_probe_tile_long(s);
    t = (uint8_t)(s->a & 0xFFu);
    if (t >= 0x34u) {
        if (t == 0x35u) {
            mmx_dp_w8(s, 0x1Fu, 0x08u);
        }
        if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
            enemy_shot_09_spawn_obj_1928_12(s);
        }
        mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFF8u));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0018u));
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, (mmx_dp_r8(s, 0x1Fu) == 0u) ? 0x0307u : 0x0304u);
        block_map_write_long(s);
        enemy_shot_09_probe_sides(s);
        mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFF8u));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0018u));
        uint8_t idx = (uint8_t)(mmx_dp_r8(s, 0x1Fu) << 1);
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xC0EAu + idx)));
        block_map_write_long(s);
        bg1_draw_block_long(s);
    }
    mmx_dp_w8(s, 0x1Fu, 0x00u);
}

void enemy_shot_09_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, 0x27u, 0x04u);
    mmx_dp_w8(s, 0x2Fu, 0x04u);
    mmx_dp_w8(s, 0x3Fu, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    uint8_t vram = mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 30u);
    mmx_dp_w8(s, OBJ_TILE_BASE, vram);
    mmx_dp_w8(s, 0x2Fu, vram);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x1Fu, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC0E0u);
    mmx_dp_w8(s, OBJ_ANIM, 0x20u);
}

void enemy_shot_09_sub_idle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Bu);
        object_anim_start(s);
    }
}

void enemy_shot_09_sub_anim(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Bu);
        object_anim_start(s);
    }
    object_anim_advance(s);
}

void enemy_shot_09_sub_explode(MmxState *s) {
    object_spawn_effect_here(s);
    mmx_dp_w8(s, 0x3Fu, 0x00u);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
}

void enemy_shot_09_drop_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x04u);
    if (mmx_dp_r8(s, 0x3Fu) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w8(s, OBJ_PARAM, 0x02u);
        mmx_dp_w8(s, 0x10u, 0x00u);
    }
}

void enemy_shot_09_drop_release_links(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_PARAM, 0x02u);
    uint8_t y = mmx_dp_r8(s, 0x10u);
    uint16_t slot = mmx_dp_r16(s, (uint8_t)(0x31u + y));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_SUB_STATE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_SUB_STATE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + 0x03u), 0x00u);
    y = (uint8_t)(y + 2u);
    mmx_dp_w8(s, 0x10u, y);
    if (y == 0x0Eu) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void enemy_shot_09_drop_fall(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    object_apply_accel_down_left(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        return;
    }
    object_spawn_effect_here(s);
    mmx_dp_w8(s, 0x27u, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x20u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0xF8u);
    object_probe_tile_long(s);
    uint8_t t = (uint8_t)(s->a & 0xFFu);
    if (t != 0u) {
        if (t < 0x0Du || t == 0x34u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            return;
        }
        mmx_dp_w8(s, OBJ_PROBE_X, 0x08u);
    }
    object_probe_tile_long(s);
    t = (uint8_t)(s->a & 0xFFu);
    if (t == 0u || (t >= 0x0Du && t != 0x34u)) {
        enemy_shot_09_write_floor_blocks(s);
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
}

void enemy_shot_09_sub_drop_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_shot_09_drop_init(s); break;
        case 0x02u: enemy_shot_09_drop_release_links(s); break;
        case 0x04u: enemy_shot_09_drop_fall(s); break;
        default: break;
    }
}

void enemy_shot_09_chain_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_PARAM, 0x1Eu);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
    object_anim_start(s);
}

void enemy_shot_09_chain_spawn_links(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x18u);
        mmx_dp_w8(s, 0x2Cu, 0x00u);
        mmx_dp_w8(s, 0x10u, 0x00u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_anim_start(s);
        enemy_shot_09_spawn_obj_1928_11(s);
        if (!s->n) {
            uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
            mmx_wram_w8(s, (uint32_t)(parent + OBJ_SUB_STATE), 0x00u);
            mmx_wram_w8(s, (uint32_t)(parent + 0x03u), 0x00u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            mmx_dp_w8(s, 0x03u, 0x00u);
        }
    }
    object_anim_advance(s);
}

void enemy_shot_09_chain_extend(MmxState *s) {
    object_apply_accel_down_left(s);
    uint8_t v2f = mmx_dp_r8(s, 0x2Fu);
    if (v2f & 0x80u) {
        enemy_shot_09_move_parent_y(s);
    } else {
        v2f = (uint8_t)(v2f - 1u);
        mmx_dp_w8(s, 0x2Fu, v2f);
        if (v2f == 0u) {
            mmx_dp_w8(s, 0x2Fu, 0xFFu);
            mmx_dp_w8(s, 0x10u, (uint8_t)(mmx_dp_r8(s, 0x10u) + 1u));
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        }
    }
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Eu);
        camera_shake_y_start(s);
        mmx_dp_w8(s, OBJ_PARAM, 0x10u);
        enemy_shot_09_write_floor_blocks(s);
    }
    enemy_shot_09_update_links(s);
}

void enemy_shot_09_chain_hang(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p != 0u) {
        object_apply_accel_down_left(s);
        if (mmx_dp_r8(s, 0x2Fu) & 0x80u) {
            enemy_shot_09_move_parent_y(s);
        }
        uint8_t v2f = (uint8_t)(mmx_dp_r8(s, 0x2Fu) - 1u);
        mmx_dp_w8(s, 0x2Fu, v2f);
        if (v2f == 0u) {
            mmx_dp_w8(s, 0x2Fu, 0xFFu);
            mmx_dp_w8(s, 0x10u, (uint8_t)(mmx_dp_r8(s, 0x10u) + 1u));
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        }
        object_collide_terrain(s);
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
            enemy_shot_09_update_links(s);
            return;
        }
        uint8_t cnt = (uint8_t)(mmx_dp_r8(s, 0x2Cu) + 1u);
        mmx_dp_w8(s, 0x2Cu, cnt);
        if (cnt < 0x03u) {
            prng_next(s);
            if ((s->a & 0x0Fu) >= mmx_rom_r8(s, 0x06u, (uint16_t)(0xC10Au + cnt))) {
                mmx_dp_w8(s, 0x03u, 0x04u);
                return;
            }
        }
    }
    mmx_dp_w8(s, 0x03u, 0x08u);
    mmx_dp_w8(s, OBJ_PARAM, 0x1Eu);
    if (mmx_dp_r8(s, 0x10u) != 0u) {
        uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        mmx_wram_w8(s, (uint32_t)(parent + 0x37u), (uint8_t)(mmx_wram_r8(s, (uint32_t)(parent + 0x37u)) - 1u));
    }
    enemy_shot_09_update_links(s);
}

void enemy_shot_09_chain_retract_init(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        mmx_wram_w8(s, (uint32_t)(parent + 0x37u), 0x01u);
    }
}

void enemy_shot_09_chain_retract(MmxState *s) {
    object_apply_speed_y(s);
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_dp_r16(s, OBJ_Y_POS) < mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS))) {
        mmx_wram_w16(s, (uint32_t)(parent + 0x37u), (uint16_t)(mmx_wram_r16(s, (uint32_t)(parent + 0x37u)) - 1u));
        mmx_dp_w16(s, 0x03u, 0x000Cu);
        enemy_shot_09_clear_links(s);
        return;
    }
    enemy_shot_09_update_links(s);
}

void enemy_shot_09_chain_dock(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)) - 1u));
}

void enemy_shot_09_break_init(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x02u);
    object_spawn_effect_here(s);
    mmx_dp_w8(s, OBJ_PARAM, 0x02u);
    mmx_dp_w8(s, 0x10u, 0x0Cu);
}

void enemy_shot_09_break_links(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_PARAM, 0x02u);
    int8_t y = (int8_t)mmx_dp_r8(s, 0x10u);
    uint16_t slot = mmx_dp_r16(s, (uint8_t)(0x31u + (uint8_t)y));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_SUB_STATE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_SUB_STATE)) + 1u));
    mmx_wram_w8(s, (uint32_t)(slot + 0x03u), 0x00u);
    y = (int8_t)(y - 2);
    mmx_dp_w8(s, 0x10u, (uint8_t)y);
    if (y >= 0) {
        return;
    }
    if (mmx_dp_r8(s, OBJ_PROBE_Y) != 0x7Fu) {
        uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        mmx_wram_w8(s, (uint32_t)(parent + OBJ_SUB_STATE), 0x06u);
    }
    mmx_dp_w8(s, 0x2Cu, 0x04u);
    mmx_dp_w8(s, OBJ_PARAM, 0x1Eu);
}

void enemy_shot_09_break_wait(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
}

void enemy_shot_09_sub_break_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x2Cu)) {
        case 0x00u: enemy_shot_09_break_init(s); break;
        case 0x02u: enemy_shot_09_break_links(s); break;
        case 0x04u: enemy_shot_09_break_wait(s); break;
        default: break;
    }
}

void enemy_shot_09_sub_chain_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_shot_09_chain_init(s); break;
        case 0x02u: enemy_shot_09_chain_spawn_links(s); break;
        case 0x04u: enemy_shot_09_chain_extend(s); break;
        case 0x06u: enemy_shot_09_chain_hang(s); break;
        case 0x08u: enemy_shot_09_chain_retract_init(s); break;
        case 0x0Au: enemy_shot_09_chain_retract(s); break;
        case 0x0Cu: enemy_shot_09_chain_dock(s); break;
        case 0x0Eu: enemy_shot_09_sub_break_dispatch(s); break;
        default: break;
    }
}

void enemy_shot_09_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_shot_09_sub_idle(s); break;
        case 0x02u: enemy_shot_09_sub_anim(s); break;
        case 0x04u: enemy_shot_09_sub_chain_dispatch(s); break;
        case 0x06u: enemy_shot_09_sub_explode(s); break;
        case 0x08u: enemy_shot_09_sub_drop_dispatch(s); break;
        default: break;
    }
    uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    uint8_t attr = (uint8_t)((mmx_wram_r8(s, (uint32_t)(parent + OBJ_ATTR)) & 0x40u) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 30u) | mmx_rom_r8(s, 0x06u, (uint16_t)(0xBAC2u + lvl)));
    mmx_dp_w8(s, OBJ_ATTR, attr);
    if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) != 0u) {
        object_update_visibility(s);
    }
    enemy_test_player_shots(s);
    if (!s->z) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x0Eu)));
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
            uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
            if (sub == 0x08u) {
                mmx_dp_w8(s, 0x27u, 0xB0u);
                return;
            }
            if (sub == 0x04u && mmx_dp_r8(s, 0x3Fu) != 0u) {
                mmx_dp_w8(s, 0x03u, 0x0Eu);
                mmx_dp_w8(s, 0x2Cu, 0x00u);
                mmx_wram_w8(s, (uint32_t)(parent + OBJ_SUB_STATE), 0x04u);
                mmx_wram_w8(s, (uint32_t)(parent + 0x03u), 0x08u);
                mmx_wram_w8(s, (uint32_t)(parent + 0x37u), 0x08u);
                return;
            }
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
            mmx_wram_w8(s, (uint32_t)(parent + OBJ_SUB_STATE), 0x06u);
            return;
        }
    }
    enemy_contact_damage(s);
}

void enemy_shot_09_state_delete(MmxState *s) {
    object_delete_clear_2c(s);
    enemy_shot_09_clear_links(s);
}

void enemy_shot_type_09(MmxState *s) {
    mmx_dp_w8(s, 0x28u, 0x01u);
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_09_state_init(s); break;
        case 0x02u: enemy_shot_09_state_active(s); break;
        case 0x04u: enemy_shot_09_state_delete(s); break;
        default: break;
    }
    mmx_dp_w8(s, 0x28u, 0x00u);
}

void enemy_shot_0a_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x02u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0x21u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x27u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF0u) | 0x20u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w16(s, OBJ_X_SPEED, (attr & 0x40u) ? 0x0400u : 0xFC00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC10Du);
}

void enemy_shot_0a_state_move(MmxState *s) {
    object_apply_speed_x(s);
}

void enemy_shot_type_0a(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_0a_state_init(s); break;
        case 0x02u: enemy_shot_0a_state_move(s); break;
        default: break;
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_0b_explode(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x23u);
    apu_queue_sound_at_object_long(s);
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 34u));
    mmx_dp_w8(s, OBJ_ANIM, 0x25u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC11Bu);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x04u));
}

void enemy_shot_0b_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x19u);
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x0Bu);
    mmx_dp_w8(s, 0x28u, 0x0Bu);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, 0x27u, 0x01u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    uint8_t param = mmx_dp_r8(s, OBJ_PARAM);
    uint8_t idx = (uint8_t)(param << 1);
    uint16_t vx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xC11Fu + idx));
    if (param & 0x80u) {
        vx = (uint16_t)(~vx + 1u);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC111u);
    s->a = 0xC103u;
    object_anim_start(s);
    object_update_visibility(s);
}

void enemy_shot_0b_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_clear_2c(s);
        return;
    }
    object_collide_terrain(s);
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if (tf & 0x07u) {
        mmx_dp_w8(s, 0x37u, 0x00u);
        mmx_dp_w8(s, 0x38u, 0x28u);
        if (tf & 0x04u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
            object_anim_start(s);
        } else {
            if (tf & 0x01u) {
                mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u));
            }
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x08u);
            object_anim_start(s);
        }
    }
    object_update_visibility(s);
}

void enemy_shot_0b_state_floor_burn(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x0Cu);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) < 0x34u) {
        enemy_shot_0b_explode(s);
        object_update_visibility(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        uint8_t st = (uint8_t)(mmx_dp_r8(s, 0x37u) + 1u);
        mmx_dp_w8(s, 0x37u, st);
        if (st >= 0x04u) {
            enemy_shot_0b_explode(s);
            object_update_visibility(s);
            return;
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(st + 0x04u));
        object_anim_start(s);
        mmx_dp_w8(s, 0x38u, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC125u + st)));
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void enemy_shot_0b_state_wall_burn(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x08u : 0xF8u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) < 0x34u) {
        enemy_shot_0b_explode(s);
        object_update_visibility(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        uint8_t st = (uint8_t)(mmx_dp_r8(s, 0x37u) + 1u);
        mmx_dp_w8(s, 0x37u, st);
        if (st >= 0x04u) {
            enemy_shot_0b_explode(s);
            object_update_visibility(s);
            return;
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(st + 0x08u));
        object_anim_start(s);
        mmx_dp_w8(s, 0x38u, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC125u + st)));
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void enemy_shot_0b_state_fade(MmxState *s) {
    enemy_contact_damage(s);
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_shot_type_0b(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_0b_state_init(s); break;
        case 0x02u: enemy_shot_0b_state_fall(s); break;
        case 0x04u: enemy_shot_0b_state_floor_burn(s); break;
        case 0x06u: enemy_shot_0b_state_wall_burn(s); break;
        case 0x08u: enemy_shot_0b_state_fade(s); break;
        default: break;
    }
}

static void enemy_shot_0c_check_dist(MmxState *s) {
    uint8_t dy = (uint8_t)(mmx_dp_r8(s, OBJ_Y_POS) - mmx_dp_r8(s, 0x38u));
    if (dy >= mmx_dp_r8(s, 0x37u)) {
        mmx_dp_w8(s, 0x37u, 0x00u);
    }
}

void enemy_shot_0c_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x20u);
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x0Cu);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x27u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC129u);
    mmx_dp_w16(s, 0x38u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    prng_next(s);
    mmx_dp_w8(s, 0x37u, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC13Du + (s->a & 0x03u))));
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, 0x00u);
    }
}

void enemy_shot_0c_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    uint8_t vt = mmx_dp_r8(s, OBJ_VERTICAL_TILE);
    if (vt == 0x0Eu || vt == 0x0Du) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x20u);
    }
    if ((int16_t)mmx_dp_r16(s, OBJ_Y_SPEED) < (int16_t)0xFC00) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFC00u);
    }
    enemy_shot_0c_check_dist(s);
}

void enemy_shot_0c_state_sink(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((int16_t)mmx_dp_r16(s, OBJ_Y_SPEED) < (int16_t)0xFE00) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
    }
    enemy_shot_0c_check_dist(s);
}

void enemy_shot_0c_state_linger(MmxState *s) {
    mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u));
}

void enemy_shot_type_0c(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_0c_state_init(s); break;
        case 0x02u: enemy_shot_0c_state_fall(s); break;
        case 0x04u: enemy_shot_0c_state_sink(s); break;
        case 0x06u: enemy_shot_0c_state_linger(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u || mmx_dp_r8(s, 0x37u) == 0u) {
        object_spawn_effect_here(s);
        object_delete_clear_2c(s);
        return;
    }
    enemy_contact_damage(s);
    if (!s->z) {
        object_spawn_effect_here(s);
        object_delete_clear_2c(s);
        return;
    }
    enemy_test_player_shots(s);
    if (!s->z) {
        enemy_drop_item(s);
        object_spawn_effect_here(s);
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}
