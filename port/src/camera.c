#include "mmx_routines.h"

void camera_shake_x_start_at(MmxState *s) {
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_X_TIME, (uint8_t)(s->a & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_X_AMOUNT, (uint8_t)(s->x & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_X_PERIOD, (uint8_t)(s->y & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_X_COUNT, (uint8_t)(s->y & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_X_SIGN, 0x00u);
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_CAMERA_SHAKE_FLAGS) | 0x01u));
}

void camera_shake_x_start(MmxState *s) {
    uint16_t saved_x = s->x;
    uint16_t saved_y = s->y;
    s->x = 0x03u;
    s->y = 0x01u;
    camera_shake_x_start_at(s);
    s->x = saved_x;
    s->y = saved_y;
}

void camera_shake_y_start_at(MmxState *s) {
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_Y_TIME, (uint8_t)(s->a & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_Y_AMOUNT, (uint8_t)(s->x & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_Y_PERIOD, (uint8_t)(s->y & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_Y_COUNT, (uint8_t)(s->y & 0xFFu));
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_Y_SIGN, 0x00u);
    mmx_wram_w8(s, WRAM_CAMERA_SHAKE_FLAGS, (uint8_t)(mmx_wram_r8(s, WRAM_CAMERA_SHAKE_FLAGS) | 0x02u));
}

void camera_shake_y_start(MmxState *s) {
    uint16_t saved_x = s->x;
    uint16_t saved_y = s->y;
    s->x = 0x03u;
    s->y = 0x01u;
    camera_shake_y_start_at(s);
    s->x = saved_x;
    s->y = saved_y;
}
