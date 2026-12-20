#include "mmx_routines.h"

static void apply_speed_core(MmxState *s) {
    uint32_t xsum = (uint32_t)mmx_dp_r16(s, OBJ_X_SUB) + mmx_dp_r16(s, OBJ_X_SPEED);
    mmx_dp_w16(s, OBJ_X_SUB, (uint16_t)xsum);
    uint8_t xhi_add = (mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) ? 0xFFu : 0x00u;
    uint8_t xcarry = (xsum > 0xFFFFu) ? 1u : 0u;
    mmx_dp_w8(s, OBJ_X_POS + 1u, (uint8_t)(mmx_dp_r8(s, OBJ_X_POS + 1u) + xhi_add + xcarry));

    uint16_t ysub = mmx_dp_r16(s, OBJ_Y_SUB);
    uint16_t yspd = mmx_dp_r16(s, OBJ_Y_SPEED);
    mmx_dp_w16(s, OBJ_Y_SUB, (uint16_t)(ysub - yspd));
    uint8_t yborrow = (ysub < yspd) ? 1u : 0u;
    uint8_t ysign = (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) ? 0xFFu : 0x00u;
    mmx_wram_w8(s, WRAM_SCRATCH, ysign);
    mmx_dp_w8(s, OBJ_Y_POS + 1u, (uint8_t)(mmx_dp_r8(s, OBJ_Y_POS + 1u) - ysign - yborrow));
}

void object_apply_accel_down_left(MmxState *s) {
    uint16_t grav = mmx_dp_r8(s, OBJ_GRAVITY);
    uint16_t xacc = mmx_dp_r8(s, OBJ_X_ACCEL);
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - grav));
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) - xacc));
    apply_speed_core(s);
}

void object_apply_accel_down_right(MmxState *s) {
    uint16_t grav = mmx_dp_r8(s, OBJ_GRAVITY);
    uint16_t xacc = mmx_dp_r8(s, OBJ_X_ACCEL);
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - grav));
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) + xacc));
    apply_speed_core(s);
}

void object_apply_accel_up_left(MmxState *s) {
    uint16_t grav = mmx_dp_r8(s, OBJ_GRAVITY);
    uint16_t xacc = mmx_dp_r8(s, OBJ_X_ACCEL);
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) + grav));
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) - xacc));
    apply_speed_core(s);
}

void object_apply_accel_up_right(MmxState *s) {
    uint16_t grav = mmx_dp_r8(s, OBJ_GRAVITY);
    uint16_t xacc = mmx_dp_r8(s, OBJ_X_ACCEL);
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) + grav));
    mmx_dp_w16(s, OBJ_X_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_X_SPEED) + xacc));
    apply_speed_core(s);
}

void object_apply_accel_down(MmxState *s) {
    uint16_t grav = mmx_dp_r8(s, OBJ_GRAVITY);
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) - grav));
    apply_speed_core(s);
}

void object_apply_accel_up(MmxState *s) {
    uint16_t grav = mmx_dp_r8(s, OBJ_GRAVITY);
    mmx_dp_w16(s, OBJ_Y_SPEED, (uint16_t)(mmx_dp_r16(s, OBJ_Y_SPEED) + grav));
    apply_speed_core(s);
}

void object_apply_speed(MmxState *s) {
    apply_speed_core(s);
}

void object_apply_speed_x(MmxState *s) {
    uint32_t xsum = (uint32_t)mmx_dp_r16(s, OBJ_X_SUB) + mmx_dp_r16(s, OBJ_X_SPEED);
    mmx_dp_w16(s, OBJ_X_SUB, (uint16_t)xsum);
    uint8_t xhi_add = (mmx_dp_r8(s, OBJ_X_SPEED + 1u) & 0x80u) ? 0xFFu : 0x00u;
    uint8_t xcarry = (xsum > 0xFFFFu) ? 1u : 0u;
    mmx_dp_w8(s, OBJ_X_POS + 1u, (uint8_t)(mmx_dp_r8(s, OBJ_X_POS + 1u) + xhi_add + xcarry));
}

void object_apply_speed_y(MmxState *s) {
    uint16_t ysub = mmx_dp_r16(s, OBJ_Y_SUB);
    uint16_t yspd = mmx_dp_r16(s, OBJ_Y_SPEED);
    mmx_dp_w16(s, OBJ_Y_SUB, (uint16_t)(ysub - yspd));
    uint8_t yborrow = (ysub < yspd) ? 1u : 0u;
    uint8_t ysign = (mmx_dp_r8(s, OBJ_Y_SPEED + 1u) & 0x80u) ? 0xFFu : 0x00u;
    mmx_dp_w8(s, OBJ_Y_POS + 1u, (uint8_t)(mmx_dp_r8(s, OBJ_Y_POS + 1u) - ysign - yborrow));
}

void object_face_player(MmxState *s) {
    uint8_t attr = (uint8_t)(mmx_dp_r8(s, OBJ_ATTR) & (uint8_t)(~0x40u));
    uint16_t px = mmx_wram_r16(s, WRAM_PLAYER_X_POS);
    uint16_t ox = mmx_dp_r16(s, OBJ_X_POS);
    uint16_t diff = (uint16_t)(px - ox);
    uint8_t bit = (px >= ox) ? 0x40u : 0x00u;
    attr |= bit;
    mmx_dp_w8(s, OBJ_ATTR, attr);
    s->a = (uint16_t)((diff & 0xFF00u) | bit);
}
