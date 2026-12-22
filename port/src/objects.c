#include "mmx_objects.h"

#define PLAYER_PREV_X_ADDR 0x0BCAu
#define PLAYER_PREV_Y_ADDR 0x0BCCu
#define TERRAIN_FROM_PLAYER_LOOP 0x1F1Cu
#define RIDE_ARMOR_SLOT 0x0E18u

#define COUNT_OF(table) (sizeof(table) / sizeof((table)[0]))

typedef void (*SlotUpdate)(MmxState *s);

static void run_type(MmxState *s, const ObjectUpdate *types, size_t count) {
    uint8_t type = mmx_dp_r8(s, OBJ_TYPE);
    uint8_t index = (uint8_t)(type << 1);
    s->a = (uint16_t)((s->a & 0xFF00u) | index);
    s->x = index;
    s->c = (type & 0x80u) != 0u;
    s->z = index == 0u;
    s->n = (index & 0x80u) != 0u;
    s->m8 = true;
    if ((size_t)(index >> 1) < count) {
        types[index >> 1](s);
    }
}

static void clear_drawn_flag(MmxState *s) {
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, (uint8_t)(mmx_dp_r8(s, OBJ_SCREEN_FLAGS) & 0x7Fu));
}

static void save_position(MmxState *s) {
    mmx_dp_w16(s, OBJ_PREV_X, mmx_dp_r16(s, OBJ_X_POS));
    uint16_t y = mmx_dp_r16(s, OBJ_Y_POS);
    mmx_dp_w16(s, OBJ_PREV_Y, y);
    s->a = y;
}

static void enter_slot(MmxState *s, uint16_t slot) {
    s->dp = slot;
    s->a = (uint16_t)((slot & 0xFF00u) | mmx_dp_r8(s, OBJ_ACTIVE));
    s->m8 = true;
    s->x8 = true;
    s->x = (uint16_t)(s->x & 0xFFu);
    s->y = (uint16_t)(s->y & 0xFFu);
}

static bool next_slot(MmxState *s, uint16_t stride, uint16_t end) {
    s->a = (uint16_t)(s->dp + stride);
    s->c = s->a >= end;
    s->z = s->a == end;
    s->n = ((uint16_t)(s->a - end) & 0x8000u) != 0u;
    s->m8 = true;
    s->x8 = true;
    return !s->c;
}

static void update_slots(MmxState *s, uint16_t start, uint16_t end, uint16_t stride, SlotUpdate update) {
    s->a = start;
    do {
        enter_slot(s, s->a);
        if (mmx_dp_r8(s, OBJ_ACTIVE) != 0u) {
            update(s);
        }
    } while (next_slot(s, stride, end));
}

static void update_held_slot(MmxState *s, SlotUpdate update, SlotUpdate show) {
    if (mmx_dp_r8(s, OBJ_ACTIVE) & 0x80u) {
        update(s);
    } else if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) & 0x80u) {
        show(s);
    }
}

static void update_held_slots(MmxState *s, uint16_t start, uint16_t end, uint16_t stride, SlotUpdate update, SlotUpdate show) {
    s->a = start;
    do {
        enter_slot(s, s->a);
        if (mmx_dp_r8(s, OBJ_ACTIVE) != 0u) {
            update_held_slot(s, update, show);
        }
    } while (next_slot(s, stride, end));
}

void ride_armor_update(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_RIDE_ARMOR_EXISTS) != 0u) {
        s->dp = RIDE_ARMOR_SLOT;
        ride_armor_main(s);
    }
}

void ride_armor_update_held(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_RIDE_ARMOR_EXISTS) != 0u) {
        s->dp = RIDE_ARMOR_SLOT;
        if (mmx_dp_r8(s, OBJ_SCREEN_FLAGS) & 0x80u) {
            object_update_visibility(s);
        }
    }
}

static void obj_list_0c38_dispatch(MmxState *s) {
    run_type(s, obj_0c38_types, COUNT_OF(obj_0c38_types));
}

void obj_list_0c38_update(MmxState *s) {
    update_slots(s, 0x0C38u, 0x0C98u, 0x20u, obj_list_0c38_dispatch);
}

void item_dispatch(MmxState *s) {
    clear_drawn_flag(s);
    run_type(s, item_types, COUNT_OF(item_types));
}

void item_dispatch_save_pos(MmxState *s) {
    save_position(s);
    item_dispatch(s);
}

static void item_slots_update(MmxState *s, bool held) {
    s->a = 0x1628u;
    do {
        enter_slot(s, s->a);
        if (mmx_dp_r8(s, OBJ_ACTIVE) != 0u) {
            if (held) {
                update_held_slot(s, item_dispatch, object_update_visibility);
            } else {
                item_dispatch_save_pos(s);
            }
        }
        held = mmx_wram_r8(s, WRAM_OBJ_HOLD_ITEMS) != 0u;
    } while (next_slot(s, 0x30u, 0x1928u));
}

void item_table_update(MmxState *s) {
    item_slots_update(s, false);
}

void item_table_update_held(MmxState *s) {
    item_slots_update(s, true);
}

static void obj_list_1928_dispatch(MmxState *s) {
    clear_drawn_flag(s);
    run_type(s, obj_1928_types, COUNT_OF(obj_1928_types));
}

void obj_list_1928_update(MmxState *s) {
    update_slots(s, 0x1928u, 0x1D08u, 0x20u, obj_list_1928_dispatch);
}

void obj_list_1928_update_held(MmxState *s) {
    update_held_slots(s, 0x1928u, 0x1D08u, 0x20u, obj_list_1928_dispatch, object_update_visibility);
}

static void obj_list_1d08_dispatch(MmxState *s) {
    run_type(s, obj_1d08_types, COUNT_OF(obj_1d08_types));
}

void obj_list_1d08_update(MmxState *s) {
    update_slots(s, 0x1D08u, 0x1E08u, 0x10u, obj_list_1d08_dispatch);
}

static void obj_list_1d08_dispatch_if_kept(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_ACTIVE) & 0x80u) {
        obj_list_1d08_dispatch(s);
    }
}

void obj_list_1d08_update_held(MmxState *s) {
    update_slots(s, 0x1D08u, 0x1E08u, 0x10u, obj_list_1d08_dispatch_if_kept);
}

void player_shot_dispatch(MmxState *s) {
    clear_drawn_flag(s);
    run_type(s, player_shot_types, COUNT_OF(player_shot_types));
}

void player_shot_dispatch_save_pos(MmxState *s) {
    save_position(s);
    player_shot_dispatch(s);
}

void player_shot_table_update(MmxState *s) {
    update_slots(s, 0x1228u, 0x1428u, 0x40u, player_shot_dispatch_save_pos);
}

void player_shot_table_update_held(MmxState *s) {
    update_held_slots(s, 0x1228u, 0x1428u, 0x40u, player_shot_dispatch, object_update_visibility);
}

void obj_list_0c98_dispatch(MmxState *s) {
    clear_drawn_flag(s);
    run_type(s, obj_0c98_types, COUNT_OF(obj_0c98_types));
}

void obj_list_0c98_update(MmxState *s) {
    update_slots(s, 0x0C98u, 0x0E18u, 0x20u, obj_list_0c98_dispatch);
}

void obj_list_0c98_update_held(MmxState *s) {
    update_held_slots(s, 0x0C98u, 0x0E18u, 0x20u, obj_list_0c98_dispatch, object_update_visibility);
}

void enemy_shot_dispatch(MmxState *s) {
    clear_drawn_flag(s);
    run_type(s, enemy_shot_types, COUNT_OF(enemy_shot_types));
}

void enemy_shot_dispatch_save_pos(MmxState *s) {
    save_position(s);
    enemy_shot_dispatch(s);
}

void enemy_shot_table_update(MmxState *s) {
    update_slots(s, 0x1428u, 0x1628u, 0x40u, enemy_shot_dispatch_save_pos);
}

void enemy_shot_table_update_held(MmxState *s) {
    update_held_slots(s, 0x1228u, 0x1628u, 0x40u, enemy_shot_dispatch, object_update_visibility);
}

void enemy_dispatch(MmxState *s) {
    clear_drawn_flag(s);
    run_type(s, enemy_types, COUNT_OF(enemy_types));
}

void enemy_dispatch_save_pos(MmxState *s) {
    save_position(s);
    enemy_dispatch(s);
}

void enemy_table_update(MmxState *s) {
    update_slots(s, 0x0E68u, 0x1228u, 0x40u, enemy_dispatch_save_pos);
}

void enemy_table_update_held(MmxState *s) {
    update_held_slots(s, 0x0E68u, 0x1228u, 0x40u, enemy_dispatch, object_update_visibility_wide);
}

void bg2_scroll_sync_object(MmxState *s) {
    uint16_t anchor = mmx_wram_r16(s, WRAM_BG2_ANCHOR_OBJECT);
    if (anchor != 0u) {
        uint16_t x = (uint16_t)(mmx_wram_r16(s, anchor + 0x12u) + mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) - mmx_wram_r16(s, anchor + OBJ_X_POS));
        mmx_wram_w16(s, WRAM_BG2_CAMERA_X, x);
        uint16_t y = (uint16_t)(mmx_wram_r16(s, anchor + 0x14u) + mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) - mmx_wram_r16(s, anchor + OBJ_Y_POS));
        mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, y);
        mmx_wram_w16(s, WRAM_BG2_ANCHOR_OBJECT, 0x0000u);
    }
    s->m8 = true;
    s->x8 = true;
}

static void update_or_hold(MmxState *s, uint32_t hold, SlotUpdate held, SlotUpdate update) {
    if (mmx_wram_r8(s, hold) != 0u) {
        held(s);
    } else {
        update(s);
    }
}

void objects_update_all(MmxState *s) {
    uint16_t saved_dp = s->dp;
    bool saved_c = s->c;
    bool saved_z = s->z;
    bool saved_v = s->v;
    bool saved_n = s->n;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;

    if (mmx_wram_r8(s, WRAM_OBJ_SKIP_PLAYER) == 0u) {
        mmx_wram_w16(s, PLAYER_PREV_X_ADDR, mmx_wram_r16(s, WRAM_PLAYER_X_POS));
        mmx_wram_w16(s, PLAYER_PREV_Y_ADDR, mmx_wram_r16(s, WRAM_PLAYER_Y_POS));
    }
    s->m8 = true;
    s->x8 = true;
    mmx_wram_w8(s, WRAM_SHOT_FIRED_TYPE, 0x00u);
    update_or_hold(s, WRAM_OBJ_HOLD_ENEMIES, ride_armor_update_held, ride_armor_update);
    player_update(s);
    mmx_wram_w8(s, WRAM_PLAYER_CONTACT_FLAGS, 0x00u);
    update_or_hold(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, player_shot_table_update_held, player_shot_table_update);
    update_or_hold(s, WRAM_OBJ_HOLD_PLAYER_SHOTS, obj_list_0c98_update_held, obj_list_0c98_update);
    update_or_hold(s, WRAM_OBJ_HOLD_ENEMY_SHOTS, enemy_shot_table_update_held, enemy_shot_table_update);
    update_or_hold(s, WRAM_OBJ_HOLD_ITEMS, item_table_update_held, item_table_update);
    update_or_hold(s, WRAM_OBJ_HOLD_ENEMIES, enemy_table_update_held, enemy_table_update);
    mmx_wram_w8(s, TERRAIN_FROM_PLAYER_LOOP, 0x80u);
    if (mmx_wram_r8(s, WRAM_OBJ_SKIP_PLAYER) == 0u) {
        player_collide_terrain(s);
    }
    mmx_wram_w8(s, TERRAIN_FROM_PLAYER_LOOP, 0x00u);
    if (mmx_wram_r8(s, WRAM_OBJ_SKIP_PLAYER) == 0u) {
        camera_update(s);
        bg2_scroll_sync_object(s);
        bg2_scroll_update(s);
    }
    update_or_hold(s, WRAM_OBJ_HOLD_1928, obj_list_1928_update_held, obj_list_1928_update);
    update_or_hold(s, WRAM_OBJ_HOLD_1D08, obj_list_1d08_update_held, obj_list_1d08_update);
    obj_list_0c38_update(s);

    s->dp = saved_dp;
    s->c = saved_c;
    s->z = saved_z;
    s->v = saved_v;
    s->n = saved_n;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}
