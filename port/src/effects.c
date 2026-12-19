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
