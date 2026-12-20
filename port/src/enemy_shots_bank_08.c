#include "mmx_routines.h"

void object_face_player_bank_07(MmxState *s) {
    if (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x40u));
    } else {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0xBFu));
    }
}

void enemy_shot_type_02(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x04u);
        object_anim_start(s);
        uint16_t xspd = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x0200u : 0xFE00u;
        mmx_dp_w16(s, OBJ_X_SPEED, xspd);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC937u);
        mmx_dp_w8(s, 0x35u, 0x3Cu);
        mmx_dp_w8(s, 0x27u, 0x02u);
        mmx_dp_w8(s, 0x26u, 0x02u);
        mmx_dp_w8(s, 0x28u, 0x02u);
        mmx_dp_w8(s, 0x30u, 0x00u);
    }
    object_anim_advance(s);
    object_apply_speed_x(s);
    enemy_contact_damage(s);
    if ((s->a & 0xFFu) != 0u) {
        object_delete_clear_2c(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x35u) - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_30_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, 0x2Du);
    mmx_dp_w8(s, 0x18u, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, OBJ_ANIM, 0x3Eu);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x06u);
    object_anim_start(s);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x44u);
    apu_queue_sound_at_object_long(s);
    mmx_dp_w8(s, 0x27u, 0x0Cu);
    mmx_dp_w8(s, 0x26u, 0x0Cu);
    mmx_dp_w8(s, 0x30u, 0x0Cu);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD86Bu);
    enemy_contact_damage(s);
}

void enemy_shot_30_state_active(MmxState *s) {
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (af & 0x80u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(0xD86Bu + ((uint16_t)(af & 0x7Fu) << 2)));
    enemy_contact_damage(s);
}

void enemy_shot_30_state_fade(MmxState *s) {
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if (af & 0x80u) {
        object_delete_clear_2c(s);
        return;
    }
    uint16_t hb = (uint16_t)(0xD873u + ((uint16_t)(af & 0x7Fu) << 3));
    mmx_dp_w16(s, OBJ_HITBOX, hb);
    enemy_contact_damage(s);
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(hb + 0x0004u));
    enemy_contact_damage(s);
}

void enemy_shot_type_30(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_30_state_init(s); break;
        case 0x02u: enemy_shot_30_state_active(s); break;
        case 0x04u: enemy_shot_30_state_fade(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void enemy_shot_31_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x2Fu));
    mmx_dp_w8(s, 0x18u, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, 0x3Eu);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Bu);
    object_anim_start(s);
    mmx_dp_w8(s, 0x28u, 0x00u);
    uint8_t idx = (uint8_t)((uint8_t)(mmx_dp_r8(s, OBJ_PARAM) + 0x0Cu) << 2);
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xEE39u + idx)) << 2));
    uint16_t vx = mmx_rom_r16(s, s->db, (uint16_t)(0xEE37u + idx));
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        vx = (uint16_t)(0u - vx);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(vx << 2));
    mmx_dp_w16(s, OBJ_HITBOX, 0xD7B5u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x33u);
    apu_queue_sound_at_object_long(s);
    mmx_dp_w8(s, 0x27u, 0x0Au);
    mmx_dp_w8(s, 0x26u, 0x0Au);
    object_update_visibility(s);
}

void enemy_shot_31_state_charge(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
        object_anim_start(s);
    }
    object_update_visibility(s);
}

void enemy_shot_31_state_move(MmxState *s) {
    object_apply_speed(s);
    object_anim_advance(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    enemy_contact_damage(s);
}

void enemy_shot_type_31(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_31_state_init(s); break;
        case 0x02u: enemy_shot_31_state_charge(s); break;
        case 0x04u: enemy_shot_31_state_move(s); break;
        default: break;
    }
}

void enemy_shot_32_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    uint16_t vx = (uint16_t)(((uint16_t)mmx_dp_r8(s, OBJ_PARAM) << 6) + 0xFC00u);
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        vx = (uint16_t)(0u - vx);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0xF800u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD7B9u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x2Fu));
    mmx_dp_w8(s, OBJ_ANIM, 0x3Eu);
    mmx_dp_w8(s, 0x18u, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x0Eu);
    mmx_dp_w8(s, 0x27u, 0x0Eu);
    mmx_dp_w8(s, 0x28u, 0x00u);
    s->a = 0xD712u;
    object_anim_start(s);
    object_update_visibility(s);
}

void enemy_shot_32_state_move(MmxState *s) {
    object_apply_speed(s);
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    enemy_contact_damage(s);
}

void enemy_shot_type_32(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_32_state_init(s); break;
        case 0x02u: enemy_shot_32_state_move(s); break;
        default: break;
    }
}

void enemy_shot_type_26(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, 0x30u, 0x00u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        mmx_dp_w8(s, 0x26u, 0x02u);
        mmx_dp_w8(s, 0x27u, 0x02u);
        mmx_dp_w8(s, 0x28u, 0x02u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC3C5u);
        mmx_dp_w8(s, OBJ_ANIM, 0x9Bu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Fu);
        object_anim_start(s);
    }
    object_anim_advance(s);
    object_apply_speed(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    enemy_contact_damage(s);
}

void enemy_shot_28_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 138u));
    mmx_dp_w8(s, OBJ_ATTR, 0x2Du);
    mmx_dp_w8(s, OBJ_ANIM, 0x91u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
    object_anim_start(s);
    mmx_dp_w16(s, OBJ_X_SPEED, (mmx_dp_r8(s, OBJ_PARAM) != 0u) ? 0x0400u : 0xFC00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3C9u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, 0x27u, 0x04u);
    mmx_dp_w8(s, 0x28u, 0x04u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, 0x37u, 0x78u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    object_update_visibility(s);
}

static void enemy_shot_28_common_tail(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    object_anim_advance(s);
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_shot_28_state_move_x(MmxState *s) {
    object_apply_speed_x(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x08u);
        object_probe_tile_long(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, ((s->a & 0xFFu) >= 0x34u) ? 0x0400u : 0xFC00u);
    }
    enemy_shot_28_common_tail(s);
}

void enemy_shot_28_state_move_y(MmxState *s) {
    object_apply_speed_y(s);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x0Cu) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
        mmx_dp_w8(s, OBJ_PROBE_X, 0x08u);
        object_probe_tile_long(s);
        mmx_dp_w16(s, OBJ_X_SPEED, ((s->a & 0xFFu) >= 0x34u) ? 0xFC00u : 0x0400u);
    }
    enemy_shot_28_common_tail(s);
}

void enemy_shot_type_28(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_28_state_init(s); break;
        case 0x02u: enemy_shot_28_state_move_x(s); break;
        case 0x04u: enemy_shot_28_state_move_y(s); break;
        default: break;
    }
}

void enemy_shot_29_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3D3u);
    s->a = (uint16_t)(0xC300u | mmx_dp_r8(s, OBJ_PARAM));
    object_anim_start(s);
    object_update_visibility(s);
}

void enemy_shot_29_state_fall(MmxState *s) {
    enemy_contact_damage(s);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0x08u) {
        object_apply_accel_up(s);
    } else {
        object_apply_accel_down(s);
    }
    object_anim_advance(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_type_29(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_29_state_init(s); break;
        case 0x02u: enemy_shot_29_state_fall(s); break;
        default: break;
    }
}

void enemy_shot_2b_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x27u, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3D7u);
    s->a = 0xC302u;
    object_anim_start(s);
}

void enemy_shot_2b_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if (tf & 0x04u) {
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x03u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    if (tf & 0x03u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    }
    object_anim_advance(s);
}

void enemy_shot_2b_state_land(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    object_face_player_bank_07(s);
    uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
    if (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) {
        mmx_dp_w16(s, OBJ_X_SPEED, (p != 0u) ? 0x0300u : 0x0100u);
    } else {
        mmx_dp_w16(s, OBJ_X_SPEED, (p != 0u) ? 0xFD00u : 0xFF00u);
    }
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    s->a = (uint16_t)((s->a & 0xFF00u) | ((p != 0u) ? 0x0Au : 0x04u));
    object_anim_start(s);
}

void enemy_shot_2b_state_crawl_x(MmxState *s) {
    object_apply_speed_x(s);
    mmx_dp_w8(s, OBJ_PROBE_X, (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) ? 0x08u : 0xF8u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) == 0x3Bu) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        s->a = (uint16_t)((s->a & 0xFF00u) | ((p != 0u) ? 0x0Bu : 0x05u));
        object_anim_start(s);
        mmx_dp_w16(s, OBJ_Y_SPEED, (p != 0u) ? 0x0300u : 0x0100u);
        mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC3E1u);
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
    }
    object_anim_advance(s);
}

void enemy_shot_2b_state_crawl_y(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
}

void enemy_shot_type_2b(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_2b_state_init(s); break;
        case 0x02u: enemy_shot_2b_state_fall(s); break;
        case 0x04u: enemy_shot_2b_state_land(s); break;
        case 0x06u: enemy_shot_2b_state_crawl_x(s); break;
        case 0x08u: enemy_shot_2b_state_crawl_y(s); break;
        default: break;
    }
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, (uint32_t)(parent + OBJ_STATE)) == 0x06u) {
        object_spawn_effect_here(s);
        object_delete_clear_2c(s);
        return;
    }
    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    if (!s->z && (mmx_dp_r8(s, 0x27u) & 0x7Fu) == 0u) {
        object_spawn_effect_here(s);
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_type_2c(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x28u));
        mmx_dp_w8(s, OBJ_ANIM, 0xA2u);
        mmx_dp_w8(s, 0x18u, 0x40u);
        mmx_dp_w8(s, 0x37u, 0x14u);
        mmx_dp_w8(s, 0x27u, 0x0Eu);
        mmx_dp_w8(s, 0x26u, 0x0Eu);
        mmx_dp_w8(s, 0x30u, 0x0Eu);
        mmx_dp_w8(s, 0x28u, 0x00u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
        object_anim_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3EFu);
    enemy_contact_damage(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3F3u);
    enemy_contact_damage(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3F7u);
    enemy_contact_damage(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3FBu);
    enemy_contact_damage(s);
    if (t & 1u) {
        object_update_visibility(s);
    }
}

void enemy_shot_type_2d(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if ((mmx_wram_r8(s, (uint32_t)(parent + 0x27u)) & 0x7Fu) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w8(s, OBJ_ANIM, 0xA1u);
        mmx_dp_w8(s, 0x18u, 0x00u);
        uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x29u);
        mmx_dp_w8(s, OBJ_ATTR, attr);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Cu);
        object_anim_start(s);
        mmx_dp_w8(s, 0x27u, 0x08u);
        mmx_dp_w8(s, 0x26u, 0x08u);
        mmx_dp_w8(s, 0x30u, 0x01u);
        mmx_dp_w8(s, 0x28u, 0x00u);
        uint8_t p = mmx_dp_r8(s, OBJ_PARAM);
        uint8_t ang = (attr & 0x40u) ? (uint8_t)(0x0Eu - p) : (uint8_t)(p + 0x12u);
        uint8_t idx = (uint8_t)(ang << 2);
        mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xEE37u + idx)) << 2));
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(0xEE39u + idx)) << 2));
        mmx_dp_w16(s, OBJ_HITBOX, 0xC3EBu);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x33u);
        apu_queue_sound_at_object_long(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) == 0u) {
        object_anim_advance(s);
        object_update_visibility(s);
        return;
    }
    object_apply_speed(s);
    enemy_contact_damage(s);
    if ((s->a & 0xFFu) != 0u) {
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_2e_state_init(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x27u, 0x04u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Fu);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    } else {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, 0x27u, 0x02u);
        s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Au);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    }
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3FFu);
    mmx_dp_w8(s, 0x28u, 0x00u);
}

void enemy_shot_2e_state_move(MmxState *s) {
    object_apply_speed(s);
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0x00u);
    object_probe_tile_long(s);
    if ((s->a & 0xFFu) == 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Bu);
    object_anim_start(s);
    mmx_dp_w8(s, 0x37u, 0x02u);
    while (mmx_dp_r8(s, 0x37u) != 0u) {
        enemy_shot_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x2Eu);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | 0x04u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ANIM), mmx_dp_r8(s, OBJ_ANIM));
        mmx_wram_w8(s, (uint32_t)(slot + 0x18u), mmx_dp_r8(s, 0x18u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x01u);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_SPEED), 0x0000u);
        uint8_t rem = mmx_dp_r8(s, 0x37u);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_SPEED), (rem == 0x01u) ? 0xFC00u : 0x0400u);
        mmx_dp_w8(s, 0x37u, (uint8_t)(rem - 1u));
    }
}

void enemy_shot_2e_state_slide(MmxState *s) {
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void enemy_shot_2e_state_expire(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        object_delete_clear_2c(s);
    } else {
        object_anim_advance(s);
    }
}

void enemy_shot_type_2e(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_2e_state_init(s); break;
        case 0x02u: enemy_shot_2e_state_move(s); break;
        case 0x04u: enemy_shot_2e_state_slide(s); break;
        case 0x06u: enemy_shot_2e_state_expire(s); break;
        default: break;
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}

void enemy_shot_2f_state_init(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x0Eu);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC3FFu);
    mmx_dp_w8(s, 0x28u, 0x00u);
}

void enemy_shot_2f_state_move(MmxState *s) {
    object_apply_speed(s);
}

void enemy_shot_type_2f(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: enemy_shot_2f_state_init(s); break;
        case 0x02u: enemy_shot_2f_state_move(s); break;
        default: break;
    }
    if (mmx_wram_r8(s, WRAM_PLAYER_SCRIPT_HOLD) == 0u &&
        mmx_wram_r8(s, 0x1F0Cu) == 0u &&
        mmx_wram_r8(s, WRAM_PLAYER_HIT_IMMUNE) == 0u) {
        s->x = 0x0BA8u;
        object_test_hitbox_overlap(s);
        if (s->c) {
            obj_list_1928_find_free(s);
            if (s->z) {
                uint16_t slot = s->x;
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x3Fu);
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ANIM), mmx_dp_r8(s, OBJ_ANIM));
                mmx_wram_w8(s, (uint32_t)(slot + OBJ_ATTR), mmx_dp_r8(s, OBJ_ATTR));
                mmx_wram_w8(s, (uint32_t)(slot + 0x18u), mmx_dp_r8(s, 0x18u));
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_wram_r16(s, WRAM_PLAYER_X_POS));
                mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
                player_set_sub_state_1e(s);
                object_delete_clear_2c(s);
                return;
            }
        }
    }
    object_anim_advance(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete_clear_2c(s);
    }
}
