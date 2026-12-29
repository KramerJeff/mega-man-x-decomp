#include "mmx_routines.h"

static uint32_t shot_02_trail_addr(const MmxState *s, uint16_t off) {
    uint32_t bank = mmx_dp_r8(s, 0x28u);
    uint16_t base = mmx_dp_r16(s, 0x26u);
    return ((bank & 0x01u) << 16) | (uint16_t)(base + off);
}

static void player_shot_charge_2_advance_trail_idx(MmxState *s) {
    mmx_dp_w8(s, 0x3Au, (uint8_t)(mmx_dp_r8(s, 0x3Au) + 4u));
}

void player_shot_place_at_muzzle_long(MmxState *s) {
    uint8_t idx = mmx_dp_r8(s, 0x3Cu);
    uint8_t dx_raw = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBE39u + idx));
    uint8_t dy_raw = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBE3Au + idx));
    mmx_wram_w8(s, WRAM_SCRATCH, dx_raw);
    mmx_wram_w8(s, WRAM_SCRATCH + 1u, 0u);
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, dy_raw);
    mmx_wram_w8(s, WRAM_SCRATCH + 3u, ((dy_raw & 0x80u) != 0u) ? 0xFFu : 0x00u);
    uint16_t dx = mmx_wram_r16(s, WRAM_SCRATCH);
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        dx = (uint16_t)(0u - dx);
    }
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(dx + mmx_wram_r16(s, WRAM_PLAYER_X_POS)));
    uint16_t py = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + mmx_wram_r16(s, WRAM_SCRATCH + 2u));
    mmx_dp_w16(s, OBJ_Y_POS, py);
    s->a = py;
}

void player_shot_charge_2_load_spiral_offset(MmxState *s) {
    uint8_t idx = mmx_dp_r8(s, 0x3Cu);
    uint8_t dx_raw = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBE39u + idx));
    uint8_t dy_raw = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBE3Au + idx));
    mmx_wram_w8(s, WRAM_SCRATCH, dx_raw);
    mmx_wram_w8(s, WRAM_SCRATCH + 1u, 0u);
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, dy_raw);
    mmx_wram_w8(s, WRAM_SCRATCH + 3u, ((dy_raw & 0x80u) != 0u) ? 0xFFu : 0x00u);
    uint16_t dx = mmx_wram_r16(s, WRAM_SCRATCH);
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        dx = (uint16_t)(0u - dx);
    }
    uint16_t px = (uint16_t)(dx + mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_X_POS, px);
    s->a = px;
}

void player_shot_charge_2_clear_trail_buffer(MmxState *s) {
    for (int32_t x = 0x02FC; x >= 0; x -= 4) {
        mmx_wram_w16(s, 0x1B800u + (uint32_t)x, 0x7F00u);
        mmx_wram_w16(s, 0x1B802u + (uint32_t)x, 0x7F00u);
    }
    s->a = 0x7F00u;
    s->x8 = true;
}

void player_shot_charge_2_spawn_split_shots(MmxState *s) {
    for (int32_t y = 1; y >= 0; y--) {
        player_shot_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        wram_inc8(s, x);
        wram_inc8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x02u);
        mmx_wram_w8(s, (uint16_t)(x + 0x30u), 0x02u);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), (uint8_t)(((uint8_t)y + 1u) << 1));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_dp_r16(s, OBJ_Y_POS));
        uint16_t px = mmx_dp_r16(s, OBJ_X_POS);
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), px);
        s->a = px;
    }
    s->x8 = true;
}

void player_shot_charge_2_spawn_0c98_sparks(MmxState *s) {
    for (int32_t y = 3; y >= 0; y--) {
        obj_list_0c98_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), (uint8_t)y);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w16(s, (uint16_t)(x + 0x0Cu), s->dp);
        uint16_t trail = mmx_dp_r16(s, 0x26u);
        mmx_wram_w16(s, (uint16_t)(x + 0x1Au), trail);
        s->a = trail;
    }
    s->x8 = true;
}

void player_shot_charge_2_record_trail_point(MmxState *s) {
    uint8_t y = mmx_dp_r8(s, 0x3Au);
    uint16_t hi_bit = (mmx_dp_r8(s, OBJ_SPRITE_LIST) == 0u) ? 0x0000u : 0x4000u;
    uint16_t xw = (uint16_t)(hi_bit | mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, shot_02_trail_addr(s, y), xw);
    uint8_t y2 = (uint8_t)(y + 2u);
    uint16_t yw = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_wram_w16(s, shot_02_trail_addr(s, y2), yw);
    mmx_dp_w8(s, 0x3Au, (uint8_t)(y2 + 2u));
    s->a = (uint16_t)((yw & 0xFF00u) | (uint8_t)(y2 + 2u));
}

void player_shot_charge_2_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        uint8_t attr = (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u);
        mmx_dp_w8(s, OBJ_ATTR, attr);
        player_shot_charge_2_load_spiral_offset(s);
        mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + mmx_wram_r16(s, WRAM_SCRATCH + 2u)));
        player_shot_charge_2_clear_trail_buffer(s);
        wram_inc8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT);
    }
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAAF3u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBE7Du);
    uint8_t param = mmx_dp_r8(s, OBJ_PARAM);
    uint16_t buf = (uint16_t)(0xB800u + mmx_rom_r16(s, 0x86u, (uint16_t)(0xBE93u + param)));
    mmx_dp_w16(s, 0x26u, buf);
    s->a = buf;
    mmx_dp_w8(s, 0x28u, 0x7Fu);
    mmx_dp_w8(s, 0x3Au, 0u);
    mmx_dp_w8(s, OBJ_ANIM, 0x0Eu);
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x0Eu);
    mmx_dp_w8(s, OBJ_FRAME, 0u);
}

void player_shot_charge_2_fly_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x30u, 0u);
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) >> 1);
    mmx_dp_w8(s, 0x38u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xBE99u + idx)));
    set_a8(s, 0x04u);
    object_anim_start(s);
}

void player_shot_charge_2_fly_spiral(MmxState *s) {
    uint8_t sl = ((mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) != 0u) ? 0x02u : 0x00u;
    mmx_dp_w8(s, OBJ_SPRITE_LIST, sl);
    player_shot_charge_2_record_trail_point(s);
    if (mmx_dp_r8(s, 0x39u) == 0u) {
        uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
        mmx_dp_w8(s, 0x38u, t);
        if (t == 0u) {
            mmx_dp_w8(s, 0x39u, 1u);
            mmx_dp_w8(s, OBJ_Y_SPEED, 0xB6u);
            mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0xFAu);
            mmx_dp_w8(s, 0x38u, 0x08u);
        }
        object_apply_accel_down_left(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x39u, 0u);
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x4Au);
        mmx_dp_w8(s, OBJ_Y_SPEED + 1u, 0x05u);
        mmx_dp_w8(s, 0x38u, 0x08u);
    }
    object_apply_accel_up_left(s);
}

void player_shot_charge_2_fly_wait(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x03u, 0x04u);
    uint8_t param = mmx_dp_r8(s, OBJ_PARAM);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xBE8Du + param)) + mmx_dp_r16(s, OBJ_Y_POS)));
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xBE81u + param)));
    mmx_dp_w16(s, OBJ_GRAVITY, 0x00C0u);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0600u : 0xFA00u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    s->a = vx;
    mmx_dp_w8(s, 0x39u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xBE87u + param)));
    mmx_dp_w8(s, 0x38u, mmx_rom_r8(s, 0x86u, (uint16_t)(0xBE88u + param)));
    player_shot_charge_2_spawn_0c98_sparks(s);
    player_shot_charge_2_fly_spiral(s);
}

void player_shot_charge_2_sub_fly_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0u: player_shot_charge_2_fly_init(s); break;
        case 2u: player_shot_charge_2_fly_wait(s); break;
        case 4u: player_shot_charge_2_fly_spiral(s); break;
        default: break;
    }
}

void player_shot_charge_2_sub_charge_start(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        set_a8(s, 0x09u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        player_shot_charge_2_spawn_split_shots(s);
        set_a8(s, 0x04u);
        object_anim_start(s);
        set_a8(s, 0x02u);
        object_set_sub_state(s);
        return;
    }
    object_anim_advance(s);
    player_shot_charge_2_load_spiral_offset(s);
}

void player_shot_charge_2_state_active(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        dp_inc8(s, 0x30u);
        return;
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_charge_2_sub_charge_start(s); break;
        case 2u: player_shot_charge_2_sub_fly_dispatch(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void player_shot_charge_2_state_hit_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    shot_spawn_hit_effect(s);
    player_shot_charge_2_state_active(s);
}

void player_shot_charge_2_impact_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        return;
    }
    object_anim_advance(s);
    player_shot_charge_2_advance_trail_idx(s);
}

void player_shot_charge_2_impact_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
    uint16_t py = mmx_dp_r16(s, 0x35u);
    mmx_dp_w16(s, OBJ_Y_POS, py);
    s->a = py;
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    dp_inc8(s, 0x30u);
    set_a8(s, 0x08u);
    object_anim_start(s);
    player_shot_charge_2_impact_anim(s);
}

void player_shot_charge_2_state_impact(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_charge_2_impact_init(s); break;
        case 2u: player_shot_charge_2_impact_anim(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void player_shot_charge_2_end_hit_effect(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    shot_spawn_hit_effect(s);
}

void player_shot_charge_2_end_mark_trail(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(s, 0x38u, 0x10u);
    uint8_t y = (uint8_t)(mmx_dp_r8(s, 0x3Au) + 1u);
    mmx_wram_w8(s, shot_02_trail_addr(s, y), 0xFFu);
    player_shot_charge_2_advance_trail_idx(s);
}

void player_shot_charge_2_end_fade(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, t);
    if (t != 0u) {
        player_shot_charge_2_advance_trail_idx(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    }
    mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_charge_2_state_end_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_charge_2_end_hit_effect(s); break;
        case 2u: player_shot_charge_2_end_mark_trail(s); break;
        case 4u: player_shot_charge_2_end_fade(s); break;
        default: break;
    }
}

void player_shot_charge_2(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_charge_2_state_init(s); break;
        case 2u: player_shot_charge_2_state_active(s); break;
        case 4u: player_shot_charge_2_state_impact(s); break;
        case 6u: player_shot_charge_2_state_hit_active(s); break;
        case 8u: player_shot_charge_2_state_end_dispatch(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        object_queue_sprite_tiles(s);
    }
}

void player_shot_full_charge_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    wram_inc8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    player_shot_place_at_muzzle_long(s);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAB9Au);
    mmx_dp_w8(s, OBJ_ANIM, 0x9Eu);
}

void player_shot_full_charge_sub_muzzle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_anim_advance(s);
    player_shot_charge_2_load_spiral_offset(s);
}

void player_shot_full_charge_sub_fly(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0800u : 0xF800u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        s->a = (uint16_t)((vx & 0xFF00u) | 0x01u);
        object_anim_start(s);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void player_shot_full_charge_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_full_charge_sub_muzzle(s); break;
        case 2u: player_shot_full_charge_sub_fly(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x30u, 0x04u);
    }
    uint16_t hb = (uint16_t)((((uint16_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu)) << 2) + 0xBE9Cu);
    mmx_dp_w16(s, OBJ_HITBOX, hb);
}

void player_shot_full_charge_state_resume(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_full_charge_state_active(s);
}

void player_shot_full_charge_hit_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
    uint16_t py = mmx_dp_r16(s, 0x35u);
    mmx_dp_w16(s, OBJ_Y_POS, py);
    s->a = py;
    dp_inc8(s, 0x30u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    object_update_visibility(s);
    set_a8(s, 0x02u);
    object_anim_start(s);
    object_queue_sprite_tiles(s);
}

void player_shot_full_charge_hit_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    object_update_visibility(s);
    object_queue_sprite_tiles(s);
    object_anim_advance(s);
}

void player_shot_full_charge_hit_delete(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_full_charge_state_hit_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_full_charge_hit_init(s); break;
        case 2u: player_shot_full_charge_hit_anim(s); break;
        case 4u: player_shot_full_charge_hit_delete(s); break;
        default: break;
    }
}

void player_shot_full_charge_deflect_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
    uint16_t py = mmx_dp_r16(s, 0x35u);
    mmx_dp_w16(s, OBJ_Y_POS, py);
    s->a = py;
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    dp_inc8(s, 0x30u);
    set_a8(s, 0x03u);
    object_anim_start(s);
}

void player_shot_full_charge_deflect_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        return;
    }
    object_anim_advance(s);
}

void player_shot_full_charge_state_deflect(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_full_charge_deflect_init(s); break;
        case 2u: player_shot_full_charge_deflect_anim(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
    object_update_visibility(s);
}

void player_shot_full_charge(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_full_charge_state_init(s); break;
        case 2u: player_shot_full_charge_state_active(s); break;
        case 4u: player_shot_full_charge_state_deflect(s); break;
        case 6u: player_shot_full_charge_state_resume(s); break;
        case 8u: player_shot_full_charge_state_hit_dispatch(s); break;
        default: break;
    }
}

void player_shot_hadouken_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    wram_inc8(s, WRAM_PLAYER_HADOUKEN_COUNT);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    uint16_t dx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0019u : 0xFFE7u;
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(dx + mmx_wram_r16(s, WRAM_PLAYER_X_POS)));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + 0xFFFDu));
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA957u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBEACu);
    s->a = 0xBEACu;
    mmx_dp_w8(s, OBJ_ANIM, 0xABu);
}

void player_shot_hadouken_sub_fly(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0400u : 0xFC00u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        s->a = (uint16_t)(vx & 0xFF00u);
        object_anim_start(s);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void player_shot_hadouken_state_active(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        player_shot_hadouken_sub_fly(s);
    }
    object_queue_sprite_tiles(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x30u, 0x04u);
    }
}

void player_shot_hadouken_state_resume(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_hadouken_state_active(s);
}

void player_shot_hadouken_hit_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
    uint16_t py = mmx_dp_r16(s, 0x35u);
    mmx_dp_w16(s, OBJ_Y_POS, py);
    s->a = py;
    dp_inc8(s, 0x30u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    object_update_visibility(s);
    set_a8(s, 0x01u);
    object_anim_start(s);
    object_queue_sprite_tiles(s);
}

void player_shot_hadouken_hit_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    object_update_visibility(s);
    object_queue_sprite_tiles(s);
    object_anim_advance(s);
}

void player_shot_hadouken_hit_delete(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_HADOUKEN_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HADOUKEN_COUNT) - 1u));
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_hadouken_state_hit_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_hadouken_hit_init(s); break;
        case 2u: player_shot_hadouken_hit_anim(s); break;
        case 4u: player_shot_hadouken_hit_delete(s); break;
        default: break;
    }
}

void player_shot_hadouken(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_hadouken_state_init(s); break;
        case 2u: player_shot_hadouken_state_active(s); break;
        case 4u: player_shot_hadouken_state_hit_dispatch(s); break;
        case 6u: player_shot_hadouken_state_resume(s); break;
        case 8u: player_shot_hadouken_state_hit_dispatch(s); break;
        default: break;
    }
}

void player_shot_charge_2_companion_state_active(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    object_anim_advance(s);
    uint16_t hb = (uint16_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) + 0xC04Eu);
    mmx_dp_w16(s, OBJ_HITBOX, hb);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        object_delete_clear_2c(s);
        return;
    }
    object_queue_sprite_tiles(s);
    object_update_visibility(s);
}

void player_shot_charge_2_companion_state_resume(MmxState *s) {
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_charge_2_companion_state_active(s);
}

void player_shot_charge_2_companion_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, 0x18u, 0x08u);
    mmx_dp_w8(s, 0x30u, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAB50u);
    mmx_dp_w8(s, OBJ_ANIM, 0x54u);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
    player_shot_charge_2_companion_state_resume(s);
}

void player_shot_charge_2_companion(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_charge_2_companion_state_init(s); break;
        case 2u: player_shot_charge_2_companion_state_active(s); break;
        case 4u:
        case 6u:
        case 8u: player_shot_charge_2_companion_state_resume(s); break;
        default: break;
    }
}

void player_shot_homing_torpedo_pick_tile_base(MmxState *s) {
    uint16_t self = s->dp;
    mmx_wram_w16(s, WRAM_SCRATCH, self);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0u);
    for (uint16_t x = 0x1228u; x < 0x1428u; x = (uint16_t)(x + 0x0040u)) {
        if (x == self) {
            continue;
        }
        if (mmx_wram_r8(s, x) == 0u) {
            continue;
        }
        if (mmx_wram_r8(s, WRAM_SCRATCH + 1u) == 0u) {
            continue;
        }
        uint8_t t = mmx_wram_r8(s, (uint16_t)(x + 0x0Au));
        if (t != 0x07u && t != 0x10u) {
            continue;
        }
        uint8_t idx = (uint8_t)(mmx_wram_r8(s, (uint16_t)(x + 0x18u)) >> 1);
        uint8_t bit = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBED4u + idx));
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, (uint8_t)(mmx_wram_r8(s, WRAM_SCRATCH + 2u) | bit));
    }
    uint8_t mask = mmx_wram_r8(s, WRAM_SCRATCH + 2u);
    uint8_t slot = 7u;
    while ((mask & 0x01u) != 0u) {
        mask >>= 1;
        slot--;
    }
    mmx_dp_w8(s, 0x18u, (uint8_t)(slot << 1));
}

void player_shot_homing_torpedo_find_target(MmxState *s) {
    mmx_dp_w16(s, 0x39u, 0xFFFFu);
    for (uint16_t x = 0x0E68u; x < 0x1228u; x = (uint16_t)(x + 0x0040u)) {
        if (mmx_wram_r8(s, x) == 0u) {
            continue;
        }
        if (mmx_wram_r8(s, (uint16_t)(x + OBJ_SCREEN_FLAGS)) == 0u) {
            continue;
        }
        if ((mmx_wram_r8(s, (uint16_t)(x + 0x27u)) & 0x7Fu) == 0u) {
            continue;
        }
        if (mmx_wram_r8(s, (uint16_t)(x + 0x28u)) == 0u) {
            continue;
        }
        if (mmx_wram_r8(s, (uint16_t)(x + 0x30u)) != 0u) {
            continue;
        }
        mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, mmx_wram_r16(s, (uint16_t)(x + OBJ_X_POS)));
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, mmx_wram_r16(s, (uint16_t)(x + OBJ_Y_POS)));
        distance_long(s);
        uint16_t d = mmx_wram_r16(s, WRAM_SCRATCH);
        if (d < mmx_dp_r16(s, 0x39u)) {
            mmx_dp_w16(s, 0x39u, d);
            mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, x);
        }
    }
    if (mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR + 1u) == 0u) {
        mmx_dp_w8(s, 0x3Bu, mmx_dp_r8(s, 0x37u));
    }
}

void player_shot_homing_torpedo_steer(MmxState *s) {
    uint16_t x = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    if (mmx_wram_r8(s, x) == 0u ||
        (mmx_wram_r8(s, (uint16_t)(x + 0x27u)) & 0x7Fu) == 0u ||
        mmx_wram_r8(s, (uint16_t)(x + 0x30u)) != 0u) {
        mmx_dp_w8(s, OBJ_SPAWN_FLAG_ADDR + 1u, 0u);
        return;
    }
    mmx_wram_w16(s, WRAM_SCRATCH, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, mmx_wram_r16(s, (uint16_t)(x + 0x05u)));
    uint16_t ty = mmx_wram_r16(s, (uint16_t)(x + 0x08u));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, ty);
    s->a = ty;
    angle_between_points(s);
    uint8_t ang = get_a8(s);
    mmx_dp_w8(s, 0x3Bu, ang);
    uint8_t diff = (uint8_t)(ang - mmx_dp_r8(s, 0x37u));
    if (diff == 0u) {
        return;
    }
    uint8_t cur = mmx_dp_r8(s, 0x37u);
    if ((diff & 0x1Fu) >= 0x10u) {
        cur = (uint8_t)(cur - 2u);
    }
    cur = (uint8_t)((cur + 1u) & 0x1Fu);
    mmx_dp_w8(s, 0x37u, cur);
    uint8_t anim = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBEB0u + cur));
    if (anim != mmx_dp_r8(s, 0x3Du)) {
        mmx_dp_w8(s, 0x3Du, anim);
        s->a = (uint16_t)((s->a & 0xFF00u) | anim);
        object_anim_start(s);
        object_queue_sprite_tiles(s);
    }
}

void player_shot_homing_torpedo_circle_offset(MmxState *s) {
    uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, 0x37u) << 2);
    uint16_t vx = mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx));
    uint16_t vy = mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx));
    mmx_wram_w16(s, WRAM_SCRATCH, (uint16_t)((vx << 1) + vx));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)((vy << 1) + vy));
}

void player_shot_homing_torpedo_spawn_trail(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x09u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0x05u);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), 0u);
        uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, 0x3Du) << 3);
        uint16_t dx = (uint16_t)((mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)) << 1) & 0xFF00u);
        if ((dx & 0x8000u) != 0u) {
            dx |= 0x00FFu;
        }
        dx = (uint16_t)((dx >> 8) | (dx << 8));
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        uint16_t dy = (uint16_t)((mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx)) << 1) & 0xFF00u);
        if ((dy & 0x8000u) != 0u) {
            dy |= 0x00FFu;
        }
        dy = (uint16_t)((dy >> 8) | (dy << 8));
        uint16_t py = (uint16_t)(dy + mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), py);
        s->a = py;
    }
    s->m8 = true;
    s->x8 = true;
}

void player_shot_homing_torpedo_state_delete(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_homing_torpedo_state_hit(MmxState *s) {
    shot_spawn_hit_effect(s);
    player_shot_homing_torpedo_state_delete(s);
}

void player_shot_homing_torpedo_state_homing(MmxState *s) {
    uint8_t tr = (uint8_t)(mmx_dp_r8(s, 0x3Eu) - 1u);
    mmx_dp_w8(s, 0x3Eu, tr);
    if (tr == 0u) {
        mmx_dp_w8(s, 0x3Eu, 0x03u);
        player_shot_homing_torpedo_spawn_trail(s);
    }
    uint8_t st = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, st);
    if (st == 0u) {
        mmx_dp_w8(s, 0x38u, 0x01u);
        if (mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR + 1u) != 0u) {
            player_shot_homing_torpedo_steer(s);
        } else {
            player_shot_homing_torpedo_find_target(s);
        }
    }
    uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, 0x3Bu) << 2);
    uint16_t ax = (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)) << 4);
    if ((ax & 0x8000u) != 0u) {
        ax = (uint16_t)(0u - ax);
    }
    mmx_dp_w8(s, OBJ_X_ACCEL, (uint8_t)(ax >> 8));
    uint16_t ay = (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx)) << 4);
    if ((ay & 0x8000u) != 0u) {
        ay = (uint16_t)(0u - ay);
    }
    mmx_dp_w8(s, OBJ_GRAVITY, (uint8_t)(ay >> 8));
    uint8_t q = mmx_dp_r8(s, 0x37u);
    if ((q & 0x10u) != 0u) {
        if ((q & 0x08u) != 0u) {
            object_apply_accel_up_left(s);
            player_shot_homing_torpedo_circle_offset(s);
            uint16_t cx = mmx_wram_r16(s, WRAM_SCRATCH);
            if (((uint16_t)(cx - mmx_dp_r16(s, OBJ_X_SPEED)) & 0x8000u) == 0u) {
                mmx_dp_w16(s, OBJ_X_SPEED, cx);
            }
            uint16_t cy = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
            if (((uint16_t)(cy - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) != 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, cy);
            }
        } else {
            object_apply_accel_down_left(s);
            player_shot_homing_torpedo_circle_offset(s);
            uint16_t cx = mmx_wram_r16(s, WRAM_SCRATCH);
            if (((uint16_t)(cx - mmx_dp_r16(s, OBJ_X_SPEED)) & 0x8000u) == 0u) {
                mmx_dp_w16(s, OBJ_X_SPEED, cx);
            }
            uint16_t cy = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
            if (((uint16_t)(cy - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, cy);
            }
        }
    } else {
        if ((q & 0x08u) != 0u) {
            object_apply_accel_down_right(s);
            player_shot_homing_torpedo_circle_offset(s);
            uint16_t cx = mmx_wram_r16(s, WRAM_SCRATCH);
            if (((uint16_t)(cx - mmx_dp_r16(s, OBJ_X_SPEED)) & 0x8000u) != 0u) {
                mmx_dp_w16(s, OBJ_X_SPEED, cx);
            }
            uint16_t cy = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
            if (((uint16_t)(cy - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, cy);
            }
        } else {
            object_apply_accel_up_right(s);
            player_shot_homing_torpedo_circle_offset(s);
            uint16_t cx = mmx_wram_r16(s, WRAM_SCRATCH);
            if (((uint16_t)(cx - mmx_dp_r16(s, OBJ_X_SPEED)) & 0x8000u) != 0u) {
                mmx_dp_w16(s, OBJ_X_SPEED, cx);
            }
            uint16_t cy = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
            if (((uint16_t)(cy - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) != 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, cy);
            }
        }
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        player_shot_homing_torpedo_state_delete(s);
    }
}

void player_shot_homing_torpedo_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    player_shot_homing_torpedo_pick_tile_base(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    mmx_dp_w8(s, 0x30u, 0u);
    mmx_dp_w8(s, 0x38u, 0x01u);
    mmx_dp_w8(s, 0x3Eu, 0x03u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, OBJ_ANIM, 0x10u);
    player_shot_place_at_muzzle_long(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBED0u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xABE5u);
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, 0u);
    mmx_dp_w16(s, 0x39u, 0xFFFFu);
    mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    s->a = 0xFFFFu;
    uint8_t anim;
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, 0x01u);
        mmx_dp_w8(s, 0x37u, 0x08u);
        mmx_dp_w8(s, 0x3Bu, 0x08u);
        anim = 0x0Cu;
    } else {
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, 0xFFu);
        mmx_dp_w8(s, 0x37u, 0x18u);
        mmx_dp_w8(s, 0x3Bu, 0x18u);
        anim = 0x04u;
    }
    mmx_dp_w8(s, 0x3Du, anim);
    s->a = (uint16_t)(0xFF00u | anim);
    object_anim_start(s);
    object_queue_sprite_tiles(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x40u));
    player_shot_homing_torpedo_find_target(s);
    mmx_dp_w8(s, 0x38u, 0x08u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0u);
    player_shot_homing_torpedo_state_homing(s);
}

void player_shot_homing_torpedo(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_homing_torpedo_state_init(s); break;
        case 2u: player_shot_homing_torpedo_state_homing(s); break;
        case 4u: player_shot_homing_torpedo_state_delete(s); break;
        case 6u:
        case 8u: player_shot_homing_torpedo_state_hit(s); break;
        default: break;
    }
}

void player_shot_chameleon_sting_spawn_spread(MmxState *s) {
    for (int32_t y = 3; y > 0; y--) {
        player_shot_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        wram_inc8(s, x);
        wram_inc8(s, WRAM_PLAYER_SHOT_COUNT);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x08u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), (uint8_t)y);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
        uint16_t off = (uint16_t)((uint16_t)y << 2);
        uint16_t dx = mmx_rom_r16(s, 0x86u, (uint16_t)(0xBEF2u + off));
        if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
            dx = (uint16_t)(0u - dx);
        }
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), (uint16_t)(dx + mmx_dp_r16(s, OBJ_X_POS)));
        uint16_t dy = mmx_rom_r16(s, 0x86u, (uint16_t)(0xBEF4u + off));
        uint16_t py = (uint16_t)(dy + mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), py);
        s->a = py;
    }
    s->x8 = true;
}

void player_shot_chameleon_sting_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
        player_shot_place_at_muzzle_long(s);
    }
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
    mmx_dp_w8(s, OBJ_ANIM, 0x0Fu);
}

void player_shot_chameleon_sting_sub_muzzle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    }
    object_anim_advance(s);
    uint8_t af = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((af & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        return;
    }
    if ((af & 0x20u) != 0u) {
        set_a8(s, 0x67u);
        apu_queue_sound_long(s);
        player_shot_chameleon_sting_spawn_spread(s);
        af = (uint8_t)s->a;
    }
    if ((af & 0x40u) != 0u) {
        mmx_dp_w8(s, 0x30u, af);
    }
    uint16_t hb = (uint16_t)((((uint16_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu)) << 2) + 0xBEDCu);
    mmx_dp_w16(s, OBJ_HITBOX, hb);
    s->a = hb;
}

void player_shot_chameleon_sting_sub_fly(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        uint16_t idx = (uint16_t)((uint16_t)mmx_dp_r8(s, OBJ_PARAM) << 1);
        mmx_dp_w16(s, OBJ_Y_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xBEEEu + idx)));
        uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0600u : 0xFA00u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w16(s, OBJ_HITBOX, 0xBEECu);
        s->a = (uint16_t)(0xBE00u | mmx_dp_r8(s, OBJ_PARAM));
        object_anim_start(s);
        return;
    }
    object_apply_speed(s);
}

void player_shot_chameleon_sting_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_chameleon_sting_sub_muzzle(s); break;
        case 2u: player_shot_chameleon_sting_sub_fly(s); break;
        default: break;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
    }
}

void player_shot_chameleon_sting_state_delete(MmxState *s) {
    dp_inc8(s, 0x30u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_chameleon_sting_state_hit(MmxState *s) {
    shot_spawn_hit_effect(s);
    player_shot_chameleon_sting_state_delete(s);
}

void player_shot_chameleon_sting(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_chameleon_sting_state_init(s); break;
        case 2u: player_shot_chameleon_sting_state_active(s); break;
        case 4u:
        case 10u: player_shot_chameleon_sting_state_delete(s); break;
        case 6u:
        case 8u: player_shot_chameleon_sting_state_hit(s); break;
        default: break;
    }
}

void object_turn_around(MmxState *s) {
    uint16_t vx = (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED));
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    s->a = vx;
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
}

void player_shot_rolling_shield_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, 0x18u, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x3Au, 0u);
    mmx_dp_w8(s, 0x38u, 0u);
    mmx_dp_w8(s, 0x39u, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    player_shot_place_at_muzzle_long(s);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0400u : 0xFC00u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAF87u);
    s->a = 0xAF87u;
    mmx_dp_w8(s, OBJ_ANIM, 0x48u);
    mmx_dp_w8(s, OBJ_FRAME, 0x80u);
}

void player_shot_rolling_shield_sub_muzzle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_anim_advance(s);
}

void player_shot_rolling_shield_roll_init(MmxState *s) {
    mmx_dp_w8(s, 0x03u, 0x02u);
    mmx_dp_w8(s, 0x30u, 0u);
    set_a8(s, 0x01u);
    object_anim_start(s);
}

void player_shot_rolling_shield_roll_fall(MmxState *s) {
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) != 0u) {
        mmx_dp_w8(s, 0x03u, 0x04u);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x3Au) + 1u);
        mmx_dp_w8(s, 0x3Au, c);
        if (c >= 0x02u) {
            mmx_dp_w8(s, OBJ_STATE, 0x08u);
            return;
        }
        object_turn_around(s);
    }
    object_apply_accel_down_left(s);
    if (((uint16_t)(0xFC00u - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFC00u);
    }
    object_anim_advance(s);
}

void player_shot_rolling_shield_roll_floor(MmxState *s) {
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x02u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        return;
    }
    if ((tf & 0x03u) != 0u) {
        uint8_t c = (uint8_t)(mmx_dp_r8(s, 0x3Au) + 1u);
        mmx_dp_w8(s, 0x3Au, c);
        if (c >= 0x02u) {
            mmx_dp_w8(s, OBJ_STATE, 0x08u);
            return;
        }
        object_turn_around(s);
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void player_shot_rolling_shield_sub_roll_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, 0x03u)) {
        case 0u: player_shot_rolling_shield_roll_init(s); break;
        case 2u: player_shot_rolling_shield_roll_fall(s); break;
        case 4u: player_shot_rolling_shield_roll_floor(s); break;
        default: break;
    }
}

void player_shot_rolling_shield_state_delete(MmxState *s) {
    dp_inc8(s, 0x30u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_rolling_shield_state_hit(MmxState *s) {
    object_spawn_effect_here(s);
    player_shot_rolling_shield_state_delete(s);
}

void player_shot_rolling_shield_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_rolling_shield_sub_muzzle(s); break;
        case 2u: player_shot_rolling_shield_sub_roll_dispatch(s); break;
        case 4u: player_shot_rolling_shield_state_delete(s); break;
        default: break;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xBF0Cu);
    object_test_enemy_shots(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBF02u);
    object_collide_terrain(s);
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0x04u);
        mmx_dp_w8(s, 0x30u, 0x04u);
    }
    mmx_dp_w8(s, 0x38u, mmx_dp_r8(s, OBJ_SUB_STATE));
    mmx_dp_w8(s, 0x39u, mmx_dp_r8(s, 0x03u));
}

void player_shot_rolling_shield(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_rolling_shield_state_init(s); break;
        case 2u: player_shot_rolling_shield_state_active(s); break;
        case 4u:
        case 6u:
        case 8u: player_shot_rolling_shield_state_hit(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
}

void player_shot_fire_wave_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, 0x18u, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x0Eu) == 0u) {
        set_a8(s, 0x61u);
        apu_queue_sound_long(s);
    }
    mmx_dp_w8(s, 0x38u, 0u);
    mmx_dp_w8(s, 0x39u, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    player_shot_place_at_muzzle_long(s);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0700u : 0xF900u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBF10u);
    s->a = 0xBF10u;
    mmx_dp_w16(s, 0x28u, 0u);
    if (mmx_wram_r8(s, WRAM_PLAYER_UNDERWATER) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
    mmx_dp_w8(s, OBJ_ANIM, 0x46u);
    mmx_dp_w8(s, OBJ_FRAME, 0x80u);
}

void player_shot_fire_wave_sub_start(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        mmx_dp_w8(s, 0x37u, 0x05u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void player_shot_fire_wave_sub_burn(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        set_a8(s, 0x01u);
        object_anim_start(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        dp_inc8(s, 0x30u);
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
        object_delete_clear_2c(s);
        return;
    }
    object_anim_advance(s);
}

void player_shot_fire_wave_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_fire_wave_sub_start(s); break;
        case 2u: player_shot_fire_wave_sub_burn(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    object_update_visibility(s);
    mmx_dp_w8(s, 0x38u, mmx_dp_r8(s, OBJ_SUB_STATE));
    mmx_dp_w8(s, 0x39u, mmx_dp_r8(s, 0x03u));
    mmx_dp_w8(s, 0x30u, (uint8_t)(mmx_dp_r8(s, 0x30u) ^ 0x01u));
}

void player_shot_fire_wave_state_resume(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, 0x38u));
    mmx_dp_w8(s, 0x03u, mmx_dp_r8(s, 0x39u));
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_fire_wave_state_active(s);
}

void player_shot_fire_wave(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_fire_wave_state_init(s); break;
        case 2u: player_shot_fire_wave_state_active(s); break;
        case 4u:
        case 6u:
        case 8u: player_shot_fire_wave_state_resume(s); break;
        default: break;
    }
}

void player_shot_storm_tornado_test_out_of_range(MmxState *s) {
    uint16_t dx = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X)) + 0x0020u);
    s->a = dx;
    if (dx >= 0x0140u) {
        s->c = true;
        return;
    }
    uint16_t dy = (uint16_t)((uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y)) + 0x0080u);
    s->a = dy;
    s->c = (dy >= 0x01E0u);
}

void player_shot_storm_tornado_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, 0x18u, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x38u, 0u);
    mmx_dp_w8(s, 0x39u, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    uint8_t right = (mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u;
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)((right ? 0x0010u : 0xFFF0u) + mmx_wram_r16(s, WRAM_PLAYER_X_POS)));
    mmx_dp_w16(s, OBJ_X_SPEED, right ? 0x0800u : 0xF800u);
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAE67u);
    s->a = 0xAE67u;
    mmx_dp_w8(s, OBJ_ANIM, 0x87u);
    mmx_dp_w8(s, OBJ_FRAME, 0x80u);
}

void player_shot_storm_tornado_sub_muzzle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_anim_advance(s);
}

void player_shot_storm_tornado_sub_fly(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        set_a8(s, 0x01u);
        object_anim_start(s);
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void player_shot_storm_tornado_sub_delete(MmxState *s) {
    dp_inc8(s, 0x30u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_storm_tornado_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_storm_tornado_sub_muzzle(s); break;
        case 2u: player_shot_storm_tornado_sub_fly(s); break;
        case 4u: player_shot_storm_tornado_sub_delete(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        object_update_visibility_wide(s);
    }
    player_shot_storm_tornado_test_out_of_range(s);
    if (s->c) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    mmx_dp_w8(s, 0x38u, mmx_dp_r8(s, OBJ_SUB_STATE));
    mmx_dp_w8(s, 0x39u, mmx_dp_r8(s, 0x03u));
    uint16_t hb = (uint16_t)((((uint16_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu)) << 2) + 0xBF14u);
    mmx_dp_w16(s, OBJ_HITBOX, hb);
}

void player_shot_storm_tornado_state_resume(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, 0x38u));
    mmx_dp_w8(s, 0x03u, mmx_dp_r8(s, 0x39u));
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_storm_tornado_state_active(s);
}

void player_shot_storm_tornado(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_storm_tornado_state_init(s); break;
        case 2u: player_shot_storm_tornado_state_active(s); break;
        case 4u:
        case 6u:
        case 8u: player_shot_storm_tornado_state_resume(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
}

void player_shot_electric_spark_set_split_speed(MmxState *s) {
    uint16_t x = s->x;
    uint16_t y = s->y;
    uint8_t tile = mmx_dp_r8(s, OBJ_WALL_TILE);
    if (tile >= 0x34u) {
        if (tile != 0x39u && tile != 0x3Au) {
            mmx_wram_w16(s, (uint16_t)(x + 0x1Au), 0u);
            uint16_t vy = (y == 0u) ? 0x0600u : 0xFA00u;
            mmx_wram_w16(s, (uint16_t)(x + 0x1Cu), vy);
            s->a = vy;
            return;
        }
        mmx_dp_w8(s, OBJ_PROBE_Y, 0xF0u);
        object_probe_tile_long(s);
        tile = get_a8(s);
    }
    uint16_t off = (uint16_t)((uint16_t)tile << 2);
    uint16_t vx = mmx_rom_r16(s, 0x86u, (uint16_t)(0xBF34u + off));
    uint16_t vy = mmx_rom_r16(s, 0x86u, (uint16_t)(0xBF36u + off));
    if (y != 0u) {
        vx = (uint16_t)(0u - vx);
        vy = (uint16_t)(0u - vy);
    }
    mmx_wram_w16(s, (uint16_t)(x + 0x1Au), vx);
    mmx_wram_w16(s, (uint16_t)(x + 0x1Cu), vy);
    s->a = vy;
}

static void player_shot_electric_spark_spawn_split(MmxState *s) {
    for (int32_t y = 1; y >= 0; y--) {
        player_shot_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        wram_inc8(s, x);
        wram_inc8(s, WRAM_PLAYER_SHOT_COUNT);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x0Cu);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0x01u);
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_dp_r16(s, OBJ_Y_POS));
        s->x = x;
        s->y = (uint16_t)y;
        player_shot_electric_spark_set_split_speed(s);
    }
    s->x8 = true;
}

void player_shot_electric_spark_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
        player_shot_place_at_muzzle_long(s);
    }
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xBF34u);
    mmx_dp_w16(s, OBJ_PROBE_X, 0u);
    s->a = 0xBF34u;
    mmx_dp_w8(s, OBJ_ANIM, 0x47u);
}

void player_shot_electric_spark_sub_fly(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0300u : 0xFD00u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        s->a = (uint16_t)(vx & 0xFF00u);
        object_anim_start(s);
        return;
    }
    object_probe_tile_long(s);
    uint8_t tile = get_a8(s);
    if (tile >= 0x34u || (tile >= 0x01u && tile < 0x0Du)) {
        mmx_dp_w8(s, OBJ_WALL_TILE, tile);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void player_shot_electric_spark_sub_split_anim(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 0x02u);
        set_a8(s, 0x01u);
        object_anim_start(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
        player_shot_electric_spark_spawn_split(s);
        return;
    }
    object_anim_advance(s);
}

void player_shot_electric_spark_sub_child_fly(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        return;
    }
    object_apply_speed(s);
    object_anim_advance(s);
}

void player_shot_electric_spark_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_electric_spark_sub_fly(s); break;
        case 2u: player_shot_electric_spark_sub_split_anim(s); break;
        case 4u: player_shot_electric_spark_sub_child_fly(s); break;
        default: break;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
    }
}

void player_shot_electric_spark_state_hit_split(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
        mmx_dp_w8(s, OBJ_WALL_TILE, 0u);
        player_shot_electric_spark_state_active(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    player_shot_electric_spark_state_active(s);
}

void player_shot_electric_spark_state_fade(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 1u);
        mmx_dp_w8(s, 0x30u, 0x01u);
        set_a8(s, 0x01u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
    }
    object_anim_advance(s);
    object_update_visibility(s);
}

void player_shot_electric_spark_state_delete(MmxState *s) {
    dp_inc8(s, 0x30u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_electric_spark(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_electric_spark_state_init(s); break;
        case 2u: player_shot_electric_spark_state_active(s); break;
        case 4u: player_shot_electric_spark_state_hit_split(s); break;
        case 6u:
        case 8u: player_shot_electric_spark_state_fade(s); break;
        case 10u: player_shot_electric_spark_state_delete(s); break;
        default: break;
    }
}

void player_shot_shotgun_ice_spawn_trail(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x37u, 0x04u);
    obj_list_0c98_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x02u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0u);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        uint16_t py = mmx_dp_r16(s, OBJ_Y_POS);
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), py);
        s->a = py;
    }
    s->m8 = true;
    s->x8 = true;
}

void player_shot_shotgun_ice_spawn_burst(MmxState *s) {
    mmx_dp_w8(s, 0x38u, 0x05u);
    uint16_t y = ((mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) != 0u) ? 0x09u : 0x04u;
    for (;;) {
        player_shot_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x0Eu);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), mmx_rom_r8(s, 0x86u, (uint16_t)(0xBF7Au + y)));
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        uint16_t py = mmx_dp_r16(s, OBJ_Y_POS);
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), py);
        s->a = py;
        wram_inc8(s, WRAM_PLAYER_SHOT_COUNT);
        y--;
        uint8_t rem = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
        mmx_dp_w8(s, 0x38u, rem);
        if (rem == 0u) {
            break;
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void player_shot_shotgun_ice_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, 0x02u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    mmx_dp_w8(s, 0x30u, 0u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, OBJ_ANIM, 0x44u);
    mmx_dp_w8(s, 0x37u, 0x01u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        player_shot_place_at_muzzle_long(s);
        uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0800u : 0xF800u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xBF6Cu);
        s->a = 0xBF00u;
        object_anim_start(s);
        object_update_visibility(s);
        return;
    }
    uint16_t idx = (uint16_t)((uint8_t)(mmx_dp_r8(s, OBJ_PARAM) << 2));
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)) << 2));
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx)) << 2));
    mmx_dp_w16(s, OBJ_HITBOX, 0xBF76u);
    s->a = 0xBF03u;
    object_anim_start(s);
    dp_inc8(s, OBJ_SUB_STATE);
    object_update_visibility(s);
}

void player_shot_shotgun_ice_state_fly(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        object_apply_speed_x(s);
        player_shot_shotgun_ice_spawn_trail(s);
        object_collide_terrain(s);
        if (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) != 0u) {
            player_shot_shotgun_ice_spawn_burst(s);
            mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
            object_delete_clear_2c(s);
            return;
        }
    } else {
        object_apply_speed(s);
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
        object_delete_clear_2c(s);
    }
}

void player_shot_shotgun_ice_state_burst_delete(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        player_shot_shotgun_ice_spawn_burst(s);
        set_a8(s, 0x78u);
        apu_queue_sound_at_object_long(s);
    }
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_shotgun_ice_state_hit(MmxState *s) {
    shot_spawn_hit_effect(s);
    player_shot_shotgun_ice_state_burst_delete(s);
}

void player_shot_shotgun_ice(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_shotgun_ice_state_init(s); break;
        case 2u: player_shot_shotgun_ice_state_fly(s); break;
        case 4u: player_shot_shotgun_ice_state_burst_delete(s); break;
        case 6u:
        case 8u: player_shot_shotgun_ice_state_hit(s); break;
        default: break;
    }
}

void player_shot_homing_torpedo_charged_spawn_salvo(MmxState *s) {
    for (uint8_t y = 4u; y > 0u; y--) {
        player_shot_table_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x10u);
        uint8_t p = (uint8_t)(y >> 1);
        if ((y & 0x01u) != 0u) {
            p ^= 0xFFu;
        }
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), p);
        wram_inc8(s, WRAM_PLAYER_SHOT_COUNT);
        mmx_wram_w8(s, (uint16_t)(x + 0x3Cu), mmx_dp_r8(s, 0x3Cu));
    }
    s->m8 = true;
    s->x8 = true;
}

void player_shot_homing_torpedo_charged_state_delete(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_homing_torpedo_charged_state_hit(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_dp_r16(s, 0x35u));
    object_spawn_effect_here(s);
    player_shot_homing_torpedo_charged_state_delete(s);
}

void player_shot_homing_torpedo_charged_state_homing(MmxState *s) {
    uint8_t tr = (uint8_t)(mmx_dp_r8(s, 0x3Eu) - 1u);
    mmx_dp_w8(s, 0x3Eu, tr);
    if (tr == 0u) {
        mmx_dp_w8(s, 0x3Eu, 0x03u);
        player_shot_homing_torpedo_spawn_trail(s);
    }
    uint8_t st = (uint8_t)(mmx_dp_r8(s, 0x38u) - 1u);
    mmx_dp_w8(s, 0x38u, st);
    if (st == 0u) {
        mmx_dp_w8(s, 0x38u, 0x01u);
        if (mmx_dp_r8(s, OBJ_SPAWN_FLAG_ADDR + 1u) != 0u) {
            player_shot_homing_torpedo_steer(s);
            mmx_dp_w8(s, 0x3Bu, mmx_dp_r8(s, 0x37u));
        } else {
            player_shot_homing_torpedo_find_target(s);
        }
    }
    uint16_t idx = (uint16_t)((uint8_t)(mmx_dp_r8(s, 0x3Bu) << 2));
    uint16_t ax = (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)) << 5);
    if ((ax & 0x8000u) != 0u) {
        ax = (uint16_t)(0u - ax);
    }
    mmx_dp_w8(s, OBJ_X_ACCEL, (uint8_t)(ax >> 8));
    uint16_t ay = (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx)) << 5);
    if ((ay & 0x8000u) != 0u) {
        ay = (uint16_t)(0u - ay);
    }
    mmx_dp_w8(s, OBJ_GRAVITY, (uint8_t)(ay >> 8));
    uint8_t q = mmx_dp_r8(s, 0x37u);
    if ((q & 0x10u) != 0u) {
        if ((q & 0x08u) != 0u) {
            object_apply_accel_up_left(s);
            player_shot_homing_torpedo_circle_offset(s);
            uint16_t cx = mmx_wram_r16(s, WRAM_SCRATCH);
            if (((uint16_t)(cx - mmx_dp_r16(s, OBJ_X_SPEED)) & 0x8000u) == 0u) {
                mmx_dp_w16(s, OBJ_X_SPEED, cx);
            }
            uint16_t cy = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
            if (((uint16_t)(cy - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) != 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, cy);
            }
        } else {
            object_apply_accel_down_left(s);
            player_shot_homing_torpedo_circle_offset(s);
            uint16_t cx = mmx_wram_r16(s, WRAM_SCRATCH);
            if (((uint16_t)(cx - mmx_dp_r16(s, OBJ_X_SPEED)) & 0x8000u) == 0u) {
                mmx_dp_w16(s, OBJ_X_SPEED, cx);
            }
            uint16_t cy = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
            if (((uint16_t)(cy - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, cy);
            }
        }
    } else {
        if ((q & 0x08u) != 0u) {
            object_apply_accel_down_right(s);
            player_shot_homing_torpedo_circle_offset(s);
            uint16_t cx = mmx_wram_r16(s, WRAM_SCRATCH);
            if (((uint16_t)(cx - mmx_dp_r16(s, OBJ_X_SPEED)) & 0x8000u) != 0u) {
                mmx_dp_w16(s, OBJ_X_SPEED, cx);
            }
            uint16_t cy = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
            if (((uint16_t)(cy - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, cy);
            }
        } else {
            object_apply_accel_up_right(s);
            player_shot_homing_torpedo_circle_offset(s);
            uint16_t cx = mmx_wram_r16(s, WRAM_SCRATCH);
            if (((uint16_t)(cx - mmx_dp_r16(s, OBJ_X_SPEED)) & 0x8000u) != 0u) {
                mmx_dp_w16(s, OBJ_X_SPEED, cx);
            }
            uint16_t cy = mmx_wram_r16(s, WRAM_SCRATCH + 2u);
            if (((uint16_t)(cy - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) != 0u) {
                mmx_dp_w16(s, OBJ_Y_SPEED, cy);
            }
        }
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        player_shot_homing_torpedo_charged_state_delete(s);
    }
}

void player_shot_homing_torpedo_charged_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    player_shot_homing_torpedo_pick_tile_base(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    mmx_dp_w8(s, 0x30u, 0u);
    mmx_dp_w8(s, 0x38u, 0x01u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, OBJ_ANIM, 0x93u);
    player_shot_place_at_muzzle_long(s);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBFA4u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xACA5u);
    mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, 0u);
    mmx_dp_w16(s, 0x39u, 0xFFFFu);
    mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    s->a = 0xFFFFu;
    uint8_t anim;
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, 0x01u);
        mmx_dp_w8(s, 0x37u, 0x08u);
        mmx_dp_w8(s, 0x3Bu, 0x08u);
        anim = 0x0Cu;
    } else {
        mmx_dp_w8(s, OBJ_X_SPEED + 1u, 0xFFu);
        mmx_dp_w8(s, 0x37u, 0x18u);
        mmx_dp_w8(s, 0x3Bu, 0x18u);
        anim = 0x04u;
    }
    mmx_dp_w8(s, 0x3Du, anim);
    s->a = (uint16_t)(0xFF00u | anim);
    object_anim_start(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & ~0x40u));
    player_shot_homing_torpedo_find_target(s);
    mmx_dp_w8(s, 0x38u, 0x10u);
    mmx_dp_w8(s, 0x3Eu, 0x05u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0u);
    uint8_t param = mmx_dp_r8(s, OBJ_PARAM);
    if (param != 0u) {
        uint8_t b = (uint8_t)((uint8_t)(param << 2) + mmx_dp_r8(s, 0x3Bu));
        mmx_dp_w8(s, 0x3Bu, b);
        uint16_t idx = (uint16_t)((uint8_t)(b << 2));
        mmx_dp_w16(s, OBJ_X_SPEED, mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)));
        uint16_t vy = mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx));
        mmx_dp_w16(s, OBJ_Y_SPEED, vy);
        mmx_dp_w8(s, 0x3Eu, (uint8_t)(param + mmx_dp_r8(s, 0x3Eu)));
        uint8_t a37 = (uint8_t)(param + mmx_dp_r8(s, 0x37u));
        mmx_dp_w8(s, 0x37u, a37);
        uint8_t a3d = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBF84u + a37));
        mmx_dp_w8(s, 0x3Du, a3d);
        s->a = (uint16_t)((vy & 0xFF00u) | a3d);
        object_anim_start(s);
        object_queue_sprite_tiles(s);
    } else {
        object_queue_sprite_tiles(s);
        player_shot_homing_torpedo_charged_spawn_salvo(s);
    }
    player_shot_homing_torpedo_charged_state_homing(s);
}

void player_shot_homing_torpedo_charged(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_homing_torpedo_charged_state_init(s); break;
        case 2u: player_shot_homing_torpedo_charged_state_homing(s); break;
        case 4u: player_shot_homing_torpedo_charged_state_delete(s); break;
        case 6u:
        case 8u: player_shot_homing_torpedo_charged_state_hit(s); break;
        default: break;
    }
}

void player_shot_chameleon_sting_charged_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_INVULNERABLE, 0x02u);
    mmx_wram_w8(s, WRAM_PLAYER_HIT_IMMUNE, 0x02u);
    wram_inc8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT);
    wram_inc8(s, WRAM_PLAYER_SHOT_LIMIT);
    mmx_dp_w8(s, 0x37u, 0xE0u);
    mmx_dp_w8(s, 0x38u, 0x01u);
    mmx_dp_w8(s, 0x39u, 0u);
    mmx_dp_w8(s, 0x3Au, 0x06u);
    mmx_dp_w8(s, 0x3Bu, 0u);
    mmx_dp_w8(s, 0x3Cu, 0x02u);
}

void player_shot_chameleon_sting_charged_tick_duration(MmxState *s) {
    uint16_t t = (uint16_t)(mmx_dp_r16(s, 0x37u) - 1u);
    mmx_dp_w16(s, 0x37u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    if (t == 0x0168u) {
        mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, 0x3Bu) + 2u));
    }
    if (t == 0x0078u) {
        mmx_dp_w8(s, 0x3Bu, (uint8_t)(mmx_dp_r8(s, 0x3Bu) + 2u));
    }
}

void player_shot_chameleon_sting_charged_flash_player(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        return;
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Cu) - 1u);
    mmx_dp_w8(s, 0x3Cu, t);
    if (t != 0u) {
        return;
    }
    uint8_t idx = (uint8_t)(mmx_dp_r8(s, 0x3Bu) ^ 0x01u);
    mmx_dp_w8(s, 0x3Bu, idx);
    mmx_dp_w8(s, 0x3Cu, mmx_rom_r8(s, 0x86u, (uint16_t)(0xBFA8u + idx)));
    mmx_wram_w8(s, 0x0BB6u, (uint8_t)(mmx_wram_r8(s, 0x0BB6u) ^ 0x01u));
}

void player_shot_chameleon_sting_charged_cycle_palette(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Au) - 1u);
    mmx_dp_w8(s, 0x3Au, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x3Au, 0x06u);
    if (mmx_wram_r8(s, WRAM_PALETTE_CYCLE_HOLD) != 0u) {
        s->x8 = false;
        s->y = 0x0104u;
        palette_load_set(s);
        s->x8 = true;
        return;
    }
    uint8_t c = (uint8_t)((mmx_dp_r8(s, 0x39u) + 2u) & 0x0Eu);
    mmx_dp_w8(s, 0x39u, c);
    s->m8 = false;
    s->x8 = false;
    s->y = (uint16_t)(0x01A0u + c);
    palette_load_set(s);
    s->m8 = true;
    s->x8 = true;
}

void player_shot_chameleon_sting_charged_state_active(MmxState *s) {
    player_shot_chameleon_sting_charged_tick_duration(s);
    player_shot_chameleon_sting_charged_flash_player(s);
    player_shot_chameleon_sting_charged_cycle_palette(s);
}

void player_shot_chameleon_sting_charged_state_end(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_INVULNERABLE, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT) - 1u));
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_LIMIT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_LIMIT) - 1u));
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u) {
        mmx_wram_w8(s, 0x0BB6u, 0x01u);
    }
    s->x8 = false;
    s->y = 0x0104u;
    palette_load_set(s);
    object_delete_clear_2c(s);
}

void player_shot_chameleon_sting_charged(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_chameleon_sting_charged_state_init(s); break;
        case 2u: player_shot_chameleon_sting_charged_state_active(s); break;
        case 4u: player_shot_chameleon_sting_charged_state_end(s); break;
        default: break;
    }
}

static void player_shot_rolling_shield_charged_sync_player(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
}

static void player_shot_rolling_shield_charged_cycle_pal(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x3Cu) - 1u);
    mmx_dp_w8(s, 0x3Cu, t);
    if (t != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x3Cu, 0x02u);
    s->m8 = false;
    s->x8 = false;
    uint16_t pal = mmx_dp_r16(s, 0x3Au);
    s->y = pal;
    palette_load_set(s);
    pal = (uint16_t)(pal + 2u);
    mmx_dp_w16(s, 0x3Au, (pal >= 0x018Eu) ? 0x0184u : pal);
    s->m8 = true;
    s->x8 = true;
}

void player_shot_rolling_shield_charged_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_IMMUNE, 0xFFu);
    mmx_dp_w8(s, 0x18u, 0x08u);
    mmx_dp_w8(s, 0x30u, 0x08u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x38u, 0u);
    mmx_dp_w8(s, 0x39u, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAFB9u);
    mmx_dp_w8(s, OBJ_ANIM, 0x8Eu);
    mmx_dp_w8(s, OBJ_FRAME, 0x80u);
    wram_inc8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT);
}

void player_shot_rolling_shield_charged_sub_open(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x37u, 0u);
        mmx_dp_w8(s, 0x30u, 0u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_anim_advance(s);
}

void player_shot_rolling_shield_charged_sub_shield(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x3Cu, 0x02u);
        dp_inc8(s, 0x37u);
        mmx_dp_w8(s, 0x3Au, 0x86u);
        mmx_dp_w8(s, 0x3Bu, 0x01u);
        set_a8(s, 0x01u);
        object_anim_start(s);
    }
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x0Fu) == 0u) {
        set_a8(s, 0x64u);
        apu_queue_sound_long(s);
    }
    player_shot_rolling_shield_charged_cycle_pal(s);
}

void player_shot_rolling_shield_charged_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_rolling_shield_charged_sub_open(s); break;
        case 2u: player_shot_rolling_shield_charged_sub_shield(s); break;
        default: break;
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xBFB2u);
    bool close = false;
    if (mmx_wram_r8(s, WRAM_PLAYER_SUB_STATE) == 0x2Cu ||
        mmx_wram_r8(s, WRAM_STAGE_EXIT) != 0u ||
        mmx_wram_r8(s, WRAM_SIGMA_PROGRESS) == 0x04u ||
        (mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) == 0u) {
        close = true;
    } else {
        object_test_enemy_shots(s);
        if (s->n) {
            close = true;
        }
    }
    if (close) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0u);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xBFAEu);
    mmx_dp_w8(s, 0x38u, mmx_dp_r8(s, OBJ_SUB_STATE));
    mmx_dp_w8(s, 0x39u, mmx_dp_r8(s, 0x03u));
    if (mmx_dp_r8(s, 0x37u) == 0u || (mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        object_update_visibility(s);
    }
    player_shot_rolling_shield_charged_sync_player(s);
}

void player_shot_rolling_shield_charged_state_resume(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, 0x38u));
    mmx_dp_w8(s, 0x03u, mmx_dp_r8(s, 0x39u));
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_rolling_shield_charged_state_active(s);
}

void player_shot_rolling_shield_charged_close_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    dp_inc8(s, 0x30u);
    mmx_dp_w8(s, 0x37u, 0u);
    s->x = 0x30u;
    s->y = 0x46u;
    palette_load_set_at(s);
    set_a8(s, 0x02u);
    object_anim_start(s);
}

void player_shot_rolling_shield_charged_close_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        dp_inc8(s, 0x30u);
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
        mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT) - 1u));
        mmx_wram_w8(s, WRAM_PLAYER_CONTACT_IMMUNE, 0u);
        object_delete_clear_2c(s);
        return;
    }
    object_anim_advance(s);
}

void player_shot_rolling_shield_charged_state_close(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_rolling_shield_charged_close_init(s); break;
        case 2u: player_shot_rolling_shield_charged_close_anim(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) != 0u) {
        object_update_visibility(s);
    }
    player_shot_rolling_shield_charged_sync_player(s);
}

void player_shot_rolling_shield_charged(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_rolling_shield_charged_state_init(s); break;
        case 2u: player_shot_rolling_shield_charged_state_active(s); break;
        case 4u:
        case 8u: player_shot_rolling_shield_charged_state_close(s); break;
        case 6u: player_shot_rolling_shield_charged_state_resume(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
}

void player_shot_fire_wave_charged_test_tile(MmxState *s) {
    mmx_dp_w8(s, OBJ_PROBE_X, 0u);
    object_probe_tile_long(s);
    uint8_t t = (uint8_t)(s->a & 0x3Fu);
    if (t == 0x0Eu || t == 0x0Du || (t >= 0x34u && mmx_wram_r8(s, WRAM_PLAYER_UNDERWATER) != 0u)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t x = s->x;
            wram_inc8(s, x);
            mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x31u);
            mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0u);
            mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
            mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
            uint16_t py = mmx_dp_r16(s, OBJ_Y_POS);
            mmx_wram_w16(s, (uint16_t)(x + 0x08u), py);
            s->a = py;
        }
        s->m8 = true;
        s->x8 = true;
    }
}

void player_shot_fire_wave_charged_spawn_flame(MmxState *s) {
    player_shot_table_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        wram_inc8(s, x);
        wram_inc8(s, WRAM_PLAYER_SHOT_COUNT);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x13u);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0x80u);
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        uint16_t py = mmx_dp_r16(s, OBJ_Y_POS);
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), py);
        s->a = py;
    }
    s->m8 = true;
    s->x8 = true;
}

void player_shot_fire_wave_charged_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    wram_inc8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT);
    mmx_dp_w8(s, 0x18u, 0x08u);
    mmx_dp_w8(s, 0x30u, 0x08u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x38u, 0u);
    mmx_dp_w8(s, 0x39u, 0u);
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x38u, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
    } else {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
        player_shot_place_at_muzzle_long(s);
        mmx_dp_w16(s, OBJ_HITBOX, 0xBFCAu);
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0xF0u);
    player_shot_fire_wave_charged_test_tile(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x8Cu);
    mmx_dp_w8(s, OBJ_FRAME, 0x80u);
}

void player_shot_fire_wave_charged_sub_arc(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0180u : 0xFE80u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
        mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
        s->a = 0x0001u;
        object_anim_start(s);
        return;
    }
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_apply_accel_down_left(s);
    if (((uint16_t)(0xFE00u - mmx_dp_r16(s, OBJ_Y_SPEED)) & 0x8000u) == 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
    }
    object_anim_advance(s);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0u);
    player_shot_fire_wave_charged_test_tile(s);
}

static void player_shot_fire_wave_charged_update_hitbox(MmxState *s) {
    uint16_t hb = (uint16_t)((((uint16_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu)) << 2) + 0xBFB6u);
    mmx_dp_w16(s, OBJ_HITBOX, hb);
}

void player_shot_fire_wave_charged_sub_burn(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        set_a8(s, 0x61u);
        apu_queue_sound_at_object_long(s);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
        player_shot_fire_wave_charged_update_hitbox(s);
        return;
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    object_anim_advance(s);
    player_shot_fire_wave_charged_update_hitbox(s);
}

void player_shot_fire_wave_charged_sub_delete(MmxState *s) {
    dp_inc8(s, 0x30u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_fire_wave_charged_sub_spread(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        dp_inc8(s, 0x30u);
        mmx_dp_w8(s, 0x2Fu, 0u);
        mmx_dp_w8(s, 0x37u, 0x01u);
    }
    mmx_dp_w8(s, OBJ_PROBE_Y, 0xF0u);
    player_shot_fire_wave_charged_test_tile(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x37u, 0x0Au);
        player_shot_fire_wave_charged_spawn_flame(s);
    }
    object_apply_speed_x(s);
    object_collide_terrain(s);
    object_test_out_of_range(s);
    if (s->c) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        return;
    }
    uint8_t tf = mmx_dp_r8(s, OBJ_TERRAIN_FLAGS);
    if ((tf & 0x04u) == 0u || (tf & 0x03u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
}

void player_shot_fire_wave_charged_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_fire_wave_charged_sub_arc(s); break;
        case 2u: player_shot_fire_wave_charged_sub_burn(s); break;
        case 4u: player_shot_fire_wave_charged_sub_delete(s); break;
        case 6u: player_shot_fire_wave_charged_sub_spread(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    mmx_dp_w8(s, 0x38u, mmx_dp_r8(s, OBJ_SUB_STATE));
    mmx_dp_w8(s, 0x39u, mmx_dp_r8(s, 0x03u));
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0x06u) {
        return;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    mmx_dp_w8(s, 0x30u, (uint8_t)(mmx_dp_r8(s, 0x30u) ^ 0x01u));
}

void player_shot_fire_wave_charged_state_resume(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, 0x38u));
    mmx_dp_w8(s, 0x03u, mmx_dp_r8(s, 0x39u));
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_fire_wave_charged_state_active(s);
}

void player_shot_fire_wave_charged(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_fire_wave_charged_state_init(s); break;
        case 2u: player_shot_fire_wave_charged_state_active(s); break;
        case 4u:
        case 6u:
        case 8u: player_shot_fire_wave_charged_state_resume(s); break;
        default: break;
    }
}

void player_shot_storm_tornado_charged_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, 0x18u, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x38u, 0u);
    mmx_dp_w8(s, 0x39u, 0u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    uint16_t dy = (mmx_dp_r8(s, OBJ_PARAM) == 0u) ? 0xFFA0u : 0x0060u;
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(dy + mmx_wram_r16(s, WRAM_PLAYER_Y_POS)));
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAECFu);
    s->a = 0xAECFu;
    mmx_dp_w8(s, OBJ_ANIM, 0x41u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, OBJ_FRAME, 0x80u);
        wram_inc8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT);
        player_shot_table_find_free(s);
        if (s->z) {
            uint16_t x = s->x;
            wram_inc8(s, x);
            mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x14u);
            mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0x14u);
        }
        s->x8 = true;
    }
}

void player_shot_storm_tornado_charged_sub_open(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        uint8_t anim = (mmx_dp_r8(s, OBJ_PARAM) == 0u) ? 0x01u : 0x04u;
        s->a = (uint16_t)((s->a & 0xFF00u) | anim);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_anim_advance(s);
}

void player_shot_storm_tornado_charged_sub_hold(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x37u, 0x1Eu);
        set_a8(s, 0x02u);
        object_anim_start(s);
    }
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_anim_advance(s);
}

void player_shot_storm_tornado_charged_sub_close(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        uint8_t anim = (mmx_dp_r8(s, OBJ_PARAM) == 0u) ? 0x03u : 0x00u;
        s->a = (uint16_t)((s->a & 0xFF00u) | anim);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
    object_anim_advance(s);
}

void player_shot_storm_tornado_charged_sub_delete(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        dp_inc8(s, 0x30u);
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
        mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT) - 1u));
    }
    object_delete_clear_2c(s);
}

void player_shot_storm_tornado_charged_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_storm_tornado_charged_sub_open(s); break;
        case 2u: player_shot_storm_tornado_charged_sub_hold(s); break;
        case 4u: player_shot_storm_tornado_charged_sub_close(s); break;
        case 6u: player_shot_storm_tornado_charged_sub_delete(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_ACTIVE) == 0u) {
        return;
    }
    mmx_dp_w8(s, 0x38u, mmx_dp_r8(s, OBJ_SUB_STATE));
    mmx_dp_w8(s, 0x39u, mmx_dp_r8(s, 0x03u));
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & 0x01u) == 0u) {
        object_update_visibility_wide(s);
    }
    uint16_t hb = (uint16_t)((((uint16_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu)) << 2) + 0xBFD4u);
    mmx_dp_w16(s, OBJ_HITBOX, hb);
}

void player_shot_storm_tornado_charged_state_resume(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, 0x38u));
    mmx_dp_w8(s, 0x03u, mmx_dp_r8(s, 0x39u));
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_storm_tornado_charged_state_active(s);
}

void player_shot_storm_tornado_charged(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_storm_tornado_charged_state_init(s); break;
        case 2u: player_shot_storm_tornado_charged_state_active(s); break;
        case 4u:
        case 6u:
        case 8u: player_shot_storm_tornado_charged_state_resume(s); break;
        default: break;
    }
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        object_queue_sprite_tiles(s);
    }
}

static void player_shot_electric_spark_charged_spawn_pair(MmxState *s) {
    player_shot_table_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        wram_inc8(s, x);
        wram_inc8(s, WRAM_PLAYER_SHOT_COUNT);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x15u);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) ^ 0x40u));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), 0x01u);
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        uint16_t py = mmx_dp_r16(s, OBJ_Y_POS);
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), py);
        s->a = py;
    }
    s->m8 = true;
    s->x8 = true;
}

void player_shot_electric_spark_charged_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0x02u);
    wram_inc8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT);
    mmx_dp_w8(s, 0x18u, 0u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x38u, 0u);
    mmx_dp_w8(s, 0x39u, 0u);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
        player_shot_place_at_muzzle_long(s);
    }
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    }
    mmx_dp_w8(s, OBJ_ANIM, 0x47u);
}

void player_shot_electric_spark_charged_sub_muzzle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        set_a8(s, 0x02u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
        player_shot_electric_spark_charged_spawn_pair(s);
        return;
    }
    object_anim_advance(s);
}

void player_shot_electric_spark_charged_sub_fly(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w8(s, 0x30u, 0u);
        uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0800u : 0xF800u;
        mmx_dp_w16(s, OBJ_X_SPEED, vx);
        s->a = (uint16_t)((vx & 0xFF00u) | 0x03u);
        object_anim_start(s);
        return;
    }
    object_apply_speed_x(s);
    object_anim_advance(s);
}

void player_shot_electric_spark_charged_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_electric_spark_charged_sub_muzzle(s); break;
        case 2u: player_shot_electric_spark_charged_sub_fly(s); break;
        default: break;
    }
    object_update_visibility(s);
    mmx_dp_w8(s, 0x38u, mmx_dp_r8(s, OBJ_SUB_STATE));
    mmx_dp_w8(s, 0x39u, mmx_dp_r8(s, 0x03u));
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Au);
    }
    uint16_t hb = (uint16_t)((((uint16_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu)) << 2) + 0xC000u);
    mmx_dp_w16(s, OBJ_HITBOX, hb);
}

void player_shot_electric_spark_charged_state_resume(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, 0x38u));
    mmx_dp_w8(s, 0x03u, mmx_dp_r8(s, 0x39u));
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_electric_spark_charged_state_active(s);
}

void player_shot_electric_spark_charged_state_delete(MmxState *s) {
    dp_inc8(s, 0x30u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_electric_spark_charged(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_electric_spark_charged_state_init(s); break;
        case 2u: player_shot_electric_spark_charged_state_active(s); break;
        case 4u:
        case 6u:
        case 8u: player_shot_electric_spark_charged_state_resume(s); break;
        case 10u: player_shot_electric_spark_charged_state_delete(s); break;
        default: break;
    }
}

static void player_shot_boomerang_cutter_charged_queue_both_tiles(MmxState *s) {
    object_queue_sprite_tiles(s);
    mmx_dp_w8(s, 0x18u, 0x0Cu);
    uint8_t saved = mmx_dp_r8(s, OBJ_FRAME);
    mmx_dp_w8(s, OBJ_FRAME, (uint8_t)((uint8_t)(saved + 0x08u) | 0x80u));
    object_queue_sprite_tiles(s);
    mmx_dp_w8(s, 0x18u, 0x08u);
    mmx_dp_w8(s, OBJ_FRAME, saved);
}

void player_shot_boomerang_cutter_charged_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    wram_inc8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT);
    uint8_t attr = (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x30u, 0u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0u);
    mmx_dp_w8(s, 0x18u, 0x08u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, OBJ_ANIM, 0x97u);
    mmx_dp_w8(s, 0x37u, 0x0Au);
    uint8_t base_ang = ((attr & 0x40u) != 0u) ? 0x08u : 0x18u;
    uint8_t ang = (uint8_t)((base_ang + mmx_dp_r8(s, OBJ_PARAM)) & 0x1Fu);
    mmx_dp_w8(s, 0x38u, ang);
    uint16_t idx = (uint16_t)((uint16_t)ang << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)) << 2));
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx)) << 2));
    mmx_dp_w16(s, OBJ_HITBOX, 0xC01Cu);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xADA7u);
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    mmx_dp_w16(s, OBJ_X_POS, px);
    mmx_dp_w16(s, 0x28u, px);
    mmx_dp_w16(s, OBJ_PROBE_Y, px);
    mmx_dp_w16(s, OBJ_WALL_TILE, px);
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    mmx_dp_w16(s, OBJ_Y_POS, py);
    mmx_dp_w16(s, 0x3Au, py);
    mmx_dp_w16(s, 0x3Cu, py);
    mmx_dp_w16(s, 0x3Eu, py);
    s->a = (uint16_t)(py & 0xFF00u);
    object_anim_start(s);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        player_shot_boomerang_cutter_charged_queue_both_tiles(s);
        mmx_dp_w8(s, 0x39u, 0x18u);
        for (;;) {
            player_shot_table_find_free(s);
            if (!s->z) {
                break;
            }
            uint16_t x = s->x;
            wram_inc8(s, WRAM_PLAYER_SHOT_COUNT);
            wram_inc8(s, x);
            mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x16u);
            uint8_t p = mmx_dp_r8(s, 0x39u);
            mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), p);
            p = (uint8_t)(p - 0x08u);
            mmx_dp_w8(s, 0x39u, p);
            if (p == 0u) {
                break;
            }
        }
    }
    obj_list_0c98_find_free(s);
    if (s->z) {
        uint16_t x = s->x;
        wram_inc8(s, x);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x03u);
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w16(s, (uint16_t)(x + 0x0Cu), s->dp);
    }
    s->m8 = true;
    s->x8 = true;
    object_update_visibility(s);
}

void player_shot_boomerang_cutter_charged_sub_straight(MmxState *s) {
    object_apply_speed(s);
}

void player_shot_boomerang_cutter_charged_sub_fly_out(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x37u, 0x1Cu);
    }
    player_shot_boomerang_cutter_charged_sub_straight(s);
}

void player_shot_boomerang_cutter_charged_sub_orbit(MmxState *s) {
    uint8_t ang = (uint8_t)((mmx_dp_r8(s, 0x38u) + 1u) & 0x1Fu);
    mmx_dp_w8(s, 0x38u, ang);
    uint16_t idx = (uint16_t)((uint16_t)ang << 2);
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE37u + idx)) << 2));
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEE39u + idx)) << 2));
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    object_apply_speed(s);
}

void player_shot_boomerang_cutter_charged_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_boomerang_cutter_charged_sub_fly_out(s); break;
        case 2u: player_shot_boomerang_cutter_charged_sub_orbit(s); break;
        case 4u: player_shot_boomerang_cutter_charged_sub_straight(s); break;
        default: break;
    }
    mmx_dp_w16(s, OBJ_WALL_TILE, mmx_dp_r16(s, OBJ_PROBE_Y));
    mmx_dp_w16(s, OBJ_PROBE_Y, mmx_dp_r16(s, 0x28u));
    mmx_dp_w16(s, 0x28u, mmx_dp_r16(s, OBJ_PREV_X));
    mmx_dp_w16(s, 0x3Eu, mmx_dp_r16(s, 0x3Cu));
    mmx_dp_w16(s, 0x3Cu, mmx_dp_r16(s, 0x3Au));
    mmx_dp_w16(s, 0x3Au, mmx_dp_r16(s, OBJ_PREV_Y));
    object_test_out_of_range(s);
    if (s->c) {
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
        mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT) - 1u));
        object_delete_clear_2c(s);
        return;
    }
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_PARAM, 0u);
    }
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
        player_shot_boomerang_cutter_charged_queue_both_tiles(s);
    }
    object_update_visibility(s);
}

void player_shot_boomerang_cutter_charged_state_resume(MmxState *s) {
    mmx_dp_w8(s, 0x30u, 0u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    player_shot_boomerang_cutter_charged_state_active(s);
}

void player_shot_boomerang_cutter_charged_state_delete(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_boomerang_cutter_charged(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_boomerang_cutter_charged_state_init(s); break;
        case 2u: player_shot_boomerang_cutter_charged_state_active(s); break;
        case 4u:
        case 8u: player_shot_boomerang_cutter_charged_state_delete(s); break;
        case 6u: player_shot_boomerang_cutter_charged_state_resume(s); break;
        default: break;
    }
}

void player_shot_shotgun_ice_charged_spawn_shards(MmxState *s) {
    mmx_dp_w8(s, 0x38u, 0x06u);
    for (;;) {
        obj_list_0c98_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t x = s->x;
        wram_inc8(s, x);
        uint8_t c = mmx_dp_r8(s, 0x38u);
        uint8_t flip = ((c & 0x01u) != 0u) ? 0x40u : 0x00u;
        mmx_wram_w8(s, (uint16_t)(x + 0x11u), (uint8_t)(flip ^ mmx_dp_r8(s, OBJ_ATTR)));
        mmx_wram_w8(s, (uint16_t)(x + 0x0Au), 0x02u);
        mmx_wram_w8(s, (uint16_t)(x + 0x0Bu), (c >= 0x03u) ? 0x01u : 0x02u);
        mmx_wram_w16(s, (uint16_t)(x + 0x05u), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint16_t)(x + 0x08u), mmx_dp_r16(s, OBJ_Y_POS));
        c--;
        mmx_dp_w8(s, 0x38u, c);
        if (c == 0u) {
            break;
        }
    }
    s->m8 = true;
    s->x8 = true;
}

void player_shot_shotgun_ice_charged_fall(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        object_apply_accel_down_left(s);
        if (((uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) - 0xFC00u) & 0x8000u) != 0u) {
            mmx_dp_w16(s, OBJ_X_SPEED, 0xFC00u);
            mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
        }
    } else {
        object_apply_accel_down_right(s);
        if (((uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) - 0x0400u) & 0x8000u) == 0u) {
            mmx_dp_w16(s, OBJ_X_SPEED, 0x0400u);
            mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
        }
    }
    if (((uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - 0xFA00u) & 0x8000u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA00u);
    }
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x03u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        dp_inc8(s, 0x30u);
    }
}

void player_shot_shotgun_ice_charged_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, 0x08u);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u));
    mmx_dp_w8(s, 0x30u, 0u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, OBJ_ANIM, 0x95u);
    mmx_dp_w8(s, 0x37u, 0x01u);
    player_shot_place_at_muzzle_long(s);
    mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC020u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xB049u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(s, 0x2Fu, 0xFFu);
    s->a = 0xB000u;
    object_anim_start(s);
    object_queue_sprite_tiles(s);
    object_update_visibility(s);
}

void player_shot_shotgun_ice_charged_sub_form(MmxState *s) {
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        set_a8(s, 0x02u);
        object_anim_start(s);
    }
}

void player_shot_shotgun_ice_charged_sub_drop(MmxState *s) {
    object_apply_accel_down(s);
    if (((uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - 0xFA00u) & 0x8000u) != 0u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFA00u);
    }
    object_collide_terrain(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x37u, 0x1Eu);
        mmx_dp_w8(s, OBJ_GRAVITY, 0u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    }
}

void player_shot_shotgun_ice_charged_sub_wait_slide(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        set_a8(s, 0x01u);
        object_anim_start(s);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x10u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
    object_platform_collide_player(s);
}

void player_shot_shotgun_ice_charged_sub_slide(MmxState *s) {
    player_shot_shotgun_ice_charged_fall(s);
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x08u);
        set_a8(s, 0x02u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    }
    object_platform_collide_player(s);
}

void player_shot_shotgun_ice_charged_sub_air_fall(MmxState *s) {
    player_shot_shotgun_ice_charged_fall(s);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        set_a8(s, 0x01u);
        object_anim_start(s);
        mmx_dp_w8(s, 0x2Fu, 0u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0u);
        mmx_dp_w8(s, OBJ_X_ACCEL, 0x10u);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    }
    object_platform_collide_player(s);
}

void player_shot_shotgun_ice_charged_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_shotgun_ice_charged_sub_form(s); break;
        case 2u: player_shot_shotgun_ice_charged_sub_drop(s); break;
        case 4u: player_shot_shotgun_ice_charged_sub_wait_slide(s); break;
        case 6u: player_shot_shotgun_ice_charged_sub_slide(s); break;
        case 8u: player_shot_shotgun_ice_charged_sub_air_fall(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
    object_test_out_of_range(s);
    if (s->c) {
        mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, 0u);
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
        object_delete_clear_2c(s);
        return;
    }
    object_update_visibility(s);
}

void player_shot_shotgun_ice_charged_state_resume(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_shotgun_ice_charged_state_active(s);
}

void player_shot_shotgun_ice_charged_state_shatter(MmxState *s) {
    set_a8(s, 0x4Cu);
    apu_queue_sound_at_object_long(s);
    player_shot_shotgun_ice_charged_spawn_shards(s);
    mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_shotgun_ice_charged_state_hit(MmxState *s) {
    shot_spawn_hit_effect(s);
    player_shot_shotgun_ice_charged_state_shatter(s);
}

void player_shot_shotgun_ice_charged(MmxState *s) {
    if (mmx_wram_r8(s, 0x1F49u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_shotgun_ice_charged_state_init(s); break;
        case 2u: player_shot_shotgun_ice_charged_state_active(s); break;
        case 4u: player_shot_shotgun_ice_charged_state_shatter(s); break;
        case 6u: player_shot_shotgun_ice_charged_state_resume(s); break;
        case 8u: player_shot_shotgun_ice_charged_state_hit(s); break;
        default: break;
    }
}
