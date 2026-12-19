#include "mmx_routines.h"

void ram_write_list_apply(MmxState *s) {
    uint8_t idx = (uint8_t)(s->y & 0xFFu);
    uint16_t ptr = mmx_rom_r16(s, s->db, (uint16_t)(0xA6DEu + idx));
    mmx_wram_w16(s, 0x0010u, ptr);
    uint8_t y = 0u;
    for (;;) {
        uint8_t count = mmx_rom_r8(s, s->db, (uint16_t)(ptr + y));
        if (count == 0u) {
            break;
        }
        y++;
        mmx_wram_w8(s, WRAM_SCRATCH, count);
        uint8_t len = mmx_rom_r8(s, s->db, (uint16_t)(ptr + y));
        y++;
        mmx_wram_w8(s, WRAM_SCRATCH + 2u, len);
        while (count > 0u) {
            uint16_t dst = mmx_rom_r8(s, s->db, (uint16_t)(ptr + y));
            y++;
            dst |= (uint16_t)((uint16_t)mmx_rom_r8(s, s->db, (uint16_t)(ptr + y)) << 8);
            y++;
            mmx_wram_w16(s, 0x0014u, dst);
            uint8_t x = len;
            for (;;) {
                uint8_t val = mmx_rom_r8(s, s->db, (uint16_t)(ptr + y));
                y++;
                mmx_wram_w8(s, dst, val);
                x--;
                if (x == 0u) {
                    break;
                }
                dst++;
                mmx_wram_w16(s, 0x0014u, dst);
            }
            count--;
            mmx_wram_w8(s, WRAM_SCRATCH, count);
        }
    }
}

void ram_write_list_apply_long(MmxState *s) {
    ram_write_list_apply(s);
}

void checkpoint_record_offset(MmxState *s) {
    uint16_t cp = (uint16_t)((mmx_wram_r8(s, WRAM_CHECKPOINT)) << 1);
    mmx_wram_w16(s, WRAM_SCRATCH, cp);
    uint16_t lvl = (uint16_t)((mmx_wram_r8(s, WRAM_LEVEL_ID)) << 1);
    uint16_t lvl_off = mmx_rom_r16(s, s->db, (uint16_t)(0xA780u + lvl));
    uint16_t rec_off = mmx_rom_r16(s, s->db, (uint16_t)(0xA780u + (uint16_t)(lvl_off + cp)));
    s->x = rec_off;
    s->m8 = true;
}

void checkpoint_place_object_long(MmxState *s) {
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    checkpoint_record_offset(s);
    uint16_t x = s->x;
    mmx_dp_w8(s, PLAYER_TERRAIN_OFF, mmx_rom_r8(s, s->db, (uint16_t)(0xA79Cu + x)));
    mmx_dp_w16(s, OBJ_X_POS, mmx_rom_r16(s, s->db, (uint16_t)(0xA783u + x)));
    mmx_dp_w16(s, OBJ_Y_POS, mmx_rom_r16(s, s->db, (uint16_t)(0xA785u + x)));
    s->m8 = saved_m8;
    s->x8 = saved_x8;
}

void checkpoint_place_cameras(MmxState *s) {
    bool saved_m8 = s->m8;
    bool saved_x8 = s->x8;
    mmx_wram_w8(s, WRAM_BG2_CAMERA_STATE, 0x02u);
    checkpoint_record_offset(s);
    uint16_t x = s->x;

    uint16_t v = mmx_rom_r16(s, s->db, (uint16_t)(0xA787u + x));
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_X, v);
    mmx_wram_w16(s, WRAM_CAMERA_PREV_X, v);
    mmx_wram_w16(s, WRAM_CAMERA_X, v);

    v = mmx_rom_r16(s, s->db, (uint16_t)(0xA789u + x));
    mmx_wram_w16(s, WRAM_OBJ_CAMERA_Y, v);
    mmx_wram_w16(s, WRAM_CAMERA_PREV_Y, v);
    mmx_wram_w16(s, WRAM_CAMERA_Y, v);

    v = mmx_rom_r16(s, s->db, (uint16_t)(0xA78Bu + x));
    mmx_wram_w16(s, WRAM_BG2_CAMERA_X, v);
    mmx_wram_w16(s, 0x1EAAu, v);
    mmx_wram_w16(s, WRAM_BG2_HSCROLL, v);

    v = mmx_rom_r16(s, s->db, (uint16_t)(0xA78Du + x));
    mmx_wram_w16(s, WRAM_BG2_CAMERA_Y, v);
    mmx_wram_w16(s, 0x1EACu, v);
    mmx_wram_w16(s, WRAM_BG2_VSCROLL, v);

    v = mmx_rom_r16(s, s->db, (uint16_t)(0xA78Fu + x));
    mmx_wram_w16(s, 0x1E56u, v);
    mmx_wram_w16(s, 0x1E5Eu, v);

    v = mmx_rom_r16(s, s->db, (uint16_t)(0xA791u + x));
    mmx_wram_w16(s, 0x1E58u, v);
    mmx_wram_w16(s, 0x1E60u, v);

    v = mmx_rom_r16(s, s->db, (uint16_t)(0xA793u + x));
    mmx_wram_w16(s, 0x1E5Au, v);
    mmx_wram_w16(s, 0x1E68u, v);

    v = mmx_rom_r16(s, s->db, (uint16_t)(0xA795u + x));
    mmx_wram_w16(s, 0x1E5Cu, v);
    mmx_wram_w16(s, 0x1E6Eu, v);

    mmx_wram_w16(s, 0x1E92u, mmx_rom_r16(s, s->db, (uint16_t)(0xA797u + x)));
    mmx_wram_w16(s, 0x1E94u, mmx_rom_r16(s, s->db, (uint16_t)(0xA799u + x)));

    s->y = mmx_rom_r8(s, s->db, (uint16_t)(0xA79Bu + x));
    ram_write_list_apply_long(s);

    s->m8 = saved_m8;
    s->x8 = saved_x8;
}
