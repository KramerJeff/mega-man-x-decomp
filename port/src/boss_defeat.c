#include "mmx_routines.h"

static void boss_defeat_finish_random_effect(MmxState *s) {
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, 0x03u);
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, 0xFFE1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0xFFE1u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x003Fu);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, 0x003Fu);
    object_spawn_effect_random(s);
    s->a = (uint16_t)(s->a & 0xFF00u);
}

void boss_defeat_spawn_effect(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x03u) == 0u) {
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            mmx_wram_w8(s, slot + 0x00u, (uint8_t)(mmx_wram_r8(s, slot + 0x00u) + 1u));
            mmx_wram_w8(s, slot + 0x0Au, 0x09u);
            mmx_wram_w8(s, slot + 0x0Bu, 0x80u);
            mmx_wram_w8(s, slot + 0x0Cu, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x40u));

            s->m8 = false;
            prng_next(s);
            uint16_t rx = (uint16_t)(s->a & 0x001Fu);
            bool neg_x = (rx & 1u) != 0u;
            rx >>= 1;
            if (neg_x) {
                rx = (uint16_t)(0u - rx);
            }
            mmx_wram_w16(s, slot + 0x05u, (uint16_t)(rx + mmx_dp_r16(s, OBJ_X_POS)));

            prng_next(s);
            uint16_t ry = (uint16_t)(s->a & 0x000Fu);
            bool neg_y = (ry & 1u) != 0u;
            ry >>= 1;
            if (neg_y) {
                ry = (uint16_t)(0u - ry);
            }
            mmx_wram_w16(s, slot + 0x08u, (uint16_t)(ry + mmx_dp_r16(s, OBJ_Y_POS)));
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void boss_defeat_state_hold(MmxState *s) {
    mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
    mmx_dp_w8(s, OBJ_ACTIVE, 0xFFu);
    mmx_wram_w8(s, 0x1E000u, 0x3Cu);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_ENEMIES) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_ITEMS) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_1928) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, (uint8_t)(mmx_wram_r8(s, WRAM_OBJ_HOLD_1D08) + 1u));
    mmx_wram_w8(s, WRAM_PALETTE_CYCLE_HOLD, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_CYCLE_HOLD) + 1u));
    mmx_wram_w8(s, 0x1F3Bu, (uint8_t)(mmx_wram_r8(s, 0x1F3Bu) + 1u));
    mmx_wram_w8(s, 0x1F31u, (uint8_t)(mmx_wram_r8(s, 0x1F31u) + 1u));
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        player_freeze(s);
    }
    s->a = (uint16_t)((s->a & 0xFF00u) | 0xF6u);
    s->y = 0x03u;
    apu_queue_command_long(s);
    s->a = (uint16_t)(s->a & 0xFF00u);
}

void boss_defeat_state_tint_red(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_wram_r8(s, 0x1E000u) - 1u);
    mmx_wram_w8(s, 0x1E000u, t);
    if (t != 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        return;
    }
    for (uint32_t i = 0; i < 0x200u; i++) {
        mmx_wram_w8(s, 0x1E200u + i, mmx_wram_r8(s, WRAM_PALETTE_BUFFER + i));
    }
    uint16_t x = 0u;
    while (x < 0x200u) {
        uint16_t c = mmx_wram_r16(s, WRAM_PALETTE_BUFFER + x);
        uint16_t r = (uint16_t)((c & 0x001Fu) + 7u);
        if (r >= 0x0020u) {
            r = 0x001Fu;
        }
        mmx_wram_w16(s, WRAM_SCRATCH, r);
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + x, (uint16_t)((c & 0xFFE0u) | r));
        x = (uint16_t)(x + 2u);
        if (x == 0x0100u) {
            x = 0x0180u;
        }
    }
    for (uint32_t i = 0; i < 0x200u; i++) {
        mmx_wram_w8(s, 0x1E400u + i, mmx_wram_r8(s, WRAM_PALETTE_BUFFER + i));
    }
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) | 0x01u));
    mmx_wram_w8(s, 0x1F49u, (uint8_t)(mmx_wram_r8(s, 0x1F49u) + 1u));
    mmx_wram_w8(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ENEMIES, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_ITEMS, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1928, 0u);
    mmx_wram_w8(s, WRAM_OBJ_HOLD_1D08, 0u);
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        player_unfreeze(s);
        if (mmx_wram_r8(s, WRAM_LEVEL_ID) == 0x0Cu) {
            player_set_sub_state_3a(s);
        } else {
            player_set_sub_state_1e(s);
        }
    }
    mmx_wram_w8(s, 0x1E000u, 0x78u);
    mmx_wram_w8(s, 0x1E001u, 0x1Fu);
    mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x21u);
    apu_queue_sound_at_object_long(s);
    boss_defeat_spawn_effect(s);
    boss_defeat_finish_random_effect(s);
}

void boss_defeat_state_flash_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_wram_r8(s, 0x1E000u) - 1u);
    mmx_wram_w8(s, 0x1E000u, t);
    if (t == 0u) {
        for (uint32_t i = 0; i < 0x200u; i++) {
            mmx_wram_w8(s, WRAM_PALETTE_BUFFER + i, 0xFFu);
        }
        mmx_wram_w8(s, 0x1E000u, 0x02u);
        mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
        mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) | 0x01u));
    }
    boss_defeat_spawn_effect(s);
    boss_defeat_finish_random_effect(s);
}

void boss_defeat_state_restore_tint(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_wram_r8(s, 0x1E000u) - 1u);
    mmx_wram_w8(s, 0x1E000u, t);
    if (t == 0u) {
        for (uint32_t i = 0; i < 0x200u; i++) {
            mmx_wram_w8(s, WRAM_PALETTE_BUFFER + i, mmx_wram_r8(s, 0x1E400u + i));
        }
        mmx_wram_w8(s, 0x1E000u, 0x02u);
        mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
        mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) | 0x01u));
    }
    boss_defeat_spawn_effect(s);
    boss_defeat_finish_random_effect(s);
}

void boss_defeat_state_flash_white(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_wram_r8(s, 0x1E000u) - 1u);
    mmx_wram_w8(s, 0x1E000u, t);
    if (t == 0u) {
        for (uint32_t i = 0; i < 0x200u; i++) {
            mmx_wram_w8(s, WRAM_PALETTE_BUFFER + i, 0xFFu);
        }
        mmx_wram_w8(s, 0x1E000u, 0x02u);
        mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
        mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) | 0x01u));
    }
    boss_defeat_spawn_effect(s);
    boss_defeat_finish_random_effect(s);
}

void boss_defeat_state_fade_to_white(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_wram_r8(s, 0x1E000u) - 1u);
    mmx_wram_w8(s, 0x1E000u, t);
    if (t != 0u) {
        boss_defeat_spawn_effect(s);
        boss_defeat_finish_random_effect(s);
        return;
    }
    mmx_wram_w8(s, 0x1E000u, 0x02u);
    uint8_t steps = (uint8_t)(mmx_wram_r8(s, 0x1E001u) - 1u);
    mmx_wram_w8(s, 0x1E001u, steps);

    uint16_t x = 0u;
    while (x < 0x200u) {
        uint16_t c = mmx_wram_r16(s, WRAM_PALETTE_BUFFER + x);
        uint16_t b = (uint16_t)(c & 0x7C00u);
        uint16_t g = (uint16_t)(c & 0x03E0u);
        uint16_t r = (uint16_t)(c & 0x001Fu);
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, b);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, g);
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, r);
        b = (uint16_t)(b + 0x0400u);
        if (b >= 0x8000u) {
            b = 0x7C00u;
        }
        g = (uint16_t)(g + 0x0020u);
        if (g >= 0x03E0u) {
            g = 0x03E0u;
        }
        r = (uint16_t)(r + 1u);
        if (r >= 0x001Fu) {
            r = 0x001Fu;
        }
        uint16_t bg = (uint16_t)(b | g);
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, bg);
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + x, (uint16_t)(bg | r));
        x = (uint16_t)(x + 2u);
        if (x == 0x0100u) {
            x = 0x01A0u;
        }
    }

    for (uint16_t k = 0u; k < 0x20u; k += 2u) {
        uint16_t c = mmx_wram_r16(s, WRAM_PALETTE_BUFFER + 384u + k);
        uint16_t b = (uint16_t)(c & 0x7C00u);
        uint16_t g = (uint16_t)(c & 0x03E0u);
        uint16_t r = (uint16_t)(c & 0x001Fu);
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, b);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, g);
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, r);
        b = (b >= 0x0400u) ? (uint16_t)(b - 0x0400u) : 0u;
        g = (g >= 0x0020u) ? (uint16_t)(g - 0x0020u) : 0u;
        r = (r >= 0x0001u) ? (uint16_t)(r - 0x0001u) : 0u;
        uint16_t bg = (uint16_t)(b | g);
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, bg);
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + 384u + k, (uint16_t)(bg | r));
    }

    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, 0x01u);
    if (steps == 0u) {
        mmx_wram_w8(s, 0x1E000u, 0x5Au);
        mmx_wram_w8(s, 0x1E001u, 0x1Fu);
        mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
    }
    boss_defeat_finish_random_effect(s);
}

void boss_defeat_state_fade_boss_white(MmxState *s) {
    uint8_t t = mmx_wram_r8(s, 0x1E000u);
    if (t != 0u) {
        mmx_wram_w8(s, 0x1E000u, (uint8_t)(t - 1u));
        boss_defeat_finish_random_effect(s);
        return;
    }
    for (int16_t x = 0x1E; x >= 0; x -= 2) {
        uint16_t c = mmx_wram_r16(s, WRAM_PALETTE_BUFFER + 384u + (uint16_t)x);
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + 384u + (uint16_t)x, (uint16_t)(c + 0x0421u));
    }
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, 0x01u);
    uint8_t steps = (uint8_t)(mmx_wram_r8(s, 0x1E001u) - 1u);
    mmx_wram_w8(s, 0x1E001u, steps);
    if (steps == 0u) {
        mmx_wram_w8(s, 0x1E000u, 0x28u);
        mmx_wram_w8(s, 0x1E001u, 0x1Fu);
        mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
    }
    boss_defeat_finish_random_effect(s);
}

void boss_defeat_state_restore_palette(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_wram_r8(s, 0x1E000u) - 1u);
    mmx_wram_w8(s, 0x1E000u, t);
    if (t != 0u) {
        s->a = (uint16_t)(s->a & 0xFF00u);
        return;
    }
    mmx_wram_w8(s, 0x1E000u, 0x02u);
    for (uint16_t x = 0u; x < 0x200u; x += 2u) {
        uint16_t orig = mmx_wram_r16(s, 0x1E200u + x);
        uint16_t ob = (uint16_t)(orig & 0x7C00u);
        uint16_t og = (uint16_t)(orig & 0x03E0u);
        uint16_t or_ = (uint16_t)(orig & 0x001Fu);
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, ob);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, og);
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, or_);

        uint16_t cur = mmx_wram_r16(s, WRAM_PALETTE_BUFFER + x);
        uint16_t cb = (uint16_t)(cur & 0x7C00u);
        uint16_t cg = (uint16_t)(cur & 0x03E0u);
        uint16_t cr = (uint16_t)(cur & 0x001Fu);
        if (cb != ob) {
            cb = (uint16_t)(cb - 0x0400u);
        }
        if (cg != og) {
            cg = (uint16_t)(cg - 0x0020u);
        }
        if (cr != or_) {
            cr = (uint16_t)(cr - 0x0001u);
        }
        uint16_t bg = (uint16_t)(cb | cg);
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, bg);
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + x, (uint16_t)(bg | cr));
    }
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, 0x01u);
    uint8_t steps = (uint8_t)(mmx_wram_r8(s, 0x1E001u) - 1u);
    mmx_wram_w8(s, 0x1E001u, steps);
    if (steps == 0u) {
        mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
        mmx_wram_w8(s, 0x1E000u, 0x1Eu);
    }
    s->a = (uint16_t)(s->a & 0xFF00u);
}

void boss_defeat_state_done(MmxState *s) {
    s->a = (uint16_t)(s->a & 0xFF00u);
}

void boss_defeat_award_weapon(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_wram_r8(s, 0x1E000u) - 1u);
    mmx_wram_w8(s, 0x1E000u, t);
    if (t != 0u) {
        boss_defeat_state_done(s);
        return;
    }
    if (mmx_wram_r8(s, WRAM_PLAYER_WEAPON) == 0x04u) {
        s->y = 0x0104u;
        palette_load_set(s);
    }
    mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
    uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    if (lvl < 0x09u) {
        uint8_t idx = (uint8_t)((lvl - 1u) << 1);
        mmx_wram_w8(s, WRAM_WEAPON_ENERGY + 1u + idx, (uint8_t)(mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 1u + idx) | 0x40u));
        if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
            mmx_wram_w8(s, 0x1F49u, 0u);
            mmx_wram_w8(s, 0x1F31u, (uint8_t)(mmx_wram_r8(s, 0x1F31u) - 1u));
            mmx_wram_w8(s, 0x1F3Bu, (uint8_t)(mmx_wram_r8(s, 0x1F3Bu) - 1u));
            mmx_wram_w8(s, WRAM_STAGE_EXIT, (uint8_t)(mmx_wram_r8(s, WRAM_STAGE_EXIT) + 1u));
            uint16_t camx = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
            mmx_wram_w16(s, 0x1E60u, camx);
            mmx_wram_w16(s, 0x1E5Eu, camx);
        }
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x80u);
        return;
    }
    if (lvl != 0x0Cu) {
        player_clear_sub_state(s);
    }
    mmx_wram_w8(s, 0x1F49u, 0u);
    mmx_wram_w8(s, 0x1F0Cu, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0u);
    mmx_wram_w8(s, 0x1F31u, (uint8_t)(mmx_wram_r8(s, 0x1F31u) - 1u));
    mmx_wram_w8(s, 0x1F3Bu, (uint8_t)(mmx_wram_r8(s, 0x1F3Bu) - 1u));
    mmx_wram_w8(s, WRAM_PALETTE_CYCLE_HOLD, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_CYCLE_HOLD) - 1u));
    mmx_wram_w8(s, 0x1F10u, 0x04u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x80u);
}

void boss_defeat_step(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0u: boss_defeat_state_hold(s); break;
        case 2u: boss_defeat_state_tint_red(s); break;
        case 4u: boss_defeat_state_flash_wait(s); break;
        case 6u: case 10u: case 14u: boss_defeat_state_restore_tint(s); break;
        case 8u: case 12u: boss_defeat_state_flash_white(s); break;
        case 16u: boss_defeat_state_fade_to_white(s); break;
        case 18u: boss_defeat_state_fade_boss_white(s); break;
        case 20u: boss_defeat_state_restore_palette(s); break;
        case 22u: boss_defeat_award_weapon(s); break;
        case 24u: boss_defeat_state_done(s); break;
        default: break;
    }
    s->z = ((s->a & 0xFFu) == 0u);
    s->n = ((s->a & 0x80u) != 0u);
}

void boss_exit_if_beaten(MmxState *s) {
    uint8_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    if (lvl < 0x09u) {
        uint8_t idx = (uint8_t)(lvl << 1);
        if ((mmx_wram_r8(s, WRAM_SUB_TANKS + 3u + idx) & 0x40u) != 0u) {
            mmx_wram_w8(s, WRAM_STAGE_EXIT, (uint8_t)(mmx_wram_r8(s, WRAM_STAGE_EXIT) + 1u));
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            s->z = false;
            s->n = false;
            return;
        }
    }
    s->a = (uint16_t)(s->a & 0xFF00u);
    s->z = true;
    s->n = false;
}
