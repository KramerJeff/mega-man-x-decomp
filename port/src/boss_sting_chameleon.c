#include "mmx_routines.h"

static void sting_chameleon_jump_launch(MmxState *s) {
    s->a = (s->a & 0xFF00u) | 0x01u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x40u));
    uint8_t dir = 0x00u;
    prng_next(s);
    uint8_t r = (uint8_t)(s->a & 0x0Fu);
    uint16_t cam_x = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    if (r >= 0x04u) {
        uint16_t mid = (uint16_t)(cam_x + 0x0080u);
        uint16_t off;
        if (mid < ox) {
            off = 0x0040u;
        } else {
            off = 0x00C0u;
            dir = 0x40u;
        }
        uint16_t dx = (uint16_t)((uint16_t)(off + cam_x) - ox);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(dx << 3));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0593u);
        s->a = 0x0530u;
        mmx_dp_w8(s, OBJ_GRAVITY, 0x30u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | dir));
        mmx_dp_w8(s, 0x03u, 0x06u);
    } else {
        uint16_t mid = (uint16_t)(cam_x + 0x0080u);
        uint16_t off;
        if (mid < ox) {
            off = 0x0030u;
        } else {
            dir = 0x40u;
            off = 0x00D0u;
        }
        uint16_t dx = (uint16_t)((uint16_t)(off + cam_x) - ox);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(dx << 3));
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x070Du);
        s->a = 0x0740u;
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x40u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | dir));
        mmx_dp_w8(s, 0x03u, 0x08u);
    }
}

static void sting_chameleon_stealth_start_stalk(MmxState *s) {
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t vx = (ox >= px) ? 0xFE00u : 0x0200u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    uint16_t dy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - 0x0080u);
    uint16_t vy = (uint16_t)(dy << 3);
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    s->a = vy;
    mmx_dp_w8(s, 0x03u, 0x12u);
    mmx_dp_w8(s, 0x34u, 0x20u);
    uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x40u);
    if ((mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) == 0u) {
        attr |= 0x40u;
    }
    mmx_dp_w8(s, OBJ_ATTR, attr);
}

static void sting_chameleon_fire_stings(MmxState *s) {
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t oy = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0030u);
    mmx_wram_w16(s, WRAM_SCRATCH, ox);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, oy);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    angle_between_points(s);
    uint8_t a = (uint8_t)(((s->a & 0xFFu) >> 1) - 4u);
    if (a == 0u || (a & 0x80u) != 0u) {
        a = 0x01u;
    } else if (a >= 0x08u) {
        a = 0x07u;
    }
    mmx_wram_w8(s, WRAM_SCRATCH, a);
    for (int i = 2; i >= 0; i--) {
        enemy_shot_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
        mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x11u);
        mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, (uint8_t)((uint8_t)i + mmx_wram_r8(s, WRAM_SCRATCH)));
        mmx_wram_w16(s, (uint32_t)slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + 0x0030u));
        mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
    }
    s->a = (s->a & 0xFF00u) | 0x79u;
    apu_queue_sound_at_object_long(s);
}

void sting_chameleon_build_hdma_table(MmxState *s) {
    mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + 0u, 0xA0u);
    mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + 3u, 0xA0u);
    mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + 6u, 0xA0u);
    mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + 9u, 0xA0u);
    mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + 12u, 0xA0u);
    mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + 15u, 0xA0u);
    mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + 18u, 0xA0u);
    mmx_wram_w8(s, WRAM_HDMA_TABLE_NEXT + 21u, 0x00u);
    uint8_t w = (uint8_t)(mmx_dp_r8(s, 0x36u) + 1u);
    if (w >= 0x20u) {
        w = 0x00u;
    }
    mmx_dp_w8(s, 0x36u, w);
    uint16_t addr = (uint16_t)(0xC7AFu + ((uint16_t)w << 1));
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + 1u, addr);
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + 4u, addr);
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + 7u, addr);
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + 10u, addr);
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + 13u, addr);
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + 16u, addr);
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + 19u, addr);
    mmx_wram_w16(s, WRAM_HDMA_TABLE_NEXT + 22u, addr);
    s->a = addr;
}

void sting_chameleon_advance_hdma_wave(MmxState *s) {
    uint8_t x = 0u;
    while (mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE + x) != 0u) {
        x = (uint8_t)(x + 7u);
    }
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + x, (uint8_t)(mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE + x) + 1u));
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + x + 1u, 0x42u);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + x + 2u, 0x0Fu);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + x + 3u, 0xD2u);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + x + 4u, 0x0Au);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + x + 5u, 0x00u);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + x + 6u, 0x86u);
    mmx_dp_w8(s, 0x35u, x);
}

void sting_chameleon_fade_palette(MmxState *s) {
    for (int x = 0x1E; x >= 0; x -= 2) {
        uint16_t tgt = mmx_wram_r16(s, WRAM_PALETTE_BUFFER + 384u + (uint32_t)x);
        uint16_t cur = mmx_wram_r16(s, WRAM_PALETTE_BUFFER + 416u + (uint32_t)x);
        uint16_t tr = tgt & 0x001Fu;
        uint16_t tg = tgt & 0x03E0u;
        uint16_t tb = tgt & 0x7C00u;
        mmx_wram_w16(s, WRAM_SCRATCH, tr);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, tg);
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, tb);
        uint16_t r = (uint16_t)((cur & 0x001Fu) + 1u);
        if (r >= tr) {
            r = tr;
        }
        uint16_t g = (uint16_t)((cur & 0x03E0u) + 0x0020u);
        if (g >= tg) {
            g = tg;
        }
        uint16_t out = (uint16_t)(r | g);
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, out);
        uint16_t b = (uint16_t)((cur & 0x7C00u) + 0x0400u);
        if (b >= tb) {
            b = tb;
        }
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + 416u + (uint32_t)x, (uint16_t)(out | b));
    }
    mmx_wram_w16(s, WRAM_PALETTE_UPLOAD_FLAG, (uint16_t)(mmx_wram_r16(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
}

void sting_chameleon_fade_palette_in(MmxState *s) {
    for (int x = 0x1E; x >= 0; x -= 2) {
        uint16_t cur = mmx_wram_r16(s, WRAM_PALETTE_BUFFER + 416u + (uint32_t)x);
        uint16_t r = cur & 0x001Fu;
        if (r != 0u) {
            r = (uint16_t)(r - 1u);
        }
        uint16_t g = cur & 0x03E0u;
        if (g != 0u) {
            g = (uint16_t)(g - 0x0020u);
        }
        uint16_t out = (uint16_t)(r | g);
        mmx_wram_w16(s, WRAM_SCRATCH, out);
        uint16_t b = cur & 0x7C00u;
        if (b != 0u) {
            b = (uint16_t)(b - 0x0400u);
        }
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + 416u + (uint32_t)x, (uint16_t)(out | b));
    }
    mmx_wram_w16(s, WRAM_PALETTE_UPLOAD_FLAG, (uint16_t)(mmx_wram_r16(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
}

void sting_chameleon_player_zone(MmxState *s) {
    static const uint16_t hitboxes[4] = { 0xC79Fu, 0xC7A3u, 0xC7A7u, 0xC7ABu };
    object_face_player(s);
    for (uint8_t i = 0u; i < 4u; i++) {
        mmx_dp_w16(s, OBJ_HITBOX, hitboxes[i]);
        s->x = 0x0BA8u;
        object_test_hitbox_overlap(s);
        if (s->c) {
            s->a = (s->a & 0xFF00u) | (uint8_t)(i + 1u);
            s->z = false;
            s->n = false;
            return;
        }
    }
    s->a = s->a & 0xFF00u;
    s->z = true;
    s->n = false;
}

void sting_chameleon_test_player_near(MmxState *s) {
    object_face_player(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC77Bu);
    s->x = 0x0BA8u;
    object_test_hitbox_overlap(s);
}

void sting_chameleon_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        boss_exit_if_beaten(s);
        if (!s->z) {
            object_delete_keep_record(s);
            return;
        }
        player_set_sub_state_1e(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, (uint8_t)(mmx_dp_r8(s, OBJ_SUB_STATE) + 1u));
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        mmx_dp_w8(s, 0x3Bu, mmx_wram_r8(s, WRAM_BG2_CAMERA_STATE));
        mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, 0x0Cu);
        mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x15u);
        mmx_wram_w16(s, WRAM_BG2_CAMERA_X, 0x0000u);
        uint16_t bg2_y = (mmx_wram_r8(s, WRAM_LEVEL_ID) < 0x09u) ? 0x0200u : 0x0100u;
        mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, bg2_y);
        s->a = bg2_y;
        bg2_scroll_slide_in_long(s);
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
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, 0x33u, 0x00u);
    mmx_dp_w8(s, OBJ_ATTR, 0x2Bu);
    mmx_dp_w8(s, 0x3Au, 0x2Bu & 0x0Eu);
    for (int x = 0x1F; x >= 0; x--) {
        mmx_wram_w8(s, WRAM_PALETTE_BUFFER + 416u + (uint32_t)x, 0x00u);
    }
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    s->a = (s->a & 0xFF00u) | 0x03u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x36u, 0x00u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    sting_chameleon_advance_hdma_wave(s);
    sting_chameleon_build_hdma_table(s);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x15u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x02u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x10u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x02u);
    mmx_dp_w8(s, 0x34u, 0x1Eu);
    object_update_visibility(s);
}

void sting_chameleon_intro_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x34u, 0x3Cu);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF80u);
        s->a = 0xFF80u;
    }
}

void sting_chameleon_intro_descend(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x5Au);
        s->a = (s->a & 0xFF00u) | 0x76u;
        apu_queue_sound_at_object_long(s);
    }
}

void sting_chameleon_intro_uncloak(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        sting_chameleon_fade_palette(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC771u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        s->a = 0xC711u;
        object_anim_start(s);
    }
}

void sting_chameleon_intro_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        s->a = (s->a & 0xFF00u) | 0x06u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        mmx_wram_w16(s, 0x1F0Eu, s->dp);
        mmx_dp_w8(s, 0x27u, 0x80u);
    }
}

void sting_chameleon_intro_land(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        s->a = (s->a & 0xFF00u) | 0x05u;
        object_anim_start(s);
    }
}

void sting_chameleon_intro_pose(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
    }
}

void sting_chameleon_intro_fill_bar(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) + 1u);
    mmx_dp_w8(s, 0x34u, t);
    if ((t & 0x01u) != 0u) {
        s->a = (s->a & 0xFF00u) | 0x0Cu;
        apu_queue_sound_long(s);
        uint8_t hp = (uint8_t)((mmx_dp_r8(s, 0x27u) & 0x7Fu) + 1u);
        mmx_dp_w8(s, 0x27u, hp);
        if (hp >= 0x20u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Eu);
        }
    }
    mmx_dp_w8(s, 0x27u, (uint8_t)(mmx_dp_r8(s, 0x27u) | 0x80u));
}

void sting_chameleon_intro_start_fight(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
            mmx_dp_w8(s, 0x34u, 0x1Eu);
            if (mmx_wram_r8(s, 0x1F26u) != 0u) {
                s->a = (s->a & 0xFF00u) | 0x1Eu;
                apu_play_song_long(s);
            }
        }
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_dp_w8(s, 0x37u, 0x00u);
        player_clear_sub_state(s);
        s->a = s->a & 0xFF00u;
        object_anim_start(s);
    }
}

void sting_chameleon_state_intro_dispatch(MmxState *s) {
    sting_chameleon_build_hdma_table(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: sting_chameleon_intro_wait(s); break;
    case 0x02u: sting_chameleon_intro_descend(s); break;
    case 0x04u: sting_chameleon_intro_uncloak(s); break;
    case 0x06u: sting_chameleon_intro_fall(s); break;
    case 0x08u: sting_chameleon_intro_land(s); break;
    case 0x0Au: sting_chameleon_intro_pose(s); break;
    case 0x0Cu: sting_chameleon_intro_fill_bar(s); break;
    case 0x0Eu: sting_chameleon_intro_start_fight(s); break;
    default: break;
    }
    object_update_visibility(s);
}

void sting_chameleon_jump_init(MmxState *s) {
    if (mmx_dp_r8(s, 0x2Fu) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x02u);
        s->a = (s->a & 0xFF00u) | 0x01u;
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        return;
    }
    sting_chameleon_jump_launch(s);
}

void sting_chameleon_jump_air(MmxState *s) {
    object_apply_accel_down(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC771u);
    s->a = 0xC771u;
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x2Fu, 0x00u);
        s->a = (s->a & 0xFF00u) | 0x06u;
        object_anim_start(s);
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void sting_chameleon_jump_land(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        sting_chameleon_jump_launch(s);
        return;
    }
    sting_chameleon_test_player_near(s);
    if (s->c) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void sting_chameleon_jump_wall_cling(MmxState *s) {
    object_apply_accel_down(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC771u);
    s->a = 0xC771u;
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void sting_chameleon_jump_drop(MmxState *s) {
    object_apply_accel_down(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC771u);
    s->a = 0xC771u;
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x0Au);
        s->a = (s->a & 0xFF00u) | 0x12u;
        object_anim_start(s);
    }
}

void sting_chameleon_jump_end(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void sting_chameleon_sub_jump_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: sting_chameleon_jump_init(s); break;
    case 0x02u: sting_chameleon_jump_air(s); break;
    case 0x04u: sting_chameleon_jump_land(s); break;
    case 0x06u: sting_chameleon_jump_wall_cling(s); break;
    case 0x08u: sting_chameleon_jump_drop(s); break;
    case 0x0Au: sting_chameleon_jump_end(s); break;
    default: break;
    }
}

void sting_chameleon_cloak_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x34u, 0x20u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x02u);
    mmx_dp_w8(s, 0x37u, (uint8_t)(mmx_dp_r8(s, 0x37u) + 1u));
    s->a = (s->a & 0xFF00u) | 0x76u;
    apu_queue_sound_at_object_long(s);
}

void sting_chameleon_cloak_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x20u);
    }
}

void sting_chameleon_cloak_fade(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) != 0u) {
        sting_chameleon_fade_palette_in(s);
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
        mmx_dp_w8(s, 0x34u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x03u, 0x06u);
            mmx_dp_w8(s, 0x34u, 0x3Cu);
        }
    }
}

void sting_chameleon_cloak_end(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        s->a = (s->a & 0xFF00u) | 0x03u;
        object_anim_start(s);
    }
}

void sting_chameleon_sub_cloak_dispatch(MmxState *s) {
    sting_chameleon_build_hdma_table(s);
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: sting_chameleon_cloak_init(s); break;
    case 0x02u: sting_chameleon_cloak_wait(s); break;
    case 0x04u: sting_chameleon_cloak_fade(s); break;
    case 0x06u: sting_chameleon_cloak_end(s); break;
    default: break;
    }
}

void sting_chameleon_stealth_init(MmxState *s) {
    mmx_dp_w8(s, 0x38u, 0x00u);
    s->a = (s->a & 0xFF00u) | 0x03u;
    object_anim_start(s);
    prng_next(s);
    if ((s->a & 0x0Fu) < 0x06u) {
        mmx_dp_w8(s, 0x03u, 0x02u);
        uint16_t cam_x = mmx_wram_r16(s, WRAM_OBJ_CAMERA_X);
        uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
        uint16_t off = ((uint16_t)(cam_x + 0x0080u) < ox) ? 0x0030u : 0x00D0u;
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, (uint16_t)(off + cam_x));
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0030u));
        mmx_wram_w16(s, WRAM_SCRATCH, ox);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
        angle_between_points(s);
        uint16_t idx = (uint16_t)((s->a & 0x00FFu) << 2);
        mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE37u + idx)));
        uint16_t vy = mmx_rom_r16(s, 0x06u, (uint16_t)(0xEE39u + idx));
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        s->a = vy;
        distance_long(s);
        mmx_dp_w8(s, 0x34u, (uint8_t)(mmx_wram_r8(s, WRAM_SCRATCH) + 1u));
        uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x40u);
        if ((mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) == 0u) {
            attr |= 0x40u;
        }
        mmx_dp_w8(s, OBJ_ATTR, attr);
        return;
    }
    sting_chameleon_stealth_start_stalk(s);
}

void sting_chameleon_stealth_move(MmxState *s) {
    object_apply_speed(s);
    object_anim_advance(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC771u);
    s->a = 0xC771u;
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    bool done = (t == 0u);
    if (!done) {
        object_collide_terrain(s);
        done = (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u);
    }
    if (done) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x20u);
        s->a = (s->a & 0xFF00u) | 0x76u;
        apu_queue_sound_at_object_long(s);
    }
}

void sting_chameleon_stealth_fade_step(MmxState *s) {
    sting_chameleon_build_hdma_table(s);
    sting_chameleon_fade_palette(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, (uint8_t)(mmx_dp_r8(s, 0x03u) + 2u));
        mmx_dp_w8(s, 0x34u, 0x20u);
    }
}

void sting_chameleon_stealth_uncloak_1(MmxState *s) {
    sting_chameleon_build_hdma_table(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
        mmx_dp_w8(s, 0x37u, 0x00u);
    }
}

void sting_chameleon_stealth_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x03u, 0x08u);
        mmx_dp_w8(s, 0x34u, 0x20u);
    }
}

void sting_chameleon_stealth_stalk(MmxState *s) {
    object_apply_speed(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC771u);
    s->a = 0xC771u;
    object_collide_terrain(s);
    sting_chameleon_player_zone(s);
    if ((s->a & 0xFFu) != 0u) {
        mmx_dp_w8(s, 0x39u, (uint8_t)(s->a & 0xFFu));
        mmx_dp_w8(s, 0x03u, 0x0Cu);
        mmx_dp_w8(s, 0x34u, 0x20u);
        s->a = (s->a & 0xFF00u) | 0x76u;
        apu_queue_sound_at_object_long(s);
        return;
    }
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x38u) + 1u);
    mmx_dp_w8(s, 0x38u, c);
    if (c < 0x03u) {
        sting_chameleon_stealth_start_stalk(s);
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x0Eu);
    mmx_dp_w8(s, 0x34u, 0x20u);
    s->a = (s->a & 0xFF00u) | 0x76u;
    apu_queue_sound_at_object_long(s);
}

void sting_chameleon_stealth_uncloak_2(MmxState *s) {
    sting_chameleon_build_hdma_table(s);
    sting_chameleon_fade_palette(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        sting_chameleon_player_zone(s);
        if ((s->a & 0xFFu) != 0u) {
            mmx_dp_w8(s, 0x39u, (uint8_t)(s->a & 0xFFu));
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Au);
        mmx_dp_w8(s, 0x03u, 0x00u);
        mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
        mmx_dp_w8(s, 0x37u, 0x00u);
    }
}

void sting_chameleon_stealth_end(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x00u);
}

void sting_chameleon_sub_stealth_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: sting_chameleon_stealth_init(s); break;
    case 0x02u: sting_chameleon_stealth_move(s); break;
    case 0x04u: sting_chameleon_stealth_fade_step(s); break;
    case 0x06u: sting_chameleon_stealth_uncloak_1(s); break;
    case 0x08u: sting_chameleon_stealth_stalk(s); break;
    case 0x0Au: sting_chameleon_stealth_fade_step(s); break;
    case 0x0Cu: sting_chameleon_stealth_uncloak_2(s); break;
    case 0x0Eu: sting_chameleon_stealth_fade_step(s); break;
    case 0x10u: sting_chameleon_stealth_end(s); break;
    case 0x12u: sting_chameleon_stealth_wait(s); break;
    default: break;
    }
}

void sting_chameleon_hang_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    s->a = (s->a & 0xFF00u) | 0x04u;
    object_anim_start(s);
    mmx_dp_w8(s, 0x34u, 0x20u);
}

void sting_chameleon_hang_aim(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        prng_next(s);
        mmx_dp_w8(s, 0x34u, (uint8_t)((s->a & 0x7Fu) + 0x3Cu));
        mmx_dp_w8(s, 0x03u, 0x04u);
    }
}

void sting_chameleon_hang_shake(MmxState *s) {
    object_anim_advance(s);
    uint8_t t = mmx_dp_r8(s, 0x34u);
    if (t == 0u) {
        if ((mmx_dp_r8(s, OBJ_FRAME) & 0x7Fu) == 0x0Au) {
            mmx_dp_w8(s, 0x03u, 0x06u);
            mmx_dp_w8(s, 0x34u, 0x20u);
        }
        return;
    }
    mmx_dp_w8(s, 0x34u, (uint8_t)(t - 1u));
    uint8_t frame = mmx_dp_r8(s, OBJ_FRAME);
    if ((frame & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(frame & 0x7Fu));
        enemy_shot_table_find_free(s);
        if (s->z) {
            uint16_t slot = s->x;
            mmx_wram_w8(s, slot, (uint8_t)(mmx_wram_r8(s, slot) + 1u));
            mmx_wram_w8(s, (uint32_t)slot + 0x0Au, 0x11u);
            mmx_wram_w8(s, (uint32_t)slot + 0x0Bu, 0x00u);
            mmx_wram_w16(s, (uint32_t)slot + 0x0Cu, s->dp);
        }
    }
}

void sting_chameleon_hang_end(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void sting_chameleon_sub_hang_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: sting_chameleon_hang_init(s); break;
    case 0x02u: sting_chameleon_hang_aim(s); break;
    case 0x04u: sting_chameleon_hang_shake(s); break;
    case 0x06u: sting_chameleon_hang_end(s); break;
    default: break;
    }
}

void sting_chameleon_sting_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x38u, 0x00u);
    s->a = (s->a & 0xFF00u) | 0x08u;
    object_anim_start(s);
    object_face_player(s);
}

void sting_chameleon_sting_windup(MmxState *s) {
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (af == 0u) {
        return;
    }
    if ((af & 0x80u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x20u);
        return;
    }
    uint8_t frame = mmx_dp_r8(s, OBJ_FRAME);
    if ((frame & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_FRAME, (uint8_t)(frame & 0x7Fu));
        sting_chameleon_fire_stings(s);
    }
}

void sting_chameleon_sting_fire(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x34u) - 1u);
    mmx_dp_w8(s, 0x34u, t);
    if (t != 0u) {
        return;
    }
    prng_next(s);
    if ((s->a & 0x0Fu) < 0x0Cu) {
        uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x38u) + 1u);
        mmx_dp_w8(s, 0x38u, c);
        if (c < 0x03u) {
            s->a = (s->a & 0xFF00u) | 0x08u;
            object_anim_start(s);
            mmx_dp_w8(s, 0x03u, 0x02u);
            return;
        }
    }
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    prng_next(s);
    if ((s->a & 0x0Fu) < 0x03u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void sting_chameleon_sub_sting_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: sting_chameleon_sting_init(s); break;
    case 0x02u: sting_chameleon_sting_windup(s); break;
    case 0x04u: sting_chameleon_sting_fire(s); break;
    default: break;
    }
}

void sting_chameleon_tongue_init(MmxState *s) {
    mmx_dp_w8(s, 0x38u, 0x00u);
    if (mmx_dp_r8(s, 0x2Fu) == 0u) {
        s->a = (s->a & 0xFF00u) | 0x07u;
        object_anim_start(s);
        s->a = (s->a & 0xFF00u) | 0x7Cu;
        apu_queue_sound_at_object_long(s);
        object_face_player(s);
        mmx_dp_w8(s, 0x03u, 0x04u);
        return;
    }
    uint8_t anim = (uint8_t)(mmx_dp_r8(s, 0x39u) + 0x0Bu);
    s->a = (s->a & 0xFF00u) | anim;
    object_anim_start(s);
    s->a = (s->a & 0xFF00u) | 0x7Cu;
    apu_queue_sound_at_object_long(s);
    mmx_dp_w8(s, 0x03u, 0x02u);
}

void sting_chameleon_tongue_extend(MmxState *s) {
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (af == 0u) {
        return;
    }
    if ((af & 0x80u) != 0u) {
        uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x38u) + 1u);
        mmx_dp_w8(s, 0x38u, c);
        if (c < 0x03u) {
            sting_chameleon_player_zone(s);
            if ((s->a & 0xFFu) != 0u) {
                s->a = (s->a & 0xFF00u) | (uint8_t)((s->a & 0xFFu) + 0x0Bu);
                object_anim_start(s);
                s->a = (s->a & 0xFF00u) | 0x7Cu;
                apu_queue_sound_at_object_long(s);
                return;
            }
        }
        mmx_dp_w8(s, 0x03u, 0x00u);
        prng_next(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, ((s->a & 0x0Fu) < 0x08u) ? 0x00u : 0x02u);
        return;
    }
    uint16_t hb = (uint16_t)(0xC77Fu + (uint16_t)((uint8_t)((af - 1u) << 2)));
    mmx_dp_w16(s, OBJ_HITBOX, hb);
    s->a = hb;
    enemy_contact_damage(s);
}

void sting_chameleon_tongue_retract(MmxState *s) {
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (af == 0u) {
        return;
    }
    if ((af & 0x80u) != 0u) {
        uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x38u) + 1u);
        mmx_dp_w8(s, 0x38u, c);
        if (c < 0x03u) {
            sting_chameleon_test_player_near(s);
            if (s->c) {
                s->a = (s->a & 0xFF00u) | 0x07u;
                object_anim_start(s);
                s->a = (s->a & 0xFF00u) | 0x7Cu;
                apu_queue_sound_at_object_long(s);
                return;
            }
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xC77Bu);
    s->a = 0xC77Bu;
    enemy_contact_damage(s);
}

void sting_chameleon_sub_tongue_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: sting_chameleon_tongue_init(s); break;
    case 0x02u: sting_chameleon_tongue_extend(s); break;
    case 0x04u: sting_chameleon_tongue_retract(s); break;
    default: break;
    }
}

void sting_chameleon_hop_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0xFF00u : 0x0100u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    s->a = 0x0202u;
    object_anim_start(s);
}

void sting_chameleon_hop_air(MmxState *s) {
    object_apply_accel_down(s);
    object_anim_advance(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC771u);
    s->a = 0xC771u;
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
    }
}

void sting_chameleon_hop_land(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w8(s, 0x03u, 0x00u);
    }
}

void sting_chameleon_sub_hop_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
    case 0x00u: sting_chameleon_hop_init(s); break;
    case 0x02u: sting_chameleon_hop_air(s); break;
    case 0x04u: sting_chameleon_hop_land(s); break;
    default: break;
    }
}

void sting_chameleon_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x3Au)));
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: sting_chameleon_sub_jump_dispatch(s); break;
    case 0x02u: sting_chameleon_sub_cloak_dispatch(s); break;
    case 0x04u: sting_chameleon_sub_stealth_dispatch(s); break;
    case 0x06u: sting_chameleon_sub_hang_dispatch(s); break;
    case 0x08u: sting_chameleon_sub_sting_dispatch(s); break;
    case 0x0Au: sting_chameleon_sub_tongue_dispatch(s); break;
    case 0x0Cu: sting_chameleon_sub_hop_dispatch(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, 0x37u) == 0u) {
        uint8_t f = (uint8_t)(mmx_dp_r8(s, OBJ_FRAME) & 0x7Fu);
        uint8_t idx = (uint8_t)(mmx_rom_r8(s, 0x06u, (uint16_t)(0xC71Fu + f)) << 2);
        uint16_t hb = (uint16_t)(0xC751u + idx);
        mmx_dp_w16(s, OBJ_HITBOX, hb);
        s->a = hb;
        mmx_dp_w8(s, 0x28u, (mmx_dp_r8(s, 0x33u) == 0u) ? 0x06u : 0x05u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
            enemy_test_player_shots(s);
            if (!s->z) {
                if (s->n) {
                    mmx_dp_w8(s, OBJ_STATE, 0x06u);
                    mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
                    mmx_dp_w8(s, 0x03u, 0x00u);
                    s->a = (s->a & 0xFF00u) | 0x15u;
                    object_anim_start(s);
                    mmx_dp_w8(s, 0x37u, 0x00u);
                    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
                    mmx_dp_w8(s, OBJ_ATTR, 0x29u);
                    mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, mmx_dp_r8(s, 0x3Bu));
                    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + mmx_dp_r8(s, 0x35u), 0x00u);
                    s->a = (s->a & 0xFF00u) | 0x13u;
                    apu_queue_sound_at_object_long(s);
                    object_face_player(s);
                    object_update_visibility(s);
                    return;
                }
                if (mmx_dp_r8(s, 0x33u) == 0u) {
                    s->a = (s->a & 0xFF00u) | 0x13u;
                    apu_queue_sound_at_object_long(s);
                    mmx_dp_w8(s, 0x33u, 0x3Cu);
                    uint8_t w = mmx_wram_r8(s, 0x1F1Du);
                    if (w == 0x0Du || w == 0x16u) {
                        mmx_dp_w8(s, OBJ_SUB_STATE, 0x0Cu);
                        mmx_dp_w8(s, 0x03u, 0x00u);
                    }
                }
            }
        }
    }
    uint8_t inv = mmx_dp_r8(s, 0x33u);
    if (inv != 0u) {
        inv = (uint8_t)(inv - 1u);
        mmx_dp_w8(s, 0x33u, inv);
        if (mmx_dp_r8(s, 0x37u) != 0u || (inv & 0x03u) != 0u) {
            mmx_dp_w8(s, 0x30u, mmx_dp_r8(s, 0x37u));
            object_update_visibility(s);
            return;
        }
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x0Eu));
    }
    if (mmx_dp_r8(s, 0x37u) == 0u) {
        enemy_contact_damage(s);
    }
    mmx_dp_w8(s, 0x30u, mmx_dp_r8(s, 0x37u));
    object_update_visibility(s);
}

void sting_chameleon_state_defeat(MmxState *s) {
    boss_defeat_step(s);
    if (s->n) {
        if (mmx_wram_r8(s, WRAM_LEVEL_ID) >= 0x09u) {
            s->a = (s->a & 0xFF00u) | 0x1Cu;
            apu_play_song_long(s);
            s->a = (s->a & 0xFF00u) | 0xF5u;
            s->y = 0x03u;
            apu_queue_command_long(s);
            mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
            mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
            mmx_reg_w8(s, HW_CGADSUB, 0x00u);
            mmx_reg_w8(s, HW_CGWSEL, 0x00u);
        }
        object_delete_keep_record(s);
        return;
    }
    if (mmx_dp_r8(s, 0x03u) < 0x14u) {
        object_anim_advance(s);
        object_update_visibility(s);
    }
}

void boss_sting_chameleon(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: sting_chameleon_state_init(s); break;
    case 0x02u: sting_chameleon_state_intro_dispatch(s); break;
    case 0x04u: sting_chameleon_state_active(s); break;
    case 0x06u: sting_chameleon_state_defeat(s); break;
    default: break;
    }
}
