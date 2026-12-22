#include <string.h>

#include "mmx_routines.h"

#define VRAM_WORD_WRITE 0x01u
#define VRAM_DATA_PORT 0x18u
#define FIXED_FILL 0x09u
#define FILL_SOURCE 0xFFB0u
#define CHANNEL_0 0x01u
#define HDMA_ENTRY_SIZE 7u
#define SPLIT_LINE_LIMIT 0x00E0u

typedef struct {
    uint16_t a;
    uint16_t x;
    uint16_t y;
    uint16_t dp;
    uint8_t db;
    bool c;
    bool z;
    bool v;
    bool n;
    bool m8;
    bool x8;
} Registers;

static Registers enter_interrupt(MmxState *s) {
    Registers saved = { s->a, s->x, s->y, s->dp, s->db, s->c, s->z, s->v, s->n, s->m8, s->x8 };
    s->dp = 0x0000u;
    s->db = 0x00u;
    s->m8 = true;
    s->x8 = true;
    return saved;
}

static void leave_interrupt(MmxState *s, const Registers *saved) {
    s->a = saved->a;
    s->x = saved->x;
    s->y = saved->y;
    s->dp = saved->dp;
    s->db = saved->db;
    s->c = saved->c;
    s->z = saved->z;
    s->v = saved->v;
    s->n = saved->n;
    s->m8 = saved->m8;
    s->x8 = saved->x8;
}

static void write_scroll(const MmxState *s, uint16_t reg, uint32_t scroll) {
    mmx_reg_w8(s, reg, mmx_wram_r8(s, scroll));
    mmx_reg_w8(s, reg, mmx_wram_r8(s, scroll + 1u));
}

static void run_dma(const MmxState *s) {
    mmx_reg_w8(s, HW_MDMAEN, CHANNEL_0);
}

static void upload_table(const MmxState *s, uint8_t port, uint16_t source, uint16_t size) {
    mmx_reg_w8(s, HW_BBAD0, port);
    mmx_reg_w16(s, HW_A1T0L, source);
    mmx_reg_w16(s, HW_DAS0L, size);
    run_dma(s);
}

static void setup_hdma_channels(MmxState *s) {
    uint8_t enable = 0u;
    for (unsigned i = 0; i < 7u; i++) {
        uint32_t entry = WRAM_HDMA_CHANNEL_TABLE + i * HDMA_ENTRY_SIZE;
        uint16_t channel = (uint16_t)((7u - i) << 4);
        if (mmx_wram_r8(s, entry) == 0u) {
            continue;
        }
        mmx_reg_w8(s, (uint16_t)(HW_DMAP0 + channel), mmx_wram_r8(s, entry + 1u));
        mmx_reg_w8(s, (uint16_t)(HW_BBAD0 + channel), mmx_wram_r8(s, entry + 2u));
        mmx_reg_w8(s, (uint16_t)(HW_A1T0L + channel), mmx_wram_r8(s, entry + 3u));
        mmx_reg_w8(s, (uint16_t)(HW_A1T0H + channel), mmx_wram_r8(s, entry + 4u));
        mmx_reg_w8(s, (uint16_t)(HW_A1B0 + channel), mmx_wram_r8(s, entry + 5u));
        mmx_reg_w8(s, (uint16_t)(HW_DASB0 + channel), mmx_wram_r8(s, entry + 6u));
        enable |= (uint8_t)(0x80u >> i);
    }
    mmx_wram_w8(s, WRAM_HDMA_ENABLE, enable);
}

void nmi_upload_oam_palette_and_registers(MmxState *s) {
    mmx_reg_w8(s, HW_DMAP0, 0x00u);
    mmx_reg_w8(s, HW_A1B0, 0x00u);
    mmx_reg_w8(s, HW_OAMADDL, 0x00u);
    mmx_reg_w8(s, HW_OAMADDH, 0x00u);
    upload_table(s, 0x04u, WRAM_OAM_BUFFER, 0x0220u);
    if (mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) != 0u) {
        mmx_reg_w8(s, HW_CGADD, 0x00u);
        upload_table(s, 0x22u, WRAM_PALETTE_BUFFER, 0x0200u);
        mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, 0x00u);
    }
    write_scroll(s, HW_BG1HOFS, WRAM_CAMERA_X);
    write_scroll(s, HW_BG1VOFS, WRAM_CAMERA_Y);
    write_scroll(s, HW_BG2HOFS, WRAM_BG2_HSCROLL);
    write_scroll(s, HW_BG2VOFS, WRAM_BG2_VSCROLL);
    write_scroll(s, HW_BG3HOFS, WRAM_BG3_HSCROLL);
    write_scroll(s, HW_BG3VOFS, WRAM_BG3_VSCROLL);
    mmx_reg_w8(s, HW_CGWSEL, mmx_wram_r8(s, WRAM_CGWSEL_SHADOW));
    mmx_reg_w8(s, HW_CGADSUB, mmx_wram_r8(s, WRAM_CGADSUB_SHADOW));
    mmx_reg_w8(s, HW_COLDATA, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_RED) | 0x20u));
    mmx_reg_w8(s, HW_COLDATA, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_GREEN) | 0x40u));
    mmx_reg_w8(s, HW_COLDATA, (uint8_t)(mmx_wram_r8(s, WRAM_COLDATA_BLUE) | 0x80u));
    setup_hdma_channels(s);
}

static void clear_tilemaps(MmxState *s) {
    static const struct {
        uint16_t vram;
        uint16_t size;
    } maps[] = { { 0x5000u, 0x1000u }, { 0x5800u, 0x1000u }, { 0x0800u, 0x1000u }, { 0x6000u, 0x0400u } };
    uint8_t mask = mmx_wram_r8(s, WRAM_VRAM_CLEAR_MASK);
    if (mask == 0u) {
        return;
    }
    mmx_reg_w8(s, HW_VMAIN, 0x80u);
    mmx_reg_w8(s, HW_DMAP0, FIXED_FILL);
    mmx_reg_w8(s, HW_BBAD0, VRAM_DATA_PORT);
    mmx_reg_w16(s, HW_A1T0L, FILL_SOURCE);
    mmx_reg_w8(s, HW_A1B0, 0x00u);
    for (size_t i = 0; i < sizeof(maps) / sizeof(maps[0]); i++) {
        if (mask & (1u << i)) {
            mmx_reg_w16(s, HW_VMADDL, maps[i].vram);
            mmx_reg_w16(s, HW_DAS0L, maps[i].size);
            run_dma(s);
        }
    }
    mmx_wram_w8(s, WRAM_VRAM_CLEAR_MASK, (uint8_t)(mask >> 4));
}

static void begin_vram_copies(const MmxState *s) {
    mmx_reg_w8(s, HW_BBAD0, VRAM_DATA_PORT);
    mmx_reg_w8(s, HW_DMAP0, VRAM_WORD_WRITE);
}

static void copy_to_vram(const MmxState *s, uint32_t entry, uint16_t size, uint8_t bank, uint16_t source) {
    mmx_reg_w8(s, HW_VMAIN, mmx_wram_r8(s, entry));
    mmx_reg_w16(s, HW_VMADDL, mmx_wram_r16(s, entry + 1u));
    mmx_reg_w16(s, HW_DAS0L, size);
    mmx_reg_w16(s, HW_A1T0L, source);
    mmx_reg_w8(s, HW_A1B0, bank);
    run_dma(s);
}

static void send_dma_queue(MmxState *s) {
    uint8_t size = mmx_wram_r8(s, WRAM_VRAM_QUEUE_SIZE);
    if (size == 0u) {
        return;
    }
    begin_vram_copies(s);
    uint32_t at = 0u;
    do {
        uint32_t entry = WRAM_VRAM_QUEUE + at;
        copy_to_vram(s, entry, mmx_wram_r16(s, entry + 3u), mmx_wram_r8(s, entry + 7u), mmx_wram_r16(s, entry + 5u));
        at += 8u;
    } while (at != size && at < 0x100u);
    mmx_wram_w8(s, WRAM_VRAM_QUEUE_SIZE, 0x00u);
    mmx_wram_w8(s, WRAM_VRAM_DMA_LOAD, 0x00u);
}

static void send_inline_queue(MmxState *s) {
    uint8_t size = mmx_wram_r8(s, WRAM_VRAM_INLINE_QUEUE_SIZE);
    if (size == 0u) {
        return;
    }
    begin_vram_copies(s);
    uint32_t at = 0u;
    do {
        uint32_t entry = WRAM_VRAM_INLINE_QUEUE + at;
        uint8_t length = mmx_wram_r8(s, entry + 3u);
        copy_to_vram(s, entry, length, 0x00u, (uint16_t)(entry + 4u));
        at += 4u + length;
    } while (at != size && at < 0x100u);
    mmx_wram_w8(s, WRAM_VRAM_INLINE_QUEUE_SIZE, 0x00u);
}

void nmi_process_wram_vram_queue(MmxState *s) {
    uint16_t size = mmx_wram_r16(s, WRAM_VRAM_WRAM_QUEUE_SIZE);
    if (size == 0u) {
        return;
    }
    begin_vram_copies(s);
    uint32_t at = 0u;
    do {
        uint32_t entry = WRAM_VRAM_WRAM_QUEUE + at;
        uint8_t length = mmx_wram_r8(s, entry + 3u);
        copy_to_vram(s, entry, length, 0x7Eu, (uint16_t)(entry + 4u));
        at += 4u + length;
    } while (at != size && at < 0x800u);
    mmx_wram_w16(s, WRAM_VRAM_WRAM_QUEUE_SIZE, 0x0000u);
}

void nmi_process_vram_queues(MmxState *s) {
    clear_tilemaps(s);
    send_dma_queue(s);
    send_inline_queue(s);
    nmi_process_wram_vram_queue(s);
}

static void show_frame(MmxState *s) {
    if ((mmx_wram_r8(s, WRAM_GAME_RUN_FLAG) | mmx_wram_r8(s, WRAM_IRQ_PENDING)) == 0u) {
        nmi_upload_oam_palette_and_registers(s);
        nmi_process_vram_queues(s);
        uint8_t enable = mmx_wram_r8(s, WRAM_HDMA_ENABLE);
        mmx_reg_w8(s, HW_HDMAEN, enable);
        if (enable != 0u) {
            memcpy(&s->wram[WRAM_HDMA_TABLE_SHOWN], &s->wram[WRAM_HDMA_TABLE_NEXT], WRAM_HDMA_TABLE_NEXT - WRAM_HDMA_TABLE_SHOWN);
        }
    }
    mmx_reg_w8(s, HW_INIDISP, mmx_wram_r8(s, WRAM_SCREEN_BRIGHTNESS));
    mmx_reg_w8(s, HW_TM, mmx_wram_r8(s, WRAM_MAIN_SCREEN_LAYERS));
    mmx_reg_w8(s, HW_TS, mmx_wram_r8(s, WRAM_SUB_SCREEN_LAYERS));
}

void nmi_mode_normal(MmxState *s) {
    mmx_wram_w8(s, WRAM_IRQ_MODE, 0x00u);
    mmx_reg_w8(s, HW_HTIMEL, 0x60u);
    mmx_reg_w8(s, HW_VTIMEL, 0x60u);
    show_frame(s);
}

static void set_split_line(const MmxState *s, uint32_t world_y, uint16_t past_end) {
    uint16_t line = (uint16_t)(mmx_wram_r16(s, world_y) - mmx_wram_r16(s, WRAM_OBJ_CAMERA_Y));
    mmx_reg_w16(s, HW_VTIMEL, line < SPLIT_LINE_LIMIT ? line : past_end);
}

void nmi_mode_raster_split(MmxState *s) {
    mmx_wram_w8(s, WRAM_IRQ_MODE, 0x02u);
    (void)mmx_reg_r8(s, HW_TIMEUP);
    mmx_reg_w8(s, HW_HTIMEL, 0xA0u);
    set_split_line(s, WRAM_SPLIT_TOP, 0x00E0u);
    show_frame(s);
}

void nmi_mode_menu_split(MmxState *s) {
    static const uint16_t scrolls[] = { HW_BG1HOFS, HW_BG1VOFS, HW_BG2HOFS, HW_BG2VOFS, HW_BG3HOFS, HW_BG3VOFS };
    nmi_upload_oam_palette_and_registers(s);
    nmi_process_vram_queues(s);
    mmx_reg_w8(s, HW_NMITIMEN, 0xB1u);
    mmx_reg_w8(s, HW_INIDISP, 0x0Fu);
    mmx_reg_w8(s, HW_TM, 0x04u);
    mmx_wram_w8(s, WRAM_IRQ_MODE, 0x80u);
    mmx_reg_w8(s, HW_HTIMEL, 0x88u);
    mmx_reg_w8(s, HW_VTIMEL, 0x47u);
    for (size_t i = 0; i < sizeof(scrolls) / sizeof(scrolls[0]); i++) {
        mmx_reg_w8(s, scrolls[i], 0x00u);
        mmx_reg_w8(s, scrolls[i], 0x00u);
    }
}

void nmi_run_frame_mode(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_MENU_SPLIT_LAYERS) != 0u) {
        nmi_mode_menu_split(s);
        return;
    }
    mmx_reg_w8(s, HW_NMITIMEN, mmx_wram_r8(s, WRAM_NMITIMEN_SHADOW));
    switch (mmx_wram_r8(s, WRAM_NMI_FRAME_MODE)) {
        case 0x00u: nmi_mode_normal(s); break;
        case 0x02u: nmi_mode_raster_split(s); break;
        case 0x04u: nmi_mode_menu_split(s); break;
        default: break;
    }
}

static void read_pad(MmxState *s, uint16_t reg, uint32_t held) {
    uint16_t previous = mmx_wram_r16(s, held);
    uint16_t buttons = mmx_reg_r16(s, reg);
    if (buttons & 0x000Fu) {
        buttons = 0x0000u;
    }
    mmx_wram_w16(s, held + 2u, previous);
    mmx_wram_w16(s, held, buttons);
    mmx_wram_w16(s, held + 4u, (uint16_t)((buttons ^ previous) & buttons));
}

void nmi_handler(MmxState *s) {
    Registers saved = enter_interrupt(s);
    mmx_wram_w8(s, 0x1E08u, 0x00u);
    mmx_wram_w8(s, WRAM_FRAME_COUNTER_TRUE, (uint8_t)(mmx_wram_r8(s, WRAM_FRAME_COUNTER_TRUE) + 1u));
    (void)mmx_reg_r8(s, HW_RDNMI);
    mmx_reg_w8(s, HW_INIDISP, 0x80u);
    nmi_run_frame_mode(s);
    if ((mmx_wram_r8(s, WRAM_GAME_RUN_FLAG) | mmx_wram_r8(s, WRAM_IRQ_PENDING)) == 0u) {
        apu_send_queued_command(s);
    }
    mmx_wram_w8(s, WRAM_GAME_RUN_FLAG, 0xFFu);
    mmx_wram_w8(s, WRAM_IRQ_PENDING, 0xFFu);
    while (mmx_reg_r8(s, HW_HVBJOY) & 0x01u) {
    }
    if (mmx_wram_r8(s, 0x1F48u) == 0u) {
        read_pad(s, HW_JOY1L, WRAM_PAD1_HELD);
    }
    read_pad(s, HW_JOY2L, WRAM_PAD2_HELD);
    leave_interrupt(s, &saved);
}

void irq_mode_clear(MmxState *s) {
    mmx_wram_w8(s, WRAM_IRQ_MODE, 0x00u);
    mmx_wram_w8(s, WRAM_IRQ_PENDING, 0x00u);
}

void irq_mode_split_upper(MmxState *s) {
    (void)mmx_reg_r8(s, HW_TIMEUP);
    mmx_reg_w8(s, HW_HTIMEL, 0xA0u);
    write_scroll(s, HW_BG1VOFS, WRAM_SPLIT_BG2_VSCROLL);
    set_split_line(s, WRAM_SPLIT_BOTTOM, 0x00E8u);
    mmx_wram_w8(s, WRAM_IRQ_PENDING, 0x00u);
    mmx_wram_w8(s, WRAM_IRQ_MODE, 0x04u);
}

void irq_mode_split_lower(MmxState *s) {
    (void)mmx_reg_r8(s, HW_TIMEUP);
    write_scroll(s, HW_BG1VOFS, WRAM_OBJ_CAMERA_Y);
    mmx_wram_w8(s, WRAM_IRQ_MODE, 0x02u);
}

void irq_mode_none(MmxState *s) {
    (void)s;
}

void irq_menu_layers(MmxState *s) {
    mmx_reg_w8(s, HW_TM, (uint8_t)(mmx_wram_r8(s, WRAM_MENU_SPLIT_LAYERS) & 0x17u));
    mmx_wram_w8(s, WRAM_IRQ_PENDING, 0x00u);
}

void irq_handler(MmxState *s) {
    Registers saved = enter_interrupt(s);
    (void)mmx_reg_r8(s, HW_TIMEUP);
    uint8_t mode = mmx_wram_r8(s, WRAM_IRQ_MODE);
    if (mode & 0x80u) {
        irq_menu_layers(s);
    } else {
        switch (mode) {
            case 0x00u: irq_mode_clear(s); break;
            case 0x02u: irq_mode_split_upper(s); break;
            case 0x04u: irq_mode_split_lower(s); break;
            case 0x06u: irq_mode_none(s); break;
            default: break;
        }
    }
    leave_interrupt(s, &saved);
}
