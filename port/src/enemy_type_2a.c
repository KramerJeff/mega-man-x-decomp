#include "mmx_routines.h"

void enemy_type_2a(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_2a_state_init(s); break;
    case 0x02u: enemy_2a_state_idle(s); break;
    case 0x04u: enemy_2a_state_move_a(s); break;
    case 0x06u: enemy_2a_state_move_b(s); break;
    case 0x08u: enemy_2a_state_fall(s); break;
    case 0x0Au: enemy_2a_state_burn(s); break;
    default: break;
    }

    bool die_now = (mmx_dp_r8(s, 0x3Bu) != 0u);
    if (!die_now && mmx_dp_r8(s, 0x27u) != 0u) {
        enemy_test_player_shots(s);
        if ((s->a & 0xFFu) != 0u) {
            if ((mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
                die_now = true;
            } else {
                mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xF1u));
            }
        } else {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x34u)));
        }
        if (!die_now && mmx_dp_r8(s, OBJ_PARAM) == 0u && mmx_dp_r8(s, 0x39u) == 0u) {
            enemy_contact_damage(s);
        }
    }

    if (die_now) {
        mmx_wram_w8(s, WRAM_SCRATCH, ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0Du : 0x09u);
        s->y = 0x03u;
        enemy_2a_spawn_pieces(s);
        object_spawn_effect_here(s);
        if (mmx_dp_r8(s, 0x3Bu) == 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            enemy_drop_item(s);
        }
        object_delete_keep_record(s);
        return;
    }

    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_keep_record(s);
    }
}

void enemy_2a_state_init(MmxState *s) {
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        enemy_2a_init_alt(s);
    } else {
        enemy_init_common(s);
    }
    mmx_dp_w8(s, OBJ_TYPE, 0x2Au);
    uint8_t attr = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x08u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x34u, (uint8_t)(attr & 0x0Eu));
    mmx_dp_w8(s, 0x27u, (mmx_dp_r8(s, OBJ_PARAM) == 0u) ? 0x08u : 0x0Cu);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x33u, 0x01u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x00u);
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    mmx_dp_w8(s, 0x38u, 0x00u);
    mmx_dp_w8(s, 0x3Au, 0x04u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        object_face_player_bank_07(s);
        mmx_dp_w16(s, OBJ_HITBOX, 0xCE16u);
    } else {
        mmx_dp_w16(s, OBJ_HITBOX, 0xCE2Au);
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE80u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
    s->a = 0xFE00u;
    object_anim_start(s);
}

void enemy_2a_state_idle(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u || mmx_dp_r8(s, 0x39u) != 0u) {
        object_solid_push_player(s);
        uint16_t s6 = mmx_wram_r16(s, WRAM_SCRATCH + 6u);
        if (s6 < 0x0008u && (mmx_wram_r16(s, WRAM_SCRATCH + 2u) & 0x8000u) == 0u) {
            if (s6 >= 0x0004u) {
                s6 = 0x0003u;
                mmx_wram_w16(s, WRAM_SCRATCH + 6u, s6);
            }
            mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) - s6));
            if ((mmx_wram_r8(s, WRAM_PLAYER_TERRAIN_FLAGS) & 0x04u) != 0u) {
                enemy_contact_damage(s);
            }
        }
    }
    object_apply_accel_down(s);
    if ((mmx_dp_r8(s, 0x2Cu) & 0x7Fu) != 0u) {
        object_carry_player(s);
    }
    object_collide_terrain(s);
    if (mmx_dp_r8(s, 0x2Eu) == 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u && mmx_dp_r8(s, 0x39u) == 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
    }
    enemy_2a_collide_terrain(s);
    if (mmx_dp_r8(s, 0x38u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0xC0u);
        prng_next(s);
        mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(s->a & 0x07u));
        s->y = 0x03u;
        enemy_2a_spawn_pieces(s);
    }
}

void enemy_2a_state_move_a(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u || mmx_dp_r8(s, 0x39u) != 0u) {
        object_solid_push_player(s);
    }
    enemy_2a_collide_terrain(s);
    if ((s->a & 0xFFu) != 0u) {
        enemy_2a_test_crusher_hit(s);
        if (mmx_dp_r8(s, 0x39u) == 0u) {
            uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
            if (af == 0x80u) {
                mmx_dp_w8(s, OBJ_STATE, 0x06u);
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
                object_anim_start(s);
                mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) + 1u));
            } else {
                if (af != 0u) {
                    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0040u : 0xFFC0u;
                    mmx_dp_w16(s, OBJ_X_SPEED, vx);
                    object_apply_speed_x(s);
                }
                object_anim_advance(s);
            }
        }
    }
    if ((mmx_dp_r8(s, 0x2Cu) & 0x7Fu) != 0u) {
        object_carry_player(s);
    }
}

void enemy_2a_state_move_b(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u || mmx_dp_r8(s, 0x39u) != 0u) {
        object_solid_push_player(s);
    }
    enemy_2a_collide_terrain(s);
    if ((s->a & 0xFFu) != 0u) {
        if (mmx_dp_r8(s, 0x35u) != 0u) {
            object_anim_advance(s);
        } else {
            enemy_2a_test_crusher_hit(s);
            if (mmx_dp_r8(s, 0x39u) == 0u) {
                if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
                    if (mmx_dp_r8(s, 0x36u) == 0u) {
                        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
                        mmx_dp_w8(s, 0x33u, t);
                        if (t != 0u) {
                            object_anim_advance(s);
                            goto finish_carry;
                        }
                        object_face_player_bank_07(s);
                        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
                        object_anim_start(s);
                        mmx_dp_w8(s, 0x36u, 0x01u);
                    }
                    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) == 0x80u) {
                        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
                        object_anim_start(s);
                        mmx_dp_w8(s, 0x36u, 0x00u);
                        mmx_dp_w8(s, 0x33u, 0x50u);
                        enemy_shot_table_find_free(s);
                        if (s->z) {
                            uint16_t slot = s->x;
                            mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
                            mmx_wram_w8(s, slot + 0x0Au, 0x13u);
                            mmx_wram_w8(s, slot + 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 69u));
                            mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 69u) & 0xF9u));
                            mmx_wram_w8(s, slot + 0x0Bu, 0x09u);
                            mmx_wram_w8(s, slot + 0x16u, 0x42u);
                            mmx_wram_w8(s, slot + 0x28u, 0x01u);
                            uint16_t vx, dx;
                            if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
                                vx = 0x0400u;
                                dx = 0x0019u;
                            } else {
                                vx = 0xFC00u;
                                dx = 0xFFE7u;
                            }
                            mmx_wram_w16(s, slot + 0x1Au, vx);
                            mmx_wram_w16(s, slot + 0x05u, (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
                            mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0004u));
                            mmx_wram_w16(s, slot + 0x20u, 0xCE3Eu);
                            s->a = 0xCE55u;
                            apu_queue_sound_at_object_long(s);
                        }
                    }
                }
                object_anim_advance(s);
            }
        }
    }
finish_carry:
    if ((mmx_dp_r8(s, 0x2Cu) & 0x7Fu) != 0u) {
        object_carry_player(s);
    }
}

void enemy_2a_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, 0x2Eu) == 0u) {
        object_anim_advance(s);
        return;
    }
    if (mmx_dp_r8(s, 0x37u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        if (mmx_dp_r8(s, OBJ_PARAM) == 0u && mmx_dp_r8(s, 0x39u) == 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            object_anim_start(s);
        }
        return;
    }
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
    } else {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x02u);
        object_anim_start(s);
    }
}

void enemy_2a_state_burn(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 15u) & 0x40u) != 0u) {
        mmx_dp_w8(s, 0x3Bu, 0x01u);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x33u) - 1u);
    mmx_dp_w8(s, 0x33u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x33u, 0x01u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x0Au));
        mmx_wram_w16(s, WRAM_SCRATCH, 0xFFE8u);
        enemy_2a_spawn_obj_1928_31(s);
    }
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    object_solid_push_player(s);
    object_apply_accel_down(s);
    if ((mmx_dp_r8(s, 0x2Cu) & 0x7Fu) != 0u) {
        object_carry_player(s);
    }
}

void enemy_2a_spawn_pieces(MmxState *s) {
    int y = (int)(int8_t)(s->y & 0xFFu);
    for (;;) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x28u);
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)((uint8_t)y + mmx_wram_r8(s, WRAM_SCRATCH)));
        if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
            mmx_wram_w8(s, slot + 0x02u, (uint8_t)(mmx_wram_r8(s, slot + 0x02u) + 1u));
        } else {
            mmx_wram_w8(s, slot + 0x02u, 0x00u);
        }
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, 0x34u) | mmx_dp_r8(s, OBJ_ATTR)));
        uint8_t tb = (mmx_dp_r8(s, OBJ_PARAM) == 0u)
            ? mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 69u)
            : mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 71u);
        mmx_wram_w8(s, slot + 0x18u, tb);
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        y--;
        if (y < 0) {
            break;
        }
    }
}

void enemy_2a_collide_terrain(MmxState *s) {
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    object_collide_terrain(s);
    uint8_t vt = mmx_dp_r8(s, 0x2Eu);
    if (vt == 0x00u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE80u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0x02u &&
            mmx_dp_r8(s, OBJ_PARAM) == 0u &&
            mmx_dp_r8(s, 0x39u) == 0u) {
            s->a = 0x0001u;
            object_anim_start(s);
        }
        s->a = (uint16_t)(s->a & 0xFF00u);
        s->z = true;
        return;
    }
    if (vt == 0x3Eu || vt == 0x33u || vt == 0x3Fu) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFFA0u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x10u);
        mmx_dp_w8(s, 0x33u, 0x07u);
        mmx_dp_w8(s, 0x38u, 0x01u);
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    s->z = false;
}

void enemy_2a_init_alt(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ANIM, 0x45u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 71u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 71u));
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
}

void enemy_2a_test_crusher_hit(MmxState *s) {
    enemy_test_other_enemies(s);
    if (s->z || (s->a & 0xFFu) != 0x39u) {
        return;
    }
    uint16_t other = mmx_wram_r16(s, WRAM_SCRATCH);
    if (mmx_wram_r8(s, other + 0x01u) != 0x06u) {
        return;
    }
    uint8_t anim = (mmx_dp_r8(s, OBJ_PARAM) == 0u) ? 0x04u : 0x01u;
    s->a = (uint16_t)((s->a & 0xFF00u) | anim);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_HITBOX, (mmx_dp_r8(s, OBJ_PARAM) == 0u) ? 0xCE20u : 0xCE34u);
    mmx_dp_w8(s, 0x35u, (uint8_t)(mmx_dp_r8(s, 0x35u) + 1u));
    mmx_dp_w8(s, 0x39u, 0x01u);
    s->a = 0xCE3Eu;
    apu_queue_sound_at_object_long(s);
    prng_next(s);
    mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(s->a & 0x07u));
    s->y = 0x03u;
    enemy_2a_spawn_pieces(s);
}

void enemy_2a_spawn_obj_1928_31(MmxState *s) {
    for (;;) {
        uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x3Au) - 1u);
        mmx_dp_w8(s, 0x3Au, rem);
        if (rem == 0u) {
            break;
        }
        uint16_t off = (uint16_t)(mmx_wram_r16(s, WRAM_SCRATCH) + 0x000Cu);
        mmx_wram_w16(s, WRAM_SCRATCH, off);
        prng_next(s);
        uint16_t dy = (uint16_t)(s->a & 0x0008u);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, dy);
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, slot + 0x0Au, 0x31u);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0010u - dy));
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + off));
    }
    mmx_dp_w8(s, 0x3Au, 0x01u);
}
