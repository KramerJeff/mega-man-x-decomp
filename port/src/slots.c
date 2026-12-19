#include "mmx_routines.h"

static void find_free_slot(MmxState *s, uint16_t base, uint16_t stride, uint16_t end) {
    s->m8 = false;
    s->x8 = false;
    uint16_t x = base;
    for (;;) {
        uint16_t active = mmx_wram_r16(s, x);
        if (active == 0u) {
            s->x = x;
            s->a = 0u;
            s->m8 = true;
            s->z = true;
            s->n = false;
            return;
        }
        uint32_t next = (uint32_t)x + stride;
        x = (uint16_t)next;
        s->c = (x >= end);
        if (x >= end) {
            s->x = x;
            s->m8 = true;
            s->a = (uint16_t)((s->a & 0xFF00u) | 0x01u);
            s->z = false;
            s->n = false;
            return;
        }
    }
}

void item_table_find_free(MmxState *s) {
    find_free_slot(s, 0x1628u, 0x0030u, 0x1928u);
}

void obj_list_1928_find_free(MmxState *s) {
    find_free_slot(s, 0x1928u, 0x0020u, 0x1D08u);
}

void obj_list_0c98_find_free(MmxState *s) {
    find_free_slot(s, 0x0C98u, 0x0020u, 0x0E18u);
}

void obj_list_1d08_find_free(MmxState *s) {
    find_free_slot(s, 0x1D08u, 0x0010u, 0x1E08u);
}

void enemy_table_find_free(MmxState *s) {
    find_free_slot(s, 0x0E68u, 0x0040u, 0x1228u);
}

void player_shot_table_find_free(MmxState *s) {
    find_free_slot(s, 0x1228u, 0x0040u, 0x1428u);
}

void enemy_shot_table_find_free(MmxState *s) {
    find_free_slot(s, 0x1428u, 0x0040u, 0x1628u);
}

void object_find_free_indexed(MmxState *s) {
    switch (s->x & 0x06u) {
        case 0:
            item_table_find_free(s);
            break;
        case 2:
            obj_list_1928_find_free(s);
            break;
        case 4:
            obj_list_1d08_find_free(s);
            break;
        case 6:
            enemy_table_find_free(s);
            break;
    }
}

void object_delete_keep_record(MmxState *s) {
    mmx_dp_w16(s, OBJ_ACTIVE, 0u);
    mmx_dp_w16(s, OBJ_SUB_STATE, 0u);
    mmx_dp_w16(s, OBJ_SCREEN_FLAGS, 0u);
    s->m8 = true;
}

void object_delete_mark_record(MmxState *s) {
    s->x8 = false;
    uint16_t rec = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    s->x = rec;
    if (rec != 0u) {
        mmx_wram_w8(s, rec, 0x87u);
    }
    object_delete_keep_record(s);
}

void object_delete(MmxState *s) {
    s->x8 = false;
    uint16_t rec = mmx_dp_r16(s, OBJ_SPAWN_FLAG_ADDR);
    s->x = rec;
    if (rec != 0u) {
        mmx_wram_w8(s, rec, 0x00u);
    }
    object_delete_keep_record(s);
}

void object_delete_clear_2c(MmxState *s) {
    mmx_dp_w16(s, OBJ_ACTIVE, 0u);
    mmx_dp_w16(s, OBJ_SUB_STATE, 0u);
    mmx_dp_w16(s, OBJ_SCREEN_FLAGS, 0u);
    mmx_dp_w16(s, 0x2Cu, 0u);
    s->m8 = true;
}
