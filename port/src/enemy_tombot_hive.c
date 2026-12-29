#include "mmx_enemy.h"

static bool enemy_tombot_hive_too_many(uint8_t count, uint8_t limit) {
    return ((uint8_t)(count - limit) & 0x80u) == 0u;
}

static void enemy_tombot_hive_wait_anim(MmxState *s, uint8_t next) {
    if (enemy_anim_ended(s)) {
        mmx_dp_w8(s, OBJ_STATE, next);
    } else {
        object_anim_advance(s);
    }
}

static void enemy_tombot_hive_start_close(MmxState *s) {
    mmx_dp_w16(s, 0x33u, 0x0080u);
    mmx_dp_w8(s, OBJ_STATE, 0x08u);
    enemy_anim_start(s, 0x02u);
}

static uint16_t enemy_tombot_hive_spawn_38(MmxState *s, uint16_t dy, uint8_t attr_mask, uint8_t param) {
    uint16_t slot = enemy_spawn(s, 0x38u);
    enemy_place(s, slot, 0x0000u, dy);
    mmx_wram_w8(s, slot + 0x11u, (uint8_t)((mmx_dp_r8(s, 0x37u) | mmx_dp_r8(s, OBJ_ATTR)) & attr_mask));
    mmx_wram_w8(s, slot + 0x02u, 0x00u);
    mmx_wram_w8(s, slot + 0x0Bu, param);
    mmx_wram_w8(s, slot + 0x0Cu, param);
    return slot;
}

void enemy_tombot_hive(MmxState *s) {
    switch (mmx_dp_r8(s, OBJ_STATE)) {
    case 0x00u: enemy_tombot_hive_state_init(s); break;
    case 0x02u: enemy_tombot_hive_state_wait_spawn(s); break;
    case 0x04u: enemy_tombot_hive_state_open_anim(s); break;
    case 0x06u: enemy_tombot_hive_state_open_wait(s); break;
    case 0x08u: enemy_tombot_hive_state_close_anim(s); break;
    case 0x0Au: enemy_tombot_hive_state_cooldown(s); break;
    default: break;
    }
    if (mmx_dp_r8(s, OBJ_HP) != 0u) {
        enemy_tombot_hive_update_hitbox(s);
        if (!enemy_shots_hit(s)) {
            dp_set_bits(s, OBJ_ATTR, mmx_dp_r8(s, 0x37u));
        } else if (enemy_out_of_hp(s)) {
            object_spawn_effect_here(s);
            enemy_tombot_hive_spawn_debris(s);
            enemy_tombot_hive_spawn_effect_smoke_emitter_mid(s);
            object_delete_keep_record(s);
            return;
        } else {
            dp_clear_bits(s, OBJ_ATTR, 0x0Eu);
        }
        enemy_contact_damage(s);
    }
    object_update_visibility(s);
}

void enemy_tombot_hive_state_init(MmxState *s) {
    enemy_init_common(s);
    dp_set_bits(s, OBJ_ATTR, 0x10u);
    enemy_remember_palette(s, 0x37u);
    if (mmx_dp_r8(s, OBJ_PARAM) != 0u) {
        dp_set_bits(s, OBJ_ATTR, 0x40u);
    }
    if (mmx_dp_r8(s, OBJ_PARAM) != 0x02u) {
        enemy_tombot_hive_spawn_effect_smoke_emitter_low(s);
    }
    mmx_dp_w8(s, OBJ_HP, 0x06u);
    mmx_dp_w8(s, 0x26u, 0x04u);
    mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x04u);
    mmx_dp_w16(s, 0x33u, 0x003Cu);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD1ACu);
    enemy_anim_start(s, 0x00u);
}

void enemy_tombot_hive_state_wait_spawn(MmxState *s) {
    if (enemy_tombot_hive_too_many(enemy_count_type(s, 0x3Au), 0x04u) || !enemy_timer16_done(s, 0x33u)) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w16(s, 0x33u, 0x0080u);
    mmx_dp_w8(s, OBJ_STATE, 0x04u);
    mmx_dp_w8(s, 0x35u, 0x10u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD1B1u);
    enemy_anim_start(s, 0x01u);
}

void enemy_tombot_hive_state_open_anim(MmxState *s) {
    enemy_tombot_hive_wait_anim(s, 0x06u);
}

void enemy_tombot_hive_state_open_wait(MmxState *s) {
    if (enemy_timer16_done(s, 0x33u)) {
        enemy_tombot_hive_start_close(s);
        return;
    }
    uint8_t count = enemy_count_type(s, 0x3Au);
    uint8_t limit = ((mmx_dp_r8(s, OBJ_PARAM) & 0x02u) != 0u) ? 0x0Cu : 0x04u;
    mmx_wram_w8(s, WRAM_SCRATCH, limit);
    if (enemy_tombot_hive_too_many(count, limit)) {
        enemy_tombot_hive_start_close(s);
        return;
    }
    if (dp_dec8(s, 0x35u) != 0u) {
        return;
    }
    mmx_dp_w8(s, 0x35u, 0x60u);
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = enemy_spawn(s, 0x3Au);
        enemy_place(s, slot, 0x0000u, 0x0017u);
        mmx_wram_w8(s, slot + 0x0Bu, mmx_dp_r8(s, OBJ_PARAM));
    }
}

void enemy_tombot_hive_state_close_anim(MmxState *s) {
    enemy_tombot_hive_wait_anim(s, 0x0Au);
}

void enemy_tombot_hive_state_cooldown(MmxState *s) {
    if (!enemy_timer16_done(s, 0x33u)) {
        object_anim_advance(s);
        return;
    }
    mmx_dp_w16(s, 0x33u, 0x0040u);
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x35u, 0x10u);
    enemy_anim_start(s, 0x00u);
    mmx_dp_w16(s, OBJ_HITBOX, 0xD1ACu);
}

void enemy_tombot_hive_spawn_effect_smoke_emitter_low(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        enemy_tombot_hive_spawn_38(s, 0x001Cu, 0xEFu, 0x00u);
    }
}

void enemy_tombot_hive_spawn_effect_smoke_emitter_mid(MmxState *s) {
    obj_list_1928_find_free(s);
    if (s->z) {
        enemy_tombot_hive_spawn_38(s, 0x0008u, 0xFFu, 0x01u);
    }
}

void enemy_tombot_hive_spawn_debris(MmxState *s) {
    enemy_spawn_debris(s, 6u, 0xD1B6u);
}

void enemy_tombot_hive_update_hitbox(MmxState *s) {
    uint8_t closed = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x01u);
    mmx_dp_w8(s, 0x28u, closed);
    mmx_dp_w16(s, OBJ_HITBOX, (closed != 0u) ? 0xD1ACu : 0xD1B1u);
}
