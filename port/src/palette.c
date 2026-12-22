#include "mmx_routines.h"

void stage_palettes_load(MmxState *s) {
    uint16_t extra = 0u;
    uint16_t lvl = mmx_wram_r8(s, WRAM_LEVEL_ID);
    if (lvl == 0x0004u) {
        if (mmx_wram_r16(s, WRAM_WEAPON_ENERGY + 14u) & 0x4000u) {
            extra = 0x000Au;
        }
    } else if (lvl == 0x0006u) {
        if (mmx_wram_r16(s, WRAM_WEAPON_ENERGY + 8u) & 0x4000u) {
            extra = 0x000Au;
        }
    }
    mmx_dp_w16(s, 0x02u, extra);

    uint16_t var_off = (uint16_t)(((uint16_t)mmx_wram_r8(s, WRAM_STAGE_PALETTE_VARIANT) << 1) + extra);
    mmx_dp_w16(s, 0x00u, var_off);

    uint16_t y = mmx_rom_r16(s, s->db, (uint16_t)(0xA260u + (lvl << 1)));
    y = mmx_rom_r16(s, s->db, (uint16_t)(0xA260u + (uint16_t)(y + var_off)));

    for (;;) {
        uint16_t src = mmx_rom_r16(s, s->db, (uint16_t)(0xA260u + y));
        if (src == 0xFFFFu) {
            break;
        }
        mmx_dp_w16(s, 0x10u, src);
        mmx_dp_w16(s, 0x12u, 0x0085u);
        uint16_t dst_off = (uint16_t)((uint16_t)mmx_rom_r8(s, s->db, (uint16_t)(0xA262u + y)) << 1);
        for (uint16_t k = 0u; k < 32u; k += 2u) {
            mmx_wram_w16(s, WRAM_PALETTE_BUFFER + (uint16_t)(dst_off + k), mmx_rom_r16(s, 0x85u, (uint16_t)(src + k)));
        }
        mmx_dp_w16(s, 0x02u, 0x0000u);
        y = (uint16_t)(y + 3u);
    }
    mmx_wram_w16(s, WRAM_PALETTE_UPLOAD_FLAG, (uint16_t)(mmx_wram_r16(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
}

void stage_palettes_load_long(MmxState *s) {
    uint16_t saved_dp = s->dp;
    s->dp = 0x0000u;
    stage_palettes_load(s);
    s->dp = saved_dp;
}

static void palette_cycle_apply_step(MmxState *s) {
    uint16_t step = mmx_dp_r16(s, OBJ_ANIM_STEP);
    mmx_dp_w8(s, OBJ_ANIM_TIMER, mmx_rom_r8(s, 0x85u, step));
    uint16_t src = mmx_rom_r16(s, 0x85u, (uint16_t)(step + 1u));
    mmx_wram_w16(s, WRAM_SCRATCH, src);
    uint8_t dst_off = mmx_dp_r8(s, OBJ_ANIM_FLAGS);
    for (uint16_t y = 0u; y < 0x20u; y += 2u) {
        mmx_wram_w16(s, WRAM_PALETTE_BUFFER + (uint16_t)(dst_off + y), mmx_rom_r16(s, 0x85u, (uint16_t)(src + y)));
    }
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, (uint8_t)(mmx_wram_r8(s, WRAM_PALETTE_UPLOAD_FLAG) + 1u));
    s->db = 0x86u;
}

void palette_cycle_start(MmxState *s) {
    uint16_t idx = (uint16_t)((s->a & 0x00FFu) << 1);
    uint16_t step = mmx_rom_r16(s, 0x85u, (uint16_t)(0x8022u + idx));
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, (uint8_t)(mmx_rom_r8(s, 0x85u, step) << 1));
    mmx_dp_w16(s, OBJ_ANIM_STEP, (uint16_t)(step + 1u));
    palette_cycle_apply_step(s);
}

void palette_cycle_update(MmxState *s) {
    if (mmx_wram_r8(s, WRAM_PALETTE_CYCLE_HOLD) != 0u) {
        return;
    }
    uint8_t timer = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_TIMER) - 1u);
    mmx_dp_w8(s, OBJ_ANIM_TIMER, timer);
    if (timer != 0u) {
        return;
    }
    uint16_t step = (uint16_t)(mmx_dp_r16(s, OBJ_ANIM_STEP) + 3u);
    mmx_dp_w16(s, OBJ_ANIM_STEP, step);
    if (mmx_rom_r8(s, 0x85u, step) == 0u) {
        step++;
        step = (uint16_t)(step + mmx_rom_r16(s, 0x85u, step));
        mmx_dp_w16(s, OBJ_ANIM_STEP, step);
    }
    palette_cycle_apply_step(s);
}

void object_queue_sprite_tiles(MmxState *s) {
    if (mmx_rom_r8(s, 0x84u, 0xA48Bu) != mmx_rom_r8(s, 0x84u, 0x9D2Eu)) {
        mmx_wram_w8(s, WRAM_COPY_CHECK_SPAWN_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_COPY_CHECK_SPAWN_COUNT) + 1u));
    }
    uint8_t frame = mmx_dp_r8(s, OBJ_FRAME);
    if (!(frame & 0x80u)) {
        return;
    }
    frame &= 0x7Fu;
    mmx_dp_w8(s, OBJ_FRAME, frame);

    uint16_t gfx_idx = (uint16_t)((uint16_t)mmx_dp_r8(s, OBJ_GFX_SET) << 1);
    uint16_t dest_base = mmx_wram_r16(s, WRAM_GFX_SET_DEST + gfx_idx);
    mmx_wram_w16(s, WRAM_SCRATCH, dest_base);

    uint16_t sprite_set = mmx_dp_r16(s, OBJ_SPRITE_SET);
    uint16_t x = (uint16_t)(mmx_rom_r16(s, 0x85u, (uint16_t)(sprite_set + ((uint16_t)frame << 1))) + sprite_set);
    uint16_t y = mmx_wram_r8(s, WRAM_VRAM_QUEUE_SIZE);

    if (mmx_rom_r8(s, 0x85u, x) == 0u) {
        s->db = 0x86u;
        return;
    }

    for (;;) {
        uint8_t count = mmx_rom_r8(s, 0x85u, x);
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + y, 0x80u);
        mmx_wram_w8(s, WRAM_VRAM_DMA_LOAD, (uint8_t)(mmx_wram_r8(s, WRAM_VRAM_DMA_LOAD) + (count >> 1)));
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + y + 3u, (uint16_t)((uint16_t)count << 4));
        mmx_wram_w16(s, WRAM_VRAM_QUEUE + y + 5u, (uint16_t)(mmx_rom_r16(s, 0x85u, (uint16_t)(x + 1u)) + dest_base));

        uint16_t vram_off = (uint16_t)((mmx_dp_r16(s, OBJ_FRAME) & 0xFF00u) >> 4);
        mmx_wram_w16(s, WRAM_SCRATCH + 2u, vram_off);
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + y + 7u, mmx_rom_r8(s, 0x85u, (uint16_t)(x + 3u)));
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + y + 1u, (uint8_t)(vram_off & 0xFFu));

        uint8_t hi_byte = mmx_rom_r8(s, 0x85u, (uint16_t)(x + 4u));
        uint8_t vram_hi = (uint8_t)((hi_byte & 0x7Fu) + (uint8_t)(vram_off >> 8));
        bool last = (hi_byte & 0x80u) != 0u;
        mmx_wram_w8(s, WRAM_VRAM_QUEUE + (last ? (y & 0x00FFu) : y) + 2u, vram_hi);
        if (last) {
            mmx_wram_w8(s, WRAM_VRAM_QUEUE_SIZE, (uint8_t)((y & 0xFFu) + 8u));
            s->db = 0x86u;
            return;
        }
        y = (uint16_t)(y + 8u);
        x = (uint16_t)(x + 5u);
    }
}

static void palette_load_set_core(MmxState *s, uint16_t base_off) {
    mmx_wram_w16(s, WRAM_SCRATCH + 2u, base_off);
    uint16_t ptr = mmx_rom_r16(s, s->db, (uint16_t)(0x8133u + s->y));
    mmx_wram_w16(s, 0x0010u, ptr);
    mmx_wram_w8(s, 0x0016u, 0x85u);
    mmx_wram_w8(s, WRAM_SCRATCH + 1u, 0x00u);

    for (;;) {
        uint8_t count = mmx_rom_r8(s, s->db, ptr);
        if (count == 0u) {
            break;
        }
        mmx_wram_w8(s, WRAM_SCRATCH + 0u, count);
        uint16_t src = mmx_rom_r16(s, s->db, (uint16_t)(ptr + 1u));
        mmx_wram_w16(s, 0x0014u, src);
        uint16_t dst = (uint16_t)(((uint16_t)mmx_rom_r8(s, s->db, (uint16_t)(ptr + 3u)) << 1) + base_off);
        ptr = (uint16_t)(ptr + 4u);
        mmx_wram_w16(s, 0x0010u, ptr);
        uint16_t y = 0u;
        while (count > 0u) {
            uint16_t color = mmx_rom_r16(s, 0x85u, (uint16_t)(src + y));
            s->a = color;
            mmx_wram_w16(s, WRAM_PALETTE_BUFFER + dst, color);
            y = (uint16_t)(y + 2u);
            dst = (uint16_t)(dst + 2u);
            count--;
            mmx_wram_w8(s, WRAM_SCRATCH + 0u, count);
        }
    }
    mmx_wram_w8(s, WRAM_PALETTE_UPLOAD_FLAG, 0x01u);
}

void palette_load_set_at(MmxState *s) {
    uint16_t base_off = (uint16_t)((s->x & 0x00FFu) << 1);
    palette_load_set_core(s, base_off);
}

void palette_load_set(MmxState *s) {
    palette_load_set_core(s, 0x0000u);
}
