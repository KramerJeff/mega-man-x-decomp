#include "mmx_routines.h"

void enemy_type_2c(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 72u)));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_2c_state_init(s); break;
    case 0x02u: enemy_2c_state_dig(s); break;
    case 0x04u: enemy_2c_state_fall(s); break;
    case 0x06u: enemy_2c_state_die_flash(s); break;
    case 0x08u: enemy_2c_state_die_fall(s); break;
    default: break;
    }

    mmx_dp_w8(s, 0x28u, 0x09u);
    mmx_dp_w8(s, OBJ_PARAM, mmx_dp_r8(s, 0x27u));
    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    bool dec_inv = false;
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
        if (mmx_dp_r8(s, 0x2Cu) != 0u) {
            mmx_dp_w8(s, 0x27u, mmx_dp_r8(s, OBJ_PARAM));
            dec_inv = true;
        } else {
            mmx_dp_w8(s, 0x2Cu, 0x06u);
            if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
                mmx_dp_w8(s, OBJ_STATE, 0x02u);
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            }
        }
    }
    if (dec_inv || mmx_dp_r8(s, 0x2Cu) != 0u) {
        mmx_dp_w8(s, 0x2Cu, (uint8_t)(mmx_dp_r8(s, 0x2Cu) - 1u));
    }

    uint16_t hb = (uint16_t)((((uint16_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu)) << 2) + 0xCE83u);
    mmx_dp_w16(s, OBJ_HITBOX, hb);
    uint8_t saved_26 = mmx_dp_r8(s, 0x26u);
    mmx_dp_w8(s, 0x26u, 0x7Fu);
    mmx_dp_w8(s, 0x28u, 0x00u);
    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    mmx_dp_w8(s, 0x26u, saved_26);

    if (mmx_dp_r8(s, 0x3Eu) == 0u && (mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, 0x3Eu, 0x01u);
        mmx_dp_w8(s, OBJ_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_STATE) + 4u));
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x21u);
        apu_queue_sound_at_object_long(s);
        mmx_dp_w8(s, 0x33u, 0xB4u);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xCE79u);
}

void enemy_2c_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        enemy_init_common(s);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u));
        mmx_dp_w8(s, 0x3Eu, 0x00u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x28u, 0x00u);
        mmx_dp_w8(s, 0x27u, 0x3Cu);
        mmx_dp_w8(s, 0x26u, 0x02u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xCE79u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0140u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_STATE, 0x00u);
    }
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    uint16_t dy = (oy >= py) ? (uint16_t)(oy - py) : (uint16_t)(py - oy);
    if (dy < 0x0020u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
    object_update_visibility_wide(s);
}

void enemy_2c_state_dig(MmxState *s) {
    object_anim_advance(s);
    object_update_visibility_wide(s);
    uint8_t f = mmx_dp_r8(s, OBJ_FRAME);
    if ((f & 0x80u) != 0u) {
        f &= 0x7Fu;
        mmx_dp_w8(s, OBJ_FRAME, f);
        enemy_2c_scan_dig_cells(s);
        if (mmx_dp_r8(s, OBJ_FRAME) == 0x03u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x42u);
            apu_queue_sound_at_object_long(s);
        }
    }
    object_apply_speed_x(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x04u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    }
    if (mmx_dp_r8(s, 0x2Eu) == 0x3Fu) {
        mmx_dp_w8(s, 0x27u, 0x00u);
    }
}

void enemy_2c_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    object_update_visibility_wide(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0140u);
    }
    if (mmx_dp_r8(s, 0x2Eu) == 0x3Fu) {
        mmx_dp_w8(s, 0x27u, 0x00u);
    }
}

void enemy_2c_state_die_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
    }
    enemy_2c_state_die_flash(s);
}

void enemy_2c_state_die_flash(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        object_delete_keep_record(s);
        return;
    }
    if ((t & 0x01u) != 0u) {
        object_update_visibility_wide(s);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFE0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, 0x0003u);
    object_spawn_effect_random(s);
}

void enemy_2c_scan_dig_cells(MmxState *s) {
    enemy_2c_clear_cell_grid(s);
    uint8_t idx = (uint8_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) << 1);
    mmx_dp_w8(s, 0x35u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCE93u + idx)));
    mmx_dp_w8(s, 0x36u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCE94u + idx)));
    enemy_2c_mark_center_cell(s);
    mmx_dp_w8(s, 0x32u, 0x04u);
    do {
        mmx_dp_w8(s, 0x31u, 0x05u);
        do {
            uint8_t cx = mmx_dp_r8(s, 0x31u);
            uint8_t cy = mmx_dp_r8(s, 0x32u);
            uint8_t cell = (uint8_t)((cy << 3) + cx);
            mmx_dp_w8(s, 0x3Au, cell);
            uint8_t val = s->wram[0x1F200u + cell];
            if ((val & 0x40u) != 0u) {
                if ((val & 0x80u) == 0u) {
                    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)((cx << 4) + mmx_dp_r8(s, 0x35u)));
                    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)((cy << 4) + mmx_dp_r8(s, 0x36u)));
                    s->x = cell;
                    enemy_2c_mark_cell_solid(s);
                    val = (uint8_t)(s->a & 0xFFu);
                }
                if ((val & 0x01u) == 0u) {
                    enemy_2c_break_cell_tile(s);
                }
            }
            mmx_dp_w8(s, 0x31u, (uint8_t)(cx - 1u));
        } while (mmx_dp_r8(s, 0x31u) != 0u);
        mmx_dp_w8(s, 0x32u, (uint8_t)(mmx_dp_r8(s, 0x32u) - 1u));
    } while (mmx_dp_r8(s, 0x32u) != 0u);
}

void enemy_2c_mark_center_cell(MmxState *s) {
    mmx_dp_w8(s, 0x3Du, 0x00u);
    mmx_dp_w8(s, 0x31u, 0x02u);
    mmx_dp_w8(s, 0x32u, 0x02u);
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, 0x35u) + 0x20u));
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(mmx_dp_r8(s, 0x36u) + 0x20u));
    enemy_2c_mark_cell(s);
    enemy_2c_mark_cell(s);
    enemy_2c_mark_cell(s);
    mmx_dp_w8(s, 0x31u, 0x02u);
    mmx_dp_w8(s, 0x32u, (uint8_t)(mmx_dp_r8(s, 0x32u) + 1u));
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, 0x35u) + 0x20u));
    mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_Y) + 0x10u));
    enemy_2c_mark_cell(s);
    enemy_2c_mark_cell(s);
    enemy_2c_mark_cell(s);
    if (mmx_dp_r8(s, 0x3Du) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        s->x = 0x02u;
        s->y = 0x02u;
        camera_shake_y_start_at(s);
    }
}

void enemy_2c_mark_cell(MmxState *s) {
    uint8_t cell = (uint8_t)((mmx_dp_r8(s, 0x32u) << 3) + mmx_dp_r8(s, 0x31u));
    mmx_dp_w8(s, 0x3Au, cell);
    s->wram[0x1F200u + cell] |= 0x80u;
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        s->wram[0x1F200u + cell] |= 0x40u;
        s->wram[0x1F1FFu + cell] |= 0x40u;
        s->wram[0x1F201u + cell] |= 0x40u;
        s->wram[0x1F1F8u + cell] |= 0x40u;
        s->wram[0x1F208u + cell] |= 0x40u;
        enemy_2c_spawn_rock_debris(s);
        mmx_dp_w8(s, 0x3Du, (uint8_t)(mmx_dp_r8(s, 0x3Du) + 1u));
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(mmx_dp_r8(s, OBJ_PROBE_X) + 0x10u));
    mmx_dp_w8(s, 0x31u, (uint8_t)(mmx_dp_r8(s, 0x31u) + 1u));
}

void enemy_2c_break_cell_tile(MmxState *s) {
    uint8_t mask = 0x00u;
    uint8_t cell = mmx_dp_r8(s, 0x3Au);
    uint8_t cx = mmx_dp_r8(s, 0x31u);
    uint8_t cy = mmx_dp_r8(s, 0x32u);
    uint8_t base_x = (uint8_t)((cx << 4) + mmx_dp_r8(s, 0x35u));
    uint8_t base_y = (uint8_t)((cy << 4) + mmx_dp_r8(s, 0x36u));

    uint8_t v = s->wram[0x1F1FFu + cell];
    if ((v & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(base_x - 0x10u));
        mmx_dp_w8(s, OBJ_PROBE_Y, base_y);
        s->x = (uint8_t)(cell - 1u);
        enemy_2c_mark_cell_solid(s);
        v = (uint8_t)(s->a & 0xFFu);
    }
    mask = (uint8_t)((mask | (v & 0x01u)) << 1);

    v = s->wram[0x1F201u + cell];
    if ((v & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_PROBE_X, (uint8_t)(base_x + 0x10u));
        mmx_dp_w8(s, OBJ_PROBE_Y, base_y);
        s->x = (uint8_t)(cell + 1u);
        enemy_2c_mark_cell_solid(s);
        v = (uint8_t)(s->a & 0xFFu);
    }
    mask = (uint8_t)((mask | (v & 0x01u)) << 1);

    v = s->wram[0x1F1F8u + cell];
    if ((v & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_PROBE_X, base_x);
        mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(base_y - 0x10u));
        s->x = (uint8_t)(cell - 8u);
        enemy_2c_mark_cell_solid(s);
        v = (uint8_t)(s->a & 0xFFu);
    }
    mask = (uint8_t)((mask | (v & 0x01u)) << 1);

    v = s->wram[0x1F208u + cell];
    if ((v & 0x80u) == 0u) {
        mmx_dp_w8(s, OBJ_PROBE_X, base_x);
        mmx_dp_w8(s, OBJ_PROBE_Y, (uint8_t)(base_y + 0x10u));
        s->x = (uint8_t)(cell + 8u);
        enemy_2c_mark_cell_solid(s);
        v = (uint8_t)(s->a & 0xFFu);
    }
    mask |= (uint8_t)(v & 0x01u);
    mmx_dp_w8(s, 0x34u, mask);
    mmx_dp_w8(s, OBJ_PROBE_X, base_x);
    mmx_dp_w8(s, OBJ_PROBE_Y, base_y);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, mmx_rom_r16(s, 0x86u, (uint16_t)(0xCE9Bu + (mask << 1))));
    uint16_t sx = (uint16_t)(int16_t)(int8_t)base_x;
    uint16_t sy = (uint16_t)(int16_t)(int8_t)base_y;
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(sx + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(sy + mmx_dp_r16(s, OBJ_Y_POS)));
    block_map_write_long(s);
    bg1_draw_block_long(s);
}

void enemy_2c_clear_cell_grid(MmxState *s) {
    for (uint16_t i = 0u; i < 48u; i++) {
        s->wram[0x1F200u + i] = 0x00u;
    }
}

void enemy_2c_mark_cell_solid(MmxState *s) {
    uint8_t cell = (uint8_t)(s->x & 0xFFu);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        s->wram[0x1F200u + cell] |= 0x01u;
    }
    uint8_t v = (uint8_t)(s->wram[0x1F200u + cell] | 0x80u);
    s->wram[0x1F200u + cell] = v;
    s->a = (uint16_t)((s->a & 0xFF00u) | v);
    s->x = cell;
}

void enemy_2c_spawn_rock_debris(MmxState *s) {
    mmx_dp_w8(s, 0x3Bu, 0x03u);
    prng_next(s);
    mmx_dp_w8(s, 0x3Cu, (uint8_t)(s->a & 0x3Cu));
    for (;;) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
        mmx_wram_w8(s, slot + 0x0Au, 0x23u);
        uint16_t px = (uint16_t)(int16_t)(int8_t)mmx_dp_r8(s, OBJ_PROBE_X);
        uint16_t nx = (uint16_t)(((uint16_t)(px + mmx_dp_r16(s, OBJ_X_POS)) & 0xFFF0u) + 0x0008u);
        mmx_wram_w16(s, slot + 0x05u, nx);
        uint16_t py = (uint16_t)(int16_t)(int8_t)mmx_dp_r8(s, OBJ_PROBE_Y);
        uint16_t ny = (uint16_t)(((uint16_t)(py + mmx_dp_r16(s, OBJ_Y_POS)) & 0xFFF0u) + 0x0008u);
        mmx_wram_w16(s, slot + 0x08u, ny);
        uint8_t idx = (uint8_t)((mmx_dp_r8(s, 0x3Bu) + mmx_dp_r8(s, 0x3Cu)) & 0xFFu);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCEBBu + idx)));
        uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 1u);
        mmx_dp_w8(s, 0x3Bu, rem);
        if ((rem & 0x80u) != 0u) {
            break;
        }
    }
}
