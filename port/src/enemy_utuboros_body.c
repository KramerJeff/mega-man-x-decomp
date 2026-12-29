#include "mmx_enemy.h"

void enemy_utuboros_body(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_utuboros_body_state_init(s); break;
    case 0x02u: enemy_utuboros_body_state_follow(s); break;
    case 0x04u: enemy_utuboros_body_state_die_dispatch(s); break;
    default: break;
    }
}

void enemy_utuboros_body_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x27u, 0x18u);
    mmx_dp_w8(s, 0x2Fu, 0x18u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 46u));
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0x30u);
    enemy_anim_start(s, 0x06u);
}

void enemy_utuboros_body_state_follow(MmxState *s) {
    mmx_dp_w8(s, 0x2Cu, 0x00u);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 46u));
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, parent + 0x27u) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xCCCCu);
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
    if (s->c) {
        enemy_utuboros_body_push_player(s);
    }
    enemy_utuboros_part_follow_trail(s);
    if (mmx_dp_r8(s, 0x2Cu) != 0u) {
        object_carry_player(s);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xCCC2u);
    enemy_test_player_shots(s);
    object_update_visibility(s);
}

void enemy_utuboros_body_state_die_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_utuboros_body_die_init(s); break;
    case 0x02u: enemy_utuboros_body_die_wait_1(s); break;
    case 0x04u: enemy_utuboros_body_die_wait_2(s); break;
    case 0x06u: enemy_utuboros_body_die_fall(s); break;
    default: break;
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u &&
        mmx_dp_r8(s, OBJ_ACTIVE) != 0u) {
        object_update_visibility(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        prng_next(s);
        uint8_t idx = (uint8_t)(s->a & 0x03u);
        mmx_dp_w8(s, 0x37u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCD05u + idx)));
        object_spawn_effect_splash_below(s);
    }
}

void enemy_utuboros_body_die_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x36u, 0x3Cu);
    mmx_dp_w8(s, 0x37u, 0x08u);
    enemy_utuboros_part_follow_trail(s);
}

void enemy_utuboros_body_die_wait_1(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
    mmx_dp_w8(s, 0x36u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        uint8_t idx = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) >> 1);
        mmx_dp_w8(s, 0x36u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xCCFEu + idx)));
        mmx_dp_w16(s, OBJ_HITBOX, 0xCCC2u);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_dp_r16(s, OBJ_PREV_X)));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x08u);
        return;
    }
    uint16_t dy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_dp_r16(s, OBJ_PREV_Y));
    if (dy == 0u) {
        dy = 1u;
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, dy);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        object_spawn_effect_here(s);
        set_a8(s, 0x3Cu);
        camera_shake_y_start(s);
        if (mmx_dp_r8(s, OBJ_TYPE) == 0x25u) {
            enemy_utuboros_part_drop_items(s);
        }
        object_delete_keep_record(s);
    }
    enemy_utuboros_part_follow_trail(s);
}

void enemy_utuboros_body_die_wait_2(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x36u) - 1u);
    mmx_dp_w8(s, 0x36u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
    enemy_utuboros_part_follow_trail(s);
}

void enemy_utuboros_body_die_fall(MmxState *s) {
    object_apply_accel_down_left(s);
    uint16_t vy = mmx_dp_r16(s, OBJ_Y_SPEED);
    if ((uint16_t)(0xFE00u - vy) < 0x8000u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
    }
    uint16_t lim = (uint16_t)(mmx_wram_r16(s, 0x1E5Cu) + 0x0140u);
    bool destroy = false;
    if (lim < mmx_dp_r16(s, OBJ_Y_POS)) {
        destroy = true;
    } else {
        object_collide_terrain(s);
        if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
            destroy = true;
        }
    }
    if (destroy) {
        object_spawn_effect_here(s);
        set_a8(s, 0x3Cu);
        camera_shake_y_start(s);
        if (mmx_dp_r8(s, OBJ_TYPE) == 0x25u) {
            enemy_utuboros_part_drop_items(s);
        }
        object_delete_keep_record(s);
    }
}

void enemy_utuboros_part_drop_items(MmxState *s) {
    for (int i = 0; i < 6; i++) {
        dp_add16(s, OBJ_X_POS, 2u);
        enemy_drop(s, 0x01u);
    }
}

void enemy_utuboros_body_push_player(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    uint16_t dx = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_wram_r16(s, 0x0BCAu));
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, dx);
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    if ((uint16_t)(py + 0x0009u) >= oy && (uint16_t)(py + 0xFFE5u) < oy) {
        mmx_wram_w16(s, WRAM_SCRATCH + 10u, dx);
        bool push = false;
        if ((dx & 0x8000u) != 0u) {
            enemy_utuboros_body_test_player_x_minus_10(s);
            if (s->z) {
                push = true;
            } else {
                mmx_wram_w16(s, WRAM_SCRATCH + 10u, 0x0000u);
                enemy_utuboros_body_test_player_x_plus_10(s);
                if (s->z) {
                    push = true;
                }
            }
        } else {
            enemy_utuboros_body_test_player_x_plus_10(s);
            if (s->z) {
                push = true;
            } else {
                mmx_wram_w16(s, WRAM_SCRATCH + 10u, 0xFFFFu);
                enemy_utuboros_body_test_player_x_minus_10(s);
                if (s->z) {
                    push = true;
                }
            }
        }
        if (push) {
            uint16_t s10 = mmx_wram_r16(s, WRAM_SCRATCH + 10u);
            uint16_t step = ((s10 & 0x8000u) != 0u) ? 0x0001u : 0xFFFFu;
            uint16_t flag = ((s10 & 0x8000u) != 0u) ? 0x0002u : 0x0001u;
            mmx_wram_w16(s, WRAM_PLAYER_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + step));
            mmx_wram_w16(s, WRAM_PLAYER_CONTACT_FLAGS,
                (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_CONTACT_FLAGS) | flag));
        }
    }

    uint16_t prev_py = mmx_wram_r16(s, 0x0BCCu);
    bool check_ceil = false;
    if (py == prev_py) {
        uint16_t pvy = mmx_wram_r16(s, WRAM_PLAYER_Y_SPEED);
        if (pvy != 0u && (pvy & 0x8000u) == 0u) {
            check_ceil = true;
        }
    } else if (((uint16_t)(py - prev_py) & 0x8000u) != 0u) {
        check_ceil = true;
    }
    if (check_ceil) {
        uint16_t rx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_PLAYER_X_POS) + 0x0017u);
        if (rx < 0x002Eu && (uint16_t)(py + 0xFFEEu) >= oy) {
            mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(oy + 0x0010u));
            mmx_wram_w16(s, WRAM_PLAYER_CONTACT_FLAGS,
                (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x0008u));
        }
    }

    uint16_t pad = (mmx_wram_r8(s, 0x0BD7u) == 0u) ? 0x0000u : 0x0004u;
    mmx_wram_w16(s, WRAM_SCRATCH + 14u, pad);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    if ((uint16_t)(px - ox + 0x000Fu) < 0x001Eu) {
        uint16_t idx = (uint16_t)(px - ox + 0x0010u);
        uint16_t surf = (uint16_t)((mmx_rom_r16(s, 0x86u, (uint16_t)(0xCCD0u + idx)) | 0xFF00u) + oy);
        mmx_wram_w16(s, WRAM_SCRATCH + 10u, surf);
        uint16_t feet = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + 0x0010u + pad);
        mmx_wram_w16(s, WRAM_SCRATCH, feet);
        if (feet >= surf && (uint16_t)(oy + 0x0010u) >= feet) {
            mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(surf - 0x000Fu));
            mmx_wram_w16(s, WRAM_PLAYER_CONTACT_FLAGS,
                (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_CONTACT_FLAGS) | 0x0004u));
            mmx_dp_w16(s, 0x2Cu, (uint16_t)(mmx_dp_r16(s, 0x2Cu) | 0x0004u));
        }
    }
}

void enemy_utuboros_body_test_player_x_plus_10(MmxState *s) {
    uint16_t v = (uint16_t)(0x000Au + mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS) + 0x0010u);
    if (v <= 0x0020u) {
        s->a = 0x0000u;
        s->z = true;
    } else {
        s->a = v;
        s->z = false;
    }
}

void enemy_utuboros_body_test_player_x_minus_10(MmxState *s) {
    uint16_t v = (uint16_t)(0xFFF6u + mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS) + 0x0010u);
    if (v <= 0x0020u) {
        s->a = 0x0000u;
        s->z = true;
    } else {
        s->a = v;
        s->z = false;
    }
}

void enemy_utuboros_part_follow_trail(MmxState *s) {
    uint16_t param = mmx_dp_r8(s, OBJ_PARAM);
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    uint16_t off = (uint16_t)((mmx_wram_r16(s, parent + 0x34u) - mmx_rom_r16(s, 0x86u, (uint16_t)(0xCCF0u + param))) & 0x03FFu);
    uint16_t tx = (uint16_t)(s->wram[0x1D200u + off] | ((uint16_t)s->wram[0x1D201u + off] << 8));
    uint16_t ty = (uint16_t)(s->wram[0x1D202u + off] | ((uint16_t)s->wram[0x1D203u + off] << 8));
    mmx_dp_w16(s, OBJ_X_POS, tx);
    mmx_dp_w16(s, OBJ_Y_POS, ty);
    uint8_t flags = s->wram[0x1D204u + off];
    mmx_wram_w8(s, WRAM_SCRATCH, (uint8_t)(flags & 0x40u));
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu) | (flags & 0x40u)));
    uint16_t base = (param == 0x0Cu) ? 0x0012u : 0x0009u;
    mmx_wram_w16(s, WRAM_SCRATCH, base);
    uint8_t anim = (uint8_t)((flags & 0x3Fu) + (uint8_t)base);
    s->a = (uint16_t)((ty & 0xFF00u) | anim);
    object_anim_start(s);
}
