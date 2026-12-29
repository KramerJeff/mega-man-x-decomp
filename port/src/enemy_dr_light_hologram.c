#include "mmx_enemy.h"

#define WRAM_TEXT_ACTIVE 0x1F2Cu
#define WRAM_TALK_STARTED 0x1F3Cu
#define WRAM_TALK_SPEAKER 0x1F3Du
#define WRAM_TEXT_MOVING 0x0060u
#define SAVED_CAMERA_LIMITS 0x1F000u
#define LAST_SPEAKER 0x36u

static bool enemy_dr_light_hologram_begin(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) != 0u) {
        return false;
    }
    mmx_dp_w8(s, OBJ_STEP, 0x01u);
    return true;
}

static void enemy_dr_light_hologram_send_command(MmxState *s, uint8_t command) {
    set_a8(s, command);
    apu_queue_command_long(s);
}

static void enemy_dr_light_hologram_follow_speaker(MmxState *s, uint8_t zero_anim, uint8_t other_anim) {
    uint8_t last = mmx_dp_r8(s, LAST_SPEAKER);
    if (mmx_wram_r8(s, WRAM_TALK_SPEAKER) != last) {
        enemy_anim_start(s, (last == 0u) ? zero_anim : other_anim);
    }
    object_anim_advance(s);
}

static void enemy_dr_light_hologram_spawn_portrait(MmxState *s) {
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x5Cu);
    mmx_wram_w8(s, slot + 0x11u, (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & 0x3Fu));
    mmx_wram_w8(s, slot + 0x0Bu, 0x01u);
    mmx_wram_w16(s, slot + 0x05u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x00C0u));
    mmx_wram_w16(s, slot + 0x08u, (uint16_t)(mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0038u));
}

void enemy_dr_light_hologram(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_dr_light_hologram_state_init(s); break;
    case 0x02u: enemy_dr_light_hologram_state_active(s); break;
    case 0x04u: enemy_dr_light_hologram_state_delete(s); break;
    default: break;
    }
}

void enemy_dr_light_hologram_state_init(MmxState *s) {
    uint8_t level = mmx_wram_r8(s, WRAM_LEVEL_ID);
    enemy_init_common(s);
    mmx_dp_w8(s, 0x10u, 0x92u);
    if (level == 0x03u) {
        mmx_dp_w8(s, 0x10u, 0x9Eu);
        mmx_dp_w8(s, OBJ_ANIM, 0xACu);
        mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 158u));
    }
    mmx_dp_w8(s, OBJ_TILE_BASE, 0x20u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x06u);
        return;
    }
    mmx_dp_w8(s, 0x34u, 0x03u);
    mmx_dp_w8(s, 0x35u, 0x00u);
    if (level == 0x04u) {
        dp_flip_bits(s, OBJ_ATTR, 0x40u);
    }
    mmx_wram_w8(s, WRAM_PLAYER_FACING, enemy_faces_right(s) ? 0x00u : 0x40u);
    s->y = 0x0002u;
    enemy_dr_light_hologram_send_command(s, 0xF6u);
    mmx_dp_w16(s, OBJ_SPRITE_SET, 0xB307u);
}

void enemy_dr_light_hologram_state_active(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_SUB_STATE)) {
    case 0x00u: enemy_dr_light_hologram_sub_idle(s); break;
    case 0x02u: enemy_dr_light_hologram_sub_charge_sfx(s); break;
    case 0x04u: enemy_dr_light_hologram_sub_open(s); break;
    case 0x06u: enemy_dr_light_hologram_sub_close(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        object_update_visibility(s);
        return;
    }
    if (mmx_dp_r8(s, 0x35u) == 0u) {
        object_update_visibility(s);
    }
    if (dp_dec8(s, 0x34u) == 0u) {
        dp_flip_bits(s, 0x35u, 0x01u);
        mmx_dp_w8(s, 0x34u, enemy_data_r8(s, (uint16_t)(0xD4E1u + mmx_dp_r8(s, 0x35u))));
    }
    object_queue_sprite_tiles(s);
}

void enemy_dr_light_hologram_sub_idle(MmxState *s) {
    if (enemy_dr_light_hologram_begin(s)) {
        enemy_anim_start(s, 0x00u);
        return;
    }
    object_anim_advance(s);
    if (!enemy_anim_ended(s)) {
        return;
    }
    enemy_set_sub(s, 0x02u);
    enemy_anim_start(s, 0x01u);
    mmx_wram_w8(s, WRAM_SCRATCH, 0x80u);
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, 0x50u);
    mmx_wram_w8(s, WRAM_SCRATCH + 4u, 0x58u);
    mmx_wram_w8(s, WRAM_SCRATCH + 6u, 0x30u);
    mmx_wram_w8(s, WRAM_SCRATCH + 8u, enemy_data_r8(s, (uint16_t)(0xD4E3u + mmx_wram_r8(s, WRAM_LEVEL_ID))));
    effect_dialogue_window_spawn_long(s);
}

void enemy_dr_light_hologram_sub_charge_sfx(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STEP) == 0u) {
        if (mmx_wram_r8(s, WRAM_TALK_STARTED) == 0u) {
            return;
        }
        set_a8(s, 0xAEu);
        apu_queue_sound_long(s);
        mmx_dp_w8(s, OBJ_STEP, 0x01u);
        enemy_anim_start(s, 0x02u);
        mmx_dp_w8(s, LAST_SPEAKER, mmx_wram_r8(s, WRAM_TALK_SPEAKER));
        enemy_dr_light_hologram_spawn_portrait(s);
        return;
    }
    if ((mmx_wram_r8(s, WRAM_TEXT_ACTIVE) & 0x80u) == 0u) {
        enemy_set_sub(s, 0x04u);
        return;
    }
    if (mmx_wram_r8(s, WRAM_TEXT_MOVING) != 0u) {
        enemy_dr_light_hologram_follow_speaker(s, 0x01u, 0x02u);
    }
    mmx_dp_w8(s, LAST_SPEAKER, mmx_wram_r8(s, WRAM_TALK_SPEAKER));
}

void enemy_dr_light_hologram_sub_open(MmxState *s) {
    if (enemy_dr_light_hologram_begin(s)) {
        s->y = 0x0010u;
        enemy_dr_light_hologram_send_command(s, 0xF5u);
        enemy_anim_start(s, 0x05u);
        return;
    }
    object_anim_advance(s);
    if ((mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x40u) != 0u) {
        enemy_dr_light_hologram_send_command(s, 0xF1u);
    }
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        player_clear_sub_state(s);
        mmx_wram_w16(s, 0x1E5Eu, mmx_wram_r16(s, SAVED_CAMERA_LIMITS));
        mmx_wram_w16(s, 0x1E60u, mmx_wram_r16(s, SAVED_CAMERA_LIMITS + 2u));
        mmx_wram_w16(s, 0x1E68u, mmx_wram_r16(s, SAVED_CAMERA_LIMITS + 4u));
        mmx_wram_w16(s, 0x1E6Eu, mmx_wram_r16(s, SAVED_CAMERA_LIMITS + 6u));
    }
}

void enemy_dr_light_hologram_sub_close(MmxState *s) {
    if (enemy_dr_light_hologram_begin(s)) {
        mmx_dp_w8(s, LAST_SPEAKER, mmx_wram_r8(s, WRAM_TALK_SPEAKER));
        enemy_anim_start(s, 0x04u);
        return;
    }
    if (mmx_wram_r8(s, WRAM_TALK_STARTED) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x04u);
        return;
    }
    enemy_dr_light_hologram_follow_speaker(s, 0x03u, 0x04u);
    mmx_dp_w8(s, LAST_SPEAKER, mmx_wram_r8(s, WRAM_TALK_SPEAKER));
}

void enemy_dr_light_hologram_state_delete(MmxState *s) {
    object_delete_keep_record(s);
}
