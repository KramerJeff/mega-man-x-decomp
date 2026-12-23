#include "mmx_enemy.h"

static void enemy_mega_tortoise_change_state(MmxState *s, uint8_t state, uint8_t anim) {
    enemy_anim_start(s, anim);
    enemy_set_state(s, state);
}

static bool enemy_mega_tortoise_player_behind(MmxState *s) {
    enemy_mega_tortoise_test_facing_away(s);
    return get_a8(s) != 0u;
}

void enemy_mega_tortoise(MmxState *s) {
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x35u));
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u:
        if ((mmx_dp_r8(s, OBJ_PARAM) & 0x01u) != 0u && mmx_dp_r16(s, OBJ_X_POS) < mmx_wram_r16(s, WRAM_PLAYER_X_POS)) {
            object_delete(s);
            return;
        }
        enemy_mega_tortoise_state_init(s);
        break;
    case 0x02u: enemy_mega_tortoise_state_idle(s); break;
    case 0x04u: enemy_mega_tortoise_state_alert(s); break;
    case 0x06u: enemy_mega_tortoise_state_fire(s); break;
    default: break;
    }
    if (enemy_shots_hit(s)) {
        if ((get_a8(s) & 0x80u) != 0u) {
            object_spawn_effect_here(s);
            enemy_drop(s, 0x01u);
            object_delete_keep_record(s);
            return;
        }
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    enemy_contact_damage(s);
    object_update_visibility_wide(s);
    if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) == 0u) {
        object_delete(s);
    }
}

void enemy_mega_tortoise_state_init(MmxState *s) {
    enemy_init_common(s);
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, OBJ_PARAM));
    enemy_remember_palette(s, 0x35u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, OBJ_HP, 0x10u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD4DDu);
    enemy_mega_tortoise_change_state(s, 0x02u, 0x00u);
}

void enemy_mega_tortoise_state_idle(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w8(s, 0x34u, 0x28u);
    }
    if (dp_dec8(s, 0x34u) != 0u) {
        return;
    }
    if (enemy_mega_tortoise_player_behind(s)) {
        dp_inc8(s, 0x34u);
        return;
    }
    enemy_mega_tortoise_change_state(s, 0x06u, 0x01u);
}

void enemy_mega_tortoise_state_alert(MmxState *s) {
    object_anim_advance(s);
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        mmx_dp_w8(s, 0x34u, 0x30u);
    }
    if (enemy_mega_tortoise_player_behind(s)) {
        enemy_mega_tortoise_change_state(s, 0x02u, 0x00u);
    } else if (dp_dec8(s, 0x34u) == 0u) {
        enemy_mega_tortoise_change_state(s, 0x06u, 0x02u);
    }
}

void enemy_mega_tortoise_state_fire(MmxState *s) {
    object_anim_advance(s);
    uint8_t barrel = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    if ((barrel & 0x80u) != 0u) {
        enemy_mega_tortoise_change_state(s, 0x04u, 0x01u);
        return;
    }
    if (barrel == 0u) {
        return;
    }
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x25u);
    uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | mmx_dp_r8(s, 0x35u));
    enemy_copy_look(s, slot, attr);
    if (enemy_faces_right(s)) {
        barrel ^= 0x03u;
    }
    uint16_t x = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + ((barrel == 0x01u) ? 0xFFF9u : 0x0007u));
    uint16_t y = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x001Cu);
    mmx_dp_w16(s, 0x36u, x);
    mmx_dp_w16(s, 0x38u, y);
    mmx_wram_w16(s, slot + 0x05u, x);
    mmx_wram_w16(s, slot + 0x08u, y);
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    slot = enemy_spawn(s, 0x10u);
    mmx_wram_w8(s, slot + 0x0Bu, 0x28u);
    mmx_wram_w8(s, slot + 0x11u, attr);
    mmx_wram_w16(s, slot + 0x05u, x);
    mmx_wram_w16(s, slot + 0x08u, y);
    enemy_sound(s, 0x1Eu);
}

void enemy_mega_tortoise_test_facing_away(MmxState *s) {
    set_a8(s, (enemy_player_ahead_x(s) == enemy_faces_right(s)) ? 0x00u : 0x80u);
}
