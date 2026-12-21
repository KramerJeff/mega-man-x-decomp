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

void enemy_table_clear(MmxState *s) {
    for (uint16_t x = 0x0E68u; x < 0x1228u; x = (uint16_t)(x + 0x0040u)) {
        mmx_wram_w16(s, (uint32_t)(x + OBJ_ACTIVE), 0u);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_SUB_STATE), 0u);
        mmx_wram_w16(s, (uint32_t)(x + 0x27u), 0u);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_SCREEN_FLAGS), 0u);
    }
    s->m8 = true;
    s->x8 = true;
}

void enemy_table_clear_except_48(MmxState *s) {
    for (uint16_t x = 0x0E68u; x < 0x1228u; x = (uint16_t)(x + 0x0040u)) {
        if (mmx_wram_r8(s, (uint32_t)(x + OBJ_TYPE)) != 0x48u) {
            mmx_wram_w16(s, (uint32_t)(x + OBJ_ACTIVE), 0u);
            mmx_wram_w16(s, (uint32_t)(x + OBJ_SUB_STATE), 0u);
            mmx_wram_w16(s, (uint32_t)(x + 0x27u), 0u);
            mmx_wram_w16(s, (uint32_t)(x + OBJ_SCREEN_FLAGS), 0u);
        }
    }
    s->m8 = true;
    s->x8 = true;
}

static void collect_same_type(MmxState *s, uint16_t base, uint16_t stride, uint16_t end) {
    uint16_t y = 0u;
    uint8_t target_type = mmx_dp_r8(s, OBJ_TYPE);
    for (uint16_t x = base; x < end; x = (uint16_t)(x + stride)) {
        if (mmx_wram_r16(s, (uint32_t)(x + OBJ_ACTIVE)) == 0u) {
            continue;
        }
        if (mmx_wram_r8(s, (uint32_t)(x + OBJ_TYPE)) != target_type) {
            continue;
        }
        mmx_wram_w16(s, y, x);
        mmx_wram_w16(s, 0x002Cu, s->dp);
        if (x != s->dp) {
            y = (uint16_t)(y + 2u);
        }
    }
    s->y = y;
    s->m8 = true;
    s->x8 = true;
}

void enemy_table_collect_same_type(MmxState *s) {
    collect_same_type(s, 0x0E68u, 0x0040u, 0x1228u);
}

void enemy_shot_table_collect_same_type(MmxState *s) {
    collect_same_type(s, 0x1428u, 0x0040u, 0x1628u);
}

void object_find_free_found(MmxState *s) {
    s->z = true;
    s->m8 = true;
}

void obj_list_1d08_collect_same_type(MmxState *s) {
    collect_same_type(s, 0x1D08u, 0x0010u, 0x1E08u);
}

void obj_list_1928_collect_same_type(MmxState *s) {
    collect_same_type(s, 0x1928u, 0x0020u, 0x1D08u);
}

void item_table_clear(MmxState *s) {
    for (uint16_t x = 0x1628u; x < 0x1928u; x = (uint16_t)(x + 0x0030u)) {
        mmx_wram_w16(s, (uint32_t)(x + OBJ_ACTIVE), 0u);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_SUB_STATE), 0u);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_SCREEN_FLAGS), 0u);
    }
    s->m8 = true;
    s->x8 = true;
}

void enemy_shot_table_clear(MmxState *s) {
    for (uint16_t x = 0x1428u; x < 0x1628u; x = (uint16_t)(x + 0x0040u)) {
        mmx_wram_w16(s, (uint32_t)(x + OBJ_ACTIVE), 0u);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_SUB_STATE), 0u);
        mmx_wram_w16(s, (uint32_t)(x + OBJ_SCREEN_FLAGS), 0u);
    }
    s->m8 = true;
    s->x8 = true;
}

void player_shots_cancel(MmxState *s) {
    for (uint16_t x = 0x1228u; x < 0x1428u; x = (uint16_t)(x + 0x0040u)) {
        if (mmx_wram_r8(s, (uint32_t)(x + OBJ_TYPE)) != 0x1Bu) {
            mmx_wram_w16(s, (uint32_t)(x + OBJ_ACTIVE), 0u);
            mmx_wram_w16(s, (uint32_t)(x + OBJ_SUB_STATE), 0u);
            mmx_wram_w16(s, (uint32_t)(x + OBJ_SCREEN_FLAGS), 0u);
        }
    }
    for (uint16_t x = 0x0C98u; x < 0x0E18u; x = (uint16_t)(x + 0x0020u)) {
        if (mmx_wram_r8(s, (uint32_t)(x + OBJ_TYPE)) != 0x01u) {
            mmx_wram_w16(s, (uint32_t)(x + OBJ_ACTIVE), 0u);
            mmx_wram_w16(s, (uint32_t)(x + OBJ_SUB_STATE), 0u);
        }
    }
    if (mmx_wram_r8(s, WRAM_PLAYER_WEAPON) == 0x06u) {
        s->x = 0x30u;
        s->y = 0x46u;
        palette_load_set_at(s);
    }
    mmx_wram_w8(s, WRAM_PLAYER_DASH_SHOT_COUNT, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_CHARGE_SHOT_COUNT, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_HADOUKEN_COUNT, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_IMMUNE, 0u);
    mmx_wram_w8(s, WRAM_PLAYER_SHOT_INVULNERABLE, 0u);
    mmx_wram_w8(s, 0x1F31u, 0u);
    s->m8 = true;
    s->x8 = true;
}
