#include "mmx_enemy.h"

#define PLATFORM 0x3Au

static bool enemy_lift_cannon_fires_level(const MmxState *s) {
    return mmx_dp_r8(s, 0x3Eu) == 0x01u;
}

static void enemy_lift_cannon_place_child(MmxState *s, uint16_t slot, uint16_t dx, uint16_t dy) {
    mmx_wram_w16(s, WRAM_SCRATCH, dx);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, dy);
    enemy_place(s, slot, dx, dy);
}

static uint16_t enemy_lift_cannon_mirror(uint16_t v, bool left) {
    return left ? (uint16_t)(0u - v) : v;
}

void enemy_lift_cannon(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_lift_cannon_state_init(s); break;
    case 0x02u: enemy_lift_cannon_state_follow_platform(s); break;
    case 0x04u: enemy_lift_cannon_state_fire(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_HP) != 0u) {
        if (!enemy_shots_hit(s)) {
            dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x33u));
        } else if (enemy_out_of_hp(s)) {
            object_spawn_effect_here(s);
            mmx_wram_w8(s, mmx_dp_r16(s, PLATFORM) + 0x3Bu, 0x01u);
            object_delete_keep_record(s);
            return;
        } else {
            dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        }
        enemy_contact_damage(s);
    }
    object_update_visibility(s);
}

void enemy_lift_cannon_state_init(MmxState *s) {
    enemy_init_common(s);
    enemy_remember_palette(s, 0x33u);
    mmx_dp_w8(s, OBJ_HP, 0x04u);
    mmx_dp_w8(s, 0x28u, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x03u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x35u, 0x50u);
    mmx_dp_w8(s, 0x3Du, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD4BAu);
    mmx_dp_w8(s, 0x34u, 0x01u);
    enemy_anim_start(s, 0x00u);
}

void enemy_lift_cannon_state_follow_platform(MmxState *s) {
    uint32_t platform = mmx_dp_r16(s, PLATFORM);
    dp_add16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, platform + OBJ_Y_POS) - mmx_wram_r16(s, platform + OBJ_PREV_Y)));
    if (mmx_dp_r8(s, 0x3Cu) != 0u) {
        enemy_lift_cannon_start_fire(s);
        enemy_lift_cannon_spawn_smoke(s);
        mmx_dp_w8(s, 0x3Cu, 0x00u);
        return;
    }
    uint8_t state = mmx_wram_r8(s, platform + OBJ_STATE);
    if (state != 0x02u && state != 0x0Au) {
        object_anim_advance(s);
    }
}

void enemy_lift_cannon_state_fire(MmxState *s) {
    if (!enemy_anim_ended(s) || mmx_dp_r8(s, 0x3Du) == 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, mmx_dp_r8(s, OBJ_SUB_STATE));
    mmx_dp_w8(s, 0x3Du, 0x00u);
    enemy_anim_start(s, (mmx_wram_r8(s, mmx_dp_r16(s, PLATFORM) + OBJ_STEP) != 0u) ? 0x00u : 0x0Eu);
}

static void enemy_lift_cannon_fire_shot(MmxState *s, bool left) {
    bool level = enemy_lift_cannon_fires_level(s);
    uint16_t slot = enemy_spawn(s, level ? 0x13u : 0x27u);
    enemy_copy_look(s, slot, (uint8_t)(mmx_dp_r8(s, 0x33u) | mmx_dp_r8(s, OBJ_ATTR)));
    mmx_wram_w8(s, slot + 0x0Bu, 0x05u);
    enemy_lift_cannon_place_child(s, slot, enemy_lift_cannon_mirror(level ? 0x0010u : 0x0008u, left), level ? 0x0000u : 0xFFF8u);
    mmx_wram_w16(s, slot + 0x20u, 0xD4C4u);
    if (level) {
        mmx_wram_w16(s, slot + 0x1Au, enemy_lift_cannon_mirror(0x0200u, left));
    } else {
        mmx_wram_w16(s, slot + 0x1Au, enemy_lift_cannon_mirror(0x0170u, left));
        mmx_wram_w16(s, slot + 0x1Cu, 0x0170u);
    }
}

void enemy_lift_cannon_start_fire(MmxState *s) {
    mmx_dp_w8(s, 0x35u, 0x50u);
    mmx_dp_w8(s, 0x39u, 0x10u);
    mmx_dp_w8(s, OBJ_SUB_STATE, mmx_dp_r8(s, OBJ_STATE));
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, 0x3Eu, mmx_dp_r8(s, OBJ_ANIM_FLAGS));
    enemy_anim_start(s, enemy_lift_cannon_fires_level(s) ? 0x02u : 0x0Du);
    mmx_dp_w8(s, 0x38u, 0x02u);
    do {
        enemy_shot_table_find_free(s);
        if (!s->z) {
            return;
        }
        enemy_lift_cannon_fire_shot(s, mmx_dp_r8(s, 0x38u) == 0x02u);
    } while (dp_dec8(s, 0x38u) != 0u);
}

void enemy_lift_cannon_spawn_smoke(MmxState *s) {
    bool level = enemy_lift_cannon_fires_level(s);
    for (uint32_t i = 0; i < 2u; i++) {
        obj_list_1928_find_free(s);
        if (!s->z) {
            return;
        }
        uint16_t slot = enemy_spawn(s, 0x09u);
        mmx_wram_w8(s, slot + 0x0Bu, 0x00u);
        mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
        enemy_lift_cannon_place_child(s, slot, enemy_lift_cannon_mirror(level ? 0x0014u : 0x000Cu, i == 0u), level ? 0x0000u : 0xFFF4u);
    }
}
