#include "mmx_enemy.h"

#define TRAIL_BUFFER 0x1D200u

void enemy_utuboros_tail(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_utuboros_tail_state_init(s); break;
    case 0x02u: enemy_utuboros_tail_state_follow(s); break;
    case 0x04u: enemy_utuboros_body_state_die_dispatch(s); break;
    default: break;
    }
}

void enemy_utuboros_tail_state_init(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w8(s, OBJ_HP, 0x48u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, 0x28u, 0x06u);
    mmx_dp_w8(s, OBJ_PARAM, 0x0Cu);
    mmx_dp_w8(s, 0x2Fu, 0x0Cu);
    mmx_dp_w8(s, 0x3Cu, 0x00u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 46u));
    mmx_dp_w8(s, OBJ_ANIM, 0x30u);
    enemy_anim_start(s, 0x0Cu);
}

void enemy_utuboros_tail_state_follow(MmxState *s) {
    uint32_t head = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 46u));
    if ((mmx_wram_r8(s, head + OBJ_HP) & 0x7Fu) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        enemy_set_sub(s, 0x00u);
        return;
    }
    if (mmx_wram_r8(s, head + 0x3Cu) != 0u) {
        mmx_wram_w8(s, head + 0x3Cu, 0x00u);
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
    }
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_utuboros_tail_sub_nop(s); break;
    case 0x02u: enemy_utuboros_tail_sub_explode(s); break;
    default: break;
    }
    enemy_utuboros_part_follow_trail(s);
    mmx_dp_w16(s, OBJ_HITBOX, (uint16_t)(0xCD09u + (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x0Fu)));
    if (enemy_shots_hit(s)) {
        if (enemy_out_of_hp(s)) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        } else {
            uint8_t hp = mmx_dp_r8(s, OBJ_HP);
            mmx_wram_w8(s, head + OBJ_HP, hp);
            mmx_wram_w8(s, head + 0x3Cu, hp);
        }
    }
    enemy_contact_damage(s);
    object_update_visibility(s);
}

void enemy_utuboros_tail_sub_nop(MmxState *s) {
    (void)s;
}

void enemy_utuboros_tail_sub_explode(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        object_spawn_effect_here(s);
        mmx_dp_w8(s, 0x36u, 0x04u);
        mmx_dp_w16(s, 0x34u, 0x0230u);
        return;
    }
    if (dp_dec8(s, 0x36u) != 0u) {
        return;
    }
    uint32_t head = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    mmx_dp_w8(s, 0x36u, 0x04u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0508u);
    dp_add16(s, 0x34u, 0xFFD8u);
    if (dp_minus16(s, 0x34u)) {
        mmx_wram_w8(s, head + 0x01u, 0x04u);
        mmx_wram_w8(s, head + 0x02u, 0x00u);
        mmx_wram_w8(s, head + 0x03u, 0x00u);
        mmx_wram_w8(s, head + OBJ_HP, 0x00u);
        return;
    }
    uint32_t point = TRAIL_BUFFER + ((mmx_wram_r16(s, head + 0x34u) - mmx_dp_r16(s, 0x34u)) & 0x03FFu);
    mmx_wram_w16(s, WRAM_SCRATCH, mmx_wram_r16(s, point));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_wram_r16(s, point + 2u));
    effect_explosion_spawn_at(s);
}
