#include <string.h>

#include "mmx_routines.h"

#define BRIGHTNESS_FULL 0x0Fu
#define FORCED_BLANK 0x80u

static void set_fade_steps(MmxState *s) {
    s->x8 = true;
    s->x = 0x0002u;
    s->y = 0x0001u;
}

void fade_in_steps(MmxState *s) {
    s->m8 = true;
    s->x8 = true;
    for (;;) {
        uint8_t level = mmx_dp_r8(s, WRAM_SCREEN_BRIGHTNESS);
        if (level == BRIGHTNESS_FULL) {
            return;
        }
        uint8_t next = (uint8_t)((s->y + level + (level > BRIGHTNESS_FULL ? 1u : 0u)) & 0x7Fu);
        mmx_dp_w8(s, WRAM_SCREEN_BRIGHTNESS, next < BRIGHTNESS_FULL ? next : BRIGHTNESS_FULL);
        s->a = s->x;
        task_sleep(s);
    }
}

void fade_in(MmxState *s) {
    set_fade_steps(s);
    fade_in_steps(s);
}

void fade_out_steps(MmxState *s) {
    s->m8 = true;
    s->x8 = true;
    for (;;) {
        uint8_t level = mmx_dp_r8(s, WRAM_SCREEN_BRIGHTNESS);
        if ((level & BRIGHTNESS_FULL) == 0u) {
            break;
        }
        mmx_dp_w8(s, WRAM_SCRATCH, (uint8_t)s->y);
        uint8_t next = (uint8_t)(level - s->y);
        mmx_dp_w8(s, WRAM_SCREEN_BRIGHTNESS, (next & 0x80u) ? 0u : next);
        s->a = s->x;
        task_sleep(s);
    }
    mmx_dp_w8(s, WRAM_SCREEN_BRIGHTNESS, FORCED_BLANK);
    task_yield(s);
}

void fade_out(MmxState *s) {
    set_fade_steps(s);
    fade_out_steps(s);
}

static void fade_task_start(MmxState *s, uint16_t addr) {
    s->m8 = true;
    s->x8 = true;
    s->x = 0x0040u;
    s->a = addr;
    task_create(s);
}

void fade_in_task_start(MmxState *s) {
    fade_task_start(s, 0x89C9u);
}

void fade_in_task(MmxState *s) {
    fade_in(s);
    task_exit(s);
}

void fade_out_task_start(MmxState *s) {
    fade_task_start(s, 0x89DBu);
}

void fade_out_task(MmxState *s) {
    fade_out(s);
    task_exit(s);
}

void init_bg_registers(MmxState *s) {
    memset(&s->wram[WRAM_CAMERA_X], 0, 12u);
    s->m8 = true;
    s->x8 = true;
    mmx_reg_w8(s, HW_BGMODE, 0x09u);
    mmx_reg_w8(s, HW_BG1SC, 0x51u);
    mmx_reg_w8(s, HW_BG2SC, 0x59u);
    mmx_reg_w8(s, HW_BG3SC, 0x0Au);
    mmx_reg_w8(s, HW_BG12NBA, 0x11u);
    mmx_reg_w8(s, HW_BG34NBA, 0x00u);
}

void screen_registers_reset(MmxState *s) {
    mmx_reg_w8(s, HW_BGMODE, 0x09u);
    mmx_wram_w8(s, WRAM_BGMODE_SHADOW, 0x09u);
    mmx_reg_w8(s, HW_MOSAIC, 0x00u);
    memset(&s->wram[WRAM_CAMERA_X], 0, 12u);
    mmx_reg_w8(s, HW_W12SEL, 0x00u);
    mmx_wram_w8(s, WRAM_W12SEL_SHADOW, 0x00u);
    mmx_reg_w8(s, HW_W34SEL, 0x00u);
    mmx_wram_w8(s, WRAM_W34SEL_SHADOW, 0x00u);
    mmx_reg_w8(s, HW_TMW, 0x00u);
    mmx_wram_w8(s, WRAM_TMW_SHADOW, 0x00u);
    mmx_reg_w8(s, HW_TSW, 0x00u);
    mmx_wram_w8(s, WRAM_TSW_SHADOW, 0x00u);
    mmx_wram_w8(s, WRAM_CGWSEL_SHADOW, 0x00u);
    mmx_wram_w8(s, WRAM_CGADSUB_SHADOW, 0x00u);
    mmx_reg_w8(s, HW_COLDATA, 0xE0u);
    mmx_wram_w8(s, WRAM_COLDATA_RED, 0xE0u);
    mmx_wram_w8(s, WRAM_COLDATA_GREEN, 0xE0u);
    mmx_wram_w8(s, WRAM_COLDATA_BLUE, 0xE0u);
    mmx_reg_w8(s, HW_TM, 0x17u);
    mmx_wram_w8(s, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_reg_w8(s, HW_TS, 0x00u);
    mmx_wram_w8(s, WRAM_SUB_SCREEN_LAYERS, 0x00u);
}
