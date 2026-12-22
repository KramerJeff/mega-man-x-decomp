#include <string.h>

#include "mmx_routines.h"

#define PAUSE_MENU 0x1EC8u
#define MENU_STATE 0x01u
#define MENU_SUB_STATE 0x02u
#define MENU_SAVED_X 0x05u
#define MENU_SAVED_Y 0x08u
#define MENU_ROW 0x0Au
#define MENU_NEXT_ROW 0x0Bu
#define MENU_SAVED_LAYERS 0x0Cu
#define MENU_WRAP_ROW 0x0Eu
#define MENU_TRY_ROW 0x0Fu
#define MENU_REFILL_TIMER 0x10u
#define MENU_REFILL_AMOUNT 0x11u
#define MENU_SAVED_COLORS 0x14u
#define MENU_ESCAPE 0x21u

#define ROW_ESCAPE 0x09u
#define ROW_SUB_TANKS 0x0Au
#define PAUSE_PALETTES 0x0100u
#define LOW_RAM_END 0x2000u
#define UNMAPPED_READ 0x1Fu
#define FRAME_FULL 0x2887u
#define FRAME_EMPTY 0x2883u
#define FRAME_END 0x2882u
#define HEALTH_FULL 0x0887u
#define HEALTH_EMPTY 0x0883u
#define SAVED_PALETTE 0x1C000u
#define SAVED_OBJECTS 0x1BB00u
#define SAVED_HDMA 0x1B600u
#define SAVED_TILEMAP 0xA400u

static const uint8_t saved_objects_0c38[] = { 0x0Eu, 0x2Eu, 0x4Eu };

static uint16_t enter_page_zero(MmxState *s) {
    uint16_t dp = s->dp;
    s->dp = 0x0000u;
    return dp;
}

static void load_palette(MmxState *s, uint16_t set) {
    s->x8 = false;
    s->y = set;
    palette_load_set(s);
    s->m8 = true;
    s->x8 = true;
}

static void load_palette_at(MmxState *s, uint8_t color, uint8_t set) {
    s->x = color;
    s->y = set;
    palette_load_set_at(s);
}

static void play_sound(MmxState *s, uint8_t sound) {
    s->a = sound;
    apu_queue_sound_long(s);
}

static void load_graphics(MmxState *s, uint8_t list) {
    s->y = list;
    gfx_list_load_inline(s);
    task_yield(s);
}

static bool weapon_owned(const MmxState *s, uint8_t row) {
    uint8_t slot = (uint8_t)((row - 1u) << 1);
    return (mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 1u + slot) & 0x40u) != 0u;
}

static bool sub_tank_filled(const MmxState *s, uint8_t tank) {
    uint8_t value = mmx_wram_r8(s, WRAM_SUB_TANKS + tank);
    return (value & 0x80u) != 0u && (value & 0x3Fu) != 0u;
}

void pause_menu_state_reset(MmxState *s) {
    s->m8 = true;
    s->x8 = true;
    mmx_wram_w8(s, PAUSE_MENU + MENU_STATE, 0x00u);
    mmx_wram_w8(s, PAUSE_MENU + MENU_SUB_STATE, 0x00u);
}

void pause_weapon_hdma_set(MmxState *s) {
    uint8_t row = (uint8_t)(mmx_dp_r8(s, MENU_ROW) << 1);
    mmx_wram_w16(s, WRAM_HDMA_CHANNEL_TABLE + 3u, mmx_rom_r16(s, s->db, (uint16_t)(0xA03Fu + row)));
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 5u, 0x86u);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 6u, 0x86u);
}

void pause_cursor_other_column(MmxState *s) {
    uint8_t row = mmx_dp_r8(s, MENU_NEXT_ROW);
    if (row < 0x05u) {
        uint8_t wrap = (uint8_t)(row + 5u);
        mmx_dp_w8(s, MENU_WRAP_ROW, wrap);
        uint8_t next = wrap;
        do {
            mmx_dp_w8(s, MENU_TRY_ROW, next);
            if (weapon_owned(s, next)) {
                mmx_dp_w8(s, MENU_NEXT_ROW, next);
                return;
            }
            next--;
            if (next < 0x05u) {
                next = 0x09u;
            }
        } while (next != wrap);
        return;
    }
    if (row < ROW_SUB_TANKS) {
        uint8_t next = (uint8_t)(row - 5u);
        while (next != 0u) {
            mmx_dp_w8(s, MENU_TRY_ROW, next);
            if (weapon_owned(s, next)) {
                break;
            }
            next--;
        }
        mmx_dp_w8(s, MENU_NEXT_ROW, next);
        return;
    }
    if (row == ROW_SUB_TANKS) {
        if (sub_tank_filled(s, 1u)) {
            mmx_dp_w8(s, MENU_NEXT_ROW, 0x0Bu);
        }
    } else if (row == 0x0Cu) {
        mmx_dp_w8(s, MENU_NEXT_ROW, sub_tank_filled(s, 3u) ? 0x0Du : 0x0Bu);
    } else {
        mmx_dp_w8(s, MENU_NEXT_ROW, (uint8_t)(row - 1u));
    }
}

static void cursor_up_weapons(MmxState *s, uint8_t row) {
    while (row != 0u) {
        mmx_dp_w8(s, MENU_TRY_ROW, row);
        if (weapon_owned(s, row)) {
            break;
        }
        row--;
    }
    mmx_dp_w8(s, MENU_NEXT_ROW, row);
}

static void cursor_up_sub_tanks(MmxState *s, uint8_t row) {
    for (;;) {
        mmx_dp_w8(s, MENU_TRY_ROW, row);
        if (row < ROW_SUB_TANKS) {
            cursor_up_weapons(s, 0x04u);
            return;
        }
        if (sub_tank_filled(s, (uint8_t)(row - ROW_SUB_TANKS))) {
            mmx_dp_w8(s, MENU_NEXT_ROW, row);
            return;
        }
        row = (uint8_t)(row - 2u);
    }
}

static void cursor_right_column(MmxState *s, bool down) {
    uint8_t start = mmx_dp_r8(s, MENU_NEXT_ROW);
    uint8_t row = start;
    do {
        if (down) {
            row = row == 0x09u ? 0x05u : (uint8_t)(row + 1u);
        } else {
            row = row == 0x05u ? 0x09u : (uint8_t)(row - 1u);
        }
        mmx_dp_w8(s, MENU_TRY_ROW, row);
        if (row != start && weapon_owned(s, row)) {
            mmx_dp_w8(s, MENU_NEXT_ROW, row);
            return;
        }
    } while (row != start);
}

void pause_cursor_prev(MmxState *s) {
    uint8_t row = mmx_dp_r8(s, MENU_NEXT_ROW);
    if (row == 0x00u) {
        cursor_up_sub_tanks(s, 0x0Cu);
    } else if (row < 0x05u) {
        cursor_up_weapons(s, (uint8_t)(row - 1u));
    } else if (row < ROW_SUB_TANKS) {
        cursor_right_column(s, false);
    } else {
        cursor_up_sub_tanks(s, (uint8_t)(row - 2u));
    }
}

static void cursor_down_sub_tanks(MmxState *s, uint8_t row) {
    for (;;) {
        mmx_dp_w8(s, MENU_TRY_ROW, row);
        if (row >= 0x0Eu) {
            row = 0x00u;
            break;
        }
        if (sub_tank_filled(s, (uint8_t)(row - ROW_SUB_TANKS))) {
            break;
        }
        if (row == 0x0Du) {
            row = sub_tank_filled(s, 2u) ? 0x0Cu : 0x00u;
            break;
        }
        row = (uint8_t)(row + 2u);
    }
    mmx_dp_w8(s, MENU_NEXT_ROW, row);
}

void pause_cursor_next(MmxState *s) {
    uint8_t row = mmx_dp_r8(s, MENU_NEXT_ROW);
    if (row >= ROW_SUB_TANKS) {
        cursor_down_sub_tanks(s, (uint8_t)(row + 2u));
        return;
    }
    if (row >= 0x05u) {
        cursor_right_column(s, true);
        return;
    }
    for (row++; row < 0x05u; row++) {
        mmx_dp_w8(s, MENU_TRY_ROW, row);
        if (weapon_owned(s, row)) {
            mmx_dp_w8(s, MENU_NEXT_ROW, row);
            return;
        }
    }
    cursor_down_sub_tanks(s, ROW_SUB_TANKS);
}

static void pause_armor_part_update(MmxState *s) {
    if (mmx_dp_r8(s, OBJ_STATE) == 0u) {
        mmx_dp_w8(s, OBJ_STATE, 0x01u);
        mmx_dp_w16(s, OBJ_X_POS, 0x0080u);
        mmx_dp_w16(s, OBJ_Y_POS, 0x00A0u);
        mmx_dp_w8(s, OBJ_ANIM, mmx_rom_r8(s, s->db, (uint16_t)(0xA03Au + mmx_dp_r8(s, OBJ_PARAM))));
        mmx_dp_w8(s, OBJ_ATTR, 0x33u);
        mmx_dp_w8(s, OBJ_TILE_BASE, 0x00u);
        mmx_dp_w8(s, OBJ_SPRITE_LIST, 0x00u);
        s->a = 0x0022u;
        object_anim_start(s);
    }
    object_update_visibility(s);
}

void pause_armor_parts_show(MmxState *s) {
    static const struct {
        uint16_t slot;
        uint8_t flag;
        uint8_t part;
    } parts[] = { { 0x1928u, 0x08u, 0x04u }, { 0x1948u, 0x04u, 0x03u }, { 0x1968u, 0x02u, 0x02u } };
    uint16_t saved_dp = s->dp;
    s->m8 = true;
    s->x8 = true;
    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
        if (mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & parts[i].flag) {
            s->dp = parts[i].slot;
            mmx_dp_w8(s, OBJ_PARAM, parts[i].part);
            pause_armor_part_update(s);
        }
    }
    s->dp = 0x1988u;
    mmx_dp_w8(s, OBJ_PARAM, (uint8_t)(mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x01u));
    pause_armor_part_update(s);
    s->dp = saved_dp;
}

void pause_menu_can_escape_stage(MmxState *s) {
    uint8_t level = mmx_wram_r8(s, WRAM_LEVEL_ID);
    if (level != 0u && level < 0x09u && weapon_owned(s, level)) {
        s->z = false;
        return;
    }
    play_sound(s, 0x74u);
    s->z = true;
}

void pause_menu_save_hdma(MmxState *s) {
    memcpy(&s->wram[SAVED_HDMA], &s->wram[WRAM_HDMA_CHANNEL_TABLE], 0x31u);
    for (uint32_t channel = 0; channel < 7u; channel++) {
        mmx_wram_w16(s, WRAM_HDMA_CHANNEL_TABLE + channel * 7u, 0x0000u);
    }
    mmx_reg_w8(s, HW_HDMAEN, 0x00u);
}

void pause_menu_restore_hdma(MmxState *s) {
    memcpy(&s->wram[WRAM_HDMA_CHANNEL_TABLE], &s->wram[SAVED_HDMA], 0x31u);
}

void pause_menu_save_ppu_state(MmxState *s) {
    mmx_dp_w8(s, MENU_SAVED_LAYERS, mmx_wram_r8(s, WRAM_MAIN_SCREEN_LAYERS));
    mmx_dp_w8(s, MENU_SAVED_LAYERS + 1u, mmx_wram_r8(s, WRAM_SUB_SCREEN_LAYERS));
    for (uint8_t i = 0u; i < 5u; i++) {
        mmx_dp_w8(s, (uint8_t)(MENU_SAVED_COLORS + i), mmx_wram_r8(s, WRAM_CGWSEL_SHADOW + i));
    }
    mmx_dp_w8(s, MENU_SAVED_COLORS + 5u, mmx_wram_r8(s, WRAM_NMI_FRAME_MODE));
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x13u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
    mmx_reg_w8(s, HW_BGMODE, 0x09u);
    mmx_wram_w8(s, WRAM_COLDATA_RED, 0x08u);
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0x08u);
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0x08u);
    mmx_wram_w8(s, WRAM_NMI_FRAME_MODE, 0x00u);
    mmx_reg_w8(s, HW_TMW, 0x00u);
    mmx_reg_w8(s, HW_TSW, 0x00u);
    mmx_reg_w8(s, HW_W12SEL, 0x00u);
    mmx_reg_w8(s, HW_W34SEL, 0x00u);
    mmx_reg_w8(s, HW_WOBJSEL, 0x20u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x20u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x81u);
    mmx_wram_w8(s, 0x1EDBu, mmx_wram_r8(s, 0x0BB6u));
    mmx_wram_w8(s, 0x0BB6u, 0x00u);
    for (uint32_t i = 0; i < sizeof(saved_objects_0c38); i++) {
        mmx_wram_w8(s, 0x1EE2u + i, mmx_wram_r8(s, WRAM_OBJ_LIST_0C38 + saved_objects_0c38[i]));
        mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + saved_objects_0c38[i], 0x00u);
    }
}

void pause_menu_restore_ppu_state(MmxState *s) {
    mmx_reg_w8(s, HW_W12SEL, mmx_wram_r8(s, WRAM_W12SEL_SHADOW));
    mmx_reg_w8(s, HW_W34SEL, mmx_wram_r8(s, WRAM_W34SEL_SHADOW));
    mmx_reg_w8(s, HW_WOBJSEL, mmx_wram_r8(s, 0x00C8u));
    mmx_reg_w8(s, HW_TMW, mmx_wram_r8(s, WRAM_TMW_SHADOW));
    mmx_reg_w8(s, HW_TSW, mmx_wram_r8(s, WRAM_TSW_SHADOW));
    mmx_reg_w8(s, HW_BGMODE, mmx_wram_r8(s, WRAM_BGMODE_SHADOW));
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, mmx_dp_r8(s, MENU_SAVED_LAYERS));
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, mmx_dp_r8(s, MENU_SAVED_LAYERS + 1u));
    for (uint8_t i = 0u; i < 5u; i++) {
        mmx_wram_w8(s, WRAM_CGWSEL_SHADOW + i, mmx_dp_r8(s, (uint8_t)(MENU_SAVED_COLORS + i)));
    }
    mmx_wram_w8(s, WRAM_NMI_FRAME_MODE, mmx_dp_r8(s, MENU_SAVED_COLORS + 5u));
    mmx_wram_w8(s, 0x0BB6u, mmx_wram_r8(s, 0x1EDBu));
    for (uint32_t i = 0; i < sizeof(saved_objects_0c38); i++) {
        mmx_wram_w8(s, WRAM_OBJ_LIST_0C38 + saved_objects_0c38[i], mmx_wram_r8(s, 0x1EE2u + i));
    }
}

static void vram_tile(MmxState *s, uint16_t addr, uint16_t tile) {
    mmx_reg_w16(s, HW_VMADDL, addr);
    mmx_reg_w16(s, HW_VMDATAL, tile);
}

static uint16_t weapon_bar_address(const MmxState *s, uint8_t slot) {
    return mmx_rom_r16(s, s->db, (uint16_t)(0xA0F3u + slot));
}

void pause_menu_draw_weapon_bars(MmxState *s) {
    mmx_reg_w8(s, HW_VMAIN, 0x80u);
    for (int slot = 0x10; slot >= 0; slot -= 2) {
        uint16_t bar = weapon_bar_address(s, (uint8_t)slot);
        mmx_reg_w16(s, HW_VMADDL, bar);
        uint8_t energy = mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 1u + (uint32_t)slot);
        if ((energy & 0x40u) == 0u) {
            continue;
        }
        energy &= 0x1Fu;
        energy = energy < 0x1Du ? energy : 0x1Cu;
        uint8_t full = (uint8_t)(energy >> 2);
        uint8_t part = (uint8_t)(energy & 0x03u);
        uint8_t left = (uint8_t)(7u - full);
        mmx_dp_w8(s, 0x00u, energy);
        if (full != 0u) {
            mmx_dp_w8(s, 0x04u, full);
        }
        for (uint8_t i = 0u; i < full; i++) {
            mmx_reg_w16(s, HW_VMDATAL, FRAME_FULL);
        }
        if (part != 0u) {
            left--;
            mmx_dp_w16(s, 0x00u, part);
            mmx_reg_w16(s, HW_VMDATAL, (uint16_t)(FRAME_EMPTY + part));
        }
        mmx_dp_w8(s, 0x02u, left);
        for (uint8_t i = 0u; i < left; i++) {
            mmx_reg_w16(s, HW_VMDATAL, FRAME_EMPTY);
        }
        vram_tile(s, (uint16_t)(bar - 1u), FRAME_END);
        vram_tile(s, (uint16_t)(bar + 7u), FRAME_END | 0x4000u);
    }
}

static void upload_tiles(MmxState *s, uint8_t bank, uint16_t source, uint16_t size, uint16_t vram) {
    mmx_reg_w8(s, HW_A1B0, bank);
    mmx_reg_w8(s, HW_BBAD0, 0x18u);
    mmx_reg_w16(s, HW_A1T0L, source);
    mmx_reg_w16(s, HW_DAS0L, size);
    mmx_reg_w16(s, HW_VMADDL, vram);
    mmx_reg_w8(s, HW_MDMAEN, 0x01u);
}

static void draw_tile_pair(MmxState *s, uint16_t addr, uint16_t tile) {
    vram_tile(s, addr, tile);
    mmx_reg_w16(s, HW_VMDATAL, (uint16_t)(tile + 1u));
}

void tilemap_patch_upload(MmxState *s) {
    mmx_reg_w8(s, HW_VMAIN, 0x80u);
    mmx_reg_w8(s, HW_DMAP0, 0x01u);
    upload_tiles(s, 0x85u, 0x8000u, 0x0010u, 0x50A7u);
    upload_tiles(s, 0x85u, 0x8010u, 0x0012u, 0x50C6u);
    for (int slot = 0x10; slot >= 0; slot -= 2) {
        if ((mmx_wram_r8(s, WRAM_WEAPON_ENERGY + 1u + (uint32_t)slot) & 0x40u) == 0u) {
            continue;
        }
        uint16_t bar = weapon_bar_address(s, (uint8_t)slot);
        uint8_t icon = mmx_rom_r8(s, s->db, (uint16_t)(0xA10Du + (slot >> 1)));
        draw_tile_pair(s, (uint16_t)(bar - 0x23u), (uint16_t)(0x1400u | icon));
        draw_tile_pair(s, (uint16_t)(bar - 3u), (uint16_t)(0x1410u + icon));
        uint16_t record = mmx_rom_r16(s, s->db, (uint16_t)(0xA116u + slot));
        upload_tiles(s, 0x86u, mmx_rom_r16(s, s->db, (uint16_t)(record + 2u)),
            mmx_rom_r8(s, s->db, (uint16_t)(record + 4u)), mmx_rom_r16(s, s->db, record));
    }
    draw_tile_pair(s, 0x50A4u, 0x14A0u);
    draw_tile_pair(s, 0x50C4u, 0x14B0u);
}

void pause_menu_draw_lives(MmxState *s) {
    uint8_t digit = (uint8_t)(0xE0u + mmx_wram_r8(s, WRAM_LIVES));
    mmx_reg_w8(s, HW_VMAIN, 0x80u);
    vram_tile(s, 0x5AD9u, (uint16_t)(0x0800u | digit));
    vram_tile(s, 0x5AF9u, (uint16_t)(0x0800u | (digit + 0x10u)));
}

static void queue_health_tile(MmxState *s, uint8_t *at, uint16_t tile) {
    mmx_wram_w16(s, WRAM_VRAM_INLINE_QUEUE + *at, tile);
    *at = (uint8_t)(*at + 2u);
}

void pause_draw_health_bar(MmxState *s) {
    uint8_t max = mmx_wram_r8(s, WRAM_MAX_HEALTH);
    uint8_t health = mmx_wram_r8(s, WRAM_PLAYER_HEALTH);
    uint8_t half = (uint8_t)((max >> 1) & 0x01u);
    uint8_t cells = (uint8_t)(max >> 2);
    uint8_t part = (uint8_t)(health & 0x03u);
    uint8_t full = (uint8_t)((health & 0x7Fu) >> 2);
    uint8_t missing = (uint8_t)(cells - full);
    uint8_t empty = (uint8_t)(part != 0u && missing != 0u ? missing - 1u : missing);
    uint8_t size = (uint8_t)((cells + 1u) << 1);
    uint8_t at = mmx_wram_r8(s, WRAM_VRAM_INLINE_QUEUE_SIZE);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + at, 0x80u);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + 3u + at, (uint8_t)(size + 2u));
    mmx_wram_w16(s, WRAM_VRAM_INLINE_QUEUE + 1u + at, 0x5B0Bu);
    at = (uint8_t)(at + 4u);
    queue_health_tile(s, &at, 0x0882u);
    for (uint8_t i = 0u; i < full; i++) {
        queue_health_tile(s, &at, HEALTH_FULL);
    }
    uint16_t left = (uint16_t)(size - full * 2u);
    if (part == 0u || half == 0u || (left & 0xFFu) != 0x02u) {
        if (part != 0u) {
            queue_health_tile(s, &at, (uint16_t)(HEALTH_EMPTY + part));
            left = (uint16_t)(left - 2u);
        }
        for (; empty != 0u; empty--) {
            queue_health_tile(s, &at, HEALTH_EMPTY);
            left = (uint16_t)(left - 2u);
        }
    }
    uint16_t end = 0x4882u;
    if (half != 0u) {
        end = (uint16_t)(0x0899u + (missing == 0u ? part : 0u));
    }
    queue_health_tile(s, &at, end);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE_SIZE, at);
    mmx_wram_w8(s, WRAM_SCRATCH, part);
    mmx_wram_w8(s, WRAM_SCRATCH + 1u, half);
    mmx_wram_w8(s, WRAM_SCRATCH + 2u, cells);
    mmx_wram_w8(s, WRAM_SCRATCH + 3u, 0x00u);
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, 0x0000u);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, empty);
    mmx_wram_w16(s, WRAM_SCRATCH + 8u, left);
    mmx_wram_w8(s, WRAM_SCRATCH + 10u, missing);
}

void vram_inline_queue_tile_pair(MmxState *s) {
    uint8_t at = mmx_wram_r8(s, WRAM_VRAM_INLINE_QUEUE_SIZE);
    uint16_t tile = mmx_wram_r16(s, WRAM_SCRATCH + 4u);
    mmx_wram_w16(s, WRAM_VRAM_INLINE_QUEUE + 4u + at, tile);
    mmx_wram_w16(s, WRAM_VRAM_INLINE_QUEUE + 6u + at, (uint16_t)(tile | 0x4000u));
    mmx_wram_w16(s, WRAM_VRAM_INLINE_QUEUE + 1u + at, mmx_wram_r16(s, WRAM_SCRATCH + 6u));
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + 3u + at, 0x04u);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE + at, 0x80u);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE_SIZE, (uint8_t)(at + 8u));
}

static void queue_tank_half(MmxState *s, uint16_t tile, uint16_t vram) {
    mmx_wram_w16(s, WRAM_SCRATCH + 4u, tile);
    mmx_wram_w16(s, WRAM_SCRATCH + 6u, vram);
    vram_inline_queue_tile_pair(s);
}

void pause_draw_sub_tank(MmxState *s) {
    uint8_t tank = (uint8_t)s->x;
    uint8_t level = (uint8_t)(mmx_wram_r8(s, WRAM_SUB_TANKS + tank) & 0x0Fu);
    level = level < 0x0Fu ? level : 0x0Eu;
    uint16_t vram = mmx_rom_r16(s, s->db, (uint16_t)(0xA105u + (uint8_t)(tank << 1)));
    mmx_wram_w8(s, WRAM_SCRATCH, level);
    queue_tank_half(s, (uint16_t)(0x1889u + (level < 0x06u ? 0u : level - 0x06u)), vram);
    queue_tank_half(s, (uint16_t)(0x1892u + (level < 0x07u ? level : 0x06u)), (uint16_t)(vram + 0x20u));
}

void pause_draw_sub_tanks(MmxState *s) {
    for (uint8_t tank = 0u; tank < 4u && (mmx_wram_r8(s, WRAM_SUB_TANKS + tank) & 0x80u); tank++) {
        s->x = tank;
        pause_draw_sub_tank(s);
    }
}

void pause_menu_compact_sub_tanks(MmxState *s) {
    for (uint8_t tank = (uint8_t)(mmx_dp_r8(s, MENU_ROW) - ROW_SUB_TANKS); tank != 3u; tank++) {
        uint8_t next = mmx_wram_r8(s, WRAM_SUB_TANKS + 1u + tank);
        if ((next & 0x80u) == 0u || (next & 0x0Fu) == 0u) {
            return;
        }
        mmx_wram_w8(s, WRAM_SUB_TANKS + tank, next);
        mmx_wram_w8(s, WRAM_SUB_TANKS + 1u + tank, 0x80u);
    }
}

static void setup_tilemap_copy(MmxState *s, uint8_t port, uint8_t mode) {
    mmx_reg_w8(s, HW_VMAIN, 0x80u);
    mmx_reg_w8(s, HW_BBAD0, port);
    mmx_reg_w8(s, HW_A1B0, 0x7Fu);
    mmx_reg_w8(s, HW_DMAP0, mode);
    mmx_reg_w16(s, HW_A1T0L, SAVED_TILEMAP);
    mmx_reg_w16(s, HW_DAS0L, 0x1000u);
    mmx_reg_w16(s, HW_VMADDL, 0x5800u);
}

void pause_menu_backup_vram_5800(MmxState *s) {
    setup_tilemap_copy(s, 0x39u, 0x81u);
    (void)mmx_reg_r8(s, HW_VMDATAHREAD);
    mmx_reg_w8(s, HW_MDMAEN, 0x01u);
}

void pause_menu_restore_vram_5800(MmxState *s) {
    setup_tilemap_copy(s, 0x18u, 0x01u);
    mmx_reg_w8(s, HW_MDMAEN, 0x01u);
}

void pause_menu_release_held_pickups(MmxState *s) {
    item_table_collect_pickups(s);
    for (uint16_t i = 0u; i < s->y; i = (uint16_t)(i + 2u)) {
        mmx_wram_w8(s, mmx_wram_r16(s, i) + 0x28u, 0x00u);
    }
}

void pause_menu_apply_weapon(MmxState *s) {
    uint8_t row = mmx_dp_r8(s, MENU_ROW);
    if ((mmx_wram_r8(s, WRAM_PLAYER_WEAPON) >> 1) != row) {
        pause_menu_release_held_pickups(s);
        if (row < ROW_ESCAPE) {
            uint8_t weapon = (uint8_t)(row << 1);
            mmx_wram_w8(s, WRAM_PLAYER_WEAPON, weapon);
            if (weapon != 0u) {
                s->y = (uint16_t)(weapon + 0x3Eu);
                vram_dma_list_queue_long(s);
            }
            load_palette_at(s, 0x30u, (uint8_t)(weapon + 0x40u));
            player_shots_cancel(s);
            mmx_wram_w8(s, WRAM_PLAYER_SHOT_LIMIT, mmx_rom_r8(s, s->db, (uint16_t)(0xBAB8u + row)));
            mmx_wram_w8(s, WRAM_PLAYER_SHOT_COUNT, 0x00u);
            mmx_wram_w8(s, WRAM_PLAYER_DASH_SHOT_COUNT, 0x00u);
            mmx_wram_w8(s, WRAM_PAUSE_REQUEST, (uint8_t)(mmx_wram_r8(s, WRAM_PAUSE_REQUEST) | 0x40u));
        }
    }
    load_palette(s, (uint16_t)(PAUSE_PALETTES + mmx_wram_r8(s, WRAM_PLAYER_WEAPON)));
}

void pause_menu_load_screen(MmxState *s) {
    uint16_t saved_dp = enter_page_zero(s);
    mmx_reg_w8(s, HW_INIDISP, 0x80u);
    pause_menu_backup_vram_5800(s);
    mmx_dp_w8(s, WRAM_VRAM_CLEAR_MASK, (uint8_t)(mmx_dp_r8(s, WRAM_VRAM_CLEAR_MASK) | 0x03u));
    mmx_dp_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x00u);
    task_yield(s);
    load_graphics(s, 0x48u);
    load_graphics(s, 0x52u);
    uint16_t list = mmx_rom_r16(s, s->db, (uint16_t)(0xF56Fu + 4u + mmx_wram_r8(s, WRAM_LEVEL_ID) * 2u));
    mmx_dp_w16(s, 0x10u, list);
    mmx_dp_w8(s, WRAM_DECOMPRESS_SET, mmx_rom_r8(s, s->db, list));
    mmx_dp_w16(s, WRAM_DECOMPRESS_DEST, 0x0000u);
    decompress_task_start(s);
    load_palette(s, 0x00F8u);
    load_palette(s, (uint16_t)(PAUSE_PALETTES + mmx_wram_r8(s, WRAM_PLAYER_WEAPON)));
    task_yield(s);
    mmx_reg_w8(s, HW_INIDISP, 0x80u);
    pause_draw_sub_tanks(s);
    pause_menu_draw_weapon_bars(s);
    tilemap_patch_upload(s);
    pause_menu_draw_lives(s);
    task_yield(s);
    pause_draw_health_bar(s);
    s->dp = saved_dp;
}

static void wait_until_clear(MmxState *s, uint32_t flag) {
    do {
        task_yield(s);
    } while (mmx_wram_r8(s, flag) != 0u);
}

void pause_menu_restore_stage(MmxState *s) {
    uint16_t saved_dp = enter_page_zero(s);
    mmx_reg_w8(s, HW_INIDISP, 0x80u);
    pause_menu_restore_vram_5800(s);
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x00u);
    task_yield(s);
    bg1_draw_screen(s);
    wait_until_clear(s, WRAM_DECOMPRESS_BUSY);
    s->y = 0x0000u;
    vram_dma_list_queue(s);
    task_yield(s);
    load_palette(s, (uint8_t)(mmx_wram_r8(s, WRAM_LEVEL_ID) * 2u + 0x60u));
    stage_gfx_load_task_start(s);
    wait_until_clear(s, WRAM_TASK_STATE + 0x10u);
    stage_vram_upload_task_start(s);
    wait_until_clear(s, WRAM_TASK_STATE + 0x20u);
    memcpy(&s->wram[WRAM_PALETTE_BUFFER], &s->wram[SAVED_PALETTE], 0x100u);
    load_palette_at(s, 0x10u, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_WEAPON) + 0x40u));
    load_palette_at(s, 0x20u, 0x1Cu);
    load_palette(s, 0x00A0u);
    s->dp = saved_dp;
}

void pause_menu_state_setup(MmxState *s) {
    memcpy(&s->wram[SAVED_PALETTE], &s->wram[WRAM_PALETTE_BUFFER], 0x100u);
    mmx_dp_w16(s, MENU_ESCAPE, 0x0000u);
    memset(&s->wram[WRAM_CAMERA_X], 0, 8u);
    mmx_dp_w16(s, MENU_SAVED_X, mmx_wram_r16(s, WRAM_OBJ_CAMERA_X));
    mmx_dp_w16(s, MENU_SAVED_Y, mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, 0x0000u);
    pause_menu_save_hdma(s);
    pause_menu_save_ppu_state(s);
    mmx_wram_w8(s, 0x1F11u, 0x04u);
    mmx_wram_w8(s, 0x1F12u, 0x04u);
    mmx_wram_w8(s, 0x1F10u, 0x06u);
    pause_menu_load_screen(s);
    mmx_dp_w8(s, MENU_ROW, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_WEAPON) >> 1));
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE, (uint8_t)(mmx_wram_r8(s, WRAM_HDMA_CHANNEL_TABLE) + 1u));
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 1u, 0x01u);
    mmx_wram_w8(s, WRAM_HDMA_CHANNEL_TABLE + 2u, 0x26u);
    pause_weapon_hdma_set(s);
    mmx_dp_w8(s, MENU_STATE, 0x02u);
    memcpy(&s->wram[SAVED_OBJECTS], &s->wram[0x1928u], 0xA0u);
    s->y = 0x0014u;
    vram_dma_list_queue_long(s);
    for (uint32_t slot = 0x1928u; slot < 0x19A8u; slot += 0x20u) {
        mmx_wram_w8(s, slot + OBJ_STATE, 0x00u);
    }
    pause_armor_parts_show(s);
}

void pause_menu_state_fade_in(MmxState *s) {
    uint16_t saved_dp = enter_page_zero(s);
    s->x = 0x0001u;
    s->y = 0x0002u;
    fade_in_steps(s);
    s->dp = saved_dp;
    mmx_dp_w8(s, MENU_STATE, 0x04u);
    pause_armor_parts_show(s);
}

static void start_refill(MmxState *s, uint8_t health) {
    uint32_t address = WRAM_SUB_TANKS + (uint8_t)(health - ROW_SUB_TANKS);
    uint8_t tank = address < LOW_RAM_END ? mmx_wram_r8(s, address) : UNMAPPED_READ;
    bool nearly_full = (tank & 0x0Fu) >= 0x0Eu;
    mmx_dp_w8(s, MENU_SUB_STATE, 0x02u);
    mmx_dp_w8(s, MENU_REFILL_TIMER, 0x04u);
    mmx_dp_w8(s, MENU_REFILL_AMOUNT, nearly_full ? 0x02u : 0x01u);
}

static void move_cursor(MmxState *s) {
    uint8_t pressed = mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 5u);
    uint8_t row = mmx_dp_r8(s, MENU_ROW);
    mmx_dp_w8(s, MENU_NEXT_ROW, row);
    if (pressed & 0x03u) {
        pause_cursor_other_column(s);
    }
    if (pressed & 0x08u) {
        pause_cursor_prev(s);
    } else if (pressed & 0x04u) {
        pause_cursor_next(s);
    }
    uint8_t next = mmx_dp_r8(s, MENU_NEXT_ROW);
    if (next == row) {
        return;
    }
    mmx_dp_w8(s, MENU_ROW, next);
    if (next < ROW_ESCAPE) {
        load_palette(s, (uint16_t)(PAUSE_PALETTES + next * 2u));
    }
    play_sound(s, 0x2Cu);
}

void pause_menu_handle_input(MmxState *s) {
    move_cursor(s);
    pause_weapon_hdma_set(s);
    uint8_t pressed = mmx_wram_r8(s, WRAM_PLAYER_PAD_DATA + 5u);
    uint8_t row = mmx_dp_r8(s, MENU_ROW);
    uint8_t health = (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu);
    if ((pressed & 0x40u) && row >= ROW_SUB_TANKS && health != mmx_wram_r8(s, WRAM_MAX_HEALTH)) {
        start_refill(s, health);
        return;
    }
    if ((pressed & 0x10u) == 0u) {
        return;
    }
    if (row == ROW_ESCAPE) {
        pause_menu_can_escape_stage(s);
        if (s->z) {
            return;
        }
        mmx_dp_w8(s, MENU_ESCAPE, (uint8_t)(mmx_dp_r8(s, MENU_ESCAPE) + 1u));
        play_sound(s, 0x2Du);
        uint16_t saved_dp = enter_page_zero(s);
        s->a = 0x003Cu;
        task_sleep(s);
        s->dp = saved_dp;
    }
    mmx_dp_w8(s, MENU_STATE, (uint8_t)(mmx_dp_r8(s, MENU_STATE) + 2u));
}

void pause_menu_sub_select(MmxState *s) {
    s->m8 = true;
    s->x8 = true;
    pause_menu_handle_input(s);
}

void pause_menu_sub_use_sub_tank(MmxState *s) {
    uint8_t timer = (uint8_t)(mmx_dp_r8(s, MENU_REFILL_TIMER) - 1u);
    mmx_dp_w8(s, MENU_REFILL_TIMER, timer);
    if (timer != 0u) {
        return;
    }
    mmx_dp_w8(s, MENU_REFILL_TIMER, 0x04u);
    play_sound(s, 0x0Cu);
    uint8_t tank = (uint8_t)(mmx_dp_r8(s, MENU_ROW) - ROW_SUB_TANKS);
    uint8_t health = (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu);
    uint8_t max = mmx_wram_r8(s, WRAM_MAX_HEALTH);
    if (health != max) {
        health = (uint8_t)(health + mmx_dp_r8(s, MENU_REFILL_AMOUNT));
        mmx_wram_w8(s, WRAM_PLAYER_HEALTH, health < max ? health : max);
        pause_draw_health_bar(s);
    }
    uint8_t energy = (uint8_t)(mmx_wram_r8(s, WRAM_SUB_TANKS + tank) - 1u);
    mmx_wram_w8(s, WRAM_SUB_TANKS + tank, energy);
    s->x = tank;
    pause_draw_sub_tank(s);
    if ((energy & 0x0Fu) == 0u) {
        pause_menu_compact_sub_tanks(s);
        pause_draw_sub_tanks(s);
        mmx_dp_w8(s, MENU_SUB_STATE, 0x00u);
        mmx_dp_w8(s, MENU_ROW, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_WEAPON) >> 1));
    }
}

void pause_menu_state_active(MmxState *s) {
    pause_armor_parts_show(s);
    if (mmx_dp_r8(s, MENU_SUB_STATE) == 0x00u) {
        pause_menu_sub_select(s);
    } else {
        pause_menu_sub_use_sub_tank(s);
    }
}

void pause_menu_close(MmxState *s) {
    s->a = 0x00FEu;
    s->y = 0x00FFu;
    apu_queue_command_long(s);
    bool escape = mmx_dp_r8(s, MENU_ESCAPE) != 0u;
    uint16_t saved_dp = enter_page_zero(s);
    if (escape) {
        fade_out(s);
    } else {
        s->x = 0x0001u;
        s->y = 0x0002u;
        fade_out_steps(s);
    }
    s->dp = saved_dp;
    uint16_t camera_x = mmx_dp_r16(s, MENU_SAVED_X);
    uint16_t camera_y = mmx_dp_r16(s, MENU_SAVED_Y);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, camera_x);
    mmx_wram_w16(s, WRAM_CAMERA_X, camera_x);
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, camera_y);
    mmx_wram_w16(s, WRAM_CAMERA_Y, camera_y);
    mmx_wram_w16(s, WRAM_BG2_HSCROLL, mmx_wram_r16(s, WRAM_BG2_CAMERA_X));
    mmx_wram_w16(s, WRAM_BG2_VSCROLL, mmx_wram_r16(s, WRAM_BG2_CAMERA_Y));
    mmx_wram_w8(s, 0x1F11u, 0x04u);
    mmx_wram_w8(s, 0x1F12u, 0x04u);
    s->dp = 0x0000u;
    oam_build(s);
    s->dp = saved_dp;
    mmx_wram_w8(s, 0x1F11u, 0x00u);
    mmx_wram_w8(s, 0x1F12u, 0x00u);
    mmx_wram_w8(s, 0x1F10u, 0x00u);
    pause_menu_restore_stage(s);
    mmx_wram_w8(s, WRAM_PAUSE_REQUEST, (uint8_t)(mmx_dp_r8(s, MENU_ESCAPE) | 0x80u));
    mmx_dp_w8(s, MENU_STATE, 0x00u);
    mmx_dp_w8(s, MENU_SUB_STATE, 0x00u);
    pause_menu_restore_hdma(s);
    pause_menu_restore_ppu_state(s);
    pause_menu_apply_weapon(s);
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) | 0x01u));
    memcpy(&s->wram[0x1928u], &s->wram[SAVED_OBJECTS], 0xA0u);
}

void pause_menu_frame(MmxState *s) {
    uint16_t saved_dp = s->dp;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    s->m8 = true;
    s->x8 = true;
    s->dp = PAUSE_MENU;
    switch (mmx_dp_r8(s, MENU_STATE)) {
        case 0x00u: pause_menu_state_setup(s); break;
        case 0x02u: pause_menu_state_fade_in(s); break;
        case 0x04u: pause_menu_state_active(s); break;
        case 0x06u: pause_menu_close(s); break;
        default: break;
    }
    s->dp = saved_dp;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
    oam_build(s);
}
