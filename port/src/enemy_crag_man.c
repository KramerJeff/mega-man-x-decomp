#include "mmx_enemy.h"

static void enemy_crag_man_stand(MmxState *s) {
    enemy_anim_start(s, 0x10u);
    mmx_dp_w8(s, OBJ_STATE, 0x0Au);
}

static uint16_t enemy_crag_man_flip(uint16_t v, bool flip) {
    return flip ? (uint16_t)(0u - v) : v;
}

static uint16_t enemy_crag_man_init_crag_man_rock(MmxState *s, uint8_t param) {
    uint16_t slot = s->x;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x17u);
    mmx_wram_w8(s, slot + 0x0Bu, param);
    mmx_wram_w8(s, slot + 0x18u, mmx_dp_r8(s, OBJ_TILE_BASE));
    mmx_wram_w8(s, slot + 0x16u, mmx_dp_r8(s, OBJ_ANIM));
    mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
    return slot;
}

void enemy_crag_man(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x33u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_crag_man_state_init(s); break;
    case 0x02u: enemy_crag_man_state_wait_player(s); break;
    case 0x04u: enemy_crag_man_state_fall(s); break;
    case 0x06u: enemy_crag_man_state_land(s); break;
    case 0x08u: enemy_crag_man_state_uncurl(s); break;
    case 0x0Au: enemy_crag_man_state_idle(s); break;
    case 0x0Cu: enemy_crag_man_state_wait_shot(s); break;
    case 0x0Eu: enemy_crag_man_state_fire_2(s); break;
    default: break;
    }
    enemy_contact_damage(s);
    enemy_test_player_shots(s);
    if ((get_a8(s) & 0x80u) != 0u) {
        object_spawn_effect_here(s);
        enemy_drop(s, 0x01u);
        mmx_dp_w8(s, 0x34u, 0x03u);
        mmx_dp_w8(s, 0x3Au, 0x03u);
        enemy_crag_man_spawn_pieces(s);
        mmx_dp_w8(s, 0x34u, 0x01u);
        mmx_dp_w8(s, 0x3Au, 0x04u);
        dp_flip_bits(s, OBJ_ATTR, 0x40u);
        enemy_crag_man_spawn_pieces(s);
        mmx_dp_w8(s, 0x34u, 0x08u);
        enemy_crag_man_spawn_debris(s);
        object_delete(s);
        return;
    }
    if (get_a8(s) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    object_test_out_of_range(s);
    if (s->c) {
        object_delete(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_crag_man_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, 0x28u, 0x00u);
    enemy_remember_palette(s, 0x33u);
    mmx_dp_w8(s, OBJ_HP, 0x7Fu);
    mmx_dp_w8(s, 0x26u, 0x02u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD024u);
}

void enemy_crag_man_state_wait_player(MmxState *s) {
    if (enemy_abs_diff(mmx_dp_r16(s, OBJ_X_POS), mmx_wram_r16(s, WRAM_PLAYER_X_POS)) < 0x0050u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x00u);
        mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
        mmx_dp_w8(s, 0x2Fu, 0xFFu);
    }
    mmx_dp_w8(s, OBJ_HP, 0x7Fu);
}

void enemy_crag_man_state_fall(MmxState *s) {
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        enemy_anim_start(s, 0x06u);
        mmx_dp_w8(s, OBJ_STATE, 0x06u);
        enemy_sound(s, 0x20u);
        mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)((uint16_t)(0u - mmx_dp_r16(s, OBJ_Y_SPEED)) >> 2));
        mmx_dp_w8(s, 0x3Au, 0x00u);
        mmx_dp_w8(s, 0x34u, 0x03u);
        enemy_crag_man_spawn_pieces(s);
        mmx_dp_w8(s, 0x34u, 0x05u);
        enemy_crag_man_spawn_debris(s);
    }
    mmx_dp_w8(s, OBJ_HP, 0x7Fu);
}

void enemy_crag_man_state_land(MmxState *s) {
    object_anim_advance(s);
    bool landed = mmx_dp_r8(s, OBJ_SUB_STATE) != 0u;
    if (!landed) {
        object_apply_accel_down(s);
        object_collide_terrain(s);
        landed = enemy_on_floor(s);
        if (landed) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
            mmx_dp_w8(s, OBJ_STEP, 0x00u);
        }
    }
    if (landed) {
        enemy_crag_man_fall_to_floor(s);
        if (enemy_anim_ended(s)) {
            enemy_set_state(s, 0x08u);
            enemy_anim_start(s, 0x05u);
            mmx_dp_w16(s, OBJ_HITBOX, 0xD02Eu);
        }
    }
    mmx_dp_w8(s, OBJ_HP, 0x7Fu);
}

void enemy_crag_man_state_uncurl(MmxState *s) {
    mmx_dp_w8(s, OBJ_HP, 0x7Fu);
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, 0x35u, 0x1Eu);
        enemy_crag_man_stand(s);
        mmx_dp_w8(s, OBJ_HP, 0x08u);
        mmx_dp_w8(s, 0x28u, 0x03u);
    }
    enemy_crag_man_fall_to_floor(s);
}

void enemy_crag_man_state_idle(MmxState *s) {
    object_face_player(s);
    if (dp_dec8(s, 0x35u) == 0u) {
        prng_next(s);
        if ((s->a & 0x0Fu) >= 0x0Au) {
            enemy_shot_table_find_free(s);
            if (s->z) {
                uint16_t slot = enemy_crag_man_init_crag_man_rock(s, 0x00u);
                mmx_wram_w16(s, slot + 0x0Cu, s->dp);
                mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
                mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0008u));
                mmx_dp_w8(s, OBJ_STATE, 0x0Cu);
                enemy_anim_start(s, 0x07u);
                mmx_dp_w8(s, OBJ_PARAM, 0x00u);
            }
        }
        mmx_dp_w8(s, 0x35u, 0x1Eu);
    }
    enemy_crag_man_fall_to_floor(s);
}

void enemy_crag_man_state_wait_shot(MmxState *s) {
    object_face_player(s);
    enemy_crag_man_fall_to_floor(s);
    uint8_t signal = mmx_dp_r8(s, OBJ_PARAM);
    if ((signal & 0x80u) != 0u) {
        enemy_crag_man_stand(s);
    } else if (signal != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x0Eu);
        object_anim_advance(s);
    }
}

void enemy_crag_man_state_fire_2(MmxState *s) {
    object_face_player(s);
    enemy_crag_man_fall_to_floor(s);
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu) == 0u) {
            return;
        }
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        enemy_shot_table_find_free(s);
        if (s->z) {
            uint16_t slot = enemy_crag_man_init_crag_man_rock(s, 0x17u);
            mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + (enemy_faces_right(s) ? 0x0016u : 0xFFEAu)));
            mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0008u));
        }
    }
    if (enemy_anim_ended(s)) {
        enemy_crag_man_stand(s);
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x00u);
    }
}

void enemy_crag_man_spawn_pieces(MmxState *s) {
    bool flip = enemy_faces_right(s);
    do {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = s->x;
        uint8_t piece = (uint8_t)(mmx_dp_r8(s, 0x3Au) + mmx_dp_r8(s, 0x34u) - 1u);
        uint16_t entry = (uint16_t)(piece * 2u);
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        mmx_wram_w16(s, slot + 0x1Eu, 0x0040u);
        mmx_wram_w8(s, slot + 0x0Bu, enemy_data_r8(s, (uint16_t)(0xD068u + piece)));
        mmx_wram_w16(s, slot + 0x05u, (uint16_t)(enemy_crag_man_flip(enemy_data_r16(s, (uint16_t)(0xD038u + entry)), flip) + mmx_dp_r16(s, OBJ_X_POS)));
        mmx_wram_w16(s, slot + 0x08u, (uint16_t)(enemy_data_r16(s, (uint16_t)(0xD044u + entry)) + mmx_dp_r16(s, OBJ_Y_POS)));
        mmx_wram_w16(s, slot + 0x1Au, enemy_crag_man_flip(enemy_data_r16(s, (uint16_t)(0xD050u + entry)), flip));
        mmx_wram_w16(s, slot + 0x1Cu, enemy_data_r16(s, (uint16_t)(0xD05Cu + entry)));
        mmx_wram_w16(s, slot + 0x0Cu, 0x0000u);
    } while (dp_dec8(s, 0x34u) != 0u);
}

void enemy_crag_man_spawn_debris(MmxState *s) {
    do {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = s->x;
        wram_inc8(s, slot);
        mmx_wram_w8(s, slot + 0x0Au, 0x2Bu);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        prng_next(s);
        mmx_wram_w8(s, slot + 0x0Bu, enemy_data_r8(s, (uint16_t)(0xD0AEu + ((s->a >> 8) & 0x0Fu))));
        prng_next(s);
        uint16_t speed = enemy_data_r16(s, (uint16_t)(0xD06Eu + ((s->a >> 1) & 0x1Eu)));
        mmx_wram_w16(s, slot + 0x1Au, enemy_crag_man_flip(speed, (s->a & 0x01u) != 0u));
        prng_next(s);
        mmx_wram_w16(s, slot + 0x1Cu, enemy_data_r16(s, (uint16_t)(0xD08Eu + (s->a & 0x1Eu))));
        mmx_wram_w16(s, slot + 0x05u, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + 0x08u, mmx_dp_r16(s, OBJ_Y_POS));
        mmx_wram_w16(s, slot + 0x0Cu, 0x0000u);
        mmx_wram_w16(s, slot + 0x1Eu, 0x0040u);
    } while (dp_dec8(s, 0x34u) != 0u);
}

void enemy_crag_man_fall_to_floor(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        object_collide_terrain(s);
        if (!enemy_on_floor(s)) {
            mmx_dp_w8(s, OBJ_STEP, 0x01u);
            mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
            mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
            mmx_dp_w8(s, OBJ_GRAVITY, 0x40u);
            mmx_dp_w8(s, 0x2Fu, 0xFFu);
        }
        return;
    }
    object_apply_accel_down(s);
    object_collide_terrain(s);
    if (enemy_on_floor(s)) {
        mmx_dp_w8(s, OBJ_STEP, 0x00u);
        mmx_dp_w8(s, 0x2Fu, 0x00u);
    }
}
