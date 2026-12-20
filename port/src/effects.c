#include "mmx_routines.h"

void obj_1928_type_02_spawn_at(MmxState *s) {
    uint16_t saved_x = s->x;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    bool saved_z = s->z;
    bool saved_n = s->n;
    bool saved_c = s->c;

    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        uint8_t cnt = (uint8_t)(mmx_wram_r8(s, WRAM_COPY_CHECK_SPAWN_COUNT) - 1u);
        if (cnt & 0x80u) {
            cnt = 0u;
        }
        mmx_wram_w8(s, WRAM_COPY_CHECK_SPAWN_COUNT, cnt);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x02u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ANIM), mmx_wram_r8(s, WRAM_SCRATCH + 4u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), mmx_wram_r8(s, WRAM_SCRATCH + 5u));
        mmx_wram_w8(s, (uint32_t)(slot + 0x18u), 0x00u);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_wram_r16(s, WRAM_SCRATCH + 0u));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_wram_r16(s, WRAM_SCRATCH + 2u));
    }

    s->x = saved_x;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
    s->z = saved_z;
    s->n = saved_n;
    s->c = saved_c;
}

void object_spawn_effect_here(MmxState *s) {
    uint16_t saved_a = s->a;
    s->a = (uint16_t)((s->a & 0xFF00u) | 0x23u);
    apu_queue_sound_at_object_long(s);
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, mmx_dp_r16(s, OBJ_X_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, mmx_dp_r16(s, OBJ_Y_POS));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0508u);
    obj_1928_type_02_spawn_at(s);
    s->a = saved_a;
}

void object_spawn_effect_random(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_FRAME_COUNTER_EFFECTIVE) & mmx_wram_r8(s, WRAM_SCRATCH + 8u)) != 0u) {
        return;
    }
    prng_next(s);
    uint8_t sfx = (uint8_t)((s->a & 0x03u) + 0x93u);
    s->a = (uint16_t)((s->a & 0xFF00u) | sfx);
    apu_queue_sound_at_object_long(s);

    prng_next(s);
    uint16_t rx = (uint16_t)(s->a & mmx_wram_r16(s, WRAM_SCRATCH + 4u));
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, rx);
    uint16_t x = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) + mmx_wram_r16(s, WRAM_SCRATCH + 0u) + rx);
    mmx_wram_w16(s, WRAM_SCRATCH + 0u, x);

    prng_next(s);
    uint16_t ry = (uint16_t)(s->a & mmx_wram_r16(s, WRAM_SCRATCH + 6u));
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, ry);
    uint16_t y = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) + mmx_wram_r16(s, WRAM_SCRATCH + 2u) + ry);
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, y);

    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0508u);
    obj_1928_type_02_spawn_at(s);
}

void shot_spawn_hit_effect(MmxState *s) {
    uint16_t saved_x = s->x;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    bool saved_z = s->z;
    bool saved_n = s->n;
    bool saved_c = s->c;

    obj_list_1928_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_ACTIVE), (uint8_t)(mmx_wram_r8(s, (uint32_t)(slot + OBJ_ACTIVE)) + 1u));
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_TYPE), 0x09u);
        mmx_wram_w8(s, (uint32_t)(slot + OBJ_PARAM), 0x01u);
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_POS), mmx_dp_r16(s, 0x33u));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_Y_POS), mmx_dp_r16(s, 0x35u));
        mmx_wram_w16(s, (uint32_t)(slot + OBJ_X_SPEED), s->dp);
    }

    s->x = saved_x;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
    s->z = saved_z;
    s->n = saved_n;
    s->c = saved_c;
}

static void enemy_drop_spawn_item_with_param(MmxState *s, uint8_t type, uint8_t param) {
    mmx_wram_w8(s, WRAM_SCRATCH, param);
    item_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + OBJ_ACTIVE, (uint8_t)(mmx_wram_r8(s, slot + OBJ_ACTIVE) + 1u));
        mmx_wram_w8(s, slot + OBJ_TYPE, type);
        mmx_wram_w8(s, slot + OBJ_PARAM, mmx_wram_r8(s, WRAM_SCRATCH));
        mmx_wram_w16(s, slot + OBJ_X_POS, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + OBJ_Y_POS, mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->x8 = true;
}

void enemy_drop_item_01_0(MmxState *s) {
    enemy_drop_spawn_item_with_param(s, 0x01u, 0x00u);
}

void enemy_drop_item_01_1(MmxState *s) {
    enemy_drop_spawn_item_with_param(s, 0x01u, 0x01u);
}

void enemy_drop_item_02_0(MmxState *s) {
    enemy_drop_spawn_item_with_param(s, 0x02u, 0x00u);
}

void enemy_drop_item_02_2(MmxState *s) {
    enemy_drop_spawn_item_with_param(s, 0x02u, 0x02u);
}

void enemy_drop_extra_life(MmxState *s) {
    item_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + OBJ_ACTIVE, (uint8_t)(mmx_wram_r8(s, slot + OBJ_ACTIVE) + 1u));
        mmx_wram_w8(s, slot + OBJ_TYPE, 0x04u);
        mmx_wram_w16(s, slot + OBJ_X_POS, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + OBJ_Y_POS, mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->x8 = true;
}

void enemy_drop_extra_life_jump(MmxState *s) {
    enemy_drop_extra_life(s);
}

void enemy_drop_item_05_jump(MmxState *s) {
    item_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + OBJ_ACTIVE, (uint8_t)(mmx_wram_r8(s, slot + OBJ_ACTIVE) + 1u));
        mmx_wram_w8(s, slot + OBJ_TYPE, 0x05u);
        mmx_wram_w8(s, slot + OBJ_PARAM, 0u);
        mmx_wram_w16(s, slot + OBJ_X_POS, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + OBJ_Y_POS, mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->x8 = true;
}

void enemy_drop_nothing(MmxState *s) {
    if (mmx_rom_r8(s, 0x84u, 0xA47Fu) != mmx_rom_r8(s, 0x84u, 0xA3CCu)) {
        mmx_wram_w8(s, WRAM_COPY_CHECK_SPAWN_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_COPY_CHECK_SPAWN_COUNT) + 1u));
    }
}

void enemy_drop_item(MmxState *s) {
    uint8_t x = (uint8_t)(((uint8_t)(s->a & 0xFFu) << 3) - 1u);
    prng_next(s);
    uint8_t r = (uint8_t)(s->a & 0xFFu);
    for (;;) {
        x++;
        uint8_t w = mmx_rom_r8(s, 0x86u, (uint16_t)(0xBB9Fu + x));
        if (r < w) {
            break;
        }
        r = (uint8_t)(r - w);
    }
    switch (x & 0x07u) {
        case 0u: case 7u: enemy_drop_nothing(s); break;
        case 1u: enemy_drop_item_02_2(s); break;
        case 2u: enemy_drop_item_02_0(s); break;
        case 3u: enemy_drop_item_01_1(s); break;
        case 4u: enemy_drop_item_01_0(s); break;
        case 5u: enemy_drop_extra_life_jump(s); break;
        case 6u: enemy_drop_item_05_jump(s); break;
        default: break;
    }
}

void object_spawn_enemy_4a(MmxState *s) {
    enemy_table_find_free(s);
    if (s->z) {
        uint16_t slot = s->x;
        mmx_wram_w8(s, slot + OBJ_ACTIVE, (uint8_t)(mmx_wram_r8(s, slot + OBJ_ACTIVE) + 1u));
        mmx_wram_w8(s, slot + OBJ_TYPE, 0x4Au);
        mmx_wram_w16(s, slot + OBJ_X_POS, mmx_dp_r16(s, OBJ_X_POS));
        mmx_wram_w16(s, slot + OBJ_Y_POS, mmx_dp_r16(s, OBJ_Y_POS));
    }
    s->m8 = true;
    s->x8 = true;
}

void enemy_init_common(MmxState *s) {
    mmx_dp_w8(s, OBJ_STATE, 0x02u);
    mmx_dp_w8(s, 0x28u, 0x03u);
    uint8_t idx = (uint8_t)((uint8_t)(mmx_dp_r8(s, OBJ_TYPE) - 1u) << 1);
    mmx_dp_w8(s, OBJ_ANIM, mmx_rom_r8(s, s->db, (uint16_t)(0xA5E4u + idx)));
    uint8_t gfx = mmx_rom_r8(s, s->db, (uint16_t)(0xA5E5u + idx));
    mmx_dp_w8(s, 0x18u, mmx_wram_r8(s, WRAM_GFX_SET_VRAM + gfx));
    mmx_dp_w8(s, OBJ_ATTR, mmx_wram_r8(s, WRAM_GFX_SET_ATTR + gfx));
    mmx_dp_w8(s, 0x30u, 0x00u);
    mmx_dp_w16(s, OBJ_X_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_Y_SPEED, 0x0000u);
    mmx_dp_w16(s, OBJ_GRAVITY, 0x0000u);
}
