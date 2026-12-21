#include "mmx_routines.h"

void armor_face_player(MmxState *s) {
    uint8_t facing = (mmx_wram_r16(s, WRAM_PLAYER_X_POS) >= mmx_dp_r16(s, OBJ_X_POS)) ? 0x40u : 0x00u;
    mmx_dp_w8(s, ARMOR_FACING, facing);
}

void armor_walk_toward_player(MmxState *s) {
    armor_face_player(s);
    uint16_t spd = ((mmx_dp_r8(s, ARMOR_FACING) & 0x40u) != 0u) ? 0x0178u : 0xFE88u;
    mmx_dp_w16(s, OBJ_X_SPEED, spd);
}

void armor_test_player_within_x(MmxState *s) {
    uint16_t limit = s->a;
    mmx_wram_w16(s, WRAM_SCRATCH, limit);
    uint16_t diff = (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_X_POS) - mmx_dp_r16(s, OBJ_X_POS));
    if ((diff & 0x8000u) != 0u) {
        diff = (uint16_t)(0u - diff);
    }
    s->a = diff;
    s->c = (diff >= limit);
}

void armor_test_player_shot_ahead(MmxState *s) {
    uint16_t oy = mmx_dp_r16(s, OBJ_Y_POS);
    uint16_t py = mmx_wram_r16(s, WRAM_PLAYER_Y_POS);
    if (oy >= py) {
        uint16_t diff = (uint16_t)(oy - py);
        if (diff >= 0x0018u) {
            mmx_dp_w8(s, 0x10u, (uint8_t)(mmx_dp_r8(s, 0x10u) | 0x80u));
            s->c = true;
            return;
        }
    }
    if (mmx_wram_r8(s, WRAM_SHOT_FIRED_TYPE) == 0u) {
        s->c = false;
        return;
    }
    if ((mmx_wram_r8(s, 0x0BB9u) & 0x40u) == mmx_dp_r8(s, ARMOR_FACING)) {
        s->c = false;
        return;
    }
    s->c = true;
}

void armor_attack_contact(MmxState *s) {
    uint8_t flags = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((flags & 0x40u) == 0u) {
        return;
    }
    uint16_t hb = (uint16_t)(((uint16_t)(flags & 0x30u) >> 2) + 0xCF45u);
    mmx_dp_w16(s, OBJ_HITBOX, hb);
    uint8_t dmg = (mmx_dp_r8(s, OBJ_TYPE) == 0x67u) ? 0x06u : 0x03u;
    mmx_dp_w8(s, 0x26u, dmg);
    enemy_contact_damage(s);
    if ((s->a & 0xFFu) != 0u) {
        s->a = 0x3Cu;
        apu_queue_sound_at_object_long(s);
    }
    mmx_dp_w16(s, OBJ_HITBOX, 0xCF3Bu);
    mmx_dp_w8(s, 0x26u, 0x01u);
}

void armor_tick_guard_timer(MmxState *s) {
    uint8_t t = mmx_dp_r8(s, 0x35u);
    if (t == 0u) {
        return;
    }
    t = (uint8_t)(t - 1u);
    mmx_dp_w8(s, 0x35u, t);
    if (t == 0u) {
        mmx_dp_w8(s, 0x28u, 0x03u);
    }
}

void armor_knockback_nop(MmxState *s) {
    (void)s;
}

void armor_knockback_init(MmxState *s) {
    mmx_dp_w8(s, 0x32u, 0x04u);
    mmx_dp_w8(s, ARMOR_EFFECT_COUNT, 0x00u);
    uint8_t h = (uint8_t)(mmx_dp_r8(s, ARMOR_HEALTH) & 0x7Fu);
    mmx_wram_w8(s, WRAM_SCRATCH, h);
    uint8_t diff = (uint8_t)(mmx_dp_r8(s, 0x3Bu) - h);
    uint16_t spd = (uint16_t)((uint16_t)diff << 8);
    if (spd >= 0x0800u) {
        spd = 0x0700u;
    }
    if ((mmx_dp_r8(s, 0x3Au) & 0x40u) != 0u) {
        spd = (uint16_t)(0u - spd);
    }
    mmx_dp_w16(s, 0x36u, spd);
}

void armor_knockback_slide(MmxState *s) {
    uint16_t old_vx = mmx_dp_r16(s, OBJ_X_SPEED);
    mmx_dp_w16(s, OBJ_X_SPEED, mmx_dp_r16(s, 0x36u));
    mmx_dp_w16(s, 0x36u, old_vx);
    mmx_dp_w16(s, 0x38u, mmx_dp_r16(s, OBJ_Y_SPEED));
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x4040u);
    if ((mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x04u) != 0u) {
        armor_spawn_effect_trail(s);
    }
    uint8_t f = mmx_dp_r8(s, 0x3Au);
    mmx_dp_w8(s, ARMOR_FACING, f);
    if ((f & 0x40u) != 0u) {
        object_apply_accel_down_right(s);
    } else {
        object_apply_accel_down_left(s);
    }
    uint16_t vx = mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t avx = ((vx & 0x8000u) != 0u) ? (uint16_t)(0u - vx) : vx;
    if (avx < 0x0040u) {
        mmx_dp_w8(s, 0x32u, 0x00u);
    }
    uint16_t saved_vx = mmx_dp_r16(s, 0x36u);
    mmx_dp_w16(s, 0x36u, mmx_dp_r16(s, OBJ_X_SPEED));
    mmx_dp_w16(s, OBJ_X_SPEED, saved_vx);
    mmx_dp_w16(s, OBJ_Y_SPEED, mmx_dp_r16(s, 0x38u));
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0040u);
}

void armor_knockback_step(MmxState *s) {
    switch (mmx_dp_r8(s, 0x32u)) {
        case 0x00u: armor_knockback_nop(s); break;
        case 0x02u: armor_knockback_init(s); break;
        case 0x04u: armor_knockback_slide(s); break;
        default: break;
    }
}
