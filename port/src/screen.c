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
