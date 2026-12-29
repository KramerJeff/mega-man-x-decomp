#include "mmx_enemy.h"

#define WRAM_SCREEN_PHASE 0x1F3Cu
#define WRAM_SCREEN_FLASH 0x1F3Du
#define WRAM_SCREEN_ACTIVE 0x0060u

static uint8_t enemy_dialogue_portrait_phase(const MmxState *s) {
    return mmx_wram_r8(s, WRAM_SCREEN_PHASE);
}

static void enemy_dialogue_portrait_draw(MmxState *s) {
    object_queue_sprite_tiles(s);
    object_update_visibility(s);
}

static void enemy_dialogue_portrait_start_and_draw(MmxState *s, uint8_t anim) {
    enemy_anim_start(s, anim);
    enemy_dialogue_portrait_draw(s);
}

static void enemy_dialogue_portrait_blink(MmxState *s, uint8_t anim) {
    if (mmx_wram_r8(s, WRAM_SCREEN_FLASH) != 0u) {
        enemy_anim_start(s, anim);
    } else {
        object_anim_advance(s);
    }
    enemy_dialogue_portrait_draw(s);
}

static bool enemy_dialogue_portrait_begin(MmxState *s, bool ready, uint8_t anim) {
    if (mmx_dp_r8(s, OBJ_SUB_STATE) != 0u) {
        return false;
    }
    if (ready) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
        enemy_dialogue_portrait_start_and_draw(s, anim);
    }
    return true;
}

void enemy_dialogue_portrait(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_dialogue_portrait_state_init(s); break;
    case 0x02u: enemy_dialogue_portrait_state_dispatch(s); break;
    case 0x04u: enemy_dialogue_portrait_state_delete(s); break;
    default: break;
    }
}

void enemy_dialogue_portrait_state_init(MmxState *s) {
    uint8_t part = mmx_dp_r8(s, OBJ_PARAM);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x20u);
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(enemy_data_r8(s, (uint16_t)(0xD176u + part * 2u)) + mmx_wram_r16(s, WRAM_OBJ_CAMERA_X)));
    mmx_dp_w16(s, OBJ_Y_POS, (uint16_t)(enemy_data_r8(s, (uint16_t)(0xD177u + part * 2u)) + mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y)));
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xA8E8u);
    uint8_t gfx = enemy_data_r8(s, (uint16_t)(0xD194u + part));
    mmx_dp_w8(s, 0x10u, gfx);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)(mmx_wram_r8(s, WRAM_GFX_SET_ATTR + gfx) | enemy_data_r8(s, (uint16_t)(0xD18Au + part)) | 0x30u));
    mmx_dp_w8(s, OBJ_ANIM, 0x7Au);
    enemy_dialogue_portrait_state_dispatch(s);
}

void enemy_dialogue_portrait_state_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_PARAM)) {
    case 0x00u: enemy_dialogue_portrait_part_0_dispatch(s); break;
    case 0x01u: enemy_dialogue_portrait_part_1_update(s); break;
    case 0x02u: enemy_dialogue_portrait_part_2_update(s); break;
    case 0x03u: enemy_dialogue_portrait_part_3_update(s); break;
    case 0x04u: enemy_dialogue_portrait_part_4_update(s); break;
    case 0x05u: enemy_dialogue_portrait_part_5_update(s); break;
    case 0x06u: enemy_dialogue_portrait_part_6_update(s); break;
    case 0x07u: enemy_dialogue_portrait_part_7_dispatch(s); break;
    case 0x08u: enemy_dialogue_portrait_part_5_update(s); break;
    case 0x09u: enemy_dialogue_portrait_part_1_update(s); break;
    default: break;
    }
}

void enemy_dialogue_portrait_part_0_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_dialogue_portrait_part_0_wait(s); break;
    case 0x02u: enemy_dialogue_portrait_part_0_open(s); break;
    case 0x04u: enemy_dialogue_portrait_part_0_wait_delete(s); break;
    default: break;
    }
}

void enemy_dialogue_portrait_part_0_wait(MmxState *s) {
    if (enemy_dialogue_portrait_phase(s) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        enemy_dialogue_portrait_start_and_draw(s, 0x01u);
    }
}

void enemy_dialogue_portrait_part_0_open(MmxState *s) {
    if (enemy_dialogue_portrait_phase(s) == 0x03u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
        enemy_dialogue_portrait_start_and_draw(s, 0x00u);
        return;
    }
    enemy_dialogue_portrait_blink(s, 0x01u);
}

void enemy_dialogue_portrait_part_0_wait_delete(MmxState *s) {
    if (enemy_dialogue_portrait_phase(s) == 0x04u) {
        object_delete_keep_record(s);
        return;
    }
    object_anim_advance(s);
    enemy_dialogue_portrait_draw(s);
}

void enemy_dialogue_portrait_part_1_update(MmxState *s) {
    if (enemy_dialogue_portrait_begin(s, enemy_dialogue_portrait_phase(s) != 0u, 0x03u)) {
        return;
    }
    if (mmx_wram_r8(s, WRAM_SCREEN_ACTIVE) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_dialogue_portrait_part_2_update(MmxState *s) {
    if (enemy_dialogue_portrait_begin(s, enemy_dialogue_portrait_phase(s) == 0x04u, 0x05u)) {
        return;
    }
    if (mmx_wram_r8(s, WRAM_SCREEN_ACTIVE) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    enemy_dialogue_portrait_blink(s, 0x05u);
}

void enemy_dialogue_portrait_part_3_update(MmxState *s) {
    if (enemy_dialogue_portrait_begin(s, enemy_dialogue_portrait_phase(s) != 0u, 0x05u)) {
        return;
    }
    if (enemy_dialogue_portrait_phase(s) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    enemy_dialogue_portrait_blink(s, 0x05u);
}

void enemy_dialogue_portrait_part_4_update(MmxState *s) {
    if (enemy_dialogue_portrait_begin(s, enemy_dialogue_portrait_phase(s) == 0x03u, 0x05u)) {
        return;
    }
    if (enemy_dialogue_portrait_phase(s) == 0x05u) {
        object_delete_keep_record(s);
        return;
    }
    enemy_dialogue_portrait_blink(s, 0x05u);
}

void enemy_dialogue_portrait_part_5_update(MmxState *s) {
    if (enemy_dialogue_portrait_begin(s, enemy_dialogue_portrait_phase(s) != 0u, 0x05u)) {
        return;
    }
    if (enemy_dialogue_portrait_phase(s) == 0x02u) {
        object_delete_keep_record(s);
        return;
    }
    enemy_dialogue_portrait_blink(s, 0x05u);
}

void enemy_dialogue_portrait_part_6_update(MmxState *s) {
    uint8_t flash = mmx_wram_r8(s, WRAM_SCREEN_FLASH);
    if (mmx_dp_r8(s, OBJ_SUB_STATE) == 0u) {
        if (enemy_dialogue_portrait_phase(s) != 0u) {
            mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
            mmx_dp_w8(s, 0x33u, flash);
            enemy_dialogue_portrait_start_and_draw(s, 0x07u);
        }
        return;
    }
    if (enemy_dialogue_portrait_phase(s) == 0x02u) {
        object_delete_keep_record(s);
        return;
    }
    uint8_t last = mmx_dp_r8(s, 0x33u);
    if (flash != last) {
        enemy_anim_start(s, (last != 0u) ? 0x07u : 0x06u);
    }
    object_anim_advance(s);
    mmx_dp_w8(s, 0x33u, flash);
    enemy_dialogue_portrait_draw(s);
}

void enemy_dialogue_portrait_part_7_dispatch(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_dialogue_portrait_part_7_wait(s); break;
    case 0x02u: enemy_dialogue_portrait_part_7_phase_2(s); break;
    case 0x04u: enemy_dialogue_portrait_part_7_phase_6(s); break;
    case 0x06u: enemy_dialogue_portrait_part_7_wait_delete(s); break;
    default: break;
    }
}

void enemy_dialogue_portrait_part_7_wait(MmxState *s) {
    if (enemy_dialogue_portrait_phase(s) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x02u);
        enemy_dialogue_portrait_start_and_draw(s, 0x02u);
    }
}

void enemy_dialogue_portrait_part_7_phase_2(MmxState *s) {
    if (enemy_dialogue_portrait_phase(s) == 0x02u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x04u);
    }
    object_update_visibility(s);
}

void enemy_dialogue_portrait_part_7_phase_6(MmxState *s) {
    if (enemy_dialogue_portrait_phase(s) == 0x06u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        enemy_dialogue_portrait_start_and_draw(s, 0x02u);
    }
}

void enemy_dialogue_portrait_part_7_wait_delete(MmxState *s) {
    if (enemy_dialogue_portrait_phase(s) == 0x07u) {
        object_delete_keep_record(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_dialogue_portrait_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}
