#include "mmx_enemy.h"

#define WRAM_LAST_WEAPON_ENERGY 0x1F96u

static bool enemy_fire_plume_tile_is_open(uint8_t tile) {
    return tile == 0x3Fu || tile == 0x00u || tile == 0x3Eu || tile == 0x33u;
}

static void enemy_fire_plume_break_tiles(MmxState *s) {
    uint8_t patch = mmx_dp_r8(s, OBJ_PARAM);
    enemy_patch_tiles_at(s, patch, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - 0x0020u), (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0025u));
    if (patch == 0u) {
        set_a8(s, 0x20u);
        s->x = 0x06u;
        s->y = 0x01u;
        camera_shake_x_start_at(s);
    }
    dp_inc8(s, OBJ_PARAM);
    enemy_fire_plume_spawn_debris(s);
}

static bool enemy_fire_plume_fully_out(const MmxState *s) {
    return (uint16_t)(mmx_dp_r16(s, 0x34u) - mmx_dp_r16(s, OBJ_Y_POS)) >= 0x0080u;
}

static bool enemy_fire_plume_move_up(MmxState *s) {
    if ((mmx_dp_r16(s, 0x3Bu) & 0x00FFu) != 0u) {
        dp_add16(s, 0x3Bu, 0xFFFFu);
        if (mmx_dp_r16(s, 0x3Bu) != 0u) {
            return false;
        }
        enemy_fire_plume_break_tiles(s);
        return true;
    }
    if (mmx_dp_r16(s, OBJ_Y_SPEED) != 0x0200u) {
        object_apply_accel_up(s);
    } else {
        object_apply_speed(s);
    }
    mmx_dp_w8(s, OBJ_PROBE_X, 0x00u);
    object_probe_tile_long(s);
    if (!enemy_fire_plume_tile_is_open(get_a8(s))) {
        if (mmx_dp_r8(s, OBJ_PARAM) == 0u) {
            mmx_dp_w8(s, 0x3Bu, 0x02u);
            return false;
        }
        enemy_fire_plume_break_tiles(s);
    }
    return true;
}

void enemy_fire_plume(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_fire_plume_state_init(s); break;
    case 0x02u: enemy_fire_plume_state_wait(s); break;
    case 0x04u: enemy_fire_plume_state_fall(s); break;
    case 0x06u: enemy_fire_plume_state_rise(s); break;
    case 0x08u: enemy_fire_plume_state_solid_hold(s); break;
    default: break;
    }
    if ((mmx_wram_r8(s, WRAM_LAST_WEAPON_ENERGY) & 0x40u) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    enemy_contact_damage(s);
    mmx_dp_w16(s, 0x36u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_dp_r16(s, 0x38u));
    object_update_visibility(s);
    if (enemy_left_area(s)) {
        object_delete(s);
        return;
    }
    mmx_dp_w16(s, OBJ_Y_POS, mmx_dp_r16(s, 0x36u));
}

void enemy_fire_plume_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x0Cu);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x30u, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x05u);
    mmx_dp_w16(s, 0x3Bu, 0x0000u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD282u);
    mmx_dp_w16(s, 0x38u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_dp_w16(s, OBJ_Y_POS, 0x0423u);
    mmx_dp_w16(s, 0x34u, 0x0423u);
    mmx_dp_w16(s, 0x3Du, 0x0000u);
    mmx_dp_w8(s, OBJ_PROBE_Y, 0xDBu);
    mmx_dp_w8(s, 0x33u, 0x30u);
}

void enemy_fire_plume_state_wait(MmxState *s) {
    switch (dp_dec8(s, 0x33u)) {
    case 0x00u:
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        enemy_sound(s, 0x3Fu);
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0100u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x80u);
        enemy_anim_start(s, 0x00u);
        break;
    case 0x12u:
    case 0x10u:
    case 0x07u:
        mmx_dp_w8(s, 0x3Au, 0x02u);
        enemy_fire_plume_spawn_effect(s);
        break;
    case 0x13u:
        enemy_fire_plume_spawn_effect_fire_plume_base(s);
        break;
    default:
        break;
    }
}

void enemy_fire_plume_state_fall(MmxState *s) {
    if (enemy_fire_plume_move_up(s) && enemy_fire_plume_fully_out(s)) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xFE00u);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
    }
    object_anim_advance(s);
}

void enemy_fire_plume_state_rise(MmxState *s) {
    object_apply_speed_y(s);
    object_anim_advance(s);
    if (enemy_fire_plume_fully_out(s)) {
        mmx_dp_w16(s, OBJ_Y_POS, mmx_dp_r16(s, 0x34u));
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, 0x33u, 0x5Au);
    }
}

void enemy_fire_plume_state_solid_hold(MmxState *s) {
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x2Cu, 0x80u);
    object_solid_push_player(s);
}

void enemy_fire_plume_spawn_effect(MmxState *s) {
    uint8_t timer = mmx_dp_r8(s, 0x33u);
    do {
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t slot = enemy_spawn(s, 0x35u);
            bool mirrored = mmx_dp_r8(s, 0x3Au) == 0x01u;
            uint16_t dy = mirrored ? 0xFFF4u : 0x0000u;
            uint16_t dx = mirrored ? 0xFFF0u : 0x0000u;
            mmx_wram_w16(s, slot + 0x1Eu, 0x0020u);
            mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
            mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | (mirrored ? 0x40u : 0x00u)));
            mmx_wram_w8(s, slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
            mmx_wram_w16(s, WRAM_SCRATCH + 2u, dx);
            mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - dx));
            mmx_wram_w16(s, slot + 0x08u, (uint16_t)(0x03D9u - dy));
            uint16_t speed = mirrored ? 0xFF00u : 0x0100u;
            mmx_wram_w16(s, slot + 0x1Au, (timer == 0x12u) ? 0x0000u : speed);
            mmx_wram_w16(s, slot + 0x1Cu, 0x0200u);
            mmx_wram_w8(s, slot + 0x0Bu, (timer == 0x12u) ? 0x06u : ((timer == 0x10u) ? 0x04u : 0x07u));
        }
        mmx_wram_w16(s, WRAM_SCRATCH, 0x0005u);
    } while (dp_dec8(s, 0x3Au) != 0u);
}

void enemy_fire_plume_spawn_debris(MmxState *s) {
    for (uint16_t piece = 5u; piece-- > 0u;) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = enemy_spawn(s, 0x2Bu);
        mmx_wram_w8(s, slot + 0x0Bu, enemy_data_r8(s, (uint16_t)(0xD287u + piece)));
        mmx_wram_w16(s, slot + 0x1Eu, 0x0040u);
        mmx_wram_w16(s, slot + 0x0Cu, 0x0C80u);
        enemy_place(s, slot, 0x0000u, 0xFFDBu);
        mmx_wram_w16(s, slot + 0x1Au, enemy_data_r16(s, (uint16_t)(0xD28Cu + enemy_random(s, 0x0006u))));
        mmx_wram_w16(s, slot + 0x1Cu, enemy_data_r16(s, (uint16_t)(0xD294u + enemy_random(s, 0x0006u))));
    }
}

void enemy_fire_plume_spawn_effect_fire_plume_base(MmxState *s) {
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x36u);
    mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
    mmx_wram_w8(s, slot + 0x02u, 0x00u);
    mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | 0x10u));
    mmx_wram_w8(s, slot + 0x03u, 0x8Cu);
    mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, slot + 0x08u, 0x03DEu);
    mmx_dp_w16(s, 0x3Du, slot);
}
