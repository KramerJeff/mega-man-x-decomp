#include "mmx_enemy.h"

#define PLATFORM 0x3Au
#define LOWER_PART 0x35u
#define CHILD_DONE 0x36u

static void enemy_lift_cannon_pillar_follow_platform(MmxState *s) {
    uint32_t platform = mmx_dp_r16(s, PLATFORM);
    dp_add16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, platform + OBJ_Y_POS) - mmx_wram_r16(s, platform + OBJ_PREV_Y)));
}

void enemy_lift_cannon_pillar(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_lift_cannon_pillar_state_init(s); break;
    case 0x02u: enemy_lift_cannon_pillar_state_follow(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, LOWER_PART) == 0u) {
        enemy_test_player_shots(s);
    }
    object_update_visibility_wide(s);
}

void enemy_lift_cannon_pillar_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x30u, 0x01u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    if (mmx_dp_r8(s, LOWER_PART) == 0u) {
        mmx_dp_w16(s, OBJ_HITBOX, 0xD4D3u);
    }
    mmx_dp_w16(s, 0x33u, (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - 0x0060u));
    if (mmx_dp_r8(s, CHILD_DONE) != 0u) {
        enemy_lift_cannon_pillar_follow_platform(s);
    }
    enemy_anim_start(s, 0x06u);
}

void enemy_lift_cannon_pillar_state_follow(MmxState *s) {
    bool solid = mmx_dp_r8(s, LOWER_PART) == 0u;
    if (solid) {
        mmx_dp_w8(s, 0x2Cu, 0x80u);
        object_solid_push_player(s);
    }
    enemy_lift_cannon_pillar_follow_platform(s);
    if (mmx_dp_r8(s, CHILD_DONE) == 0u && ((mmx_dp_r16(s, OBJ_Y_POS) - mmx_dp_r16(s, 0x33u)) & 0x8000u) != 0u) {
        mmx_dp_w8(s, CHILD_DONE, 0x01u);
        enemy_lift_cannon_pillar_spawn_child(s);
    }
    object_anim_advance(s);
    if (solid && (mmx_dp_r8(s, 0x2Cu) & 0x7Fu) != 0u) {
        object_carry_player(s);
    }
}

void enemy_lift_cannon_pillar_spawn_child(MmxState *s) {
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x5Au);
    mmx_wram_w8(s, slot + CHILD_DONE, 0x01u);
    mmx_wram_w8(s, slot + LOWER_PART, 0x01u);
    enemy_place(s, slot, 0x0000u, 0x0040u);
    mmx_wram_w16(s, slot + PLATFORM, mmx_dp_r16(s, PLATFORM));
    mmx_wram_w16(s, mmx_dp_r16(s, PLATFORM) + 0x3Eu, slot);
}
