#include "mmx_routines.h"

void player_set_sub_state_16(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_HURT_TIMER, 0x08u);
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x08u);
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x16u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
}

void player_apply_hit_damage(MmxState *s) {
    uint8_t dmg = mmx_wram_r8(s, WRAM_PLAYER_HIT_DAMAGE);
    if (dmg != 0u) {
        uint8_t amt = dmg;
        if (mmx_wram_r8(s, WRAM_UPGRADE_FLAGS) & 0x04u) {
            amt = (uint8_t)((amt >> 1) + (amt & 1u));
        }
        mmx_wram_w8(s, WRAM_SCRATCH, amt);
        uint8_t hp = (uint8_t)((mmx_wram_r8(s, WRAM_PLAYER_HEALTH) & 0x7Fu) - amt);
        mmx_wram_w8(s, WRAM_PLAYER_HEALTH, hp);
        if (hp == 0u || (hp & 0x80u)) {
            mmx_wram_w8(s, WRAM_PLAYER_HEALTH, 0x00u);
            mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x0Cu);
            mmx_wram_w8(s, WRAM_PLAYER_SAVED_SUB_STATE, 0x0Cu);
            mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
        }
    }
    mmx_wram_w8(s, WRAM_PLAYER_HEALTH, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_HEALTH) | 0x80u));
}

void player_take_damage(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_INVULNERABLE) + 1u));
    mmx_wram_w8(s, WRAM_PLAYER_HURT_TIMER, 0x08u);
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x0Eu);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
    player_apply_hit_damage(s);
}

void player_set_sub_state_8(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x08u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
}

void player_freeze(MmxState *s) {
    uint8_t sub = mmx_wram_r8(s, WRAM_PLAYER_SUB_STATE);
    if (sub == 0x18u) {
        return;
    }
    mmx_wram_w8(s, WRAM_PLAYER_SAVED_SUB_STATE, sub);
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, sub);
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x18u);
    uint8_t b0 = mmx_rom_r8(s, 0x84u, 0x9D0Fu);
    if (b0 != mmx_rom_r8(s, 0x84u, 0x9AF5u) && b0 != mmx_rom_r8(s, 0x84u, 0x9D13u)) {
        mmx_wram_w8(s, WRAM_COPY_CHECK_DAMAGE_COUNT, (uint8_t)(mmx_wram_r8(s, WRAM_COPY_CHECK_DAMAGE_COUNT) | 0x80u));
    }
}

void player_unfreeze(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, mmx_wram_r8(s, WRAM_PLAYER_SAVED_SUB_STATE));
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, 0x00u);
    prng_next(s);
}

void player_set_sub_state_1c(MmxState *s) {
    uint8_t sub = mmx_wram_r8(s, WRAM_PLAYER_SUB_STATE);
    if (sub == 0x1Cu) {
        return;
    }
    mmx_wram_w8(s, WRAM_PLAYER_SAVED_SUB_STATE_1C, sub);
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, sub);
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x1Cu);
}

void player_restore_sub_state_1c(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, mmx_wram_r8(s, WRAM_PLAYER_SAVED_SUB_STATE_1C));
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, 0x00u);
}

void player_set_sub_state_1e(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x1Eu);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, 0x1Eu);
}

void player_set_sub_state_46(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x46u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, 0x46u);
}

void player_clear_sub_state(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, 0x00u);
}

void player_set_sub_state_36(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_KNOCKDOWN_TIMER, (uint8_t)(s->a & 0xFFu));
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x36u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
}

void player_set_sub_state_34(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x34u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
}

void player_set_sub_state_38(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x38u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
}

void player_set_sub_state_3c(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x3Cu);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
}

void player_set_sub_state_3e(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x3Eu);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
}

void player_set_sub_state_40(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x40u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
}

void player_set_sub_state_3a(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x3Au);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, 0x3Au);
}

void player_set_sub_state_2e(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x2Eu);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x2Eu);
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, 0x2Eu);
    mmx_wram_w8(s, WRAM_PLAYER_SUB_FLAGS_2E, (uint8_t)(mmx_wram_r8(s, WRAM_PLAYER_SUB_FLAGS_2E) | 0x01u));
}

void player_set_sub_state_30(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x30u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_INVULNERABLE, 0x30u);
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, 0x30u);
}

void player_set_sub_state_32(MmxState *s) {
    mmx_wram_w8(s, WRAM_PLAYER_SUB_STATE, 0x32u);
    mmx_wram_w8(s, WRAM_PLAYER_STEP, 0x00u);
    mmx_wram_w8(s, WRAM_PLAYER_SCRIPT_HOLD, 0x32u);
}
