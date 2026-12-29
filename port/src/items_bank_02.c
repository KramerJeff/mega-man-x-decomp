#include "mmx_routines.h"

void item_falling_road_spawn_effect_crumble_dust(MmxState *s) {
    uint8_t attr = (uint8_t)(s->y & 0xFFu);
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x22u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0x03u);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), attr);
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->m8 = true;
    s->x8 = true;
}

void item_falling_road_spawn_effect_falling_road_piece(MmxState *s) {
    for (int32_t y = 8; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x24u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), (uint8_t)y);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->m8 = true;
    s->x8 = true;
}

void item_falling_road_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 35u) & 0xFEu));
    mmx_dp_w8(s, OBJ_ANIM, 0x27u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x27u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x7Fu);
    mmx_dp_w8(s, 0x2Cu, 0u);
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    mmx_dp_w16(s, OBJ_X_POS, mmx_rom_r16(s, 0x86u, (uint16_t)(0xDA31u + p)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_rom_r16(s, 0x86u, (uint16_t)(0xDA35u + p)));
    mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDA27u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x38u);
    mmx_dp_w8(s, OBJ_X_SPEED, 0u);
    mmx_dp_w8(s, 0x28u, 0x18u);
    s->a = 0xDA00u;
    object_anim_start(s);
}

void item_falling_road_state_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x28u) - 1u);
    mmx_dp_w8(s, 0x28u, t);
    if (t == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_wram_w16(s, 0x002Cu, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0080u));
    mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0028u));
    s->a = (uint16_t)(s->a & 0xFF00u);
    tile_patch_apply_at(s);
    if ((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + 2u));
        mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x04u));
        dp_inc8(s, 0x2Cu);
    }
    object_update_visibility_wide(s);
}

void item_falling_road_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    if (((uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - 0xFB00u) & 0x8000u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFB00u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0u);
    }
    object_platform_collide_player(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u) {
        set_a8(s, 0x30u);
        s->x = 0x03u;
        s->y = 0x01u;
        camera_shake_y_start_at(s);
        mmx_wram_w16(s, 0x002Cu, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0070u));
        mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0018u));
        mmx_wram_w8(s, WRAM_SCRATCH + 1u, 0x01u);
        mmx_wram_w8(s, WRAM_SCRATCH, 0u);
        trigger_tile_patch_spawn_long(s);
        set_a8(s, 0x25u);
        apu_queue_sound_long(s);
        s->y = 0x00u;
        item_falling_road_spawn_effect_crumble_dust(s);
        s->y = 0x40u;
        item_falling_road_spawn_effect_crumble_dust(s);
        item_falling_road_spawn_effect_falling_road_piece(s);
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility_wide(s);
}

void item_falling_road(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_falling_road_state_init(s); break;
        case 2u: item_falling_road_state_wait(s); break;
        case 4u: item_falling_road_state_fall(s); break;
        default: break;
    }
}

void item_collapsing_road_test_player_landed(MmxState *s) {
    s->x8 = false;
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (s->c && (mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u) != 0u) {
        if ((mmx_wram_r16(s, WRAM_SCRATCH + 2u) & 0x8000u) != 0u) {
            uint16_t dx = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS));
            if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) < mmx_dp_r16(s, OBJ_X_POS)) {
                dx = (uint16_t)(0u - dx);
            }
            if (dx < 0x0010u) {
                mmx_dp_w16(s, OBJ_X_SPEED, 0u);
                mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
                mmx_dp_w8(s, OBJ_X_ACCEL, 0x30u);
                mmx_dp_w8(s, 0x2Fu, 0x1Eu);
                set_a8(s, 0x22u);
                apu_queue_sound_at_object_long(s);
            }
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void item_collapsing_road_spawn_effect_crumble_dust(MmxState *s) {
    uint8_t idx = (uint8_t)(s->y & 0xFFu);
    mmx_wram_w8(s, WRAM_SCRATCH, mmx_rom_r8(s, 0x86u, (uint16_t)(0xDA4Au + idx)));
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x22u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0x02u);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_wram_r8(s, WRAM_SCRATCH));
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->m8 = true;
    s->x8 = true;
}

void item_collapsing_road_spawn_fragments(MmxState *s) {
    uint8_t idx = (uint8_t)(s->y & 0xFFu);
    uint8_t flags = mmx_rom_r8(s, 0x86u, (uint16_t)(0xDA4Au + idx));
    mmx_dp_w16(s, OBJ_PROBE_X, ((flags & 0x40u) != 0u) ? 0x0010u : 0xFFF0u);
    mmx_dp_w16(s, OBJ_WALL_TILE, 0xFFF0u);
    prng_next(s);
    uint16_t tbl = (uint16_t)(((s->a & 0x0007u) << 3) + 0xDA5Fu);
    mmx_dp_w16(s, 0x26u, tbl);
    for (int32_t y = 7; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x23u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), mmx_rom_r8(s, 0x86u, (uint16_t)(tbl + (uint16_t)y)));
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, (uint16_t)(x + 0x18u), mmx_dp_r8(s, 0x18u));
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + mmx_dp_r16(s, OBJ_PROBE_X)));
        uint16_t dy = mmx_dp_r16(s, OBJ_WALL_TILE);
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + dy));
        mmx_dp_w16(s, OBJ_WALL_TILE, (uint16_t)(dy + 4u));
    }
    s->m8 = true;
    s->x8 = true;
    mmx_dp_w8(s, 0x19u, 0u);
}

static void item_collapsing_road_trigger_on_land(MmxState *s) {
    item_collapsing_road_test_player_landed(s);
    if (mmx_dp_r8(s, 0x2Fu) != 0u) {
        mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
        mmx_dp_w8(s, OBJ_PROBE_X, 0x20u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) >= 0x34u) {
            s->y = 0x02u;
            item_collapsing_road_spawn_effect_crumble_dust(s);
            s->y = 0x02u;
            item_collapsing_road_spawn_fragments(s);
        }
        mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
        mmx_dp_w8(s, OBJ_PROBE_X, 0xE0u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) >= 0x34u) {
            s->y = 0x00u;
            item_collapsing_road_spawn_effect_crumble_dust(s);
            s->y = 0x00u;
            item_collapsing_road_spawn_fragments(s);
        }
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

static void item_collapsing_road_enter_fall(MmxState *s) {
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_STATE) + 2u));
    object_test_hitbox_overlap(s);
    if (s->c) {
        uint8_t f = (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u);
        mmx_dp_w8(s, 0x2Cu, f);
        mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | f));
    }
}

void item_collapsing_road_state_init(MmxState *s) {
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    mmx_dp_w8(s, OBJ_STATE, mmx_rom_r8(s, 0x86u, (uint16_t)(0xDA44u + p)));
    mmx_dp_w8(s, 0x2Fu, 0u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 53u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 53u));
    mmx_dp_w8(s, OBJ_ANIM, 0x37u);
    mmx_dp_w8(s, 0x2Cu, 0u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDA55u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
    mmx_dp_w8(s, OBJ_X_SPEED, 0u);
}

void item_collapsing_road_state_fall_trigger(MmxState *s) {
    if (mmx_dp_r8(s, 0x2Fu) != 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x2Fu) - 1u);
        mmx_dp_w8(s, 0x2Fu, t);
        if (t != 0u) {
            return;
        }
        mmx_wram_w16(s, 0x002Cu, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0020u));
        mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0020u));
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        s->a = mmx_rom_r16(s, 0x86u, (uint16_t)(0xDA39u + p));
        tile_patch_apply_at(s);
        object_update_visibility(s);
        mmx_dp_w8(s, OBJ_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_STATE) + 2u));
        s->y = p;
        item_collapsing_road_spawn_fragments(s);
        object_test_hitbox_overlap(s);
        if (s->c) {
            uint16_t f = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x0004u);
            mmx_dp_w16(s, 0x2Cu, f);
            mmx_wram_w16(s, WRAM_PLAYER_CONTACT_FLAGS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_CONTACT_FLAGS) | f));
        }
        return;
    }
    item_collapsing_road_test_player_landed(s);
    if (mmx_dp_r8(s, 0x2Fu) != 0u) {
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        s->y = p;
        item_collapsing_road_spawn_effect_crumble_dust(s);
        s->y = p;
        item_collapsing_road_spawn_fragments(s);
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void item_collapsing_road_state_platform_fall(MmxState *s) {
    object_apply_accel_down(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDA55u);
    object_platform_collide_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDA5Au);
    object_mark_player_contact(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
}

void item_collapsing_road_state_probe_walls(MmxState *s) {
    if (mmx_dp_r8(s, 0x2Fu) == 0u) {
        mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
        mmx_dp_w8(s, OBJ_PROBE_X, 0x20u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) >= 0x34u) {
            item_collapsing_road_trigger_on_land(s);
            return;
        }
        mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
        mmx_dp_w8(s, OBJ_PROBE_X, 0xE0u);
        object_probe_tile_long(s);
        if ((s->a & 0xFFu) >= 0x34u) {
            item_collapsing_road_trigger_on_land(s);
            return;
        }
        item_collapsing_road_enter_fall(s);
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_X, 0u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) < 0x34u) {
        item_collapsing_road_enter_fall(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x2Fu) - 1u);
    mmx_dp_w8(s, 0x2Fu, t);
    if (t != 0u) {
        object_test_out_of_range(s);
        if (s->c) {
            object_delete(s);
        }
        return;
    }
    mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x20u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        s->y = 0x02u;
        item_collapsing_road_spawn_fragments(s);
        dp_set_bits(s, OBJ_X_ACCEL, 0x01u);
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0xE0u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        s->y = 0x00u;
        item_collapsing_road_spawn_fragments(s);
        dp_set_bits(s, OBJ_X_ACCEL, 0x04u);
    }
    mmx_wram_w16(s, 0x002Cu, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0040u));
    mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0022u));
    uint8_t patch = mmx_rom_r8(s, 0x86u, (uint16_t)(0xDA3Cu + mmx_dp_r8(s, OBJ_X_ACCEL)));
    s->a = (uint16_t)((s->a & 0xFF00u) | patch);
    tile_patch_apply_at(s);
    item_collapsing_road_enter_fall(s);
}

void item_collapsing_road_state_move_a(MmxState *s) {
    if (mmx_dp_r8(s, 0x2Fu) == 0u) {
        item_collapsing_road_trigger_on_land(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x2Fu) - 1u);
    mmx_dp_w8(s, 0x2Fu, t);
    if (t != 0u) {
        object_test_out_of_range(s);
        if (s->c) {
            object_delete(s);
        }
        return;
    }
    s->y = 0x02u;
    item_collapsing_road_spawn_fragments(s);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0xE0u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        s->y = 0x00u;
        item_collapsing_road_spawn_fragments(s);
        dp_set_bits(s, OBJ_X_ACCEL, 0x02u);
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0xC0u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        dp_set_bits(s, OBJ_X_ACCEL, 0x04u);
    }
    mmx_wram_w16(s, 0x002Cu, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0060u));
    mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0022u));
    uint8_t patch = mmx_rom_r8(s, 0x86u, (uint16_t)(0xDA3Cu + mmx_dp_r8(s, OBJ_X_ACCEL)));
    s->a = (uint16_t)((s->a & 0xFF00u) | patch);
    tile_patch_apply_at(s);
    item_collapsing_road_enter_fall(s);
}

void item_collapsing_road_state_move_b(MmxState *s) {
    if (mmx_dp_r8(s, 0x2Fu) == 0u) {
        item_collapsing_road_trigger_on_land(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x2Fu) - 1u);
    mmx_dp_w8(s, 0x2Fu, t);
    if (t != 0u) {
        object_test_out_of_range(s);
        if (s->c) {
            object_delete(s);
        }
        return;
    }
    s->y = 0x00u;
    item_collapsing_road_spawn_fragments(s);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x20u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        s->y = 0x02u;
        item_collapsing_road_spawn_fragments(s);
        dp_set_bits(s, OBJ_X_ACCEL, 0x02u);
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x40u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        dp_set_bits(s, OBJ_X_ACCEL, 0x01u);
    }
    mmx_wram_w16(s, 0x002Cu, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0020u));
    mmx_wram_w16(s, 0x002Eu, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0022u));
    uint8_t patch = mmx_rom_r8(s, 0x86u, (uint16_t)(0xDA3Cu + mmx_dp_r8(s, OBJ_X_ACCEL)));
    s->a = (uint16_t)((s->a & 0xFF00u) | patch);
    tile_patch_apply_at(s);
    item_collapsing_road_enter_fall(s);
}

void item_collapsing_road(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: item_collapsing_road_state_init(s); break;
        case 0x02u: item_collapsing_road_state_fall_trigger(s); break;
        case 0x04u:
        case 0x08u:
        case 0x0Cu:
        case 0x10u: item_collapsing_road_state_platform_fall(s); break;
        case 0x06u: item_collapsing_road_state_probe_walls(s); break;
        case 0x0Au: item_collapsing_road_state_move_a(s); break;
        case 0x0Eu: item_collapsing_road_state_move_b(s); break;
        default: break;
    }
}

void item_anglerge_lure_state_follow(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 49u));
    uint16_t boss = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint16_t)(boss + 0x27u)) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    } else {
        uint8_t desired = 0x04u;
        if (mmx_wram_r8(s, (uint16_t)(boss + 0x01u)) == 0x02u && mmx_wram_r8(s, (uint16_t)(boss + 0x02u)) == 0x02u) {
            desired = (mmx_wram_r16(s, (uint16_t)(boss + 0x1Au)) >= 0xFF00u) ? 0x06u : 0x05u;
        }
        if (desired != mmx_dp_r8(s, OBJ_PROBE_X)) {
            mmx_dp_w8(s, OBJ_PROBE_X, desired);
            s->a = (uint16_t)((s->a & 0xFF00u) | desired);
            object_anim_start(s);
        }
        if ((mmx_wram_r8(s, (uint16_t)(boss + 0x2Au)) & 0x80u) != 0u) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
        }
        mmx_dp_w8(s, OBJ_PROBE_Y, mmx_dp_r8(s, 0x30u));
        mmx_dp_w8(s, 0x30u, 0u);
        if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) == 0u) {
            enemy_test_player_shots(s);
            if (!s->z) {
                if (s->n) {
                    mmx_dp_w8(s, OBJ_STATE, 0x04u);
                    mmx_wram_w8(s, (uint16_t)(boss + 0x29u), 0u);
                } else {
                    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x0Eu));
                }
            }
        }
        mmx_dp_w8(s, 0x30u, mmx_dp_r8(s, OBJ_PROBE_Y));
    }
    enemy_contact_damage(s);
    object_anim_advance(s);
    object_update_visibility(s);
}

void item_anglerge_lure_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, 0x27u, 0x06u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDA9Fu);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 49u));
    mmx_dp_w8(s, OBJ_ANIM, 0x33u);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x04u);
    s->a = 0xDA04u;
    object_anim_start(s);
    item_anglerge_lure_state_follow(s);
}

void item_anglerge_lure_state_fall(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 1u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFF00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 49u));
        object_test_out_of_range(s);
        if (!s->c) {
            object_spawn_effect_here(s);
        }
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
        return;
    }
    object_apply_accel_down_left(s);
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_LOADING) & 0x01u) == 0u) {
        object_update_visibility(s);
    }
}

void item_anglerge_lure(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_anglerge_lure_state_init(s); break;
        case 2u: item_anglerge_lure_state_follow(s); break;
        case 4u: item_anglerge_lure_state_fall(s); break;
        default: break;
    }
}

void item_cruiziler_ship_background_set_screen_layers(MmxState *s) {
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x13u);
}

void item_cruiziler_ship_background_hide_bg2(MmxState *s) {
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, (uint8_t)(mmx_wram_r8(s, WRAM_MAIN_SCREEN_LAYERS) & ~0x02u));
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, (uint8_t)(mmx_wram_r8(s, WRAM_SUB_SCREEN_LAYERS) & ~0x02u));
}

static void item_cruiziler_ship_background_set_enemy_flag(MmxState *s, uint8_t v) {
    uint16_t slot = mmx_dp_r16(s, 0x1Au);
    if (v != 0u) {
        if (slot != 0u) {
            mmx_wram_w8(s, (uint16_t)(slot + 0x10u), 0x01u);
        }
    } else {
        mmx_wram_w8(s, (uint16_t)(slot + 0x10u), 0u);
    }
}

void item_cruiziler_ship_background_pick_section(MmxState *s) {
    mmx_dp_w8(s, 0x10u, mmx_dp_r8(s, OBJ_ANIM_FLAGS));
    uint8_t sec = 0x02u;
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if (px >= 0x1400u) {
        sec = 0x04u;
        if (px >= 0x1710u) {
            sec = 0x06u;
        }
    }
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, sec);
    if (sec != mmx_dp_r8(s, 0x10u)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, sec);
        mmx_dp_w8(s, 0x03u, 0u);
    }
}

void item_cruiziler_ship_background_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w16(s, 0x1Au, 0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, 0x02u);
    mmx_dp_w8(s, 0x10u, 0x02u);
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x28u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0u);
        mmx_dp_w16(s, 0x1Au, x);
    }
    s->x8 = true;
}

void item_cruiziler_ship_background_slide_setup(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    item_cruiziler_ship_background_hide_bg2(s);
    bg2_scroll_stop_long(s);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0A08u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, 0x0098u);
    item_cruiziler_ship_background_set_enemy_flag(s, 1u);
}

void item_cruiziler_ship_background_slide_start(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x04u);
    wram_inc8(s, 0x1E88u);
    mmx_wram_w8(s, 0x1E9Au, 0u);
    bg2_scroll_slide_in_long(s);
    item_cruiziler_ship_background_set_enemy_flag(s, 0u);
}

void item_cruiziler_ship_background_slide_wait_1(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x06u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, (uint16_t)(mmx_wram_r16(s, WRAM_BG2_CAMERA_X) + 0x0100u));
    bg2_scroll_slide_in_long(s);
}

void item_cruiziler_ship_background_slide_wait_2(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BG2_SLIDE_ACTIVE) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x08u);
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, (uint16_t)(mmx_wram_r16(s, WRAM_BG2_CAMERA_X) + 0xFF00u));
}

void item_cruiziler_ship_background_slide_stop(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x0Au);
    bg2_scroll_stop_long(s);
    mmx_wram_w8(s, 0x1E88u, 0x01u);
    item_cruiziler_ship_background_set_enemy_flag(s, 1u);
}

void item_cruiziler_ship_background_slide_reset(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, (uint8_t)(mmx_wram_r8(s, WRAM_MAIN_SCREEN_LAYERS) | 0x02u));
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, (uint8_t)(mmx_wram_r8(s, WRAM_SUB_SCREEN_LAYERS) | 0x02u));
}

void item_cruiziler_ship_background_sub_slide_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: item_cruiziler_ship_background_slide_setup(s); break;
        case 0x02u: item_cruiziler_ship_background_slide_start(s); break;
        case 0x04u: item_cruiziler_ship_background_slide_wait_1(s); break;
        case 0x06u: item_cruiziler_ship_background_slide_wait_2(s); break;
        case 0x08u: item_cruiziler_ship_background_slide_stop(s); break;
        case 0x0Au: item_cruiziler_ship_background_slide_reset(s); break;
        default: break;
    }
}

void item_cruiziler_ship_background_sub_nop(MmxState *s) {
    (void)s;
}

void item_cruiziler_ship_background_sub_hide_a(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, 0x0Eu);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x12u);
        mmx_wram_w8(s, 0x1E88u, 0x01u);
        mmx_wram_w8(s, 0x1E9Au, 0u);
        item_cruiziler_ship_background_hide_bg2(s);
        item_cruiziler_ship_background_set_enemy_flag(s, 0u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_SPRITE_LIST) - 1u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, t);
    if (t == 0u) {
        item_cruiziler_ship_background_set_screen_layers(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0u);
    }
}

void item_cruiziler_ship_background_sub_hide_b(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, 0x0Eu);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x12u);
        mmx_wram_w8(s, 0x1E88u, 0x01u);
        mmx_wram_w8(s, 0x1E9Au, 0u);
        item_cruiziler_ship_background_hide_bg2(s);
        item_cruiziler_ship_background_set_enemy_flag(s, 0u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, OBJ_SPRITE_LIST) - 1u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, t);
    if (t == 0u) {
        item_cruiziler_ship_background_set_screen_layers(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0u);
    }
}

void item_cruiziler_ship_background_state_active(MmxState *s) {
    item_cruiziler_ship_background_pick_section(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: item_cruiziler_ship_background_sub_nop(s); break;
        case 2u: item_cruiziler_ship_background_sub_hide_a(s); break;
        case 4u: item_cruiziler_ship_background_sub_slide_dispatch(s); break;
        case 6u: item_cruiziler_ship_background_sub_hide_b(s); break;
        default: break;
    }
}

void item_cruiziler_ship_background_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void item_cruiziler_ship_background(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: item_cruiziler_ship_background_state_init(s); break;
        case 2u: item_cruiziler_ship_background_state_active(s); break;
        case 4u: item_cruiziler_ship_background_state_delete(s); break;
        default: break;
    }
}
