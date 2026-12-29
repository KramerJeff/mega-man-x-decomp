#include "mmx_routines.h"

void player_shot_place_at_muzzle(MmxState *s) {
    uint8_t idx = mmx_dp_r8(s, 0x3Cu);
    uint16_t dx = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBE39u + idx));
    mmx_wram_w16(s, WRAM_SCRATCH, dx);
    int16_t dy = (int8_t)mmx_rom_r8(s, 0x86u, (uint16_t)(0xBE3Au + idx));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, (uint16_t)dy);

    uint16_t off_x = dx;
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        off_x = (uint16_t)(0u - off_x);
    }
    uint16_t px = (uint16_t)(off_x + mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_X_POS, px);
    s->a = px;
    if (mmx_dp_r8(s, OBJ_TYPE) != 0x01u) {
        uint16_t py = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + (uint16_t)dy);
        mmx_dp_w16(s, OBJ_Y_POS, py);
        s->a = py;
    }
}

void player_shot_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, 0u);
    uint8_t pal = (mmx_dp_r8(s, OBJ_TYPE) == 0x01u) ? 0x06u : 0x04u;
    mmx_wram_w8(s, WRAM_SCRATCH, pal);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | pal));
    mmx_dp_w8(s, 0x30u, 0u);
    player_shot_place_at_muzzle(s);
}

void player_shot_buster_state_init(MmxState *s) {
    player_shot_init(s);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0400u : 0xFC00u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBE1Du);
    s->a = 0xBE1Du;
    mmx_dp_w8(s, 0x2Fu, 0u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x40u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0u);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x08u);
    set_a8(s, 0x04u);
    object_anim_start(s);
}

void player_shot_buster_hit_delete(MmxState *s) {
    dp_inc8(s, 0x30u);
    shot_spawn_hit_effect(s);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_buster_move(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        object_apply_accel_down_left(s);
        if (((uint16_t)(0xFA00u - mmx_dp_r16(s, OBJ_X_SPEED)) & 0x8000u) == 0u) {
            mmx_dp_w16(s, OBJ_X_SPEED, 0xFA00u);
        }
    } else {
        object_apply_accel_down_right(s);
        if (((uint16_t)(0x0600u - mmx_dp_r16(s, OBJ_X_SPEED)) & 0x8000u) != 0u) {
            mmx_dp_w16(s, OBJ_X_SPEED, 0x0600u);
        }
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
        object_delete_clear_2c(s);
        return;
    }
    object_anim_advance(s);
}

void player_shot_buster_deflect(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED)));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0u);
    object_update_visibility(s);
    uint8_t cc = mmx_wram_r8(s, WRAM_COPY_CHECK_SPAWN_COUNT);
    if ((cc & 0x80u) != 0u) {
        mmx_wram_w8(s, WRAM_STAGE_EXIT, cc);
    }
    dp_inc8(s, 0x30u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
}

void player_shot_buster(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_buster_state_init(s); break;
        case 2u: player_shot_buster_move(s); break;
        case 4u: player_shot_buster_deflect(s); break;
        case 6u: case 8u: player_shot_buster_hit_delete(s); break;
        default: break;
    }
}

void player_shot_charge_1_init_step(MmxState *s) {
    player_shot_init(s);
    wram_inc8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) + mmx_wram_r16(s, WRAM_SCRATCH + 2u)));
    mmx_dp_w16(s, OBJ_HITBOX, 0xBE21u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAAF3u);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0600u : 0xFA00u;
    s->a = vx;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    if ((mmx_wram_r8(s, WRAM_COPY_CHECK_DAMAGE_COUNT) & 0x80u) != 0u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    }
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x0Eu);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
}

void player_shot_charge_1_sub_muzzle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_anim_advance(s);
    player_shot_place_at_muzzle(s);
    uint16_t hb = (uint16_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) + 0xBE21u);
    mmx_dp_w16(s, OBJ_HITBOX, hb);
    s->a = hb;
}

void player_shot_charge_1_sub_fly(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xBE31u);
        s->a = 0xBE01u;
        object_anim_start(s);
    }
    object_apply_speed(s);
    object_anim_advance(s);
}

void player_shot_charge_1_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_charge_1_sub_muzzle(s); break;
        case 2u: player_shot_charge_1_sub_fly(s); break;
        default: break;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(s, 0x30u, 0x04u);
    }
}

void player_shot_charge_1_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    player_shot_charge_1_state_active(s);
}

void player_shot_charge_1_move_spark_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
    uint16_t py = mmx_dp_r16(s, 0x35u);
    mmx_dp_w16(s, OBJ_Y_POS, py);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    dp_inc8(s, 0x30u);
    s->a = (uint16_t)((py & 0xFF00u) | 0x03u);
    object_anim_start(s);
}

void player_shot_charge_1_move_spark_wait(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        return;
    }
    object_anim_advance(s);
}

void player_shot_charge_1_state_move(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_charge_1_move_spark_init(s); break;
        case 2u: player_shot_charge_1_move_spark_wait(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void player_shot_charge_1_hit_spark_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
    uint16_t py = mmx_dp_r16(s, 0x35u);
    mmx_dp_w16(s, OBJ_Y_POS, py);
    dp_inc8(s, 0x30u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    object_update_visibility(s);
    set_a8(s, 0x02u);
    object_anim_start(s);
}

void player_shot_charge_1_hit_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    object_update_visibility(s);
    object_anim_advance(s);
}

void player_shot_charge_1_hit_delete(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_charge_1_state_hit(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_charge_1_hit_spark_init(s); break;
        case 2u: player_shot_charge_1_hit_anim(s); break;
        case 4u: player_shot_charge_1_hit_delete(s); break;
        default: break;
    }
}

void player_shot_charge_1(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_charge_1_init_step(s); break;
        case 2u: player_shot_charge_1_state_active(s); break;
        case 4u: player_shot_charge_1_state_move(s); break;
        case 6u: player_shot_charge_1_state_init(s); break;
        case 8u: player_shot_charge_1_state_hit(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
}

void player_shot_unused_spiral_state_init(MmxState *s) {
    player_shot_init(s);
    mmx_dp_w8(s, 0x37u, 0u);
    mmx_dp_w16(s, 0x38u, 0x0600u);
    mmx_dp_w16(s, 0x3Au, 0u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBE35u);
    s->a = 0xBE35u;
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x08u);
    set_a8(s, 0x05u);
    object_anim_start(s);
}

void player_shot_unused_spiral_state_delete(MmxState *s) {
    dp_inc8(s, 0x30u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_unused_spiral_state_active(MmxState *s) {
    uint8_t a = mmx_dp_r8(s, 0x37u);
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) {
        a = (uint8_t)(a + 4u);
        if (((uint8_t)(a - 0x1Du) & 0x80u) == 0u) {
            a = 0u;
        }
    } else {
        a = (uint8_t)(a - 4u);
        if ((a & 0x80u) != 0u) {
            a = 0x1Cu;
        }
    }
    mmx_dp_w8(s, 0x37u, a);
    uint16_t idx = (uint16_t)(a << 2);
    uint16_t vx = (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEEB7u + idx)) << 3);
    uint16_t vy = (uint16_t)(mmx_rom_r16(s, 0x86u, (uint16_t)(0xEEB9u + idx)) << 3);
    uint16_t base_x = mmx_dp_r16(s, 0x38u);
    if ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) == 0u) {
        base_x = (uint16_t)(0u - base_x);
    }
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(base_x + vx));
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_dp_r16(s, 0x3Au) + vy));
    object_apply_speed(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        player_shot_unused_spiral_state_delete(s);
        return;
    }
    object_anim_advance(s);
}

void player_shot_unused_spiral_state_init_anim(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    object_anim_advance(s);
}

void player_shot_unused_spiral_state_deflect(MmxState *s) {
    mmx_dp_w16(s, 0x38u, (uint16_t)(0u - mmx_dp_r16(s, 0x38u)));
    mmx_dp_w16(s, 0x3Au, 0x0300u);
    object_update_visibility(s);
    dp_inc8(s, 0x30u);
    player_shot_unused_spiral_state_init_anim(s);
}

void player_shot_unused_spiral(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_unused_spiral_state_init(s); break;
        case 2u: player_shot_unused_spiral_state_active(s); break;
        case 4u: player_shot_unused_spiral_state_deflect(s); break;
        case 6u: player_shot_unused_spiral_state_init_anim(s); break;
        case 8u: player_shot_unused_spiral_state_delete(s); break;
        default: break;
    }
}

void player_shot_dash_state_init(MmxState *s) {
    player_shot_init(s);
    wram_inc8(s, WRAM_PLAYER_DASH_SHOT_COUNT);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0600u : 0xFA00u;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBE1Du);
    s->a = 0xBE1Du;
    if ((mmx_wram_r8(s, WRAM_COPY_CHECK_SPAWN_COUNT) & 0x80u) != 0u) {
        mmx_wram_w8(s, WRAM_INTRO_STAGE_DONE, 0u);
    }
    mmx_dp_w8(s, OBJ_X_ACCEL, 0u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0u);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x08u);
    set_a8(s, 0x04u);
    object_anim_start(s);
}

void player_shot_dash_hit_delete(MmxState *s) {
    dp_inc8(s, 0x30u);
    shot_spawn_hit_effect(s);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    mmx_wram_w8(s, WRAM_PLAYER_DASH_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_DASH_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_dash_state_move(MmxState *s) {
    object_apply_accel_down_left(s);
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
        mmx_wram_w8(s, WRAM_PLAYER_DASH_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_DASH_SHOT_COUNT) - 1u));
        object_delete_clear_2c(s);
        return;
    }
    object_anim_advance(s);
}

void player_shot_dash_state_deflect(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(0u - mmx_dp_r16(s, OBJ_X_SPEED)));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0300u);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    object_update_visibility(s);
    dp_inc8(s, 0x30u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
}

void player_shot_dash(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_dash_state_init(s); break;
        case 2u: player_shot_dash_state_move(s); break;
        case 4u: player_shot_dash_state_deflect(s); break;
        case 6u: case 8u: player_shot_dash_hit_delete(s); break;
        default: break;
    }
}

void player_shot_zero_buster_init_step(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x18u, 0u);
    uint8_t pal = (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0x0Eu) + 2u);
    mmx_wram_w8(s, WRAM_SCRATCH, pal);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_dp_r8(s, OBJ_ATTR) & 0xF1u) | pal));
    mmx_dp_w8(s, 0x30u, 0u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC03Au);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAAF3u);
    uint16_t vx = ((mmx_dp_r8(s, OBJ_ATTR) & 0x40u) != 0u) ? 0x0500u : 0xFB00u;
    s->a = vx;
    mmx_dp_w16(s, OBJ_X_SPEED, vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0u);
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_ANIM, 0x0Eu);
    s->a = (uint16_t)(s->a & 0xFF00u);
    object_anim_start(s);
}

void player_shot_zero_buster_sub_muzzle(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        s->a = (uint16_t)(s->a & 0xFF00u);
        object_anim_start(s);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x03u, 0u);
    }
    object_anim_advance(s);
    mmx_dp_w8(s, OBJ_HITBOX, (uint8_t)((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x7Fu) + 0x3Au));
}

void player_shot_zero_buster_sub_fly(MmxState *s) {
    if (mmx_dp_r8(s, 0x03u) == 0u) {
        mmx_dp_w8(s, 0x03u, 1u);
        mmx_dp_w16(s, OBJ_HITBOX, 0xC046u);
        s->a = 0xC001u;
        object_anim_start(s);
    }
    object_apply_speed(s);
    object_anim_advance(s);
}

void player_shot_zero_buster_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_zero_buster_sub_muzzle(s); break;
        case 2u: player_shot_zero_buster_sub_fly(s); break;
        default: break;
    }
    object_update_visibility(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
}

void player_shot_zero_buster_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    player_shot_zero_buster_state_active(s);
}

void player_shot_zero_buster_move_spark_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
    uint16_t py = mmx_dp_r16(s, 0x35u);
    mmx_dp_w16(s, OBJ_Y_POS, py);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    dp_inc8(s, 0x30u);
    s->a = (uint16_t)((py & 0xFF00u) | 0x03u);
    object_anim_start(s);
}

void player_shot_zero_buster_move_spark_wait(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x08u);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        return;
    }
    object_anim_advance(s);
}

void player_shot_zero_buster_state_move(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_zero_buster_move_spark_init(s); break;
        case 2u: player_shot_zero_buster_move_spark_wait(s); break;
        default: break;
    }
    object_update_visibility(s);
}

void player_shot_zero_buster_hit_spark_init(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_dp_r16(s, 0x33u));
    uint16_t py = mmx_dp_r16(s, 0x35u);
    mmx_dp_w16(s, OBJ_Y_POS, py);
    enemy_shot_table_clear(s);
    dp_inc8(s, 0x30u);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    object_update_visibility(s);
    set_a8(s, 0x02u);
    object_anim_start(s);
}

void player_shot_zero_buster_hit_notify_parent(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_wram_w8(s, parent + 0x3Bu, (uint8_t)(mmx_wram_r8(s, parent + 0x3Bu) | 0x80u));
    object_update_visibility(s);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
}

void player_shot_zero_buster_hit_anim(MmxState *s) {
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
    }
    object_update_visibility(s);
    object_anim_advance(s);
}

void player_shot_zero_buster_hit_delete(MmxState *s) {
    object_delete_clear_2c(s);
}

void player_shot_zero_buster_state_hit(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0u: player_shot_zero_buster_hit_spark_init(s); break;
        case 2u: player_shot_zero_buster_hit_notify_parent(s); break;
        case 4u: player_shot_zero_buster_hit_anim(s); break;
        case 6u: player_shot_zero_buster_hit_delete(s); break;
        default: break;
    }
}

void player_shot_zero_buster(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0u: player_shot_zero_buster_init_step(s); break;
        case 2u: player_shot_zero_buster_state_active(s); break;
        case 4u: player_shot_zero_buster_state_move(s); break;
        case 6u: player_shot_zero_buster_state_init(s); break;
        case 8u: player_shot_zero_buster_state_hit(s); break;
        default: break;
    }
    object_queue_sprite_tiles(s);
}

void player_shot_ride_armor_punch_state_active(MmxState *s) {
    mmx_dp_w8(s, 0x30u, (uint8_t)(s->x & 0xFFu));
    if ((mmx_wram_r8(s, 0x0E3Fu) & 0x7Fu) == 0u) {
        object_delete_clear_2c(s);
        return;
    }
    uint8_t f27 = mmx_wram_r8(s, 0x0E27u);
    if ((f27 & 0x80u) != 0u) {
        object_delete_clear_2c(s);
        return;
    }
    if ((f27 & 0x40u) != 0u) {
        mmx_dp_w8(s, 0x30u, 0u);
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, 0x0E29u));
        mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(((f27 & 0x30u) >> 2) + 0xC02Au));
        mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_RIDE_ARMOR_X_POS));
        mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_RIDE_ARMOR_Y_POS));
    }
}

void player_shot_ride_armor_punch_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x01u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0u);
    player_shot_ride_armor_punch_state_active(s);
}

void player_shot_ride_armor_punch(MmxState *s) {
    uint8_t st = mmx_dp_r8(s, OBJ_STATE);
    s->x = st;
    if (st == 0u) {
        player_shot_ride_armor_punch_state_init(s);
    } else {
        player_shot_ride_armor_punch_state_active(s);
    }
}

void player_shot_block_debris_follow_parent(MmxState *s) {
    uint16_t parent = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, parent + OBJ_X_POS));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, parent + OBJ_Y_POS));
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_wram_r16(s, parent + OBJ_X_SPEED));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, parent + OBJ_ATTR));
    if (mmx_wram_r8(s, parent + OBJ_TYPE) != 0x2Bu || mmx_wram_r8(s, parent + OBJ_ACTIVE) == 0u) {
        object_delete_clear_2c(s);
    }
}

void player_shot_block_debris_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x30u, 0u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xC036u);
    player_shot_block_debris_follow_parent(s);
}

void player_shot_block_debris(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        player_shot_block_debris_state_init(s);
    } else {
        player_shot_block_debris_follow_parent(s);
    }
}

void player_shot_boomerang_cutter_speed_from_angle(MmxState *s) {
    uint8_t x = (uint8_t)((s->a & 0xFFu) << 2);
    uint16_t vx = mmx_rom_r16(s, s->db, (uint16_t)(0xEE37u + x));
    uint16_t vy = mmx_rom_r16(s, s->db, (uint16_t)(0xEE39u + x));
    uint16_t sx = vx & 0x8000u;
    uint16_t sy = vy & 0x8000u;
    uint16_t vx2 = (uint16_t)(vx << 1);
    uint16_t vxq = (uint16_t)((((vx >> 1) | sx) >> 1) | sx);
    uint16_t rx = (uint16_t)(vxq + vx2);
    uint16_t vy2 = (uint16_t)(vy << 1);
    uint16_t vyq = (uint16_t)((((vy >> 1) | sy) >> 1) | sy);
    uint16_t ry = (uint16_t)(vyq + vy2);
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, rx);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, ry);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, vx2);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, vy2);
}

void player_shot_boomerang_cutter_grab_item(MmxState *s) {
    if (mmx_dp_r8(s, 0x3Au) != 0u) {
        uint16_t item = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        mmx_wram_w16(s, (uint32_t)(item + OBJ_X_POS), mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, (uint32_t)(item + OBJ_Y_POS), mmx_dp_r16(s, OBJ_Y_POS));
        if (mmx_wram_r8(s, (uint32_t)(item + OBJ_ACTIVE)) == 0u) {
            mmx_dp_w8(s, 0x3Au, 0x00u);
        }
        return;
    }
    item_table_collect_pickups(s);
    uint8_t cnt = (uint8_t)(s->y & 0xFFu);
    if (cnt == 0u) {
        return;
    }
    for (uint32_t i = 0; i < 32u; i++) {
        mmx_wram_w8(s, 0x1B700u + i, mmx_wram_r8(s, i));
    }
    for (int16_t y = (int16_t)cnt - 2; y >= 0; y -= 2) {
        uint16_t item = mmx_wram_r16(s, 0x1B700u + (uint32_t)y);
        if (mmx_wram_r8(s, (uint32_t)(item + 0x28u)) != 0u) {
            continue;
        }
        s->x = item;
        object_test_hitbox_overlap(s);
        if (s->c) {
            mmx_dp_w16(s, OBJ_SPAWN_FLAG_ADDR, item);
            wram_inc8(s, (uint32_t)(item + 0x28u));
            dp_inc8(s, 0x3Au);
            mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
            return;
        }
    }
}

void player_shot_boomerang_cutter_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    uint8_t attr = (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | 0x06u);
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, 0x39u, 0x00u);
    mmx_dp_w8(s, 0x3Au, 0x00u);
    mmx_dp_w8(s, 0x18u, 0x00u);
    mmx_dp_w8(s, 0x10u, 0xFFu);
    mmx_dp_w8(s, OBJ_ANIM, 0x05u);
    mmx_dp_w8(s, 0x37u, 0x11u);
    mmx_dp_w8(s, 0x38u, (attr & 0x40u) ? 0x08u : 0x18u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xBF68u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xAD8Au);
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    uint16_t xspd = (attr & 0x40u) ? 0x0480u : 0xFB80u;
    mmx_dp_w16(s, OBJ_X_SPEED, xspd);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    s->a = (uint16_t)((xspd & 0xFF00u) | 0x01u);
    object_anim_start(s);
    object_update_visibility(s);
}

void player_shot_boomerang_cutter_sub_fly_out(MmxState *s) {
    object_apply_speed(s);
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        mmx_dp_w8(s, 0x37u, 0x02u);
        uint8_t ang = mmx_dp_r8(s, 0x38u);
        ang = (ang < 0x10u) ? (uint8_t)(ang - 1u) : (uint8_t)(ang + 1u);
        ang &= 0x1Fu;
        mmx_dp_w8(s, 0x38u, ang);
        s->a = (uint16_t)((s->a & 0xFF00u) | ang);
        player_shot_boomerang_cutter_speed_from_angle(s);
    }
}

void player_shot_boomerang_cutter_sub_homing_return(MmxState *s) {
    uint8_t t = (uint8_t)(mmx_dp_r8(s, 0x37u) - 1u);
    mmx_dp_w8(s, 0x37u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x37u, 0x02u);
        object_angle_to_player(s);
        uint8_t ang = mmx_dp_r8(s, 0x38u);
        uint8_t diff = (uint8_t)(((s->a & 0xFFu) - ang) & 0x1Fu);
        ang = (diff >= 0x10u) ? (uint8_t)(ang - 1u) : (uint8_t)(ang + 1u);
        ang &= 0x1Fu;
        mmx_dp_w8(s, 0x38u, ang);
        s->a = (uint16_t)((s->a & 0xFF00u) | ang);
        player_shot_boomerang_cutter_speed_from_angle(s);
        mmx_dp_w16(s, OBJ_X_SPEED, mmx_wram_r16(s, WRAM_SCRATCH + 0u));
        mmx_dp_w16(s, OBJ_Y_SPEED, mmx_wram_r16(s, WRAM_SCRATCH + 2u));
    }
    object_apply_speed(s);
    if ((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) != 0u && mmx_dp_r8(s, 0x3Au) == 0u) {
        s->x = 0x0BA8u;
        object_test_hitbox_overlap(s);
        if (s->c) {
            dp_add16(s, OBJ_Y_POS, 0x2001u);
            if (mmx_dp_r8(s, 0x39u) == 0u) {
                uint8_t e = (uint8_t)((mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 13u) + 1u) | 0x80u);
                mmx_wram_w8(s, WRAM_WEAPON_ENERGY + 13u, e);
            }
        }
    }
}

void player_shot_boomerang_cutter_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: player_shot_boomerang_cutter_sub_fly_out(s); break;
        case 0x02u: player_shot_boomerang_cutter_sub_homing_return(s); break;
        default: break;
    }
    player_shot_boomerang_cutter_grab_item(s);
    object_anim_advance(s);
    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        if (mmx_dp_r8(s, 0x3Au) != 0u) {
            uint16_t item = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
            mmx_wram_w8(s, (uint32_t)(item + 0x28u), 0x00u);
        }
        mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
        object_delete_clear_2c(s);
    }
}

void player_shot_boomerang_cutter_state_return_init(MmxState *s) {
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    dp_inc8(s, 0x39u);
    player_shot_boomerang_cutter_state_active(s);
}

void player_shot_boomerang_cutter_state_delete(MmxState *s) {
    if (mmx_dp_r8(s, 0x3Au) != 0u) {
        uint16_t item = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
        mmx_wram_w8(s, (uint32_t)(item + 0x28u), 0x00u);
    }
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SHOT_COUNT) - 1u));
    object_delete_clear_2c(s);
}

void player_shot_boomerang_cutter(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
        case 0x00u: player_shot_boomerang_cutter_state_init(s); break;
        case 0x02u: player_shot_boomerang_cutter_state_active(s); break;
        case 0x04u: player_shot_boomerang_cutter_state_delete(s); break;
        case 0x06u: player_shot_boomerang_cutter_state_return_init(s); break;
        case 0x08u: player_shot_boomerang_cutter_state_delete(s); break;
        default: break;
    }
}
