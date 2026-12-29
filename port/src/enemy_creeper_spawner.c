#include "mmx_enemy.h"

#define ROLLER_TYPE 0x6Au
#define ROLLER_LIMIT 3u

static uint32_t enemy_creeper_spawner_count_rollers(const MmxState *s) {
    uint32_t count = 0;
    for (uint32_t slot = 0x0E68u; slot < 0x1228u; slot += 0x40u) {
        if (mmx_wram_r16(s, slot + OBJ_ACTIVE) != 0u && mmx_wram_r8(s, slot + OBJ_TYPE) == ROLLER_TYPE) {
            count++;
        }
    }
    return count;
}

void enemy_creeper_spawner(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_creeper_spawner_state_init(s); break;
    case 0x02u: enemy_creeper_spawner_state_active(s); break;
    default: break;
    }
    if (enemy_left_area(s)) {
        object_delete(s);
        return;
    }
    object_update_visibility(s);
}

void enemy_creeper_spawner_state_init(MmxState *s) {
    enemy_init_common(s);
    mmx_dp_w8(s, OBJ_HP, 0x01u);
    mmx_dp_w8(s, 0x30u, 0x01u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x06u);
    mmx_dp_w8(s, 0x28u, 0x00u);
    dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, OBJ_PARAM));
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x33u, 0x64u);
    enemy_anim_start(s, 0x06u);
}

void enemy_creeper_spawner_state_active(MmxState *s) {
    if (dp_dec8(s, 0x33u) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x33u, 0x64u);
    if (enemy_creeper_spawner_count_rollers(s) >= ROLLER_LIMIT) {
        return;
    }
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = enemy_spawn(s, ROLLER_TYPE);
        enemy_copy_look(s, slot, mmx_dp_r8(s, OBJ_ATTR));
        enemy_place(s, slot, 0x0000u, 0x0000u);
    }
}
