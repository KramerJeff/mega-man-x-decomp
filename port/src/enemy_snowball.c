#include "mmx_enemy.h"

#define SNOWBALL_SIZE 0x33u
#define ROLL_FRAMES 0x34u

static void enemy_snowball_grow(MmxState *s, uint8_t size, uint16_t rise, uint16_t hitbox) {
    dp_add16(s, OBJ_Y_POS, (uint16_t)(0u - rise));
    mmx_dp_w16(s, OBJ_HITBOX, hitbox);
    mmx_dp_w8(s, 0x26u, (uint8_t)(size + 1u));
    enemy_anim_start(s, size);
}

static bool enemy_snowball_try_grow(MmxState *s) {
    if (mmx_dp_r8(s, ROLL_FRAMES) != 0x1Cu) {
        return false;
    }
    mmx_dp_w8(s, ROLL_FRAMES, 0x00u);
    switch (dp_inc8(s, SNOWBALL_SIZE)) {
    case 0x01u: enemy_snowball_grow(s, 0x01u, 0x0004u, 0xD443u); return true;
    case 0x02u: enemy_snowball_grow(s, 0x02u, 0x0008u, 0xD44Du); return true;
    default: return false;
    }
}

void enemy_snowball(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x35u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_snowball_state_init(s); break;
    case 0x02u: enemy_snowball_state_active(s); break;
    case 0x04u: enemy_snowball_state_shatter(s); break;
    default: break;
    }
}

void enemy_snowball_state_init(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_X_POS) < mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
        object_delete(s);
        return;
    }
    enemy_init_common(s);
    enemy_remember_palette(s, 0x35u);
    mmx_dp_w8(s, 0x26u, 0x01u);
    mmx_dp_w8(s, OBJ_HP, 0x04u);
    mmx_dp_w8(s, OBJ_X_ACCEL, 0x0Cu);
    mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0xFF80u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD439u);
    enemy_anim_start(s, 0x00u);
    enemy_set_state(s, 0x02u);
    mmx_dp_w8(s, SNOWBALL_SIZE, 0x00u);
    mmx_dp_w8(s, ROLL_FRAMES, 0x00u);
    mmx_dp_w8(s, OBJ_TERRAIN_FLAGS, 0x00u);
    mmx_dp_w8(s, 0x2Fu, 0x00u);
    mmx_dp_w8(s, 0x30u, 0x00u);
}

void enemy_snowball_state_active(MmxState *s) {
    if (!enemy_snowball_try_grow(s)) {
        switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
        case 0x00u: enemy_snowball_sub_fall(s); break;
        case 0x02u: enemy_snowball_sub_roll(s); break;
        default: break;
        }
        object_anim_advance(s);
    }
    object_collide_terrain(s);
    bool broken = (mmx_dp_r8(s, OBJ_TERRAIN_FLAGS) & 0x02u) != 0u;
    if (!broken) {
        enemy_contact_damage(s);
        enemy_test_player_shots(s);
        broken = (get_a8(s) & 0x80u) != 0u;
    }
    if (broken) {
        enemy_set_state(s, 0x04u);
        return;
    }
    if (get_a8(s) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    if (enemy_left_area(s)) {
        object_delete(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_snowball_sub_fall(MmxState *s) {
    if (dp_minus16(s, OBJ_Y_SPEED) && mmx_dp_r16(s, OBJ_Y_SPEED) < 0xF800u) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0xF840u);
    }
    object_apply_accel_down(s);
    if (!dp_minus16(s, OBJ_Y_SPEED) || !enemy_on_floor(s)) {
        return;
    }
    uint16_t speed = mmx_dp_r16(s, OBJ_Y_SPEED);
    mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w16(s, OBJ_Y_SPEED, (speed < 0xFC00u) ? (uint16_t)((uint16_t)(0u - speed) >> 1) : 0x0000u);
    if (speed < 0xFD00u) {
        enemy_sound(s, 0x57u);
    }
}

void enemy_snowball_sub_roll(MmxState *s) {
    if (mmx_dp_r16(s, OBJ_X_SPEED) < 0xFC00u) {
        mmx_dp_w16(s, OBJ_X_SPEED, 0xFC18u);
    }
    object_apply_accel_down_left(s);
    if (!enemy_on_floor(s)) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
        return;
    }
    if (dp_minus16(s, OBJ_Y_SPEED)) {
        mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    }
    if ((mmx_dp_r8(s, ROLL_FRAMES) & 0x03u) == 0u) {
        obj_list_1928_find_free(s);
        if (s->z) {
            uint16_t slot = enemy_spawn(s, 0x10u);
            mmx_wram_w8(s, slot + 0x0Bu, 0x27u);
            mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
            enemy_place(s, slot, 0x0010u, 0x0004u);
        }
    }
    dp_inc8(s, ROLL_FRAMES);
}

void enemy_snowball_state_shatter(MmxState *s) {
    mmx_dp_w8(s, 0x33u, (uint8_t)((mmx_dp_r8(s, SNOWBALL_SIZE) & 0x03u) * 2u + 0x06u));
    do {
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = enemy_spawn(s, 0x2Bu);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w8(s, slot + 0x0Bu, (uint8_t)((enemy_random(s, 0x0300u) >> 8) + 0x48u));
        uint16_t roll = enemy_random(s, 0x07FFu);
        uint16_t speed = (uint16_t)(roll >> 1);
        mmx_wram_w16(s, slot + 0x1Au, ((roll & 0x0001u) != 0u) ? (uint16_t)(0u - speed) : speed);
        mmx_wram_w16(s, slot + 0x1Cu, (uint16_t)(enemy_random(s, 0x03FFu) + 0x0200u));
        enemy_place(s, slot, 0x0000u, 0x0000u);
        mmx_wram_w16(s, slot + 0x0Cu, 0x0000u);
        mmx_wram_w16(s, slot + 0x1Eu, 0x0040u);
    } while (dp_dec8(s, 0x33u) != 0u);
    enemy_sound(s, 0x57u);
    object_delete(s);
}
