#include "mmx_routines.h"

void apu_play_song_long(MmxState *s) {
    (void)s;
}

void flame_mammoth_push_oil_pools(MmxState *s) {
    if (mmx_dp_r8(s, 0x36u) == 0u) {
        return;
    }
    uint16_t slot = 0x1428u;
    do {
        if (mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) != 0u &&
            mmx_wram_r8(s, (uint32_t)(slot + OBJ_TYPE)) == 0x21u) {
            uint16_t dist;
            bool ge;
            if (mmx_dp_r8(s, 0x38u) & 1u) {
                uint16_t ox = mmx_wram_r16(s, (uint32_t)(slot + OBJ_X_POS));
                uint16_t bound = mmx_wram_r16(s, 0x1E5Eu);
                ge = (ox >= bound);
                dist = (uint16_t)(ox - bound);
            } else {
                uint16_t bound = (uint16_t)(mmx_wram_r16(s, 0x1E60u) + 0x0100u);
                uint16_t ox = mmx_wram_r16(s, (uint32_t)(slot + OBJ_X_POS));
                ge = (bound >= ox);
                dist = (uint16_t)(bound - ox);
            }
            if (ge && dist < 0x0040u) {
                mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
                mmx_dp_w8(s, 0x3Bu, 0x06u);
                mmx_dp_w8(s, 0x3Cu, 0x01u);
                mmx_dp_w8(s, 0x03u, 0x00u);
                return;
            }
        }
        slot = (uint16_t)(slot + 0x0040u);
    } while (slot < 0x0040u);
}

static void flame_mammoth_pick_attack(MmxState *s) {
    for (;;) {
        mmx_dp_w8(s, 0x03u, 0x00u);
        if ((uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y)) < 0x0070u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            if (mmx_dp_r8(s, 0x3Bu) != 0u) {
                mmx_dp_w8(s, 0x3Bu, 0x00u);
                mmx_dp_w8(s, 0x3Cu, 0x01u);
            } else {
                mmx_dp_w8(s, 0x3Cu, (uint8_t)(mmx_dp_r8(s, 0x3Cu) + 1u));
            }
            return;
        }
        for (;;) {
            uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
            uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
            uint16_t dist = (ox >= px) ? (uint16_t)(ox - px) : (uint16_t)(px - ox);
            uint8_t base = 0x00u;
            if (dist >= 0x0080u) {
                base = 0x20u;
            } else if ((uint8_t)(dist & 0xFFu) >= 0x50u) {
                base = 0x10u;
            }
            if (mmx_dp_r8(s, 0x36u) == 0u) {
                base = (uint8_t)(base + 0x30u);
            }
            mmx_wram_w8(s, WRAM_SCRATCH, base);
            prng_next(s);
            uint8_t idx = (uint8_t)((s->a & 0x0Fu) + base);
            uint8_t pick = mmx_rom_r8(s, 0x06u, (uint16_t)(0xC843u + idx));
            mmx_dp_w8(s, OBJ_SUB_STATE, pick);
            if (pick == 0x02u) {
                uint8_t cnt = 0x02u;
                mmx_wram_w8(s, WRAM_SCRATCH, cnt);
                bool too_many = false;
                for (uint16_t slot = 0x1428u; slot < 0x1628u; slot = (uint16_t)(slot + 0x0040u)) {
                    if (mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) != 0u &&
                        mmx_wram_r8(s, (uint32_t)(slot + OBJ_TYPE)) == 0x21u) {
                        cnt = (uint8_t)(cnt - 1u);
                        mmx_wram_w8(s, WRAM_SCRATCH, cnt);
                        if (cnt == 0u) {
                            too_many = true;
                            break;
                        }
                    }
                }
                if (too_many) {
                    break;
                }
            }
            uint8_t sub = mmx_dp_r8(s, OBJ_SUB_STATE);
            if (sub != mmx_dp_r8(s, 0x3Bu)) {
                mmx_dp_w8(s, 0x3Bu, sub);
                mmx_dp_w8(s, 0x3Cu, 0x01u);
            } else {
                uint8_t rep = mmx_dp_r8(s, 0x3Cu);
                if (rep >= 0x03u && mmx_dp_r8(s, 0x36u) != 0u) {
                    continue;
                }
                mmx_dp_w8(s, 0x3Cu, (uint8_t)(rep + 1u));
            }
            flame_mammoth_push_oil_pools(s);
            return;
        }
    }
}

void flame_mammoth_check_quake_stun(MmxState *s) {
    uint8_t q = mmx_dp_r8(s, 0x3Au);
    if (q == 0u || (q & 0x80u) != 0u) {
        return;
    }
    if ((mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) | mmx_wram_r8(s, 0x1F0Cu)) == 0u &&
        (mmx_wram_r8(s, 0x0C06u) & 0x04u) != 0u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | q);
        player_set_sub_state_36(s);
        mmx_dp_w8(s, 0x3Au, 0x00u);
        return;
    }
    mmx_dp_w8(s, 0x3Au, (uint8_t)(q - 1u));
}

void flame_mammoth_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        boss_exit_if_beaten(s);
        if (!s->z) {
            object_delete_keep_record(s);
            return;
        }
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        mmx_dp_w8(s, 0x36u, 0x03u);
        mmx_dp_w8(s, 0x38u, 0x02u);
        mmx_dp_w8(s, 0x3Au, 0x00u);
        mmx_dp_w8(s, 0x35u, 0x00u);
        mmx_dp_w8(s, 0x39u, 0x00u);
        enemy_table_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x0Eu);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
        mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) + 1u));
        player_set_sub_state_1e(s);
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x2Eu);
            apu_play_song_long(s);
        }
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    enemy_init_common(s);
    mmx_dp_w8(s, 0x33u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC839u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x3Bu, 0x00u);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
}

void flame_mammoth_intro_setup(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x37u, 0x06u);
    mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, 0x00u);
    mmx_wram_w16(s, 0x1E60u, (uint16_t)(mmx_wram_r16(s, 0x1E60u) + 0x0070u));
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0x0040u));
    uint16_t rx = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    mmx_wram_w16(s, 0x1E74u, rx);
    mmx_wram_w16(s, 0x1E76u, rx);
}

void flame_mammoth_intro_wait_player(MmxState *s) {
    object_collide_terrain(s);
    if ((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_PLAYER_X_POS)) < 0x0080u) {
        mmx_wram_w16(s, 0x1F0Eu, s->dp);
        mmx_wram_w8(s, 0x0C0Cu, (uint8_t)(mmx_wram_r8(s, 0x0C0Cu) + 1u));
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        s->a = (uint16_t)((s->dp & 0xFF00u) | 0x0Cu);
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x13u);
    }
}

void flame_mammoth_intro_pose(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
}

void flame_mammoth_intro_fill_health(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) + 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t & 1u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
        apu_queue_sound_long(s);
        uint8_t hp = (uint8_t)((mmx_dp_r8(s, 0x27u) & 0x7Fu) + 1u);
        mmx_dp_w8(s, 0x27u, hp);
        if (hp >= 0x20u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
            mmx_wram_w16(s, 0x1E74u, 0x0080u);
            mmx_wram_w16(s, 0x1E76u, 0x0080u);
            mmx_wram_w16(s, 0x1E54u, 0x0002u);
        }
    }
    mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) | 0x80u));
}

void flame_mammoth_intro_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        player_clear_sub_state(s);
        mmx_wram_w8(s, 0x0C0Cu, 0x00u);
        mmx_wram_w16(s, 0x1E54u, 0x0008u);
        if (mmx_wram_r8(s, 0x1F26u) != 0u) {
            s->a = 0x001Eu;
            apu_play_song_long(s);
        }
    }
}

void flame_mammoth_state_intro(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: flame_mammoth_intro_setup(s); break;
        case 0x02u: flame_mammoth_intro_wait_player(s); break;
        case 0x04u: flame_mammoth_intro_pose(s); break;
        case 0x06u: flame_mammoth_intro_fill_health(s); break;
        case 0x08u: flame_mammoth_intro_wait(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void flame_mammoth_jump_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    object_face_player(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x37u, 0x07u);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)((mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS)) << 2));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0593u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
}

void flame_mammoth_jump_crouch(MmxState *s) {
    object_anim_advance(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        object_apply_accel_down(s);
    }
}

void flame_mammoth_jump_rise(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x06u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x09u);
    }
}

void flame_mammoth_jump_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x0Au);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Du);
        apu_queue_sound_at_object_long(s);
        mmx_dp_w8(s, 0x3Au, 0x1Eu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x4Bu);
        camera_shake_y_start(s);
    }
}

void flame_mammoth_jump_land(MmxState *s) {
    object_anim_advance(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x06u);
    }
}

void flame_mammoth_jump_wait(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        flame_mammoth_pick_attack(s);
    }
}

void flame_mammoth_sub_jump_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: flame_mammoth_jump_init(s); break;
        case 0x02u: flame_mammoth_jump_crouch(s); break;
        case 0x04u: flame_mammoth_jump_rise(s); break;
        case 0x06u: flame_mammoth_jump_fall(s); break;
        case 0x08u: flame_mammoth_jump_land(s); break;
        case 0x0Au: flame_mammoth_jump_wait(s); break;
        default: break;
    }
}

void flame_mammoth_oil_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    object_face_player(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Du);
    object_anim_start(s);
    mmx_dp_w8(s, 0x37u, 0x16u);
    object_collide_terrain(s);
}

void flame_mammoth_oil_spit(MmxState *s) {
    object_anim_advance(s);
    object_collide_terrain(s);
    uint8_t fl = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (fl == 0u) {
        return;
    }
    if (fl & 0x80u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x06u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        mmx_dp_w8(s, 0x03u, 0x04u);
        return;
    }
    enemy_shot_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x21u);
        uint8_t dir = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), dir);
        uint16_t dx = (dir != 0u) ? 0x002Eu : 0xFFD2u;
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0006u));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
    }
}

void flame_mammoth_oil_wait(MmxState *s) {
    object_face_player(s);
    object_collide_terrain(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        flame_mammoth_pick_attack(s);
    }
}

void flame_mammoth_sub_oil_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: flame_mammoth_oil_init(s); break;
        case 0x02u: flame_mammoth_oil_spit(s); break;
        case 0x04u: flame_mammoth_oil_wait(s); break;
        default: break;
    }
}

void flame_mammoth_fire_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x05u);
    object_anim_start(s);
    mmx_dp_w8(s, 0x37u, 0x0Bu);
    if (mmx_dp_r8(s, 0x35u) == 0u) {
        mmx_dp_w8(s, 0x35u, 0x04u);
        prng_next(s);
        uint8_t r = (uint8_t)(s->a & 0xFFu);
        if (r & 1u) {
            uint8_t hi = (uint8_t)((r >> 1) & 0x0Fu);
            if (hi < 0x03u) {
                mmx_dp_w8(s, 0x35u, 0x03u);
            } else {
                mmx_dp_w8(s, 0x35u, 0x05u);
            }
        }
    }
    object_collide_terrain(s);
}

void flame_mammoth_fire_spit(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    uint8_t fl = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (fl == 0u) {
        flame_mammoth_push_oil_pools(s);
        return;
    }
    if ((fl & 0x80u) == 0u) {
        enemy_shot_table_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x20u);
            uint8_t dir = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u);
            mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), dir);
            uint16_t dx = (dir != 0u) ? 0x002Au : 0xFFD6u;
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0007u));
            mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
        }
        mmx_dp_w8(s, 0x35u, (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u));
        return;
    }
    if (mmx_dp_r8(s, 0x35u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x5Au);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x06u);
    }
    flame_mammoth_push_oil_pools(s);
}

void flame_mammoth_fire_wait(MmxState *s) {
    object_face_player(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        flame_mammoth_pick_attack(s);
    }
}

void flame_mammoth_sub_fire_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: flame_mammoth_fire_init(s); break;
        case 0x02u: flame_mammoth_fire_spit(s); break;
        case 0x04u: flame_mammoth_fire_wait(s); break;
        default: break;
    }
}

void flame_mammoth_conveyor_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
    object_anim_start(s);
    mmx_dp_w8(s, 0x37u, 0x13u);
    object_collide_terrain(s);
    object_face_player(s);
}

void flame_mammoth_conveyor_windup(MmxState *s) {
    object_anim_advance(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        mmx_dp_w8(s, 0x03u, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0xA1u);
        apu_queue_sound_long(s);
    }
}

void flame_mammoth_conveyor_flip(MmxState *s) {
    object_collide_terrain(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        uint8_t patch = (uint8_t)(mmx_dp_r8(s, 0x38u) ^ 0x01u);
        mmx_dp_w8(s, 0x38u, patch);
        s->a = (uint16_t)((s->a & 0xFF00u) | patch);
        tile_patch_apply(s);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x00u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x37u, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x06u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
    }
}

void flame_mammoth_conveyor_wait(MmxState *s) {
    object_collide_terrain(s);
    object_face_player(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        if (mmx_dp_r8(s, 0x35u) != 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
            mmx_dp_w8(s, 0x3Bu, 0x04u);
            mmx_dp_w8(s, 0x3Cu, 0x01u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            return;
        }
        flame_mammoth_pick_attack(s);
    }
}

void flame_mammoth_sub_conveyor_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0x00u: flame_mammoth_conveyor_init(s); break;
        case 0x02u: flame_mammoth_conveyor_windup(s); break;
        case 0x04u: flame_mammoth_conveyor_flip(s); break;
        case 0x06u: flame_mammoth_conveyor_wait(s); break;
        default: break;
    }
}

void flame_mammoth_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x33u)));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: flame_mammoth_sub_jump_dispatch(s); break;
        case 0x02u: flame_mammoth_sub_oil_dispatch(s); break;
        case 0x04u: flame_mammoth_sub_fire_dispatch(s); break;
        case 0x06u: flame_mammoth_sub_conveyor_dispatch(s); break;
        default: break;
    }
    mmx_dp_w8(s, 0x28u, (mmx_dp_r8(s, 0x39u) == 0u) ? 0x08u : 0x05u);
    enemy_test_player_shots(s);
    if (!s->z) {
        if (s->n) {
            mmx_dp_w8(s, OBJ_STATE, 0x06u);
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
            mmx_dp_w8(s, 0x03u, 0x00u);
            mmx_wram_w8(s, 0x1F0Cu, 0x01u);
            mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x01u);
            if (mmx_wram_r8(s, WRAM_LEVEL_ID) < 0x09u) {
                s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
                tile_patch_apply(s);
            }
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x14u);
            object_anim_start(s);
            mmx_dp_w8(s, 0x37u, 0x15u);
            object_face_player(s);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x13u);
            apu_queue_sound_at_object_long(s);
            return;
        }
        if (mmx_dp_r8(s, 0x39u) == 0u) {
            mmx_dp_w8(s, 0x39u, 0x3Cu);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x13u);
            apu_queue_sound_at_object_long(s);
            uint8_t hit_w = mmx_wram_r8(s, 0x1F1Du);
            if ((hit_w == 0x0Du || hit_w == 0x16u) && mmx_dp_r8(s, 0x36u) != 0u) {
                mmx_dp_w8(s, 0x36u, (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u));
            }
        }
    }
    uint8_t inv = mmx_dp_r8(s, 0x39u);
    if (inv != 0u) {
        inv = (uint8_t)(inv - 1u);
        mmx_dp_w8(s, 0x39u, inv);
        if ((inv & 0x03u) == 0u) {
            mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x0Eu)));
        }
    }
    enemy_contact_damage(s);
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, 0x30u, 0x01u);
    }
    flame_mammoth_check_quake_stun(s);
    object_update_visibility(s);
}

void flame_mammoth_state_defeat(MmxState *s) {
    boss_defeat_step(s);
    if (s->n) {
        if (mmx_wram_r8(s, WRAM_LEVEL_ID) >= 0x09u) {
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x1Cu);
            apu_play_song_long(s);
            s->a = (uint16_t)((s->a & 0xFF00u) | 0xF5u);
            s->y = 0x03u;
            apu_queue_command_long(s);
        }
        object_delete_keep_record(s);
        return;
    }
    if (mmx_dp_r8(s, 0x03u) < 0x14u) {
        object_update_visibility(s);
    }
}

void boss_flame_mammoth(MmxState *s) {
    mmx_dp_w8(s, 0x37u, 0xFFu);
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: flame_mammoth_state_init(s); break;
        case 0x02u: flame_mammoth_state_intro(s); break;
        case 0x04u: flame_mammoth_state_active(s); break;
        case 0x06u: flame_mammoth_state_defeat(s); break;
        case 0x08u: flame_mammoth_state_defeat(s); break;
        default: break;
    }
}
