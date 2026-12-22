#include "mmx_routines.h"

static void load_anim_frame(MmxState *s, uint8_t bank, uint16_t step) {
    mmx_dp_w16(s, OBJ_ANIM_STEP, step);
    mmx_dp_w8(s, OBJ_ANIM_TIMER, mmx_rom_r8(s, bank, step));
    mmx_dp_w8(s, OBJ_ANIM_FLAGS, mmx_rom_r8(s, bank, (uint16_t)(step + 1u)));
    uint8_t frame = (uint8_t)(mmx_rom_r8(s, bank, (uint16_t)(step + 2u)) | 0x80u);
    mmx_dp_w8(s, OBJ_FRAME, frame);
    s->a = (uint16_t)((step & 0xFF00u) | frame);
    s->y = 0x0002u;
}

void object_anim_advance(MmxState *s) {
    uint8_t timer = (uint8_t)(mmx_dp_r8(s, OBJ_ANIM_TIMER) - 1u);
    mmx_dp_w8(s, OBJ_ANIM_TIMER, timer);
    if (timer != 0u) {
        return;
    }
    uint16_t step = (uint16_t)(mmx_dp_r16(s, OBJ_ANIM_STEP) + 3u);
    if (mmx_dp_r8(s, OBJ_ANIM_FLAGS) & 0x80u) {
        mmx_dp_w16(s, OBJ_ANIM_STEP, step);
        step = (uint16_t)(step + mmx_rom_r16(s, 0xAFu, step));
    }
    load_anim_frame(s, 0xAFu, step);
}

void object_anim_start(MmxState *s) {
    mmx_wram_w16(s, WRAM_SCRATCH + 14u, s->a);
    uint16_t anim_id = mmx_dp_r8(s, OBJ_ANIM);
    mmx_wram_w16(s, WRAM_SCRATCH + 12u, anim_id);
    uint16_t table_off = (uint16_t)(0xA000u + anim_id * 3u);
    uint16_t base = mmx_rom_r16(s, 0xAFu, table_off);
    uint8_t bank = mmx_rom_r8(s, 0xAFu, (uint16_t)(table_off + 2u));
    mmx_dp_w16(s, OBJ_ANIM_STEP, base);
    uint16_t idx = (uint16_t)((mmx_wram_r16(s, WRAM_SCRATCH + 14u) & 0x00FFu) << 1);
    uint16_t rel = mmx_rom_r16(s, bank, (uint16_t)(base + idx));
    load_anim_frame(s, bank, (uint16_t)(rel + base));
    s->x = (uint16_t)((anim_id * 3u) & 0x00FFu);
    s->y = 0x0002u;
}
