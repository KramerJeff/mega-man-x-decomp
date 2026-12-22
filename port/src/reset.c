#include <string.h>

#include "mmx_routines.h"

#define SETUP_BANK 0x86u
#define SETUP_TABLE 0x8000u
#define TASK_STACK_TABLE 0x8067u
#define TASK_COUNT 7u
#define BOOT_TASK 0x852Cu
#define FIRST_SEED 0x0D37u

static void write_setup_table(MmxState *s) {
    uint16_t at = SETUP_TABLE;
    for (;;) {
        uint8_t header = mmx_rom_r8(s, SETUP_BANK, at++);
        if (header == 0u) {
            return;
        }
        uint16_t target = mmx_rom_r16(s, SETUP_BANK, at);
        at = (uint16_t)(at + 2u);
        for (uint8_t left = (uint8_t)(header >> 1); left != 0u; left--) {
            mmx_reg_w8(s, target, mmx_rom_r8(s, SETUP_BANK, at++));
            if (header & 1u) {
                mmx_reg_w8(s, target, mmx_rom_r8(s, SETUP_BANK, at++));
            }
            target++;
        }
    }
}

void game_restart(MmxState *s) {
    mmx_reg_w8(s, HW_MEMSEL, 0x01u);
    s->db = SETUP_BANK;
    write_setup_table(s);
    memset(s->wram, 0, 0x1FA1u);
    s->sp = 0x02FFu;
    for (uint16_t slot = 0u; slot < TASK_COUNT; slot++) {
        mmx_wram_w16(s, WRAM_TASK_STACK + slot * 0x10u, mmx_rom_r16(s, SETUP_BANK, (uint16_t)(TASK_STACK_TABLE + slot * 2u)));
    }
    mmx_wram_w16(s, WRAM_PRNG, FIRST_SEED);
    s->m8 = true;
    s->x8 = true;
    s->x = 0x0000u;
    s->a = BOOT_TASK;
    task_create(s);
    init_bg_registers(s);
    mmx_wram_w8(s, WRAM_SCREEN_BRIGHTNESS, 0x80u);
    mmx_wram_w8(s, WRAM_NMITIMEN_SHADOW, 0xB1u);
    mmx_reg_w8(s, HW_NMITIMEN, 0xB1u);
    task_scheduler(s);
}

void reset_init(MmxState *s) {
    mmx_reg_w8(s, HW_NMITIMEN, 0x00u);
    mmx_reg_w8(s, HW_HDMAEN, 0x00u);
    mmx_reg_w8(s, HW_MDMAEN, 0x00u);
    mmx_wram_w8(s, WRAM_SOUND_DRIVER_LOADED, 0x00u);
    game_restart(s);
}
