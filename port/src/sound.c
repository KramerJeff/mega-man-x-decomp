#include "mmx_routines.h"

static void enqueue_apu_pair(MmxState *s, uint8_t cmd, uint8_t param) {
    uint8_t wr = mmx_wram_r8(s, WRAM_APU_QUEUE_WRITE);
    mmx_wram_w8(s, WRAM_APU_QUEUE + wr, cmd);
    mmx_wram_w8(s, WRAM_APU_QUEUE + 1u + wr, param);
    mmx_wram_w8(s, WRAM_APU_QUEUE_WRITE, (uint8_t)((wr + 2u) & 0x1Eu));
}

void apu_queue_command(MmxState *s) {
    enqueue_apu_pair(s, (uint8_t)(s->a & 0xFFu), (uint8_t)(s->y & 0xFFu));
}

void apu_queue_sound(MmxState *s) {
    s->y = 0u;
    s->m8 = true;
    s->x8 = true;
    apu_queue_command(s);
}

void apu_queue_command_ff(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0xFFu);
    s->m8 = true;
    s->x8 = true;
    apu_queue_command(s);
}

void apu_queue_command_fe(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0xFEu);
    s->m8 = true;
    s->x8 = true;
    apu_queue_command(s);
}

void apu_queue_command_f6(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0xF6u);
    s->m8 = true;
    s->x8 = true;
    apu_queue_command(s);
}

void apu_queue_stop_all(MmxState *s) {
    s->a = (uint16_t)((s->a & 0xFF00u) | 0xF0u);
    s->m8 = true;
    s->x8 = true;
    apu_queue_command(s);
}

void apu_queue_command_long(MmxState *s) {
    enqueue_apu_pair(s, (uint8_t)(s->a & 0xFFu), (uint8_t)(s->y & 0xFFu));
}

void apu_queue_sound_long(MmxState *s) {
    enqueue_apu_pair(s, (uint8_t)(s->a & 0xFFu), 0x00u);
}

void apu_queue_sound_at_object_long(MmxState *s) {
    int16_t diff = (int16_t)(mmx_dp_r16(s, OBJ_X_POS) - mmx_wram_r16(s, WRAM_PLAYER_X_POS));
    int16_t pan;
    if (diff < 0) {
        pan = (int16_t)((((uint16_t)diff) >> 1) | 0x8000u);
        if (pan < (int16_t)0xFF81) {
            pan = (int16_t)0xFF81;
        }
    } else {
        pan = (int16_t)(((uint16_t)diff) >> 1);
        if (pan >= 0x007F) {
            pan = 0x007F;
        }
    }
    enqueue_apu_pair(s, (uint8_t)(s->a & 0xFFu), (uint8_t)(pan & 0xFF));
}
