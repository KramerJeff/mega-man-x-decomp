#include "mmx_enemy.h"

#define SPAWNER_KIND OBJ_GRAVITY
#define SPAWNER_ALTERNATES OBJ_X_ACCEL
#define SPAWNER_TOUCHED OBJ_X_SPEED
#define SPAWNER_CHILD_KIND (OBJ_Y_SPEED + 1u)

static uint8_t enemy_sensor_beam_emitter_first_delay(const MmxState *s) {
    return ((mmx_dp_r8(s, OBJ_PARAM) & 0x10u) != 0u) ? 0x14u : 0x01u;
}

static void enemy_sensor_beam_emitter_start_kind_anim(MmxState *s, uint16_t table) {
    enemy_anim_start(s, enemy_data_r8(s, (uint16_t)(table + mmx_dp_r8(s, SPAWNER_KIND))));
}

void enemy_sensor_beam_emitter(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_sensor_beam_emitter_state_init(s); break;
    case 0x02u: enemy_sensor_beam_emitter_state_wait_1(s); break;
    case 0x04u: enemy_sensor_beam_emitter_state_wait_2(s); break;
    case 0x06u: enemy_sensor_beam_emitter_state_cooldown(s); break;
    default: break;
    }
    object_update_visibility(s);
    if (enemy_left_area(s)) {
        object_delete(s);
    }
}

void enemy_sensor_beam_emitter_state_init(MmxState *s) {
    uint8_t kind = (uint8_t)((mmx_dp_r8(s, OBJ_PARAM) & 0x0Fu) >> 1);
    mmx_dp_w8(s, OBJ_ANIM, 0x73u);
    mmx_dp_w8(s, OBJ_TILE_BASE, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + 0x67u));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + 0x67u));
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    dp_inc8(s, 0x30u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w8(s, SPAWNER_KIND, kind);
    mmx_dp_w8(s, SPAWNER_ALTERNATES, (kind == 0x04u) ? 0x01u : 0x00u);
    mmx_dp_w8(s, SPAWNER_CHILD_KIND, (kind == 0x04u) ? 0x01u : kind);
    enemy_sensor_beam_emitter_start_kind_anim(s, 0xD205u);
    mmx_dp_w8(s, OBJ_STEP, enemy_sensor_beam_emitter_first_delay(s));
}

void enemy_sensor_beam_emitter_state_wait_1(MmxState *s) {
    if (dp_dec8(s, OBJ_STEP) != 0u) {
        object_anim_advance(s);
        return;
    }
    enemy_sensor_beam_emitter_start_kind_anim(s, 0xD20Au);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, OBJ_STEP, (mmx_dp_r8(s, SPAWNER_TOUCHED) != 0u) ? 0x3Cu : 0x20u);
    mmx_dp_w8(s, SPAWNER_TOUCHED, 0x00u);
}

void enemy_sensor_beam_emitter_state_wait_2(MmxState *s) {
    if (dp_dec8(s, OBJ_STEP) != 0u) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w8(s, OBJ_STEP, 0x32u);
    mmx_dp_w8(s, OBJ_STATE, 0x06u);
    if (mmx_dp_r8(s, SPAWNER_KIND) == 0x02u) {
        mmx_dp_w8(s, OBJ_SUB_STATE, 0x01u);
    }
    if (mmx_dp_r8(s, SPAWNER_ALTERNATES) != 0u) {
        dp_flip_bits(s, SPAWNER_CHILD_KIND, 0x01u);
    }
    enemy_sensor_beam_emitter_start_kind_anim(s, 0xD205u);
    enemy_sensor_beam_emitter_spawn_enemy_sensor_beam(s);
}

void enemy_sensor_beam_emitter_state_cooldown(MmxState *s) {
    if (dp_dec8(s, OBJ_STEP) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, OBJ_STEP, enemy_sensor_beam_emitter_first_delay(s));
    }
    object_anim_advance(s);
}

void enemy_sensor_beam_emitter_spawn_enemy_sensor_beam(MmxState *s) {
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x43u);
    mmx_wram_w8(s, slot + 0x0Bu, mmx_dp_r8(s, OBJ_PARAM));
    mmx_wram_w8(s, slot + 0x33u, mmx_dp_r8(s, SPAWNER_CHILD_KIND));
    enemy_place(s, slot, 0x0000u, 0x0000u);
    mmx_wram_w16(s, slot + 0x35u, s->dp);
}
