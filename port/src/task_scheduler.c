#include "mmx_routines.h"

#define TASK_SLOT_STRIDE 0x10u
#define TASK_SLOT_BACKGROUND 0x60u

static const struct {
    uint16_t addr;
    void (*fn)(MmxState *);
} tasks[] = {
    { 0x852Cu, boot_task },
    { 0x89C9u, fade_in_task },
    { 0x89DBu, fade_out_task },
    { 0xB091u, stage_gfx_load_task },
    { 0xB25Bu, decompress_task },
    { 0xB38Du, gfx_list_load_task },
    { 0xB436u, stage_vram_upload_task },
    { 0xE6B1u, text_box_task },
};

bool task_run(MmxState *s) {
    uint16_t addr = mmx_wram_r16(s, WRAM_TASK_START_ADDR + mmx_dp_r8(s, WRAM_CURRENT_TASK));
    for (size_t i = 0; i < sizeof(tasks) / sizeof(tasks[0]); i++) {
        if (tasks[i].addr == addr) {
            tasks[i].fn(s);
            return true;
        }
    }
    return false;
}

static void task_scheduler_start_task(MmxState *s, uint8_t slot) {
    mmx_dp_w8(s, WRAM_CURRENT_TASK, slot);
    mmx_dp_w8(s, (uint8_t)(WRAM_TASK_STATE + slot), TASK_RUNNING);
    s->m8 = true;
    s->x8 = true;
    s->x = slot;
    s->tasks->start(s->tasks->ctx, s, slot);
}

static void task_scheduler_resume_task(MmxState *s, uint8_t slot) {
    mmx_dp_w8(s, WRAM_CURRENT_TASK, slot);
    mmx_dp_w8(s, (uint8_t)(WRAM_TASK_STATE + slot), TASK_RUNNING);
    s->tasks->resume(s->tasks->ctx, s, slot);
}

static bool run_frame_tasks(MmxState *s) {
    for (uint8_t slot = 0u; slot < TASK_SLOT_BACKGROUND; slot = (uint8_t)(slot + TASK_SLOT_STRIDE)) {
        uint8_t state = mmx_dp_r8(s, (uint8_t)(WRAM_TASK_STATE + slot));
        if (state == TASK_CREATED) {
            task_scheduler_start_task(s, slot);
        } else if (state == TASK_SLEEPING) {
            uint8_t timer = (uint8_t)(mmx_dp_r8(s, (uint8_t)(WRAM_TASK_TIMER + slot)) - 1u);
            mmx_dp_w8(s, (uint8_t)(WRAM_TASK_TIMER + slot), timer);
            if (timer == 0u) {
                task_scheduler_resume_task(s, slot);
            }
        }
        if (s->frame_restart) {
            return false;
        }
    }
    return true;
}

static void run_background_task(MmxState *s) {
    uint8_t state = mmx_dp_r8(s, WRAM_TASK_STATE + TASK_SLOT_BACKGROUND);
    if (state == TASK_FREE) {
        return;
    }
    if (state == TASK_CREATED) {
        task_scheduler_start_task(s, TASK_SLOT_BACKGROUND);
    } else {
        task_scheduler_resume_task(s, TASK_SLOT_BACKGROUND);
    }
    if (!s->frame_restart) {
        mmx_wram_w8(s, WRAM_GAME_RUN_FLAG, 0u);
    }
}

void task_scheduler(MmxState *s) {
    for (;;) {
        s->frame_restart = false;
        while (mmx_wram_r8(s, WRAM_GAME_RUN_FLAG) == 0u) {
            if (!s->tasks->wait_frame(s->tasks->ctx, s)) {
                return;
            }
        }
        wram_inc8(s, WRAM_FRAME_COUNTER_LOADING);
        if (run_frame_tasks(s)) {
            mmx_wram_w8(s, WRAM_GAME_RUN_FLAG, 0u);
            run_background_task(s);
        }
    }
}

static void pause_task(MmxState *s, uint8_t frames, bool restart) {
    uint16_t saved_x = s->x;
    uint16_t saved_y = s->y;
    bool saved_c = s->c;
    bool saved_v = s->v;
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    uint8_t slot = mmx_dp_r8(s, WRAM_CURRENT_TASK);
    mmx_dp_w8(s, (uint8_t)(WRAM_TASK_STATE + slot), TASK_SLEEPING);
    mmx_dp_w8(s, (uint8_t)(WRAM_TASK_TIMER + slot), frames);
    s->frame_restart = restart;
    s->tasks->pause(s->tasks->ctx, s);
    s->x = saved_x;
    s->y = saved_y;
    s->c = saved_c;
    s->v = saved_v;
    s->m8 = saved_m8;
    s->x8 = saved_x8;
    s->z = saved_x == 0u;
    s->n = (saved_x & (saved_x8 ? 0x0080u : 0x8000u)) != 0u;
}

void task_yield(MmxState *s) {
    pause_task(s, 1u, false);
}

void task_sleep(MmxState *s) {
    pause_task(s, get_a8(s), false);
}

void task_yield_if_frame_over(MmxState *s) {
    if (s->tasks && s->tasks->frame_over && s->tasks->frame_over(s->tasks->ctx, s)) {
        mmx_wram_w8(s, WRAM_GAME_RUN_FLAG, 0xFFu);
    }
    uint16_t sign = s->m8 ? 0x0080u : 0x8000u;
    uint16_t flag = s->m8 ? mmx_wram_r8(s, WRAM_GAME_RUN_FLAG) : mmx_wram_r16(s, WRAM_GAME_RUN_FLAG);
    s->n = (flag & sign) != 0u;
    s->v = (flag & (sign >> 1)) != 0u;
    s->z = (flag & s->a) == 0u;
    if (s->n) {
        pause_task(s, 1u, true);
    }
}

void task_exit(MmxState *s) {
    s->m8 = true;
    s->x8 = true;
    mmx_dp_w8(s, (uint8_t)(WRAM_TASK_STATE + mmx_dp_r8(s, WRAM_CURRENT_TASK)), TASK_FREE);
    s->frame_restart = false;
    for (;;) {
        s->tasks->pause(s->tasks->ctx, s);
    }
}
