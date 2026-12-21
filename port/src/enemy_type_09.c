#include "mmx_routines.h"

void enemy_type_09(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x33u)));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_09_state_init(s); break;
    case 0x02u: enemy_09_state_1(s); break;
    case 0x04u: enemy_09_state_2(s); break;
    case 0x06u: enemy_09_state_wait_turn(s); break;
    case 0x08u: enemy_09_state_3(s); break;
    case 0x0Au: enemy_09_state_die(s); break;
    default: break;
    }

    if (mmx_dp_r8(s, 0x39u) == 0u) {
        mmx_dp_w8(s, 0x28u, 0x00u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC70Bu);
        enemy_contact_damage(s);
        enemy_test_player_shots(s);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC701u);
    }

    uint8_t dmg_mode = 0x06u;
    uint8_t inv = mmx_dp_r8(s, 0x3Au);
    if (inv != 0u) {
        mmx_dp_w8(s, 0x3Au, (uint8_t)(inv - 1u));
        dmg_mode = 0x05u;
    }
    mmx_dp_w8(s, 0x28u, dmg_mode);
    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    if ((s->a & 0xFFu) != 0u) {
        if ((s->a & 0x80u) != 0u) {
            mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) + 1u));
            mmx_dp_w8(s, OBJ_STATE, 0x0Au);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            if (mmx_dp_r8(s, 0x38u) != 0u) {
                player_set_sub_state_8(s);
            }
        }
        if (mmx_dp_r8(s, 0x3Au) == 0u) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
            mmx_dp_w8(s, 0x3Au, 0x1Eu);
        }
    }

    enemy_09_spawn_damage_smoke(s);
    object_update_visibility(s);
}

void enemy_09_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x27u, 0x40u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x38u, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    mmx_dp_w8(s, 0x3Au, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC701u);
    s->a = 0xC704u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
}

void enemy_09_state_1(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_09_state_1_jump_init(s); break;
    case 0x02u: enemy_09_state_1_anim(s); break;
    case 0x04u: enemy_09_state_1_rise(s); break;
    default: break;
    }
}

void enemy_09_state_1_jump_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    object_face_player(s);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0618u);
    uint16_t vx = (uint16_t)((uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS)) << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
    s->a = (uint16_t)((vx & 0xFF00u) | 0x02u);
    object_anim_start(s);
    enemy_09_state_1_anim(s);
}

void enemy_09_state_1_anim(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        object_apply_accel_down(s);
        object_collide_terrain(s);
    }
}

void enemy_09_state_1_rise(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void enemy_09_state_2(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_09_state_2_fall_init(s); break;
    case 0x02u: enemy_09_state_2_fall(s); break;
    case 0x04u: enemy_09_state_2_land(s); break;
    default: break;
    }
}

void enemy_09_state_2_fall_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
    enemy_09_state_2_fall(s);
}

void enemy_09_state_2_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
        object_anim_start(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x10u);
        camera_shake_y_start(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Au);
        apu_queue_sound_at_object_long(s);
    }
}

void enemy_09_state_2_land(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
    }
}

void enemy_09_state_wait_turn(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    }
    object_face_player(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        enemy_09_probe_wall_ahead(s);
        if (!s->c) {
            uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
            uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
            uint16_t dx = (ox >= px) ? (uint16_t)(ox - px) : (uint16_t)(px - ox);
            if (dx < 0x0080u) {
                uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
                uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
                if (oy < py || (uint16_t)(oy - py) < 0x0080u) {
                    prng_next(s);
                    if ((s->a & 0x1Fu) < 0x16u) {
                        mmx_dp_w8(s, OBJ_STATE, 0x08u);
                    }
                }
            }
        }
    }
    object_anim_advance(s);
}

void enemy_09_state_3(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_09_state_3_init(s); break;
    case 0x02u: enemy_09_state_3_spawn_low(s); break;
    case 0x04u: enemy_09_state_3_wait_shot(s); break;
    case 0x06u: enemy_09_state_3_spawn_high(s); break;
    case 0x08u: enemy_09_state_3_wait_flag(s); break;
    case 0x0Au: enemy_09_state_3_end_anim(s); break;
    default: break;
    }
}

void enemy_09_state_3_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    object_face_player(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    object_anim_start(s);
}

void enemy_09_state_3_spawn_low(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x07u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        mmx_wram_w8(s, slot + 0x28u, 0x00u);
        s->x = slot;
        enemy_09_set_shot_mode(s);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x000Bu));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
        mmx_dp_w8(s, 0x39u, (uint8_t)(mmx_dp_r8(s, 0x39u) + 1u));
        return;
    }
    mmx_dp_w8(s, 0x36u, (uint8_t)(mmx_dp_r8(s, 0x36u) + 1u));
}

void enemy_09_state_3_wait_shot(MmxState *s) {
    object_anim_advance(s);
    uint8_t f = mmx_dp_r8(s, 0x36u);
    if (f == 0u) {
        return;
    }
    if ((f & 0x80u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Bu);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x39u, 0x00u);
        enemy_09_carry_player(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x34u, 0x3Cu);
}

void enemy_09_state_3_spawn_high(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        enemy_09_carry_player(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x07u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x80u);
        mmx_wram_w8(s, slot + 0x26u, 0x00u);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x000Bu));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x0Cu, s->dp);
        mmx_dp_w8(s, 0x39u, (uint8_t)(mmx_dp_r8(s, 0x39u) + 1u));
        mmx_dp_w8(s, 0x38u, 0x00u);
        return;
    }
    mmx_dp_w8(s, 0x36u, (uint8_t)(mmx_dp_r8(s, 0x36u) + 1u));
    if (mmx_dp_r8(s, 0x38u) != 0u) {
        player_set_sub_state_8(s);
        return;
    }
    enemy_09_carry_player(s);
}

void enemy_09_state_3_wait_flag(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, 0x36u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x39u, 0x00u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
    }
}

void enemy_09_state_3_end_anim(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void enemy_09_state_die(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, 0x34u, 0x78u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
    }
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFE1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, 0x0003u);
    object_spawn_effect_random(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        object_delete_keep_record(s);
    }
}

void enemy_09_probe_wall_ahead(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x0Cu);
    uint8_t facing = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u);
    mmx_dp_w8(s, OBJ_PROBE_X, (facing != 0u) ? 0x16u : 0xEAu);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        s->c = true;
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (facing != 0u) ? 0x26u : 0xDAu);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) >= 0x34u) {
        s->c = true;
        return;
    }
    mmx_dp_w8(s, OBJ_PROBE_X, (facing != 0u) ? 0x36u : 0xCAu);
    object_probe_tile_long(s);
    s->c = ((s->a & 0xFFu) >= 0x34u);
}

void enemy_09_set_shot_mode(MmxState *s) {
    uint16_t slot = s->x;
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        prng_next(s);
        uint8_t r = (uint8_t)(s->a & 0xFFu);
        if ((r & 0x01u) == 0u || (r & 0x08u) == 0u) {
            mmx_wram_w8(s, slot + 0x26u, 0xFFu);
            return;
        }
    }
    mmx_wram_w8(s, slot + 0x26u, 0x02u);
}

void enemy_09_carry_player(MmxState *s) {
    uint8_t idx = (uint8_t)((uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) - 2u) << 1);
    uint16_t dx = mmx_rom_r16(s, 0x86u, (uint16_t)(0xC70Fu + idx));
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        dx = (uint16_t)(0u - dx);
    }
    mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
    uint16_t dy = mmx_rom_r16(s, 0x86u, (uint16_t)(0xC717u + idx));
    mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(dy + mmx_dp_r16(s, OBJ_Y_POS)));
}

void enemy_09_spawn_damage_smoke(MmxState *s) {
    uint8_t hp = (uint8_t)(mmx_dp_r8(s, 0x27u) & 0x7Fu);
    if (hp >= 0x20u) {
        return;
    }
    uint8_t cnt = (uint8_t)(mmx_dp_r8(s, 0x35u) + 1u);
    mmx_dp_w8(s, 0x35u, cnt);
    uint8_t base = (hp >= 0x10u) ? (uint8_t)(hp - 0x10u) : 0x00u;
    uint8_t thresh = (uint8_t)((base << 1) + 0x0Cu);
    if (thresh >= cnt) {
        return;
    }
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x09u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x80u);
        mmx_wram_w8(s, WRAM_SCRATCH + 1u, 0x00u);
        mmx_wram_w8(s, WRAM_SCRATCH + 3u, 0x00u);
        prng_next(s);
        mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(s->a & 0x0Fu));
        prng_next(s);
        uint8_t r2 = (uint8_t)(s->a & 0xFFu);
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, r2);
        mmx_wram_w8(s, WRAM_SCRATCH + 4u, r2);
        uint16_t nx;
        if ((r2 & 0x80u) != 0u) {
            mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 2u) & 0x000Fu));
            nx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_SCRATCH + 2u));
        } else {
            nx = (uint16_t)((mmx_wram_r16(s, WRAM_SCRATCH + 2u) & 0x000Fu) + mmx_dp_r16(s, OBJ_X_POS));
        }
        mmx_wram_w16(s, slot + 0x05u, nx);
        uint16_t ny = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_SCRATCH) - 0x0006u);
        mmx_wram_w16(s, slot + 0x08u, ny);
        mmx_wram_w16(s, slot + 0x1Au, s->dp);
        mmx_wram_w16(s, slot + 0x0Cu, (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH + 4u) & 0x0080u));
    }
    mmx_dp_w8(s, 0x35u, 0x00u);
}
