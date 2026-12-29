#include "mmx_enemy.h"

static void enemy_shot_crusher_claw_update_links(MmxState *s) {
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

static void enemy_shot_crusher_claw_clear_links(MmxState *s) {
    if (mmx_dp_r8(s, 0x3Fu) != 0u) {
        for (int y = 12; y >= 0; y -= 2) {
            uint16_t slot = mmx_dp_r16(s, (uint8_t)(0x31u + y));
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_ACTIVE), 0x0000u);
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_SUB_STATE), 0x0000u);
        }
    }
    mmx_dp_w8(s, 0x3Fu, 0x00u);
}

void enemy_shot_crusher_claw_move_parent_y(MmxState *s) {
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

void enemy_shot_crusher_claw_spawn_effect_crusher_claw_link(MmxState *s) {
    int y = 12;
    while (y >= 0) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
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

void enemy_shot_crusher_claw_spawn_effect_crusher_debris(MmxState *s) {
    enemy_sound(s, 0x26u);
    for (int y = 5; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x12u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), (uint8_t)y);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0020u));
    }
}

void enemy_shot_crusher_claw_redraw_block(MmxState *s) {
    mmx_dp_w8(s, 0x19u, ((s->a & 0xFFu) == 0x10u) ? 0x08u : 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) + 0x10u));
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        dp_set_bits(s, 0x19u, 0x01u);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) - 0x20u));
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        dp_set_bits(s, 0x19u, 0x04u);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) + 0x10u));
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_Y) + 0x10u));
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        dp_set_bits(s, 0x19u, 0x02u);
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

void enemy_shot_crusher_claw_probe_sides(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) + 0x10u));
    object_probe_tile_long(s);
    uint8_t t = get_a8(s);
    if (t >= 0x34u) {
        dp_set_bits(s, 0x1Fu, 0x01u);
    } else if (t == 0x0Fu || t == 0x10u) {
        enemy_shot_crusher_claw_redraw_block(s);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) - 0x20u));
    object_probe_tile_long(s);
    t = get_a8(s);
    if (t >= 0x34u) {
        dp_set_bits(s, 0x1Fu, 0x04u);
    } else if (t == 0x0Fu || t == 0x10u) {
        enemy_shot_crusher_claw_redraw_block(s);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) + 0x10u));
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_Y) + 0x10u));
    object_probe_tile_long(s);
    t = get_a8(s);
    if (t >= 0x34u) {
        dp_set_bits(s, 0x1Fu, 0x02u);
    } else if (t == 0x0Fu || t == 0x10u) {
        enemy_shot_crusher_claw_redraw_block(s);
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_Y) - 0x20u));
    object_probe_tile_long(s);
    t = get_a8(s);
    if (t < 0x34u && (t == 0x0Fu || t == 0x10u)) {
        enemy_shot_crusher_claw_redraw_block(s);
    }
}

void enemy_shot_crusher_claw_write_floor_blocks(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x18u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x08u);
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x00u);
    mmx_dp_w8(s, 0x1Fu, 0x00u);
    object_probe_tile_long(s);
    uint8_t t = get_a8(s);
    if (t >= 0x34u) {
        if (t == 0x35u) {
            mmx_dp_w8(s, 0x1Fu, 0x08u);
        }
        mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x01u);
        enemy_shot_crusher_claw_spawn_effect_crusher_debris(s);
        mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0008u));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0018u));
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, (mmx_dp_r8(s, 0x1Fu) == 0u) ? 0x0307u : 0x0304u);
        block_map_write_long(s);
        enemy_shot_crusher_claw_probe_sides(s);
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
    t = get_a8(s);
    if (t >= 0x34u) {
        if (t == 0x35u) {
            mmx_dp_w8(s, 0x1Fu, 0x08u);
        }
        if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0u) {
            enemy_shot_crusher_claw_spawn_effect_crusher_debris(s);
        }
        mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFF8u));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0018u));
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, (mmx_dp_r8(s, 0x1Fu) == 0u) ? 0x0307u : 0x0304u);
        block_map_write_long(s);
        enemy_shot_crusher_claw_probe_sides(s);
        mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFF8u));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0018u));
        uint8_t idx = (uint8_t)(mmx_dp_r8(s, 0x1Fu) << 1);
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, 0x06u, (uint16_t)(0xC0EAu + idx)));
        block_map_write_long(s);
        bg1_draw_block_long(s);
    }
    mmx_dp_w8(s, 0x1Fu, 0x00u);
}

void enemy_shot_crusher_claw_state_init(MmxState *s) {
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

void enemy_shot_crusher_claw_sub_idle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        enemy_anim_start(s, 0x0Bu);
    }
}

void enemy_shot_crusher_claw_sub_anim(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        enemy_anim_start(s, 0x0Bu);
    }
    object_anim_advance(s);
}

void enemy_shot_crusher_claw_sub_explode(MmxState *s) {
    object_spawn_effect_here(s);
    mmx_dp_w8(s, 0x3Fu, 0x00u);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
}

void enemy_shot_crusher_claw_drop_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    enemy_anim_start(s, 0x04u);
    mmx_dp_w8(s, 0x03u, 0x04u);
    if (mmx_dp_r8(s, 0x3Fu) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w8(s, OBJ_PARAM, 0x02u);
        mmx_dp_w8(s, 0x10u, 0x00u);
    }
}

void enemy_shot_crusher_claw_drop_release_links(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_PARAM, 0x02u);
    uint8_t y = mmx_dp_r8(s, 0x10u);
    uint16_t slot = mmx_dp_r16(s, (uint8_t)(0x31u + y));
    wram_inc8(s, (uint32_t)(slot + OBJ_SUB_STATE));
    mmx_wram_w8(s, (uint32_t)(slot + 0x03u), 0x00u);
    y = (uint8_t)(y + 2u);
    mmx_dp_w8(s, 0x10u, y);
    if (y == 0x0Eu) {
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void enemy_shot_crusher_claw_drop_fall(MmxState *s) {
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
    uint8_t t = get_a8(s);
    if (t != 0u) {
        if (t < 0x0Du || t == 0x34u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            return;
        }
        mmx_dp_w8(s, OBJ_PROBE_X, 0x08u);
    }
    object_probe_tile_long(s);
    t = get_a8(s);
    if (t == 0u || (t >= 0x0Du && t != 0x34u)) {
        enemy_shot_crusher_claw_write_floor_blocks(s);
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
}

void enemy_shot_crusher_claw_sub_drop_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_shot_crusher_claw_drop_init(s); break;
        case 0x02u: enemy_shot_crusher_claw_drop_release_links(s); break;
        case 0x04u: enemy_shot_crusher_claw_drop_fall(s); break;
        default: break;
    }
}

void enemy_shot_crusher_claw_chain_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_PARAM, 0x1Eu);
    enemy_anim_start(s, 0x04u);
}

void enemy_shot_crusher_claw_chain_spawn_links(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x18u);
        mmx_dp_w8(s, 0x2Cu, 0x00u);
        mmx_dp_w8(s, 0x10u, 0x00u);
        enemy_anim_start(s, 0x04u);
        enemy_shot_crusher_claw_spawn_effect_crusher_claw_link(s);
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

void enemy_shot_crusher_claw_chain_extend(MmxState *s) {
    object_apply_accel_down_left(s);
    uint8_t v2f = mmx_dp_r8(s, 0x2Fu);
    if (v2f & 0x80u) {
        enemy_shot_crusher_claw_move_parent_y(s);
    } else {
        v2f = (uint8_t)(v2f - 1u);
        mmx_dp_w8(s, 0x2Fu, v2f);
        if (v2f == 0u) {
            mmx_dp_w8(s, 0x2Fu, 0xFFu);
            dp_inc8(s, 0x10u);
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        }
    }
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        set_a8(s, 0x1Eu);
        camera_shake_y_start(s);
        mmx_dp_w8(s, OBJ_PARAM, 0x10u);
        enemy_shot_crusher_claw_write_floor_blocks(s);
    }
    enemy_shot_crusher_claw_update_links(s);
}

void enemy_shot_crusher_claw_chain_hang(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p != 0u) {
        object_apply_accel_down_left(s);
        if (mmx_dp_r8(s, 0x2Fu) & 0x80u) {
            enemy_shot_crusher_claw_move_parent_y(s);
        }
        uint8_t v2f = (uint8_t)(mmx_dp_r8(s, 0x2Fu) - 1u);
        mmx_dp_w8(s, 0x2Fu, v2f);
        if (v2f == 0u) {
            mmx_dp_w8(s, 0x2Fu, 0xFFu);
            dp_inc8(s, 0x10u);
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        }
        object_collide_terrain(s);
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
            enemy_shot_crusher_claw_update_links(s);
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
    enemy_shot_crusher_claw_update_links(s);
}

void enemy_shot_crusher_claw_chain_retract_init(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p == 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        mmx_wram_w8(s, (uint32_t)(parent + 0x37u), 0x01u);
    }
}

void enemy_shot_crusher_claw_chain_retract(MmxState *s) {
    object_apply_speed_y(s);
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_dp_r16(s, OBJ_Y_POS) < mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS))) {
        mmx_wram_w16(s, (uint32_t)(parent + 0x37u), (uint16_t)(mmx_wram_r16(s, (uint32_t)(parent + 0x37u)) - 1u));
        mmx_dp_w16(s, 0x03u, 0x000Cu);
        enemy_shot_crusher_claw_clear_links(s);
        return;
    }
    enemy_shot_crusher_claw_update_links(s);
}

void enemy_shot_crusher_claw_chain_dock(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS)) - 1u));
}

void enemy_shot_crusher_claw_break_init(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x02u);
    object_spawn_effect_here(s);
    mmx_dp_w8(s, OBJ_PARAM, 0x02u);
    mmx_dp_w8(s, 0x10u, 0x0Cu);
}

void enemy_shot_crusher_claw_break_links(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_PARAM, 0x02u);
    int8_t y = (int8_t)mmx_dp_r8(s, 0x10u);
    uint16_t slot = mmx_dp_r16(s, (uint8_t)(0x31u + (uint8_t)y));
    wram_inc8(s, (uint32_t)(slot + OBJ_SUB_STATE));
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

void enemy_shot_crusher_claw_break_wait(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
}

void enemy_shot_crusher_claw_sub_break_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x2Cu)) {
        case 0x00u: enemy_shot_crusher_claw_break_init(s); break;
        case 0x02u: enemy_shot_crusher_claw_break_links(s); break;
        case 0x04u: enemy_shot_crusher_claw_break_wait(s); break;
        default: break;
    }
}

void enemy_shot_crusher_claw_sub_chain_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: enemy_shot_crusher_claw_chain_init(s); break;
        case 0x02u: enemy_shot_crusher_claw_chain_spawn_links(s); break;
        case 0x04u: enemy_shot_crusher_claw_chain_extend(s); break;
        case 0x06u: enemy_shot_crusher_claw_chain_hang(s); break;
        case 0x08u: enemy_shot_crusher_claw_chain_retract_init(s); break;
        case 0x0Au: enemy_shot_crusher_claw_chain_retract(s); break;
        case 0x0Cu: enemy_shot_crusher_claw_chain_dock(s); break;
        case 0x0Eu: enemy_shot_crusher_claw_sub_break_dispatch(s); break;
        default: break;
    }
}

void enemy_shot_crusher_claw_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_shot_crusher_claw_sub_idle(s); break;
        case 0x02u: enemy_shot_crusher_claw_sub_anim(s); break;
        case 0x04u: enemy_shot_crusher_claw_sub_chain_dispatch(s); break;
        case 0x06u: enemy_shot_crusher_claw_sub_explode(s); break;
        case 0x08u: enemy_shot_crusher_claw_sub_drop_dispatch(s); break;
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

void enemy_shot_crusher_claw_state_delete(MmxState *s) {
    object_delete_clear_2c(s);
    enemy_shot_crusher_claw_clear_links(s);
}

void enemy_shot_crusher_claw(MmxState *s) {
    mmx_dp_w8(s, 0x28u, 0x01u);
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_crusher_claw_state_init(s); break;
        case 0x02u: enemy_shot_crusher_claw_state_active(s); break;
        case 0x04u: enemy_shot_crusher_claw_state_delete(s); break;
        default: break;
    }
    mmx_dp_w8(s, 0x28u, 0x00u);
}

void enemy_shot_road_attacker_bullet_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x02u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0x21u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, 0x27u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF0u) | 0x20u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w16(s, OBJ_X_SPEED, (attr & 0x40u) ? 0x0400u : 0xFC00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC10Du);
}

void enemy_shot_road_attacker_bullet_state_move(MmxState *s) {
    object_apply_speed_x(s);
}

void enemy_shot_road_attacker_bullet(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_road_attacker_bullet_state_init(s); break;
        case 0x02u: enemy_shot_road_attacker_bullet_state_move(s); break;
        default: break;
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_bomb_been_bomb_explode(MmxState *s) {
    enemy_sound(s, 0x23u);
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 34u));
    mmx_dp_w8(s, OBJ_ANIM, 0x25u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC11Bu);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x04u));
}

void enemy_shot_bomb_been_bomb_state_init(MmxState *s) {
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

void enemy_shot_bomb_been_bomb_state_fall(MmxState *s) {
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
            enemy_anim_start(s, 0x04u);
        } else {
            if (tf & 0x01u) {
                dp_set_bits(s, OBJ_ATTR, 0x40u);
            }
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            enemy_anim_start(s, 0x08u);
        }
    }
    object_update_visibility(s);
}

void enemy_shot_bomb_been_bomb_state_floor_burn(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x0Cu);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) < 0x34u) {
        enemy_shot_bomb_been_bomb_explode(s);
        object_update_visibility(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        uint8_t st = (uint8_t)(mmx_dp_r8(s, 0x37u) + 1u);
        mmx_dp_w8(s, 0x37u, st);
        if (st >= 0x04u) {
            enemy_shot_bomb_been_bomb_explode(s);
            object_update_visibility(s);
            return;
        }
        enemy_anim_start(s, (uint8_t)(st + 0x04u));
        mmx_dp_w8(s, 0x38u, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC125u + st)));
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void enemy_shot_bomb_been_bomb_state_wall_burn(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x08u : 0xF8u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) < 0x34u) {
        enemy_shot_bomb_been_bomb_explode(s);
        object_update_visibility(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        uint8_t st = (uint8_t)(mmx_dp_r8(s, 0x37u) + 1u);
        mmx_dp_w8(s, 0x37u, st);
        if (st >= 0x04u) {
            enemy_shot_bomb_been_bomb_explode(s);
            object_update_visibility(s);
            return;
        }
        enemy_anim_start(s, (uint8_t)(st + 0x08u));
        mmx_dp_w8(s, 0x38u, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC125u + st)));
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void enemy_shot_bomb_been_bomb_state_fade(MmxState *s) {
    enemy_contact_damage(s);
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_shot_bomb_been_bomb(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_bomb_been_bomb_state_init(s); break;
        case 0x02u: enemy_shot_bomb_been_bomb_state_fall(s); break;
        case 0x04u: enemy_shot_bomb_been_bomb_state_floor_burn(s); break;
        case 0x06u: enemy_shot_bomb_been_bomb_state_wall_burn(s); break;
        case 0x08u: enemy_shot_bomb_been_bomb_state_fade(s); break;
        default: break;
    }
}

static void enemy_shot_amenhopper_bomb_check_dist(MmxState *s) {
    uint8_t dy = (uint8_t)(mmx_dp_r8(s, OBJ_Y_POS) - mmx_dp_r8(s, 0x38u));
    if (dy >= mmx_dp_r8(s, 0x37u)) {
        mmx_dp_w8(s, 0x37u, 0x00u);
    }
}

void enemy_shot_amenhopper_bomb_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x20u);
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x0Cu);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x27u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    enemy_anim_start(s, 0x06u);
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

void enemy_shot_amenhopper_bomb_state_fall(MmxState *s) {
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
    enemy_shot_amenhopper_bomb_check_dist(s);
}

void enemy_shot_amenhopper_bomb_state_sink(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((int16_t)mmx_dp_r16(s, OBJ_Y_SPEED) < (int16_t)0xFE00) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
    }
    enemy_shot_amenhopper_bomb_check_dist(s);
}

void enemy_shot_amenhopper_bomb_state_linger(MmxState *s) {
    dp_dec8(s, 0x37u);
}

void enemy_shot_amenhopper_bomb(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_amenhopper_bomb_state_init(s); break;
        case 0x02u: enemy_shot_amenhopper_bomb_state_fall(s); break;
        case 0x04u: enemy_shot_amenhopper_bomb_state_sink(s); break;
        case 0x06u: enemy_shot_amenhopper_bomb_state_linger(s); break;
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

static void enemy_shot_bee_blader_missile_tail(MmxState *s) {
    enemy_test_player_shots(s);
    enemy_contact_damage(s);
    if (!s->z) {
        object_spawn_effect_here(s);
        object_delete_clear_2c(s);
        return;
    }
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        object_spawn_effect_here(s);
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Au) - 1u);
    mmx_dp_w8(s, 0x3Au, t);
    if ((t & 1u) == 0u) {
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x10u);
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x01u);
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
        }
    }
}

void enemy_shot_bee_blader_missile_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x22u);
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, OBJ_TYPE, 0x0Du);
    mmx_dp_w8(s, 0x27u, 0x01u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, 0x26u, 0x01u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC141u);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, 0xEE87u) << 3));
        uint16_t vy = (uint16_t)(mmx_rom_r16(s, 0x06u, 0xEE89u) << 3);
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        s->a = (uint16_t)((vy & 0xFF00u) | 0x02u);
        object_anim_start(s);
        object_update_visibility(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC14Bu);
    mmx_dp_w16(s, OBJ_X_SPEED, 0xFE00u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x20u);
    mmx_dp_w8(s, 0x37u, 0x18u);
    mmx_dp_w8(s, 0x38u, 0x06u);
    mmx_dp_w8(s, 0x39u, 0x0Cu);
    s->a = 0xFE04u;
    object_anim_start(s);
    object_update_visibility(s);
}

void enemy_shot_bee_blader_missile_state_straight(MmxState *s) {
    object_apply_speed(s);
    enemy_contact_damage(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_STATE) + 2u));
        object_anim_advance(s);
    }
    object_update_visibility(s);
}

void enemy_shot_bee_blader_missile_state_hit(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_shot_bee_blader_missile_state_drop_aim(MmxState *s) {
    object_apply_accel_down_left(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
    mmx_dp_w8(s, 0x39u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x39u, 0x06u);
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        object_angle_to_player(s);
        uint8_t ang = get_a8(s);
        if (ang != 0x18u) {
            uint8_t d = (uint8_t)((ang - 0x08u) & 0x1Fu);
            mmx_dp_w8(s, OBJ_STATE, (d < 0x10u) ? 0x0Au : 0x0Cu);
        }
    }
    enemy_test_player_shots(s);
    enemy_shot_bee_blader_missile_tail(s);
}

void enemy_shot_bee_blader_missile_state_glide(MmxState *s) {
    object_apply_speed_x(s);
    enemy_shot_bee_blader_missile_tail(s);
}

void enemy_shot_bee_blader_missile_state_curve_ccw(MmxState *s) {
    if (mmx_dp_r8(s, 0x38u) != 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
        mmx_dp_w8(s, 0x39u, t);
        if (t == 0u) {
            dp_dec8(s, 0x38u);
            mmx_dp_w8(s, 0x39u, 0x06u);
            uint8_t ang = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
            mmx_dp_w8(s, 0x37u, ang);
            uint8_t idx = (uint8_t)(ang << 2);
            mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + idx)) << 1));
            uint16_t vy = (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + idx)) << 1);
            mmx_dp_w16(s, OBJ_Y_SPEED, vy);
            if (idx != 0x5Cu) {
                s->a = (uint16_t)((vy & 0xFF00u) | ((idx < 0x50u) ? 0x09u : 0x08u));
                object_anim_start(s);
            }
        }
    }
    object_apply_speed(s);
    enemy_shot_bee_blader_missile_tail(s);
}

void enemy_shot_bee_blader_missile_state_curve_cw(MmxState *s) {
    if (mmx_dp_r8(s, 0x38u) != 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
        mmx_dp_w8(s, 0x39u, t);
        if (t == 0u) {
            dp_dec8(s, 0x38u);
            mmx_dp_w8(s, 0x39u, 0x06u);
            uint8_t ang = (uint8_t)((mmx_dp_r8(s, 0x37u) + 1u) & 0x1Fu);
            mmx_dp_w8(s, 0x37u, ang);
            uint8_t idx = (uint8_t)(ang << 2);
            mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + idx)) << 1));
            uint16_t vy = (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + idx)) << 1);
            mmx_dp_w16(s, OBJ_Y_SPEED, vy);
            if (idx != 0x64u) {
                s->a = (uint16_t)((vy & 0xFF00u) | ((idx >= 0x74u) ? 0x06u : 0x05u));
                object_anim_start(s);
            }
        }
    }
    object_apply_speed(s);
    enemy_shot_bee_blader_missile_tail(s);
}

void enemy_shot_bee_blader_missile(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_bee_blader_missile_state_init(s); break;
        case 0x02u: enemy_shot_bee_blader_missile_state_straight(s); break;
        case 0x04u: enemy_shot_bee_blader_missile_state_hit(s); break;
        case 0x06u: enemy_shot_bee_blader_missile_state_drop_aim(s); break;
        case 0x08u: enemy_shot_bee_blader_missile_state_glide(s); break;
        case 0x0Au: enemy_shot_bee_blader_missile_state_curve_ccw(s); break;
        case 0x0Cu: enemy_shot_bee_blader_missile_state_curve_cw(s); break;
        default: break;
    }
}

void enemy_shot_gun_volt_missile_spawn_effect_dust(MmxState *s) {
    uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x37u) + 1u);
    mmx_dp_w8(s, 0x37u, c);
    if ((c & 0x03u) != 0u) {
        return;
    }
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x10u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x02u);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0008u));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 1u));
    }
}

void enemy_shot_gun_volt_missile_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_TYPE, 0x29u);
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_TYPE, 0x0Eu);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        enemy_anim_start(s, 0x06u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFC00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC00u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC163u);
    } else {
        enemy_anim_start(s, 0x05u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x0Cu);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFE00u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC15Fu);
    }
    mmx_dp_w8(s, 0x27u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    object_update_visibility(s);
}

void enemy_shot_gun_volt_missile_state_fall(MmxState *s) {
    object_apply_accel_down_left(s);
    enemy_test_player_shots(s);
    enemy_contact_damage(s);
    if (!s->z) {
        object_spawn_effect_here(s);
        object_delete_clear_2c(s);
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_clear_2c(s);
        return;
    }
    enemy_shot_gun_volt_missile_spawn_effect_dust(s);
    object_update_visibility(s);
}

void enemy_shot_gun_volt_missile_state_slide(MmxState *s) {
    object_anim_advance(s);
    object_apply_speed(s);
    enemy_contact_damage(s);
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        object_collide_terrain(s);
        if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        }
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_shot_gun_volt_missile(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_gun_volt_missile_state_init(s); break;
        case 0x02u: enemy_shot_gun_volt_missile_state_fall(s); break;
        case 0x04u: enemy_shot_gun_volt_missile_state_slide(s); break;
        default: break;
    }
}

void enemy_shot_anglerge_torpedo_shift_left_13_up_12(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0013u));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0012u));
}

void enemy_shot_anglerge_torpedo_shift_left_11_down_11(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0011u));
    dp_add16(s, OBJ_Y_POS, 0x0011u);
}

void enemy_shot_anglerge_torpedo_shift_left_06_down_0d(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0006u));
    dp_add16(s, OBJ_Y_POS, 0x000Du);
}

void enemy_shot_anglerge_torpedo_shift_left_06_up_0e(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0006u));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x000Eu));
}

void enemy_shot_anglerge_torpedo_shift_left_13_up_14(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0013u));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0014u));
}

void enemy_shot_anglerge_torpedo_shift_left_16_down_16(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0016u));
    dp_add16(s, OBJ_Y_POS, 0x0016u);
}

void enemy_shot_anglerge_torpedo_shift_left_0e_up_15(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x000Eu));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0015u));
}

void enemy_shot_anglerge_torpedo_set_hitbox(MmxState *s) {
    switch (mmx_dp_r8(s, 0x39u)) {
        case 0x00u: mmx_dp_w16(s, OBJ_HITBOX, 0xC19Au); break;
        case 0x01u: mmx_dp_w16(s, OBJ_HITBOX, 0xC19Fu); break;
        case 0x02u: mmx_dp_w16(s, OBJ_HITBOX, 0xC1A4u); break;
        case 0x03u: mmx_dp_w16(s, OBJ_HITBOX, 0xC1A9u); break;
        case 0x06u: mmx_dp_w16(s, OBJ_HITBOX, 0xC1AEu); break;
        default: break;
    }
}

void enemy_shot_anglerge_torpedo_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x04u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 49u));
    uint8_t attr = (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 49u) | 0x30u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x3Fu, (uint8_t)(attr & 0x0Eu));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, 0x3Eu, 0x00u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0xFC80u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFC80u);
    mmx_dp_w8(s, OBJ_ANIM, 0x33u);
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    if (p == 0x01u || p == 0x03u) {
        mmx_dp_w16(s, OBJ_HITBOX, 0xC16Du);
        mmx_dp_w8(s, 0x39u, 0x08u);
        s->a = 0xC101u;
    } else {
        mmx_dp_w16(s, OBJ_HITBOX, 0xC172u);
        mmx_dp_w8(s, 0x39u, 0x07u);
        s->a = 0xC100u;
    }
    object_anim_start(s);
}

void enemy_shot_anglerge_torpedo_sub_path_0(MmxState *s) {
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    uint8_t v = 0x18u;
    if (p == 0x00u) v = 0x0Cu;
    else if (p == 0x01u) v = 0x00u;
    else if (p == 0x02u) v = 0x32u;
    mmx_dp_w8(s, 0x37u, v);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
}

void enemy_shot_anglerge_torpedo_sub_path_1(MmxState *s) {
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    uint8_t v = 0x64u;
    if (p == 0x00u) v = 0x58u;
    else if (p == 0x01u) v = 0x4Cu;
    else if (p == 0x02u) v = 0x6Eu;
    mmx_dp_w8(s, 0x37u, v);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
}

void enemy_shot_anglerge_torpedo_sub_path_2(MmxState *s) {
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    uint8_t v = 0x8Cu;
    if (p == 0x00u) v = 0x82u;
    else if (p == 0x01u) v = 0x78u;
    else if (p == 0x02u) v = 0xAEu;
    mmx_dp_w8(s, 0x37u, v);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
}

void enemy_shot_anglerge_torpedo_sub_path_3(MmxState *s) {
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    uint8_t v = 0xE4u;
    if (p == 0x00u) v = 0xDAu;
    else if (p == 0x01u) v = 0xD0u;
    else if (p == 0x02u) v = 0xF0u;
    mmx_dp_w8(s, 0x37u, v);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
}

void enemy_shot_anglerge_torpedo_sub_load_step(MmxState *s) {
    uint8_t idx = mmx_dp_r8(s, 0x37u);
    mmx_dp_w8(s, 0x38u, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC1B3u + idx)));
    uint8_t prev = mmx_dp_r8(s, 0x39u);
    mmx_dp_w8(s, 0x03u, prev);
    uint8_t dir = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC1B3u + (uint8_t)(idx + 1u)));
    mmx_dp_w8(s, 0x39u, dir);
    if (dir == 0x00u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0380u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        if (prev == 0x03u) enemy_shot_anglerge_torpedo_shift_left_13_up_12(s);
        else if (prev == 0x02u) enemy_shot_anglerge_torpedo_shift_left_11_down_11(s);
        else if (prev == 0x07u) enemy_shot_anglerge_torpedo_shift_left_06_down_0d(s);
        else if (prev == 0x08u) enemy_shot_anglerge_torpedo_shift_left_06_up_0e(s);
        enemy_anim_start(s, 0x09u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC181u);
    } else if (dir == 0x01u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFC80u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        if (prev == 0x02u) enemy_shot_anglerge_torpedo_shift_left_11_down_11(s);
        else if (prev == 0x03u) enemy_shot_anglerge_torpedo_shift_left_13_up_14(s);
        else if (prev == 0x07u) enemy_shot_anglerge_torpedo_shift_left_06_down_0d(s);
        else if (prev == 0x08u) enemy_shot_anglerge_torpedo_shift_left_06_up_0e(s);
        enemy_anim_start(s, 0x0Bu);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC186u);
    } else if (dir == 0x02u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC80u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        if (prev == 0x00u) enemy_shot_anglerge_torpedo_shift_left_11_down_11(s);
        else if (prev == 0x01u) enemy_shot_anglerge_torpedo_shift_left_16_down_16(s);
        enemy_anim_start(s, 0x0Cu);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC18Bu);
    } else if (dir == 0x03u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC80u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        if (prev == 0x00u || prev == 0x01u) enemy_shot_anglerge_torpedo_shift_left_0e_up_15(s);
        enemy_anim_start(s, 0x0Au);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC190u);
    } else {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC80u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, 0x39u, prev);
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
}

void enemy_shot_anglerge_torpedo_sub_move(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x80u) {
        enemy_shot_anglerge_torpedo_set_hitbox(s);
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
        mmx_dp_w8(s, 0x38u, t);
        if (t == 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
            mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) + 2u));
        } else {
            object_apply_speed(s);
        }
    } else {
        object_anim_advance(s);
    }
}

void enemy_shot_anglerge_torpedo_sub_turn(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x80u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        mmx_dp_w16(s, OBJ_HITBOX, (p == 0x01u || p == 0x03u) ? 0xC177u : 0xC17Cu);
        return;
    }
    object_anim_advance(s);
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
}

void enemy_shot_anglerge_torpedo_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_shot_anglerge_torpedo_sub_path_0(s); break;
        case 0x02u: enemy_shot_anglerge_torpedo_sub_path_1(s); break;
        case 0x04u: enemy_shot_anglerge_torpedo_sub_path_2(s); break;
        case 0x06u: enemy_shot_anglerge_torpedo_sub_path_3(s); break;
        case 0x08u: enemy_shot_anglerge_torpedo_sub_load_step(s); break;
        case 0x0Au: enemy_shot_anglerge_torpedo_sub_move(s); break;
        case 0x0Cu: enemy_shot_anglerge_torpedo_sub_turn(s); break;
        default: break;
    }
}

void enemy_shot_anglerge_torpedo_sub_split(MmxState *s) {
    mmx_dp_w16(s, 0x3Au, mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w16(s, 0x3Cu, mmx_dp_r16(s, OBJ_Y_POS));
    uint8_t d = mmx_dp_r8(s, 0x39u);
    if (d == 0x00u) enemy_shot_anglerge_torpedo_shift_left_0e_up_15(s);
    else if (d == 0x01u || d == 0x02u) enemy_shot_anglerge_torpedo_shift_left_16_down_16(s);
    else if (d == 0x03u) enemy_shot_anglerge_torpedo_shift_left_13_up_14(s);
    object_spawn_effect_here(s);
    enemy_drop(s, 0x01u);
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x3Au));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_dp_r16(s, 0x3Cu));
    object_delete_clear_2c(s);
}

void enemy_shot_anglerge_torpedo(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_anglerge_torpedo_state_init(s); break;
        case 0x02u: enemy_shot_anglerge_torpedo_state_active(s); break;
        case 0x04u: enemy_shot_anglerge_torpedo_sub_split(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, 0x27u) != 0u) {
        enemy_test_player_shots(s);
        if (!s->z) {
            if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
                mmx_dp_w8(s, 0x38u, 0x00u);
                mmx_dp_w8(s, OBJ_STATE, 0x04u);
            } else {
                mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xF1u));
            }
        } else {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x3Fu)));
            enemy_contact_damage(s);
        }
    }
    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_unused_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 61u));
    mmx_dp_w8(s, OBJ_ANIM, 0x3Eu);
    mmx_dp_w8(s, 0x10u, 0x3Du);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xB0F5u);
    mmx_dp_w8(s, 0x37u, 0x78u);
}

void enemy_shot_unused_state_active(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, 0x37u, 0x01u);
    }
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u || mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        enemy_anim_start(s, 0x02u);
        mmx_dp_w8(s, 0x37u, 0xFEu);
    }
}

void enemy_shot_unused_state_fade(MmxState *s) {
    dp_dec8(s, 0x37u);
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_unused(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_unused_state_init(s); break;
        case 0x02u: enemy_shot_unused_state_active(s); break;
        case 0x04u: enemy_shot_unused_state_fade(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    if (mmx_dp_r8(s, 0x37u) & 1u) {
        object_queue_sprite_tiles(s);
        object_update_visibility_wide(s);
    }
}
