#include "mmx_routines.h"

void effect_planty_fragment_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 4u));
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x04u);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x0Bu);
    set_a8(s, 0x07u);
    object_anim_start(s);
}

void effect_planty_fragment_state_active(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        if (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
            mmx_dp_w8(s, 0x03u, 0x3Cu);
            mmx_dp_w8(s, OBJ_Y_SPEED, 0xE0u);
            mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0xFFu);
        }
        object_apply_accel_down_left(s);
        object_update_visibility(s);
        return;
    }
    object_apply_speed_y(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
    mmx_dp_w8(s, 0x03u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    if (t & 1u) {
        object_update_visibility(s);
    }
    object_anim_advance(s);
}

void effect_planty_fragment_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void effect_planty_fragment(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: effect_planty_fragment_state_init(s); break;
        case 0x02u: effect_planty_fragment_state_active(s); break;
        case 0x04u: effect_planty_fragment_state_delete(s); break;
        default: break;
    }
}

void effect_explosion(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x30u) | 0x04u));
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        set_a8(s, mmx_dp_r8(s, OBJ_PARAM));
        object_anim_start(s);
        object_update_visibility(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_keep_record(s);
    }
}

void effect_falling_particle(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 137u));
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 137u));
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        mmx_dp_w8(s, OBJ_ANIM, 0x90u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x04u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w8(s, 0x03u, (uint8_t)(((uint16_t)(s->dp - 0x1928u) >> 5) & 0xFFu));
    }
    object_apply_accel_down(s);
    object_anim_advance(s);
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p == 0u) {
        object_delete_keep_record(s);
        return;
    }
    if ((mmx_dp_r8(s, 0x03u) ^ mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE)) & 1u) {
        object_update_visibility(s);
    }
}

void effect_hoganmer_shield_piece_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) << 2);
    uint16_t vx = mmx_rom_r16(s, s->db, (uint16_t)(0xDBBCu + idx));
    if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
        vx = (uint16_t)(0u - vx);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xDBBEu + idx)));
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x28u);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x02u);
    set_a8(s, (uint8_t)(0x0Bu + mmx_dp_r8(s, OBJ_PARAM)));
    object_anim_start(s);
}

void effect_hoganmer_shield_piece_state_fall(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 1u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
        }
    }
    object_apply_accel_down_left(s);
}

void effect_hoganmer_shield_piece_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void effect_hoganmer_shield_piece(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: effect_hoganmer_shield_piece_state_init(s); break;
        case 0x02u: effect_hoganmer_shield_piece_state_fall(s); break;
        case 0x04u: effect_hoganmer_shield_piece_state_delete(s); break;
        default: break;
    }
}

void effect_chain_ball_link_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x02u);
    set_a8(s, 0x0Au);
    object_anim_start(s);
}

void effect_chain_ball_link_sync_parent_attr(MmxState *s) {
    object_update_visibility(s);
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, (uint32_t)(parent + OBJ_ATTR)));
}

void effect_chain_ball_link_sub_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF0u) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR)));
    uint8_t idx = mmx_dp_r8(s, OBJ_PARAM);
    uint16_t vx = mmx_rom_r16(s, s->db, (uint16_t)(0xDBC8u + idx));
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        vx = (uint16_t)(0u - vx);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xDBCAu + idx)));
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    object_update_visibility(s);
}

void effect_chain_ball_link_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void effect_chain_ball_link_sub_fall(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 1u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            effect_chain_ball_link_state_delete(s);
            return;
        }
    }
    object_apply_accel_down_left(s);
}

void effect_chain_ball_link_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: effect_chain_ball_link_sub_init(s); break;
        case 0x02u: effect_chain_ball_link_sub_fall(s); break;
        case 0x04u: effect_chain_ball_link_state_delete(s); break;
        default: break;
    }
}

void effect_chain_ball_link(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: effect_chain_ball_link_state_init(s); break;
        case 0x02u: effect_chain_ball_link_sync_parent_attr(s); break;
        case 0x04u: effect_chain_ball_link_state_active(s); break;
        default: break;
    }
}

void effect_puff(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, 0x00u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x30u) | 0x04u));
        mmx_dp_w8(s, OBJ_ANIM, 0x17u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0xFFu);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x78u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        s->a = (uint16_t)((s->a & 0xFF00u) | (p & 0x7Fu));
        object_anim_start(s);
        if (p & 0x80u) {
            if (mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) != 0u) {
                dp_set_bits(s, OBJ_ATTR, 0x40u);
                mmx_dp_w16(s, OBJ_X_SPEED, 0xFF40u);
            } else {
                mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)~0x40u));
                mmx_dp_w16(s, OBJ_X_SPEED, 0x00C0u);
            }
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0200u);
        }
    }
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) == 0u) {
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u && mmx_dp_r8(s, OBJ_ANIM_TIMER) == 0x01u) {
            object_delete_keep_record(s);
        } else {
            object_update_visibility(s);
        }
        return;
    }
    object_apply_speed(s);
    uint16_t xspd = mmx_dp_r16(s, OBJ_X_SPEED);
    if (xspd & 0x8000u) {
        xspd = (uint16_t)(xspd + 0x0006u);
        if ((xspd & 0x8000u) == 0u) {
            object_delete_keep_record(s);
            return;
        }
    } else {
        xspd = (uint16_t)(xspd - 0x0006u);
        if (xspd & 0x8000u) {
            object_delete_keep_record(s);
            return;
        }
    }
    mmx_dp_w16(s, OBJ_X_SPEED, xspd);
    object_update_visibility(s);
}

void effect_unused_screen_center(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, 0x00u);
        mmx_dp_w8(s, OBJ_ATTR, 0x32u);
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0080u));
        uint16_t y = (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0070u);
        mmx_dp_w16(s, OBJ_Y_POS, y);
        mmx_dp_w8(s, 0x0Cu, 0x20u);
        mmx_dp_w8(s, OBJ_ANIM, 0x19u);
        s->a = (uint16_t)(y & 0xFF00u);
        object_anim_start(s);
        return;
    }
    uint8_t t = mmx_dp_r8(s, 0x0Cu);
    if (t != 0u) {
        mmx_dp_w8(s, 0x0Cu, (uint8_t)(t - 1u));
        return;
    }
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_keep_record(s);
        return;
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void effect_player_overlay(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        dp_set_bits(s, OBJ_ACTIVE, 0x80u);
        mmx_dp_w8(s, 0x18u, 0x00u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x70u) | 0x02u));
        mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
        uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
        mmx_dp_w16(s, OBJ_Y_POS, py);
        mmx_dp_w8(s, OBJ_ANIM, 0x60u);
        s->a = (uint16_t)((py & 0xFF00u) | mmx_dp_r8(s, OBJ_PARAM));
        object_anim_start(s);
        return;
    }
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    if (p == 0u) {
        mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
        mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    }
    if (mmx_wram_r8(s, WRAM_PLAYER_SUB_STATE) != mmx_rom_r8(s, s->db, (uint16_t)(0xDC64u + p)) ||
        (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
    object_anim_advance(s);
}

void effect_splash_tile_above(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, mmx_dp_r16(s, OBJ_X_POS));
    uint16_t off = (uint16_t)(mmx_wram_r8(s, 0x1F2Du) & 0xFFu);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, off);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - off - 0x0003u));
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    block_map_offset_at_long(s);
    uint16_t blk = mmx_wram_r16(s, WRAM_LAYER1_BLOCK_MAP + s->x);
    uint16_t cptr = mmx_wram_r16(s, WRAM_STAGE_COLLISION_PTR);
    uint8_t cbank = mmx_wram_r8(s, WRAM_STAGE_COLLISION_PTR + 2u);
    mmx_wram_w16(s, 0x0010u, cptr);
    mmx_wram_w16(s, 0x0012u, mmx_wram_r16(s, WRAM_STAGE_COLLISION_PTR + 2u));
    uint8_t tile = mmx_rom_r8(s, cbank, (uint16_t)(cptr + blk));
    s->a = (uint16_t)(tile & 0xFFu);
    s->dp = saved_dp;
}

void effect_splash(MmxState *s) {
    bool skip_adv = false;
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 24u));
        mmx_dp_w8(s, OBJ_ATTR, 0x25u);
        mmx_dp_w8(s, OBJ_ANIM, 0x1Au);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        s->a = (uint16_t)((s->a & 0xFF00u) | (p & 0x7Fu));
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        if (p & 0x02u) {
            mmx_dp_w8(s, OBJ_GRAVITY, 0x00u);
            mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
            uint16_t vy = (p & 0x80u) ? 0x00C0u : ((p & 1u) ? 0x0140u : 0x0200u);
            mmx_dp_w16(s, OBJ_Y_SPEED, vy);
            mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
            skip_adv = true;
        }
    }
    if (!skip_adv) {
        object_anim_advance(s);
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x02u) == 0u) {
            mmx_dp_w8(s, 0x19u, mmx_wram_r8(s, 0x1F2Du));
            if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
                mmx_dp_w8(s, 0x19u, 0x00u);
                object_delete_keep_record(s);
                return;
            }
            object_update_visibility(s);
            if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
                object_delete_keep_record(s);
            }
            return;
        }
    }
    object_apply_speed(s);
    effect_splash_tile_above(s);
    uint8_t tile = get_a8(s);
    if (tile != 0x0Du && tile != 0x0Eu) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
    }
}

void effect_grappling_arm_link_state_follow(MmxState *s) {
    uint16_t aux = mmx_dp_r16(s, OBJ_X_SPEED);
    if (mmx_wram_r8(s, (uint32_t)(aux + 0x37u)) != 0u) {
        prng_next(s);
        uint16_t vx = (s->a & 0x07FFu) >> 1;
        if (s->a & 1u) {
            vx = (uint16_t)(0u - vx);
        }
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        prng_next(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, s->a & 0x07FFu);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        object_update_visibility(s);
        return;
    }
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, parent) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    if (mmx_wram_r8(s, (uint32_t)(parent + 0x37u)) == 0u) {
        object_anim_advance(s);
    }
    uint16_t px31 = mmx_wram_r16(s, (uint32_t)(parent + 0x31u));
    uint16_t px05 = mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS));
    uint16_t diff = (px31 >= px05) ? (uint16_t)(px31 - px05) : (uint16_t)(px05 - px31);
    uint16_t acc = diff;
    uint8_t cnt = mmx_dp_r8(s, OBJ_PARAM);
    while (true) {
        cnt = (uint8_t)(cnt - 1u);
        if (cnt == 0u) {
            break;
        }
        acc = (uint16_t)(acc + diff);
    }
    uint16_t q = (uint16_t)(acc / 10u);
    bool flipped = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u);
    uint16_t base = (uint16_t)(px31 + (flipped ? 0xFFF6u : 0x000Au));
    if (flipped) {
        mmx_dp_w16(s, OBJ_Y_SPEED, base);
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(q + base));
    } else {
        mmx_dp_w16(s, OBJ_Y_SPEED, q);
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(base - q));
    }
    object_update_visibility(s);
}

void effect_grappling_arm_link_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 22u));
    mmx_dp_w8(s, OBJ_ANIM, 0x16u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    uint8_t anim = (uint8_t)(((mmx_dp_r8(s, OBJ_PARAM) & 0x06u) >> 1) + 0x07u);
    s->a = (uint16_t)((s->a & 0xFF00u) | anim);
    object_anim_start(s);
    effect_grappling_arm_link_state_follow(s);
}

void effect_grappling_arm_link_state_fall(MmxState *s) {
    object_anim_advance(s);
    object_apply_accel_down(s);
    if ((mmx_dp_r8(s, OBJ_PARAM) ^ mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE)) & 1u) {
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
    }
}

void effect_grappling_arm_link(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, (uint32_t)(parent + OBJ_ATTR)));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: effect_grappling_arm_link_state_init(s); break;
        case 0x02u: effect_grappling_arm_link_state_follow(s); break;
        case 0x04u: effect_grappling_arm_link_state_fall(s); break;
        default: break;
    }
}

void effect_death_orb_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x00u);
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x01u);
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR + 1u, 0x40u);
    uint8_t p = mmx_rom_r8(s, s->db, (uint16_t)(0xDC66u + mmx_dp_r8(s, OBJ_PARAM)));
    mmx_dp_w8(s, OBJ_PARAM, p);
    uint8_t idx = (uint8_t)(p << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xEE37u + idx)) << 1));
    uint16_t vy = mmx_rom_r16(s, s->db, (uint16_t)(0xEE39u + idx));
    mmx_dp_w16(s, OBJ_Y_SPEED, vy);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
    mmx_dp_w8(s, OBJ_ATTR, 0x32u);
    mmx_dp_w8(s, OBJ_ANIM, 0x1Du);
    s->a = (uint16_t)(vy & 0xFF00u);
    object_anim_start(s);
}

void effect_death_orb_state_orbit(MmxState *s) {
    object_apply_speed(s);
    object_anim_advance(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) + 1u);
    mmx_dp_w8(s, 0x03u, t);
    uint8_t lim = mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR);
    if (t >= lim) {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, (uint8_t)(lim + 1u));
        mmx_dp_w8(s, 0x03u, 0x00u);
        uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) + 2u);
        mmx_dp_w8(s, OBJ_PARAM, p);
        uint8_t idx = (uint8_t)((p & 0x1Fu) << 2);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xEE37u + idx)) << 1));
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xEE39u + idx)) << 1));
    }
    object_anim_advance(s);
    uint8_t rem = (uint8_t)(mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR + 1u) - 1u);
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR + 1u, rem);
    if (rem == 0u) {
        object_delete_keep_record(s);
    }
}

void effect_death_orb(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: effect_death_orb_state_init(s); break;
        case 0x02u: effect_death_orb_state_orbit(s); break;
        default: break;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_keep_record(s);
    }
}

void effect_road_attacker_piece(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        uint8_t y = (uint8_t)((uint8_t)(p << 3) + p);
        uint16_t parent = mmx_dp_r16(s, 0x0Cu);
        uint16_t ox = mmx_rom_r16(s, s->db, (uint16_t)(0xDC77u + y));
        uint16_t oy = mmx_rom_r16(s, s->db, (uint16_t)(0xDC79u + y));
        uint16_t vx = mmx_rom_r16(s, s->db, (uint16_t)(0xDC7Bu + y));
        uint16_t vy = mmx_rom_r16(s, s->db, (uint16_t)(0xDC7Du + y));
        if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
            ox = (uint16_t)(0u - ox);
            vx = (uint16_t)(0u - vx);
        }
        mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(ox + mmx_wram_r16(s, (uint32_t)(parent + OBJ_X_POS))));
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(oy + mmx_wram_r16(s, (uint32_t)(parent + OBJ_Y_POS))));
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        mmx_dp_w8(s, OBJ_ANIM, 0x1Fu);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        s->a = (uint16_t)((vy & 0xFF00u) | mmx_rom_r8(s, s->db, (uint16_t)(0xDC76u + y)));
        object_anim_start(s);
        return;
    }
    object_apply_accel_down(s);
    object_anim_advance(s);
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) ^ mmx_dp_r8(s, OBJ_PARAM)) & 1u) {
        object_update_visibility(s);
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
            object_delete_keep_record(s);
        }
    }
}

void effect_crusher_claw_link(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 30u));
        mmx_dp_w8(s, OBJ_ANIM, 0x20u);
        set_a8(s, 0x05u);
        object_anim_start(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        object_update_visibility(s);
        return;
    }
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x01u);
        set_a8(s, 0x06u);
        object_anim_start(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        object_update_visibility(s);
    }
}

void effect_crusher_debris(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 30u));
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 30u));
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        uint8_t idx = (uint8_t)(((mmx_wram_r16(s, WRAM_FRAME_COUNTER_EFFECTIVE) + mmx_dp_r16(s, OBJ_PARAM)) & 0x0007u) << 2);
        mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, s->db, (uint16_t)(0xDDE3u + idx)));
        uint16_t vy = mmx_rom_r16(s, s->db, (uint16_t)(0xDDE5u + idx));
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        mmx_dp_w8(s, 0x0Cu, 0x78u);
        mmx_dp_w8(s, OBJ_ANIM, 0x20u);
        s->a = (uint16_t)((vy & 0xFF00u) | mmx_rom_r8(s, s->db, (uint16_t)(0xDDDDu + mmx_dp_r8(s, OBJ_PARAM))));
        object_anim_start(s);
        return;
    }
    object_apply_accel_down_left(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x0Cu) - 1u);
    mmx_dp_w8(s, 0x0Cu, t);
    if (t == 0u) {
        object_delete_keep_record(s);
        return;
    }
    if (t & 1u) {
        object_update_visibility(s);
    }
}

void effect_cruiziler_ship_restore_palette(MmxState *s) {
    for (int16_t x = 0x1E; x >= 0; x -= 2) {
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + 160u + (uint32_t)x, mmx_rom_r16(s, 0x85u, (uint16_t)(0xD8E0u + (uint16_t)x)));
    }
    wram_inc8(s, WRAM_PALETTE_UPLOAD_FLAG);
}

void effect_cruiziler_ship_bob(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_FRAME) == 0u) {
        uint8_t a = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
        mmx_dp_w8(s, OBJ_ANIM, a);
        if (a == 0u) {
            mmx_dp_w8(s, OBJ_ANIM, 0x21u);
            mmx_dp_w8(s, OBJ_FRAME, 0x01u);
            mmx_dp_w16(s, OBJ_Y_SPEED, 0xFF7Du);
        }
        object_apply_accel_down_left(s);
        return;
    }
    uint8_t a = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM) - 1u);
    mmx_dp_w8(s, OBJ_ANIM, a);
    if (a == 0u) {
        mmx_dp_w8(s, OBJ_ANIM, 0x21u);
        mmx_dp_w8(s, OBJ_FRAME, 0x00u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0083u);
    }
    object_apply_accel_up_left(s);
}

void effect_cruiziler_ship_spawn_effect_weaving_bubble(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR) == 0u) {
        return;
    }
    object_test_out_of_range(s);
    if (s->c) {
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x03u) - 1u);
    mmx_dp_w8(s, 0x03u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x0Fu);
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = s->x;
    dp_dec8(s, OBJ_SPAWN_FLAG_ADDR);
    wram_inc8(s, (uint32_t)(slot + OBJ_ACTIVE));
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x1Bu);
    mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x80u);
    prng_next(s);
    uint16_t rx = s->a & 0x0007u;
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, rx);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + 0xFFF0u + rx));
    prng_next(s);
    uint16_t ry = s->a & 0x003Fu;
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, ry);
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + ry));
    mmx_wram_w16(s, (uint32_t)(slot + OBJ_SPAWN_FLAG_ADDR), s->dp);
}

void effect_cruiziler_ship_apply_tile_patches(MmxState *s) {
    uint8_t x = (uint8_t)(s->x & 0xFFu);
    for (int i = 0; i < 4; i++) {
        s->a = (uint16_t)((s->a & 0xFF00u) | x);
        tile_patch_apply(s);
        x = (uint8_t)(x + 1u);
    }
}

void effect_cruiziler_ship_sub_start_cycle(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p != 0u) {
        return;
    }
    s->a = (uint16_t)(s->a & 0xFF00u);
    palette_cycle_start(s);
    mmx_dp_w8(s, OBJ_PARAM, 0x3Cu);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    for (int16_t x = 6, y = 12; x >= 0; x -= 2, y -= 4) {
        mmx_wram_w16(s, 0x002Cu, mmx_rom_r16(s, s->db, (uint16_t)(0xDE13u + (uint16_t)y)));
        mmx_wram_w16(s, 0x002Eu, mmx_rom_r16(s, s->db, (uint16_t)(0xDE23u + (uint16_t)x)));
        set_a8(s, 0x0Bu);
        tile_patch_apply_at(s);
    }
    mmx_dp_w8(s, OBJ_ANIM, 0x25u);
    mmx_dp_w8(s, OBJ_FRAME, 0x00u);
    mmx_dp_w8(s, 0x03u, 0x01u);
    mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR, 0x08u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0049u);
    mmx_dp_w16(s, OBJ_Y_POS, 0x0000u);
}

void effect_cruiziler_ship_sub_patch_10(MmxState *s) {
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p != 0u) {
        return;
    }
    set_a8(s, 0x01u);
    palette_cycle_start(s);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, OBJ_PARAM, 0xFFu);
    s->x = 0x10u;
    effect_cruiziler_ship_apply_tile_patches(s);
}

void effect_cruiziler_ship_sub_end_cycle(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x0Fu) == 0u) {
        set_a8(s, 0x75u);
        apu_queue_sound_long(s);
    }
    palette_cycle_update(s);
    uint8_t p = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) - 1u);
    mmx_dp_w8(s, OBJ_PARAM, p);
    if (p == 0u) {
        mmx_dp_w8(s, OBJ_PARAM, 0xF0u);
        s->x = 0x0Cu;
        effect_cruiziler_ship_apply_tile_patches(s);
        mmx_wram_w8(s, WRAM_PLAYER_Y_SPEED, 0x00u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        return;
    }
    uint16_t saved_hb = mmx_dp_r16(s, OBJ_HITBOX);
    uint16_t saved_y = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_dp_w16(s, OBJ_HITBOX, 0xDE03u);
    mmx_dp_w16(s, 0x18u, saved_y);
    for (int16_t y = 12; y >= 0; y -= 4) {
        mmx_wram_w16(s, WRAM_SCRATCH + 0u, (uint16_t)y);
        mmx_dp_w16(s, OBJ_Y_POS, saved_y);
        mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(0xDE03u + (uint16_t)y));
        mmx_dp_w16(s, OBJ_X_POS, mmx_rom_r16(s, s->db, (uint16_t)(0xDE13u + (uint16_t)y)));
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xDE15u + (uint16_t)y)) + saved_y));
        effect_cruiziler_ship_spawn_effect_weaving_bubble(s);
        s->x = 0x0BA8u;
        object_test_hitbox_overlap(s);
        if (s->c) {
            if (mmx_wram_r16(s, WRAM_PLAYER_Y_SPEED) & 0x8000u) {
                mmx_wram_w16(s, WRAM_PLAYER_Y_SPEED, 0x0000u);
            }
            if (mmx_wram_r16(s, WRAM_SCRATCH + 6u) >= 0x0005u) {
                mmx_wram_w16(s, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) - 1u));
            }
            uint16_t avg_x = (uint16_t)((uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) + mmx_wram_r16(s, 0x0BCAu)) >> 1);
            mmx_wram_w16(s, WRAM_PLAYER_X_POS, avg_x);
            mmx_wram_w8(s, 0x0BE4u, 0x01u);
            mmx_wram_w8(s, WRAM_PLAYER_HURT_TIMER, 0x08u);
            break;
        }
    }
    mmx_dp_w16(s, OBJ_HITBOX, saved_hb);
    mmx_dp_w16(s, OBJ_Y_POS, mmx_dp_r16(s, 0x18u));
}

void effect_cruiziler_ship(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_PARAM, 0xF0u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x02u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        set_a8(s, 0x01u);
        palette_cycle_start(s);
        return;
    }
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    if (px < 0x115Cu || px >= 0x1800u || mmx_wram_r16(s, WRAM_PLAYER_Y_POS) >= 0x0350u) {
        return;
    }
    uint8_t hp = mmx_wram_r8(s, WRAM_PLAYER_HEALTH);
    if (hp == 0x80u) {
        effect_cruiziler_ship_restore_palette(s);
        return;
    }
    if ((hp & 0x7Fu) == 0u) {
        return;
    }
    mmx_wram_w8(s, 0x0BE4u, 0x00u);
    effect_cruiziler_ship_bob(s);
    palette_cycle_update(s);
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: effect_cruiziler_ship_sub_start_cycle(s); break;
        case 0x02u: effect_cruiziler_ship_sub_patch_10(s); break;
        case 0x04u: effect_cruiziler_ship_sub_end_cycle(s); break;
        default: break;
    }
}
