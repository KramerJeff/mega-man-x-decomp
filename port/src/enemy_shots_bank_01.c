#include "mmx_routines.h"

void object_accel_quadrant_down_left(MmxState *s) {
    object_apply_accel_down_left(s);
}

void object_accel_quadrant_down_right(MmxState *s) {
    object_apply_accel_down_right(s);
}

void object_accel_quadrant_up_left(MmxState *s) {
    object_apply_accel_up_left(s);
}

void object_accel_quadrant_up_right(MmxState *s) {
    object_apply_accel_up_right(s);
}

void object_apply_accel_by_quadrant(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_PARAM)) {
        case 0x00u: object_accel_quadrant_down_left(s); break;
        case 0x02u: object_accel_quadrant_down_right(s); break;
        case 0x04u: object_accel_quadrant_up_left(s); break;
        case 0x06u: object_accel_quadrant_up_right(s); break;
        default: break;
    }
}

void object_place_at_midpoint(MmxState *s) {
    uint16_t sx = s->x;
    uint16_t sy = s->y;
    mmx_wram_w16(s, (uint32_t)(sy + OBJ_X_POS), (uint16_t)(((uint16_t)(mmx_wram_r16(s, (uint32_t)(sx + OBJ_X_POS)) + mmx_wram_r16(s, 0x0010u))) >> 1));
    mmx_wram_w16(s, (uint32_t)(sy + OBJ_Y_POS), (uint16_t)(((uint16_t)(mmx_wram_r16(s, (uint32_t)(sx + OBJ_Y_POS)) + mmx_wram_r16(s, 0x0012u))) >> 1));
}

void enemy_shot_00_chain_quadrant_a(MmxState *s) {
    uint16_t y1 = mmx_dp_r16(s, OBJ_TERRAIN_FLAGS);
    mmx_wram_w16(s, (uint32_t)(y1 + OBJ_X_POS), (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 8u) + mmx_wram_r16(s, WRAM_SCRATCH + 4u)));
    mmx_wram_w16(s, (uint32_t)(y1 + OBJ_Y_POS), (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 12u) + mmx_wram_r16(s, WRAM_SCRATCH + 6u)));
    uint16_t y2 = mmx_dp_r16(s, OBJ_WALL_TILE);
    mmx_wram_w16(s, (uint32_t)(y2 + OBJ_X_POS), (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 10u) - mmx_wram_r16(s, WRAM_SCRATCH + 4u)));
    mmx_wram_w16(s, (uint32_t)(y2 + OBJ_Y_POS), (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 14u) - mmx_wram_r16(s, WRAM_SCRATCH + 6u)));
}

void enemy_shot_00_chain_quadrant_b(MmxState *s) {
    uint16_t y1 = mmx_dp_r16(s, OBJ_TERRAIN_FLAGS);
    mmx_wram_w16(s, (uint32_t)(y1 + OBJ_X_POS), (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 8u) + mmx_wram_r16(s, WRAM_SCRATCH + 4u)));
    mmx_wram_w16(s, (uint32_t)(y1 + OBJ_Y_POS), (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 14u) - mmx_wram_r16(s, WRAM_SCRATCH + 6u)));
    uint16_t y2 = mmx_dp_r16(s, OBJ_WALL_TILE);
    mmx_wram_w16(s, (uint32_t)(y2 + OBJ_X_POS), (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 10u) - mmx_wram_r16(s, WRAM_SCRATCH + 4u)));
    mmx_wram_w16(s, (uint32_t)(y2 + OBJ_Y_POS), (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 12u) + mmx_wram_r16(s, WRAM_SCRATCH + 6u)));
}

static void enemy_shot_00_update_chain(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, 0x33u);
    uint16_t off_x = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x0008u : 0xFFF8u;
    uint16_t bx = (uint16_t)(off_x + mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS)));
    uint16_t by = mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS));
    mmx_wram_w16(s, WRAM_SCRATCH, bx);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, by);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    int16_t dx = (int16_t)(ox - bx);
    uint16_t adx = (dx < 0) ? (uint16_t)(~((uint16_t)dx) + 1u) : (uint16_t)dx;
    int16_t dy = (int16_t)(oy - by);
    uint16_t ady = (dy < 0) ? (uint16_t)(~((uint16_t)dy) + 1u) : (uint16_t)dy;
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, (uint16_t)(adx / 6u));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, (uint16_t)(ady / 6u));
    uint16_t q = 0u;
    if ((int16_t)(ox - bx) < 0) {
        q += 2u;
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, ox);
        mmx_wram_w16(s, WRAM_SCRATCH + 10u, bx);
    } else {
        mmx_wram_w16(s, WRAM_SCRATCH + 10u, ox);
        mmx_wram_w16(s, WRAM_SCRATCH + 8u, bx);
    }
    if ((int16_t)(oy - by) < 0) {
        q += 4u;
        mmx_wram_w16(s, WRAM_SCRATCH + 12u, oy);
        mmx_wram_w16(s, WRAM_SCRATCH + 14u, by);
    } else {
        mmx_wram_w16(s, WRAM_SCRATCH + 14u, oy);
        mmx_wram_w16(s, WRAM_SCRATCH + 12u, by);
    }
    uint16_t mid_slot = mmx_dp_r16(s, OBJ_PROBE_X);
    uint16_t mx = (uint16_t)(((uint16_t)(ox + bx)) >> 1);
    uint16_t my = (uint16_t)(((uint16_t)(oy + by)) >> 1);
    mmx_wram_w16(s, (uint32_t)(mid_slot + OBJ_X_POS), mx);
    mmx_wram_w16(s, 0x0010u, mx);
    mmx_wram_w16(s, (uint32_t)(mid_slot + OBJ_Y_POS), my);
    mmx_wram_w16(s, 0x0012u, my);
    if (q == 0u || q == 6u) {
        enemy_shot_00_chain_quadrant_a(s);
    } else {
        enemy_shot_00_chain_quadrant_b(s);
    }
    s->x = mmx_dp_r16(s, OBJ_TERRAIN_FLAGS);
    s->y = mmx_dp_r16(s, 0x2Fu);
    object_place_at_midpoint(s);
    s->x = mmx_dp_r16(s, OBJ_WALL_TILE);
    s->y = mmx_dp_r16(s, OBJ_SPRITE_SET);
    object_place_at_midpoint(s);
}

void enemy_shot_00_spawn_chain(MmxState *s) {
    int y = 8;
    while (y >= 0) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            while (y != 8) {
                y += 2;
                uint16_t slot = mmx_dp_r16(s, (uint8_t)(0x29u + y));
                mmx_wram_w8(s, slot, 0x00u);
            }
            s->z = true;
            return;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x05u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TILE_BASE), mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), mmx_dp_r8(s, OBJ_ATTR));
        uint16_t dx = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0xFFFCu : 0x0004u;
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
        mmx_dp_w16(s, (uint8_t)(0x29u + y), slot);
        y -= 2;
    }
    s->a = (uint16_t)((s->dp & 0xFF00u) | 0x01u);
    s->z = false;
}

void enemy_shot_00_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    uint16_t parent = mmx_dp_r16(s, 0x33u);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, (uint32_t)(parent + OBJ_ATTR)));
    mmx_dp_w16(s, OBJ_HITBOX, 0xC06Au);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
    object_anim_start(s);
}

void enemy_shot_00_sub_aim(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    uint8_t ang = mmx_dp_r8(s, 0x35u);
    if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
        if ((int8_t)(ang - 0x0Cu) >= 0) {
            ang = ((int8_t)(ang - 0x18u) < 0) ? 0x0Cu : 0x04u;
        }
        if ((int8_t)(ang - 0x04u) < 0) {
            ang = 0x04u;
        }
    } else {
        if ((int8_t)(ang - 0x1Cu) >= 0) {
            ang = 0x1Cu;
        }
        if ((int8_t)(ang - 0x14u) < 0) {
            ang = ((int8_t)(ang - 0x08u) >= 0) ? 0x14u : 0x1Cu;
        }
    }
    uint8_t idx = (uint8_t)(ang << 2);
    mmx_dp_w8(s, OBJ_PARAM, 0x00u);
    uint16_t vx = (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEEB7u + idx)) << 1);
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    if (vx & 0x8000u) {
        mmx_dp_w8(s, OBJ_PARAM, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) + 2u));
        vx = (uint16_t)(~vx + 1u);
    }
    mmx_dp_w8(s, OBJ_X_ACCEL, (uint8_t)(vx >> 6));
    uint16_t vy = (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEEB9u + idx)) << 1);
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    if (vy & 0x8000u) {
        mmx_dp_w8(s, OBJ_PARAM, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) + 4u));
        vy = (uint16_t)(~vy + 1u);
    }
    mmx_dp_w8(s, OBJ_GRAVITY, (uint8_t)(vy >> 6));
    mmx_dp_w8(s, 0x03u, 0x25u);
    enemy_shot_00_spawn_chain(s);
    if (s->z) {
        uint16_t parent = mmx_dp_r16(s, 0x33u);
        mmx_wram_w8(s, (uint32_t)(parent + 0x36u), (uint8_t)(mmx_wram_r8(s, (uint32_t)(parent + 0x36u)) + 1u));
        object_delete_clear_2c(s);
        return;
    }
    mmx_dp_w8(s, OBJ_ANIM, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x09u);
    object_anim_start(s);
}

void enemy_shot_00_sub_pause(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
    mmx_dp_w8(s, 0x03u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x10u);
        return;
    }
    object_apply_accel_by_quadrant(s);
    enemy_shot_00_update_chain(s);
}

void enemy_shot_00_sub_reverse(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
    mmx_dp_w8(s, 0x03u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x25u);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(~mmx_dp_r16(s, OBJ_X_SPEED) + 1u));
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(~mmx_dp_r16(s, OBJ_Y_SPEED) + 1u));
    }
}

void enemy_shot_00_sub_clear_chain(MmxState *s) {
    for (int y = 8; y >= 0; y -= 2) {
        uint16_t slot = mmx_dp_r16(s, (uint8_t)(0x29u + y));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_STATE), 0x04u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_SUB_STATE), 0x04u);
    }
    object_delete_clear_2c(s);
}

void enemy_shot_00_sub_return(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
    mmx_dp_w8(s, 0x03u, t);
    if (t == 0u) {
        uint16_t parent = mmx_dp_r16(s, 0x33u);
        mmx_wram_w8(s, (uint32_t)(parent + 0x36u), (uint8_t)(mmx_wram_r8(s, (uint32_t)(parent + 0x36u)) + 1u));
        enemy_shot_00_sub_clear_chain(s);
        return;
    }
    object_apply_accel_by_quadrant(s);
    enemy_shot_00_update_chain(s);
}

void enemy_shot_00_state_active_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_shot_00_sub_aim(s); break;
        case 0x02u: enemy_shot_00_sub_pause(s); break;
        case 0x04u: enemy_shot_00_sub_reverse(s); break;
        case 0x06u: enemy_shot_00_sub_return(s); break;
        default: break;
    }
    object_update_visibility(s);
    uint16_t parent = mmx_dp_r16(s, 0x33u);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, (uint32_t)(parent + OBJ_ATTR)));
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
    uint8_t saved_30 = mmx_dp_r8(s, 0x30u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    enemy_test_player_shots(s);
    mmx_dp_w8(s, 0x30u, saved_30);
    enemy_contact_damage(s);
}

void enemy_shot_00_sub_fall_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF0u) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR)));
    mmx_dp_w16(s, OBJ_X_SPEED, (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x0300u : 0xFD00u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    for (int y = 8; y >= 0; y -= 2) {
        uint16_t slot = mmx_dp_r16(s, (uint8_t)(0x29u + y));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_STATE), 0x04u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_SUB_STATE), 0x00u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), (uint8_t)y);
    }
    object_update_visibility(s);
}

void enemy_shot_00_sub_offscreen_delete(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 1u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            object_delete_clear_2c(s);
            return;
        }
    }
    object_apply_accel_down_left(s);
}

void enemy_shot_00_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_shot_00_sub_fall_init(s); break;
        case 0x02u: enemy_shot_00_sub_offscreen_delete(s); break;
        case 0x04u: enemy_shot_00_sub_clear_chain(s); break;
        default: break;
    }
}

void enemy_shot_type_00(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_00_state_init(s); break;
        case 0x02u: enemy_shot_00_state_active_dispatch(s); break;
        case 0x04u: enemy_shot_00_state_active(s); break;
        default: break;
    }
}

void enemy_shot_03_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x04u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, 0x3Cu, mmx_dp_r8(s, OBJ_ATTR));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC06Eu);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x09u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
    object_anim_start(s);
}

void enemy_shot_03_state_move(MmxState *s) {
    object_apply_speed(s);
    object_test_out_of_range(s);
    if (s->c) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
    object_anim_advance(s);
}

void enemy_shot_03_sub_aim(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    object_angle_to_player(s);
    uint8_t ang = (uint8_t)(s->a & 0xFFu);
    mmx_wram_w8(s, WRAM_SCRATCH, ang);
    uint8_t base = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x20u : 0x00u;
    uint8_t mapped = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC072u + (uint8_t)(base + ang)));
    uint8_t idx = (uint8_t)(mapped << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x06u, (uint16_t)(0xEEB7u + idx)));
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, 0x06u, (uint16_t)(0xEEB9u + idx)));
    enemy_shot_03_state_move(s);
}

void enemy_shot_03_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, mmx_dp_r8(s, 0x3Cu));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_shot_03_sub_aim(s); break;
        case 0x02u: enemy_shot_03_state_move(s); break;
        default: break;
    }
    uint16_t parent = mmx_dp_r16(s, 0x3Au);
    int16_t dx = (int16_t)(mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS)) - mmx_dp_r16(s, OBJ_X_POS));
    uint16_t adx = (dx < 0) ? (uint16_t)(~((uint16_t)dx) + 1u) : (uint16_t)dx;
    if (adx >= 0x0120u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        return;
    }
    object_update_visibility(s);
    enemy_contact_damage(s);
    if (!s->z) {
        mmx_wram_w8(s, (uint32_t)(parent + 0x35u), (uint8_t)(mmx_wram_r8(s, (uint32_t)(parent + 0x35u)) + 1u));
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        return;
    }
    enemy_test_player_shots(s);
    if (!s->z) {
        if (s->n) {
            object_spawn_effect_here(s);
            mmx_wram_w8(s, (uint32_t)(parent + 0x35u), (uint8_t)(mmx_wram_r8(s, (uint32_t)(parent + 0x35u)) + 1u));
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            return;
        }
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x0Eu)));
    }
}

void enemy_shot_03_state_delete(MmxState *s) {
    object_delete_clear_2c(s);
}

void enemy_shot_type_03(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_03_state_init(s); break;
        case 0x02u: enemy_shot_03_state_active(s); break;
        case 0x04u: enemy_shot_03_state_delete(s); break;
        default: break;
    }
}

void enemy_shot_05_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    if (mmx_wram_r8(s, 0x0C2Bu) & 0x80u) {
        mmx_dp_w8(s, 0x28u, 0x05u);
    }
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 4u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x2Fu, 0x06u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC0B2u);
    mmx_dp_w8(s, 0x38u, 0x00u);
    prng_next(s);
    if ((s->a & 0xFFu) == 0x0Au) {
        mmx_dp_w8(s, 0x38u, 0x03u);
    }
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x0Bu);
    s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x02u + mmx_dp_r8(s, 0x38u)));
    object_anim_start(s);
}

void enemy_shot_05_sub_rise(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w8(s, 0x39u, 0x21u);
        mmx_dp_w8(s, 0x30u, 0x21u);
        mmx_dp_w8(s, 0x37u, 0x08u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0020u);
        s->a = (uint16_t)(0x0000u | (uint8_t)(0x02u + mmx_dp_r8(s, 0x38u)));
        object_anim_start(s);
        return;
    }
    uint16_t parent = mmx_dp_r16(s, 0x3Au);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
    mmx_dp_w8(s, 0x39u, t);
    if (t == 0u) {
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0xFFF8u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x30u, 0x00u);
    }
    uint8_t fl = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, fl);
    if (fl == 0u) {
        mmx_dp_w8(s, 0x37u, 0x08u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
    }
    object_apply_speed_y(s);
}

void enemy_shot_05_sub_swoop_fast(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        uint8_t dir = (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x40u : 0x00u;
        mmx_dp_w8(s, 0x37u, dir);
        mmx_dp_w16(s, OBJ_X_SPEED, (dir & 0x40u) ? 0x0200u : 0xFE00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
        mmx_dp_w8(s, 0x37u, 0x08u);
        mmx_dp_w8(s, 0x39u, 0x08u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        s->a = (uint16_t)(0x0300u | (uint8_t)(0x02u + mmx_dp_r8(s, 0x38u)));
        object_anim_start(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x39u) - 1u);
    mmx_dp_w8(s, 0x39u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    }
    object_apply_accel_down_left(s);
    if (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
    uint8_t fl = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, fl);
    if (fl == 0u) {
        mmx_dp_w8(s, 0x37u, 0x08u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
    }
}

void enemy_shot_05_sub_hover(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = (uint16_t)((s->a & 0xFF00u) | (uint8_t)(0x02u + mmx_dp_r8(s, 0x38u)));
        object_anim_start(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        return;
    }
    object_apply_accel_down_left(s);
    uint8_t fl = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, fl);
    if (fl == 0u) {
        mmx_dp_w8(s, 0x37u, 0x08u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
    }
}

void enemy_shot_05_sub_swoop_slow(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        uint8_t dir = (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x40u : 0x00u;
        mmx_dp_w8(s, 0x37u, dir);
        uint16_t vx = (dir & 0x40u) ? 0x0080u : 0xFF80u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | dir));
        s->a = (uint16_t)((vx & 0xFF00u) | (uint8_t)(0x03u + mmx_dp_r8(s, 0x38u)));
        object_anim_start(s);
        return;
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x2Fu, 0x04u);
        mmx_dp_w8(s, 0x37u, 0x08u);
        return;
    }
    if (tf & 0x03u) {
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(~mmx_dp_r16(s, OBJ_X_SPEED) + 1u));
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void enemy_shot_05_state_active(MmxState *s) {
    object_test_out_of_range(s);
    if (s->c) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_shot_05_sub_rise(s); break;
        case 0x02u: enemy_shot_05_sub_swoop_fast(s); break;
        case 0x04u: enemy_shot_05_sub_hover(s); break;
        case 0x06u: enemy_shot_05_sub_swoop_slow(s); break;
        default: break;
    }
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xC0u) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 4u)));
    enemy_test_player_shots(s);
    if (!s->z) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x0Eu)));
        if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            object_spawn_effect_here(s);
            if (mmx_dp_r8(s, 0x38u) != 0u) {
                enemy_drop_extra_life(s);
            } else {
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
                enemy_drop_item(s);
            }
            return;
        }
    }
    enemy_contact_damage(s);
    object_collide_terrain(s);
}

void enemy_shot_05_state_delete(MmxState *s) {
    object_delete_clear_2c(s);
}

void enemy_shot_type_05(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_05_state_init(s); break;
        case 0x02u: enemy_shot_05_state_active(s); break;
        case 0x04u: enemy_shot_05_state_delete(s); break;
        default: break;
    }
}
