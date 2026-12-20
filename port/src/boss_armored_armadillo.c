#include "mmx_routines.h"

static void armored_armadillo_roll_uncurl_start(MmxState *s) {
    uint16_t vx = ((mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) != 0u) ? 0xFF00u : 0x0100u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0506u);
    mmx_dp_w8(s, 0x03u, 0x0Cu);
    mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) & (uint8_t)~0x80u));
    s->a = 0x0504u;
    armored_armadillo_anim_start(s);
}

void armored_armadillo_anim_start(MmxState *s) {
    uint8_t idx = (uint8_t)(s->a & 0xFFu);
    if (idx == 0x0Bu) {
        mmx_dp_w8(s, OBJ_ANIM, 0x63u);
        s->a = s->a & 0xFF00u;
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x01u));
        mmx_dp_w8(s, OBJ_TILE_BASE, 0x40u);
        return;
    }
    if (mmx_dp_r8(s, 0x33u) != 0u) {
        idx = (uint8_t)(idx + 0x0Bu);
    }
    uint8_t anim = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC95Du + idx));
    mmx_dp_w8(s, OBJ_ANIM, 0x62u);
    s->a = (s->a & 0xFF00u) | anim;
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x01u));
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
}

void armored_armadillo_detect_player_shot(MmxState *s) {
    if (mmx_dp_r8(s, 0x33u) != 0u) {
        s->a = s->a & 0xFF00u;
        s->z = true;
        s->n = false;
        return;
    }
    for (uint16_t x = 0x1228u; x < 0x1428u; x = (uint16_t)(x + 0x0040u)) {
        if (mmx_wram_r8(s, x + OBJ_ACTIVE) == 0u) {
            continue;
        }
        if (mmx_wram_r8(s, x + 0x30u) != 0u || mmx_wram_r8(s, x + 0x2Cu) != 0u) {
            continue;
        }
        uint16_t hb = mmx_wram_r16(s, x + OBJ_HITBOX);
        uint16_t off = mmx_rom_r8(s, 0x06u, hb);
        if ((off & 0x0080u) != 0u) {
            off |= 0xFF00u;
        }
        if ((mmx_wram_r8(s, x + OBJ_ATTR) & 0x40u) != 0u) {
            off = (uint16_t)(0u - off);
        }
        uint16_t sx = (uint16_t)(off + mmx_wram_r16(s, x + OBJ_X_POS));
        uint16_t bx = mmx_dp_r16(s, OBJ_X_POS);
        uint16_t dx = (sx >= bx) ? (uint16_t)(sx - bx) : (uint16_t)(bx - sx);
        if (dx >= 0x0050u) {
            continue;
        }
        uint16_t by = mmx_dp_r16(s, OBJ_Y_POS);
        uint16_t sy = mmx_wram_r16(s, x + OBJ_Y_POS);
        uint16_t dy = (by >= sy) ? (uint16_t)(by - sy) : (uint16_t)(sy - by);
        if (dy >= 0x0024u) {
            continue;
        }
        mmx_wram_w16(s, x + 0x2Cu, (uint16_t)(mmx_wram_r16(s, x + 0x2Cu) + 1u));
        prng_next(s);
        if ((s->a & 0x0Fu) < 0x04u) {
            s->a = s->a & 0xFF00u;
            s->z = true;
            s->n = false;
            return;
        }
        mmx_dp_w8(s, 0x3Cu, 0x00u);
        s->a = (s->a & 0xFF00u) | 0x01u;
        s->z = false;
        s->n = false;
        return;
    }
    s->a = s->a & 0xFF00u;
    s->z = true;
    s->n = false;
}

void armored_armadillo_step_back(MmxState *s) {
    uint8_t c = mmx_dp_r8(s, 0x3Cu);
    if (c == 0u) {
        return;
    }
    mmx_dp_w8(s, 0x3Cu, (uint8_t)(c - 1u));
    uint16_t delta = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0xFFFEu : 0x0002u;
    uint16_t nx = (uint16_t)(delta + mmx_dp_r16(s, OBJ_X_POS));
    mmx_dp_w16(s, OBJ_X_POS, nx);
    s->a = nx;
    object_collide_terrain(s);
}

void armored_armadillo_spawn_armor_pieces(MmxState *s) {
    for (int i = 4; i >= 0; i--) {
        mmx_dp_w8(s, 0x3Du, (uint8_t)i);
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x2Bu);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, (uint8_t)((uint8_t)i + 0x1Eu));
        uint16_t y = (uint16_t)((uint8_t)i << 1);
        uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x70u);
        mmx_wram_w8(s, (uint32_t)slot + 0x11u, attr);
        uint16_t dx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xC9B0u + y));
        if ((attr & 0x40u) != 0u) {
            dx = (uint16_t)(0u - dx);
        }
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        uint16_t dy = mmx_rom_r16(s, 0x06u, (uint16_t)(0xC9BAu + y));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(dy + mmx_dp_r16(s, OBJ_Y_POS)));
        uint16_t vx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xC9C4u + y));
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
            vx = (uint16_t)(0u - vx);
        }
        mmx_wram_w16(s, (uint32_t)slot + 0x1Au, vx);
        mmx_wram_w16(s, (uint32_t)slot + 0x1Cu, mmx_rom_r16(s, 0x06u, (uint16_t)(0xC9CEu + y)));
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, 0x0000u);
        mmx_wram_w8(s, (uint32_t)slot + 0x1Fu, 0x00u);
        mmx_wram_w8(s, (uint32_t)slot + 0x1Eu, 0x40u);
    }
    mmx_dp_w8(s, 0x3Du, 0xFFu);
}

void armored_armadillo_spawn_block_debris(MmxState *s) {
    mmx_dp_w8(s, 0x3Du, 0x03u);
    prng_next(s);
    mmx_wram_w8(s, WRAM_SCRATCH + 4u, (uint8_t)(s->a & 0x0Fu));
    for (int i = 3; i >= 0; i--) {
        mmx_dp_w8(s, 0x3Du, (uint8_t)i);
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x2Bu);
        uint8_t y0 = (uint8_t)(mmx_wram_r8(s, WRAM_SCRATCH + 4u) + (uint8_t)i);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC9D8u + y0)));
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, 0x0000u);
        prng_next(s);
        uint16_t y1 = (uint16_t)((s->a & 0x000Fu) << 1);
        uint16_t vx = mmx_rom_r16(s, 0x06u, (uint16_t)(0xC9EBu + y1));
        if ((i & 1) != 0) {
            vx = (uint16_t)(0u - vx);
        }
        mmx_wram_w16(s, (uint32_t)slot + 0x1Au, vx);
        prng_next(s);
        uint16_t y2 = (uint16_t)((s->a & 0x000Fu) << 1);
        mmx_wram_w16(s, (uint32_t)slot + 0x1Cu, mmx_rom_r16(s, 0x06u, (uint16_t)(0xCA0Bu + y2)));
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_wram_r16(s, WRAM_SCRATCH));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, mmx_wram_r16(s, WRAM_SCRATCH + 2u));
        mmx_wram_w8(s, (uint32_t)slot + 0x1Eu, 0x40u);
        mmx_wram_w8(s, (uint32_t)slot + 0x1Fu, 0x00u);
    }
    mmx_dp_w8(s, 0x3Du, 0xFFu);
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x22u);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, 0x00u);
        mmx_wram_w8(s, (uint32_t)slot + 0x11u, 0x00u);
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_wram_r16(s, WRAM_SCRATCH));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, mmx_wram_r16(s, WRAM_SCRATCH + 2u));
    }
}

void armored_armadillo_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        boss_exit_if_beaten(s);
        if (!s->z) {
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) + 1u));
        player_set_sub_state_1e(s);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        s->a = (s->a & 0xFF00u) | 0x3Cu;
        camera_shake_y_start(s);
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            s->a = (s->a & 0xFF00u) | 0x2Eu;
            apu_play_song_long(s);
        }
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    enemy_init_common(s);
    s->y = 0x01F0u;
    palette_load_set(s);
    uint8_t attr = (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 93u) & 0xFEu);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x35u, (uint8_t)(attr & 0x0Eu));
    mmx_dp_w8(s, 0x33u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x38u, 0x00u);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    s->a = (s->a & 0xFF00u) | 0x0Bu;
    armored_armadillo_anim_start(s);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, oy);
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(ox - 0x0008u));
    armored_armadillo_spawn_block_debris(s);
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(ox + 0x0008u));
    armored_armadillo_spawn_block_debris(s);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(oy + 0x0008u));
    armored_armadillo_spawn_block_debris(s);
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(ox - 0x0008u));
    armored_armadillo_spawn_block_debris(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC945u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x26u, 0x06u);
    s->a = 0xC900u;
    tile_patch_apply(s);
}

void armored_armadillo_intro_fall(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        s->a = (s->a & 0xFF00u) | 0x04u;
        armored_armadillo_anim_start(s);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC94Fu);
        uint16_t vy = (uint16_t)((uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)) >> 1);
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        s->a = vy;
    }
}

void armored_armadillo_intro_bounce(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        object_anim_advance(s);
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u && (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
            s->a = (s->a & 0xFF00u) | 0x02u;
            object_anim_start(s);
            mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 1u));
        }
    }
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        s->a = (s->a & 0xFF00u) | 0x08u;
        camera_shake_y_start(s);
        s->a = (s->a & 0xFF00u) | 0x05u;
        armored_armadillo_anim_start(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
    }
}

void armored_armadillo_intro_pose(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x27u, 0x00u);
        mmx_wram_w16(s, 0x1F0Eu, s->dp);
        s->a = (s->dp & 0xFF00u) | 0x15u;
        object_anim_start(s);
    }
}

void armored_armadillo_intro_fill_health(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        return;
    }
    s->a = (s->a & 0xFF00u) | 0x0Cu;
    apu_queue_sound_long(s);
    uint8_t hp = (uint8_t)((mmx_dp_r8(s, 0x27u) + 1u) | 0x80u);
    mmx_dp_w8(s, 0x27u, hp);
    if ((hp & 0x7Fu) >= 0x20u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x34u, 0x0Au);
        s->a = s->a & 0xFF00u;
        armored_armadillo_anim_start(s);
    }
}

void armored_armadillo_intro_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, OBJ_SPRITE_SET, 0x00u);
        mmx_dp_w8(s, OBJ_SPRITE_SET + 1u, 0x01u);
        player_clear_sub_state(s);
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            s->a = (s->a & 0xFF00u) | 0x1Eu;
            apu_play_song_long(s);
        }
    }
}

void armored_armadillo_state_intro(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: armored_armadillo_intro_fall(s); break;
    case 0x02u: armored_armadillo_intro_bounce(s); break;
    case 0x04u: armored_armadillo_intro_pose(s); break;
    case 0x06u: armored_armadillo_intro_fill_health(s); break;
    case 0x08u: armored_armadillo_intro_wait(s); break;
    default: break;
    }
    object_update_visibility(s);
}

void armored_armadillo_roll_init(MmxState *s) {
    s->a = (s->a & 0xFF00u) | 0x03u;
    armored_armadillo_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
    object_face_player(s);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0506u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    s->a = 0x0506u;
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
}

void armored_armadillo_roll_curl(MmxState *s) {
    object_face_player(s);
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = (s->a & 0xFF00u) | 0x0Bu;
        armored_armadillo_anim_start(s);
        mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) | 0x80u));
        mmx_dp_w16(s, OBJ_HITBOX, 0xC945u);
        s->a = 0xC945u;
    }
}

void armored_armadillo_roll_drop(MmxState *s) {
    object_face_player(s);
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        uint16_t vy = (uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED));
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        s->a = vy;
        mmx_dp_w8(s, 0x03u, 0x06u);
    }
}

void armored_armadillo_roll_bounce(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    object_apply_accel_down(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0600u : 0xFA00u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        s->a = vx;
    }
}

void armored_armadillo_roll_charge(MmxState *s) {
    object_apply_speed_x(s);
    object_collide_terrain(s);
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) == 0u) {
        return;
    }
    s->a = (s->a & 0xFF00u) | 0x48u;
    apu_queue_sound_at_object_long(s);
    uint16_t dx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0010u : 0xFFF0u;
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
    armored_armadillo_spawn_block_debris(s);
    prng_next(s);
    if ((s->a & 0x0Fu) < 0x06u) {
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, (uint8_t)(mmx_dp_r8(s, OBJ_X_SPEED + 1u) ^ 0x80u));
        armored_armadillo_roll_uncurl_start(s);
        return;
    }
    s->a = (s->a & 0xFF00u) | 0x08u;
    camera_shake_x_start(s);
    uint16_t v = mmx_rom_r16(s, 0x06u, 0xEE49u);
    uint16_t c = (uint16_t)((v >> 15) & 1u);
    uint16_t vy = (uint16_t)((uint16_t)(v << 1) + v + c);
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) != 0u) ? vy : (uint16_t)(0u - vy);
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    s->a = vx;
    mmx_dp_w8(s, 0x03u, 0x0Au);
}

void armored_armadillo_roll_ricochet(MmxState *s) {
    uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x40u);
    attr |= (uint8_t)(((mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) >> 1) ^ 0x40u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    object_apply_speed(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if (tf == 0u) {
        return;
    }
    if ((tf & 0x04u) != 0u) {
        prng_next(s);
        if ((s->a & 0x0Fu) < 0x06u) {
            mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0010u));
            mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
            armored_armadillo_spawn_block_debris(s);
            s->a = (s->a & 0xFF00u) | 0x48u;
            apu_queue_sound_at_object_long(s);
            armored_armadillo_roll_uncurl_start(s);
            return;
        }
    }
    s->a = (s->a & 0xFF00u) | 0x48u;
    apu_queue_sound_at_object_long(s);
    tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x0Cu) != 0u) {
        uint16_t dy = ((tf & 0x04u) != 0u) ? 0x0010u : 0xFFF0u;
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(dy + mmx_dp_r16(s, OBJ_Y_POS)));
        mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
        armored_armadillo_spawn_block_debris(s);
        uint16_t vy = (uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED));
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        s->a = (vy & 0xFF00u) | 0x08u;
        camera_shake_y_start(s);
        return;
    }
    uint16_t dx = ((tf & 0x01u) != 0u) ? 0x0010u : 0xFFF0u;
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
    armored_armadillo_spawn_block_debris(s);
    uint16_t vx = (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED));
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    s->a = (vx & 0xFF00u) | 0x08u;
    camera_shake_x_start(s);
}

void armored_armadillo_roll_uncurl_fall(MmxState *s) {
    mmx_dp_w16(s, OBJ_HITBOX, 0xC94Fu);
    s->a = 0xC94Fu;
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        uint16_t vx = (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED));
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        s->a = vx;
    }
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Eu);
        mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, 0x00u);
        s->a = (s->a & 0xFF00u) | 0x05u;
        armored_armadillo_anim_start(s);
    }
}

void armored_armadillo_roll_land(MmxState *s) {
    object_collide_terrain(s);
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void armored_armadillo_sub_roll_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: armored_armadillo_roll_init(s); break;
    case 0x02u: armored_armadillo_roll_curl(s); break;
    case 0x04u: armored_armadillo_roll_drop(s); break;
    case 0x06u: armored_armadillo_roll_bounce(s); break;
    case 0x08u: armored_armadillo_roll_charge(s); break;
    case 0x0Au: armored_armadillo_roll_ricochet(s); break;
    case 0x0Cu: armored_armadillo_roll_uncurl_fall(s); break;
    case 0x0Eu: armored_armadillo_roll_land(s); break;
    default: break;
    }
}

void armored_armadillo_idle_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x34u, 0x1Eu);
    s->a = s->a & 0xFF00u;
    armored_armadillo_anim_start(s);
}

void armored_armadillo_idle_wait(MmxState *s) {
    object_face_player(s);
    armored_armadillo_detect_player_shot(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) | 0x01u));
        mmx_dp_w8(s, 0x3Bu, 0x1Eu);
        s->a = (s->a & 0xFF00u) | 0x09u;
        armored_armadillo_anim_start(s);
        return;
    }
    uint8_t t = mmx_dp_r8(s, 0x34u);
    if (t != 0u) {
        t = (uint8_t)(t - 1u);
        mmx_dp_w8(s, 0x34u, t);
        if (t != 0u) {
            return;
        }
    }
    mmx_dp_w8(s, 0x03u, 0x00u);
    uint8_t rep = mmx_dp_r8(s, OBJ_SPRITE_SET + 1u);
    if (rep >= 0x02u) {
        mmx_dp_w8(s, OBJ_SPRITE_SET + 1u, (uint8_t)(rep - 1u));
        uint8_t next = (uint8_t)(mmx_dp_r8(s, OBJ_SPRITE_SET) ^ 0x02u);
        mmx_dp_w8(s, OBJ_SPRITE_SET, next);
        mmx_dp_w8(s, OBJ_SUB_STATE, next);
        return;
    }
    prng_next(s);
    uint8_t idx = (uint8_t)(s->a & 0x0Fu);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t dx = (ox >= px) ? (uint16_t)(ox - px) : (uint16_t)(px - ox);
    uint8_t choice;
    if (dx >= 0x0080u) {
        choice = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC9A0u + idx));
    } else if ((dx & 0xFFu) >= 0x50u) {
        choice = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC990u + idx));
    } else {
        choice = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC980u + idx));
    }
    if (choice != mmx_dp_r8(s, OBJ_SPRITE_SET)) {
        mmx_dp_w8(s, OBJ_SPRITE_SET, choice);
        mmx_dp_w8(s, OBJ_SUB_STATE, choice);
        mmx_dp_w8(s, OBJ_SPRITE_SET + 1u, 0x01u);
    } else {
        mmx_dp_w8(s, OBJ_SUB_STATE, choice);
        mmx_dp_w8(s, OBJ_SPRITE_SET + 1u, (uint8_t)(mmx_dp_r8(s, OBJ_SPRITE_SET + 1u) + 1u));
    }
}

void armored_armadillo_idle_guard(MmxState *s) {
    armored_armadillo_step_back(s);
    uint8_t t = mmx_dp_r8(s, 0x34u);
    if (t != 0u) {
        mmx_dp_w8(s, 0x34u, (uint8_t)(t - 1u));
    }
    uint8_t g = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 1u);
    mmx_dp_w8(s, 0x3Bu, g);
    if (g == 0u) {
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) & (uint8_t)~0x01u));
        s->a = s->a & 0xFF00u;
        armored_armadillo_anim_start(s);
    }
}

void armored_armadillo_sub_idle_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: armored_armadillo_idle_init(s); break;
    case 0x02u: armored_armadillo_idle_wait(s); break;
    case 0x04u: armored_armadillo_idle_guard(s); break;
    default: break;
    }
}

void armored_armadillo_fire_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    prng_next(s);
    uint8_t idx = (uint8_t)(s->a & 0x0Fu);
    mmx_dp_w8(s, 0x36u, mmx_rom_r8(s, 0x06u, (uint16_t)(0xC970u + idx)));
    s->a = (s->a & 0xFF00u) | 0x06u;
    armored_armadillo_anim_start(s);
}

void armored_armadillo_fire_step(MmxState *s) {
    object_anim_advance(s);
    uint8_t frame = mmx_dp_r8(s, OBJ_FRAME);
    if ((frame & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(frame & 0x7Fu));
        uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
        if ((af & 0x80u) != 0u) {
            object_face_player(s);
            if (mmx_dp_r8(s, 0x36u) == 0u) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
                mmx_dp_w8(s, 0x03u, 0x00u);
            }
        } else if (af != 0u) {
            mmx_dp_w8(s, 0x36u, (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u));
            enemy_shot_table_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
                mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x04u);
                mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, 0x00u);
                uint8_t dir = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u);
                mmx_wram_w8(s, (uint32_t)slot + 0x11u, dir);
                uint16_t dx = (dir != 0u) ? 0x000Fu : 0xFFF1u;
                mmx_wram_w16(s, (uint32_t)slot + 0x05u, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
                mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x000Eu));
                obj_list_1928_find_free(s);
                if (s->z) {
                    uint16_t eslot = s->x;
                    mmx_wram_w8(s, eslot, (uint8_t)(mmx_wram_r8(s, eslot) + 1u));
                    mmx_wram_w8(s, (uint32_t)eslot + 0x0Au, 0x10u);
                    mmx_wram_w8(s, (uint32_t)eslot + 0x0Bu, 0x0Fu);
                    mmx_wram_w8(s, (uint32_t)eslot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
                    mmx_wram_w16(s, (uint32_t)eslot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
                    mmx_wram_w16(s, (uint32_t)eslot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
                }
            }
            s->a = (s->a & 0xFF00u) | 0x33u;
            apu_queue_sound_at_object_long(s);
        }
    }
    armored_armadillo_detect_player_shot(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) | 0x01u));
        s->a = (s->a & 0xFF00u) | 0x09u;
        armored_armadillo_anim_start(s);
        mmx_dp_w8(s, 0x3Bu, 0x1Eu);
    }
}

void armored_armadillo_fire_guard(MmxState *s) {
    object_face_player(s);
    armored_armadillo_step_back(s);
    uint8_t g = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - 1u);
    mmx_dp_w8(s, 0x3Bu, g);
    if (g != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) & (uint8_t)~0x01u));
    if (mmx_dp_r8(s, 0x36u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        s->a = s->a & 0xFF00u;
        armored_armadillo_anim_start(s);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (s->a & 0xFF00u) | 0x06u;
    armored_armadillo_anim_start(s);
}

void armored_armadillo_sub_fire_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: armored_armadillo_fire_init(s); break;
    case 0x02u: armored_armadillo_fire_step(s); break;
    case 0x04u: armored_armadillo_fire_guard(s); break;
    default: break;
    }
}

void armored_armadillo_release_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (s->a & 0xFF00u) | 0x0Au;
    armored_armadillo_anim_start(s);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x80u);
    s->a = (s->a & 0xFF00u) | 0x4Eu;
    apu_queue_sound_at_object_long(s);
}

void armored_armadillo_release_fire(MmxState *s) {
    armored_armadillo_step_back(s);
    object_anim_advance(s);
    uint8_t frame = mmx_dp_r8(s, OBJ_FRAME);
    if ((frame & 0x80u) == 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(frame & 0x7Fu));
    uint16_t set_idx = (uint16_t)((uint8_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu) + 0x90u));
    s->y = (uint16_t)(set_idx << 1);
    s->x = 0x0050u;
    if ((mmx_wram_r16(s, WRAM_PLAYER_HEALTH) & 0x007Fu) != 0u) {
        palette_load_set_at(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        return;
    }
    for (uint8_t i = 0x08u; i > 0u; i--) {
        mmx_dp_w8(s, 0x3Du, i);
        enemy_shot_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x04u);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, i);
        mmx_wram_w8(s, (uint32_t)slot + 0x11u, 0x00u);
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_dp_w8(s, 0x3Du, (uint8_t)(i - 1u));
    }
    mmx_dp_w8(s, 0x03u, 0x04u);
    mmx_dp_w8(s, 0x34u, 0x1Eu);
    mmx_dp_w8(s, 0x37u, 0x00u);
    s->a = (s->a & 0xFF00u) | 0x02u;
    apu_queue_sound_at_object_long(s);
}

void armored_armadillo_release_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        s->a = s->a & 0xFF00u;
        armored_armadillo_anim_start(s);
    }
}

void armored_armadillo_sub_release_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: armored_armadillo_release_init(s); break;
    case 0x02u: armored_armadillo_release_fire(s); break;
    case 0x04u: armored_armadillo_release_wait(s); break;
    default: break;
    }
}

static void armored_armadillo_shock_init_common(MmxState *s) {
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0xFF00u : 0x0100u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC94Fu);
    s->a = 0xC94Fu;
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w8(s, 0x37u, 0x00u);
}

void armored_armadillo_shock_init_short(MmxState *s) {
    s->a = (s->a & 0xFF00u) | 0x07u;
    armored_armadillo_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x04u);
    mmx_dp_w8(s, 0x3Au, 0x14u);
    armored_armadillo_shock_init_common(s);
}

void armored_armadillo_shock_init_strip(MmxState *s) {
    s->a = (s->a & 0xFF00u) | 0x08u;
    armored_armadillo_anim_start(s);
    mmx_dp_w8(s, 0x03u, 0x08u);
    mmx_dp_w8(s, 0x3Au, 0x5Au);
    armored_armadillo_shock_init_common(s);
}

void armored_armadillo_shock_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
        mmx_dp_w8(s, 0x2Fu, 0x00u);
    }
    uint8_t t = mmx_dp_r8(s, 0x3Au);
    if (t != 0u) {
        mmx_dp_w8(s, 0x3Au, (uint8_t)(t - 1u));
    }
}

void armored_armadillo_shock_recover(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    uint8_t t = mmx_dp_r8(s, 0x3Au);
    if (t != 0u) {
        mmx_dp_w8(s, 0x3Au, (uint8_t)(t - 1u));
        return;
    }
    if (mmx_dp_r8(s, 0x36u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x02u);
        s->a = (s->a & 0xFF00u) | 0x06u;
        armored_armadillo_anim_start(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, 0x03u, 0x00u);
}

void armored_armadillo_shock_strip_armor(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    uint8_t t = mmx_dp_r8(s, 0x3Au);
    if (t != 0u) {
        mmx_dp_w8(s, 0x3Au, (uint8_t)(t - 1u));
        return;
    }
    armored_armadillo_spawn_armor_pieces(s);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, 0x33u) + 1u));
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    s->a = s->a & 0xFF00u;
    armored_armadillo_anim_start(s);
}

void armored_armadillo_shock_anim(MmxState *s) {
    object_anim_advance(s);
    uint8_t frame = mmx_dp_r8(s, OBJ_FRAME);
    if ((frame & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(frame & 0x7Fu));
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
            s->a = (s->a & 0xFF00u) | 0x47u;
            apu_queue_sound_at_object_long(s);
        }
    }
    uint8_t t = mmx_dp_r8(s, 0x3Au);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
        t = 0x14u;
    }
    mmx_dp_w8(s, 0x3Au, (uint8_t)(t - 1u));
}

void armored_armadillo_sub_shock_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: armored_armadillo_shock_init_short(s); break;
    case 0x02u: armored_armadillo_shock_init_strip(s); break;
    case 0x04u: armored_armadillo_shock_fall(s); break;
    case 0x06u: armored_armadillo_shock_recover(s); break;
    case 0x08u: armored_armadillo_shock_anim(s); break;
    case 0x0Au: armored_armadillo_shock_fall(s); break;
    case 0x0Cu: armored_armadillo_shock_strip_armor(s); break;
    default: break;
    }
}

void armored_armadillo_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: armored_armadillo_sub_roll_dispatch(s); break;
    case 0x02u: armored_armadillo_sub_fire_dispatch(s); break;
    case 0x04u: armored_armadillo_sub_idle_dispatch(s); break;
    case 0x06u: armored_armadillo_sub_release_dispatch(s); break;
    case 0x08u: armored_armadillo_sub_shock_dispatch(s); break;
    default: break;
    }
    mmx_dp_w8(s, 0x39u, mmx_dp_r8(s, 0x27u));
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x35u)));
    uint8_t f37 = mmx_dp_r8(s, 0x37u);
    uint8_t tbl;
    if ((f37 & 0x80u) != 0u) {
        tbl = (mmx_dp_r8(s, 0x33u) == 0u) ? 0x00u : 0x0Bu;
    } else {
        tbl = ((f37 & 0x01u) != 0u) ? 0x00u : 0x0Bu;
    }
    mmx_dp_w8(s, 0x28u, tbl);
    uint8_t inv = mmx_dp_r8(s, 0x38u);
    if (inv != 0u) {
        inv = (uint8_t)(inv - 1u);
        mmx_dp_w8(s, 0x38u, inv);
        if (!(mmx_dp_r8(s, OBJ_SUB_STATE) == 0x08u && mmx_dp_r8(s, 0x03u) >= 0x08u)) {
            if ((inv & 0x04u) != 0u) {
                mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
            }
        }
    }
    enemy_test_player_shots(s);
    if (s->v) {
        mmx_dp_w8(s, 0x3Cu, (uint8_t)(mmx_dp_r8(s, 0x3Cu) + 2u));
        mmx_dp_w8(s, 0x3Bu, 0x01u);
        if ((mmx_dp_r8(s, 0x37u) & 0x01u) != 0u) {
            uint8_t w = mmx_wram_r8(s, 0x1F1Du);
            if (w == 0x01u || w == 0x02u || w == 0x03u) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
                mmx_dp_w8(s, 0x03u, 0x00u);
            }
        }
    } else if (!s->z) {
        if (mmx_dp_r8(s, 0x38u) != 0u) {
            mmx_dp_w8(s, 0x27u, mmx_dp_r8(s, 0x39u));
        } else {
            mmx_dp_w8(s, 0x38u, 0x3Cu);
            if (!(mmx_dp_r8(s, OBJ_SUB_STATE) == 0x00u && mmx_dp_r8(s, 0x03u) < 0x0Cu)) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
                mmx_dp_w8(s, 0x03u, 0x00u);
                uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x40u);
                attr |= mmx_wram_r8(s, 0x1F1Bu);
                mmx_dp_w8(s, OBJ_ATTR, attr);
                if (mmx_dp_r8(s, 0x33u) == 0u) {
                    uint8_t w = mmx_wram_r8(s, 0x1F1Du);
                    if (w == 0x0Cu || w == 0x15u) {
                        mmx_dp_w8(s, 0x03u, 0x02u);
                        mmx_dp_w8(s, 0x38u, 0xB4u);
                    }
                }
            }
            s->a = (s->a & 0xFF00u) | 0x13u;
            apu_queue_sound_at_object_long(s);
            if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
                mmx_dp_w8(s, OBJ_STATE, 0x06u);
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                mmx_dp_w8(s, 0x03u, 0x00u);
                mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x01u);
                mmx_wram_w8(s, 0x1F0Cu, 0x01u);
                s->a = (s->a & 0xFF00u) | 0x07u;
                armored_armadillo_anim_start(s);
                mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x08u));
                object_update_visibility(s);
                return;
            }
        }
    }
    enemy_contact_damage(s);
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, 0x30u, 0x01u);
    }
    object_update_visibility(s);
}

void armored_armadillo_state_defeat(MmxState *s) {
    boss_defeat_step(s);
    if (s->n) {
        if (mmx_wram_r8(s, WRAM_LEVEL_ID) >= 0x09u) {
            s->a = (s->a & 0xFF00u) | 0x1Cu;
            apu_play_song_long(s);
            s->a = (s->a & 0xFF00u) | 0xF5u;
            s->y = 0x03u;
            apu_queue_command_long(s);
        }
        object_delete_keep_record(s);
        return;
    }
    if (mmx_wram_r8(s, WRAM_OBJ_HOLD_ENEMIES) == 0u) {
        object_anim_advance(s);
    }
    if (mmx_dp_r8(s, 0x03u) < 0x14u) {
        object_update_visibility(s);
    }
}

void boss_armored_armadillo(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: armored_armadillo_state_init(s); break;
    case 0x02u: armored_armadillo_state_intro(s); break;
    case 0x04u: armored_armadillo_state_active(s); break;
    case 0x06u: armored_armadillo_state_defeat(s); break;
    default: break;
    }
}

void enemy_shot_type_04(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x28u, 0x01u);
        mmx_dp_w8(s, OBJ_TILE_BASE, 0x40u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x28u));
        mmx_dp_w8(s, OBJ_ANIM, 0x63u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
        uint8_t param = mmx_dp_r8(s, OBJ_PARAM);
        if (param != 0u) {
            uint8_t x = (uint8_t)((param - 1u) << 4);
            mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + x)) << 2));
            mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + x)) << 2));
            mmx_dp_w16(s, OBJ_HITBOX, 0xC959u);
            mmx_dp_w8(s, 0x26u, 0x06u);
            mmx_dp_w8(s, 0x27u, 0x01u);
            s->a = 0xC903u;
            object_anim_start(s);
        } else {
            mmx_dp_w8(s, 0x26u, 0x04u);
            mmx_dp_w8(s, 0x27u, 0x01u);
            uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0300u : 0xFD00u;
            mmx_dp_w16(s, OBJ_X_SPEED, vx);
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
            mmx_dp_w16(s, OBJ_HITBOX, 0xC959u);
            s->a = 0xC902u;
            object_anim_start(s);
        }
    }
    object_anim_advance(s);
    object_apply_speed(s);
    enemy_contact_damage(s);
    if (!s->z) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}
