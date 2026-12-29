#include "mmx_enemy.h"

#define WRAM_CAPSULE_VISITS 0x1F7Du
#define WRAM_BREAK_REQUEST 0x1F40u
#define GLOW_SLOT 0x35u
#define PIECES 0x14u

static void enemy_vile_room_cage_open_and_delete(MmxState *s) {
    mmx_dp_w8(s, OBJ_PARAM, 0x02u);
    set_a8(s, 0x02u);
    tile_patch_apply(s);
    object_delete_keep_record(s);
}

void enemy_vile_room_cage(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_vile_room_cage_state_init(s); break;
    case 0x02u: enemy_vile_room_cage_state_wait_flag(s); break;
    case 0x04u: enemy_vile_room_cage_state_delay_break(s); break;
    case 0x06u: enemy_vile_room_cage_state_shatter(s); break;
    default: break;
    }
}

void enemy_vile_room_cage_state_init(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_CAPSULE_VISITS) >= 0x02u) {
        enemy_vile_room_cage_open_and_delete(s);
        return;
    }
    enemy_init_common(s);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    obj_list_1928_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x10u);
    mmx_dp_w16(s, GLOW_SLOT, slot);
    mmx_wram_w8(s, slot + 0x0Bu, 0x2Eu);
    mmx_wram_w8(s, slot + 0x11u, mmx_dp_r8(s, OBJ_ATTR));
    mmx_wram_w8(s, slot + 0x02u, 0x04u);
    enemy_place(s, slot, 0x0000u, 0x0000u);
}

void enemy_vile_room_cage_state_wait_flag(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_BREAK_REQUEST) != 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        mmx_dp_w8(s, 0x34u, 0x20u);
    }
}

void enemy_vile_room_cage_state_delay_break(MmxState *s) {
    if (dp_dec8(s, 0x34u) != 0u) {
        return;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    enemy_sound(s, 0x1Bu);
    uint32_t glow = mmx_dp_r16(s, GLOW_SLOT);
    mmx_wram_w16(s, glow, 0x0000u);
    mmx_wram_w16(s, glow + 0x0Eu, 0x0000u);
    mmx_wram_w16(s, glow + 0x02u, 0x0000u);
}

void enemy_vile_room_cage_state_shatter(MmxState *s) {
    for (uint16_t i = 0; i < PIECES; i++) {
        uint16_t entry = (uint16_t)(i * 2u);
        obj_list_1928_find_free(s);
        if (!s->z) {
            break;
        }
        uint16_t slot = enemy_spawn(s, 0x2Bu);
        mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) | (((i & 1u) != 0u) ? 0x40u : 0x00u)));
        mmx_wram_w16(s, slot + 0x1Eu, 0x0040u);
        mmx_wram_w8(s, slot + 0x0Bu, enemy_data_r8(s, (uint16_t)(0xD759u + i)));
        enemy_place(s, slot, enemy_data_r16(s, (uint16_t)(0xD6B9u + entry)), enemy_data_r16(s, (uint16_t)(0xD6E1u + entry)));
        mmx_wram_w16(s, slot + 0x1Au, enemy_data_r16(s, (uint16_t)(0xD709u + entry)));
        mmx_wram_w16(s, slot + 0x1Cu, enemy_data_r16(s, (uint16_t)(0xD731u + entry)));
        mmx_wram_w16(s, slot + 0x0Cu, 0x0000u);
    }
    enemy_vile_room_cage_open_and_delete(s);
}
