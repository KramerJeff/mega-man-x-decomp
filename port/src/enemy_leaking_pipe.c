#include "mmx_enemy.h"

void enemy_leaking_pipe(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_leaking_pipe_state_init(s); break;
    case 0x02u: enemy_leaking_pipe_state_open(s); break;
    case 0x04u: enemy_leaking_pipe_state_fire(s); break;
    case 0x06u: enemy_leaking_pipe_state_cooldown(s); break;
    default: break;
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
    if (enemy_left_area(s)) {
        object_delete(s);
    }
}

void enemy_leaking_pipe_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x26u, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, 0x30u, 0x01u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD311u);
    enemy_anim_start(s, 0x00u);
}

void enemy_leaking_pipe_state_open(MmxState *s) {
    if (!enemy_anim_ended(s)) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    enemy_anim_start(s, 0x01u);
    mmx_dp_w8(s, 0x33u, 0x15u);
}

void enemy_leaking_pipe_state_fire(MmxState *s) {
    static const uint8_t pauses[] = { 0x50u, 0x3Cu, 0x28u, 0x50u };
    if (dp_dec8(s, 0x33u) != 0u) {
        object_anim_advance(s);
        return;
    }
    enemy_leaking_pipe_spawn_leaking_pipe_drop(s);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, 0x33u, pauses[enemy_random(s, 0x0003u)]);
}

void enemy_leaking_pipe_state_cooldown(MmxState *s) {
    if (dp_dec8(s, 0x33u) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
    } else {
        object_anim_advance(s);
    }
}

void enemy_leaking_pipe_spawn_leaking_pipe_drop(MmxState *s) {
    enemy_shot_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x1Fu);
    enemy_copy_look(s, slot, mmx_dp_r8(s, OBJ_ATTR));
    enemy_place(s, slot, 0x0000u, 0x0000u);
    mmx_wram_w16(s, slot + 0x1Eu, 0x0040u);
    mmx_wram_w16(s, slot + 0x1Au, 0x0000u);
    mmx_wram_w16(s, slot + 0x1Cu, 0x0000u);
}
