#include "mmx_routines.h"

static void add_sprite_list_bucket(MmxState *s, uint8_t bucket) {
    uint8_t count = mmx_wram_r8(s, WRAM_SPRITE_LIST_COUNTS + bucket);
    s->c = count >= 0x20u;
    if (!s->c) {
        uint32_t off = WRAM_SPRITE_LISTS + ((uint32_t)bucket * 64u) + ((uint32_t)count * 2u);
        s->a = s->dp;
        mmx_wram_w16(s, off, s->dp);
        mmx_wram_w8(s, WRAM_SPRITE_LIST_COUNTS + bucket, (uint8_t)(count + 1u));
    }
    s->m8 = true;
}

void object_add_sprite_list_0(MmxState *s) {
    add_sprite_list_bucket(s, 0u);
}

void object_add_sprite_list_1(MmxState *s) {
    add_sprite_list_bucket(s, 1u);
}

void object_add_sprite_list_2(MmxState *s) {
    add_sprite_list_bucket(s, 2u);
}

void object_add_sprite_list_3(MmxState *s) {
    add_sprite_list_bucket(s, 3u);
}

void object_add_sprite_list_4(MmxState *s) {
    add_sprite_list_bucket(s, 4u);
}

void object_add_sprite_list_5(MmxState *s) {
    add_sprite_list_bucket(s, 5u);
}

static void mark_visible_and_add(MmxState *s) {
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x81u);
    s->m8 = true;
    s->x8 = true;
    uint8_t idx = mmx_dp_r8(s, OBJ_SPRITE_LIST);
    if (idx & 0x80u) {
        idx = 0x0Au;
    }
    switch (idx) {
        case 0x00u:
            object_add_sprite_list_1(s);
            break;
        case 0x02u:
            object_add_sprite_list_2(s);
            break;
        case 0x04u:
            object_add_sprite_list_3(s);
            break;
        case 0x06u:
            object_add_sprite_list_4(s);
            break;
        case 0x08u:
            object_add_sprite_list_5(s);
            break;
        case 0x0Au:
            object_add_sprite_list_0(s);
            break;
    }
}

void object_test_out_of_range(MmxState *s) {
    uint16_t rx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0040u);
    if (rx >= 0x0180u) {
        s->a = rx;
        s->c = true;
        s->m8 = true;
        return;
    }
    uint16_t ry = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0040u);
    s->a = ry;
    s->c = (ry >= 0x0160u);
    s->m8 = true;
}

void object_update_visibility_wide(MmxState *s) {
    uint16_t rx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0060u);
    if (rx < 0x01C0u) {
        uint16_t ry = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0050u);
        if (ry < 0x0180u) {
            mark_visible_and_add(s);
            return;
        }
    }
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x00u);
    s->m8 = true;
    s->c = true;
}

void object_update_visibility(MmxState *s) {
    uint16_t rx = (uint16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_X) + 0x0020u);
    if (rx < 0x0140u) {
        uint16_t ry = (uint16_t)(mmx_dp_r16(s, OBJ_Y_POS) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y) + 0x0010u);
        if (ry < 0x0100u) {
            mark_visible_and_add(s);
            return;
        }
    }
    mmx_dp_w8(s, OBJ_SCREEN_FLAGS, 0x00u);
    s->m8 = true;
    s->c = true;
}
