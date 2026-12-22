#include "mmx_routines.h"

#define VRAM_LOAD_LIMIT 0x20u
#define GFX_SET_VRAM_OFFSETS 0xF1B7u
#define STAGE_GFX_LOADS 0xACEEu
#define STAGE_VRAM_UPLOADS 0xA1D5u
#define GFX_LIST_TABLE 0xF56Fu
#define GFX_SET_RECORDS 0xF6F7u
#define LIST_END 0xFFu
#define UPLOAD_CHUNK 0x0400u
#define WRAM_MIRROR_END 0x2000u

void gfx_set_tables_clear(MmxState *s) {
    for (uint32_t i = 0; i < 0x0400u; i++) {
        mmx_wram_w8(s, WRAM_GFX_SET_DEST + i, 0u);
    }
}

static void create_task_in_slot(MmxState *s, uint8_t slot, uint16_t addr) {
    uint16_t saved_dp = s->dp;
    uint16_t saved_x = s->x;
    s->dp = 0x0000u;
    s->a = addr;
    s->x = slot;
    task_create(s);
    s->dp = saved_dp;
    s->x = saved_x;
}

void decompress_task_start(MmxState *s) {
    create_task_in_slot(s, 0x60u, 0xB25Bu);
    mmx_wram_w8(s, WRAM_DECOMPRESS_BUSY, 1u);
}

void gfx_list_load_task_start(MmxState *s) {
    create_task_in_slot(s, 0x10u, 0xB38Du);
}

void gfx_list_load_task_start_long(MmxState *s) {
    gfx_list_load_task_start(s);
}

static uint8_t read_source(MmxState *s, uint16_t *addr) {
    uint8_t bank = mmx_dp_r8(s, 0xF7u);
    uint8_t value = mmx_rom_r8(s, bank, *addr);
    *addr = (uint16_t)(*addr + 1u);
    if (*addr == 0u) {
        *addr = 0x8000u;
        mmx_dp_w8(s, 0xF7u, (uint8_t)(bank + 1u));
    }
    return value;
}

void decompress_task(MmxState *s) {
    s->dp = 0x0000u;
    uint16_t set = mmx_dp_r8(s, WRAM_DECOMPRESS_SET);
    mmx_dp_w16(s, WRAM_SCRATCH, set);
    uint16_t record = (uint16_t)(GFX_SET_RECORDS + set * 5u);
    uint16_t dest = mmx_dp_r16(s, WRAM_DECOMPRESS_DEST);
    mmx_wram_w16(s, WRAM_GFX_SET_DEST + set * 2u, dest);
    mmx_dp_w16(s, 0xFAu, (uint16_t)((uint16_t)(mmx_rom_r16(s, s->db, record) + 7u) >> 3));
    mmx_dp_w16(s, 0xF5u, 0u);
    mmx_dp_w8(s, 0xF7u, mmx_rom_r8(s, s->db, (uint16_t)(record + 4u)));
    uint16_t source = mmx_rom_r16(s, s->db, (uint16_t)(record + 2u));
    s->m8 = true;
    s->x8 = false;
    uint16_t groups;
    do {
        mmx_dp_w8(s, 0x00u, read_source(s, &source));
        mmx_dp_w8(s, 0x01u, read_source(s, &source));
        for (uint8_t left = 8u; left != 0u; left--) {
            uint8_t control = mmx_dp_r8(s, 0x00u);
            mmx_dp_w8(s, 0x00u, (uint8_t)(control << 1));
            uint8_t value = (control & 0x80u) ? read_source(s, &source) : mmx_dp_r8(s, 0x01u);
            mmx_wram_w8(s, 0x10000u + dest, value);
            dest = (uint16_t)(dest + 1u);
        }
        mmx_dp_w8(s, 0x02u, 0u);
        if ((mmx_dp_r8(s, 0xFAu) & 0x1Fu) == 0u) {
            uint8_t saved_db = s->db;
            task_yield_if_frame_over(s);
            s->db = saved_db;
        }
        groups = (uint16_t)(mmx_dp_r16(s, 0xFAu) - 1u);
        mmx_dp_w16(s, 0xFAu, groups);
    } while (groups != 0u);
    if (dest >= 0x8000u) {
        for (;;) {
        }
    }
    mmx_dp_w16(s, WRAM_DECOMPRESS_DEST, dest);
    mmx_dp_w8(s, WRAM_DECOMPRESS_BUSY, 0u);
    task_exit(s);
}

void gfx_set_queue_vram(MmxState *s) {
    uint16_t saved_x = s->x;
    uint16_t saved_y = s->y;
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    s->m8 = true;
    uint16_t set = mmx_dp_r8(s, WRAM_DECOMPRESS_SET);
    mmx_dp_w16(s, 0xEDu, mmx_wram_r16(s, WRAM_GFX_SET_DEST + set * 2u));
    uint16_t y = (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(GFX_SET_VRAM_OFFSETS + set * 2u)) + GFX_SET_VRAM_OFFSETS);
    uint16_t x = mmx_dp_r8(s, WRAM_VRAM_QUEUE_SIZE);
    mmx_dp_w16(s, 0xEFu, 0u);
    bool more = mmx_rom_r8(s, s->db, y) != 0u;
    while (more) {
        while (mmx_wram_r8(s, WRAM_VRAM_DMA_LOAD) >= VRAM_LOAD_LIMIT) {
            task_yield(s);
            x = mmx_dp_r8(s, WRAM_VRAM_QUEUE_SIZE);
        }
        if (mmx_rom_r8(s, s->db, y) == LIST_END) {
            do {
                task_yield(s);
            } while (mmx_wram_r8(s, WRAM_VRAM_DMA_LOAD) >= VRAM_LOAD_LIMIT);
            x = mmx_dp_r8(s, WRAM_VRAM_QUEUE_SIZE);
            y = (uint16_t)(y + 1u);
        }
        uint8_t size = mmx_rom_r8(s, s->db, y);
        uint8_t vram = mmx_rom_r8(s, s->db, (uint16_t)(y + 1u));
        uint16_t bytes = (uint16_t)(size << 4);
        uint16_t done = mmx_dp_r16(s, 0xEFu);
        uint16_t vram_hi = (uint16_t)((vram & 0x7Fu) + mmx_dp_r8(s, 0x49u));
        mmx_wram_w8(s, WRAM_VRAM_DMA_LOAD, (uint8_t)((size >> 1) + mmx_wram_r8(s, WRAM_VRAM_DMA_LOAD)));
        mmx_dp_w16(s, 0x00u, bytes);
        mmx_dp_w16(s, 0xEFu, (uint16_t)(done + bytes));
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + x, 0x80u);
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + x + 1u, mmx_dp_r8(s, 0x48u));
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + x + 2u, (uint8_t)vram_hi);
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + x + 3u, bytes);
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + x + 5u, (uint16_t)(mmx_dp_r16(s, 0xEDu) + done));
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + x + 7u, 0x7Fu);
        more = (vram & 0x80u) == 0u;
        if (more) {
            x = (uint16_t)(x + 8u);
            y = (uint16_t)(y + 2u);
            mmx_dp_w8(s, WRAM_VRAM_QUEUE_SIZE, (uint8_t)x);
        } else {
            mmx_dp_w8(s, WRAM_VRAM_QUEUE_SIZE, (uint8_t)(x + 8u + (vram_hi >> 8)));
        }
    }
    uint16_t tile = (uint16_t)(mmx_dp_r16(s, 0x48u) >> 4);
    mmx_wram_w8(s, WRAM_GFX_SET_VRAM + mmx_dp_r8(s, WRAM_DECOMPRESS_SET), (uint8_t)tile);
    mmx_dp_w8(s, 0x4Au, (uint8_t)(tile >> 8));
    s->dp = saved_dp;
    s->x = saved_x;
    s->y = saved_y;
}

static void load_gfx_list(MmxState *s, uint8_t list, bool move_dest) {
    s->m8 = false;
    s->x8 = true;
    uint8_t y = 0u;
    uint8_t x = mmx_dp_r8(s, WRAM_VRAM_QUEUE_SIZE);
    for (;;) {
        uint8_t set = mmx_rom_r8(s, s->db, (uint16_t)(mmx_dp_r16(s, list) + y));
        y++;
        if (set == LIST_END) {
            break;
        }
        mmx_dp_w8(s, WRAM_DECOMPRESS_SET, set);
        decompress_task_start(s);
        do {
            task_yield(s);
        } while (mmx_dp_r16(s, WRAM_DECOMPRESS_BUSY) != 0u);
        uint16_t dest = mmx_wram_r16(s, WRAM_GFX_SET_DEST + mmx_dp_r8(s, WRAM_DECOMPRESS_SET) * 2u);
        mmx_dp_w16(s, 0x06u, dest);
        if (move_dest) {
            mmx_dp_w16(s, WRAM_DECOMPRESS_DEST, dest);
        }
        mmx_dp_w16(s, 0x02u, 0u);
        uint16_t vram;
        do {
            uint16_t size = mmx_rom_r16(s, s->db, (uint16_t)(mmx_dp_r16(s, list) + y));
            y = (uint8_t)(y + 2u);
            vram = mmx_rom_r16(s, s->db, (uint16_t)(mmx_dp_r16(s, list) + y));
            y = (uint8_t)(y + 2u);
            mmx_wram_w8(s, WRAM_VRAM_QUEUE + x, 0x80u);
            mmx_wram_w16(s, WRAM_VRAM_QUEUE + x + 1u, (uint16_t)(vram & 0x7FFFu));
            mmx_wram_w16(s, WRAM_VRAM_QUEUE + x + 3u, size);
            mmx_wram_w16(s, WRAM_VRAM_QUEUE + x + 5u, (uint16_t)(mmx_dp_r16(s, 0x06u) + mmx_dp_r16(s, 0x02u)));
            mmx_wram_w8(s, WRAM_VRAM_QUEUE + x + 7u, 0x7Fu);
            mmx_dp_w16(s, 0x04u, vram);
            mmx_dp_w16(s, 0x08u, size);
            mmx_dp_w16(s, 0x02u, (uint16_t)(mmx_dp_r16(s, 0x02u) + size));
            x = (uint8_t)(x + 8u);
        } while ((vram & 0x8000u) == 0u);
    }
    mmx_dp_w8(s, WRAM_VRAM_QUEUE_SIZE, x);
    s->m8 = true;
    s->x = x;
    s->y = y;
}

void gfx_list_load_inline(MmxState *s) {
    mmx_dp_w16(s, WRAM_DECOMPRESS_DEST, 0u);
    mmx_dp_w16(s, 0x10u, mmx_rom_r16(s, s->db, (uint16_t)(GFX_LIST_TABLE + (s->y & 0xFFu))));
    load_gfx_list(s, 0x10u, true);
}

void gfx_list_load_task(MmxState *s) {
    mmx_dp_w16(s, WRAM_DECOMPRESS_DEST, 0u);
    mmx_dp_w16(s, 0xF2u, mmx_rom_r16(s, s->db, (uint16_t)(GFX_LIST_TABLE + mmx_dp_r8(s, 0xF1u))));
    load_gfx_list(s, 0xF2u, false);
    task_exit(s);
}

static uint16_t stage_record(MmxState *s, uint16_t table, uint8_t part) {
    uint16_t part_offset = (uint16_t)(part * 2u);
    mmx_dp_w16(s, WRAM_SCRATCH, part_offset);
    uint16_t list = mmx_rom_r16(s, s->db, (uint16_t)(table + mmx_wram_r8(s, WRAM_LEVEL_ID) * 2u));
    return (uint16_t)(table + mmx_rom_r16(s, s->db, (uint16_t)(table + list + part_offset)));
}

void stage_gfx_load_task(MmxState *s) {
    s->dp = 0x0000u;
    mmx_dp_w16(s, WRAM_DECOMPRESS_DEST, 0u);
    mmx_dp_w16(s, 0x48u, 0u);
    mmx_dp_w16(s, 0x49u, 0u);
    uint16_t record = stage_record(s, STAGE_GFX_LOADS, mmx_wram_r8(s, WRAM_STAGE_GFX_VARIANT));
    s->m8 = true;
    s->x8 = false;
    for (;;) {
        uint8_t set = mmx_rom_r8(s, s->db, record);
        if (set == LIST_END) {
            break;
        }
        mmx_dp_w8(s, WRAM_DECOMPRESS_SET, set);
        decompress_task_start(s);
        do {
            task_yield(s);
        } while (mmx_dp_r8(s, WRAM_DECOMPRESS_BUSY) != 0u);
        mmx_dp_w8(s, 0x48u, mmx_rom_r8(s, s->db, (uint16_t)(record + 1u)));
        mmx_dp_w8(s, 0x49u, mmx_rom_r8(s, s->db, (uint16_t)(record + 2u)));
        gfx_set_queue_vram(s);
        uint8_t palette = mmx_rom_r8(s, s->db, (uint16_t)(record + 5u));
        mmx_dp_w8(s, 0x4Au, (uint8_t)(mmx_dp_r8(s, 0x4Au) | (palette >> 3)));
        s->y = mmx_rom_r16(s, s->db, (uint16_t)(record + 3u));
        s->x = palette;
        palette_load_set_at(s);
        mmx_wram_w8(s, WRAM_GFX_SET_ATTR + mmx_dp_r8(s, WRAM_DECOMPRESS_SET), (uint8_t)(mmx_dp_r8(s, 0x4Au) | 0x20u));
        record = (uint16_t)(record + 6u);
        task_yield(s);
    }
    mmx_wram_w8(s, WRAM_GFX_SET_ATTR + 0x0Au, 0x04u);
    mmx_wram_w8(s, 0x0040u, 0u);
    task_exit(s);
}

static void queue_w8(MmxState *s, uint32_t addr, uint8_t value) {
    if (addr < WRAM_MIRROR_END) {
        mmx_wram_w8(s, addr, value);
    }
}

static void queue_w16(MmxState *s, uint32_t addr, uint16_t value) {
    queue_w8(s, addr, (uint8_t)value);
    queue_w8(s, addr + 1u, (uint8_t)(value >> 8));
}

void stage_vram_upload_task(MmxState *s) {
    s->dp = 0x0000u;
    uint16_t record = stage_record(s, STAGE_VRAM_UPLOADS, mmx_wram_r8(s, 0x1F09u));
    s->m8 = false;
    s->x8 = false;
    for (;;) {
        uint16_t size = mmx_rom_r16(s, s->db, record);
        if (size == 0u) {
            break;
        }
        mmx_dp_w16(s, 0x58u, size);
        mmx_dp_w16(s, 0x5Au, 0u);
        uint16_t left;
        do {
            while (mmx_wram_r8(s, WRAM_VRAM_DMA_LOAD) >= VRAM_LOAD_LIMIT) {
                task_yield(s);
            }
            uint16_t queue = mmx_dp_r16(s, WRAM_VRAM_QUEUE_SIZE);
            uint16_t before = mmx_dp_r16(s, 0x58u);
            uint16_t done = mmx_dp_r16(s, 0x5Au);
            left = (uint16_t)(before - UPLOAD_CHUNK);
            mmx_dp_w16(s, 0x00u, left);
            uint32_t entry = WRAM_VRAM_QUEUE + queue;
            queue_w16(s, entry, 0x0080u);
            queue_w16(s, entry + 1u, (uint16_t)((done >> 1) + mmx_rom_r16(s, s->db, (uint16_t)(record + 2u))));
            queue_w16(s, entry + 3u, before < UPLOAD_CHUNK ? before : UPLOAD_CHUNK);
            queue_w16(s, entry + 5u, (uint16_t)(mmx_rom_r16(s, s->db, (uint16_t)(record + 4u)) + done));
            queue_w8(s, entry + 7u, mmx_rom_r8(s, s->db, (uint16_t)(record + 6u)));
            mmx_dp_w16(s, 0x58u, left);
            mmx_dp_w16(s, 0x5Au, (uint16_t)(done + UPLOAD_CHUNK));
            mmx_dp_w8(s, WRAM_VRAM_QUEUE_SIZE, (uint8_t)(queue + 8u));
            task_yield(s);
            left = mmx_dp_r16(s, 0x58u);
        } while (left != 0u && (left & 0x8000u) == 0u);
        s->y = mmx_rom_r16(s, s->db, (uint16_t)(record + 7u));
        palette_load_set(s);
        record = (uint16_t)(record + 9u);
    }
    task_exit(s);
}
