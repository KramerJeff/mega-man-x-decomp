#include "mmx_enemy.h"

static void enemy_mine_cart_break_wall_blocks(MmxState *s) {
    uint16_t dy = 0x0010u;
    mmx_dp_w16(s, 0x39u, dy);
    for (;;) {
        uint16_t dx = ((mmx_dp_r16(s, OBJ_X_SPEED) & 0x8000u) == 0u) ? 0x001Bu : 0xFFE5u;
        mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(dy + mmx_dp_r16(s, OBJ_Y_POS)));
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, 0x0000u);
        block_map_write_long(s);
        bg1_draw_block_long(s);
        dy = (uint16_t)(dy + 0xFFF0u);
        mmx_dp_w16(s, 0x39u, dy);
        if (dy == 0xFFE0u) {
            break;
        }
    }
}

void enemy_mine_cart(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_mine_cart_state_init(s); break;
    case 0x02u: enemy_mine_cart_state_active(s); break;
    case 0x04u: enemy_mine_cart_state_finish(s); break;
    default: break;
    }
}

void enemy_mine_cart_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x33u, 0x40u);
    mmx_dp_w8(s, 0x27u, 0x40u);
    mmx_dp_w8(s, 0x30u, 0x40u);
    mmx_dp_w8(s, 0x34u, 0x00u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, OBJ_X_SUB, 0x00u);
    mmx_dp_w8(s, OBJ_Y_SUB, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCE43u);
    s->a = 0xCE00u;
    object_anim_start(s);
}

void enemy_mine_cart_state_active(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    mmx_dp_w8(s, 0x38u, mmx_dp_r8(s, 0x2Cu));
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | mmx_dp_r8(s, 0x33u)));
    enemy_mine_cart_record_y(s);
    object_solid_push_player(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_mine_cart_sub_wait(s); break;
    case 0x02u: enemy_mine_cart_sub_aim(s); break;
    case 0x04u: enemy_mine_cart_sub_slide_wall(s); break;
    case 0x06u: enemy_mine_cart_sub_impact(s); break;
    case 0x08u: enemy_mine_cart_sub_nop(s); break;
    default: break;
    }
    object_collide_terrain(s);
    mmx_wram_w8(s, 0x0C26u, (uint8_t)(mmx_wram_r8(s, 0x0C26u) & (uint8_t)~0x20u));
    uint8_t c2 = mmx_dp_r8(s, 0x2Cu);
    if ((c2 & 0x01u) != 0u) {
        if (c2 == mmx_dp_r8(s, 0x38u)) {
            mmx_wram_w16(s, 0x0C21u, mmx_dp_r16(s, OBJ_X_SPEED));
            uint16_t dx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_dp_r16(s, OBJ_PREV_X));
            mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(dx + mmx_wram_r16(s, WRAM_PLAYER_X_POS)));
        }
        uint16_t dy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_dp_r16(s, OBJ_PREV_Y));
        mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(dy + mmx_wram_r16(s, WRAM_PLAYER_Y_POS)));
        if ((mmx_wram_r8(s, 0x1F9Du) & 0x80u) != 0u) {
            mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS,
                (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x0Cu));
        }
        mmx_wram_w8(s, 0x0C26u, (uint8_t)(mmx_wram_r8(s, 0x0C26u) | 0x20u));
        mmx_wram_w8(s, 0x0BC1u, (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u));
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xCE4Du);
    enemy_contact_damage(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCE51u);
    enemy_contact_damage(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCE43u);
    object_update_visibility(s);
}

void enemy_mine_cart_sub_wait(MmxState *s) {
    if ((mmx_dp_r8(s, 0x2Cu) & 0x01u) == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    uint16_t spd = ((mmx_dp_r8(s, 0x33u) & 0x40u) != 0u) ? 0x0100u : 0xFF00u;
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
    enemy_mine_cart_spawn_shot(s);
}

void enemy_mine_cart_sub_aim(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
        mmx_dp_w8(s, 0x34u, 0x00u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        return;
    }
    mmx_dp_w8(s, 0x36u, mmx_dp_r8(s, 0x35u));
    enemy_mine_cart_collide_wall(s);
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) == 0u) {
        enemy_sound(s, 0x37u);
    }
    if (mmx_dp_r8(s, 0x34u) != 0u) {
        object_floor_slope_class(s);
        if ((s->a & 0xFFu) == 0x04u) {
            uint8_t idx = (uint8_t)((mmx_dp_r8(s, 0x37u) + 2u) & 0x0Fu);
            uint16_t hist_y = (uint16_t)(s->wram[0x1D000u + idx] |
                ((uint16_t)s->wram[0x1D001u + idx] << 8));
            uint16_t dy = (uint16_t)(hist_y - mmx_dp_r16(s, OBJ_Y_POS));
            if ((dy & 0x8000u) != 0u) {
                dy = 0x0000u;
            }
            uint16_t swapped = (uint16_t)((dy >> 8) | (dy << 8));
            mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(swapped >> 3));
            mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
            mmx_dp_w8(s, OBJ_GRAVITY, 0x0Du);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            mmx_dp_w8(s, 0x35u, 0xFFu);
            mmx_dp_w8(s, 0x2Fu, 0xFFu);
            return;
        }
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x35u, 0xFFu);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x0Du);
        mmx_dp_w8(s, 0x2Fu, 0x0Du);
        return;
    }
    object_floor_slope_index(s);
    uint8_t si = get_a8(s);
    mmx_dp_w8(s, 0x35u, si);
    if (si != mmx_dp_r8(s, 0x36u)) {
        uint8_t off = (uint8_t)(si << 1);
        mmx_dp_w8(s, OBJ_X_ACCEL, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCE55u + off)));
        mmx_dp_w8(s, 0x34u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCE56u + off)));
    }
    uint8_t mode = (uint8_t)((mmx_dp_r8(s, 0x33u) | mmx_dp_r8(s, 0x34u)) >> 4);
    switch (mode) {
    case 0x00u: enemy_mine_cart_sub_fall_left(s); break;
    case 0x02u: enemy_mine_cart_sub_fall_right(s); break;
    case 0x04u: enemy_mine_cart_sub_fall_right(s); break;
    case 0x06u: enemy_mine_cart_sub_fall_left(s); break;
    default: break;
    }
    uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t avx = ((vx & 0x8000u) != 0u) ? (uint16_t)(0u - vx) : vx;
    if (avx >= 0x0500u) {
        mmx_dp_w16(s, OBJ_X_SPEED, ((vx & 0x8000u) != 0u) ? 0xFB00u : 0x0500u);
    }
    object_anim_advance(s);
    if ((mmx_dp_r8(s, 0x2Cu) & 0x01u) != 0u &&
        (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x0Fu) == 0u) {
        s->x = 0x02u;
        s->y = 0x02u;
        set_a8(s, 0x0Fu);
        camera_shake_y_start_at(s);
    }
}

void enemy_mine_cart_sub_fall_left(MmxState *s) {
    object_apply_accel_down_left(s);
    mmx_dp_w8(s, 0x33u, ((mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) == 0u) ? 0x40u : 0x00u);
}

void enemy_mine_cart_sub_fall_right(MmxState *s) {
    object_apply_accel_down_right(s);
    mmx_dp_w8(s, 0x33u, ((mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) == 0u) ? 0x40u : 0x00u);
}

void enemy_mine_cart_sub_slide_wall(MmxState *s) {
    enemy_mine_cart_collide_wall(s);
    object_anim_advance(s);
    object_apply_accel_down_left(s);
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
}

void enemy_mine_cart_sub_impact(MmxState *s) {
    enemy_mine_cart_collide_wall(s);
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        enemy_mine_cart_spawn_impact_effect(s);
        set_a8(s, 0x08u);
        camera_shake_y_start(s);
        uint16_t vy = (uint16_t)((uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)) >> 2);
        if (vy < 0x00C0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            mmx_dp_w8(s, 0x2Fu, 0x00u);
            return;
        }
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        return;
    }
    object_apply_accel_down_left(s);
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if ((uint16_t)(0xFD00u - vy) < 0x8000u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFD00u);
    }
}

void enemy_mine_cart_sub_nop(MmxState *s) {
    (void)s;
}

void enemy_mine_cart_state_finish(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_mine_cart_finish_explode(s); break;
    case 0x02u: enemy_mine_cart_finish_spawn_debris(s); break;
    case 0x04u: enemy_mine_cart_finish_fall(s); break;
    default: break;
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        object_update_visibility(s);
    }
}

void enemy_mine_cart_finish_explode(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    object_spawn_effect_here(s);
    uint16_t vx = ((mmx_dp_r16(s, OBJ_X_SPEED) & 0x8000u) == 0u) ? 0x0100u : 0xFF00u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0400u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    s->a = 0x0003u;
    object_anim_start(s);
}

void enemy_mine_cart_finish_spawn_debris(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        enemy_mine_cart_spawn_debris(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    object_anim_advance(s);
}

void enemy_mine_cart_finish_fall(MmxState *s) {
    object_apply_accel_down_left(s);
}

void enemy_mine_cart_collide_wall(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) == 0u) {
        return;
    }
    uint8_t tile = mmx_dp_r8(s, 0x2Du);
    if (tile == 0x3Cu) {
        enemy_mine_cart_break_wall_blocks(s);
        return;
    }
    if (tile == 0x34u) {
        enemy_mine_cart_spawn_wall_sparks(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        return;
    }
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) ^ 0x40u));
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED)));
}

void enemy_mine_cart_record_y(MmxState *s) {
    uint8_t idx = mmx_dp_r8(s, 0x37u);
    s->wram[0x1D000u + idx] = mmx_dp_r8(s, OBJ_Y_POS);
    s->wram[0x1D001u + idx] = mmx_dp_r8(s, OBJ_Y_POS + 1u);
    mmx_dp_w8(s, 0x37u, (uint8_t)((idx + 2u) & 0x0Fu));
}

void enemy_mine_cart_spawn_impact_effect(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x10u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x0Au);
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, 0x33u) | 0x30u));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    }
}

void enemy_mine_cart_spawn_debris(MmxState *s) {
    for (int y = 7; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCE61u + y)));
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, slot + 0x1Fu, 0x00u);
        mmx_wram_w8(s, slot + 0x1Eu, 0x40u);
        mmx_wram_w16(s, slot + 0x0Cu, 0x0C80u);
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        prng_next(s);
        uint16_t r1 = (uint16_t)(s->a & 0x0006u);
        mmx_wram_w16(s, slot + 0x1Au, mmx_rom_r16(s, 0x86u, (uint16_t)(0xCE69u + r1)));
        prng_next(s);
        uint16_t r2 = (uint16_t)(s->a & 0x0006u);
        mmx_wram_w16(s, slot + 0x1Cu, mmx_rom_r16(s, 0x86u, (uint16_t)(0xCE71u + r2)));
    }
}

void enemy_mine_cart_spawn_wall_sparks(MmxState *s) {
    for (int y = 7; y >= 0; y--) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            continue;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x09u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        prng_next(s);
        uint16_t rx = (uint16_t)(s->a & 0x0007u);
        mmx_wram_w16(s, WRAM_SCRATCH, rx);
        uint16_t off = ((mmx_dp_r16(s, OBJ_X_SPEED) & 0x8000u) == 0u) ? 0x0016u : 0xFFEAu;
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(off + mmx_dp_r16(s, OBJ_X_POS) + rx));
        prng_next(s);
        uint16_t ry = (uint16_t)(s->a & 0x001Fu);
        mmx_wram_w16(s, WRAM_SCRATCH, ry);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF8u + ry));
    }
}

void enemy_mine_cart_spawn_shot(MmxState *s) {
    player_shot_table_find_free(s);
    uint16_t slot = s->x;
    if (!s->z) {
        slot = (uint16_t)(slot - 0x40u);
    }
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x1Bu);
    mmx_wram_w16(s, slot + 0x0Cu, s->dp);
}
