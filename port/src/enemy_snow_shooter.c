#include "mmx_enemy.h"

static uint16_t enemy_snow_shooter_shot_speed(const MmxState *s, uint16_t addr) {
    uint16_t v = (uint16_t)(enemy_data_r16(s, addr) << 1);
    return ((v & 0x8000u) != 0u) ? (uint16_t)(v | 0xF000u) : v;
}

void enemy_snow_shooter(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_snow_shooter_state_init(s); break;
    case 0x02u: enemy_snow_shooter_state_aim(s); break;
    case 0x04u: enemy_snow_shooter_state_fire(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_HP) != 0u) {
        if (!enemy_shots_hit(s)) {
            dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x34u));
        } else if (enemy_out_of_hp(s)) {
            dp_add16(s, OBJ_Y_POS, 0x0020u);
            object_spawn_effect_here(s);
            enemy_drop(s, 0x01u);
            object_delete(s);
            return;
        } else {
            dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        }
        enemy_contact_damage(s);
    }
    dp_add16(s, OBJ_Y_POS, 0x0020u);
    object_update_visibility(s);
    dp_add16(s, OBJ_Y_POS, 0xFFE0u);
    if (enemy_left_area(s)) {
        object_delete(s);
    }
}

void enemy_snow_shooter_state_init(MmxState *s) {
    enemy_init_common(s);
    enemy_remember_palette(s, 0x34u);
    object_face_player_bank_07(s);
    mmx_dp_w8(s, OBJ_HP, 0x08u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD42Fu);
    mmx_dp_w8(s, 0x33u, 0x14u);
    enemy_anim_start(s, 0x01u);
}

void enemy_snow_shooter_state_aim(MmxState *s) {
    uint8_t timer = mmx_dp_r8(s, 0x33u);
    if (((timer - 0x15u) & 0x80u) == 0u) {
        object_face_player_bank_07(s);
    }
    dp_dec8(s, 0x33u);
    if (timer != 0x14u) {
        if (timer == 0x01u) {
            mmx_dp_w8(s, OBJ_STATE, 0x04u);
            mmx_dp_w8(s, 0x33u, 0x30u);
            enemy_anim_start(s, 0x00u);
        }
        return;
    }
    object_angle_to_player(s);
    uint8_t angle = get_a8(s);
    uint8_t low = enemy_faces_right(s) ? 0x04u : 0x14u;
    uint8_t high = (uint8_t)(low + 0x08u);
    mmx_dp_w8(s, 0x35u, angle);
    mmx_wram_w8(s, WRAM_SCRATCH, low);
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, high);
    if (angle < low || angle >= high) {
        mmx_dp_w8(s, 0x33u, 0x5Au);
        return;
    }
    mmx_dp_w16(s, OBJ_X_SPEED, enemy_snow_shooter_shot_speed(s, (uint16_t)(0xEE37u + angle * 4u)));
    mmx_dp_w16(s, OBJ_Y_SPEED, enemy_snow_shooter_shot_speed(s, (uint16_t)(0xEE39u + angle * 4u)));
}

void enemy_snow_shooter_state_fire(MmxState *s) {
    if (dp_dec8(s, 0x33u) != 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x33u, 0x5Au);
    enemy_snow_shooter_spawn_snow_shooter_shot(s);
    enemy_anim_start(s, 0x01u);
}

void enemy_snow_shooter_spawn_snow_shooter_shot(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x23u);
    enemy_copy_look(s, slot, (uint8_t)(mmx_dp_r8(s, 0x34u) | mmx_dp_r8(s, OBJ_ATTR)));
    mmx_wram_w8(s, slot + 0x0Bu, 0x02u);
    mmx_wram_w16(s, WRAM_SCRATCH, 0xFFF0u);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, 0x0000u);
    enemy_place(s, slot, 0x0000u, 0x0010u);
    mmx_wram_w16(s, slot + 0x1Au, mmx_dp_r16(s, OBJ_X_SPEED));
    mmx_wram_w16(s, slot + 0x1Cu, mmx_dp_r16(s, OBJ_Y_SPEED));
}
