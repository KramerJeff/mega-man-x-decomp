#include "mmx_enemy.h"

void enemy_dig_labour(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_dig_labour_state_init(s); break;
    case 0x02u: enemy_dig_labour_state_idle(s); break;
    case 0x04u: enemy_dig_labour_state_windup(s); break;
    case 0x06u: enemy_dig_labour_state_recover(s); break;
    default: break;
    }
    object_face_player_bank_07(s);
    if (mmx_dp_r8(s, OBJ_HP) != 0u) {
        if (enemy_shots_hit(s)) {
            if (enemy_out_of_hp(s)) {
                object_spawn_effect_here(s);
                object_delete(s);
                enemy_drop(s, 0x01u);
                return;
            }
            dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        } else {
            dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x34u));
        }
        enemy_contact_damage(s);
        if (mmx_dp_r8(s, OBJ_PARAM) == 0xFFu) {
            mmx_dp_w8(s, OBJ_PARAM, 0x00u);
            enemy_anim_start(s, 0x03u);
            mmx_dp_w8(s, OBJ_STATE, 0x02u);
            mmx_dp_w8(s, 0x33u, 0x50u);
        }
    }
    object_update_visibility(s);
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
    }
}

void enemy_dig_labour_state_init(MmxState *s) {
    enemy_init_common(s);
    enemy_remember_palette(s, 0x34u);
    mmx_dp_w8(s, OBJ_HP, 0x08u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, OBJ_PARAM, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xCF71u);
    mmx_dp_w8(s, 0x33u, 0x01u);
    enemy_anim_start(s, 0x00u);
}

void enemy_dig_labour_state_idle(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        enemy_anim_start(s, 0x01u);
        mmx_dp_w8(s, 0x35u, 0x40u);
        return;
    }
    object_anim_advance(s);
}

void enemy_dig_labour_state_windup(MmxState *s) {
    if (dp_dec8(s, 0x35u) == 0u) {
        enemy_dig_labour_spawn_shot_14(s);
        mmx_dp_w8(s, 0x35u, 0x12u);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        return;
    }
    object_anim_advance(s);
}

void enemy_dig_labour_state_recover(MmxState *s) {
    if (dp_dec8(s, 0x35u) == 0u) {
        enemy_anim_start(s, 0x00u);
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        return;
    }
    object_anim_advance(s);
}

void enemy_dig_labour_spawn_shot_14(MmxState *s) {
    enemy_shot_table_find_free(s);
    uint16_t slot = s->x;
    if (s->z) {
        uint16_t x = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + (enemy_faces_right(s) ? 0x0014u : 0xFFECu));
        uint16_t y = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x000Cu);
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x14u);
        mmx_wram_w8(s, slot + 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 78u));
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, 0x34u) | mmx_dp_r8(s, OBJ_ATTR)));
        mmx_wram_w16(s, slot + 0x05u, x);
        mmx_wram_w16(s, WRAM_SCRATCH + 4u, x);
        mmx_wram_w16(s, slot + 0x08u, y);
        mmx_wram_w16(s, WRAM_SCRATCH + 6u, y);
        enemy_dig_labour_solve_arc_to_player(s);
        mmx_wram_w16(s, slot + 0x1Au, mmx_wram_r16(s, WRAM_SCRATCH));
        mmx_wram_w16(s, slot + 0x1Cu, mmx_wram_r16(s, WRAM_SCRATCH + 2u));
    }
    mmx_wram_w16(s, slot + 0x0Cu, s->dp);
    mmx_dp_w8(s, 0x33u, 0x28u);
}

void enemy_dig_labour_solve_arc_to_player(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, 0x0600u);
    object_solve_arc_speed(s);
}
