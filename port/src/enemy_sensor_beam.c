#include "mmx_enemy.h"

#define UPRIGHT_BOX 0xD20Fu
#define FLAT_BOX 0xD214u

static void enemy_sensor_beam_remove(MmxState *s) {
    mmx_dp_w8(s, 0x3Au, 0x01u);
    object_delete_keep_record(s);
}

static void enemy_sensor_beam_draw(MmxState *s) {
    object_anim_advance(s);
    object_update_visibility(s);
}

static bool enemy_sensor_beam_touches_player(MmxState *s) {
    if (mmx_dp_r8(s, 0x33u) == 0x02u) {
        mmx_dp_w16(s, OBJ_HITBOX, mmx_dp_r16(s, 0x3Bu));
        if (enemy_overlaps_player(s)) {
            return true;
        }
        mmx_dp_w16(s, OBJ_HITBOX, UPRIGHT_BOX);
    }
    return enemy_overlaps_player(s);
}

static void enemy_sensor_beam_trip(MmxState *s) {
    uint32_t parent = mmx_dp_r16(s, 0x35u);
    if (mmx_wram_r8(s, parent + OBJ_TYPE) != 0x42u) {
        return;
    }
    mmx_wram_w8(s, parent + OBJ_STATE, 0x02u);
    mmx_wram_w8(s, parent + OBJ_STEP, 0x01u);
    mmx_wram_w8(s, parent + 0x1Au, 0x01u);
    mmx_wram_w8(s, parent + 0x1Bu, 0x01u);
    if ((mmx_dp_r8(s, OBJ_PARAM) & 0x20u) == 0u) {
        enemy_sensor_beam_trigger_enemy_sensor_turret(s);
    } else if (((enemy_count_type(s, 0x01u) - 0x02u) & 0x80u) != 0u) {
        enemy_sensor_beam_spawn_enemy_hoganmer(s);
    }
}

void enemy_sensor_beam(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_sensor_beam_state_init(s); break;
    case 0x02u: enemy_sensor_beam_test_player_touch(s); break;
    case 0x04u: enemy_sensor_beam_state_cooldown(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, 0x3Au) == 0u && enemy_left_area(s)) {
        object_delete_keep_record(s);
    }
}

void enemy_sensor_beam_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    dp_inc8(s, 0x30u);
    mmx_dp_w8(s, 0x3Au, 0x00u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    uint8_t kind = mmx_dp_r8(s, 0x33u);
    mmx_dp_w16(s, OBJ_HITBOX, (kind == 0x01u) ? FLAT_BOX : UPRIGHT_BOX);
    if (kind > 0x01u) {
        mmx_dp_w16(s, 0x3Bu, FLAT_BOX);
    }
    enemy_anim_start(s, enemy_data_r8(s, (uint16_t)(0xD21Eu + kind)));
    mmx_dp_w8(s, 0x34u, 0x32u);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, 0x3Du, 0x08u);
}

void enemy_sensor_beam_test_player_touch(MmxState *s) {
    if (dp_dec8(s, 0x34u) != 0u) {
        if (!enemy_sensor_beam_touches_player(s)) {
            enemy_sensor_beam_draw(s);
            return;
        }
        enemy_sensor_beam_trip(s);
    }
    enemy_sensor_beam_remove(s);
}

void enemy_sensor_beam_state_cooldown(MmxState *s) {
    if (dp_dec8(s, 0x3Du) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x02u);
        mmx_dp_w8(s, 0x3Du, 0x08u);
    }
    enemy_sensor_beam_draw(s);
}

void enemy_sensor_beam_spawn_enemy_hoganmer(MmxState *s) {
    enemy_table_find_free(s);
    if (!s->z) {
        return;
    }
    uint16_t slot = enemy_spawn(s, 0x01u);
    mmx_wram_w16(s, WRAM_SCRATCH, 0x0030u);
    enemy_place(s, slot, 0x0030u, 0xFFC0u);
    mmx_dp_w16(s, 0x38u, slot);
}

void enemy_sensor_beam_trigger_enemy_sensor_turret(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, s->dp);
    for (uint32_t slot = 0x0E68u; slot < 0x1228u; slot += 0x40u) {
        if (mmx_wram_r8(s, slot) != 0u && mmx_wram_r8(s, slot + OBJ_TYPE) == 0x44u) {
            mmx_wram_w8(s, slot + 0x36u, 0x01u);
        }
    }
}
