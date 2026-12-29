#include "mmx_enemy.h"

#define PART_SPRITE_SETS 0xD3C5u
#define PART_GRAPHICS 0xD3CDu
#define PART_UPGRADE_BITS 0xD3D5u

static uint8_t enemy_armor_part_part_gfx(const MmxState *s) {
    return enemy_data_r8(s, (uint16_t)(PART_GRAPHICS + 1u + mmx_dp_r8(s, OBJ_PARAM) * 2u));
}

static void enemy_armor_part_start_armor_part(MmxState *s, uint8_t part) {
    uint32_t slot = WRAM_OBJ_LIST_0C38 + part * 0x20u;
    wram_inc8(s, slot);
    mmx_wram_w8(s, slot + 0x0Au, 0x00u);
    mmx_wram_w8(s, slot + 0x0Bu, part);
    mmx_wram_w8(s, slot + 0x01u, 0x00u);
    mmx_wram_w8(s, slot + 0x10u, 0x5Du);
}

static void enemy_armor_part_grant_upgrade(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_PARAM)) {
    case 0x00u: enemy_armor_part_grant_upgrade_0(s); break;
    case 0x01u: enemy_armor_part_grant_upgrade_1(s); break;
    case 0x02u: enemy_armor_part_grant_upgrade_2(s); break;
    case 0x03u: enemy_armor_part_grant_upgrade_3(s); break;
    default: break;
    }
}

void enemy_armor_part(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_armor_part_state_init(s); break;
    case 0x02u: enemy_armor_part_state_active(s); break;
    case 0x04u: enemy_armor_part_state_delete(s); break;
    default: break;
    }
}

void enemy_armor_part_state_init(MmxState *s) {
    uint16_t entry = (uint16_t)(mmx_dp_r8(s, OBJ_PARAM) * 2u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x20u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(s, 0x26u, 0x00u);
    mmx_dp_w8(s, OBJ_ANIM, enemy_data_r8(s, (uint16_t)(PART_GRAPHICS + entry)));
    mmx_dp_w8(s, 0x10u, 0x7Cu);
    uint8_t attr = (uint8_t)((mmx_wram_r8(s, 0x0BB9u) & 0x70u) | mmx_wram_r8(s, WRAM_GFX_SET_ATTR + enemy_armor_part_part_gfx(s)));
    mmx_dp_w8(s, OBJ_ATTR, attr);
    mmx_dp_w8(s, 0x34u, attr);
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(mmx_wram_r16(s, WRAM_PLAYER_Y_POS) - 0x0040u));
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_SPRITE_SET, enemy_data_r16(s, (uint16_t)(PART_SPRITE_SETS + entry)));
}

void enemy_armor_part_state_active(MmxState *s) {
    mmx_dp_w8(s, OBJ_ATTR, mmx_dp_r8(s, 0x34u));
    enemy_armor_part_step_anim(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u) != 0u) {
        mmx_dp_w8(s, 0x10u, enemy_armor_part_part_gfx(s));
    }
    object_queue_sprite_tiles(s);
    object_update_visibility(s);
}

void enemy_armor_part_step_anim(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
            enemy_sound(s, 0x44u);
        }
        enemy_anim_start(s, mmx_dp_r8(s, OBJ_STEP));
        return;
    }
    object_anim_advance(s);
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
    }
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) != 0u) {
        dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        uint8_t bit = enemy_data_r8(s, (uint16_t)(PART_UPGRADE_BITS + mmx_dp_r8(s, OBJ_PARAM)));
        mmx_wram_w8(s, WRAM_UPGRADE_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) | bit));
        enemy_armor_part_grant_upgrade(s);
    }
}

void enemy_armor_part_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}

void enemy_armor_part_grant_upgrade_0(MmxState *s) {
    mmx_wram_w8(s, 0x0BBEu, 0x18u);
}

void enemy_armor_part_grant_upgrade_1(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_LEVEL_ID) == 0x03u) {
        mmx_wram_w8(s, WRAM_CAPSULE_VISIT_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_CAPSULE_VISIT_COUNT) | 0x80u));
        return;
    }
    enemy_armor_part_start_armor_part(s, 0u);
}

void enemy_armor_part_grant_upgrade_2(MmxState *s) {
    enemy_armor_part_start_armor_part(s, 1u);
}

void enemy_armor_part_grant_upgrade_3(MmxState *s) {
    enemy_armor_part_start_armor_part(s, 2u);
}
