#include "mmx_enemy.h"

#define WRAM_PLAYER_ATTR 0x0BB9u
#define WRAM_CHARGE_FRAMES 0x0BFFu

static bool overlay_begin(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) != 0u) {
        return false;
    }
    mmx_dp_w8(s, OBJ_STATE, 0x01u);
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
    return true;
}

static void overlay_follow_player(MmxState *s) {
    mmx_dp_w16(s, OBJ_X_POS, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
}

void armor_part_overlay_update(MmxState *s) {
    if (overlay_begin(s)) {
        mmx_dp_w8(s, OBJ_ANIM, (uint8_t)(mmx_dp_r8(s, OBJ_PARAM) + mmx_dp_r8(s, OBJ_GFX_SET)));
    }
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, mmx_wram_r8(s, 0x0BB6u));
    mmx_dp_w8(s, OBJ_FRAME, mmx_wram_r8(s, 0x0BBFu));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_PLAYER_ATTR));
    mmx_dp_w8(s, 0x19u, mmx_wram_r8(s, 0x0BC1u));
    overlay_follow_player(s);
}

void shot_effect_trail(MmxState *s) {
    uint8_t part = mmx_dp_r8(s, OBJ_PARAM);
    if (overlay_begin(s)) {
        mmx_dp_w8(s, OBJ_ANIM, 0x0Eu);
        mmx_dp_w8(s, OBJ_Y_SPEED, 0x7Fu);
        enemy_anim_start(s, enemy_data_r8(s, (uint16_t)(0xBDCFu + part)));
        return;
    }
    uint8_t owner_pos = mmx_wram_r8(s, (uint16_t)(mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR) + 0x3Au));
    uint8_t entry = (uint8_t)(owner_pos - enemy_data_r8(s, (uint16_t)(0xBDD3u + part)));
    uint32_t trail = 0x10000u + mmx_dp_r16(s, OBJ_X_SPEED);
    uint16_t x = mmx_wram_r16(s, trail + entry);
    if ((x & 0x8000u) != 0u) {
        object_delete_keep_record(s);
        return;
    }
    mmx_dp_w8(s, OBJ_SPRITE_LIST, ((x & 0x4000u) != 0u) ? 0x02u : 0x00u);
    mmx_dp_w16(s, OBJ_X_POS, (uint16_t)(x & 0x1FFFu));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_wram_r16(s, trail + (uint8_t)(entry + 2u)));
    object_update_visibility(s);
}

void charge_effect_update(MmxState *s) {
    if (overlay_begin(s)) {
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x02u);
        mmx_dp_w8(s, OBJ_ANIM, 0x6Fu);
        mmx_dp_w8(s, OBJ_ATTR, 0x00u);
        mmx_dp_w8(s, OBJ_GFX_SET, 0x00u);
        enemy_anim_start(s, 0x00u);
    }
    if (mmx_wram_r8(s, WRAM_PLAYER_CHARGE_STATE) == 0u) {
        object_delete_keep_record(s);
        return;
    }
    uint8_t held = mmx_wram_r8(s, WRAM_CHARGE_FRAMES);
    if (held == 0x50u) {
        mmx_dp_w8(s, OBJ_ANIM, 0x70u);
        dp_set_bits(s, OBJ_GFX_SET, 0x04u);
    } else if (held == 0x01u && (mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x02u) != 0u) {
        mmx_dp_w8(s, OBJ_ANIM, 0x71u);
        dp_set_bits(s, OBJ_GFX_SET, 0x06u);
    }
    overlay_follow_player(s);
    mmx_dp_w8(s, OBJ_ATTR, (uint8_t)((mmx_wram_r8(s, WRAM_PLAYER_ATTR) & 0x70u) | mmx_dp_r8(s, OBJ_GFX_SET)));
    object_anim_advance(s);
    object_update_visibility(s);
}
