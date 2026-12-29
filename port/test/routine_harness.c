#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mmx_routines.h"
#include "mmx_state.h"
#include "snes.h"

#define REG_A 0x01u
#define REG_X 0x02u
#define REG_Y 0x04u
#define REG_DP 0x08u
#define REG_DB 0x10u
#define REG_FLAGS 0x20u
#define REG_ALL (REG_A | REG_X | REG_Y | REG_DP | REG_DB | REG_FLAGS)

#define SENTINEL_BANK 0x00u
#define SENTINEL_PC 0xFFF0u
#define MAX_STEPS 2000000u

static uint8_t *read_file_bytes(const char *path, size_t *out_size) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long len = ftell(f);
    if (len <= 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);
    uint8_t *buf = (uint8_t *)malloc((size_t)len);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, (size_t)len, f) != (size_t)len) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *out_size = (size_t)len;
    return buf;
}

#include "sound_chip.h"
#include "video_chip.h"

static uint32_t stack_window = 32u;

static void begin_rom_routine(Snes *snes, const MmxState *in, uint32_t addr, bool is_long) {
    snes_reset(snes, true);
    if (rom_chip) {
        load_chip(snes->apu, rom_chip);
    }
    start_video(snes);
    snes->nmiEnabled = false;
    snes->hIrqEnabled = false;
    snes->vIrqEnabled = false;
    memcpy(snes->ram, in->wram, MMX_WRAM_SIZE);

    Cpu *cpu = snes->cpu;
    cpu->e = false;
    cpu->i = true;
    cpu->d = false;
    cpu->mf = in->m8;
    cpu->xf = in->x8;
    cpu->c = in->c;
    cpu->z = in->z;
    cpu->v = in->v;
    cpu->n = in->n;
    cpu->a = in->a;
    cpu->x = in->x8 ? (uint16_t)(in->x & 0xFFu) : in->x;
    cpu->y = in->x8 ? (uint16_t)(in->y & 0xFFu) : in->y;
    cpu->dp = in->dp;
    cpu->db = in->db;
    cpu->sp = in->sp;
    cpu->k = (uint8_t)((addr >> 16) & 0xFFu);
    cpu->pc = (uint16_t)(addr & 0xFFFFu);
    cpu->waiting = false;
    cpu->stopped = false;
    cpu->irqWanted = false;
    cpu->nmiWanted = false;
    cpu->intWanted = false;
    cpu->resetWanted = false;

    if (is_long) {
        snes->ram[cpu->sp--] = SENTINEL_BANK;
        snes->ram[cpu->sp--] = (uint8_t)(SENTINEL_PC >> 8);
        snes->ram[cpu->sp--] = (uint8_t)(SENTINEL_PC & 0xFFu);
    } else {
        snes->ram[cpu->sp--] = (uint8_t)(SENTINEL_PC >> 8);
        snes->ram[cpu->sp--] = (uint8_t)(SENTINEL_PC & 0xFFu);
    }
}

static void end_rom_routine(const Snes *snes, const MmxState *in, MmxState *out) {
    const Cpu *cpu = snes->cpu;
    memcpy(out->wram, snes->ram, MMX_WRAM_SIZE);
    out->rom = in->rom;
    out->rom_size = in->rom_size;
    out->apu = in->apu;
    out->bus = in->bus;
    out->a = cpu->a;
    out->x = cpu->x;
    out->y = cpu->y;
    out->dp = cpu->dp;
    out->sp = cpu->sp;
    out->db = cpu->db;
    out->pb = cpu->k;
    out->c = cpu->c;
    out->z = cpu->z;
    out->v = cpu->v;
    out->n = cpu->n;
    out->m8 = cpu->mf;
    out->x8 = cpu->xf;
}

static bool finish_rom_routine(Snes *snes, const MmxState *in, uint32_t addr, bool is_long, MmxState *out) {
    Cpu *cpu = snes->cpu;
    uint8_t target_bank = is_long ? SENTINEL_BANK : cpu->k;
    uint16_t target_pc = (uint16_t)(SENTINEL_PC + 1u);

    uint32_t steps = 0;
    while (steps < MAX_STEPS) {
        if (cpu->k == target_bank && cpu->pc == target_pc) {
            break;
        }
        cpu_runOpcode(cpu);
        hold_in_vblank(snes);
        steps++;
    }
    if (steps >= MAX_STEPS) {
        fprintf(stderr, "TIMEOUT at $%02X:%04X (ended at $%02X:%04X)\n",
                (unsigned)((addr >> 16) & 0xFFu), (unsigned)(addr & 0xFFFFu),
                (unsigned)cpu->k, (unsigned)cpu->pc);
        return false;
    }

    end_rom_routine(snes, in, out);
    return true;
}

static bool run_rom_routine(Snes *snes, const MmxState *in, uint32_t addr, bool is_long, MmxState *out) {
    begin_rom_routine(snes, in, addr, is_long);
    return finish_rom_routine(snes, in, addr, is_long, out);
}

static bool compare_states(const char *name, const MmxState *expected, const MmxState *actual, uint32_t reg_mask, uint16_t stack_hi) {
    for (uint32_t i = 0; i < MMX_WRAM_SIZE; i++) {
        if (i >= (uint32_t)(stack_hi - stack_window) && i <= (uint32_t)stack_hi) {
            continue;
        }
        if (expected->wram[i] != actual->wram[i]) {
            fprintf(stderr, "FAIL %s: WRAM[$%05X] expected=$%02X actual=$%02X\n",
                    name, (unsigned)i, (unsigned)expected->wram[i], (unsigned)actual->wram[i]);
            return false;
        }
    }
    if (!compare_video(name)) {
        return false;
    }
    if ((reg_mask & REG_A) && expected->a != actual->a) {
        fprintf(stderr, "FAIL %s: A expected=$%04X actual=$%04X\n",
                name, (unsigned)expected->a, (unsigned)actual->a);
        return false;
    }
    if ((reg_mask & REG_X) && expected->x != actual->x) {
        fprintf(stderr, "FAIL %s: X expected=$%04X actual=$%04X\n",
                name, (unsigned)expected->x, (unsigned)actual->x);
        return false;
    }
    if ((reg_mask & REG_Y) && expected->y != actual->y) {
        fprintf(stderr, "FAIL %s: Y expected=$%04X actual=$%04X\n",
                name, (unsigned)expected->y, (unsigned)actual->y);
        return false;
    }
    if ((reg_mask & REG_DP) && expected->dp != actual->dp) {
        fprintf(stderr, "FAIL %s: DP expected=$%04X actual=$%04X\n",
                name, (unsigned)expected->dp, (unsigned)actual->dp);
        return false;
    }
    if ((reg_mask & REG_DB) && expected->db != actual->db) {
        fprintf(stderr, "FAIL %s: DB expected=$%02X actual=$%02X\n",
                name, (unsigned)expected->db, (unsigned)actual->db);
        return false;
    }
    if (reg_mask & REG_FLAGS) {
        if (expected->c != actual->c || expected->z != actual->z ||
            expected->v != actual->v || expected->n != actual->n ||
            expected->m8 != actual->m8 || expected->x8 != actual->x8) {
            fprintf(stderr, "FAIL %s: FLAGS expected=(c=%d z=%d v=%d n=%d m8=%d x8=%d) actual=(c=%d z=%d v=%d n=%d m8=%d x8=%d)\n",
                    name,
                    expected->c, expected->z, expected->v, expected->n, expected->m8, expected->x8,
                    actual->c, actual->z, actual->v, actual->n, actual->m8, actual->x8);
            return false;
        }
    }
    return true;
}

static void init_state(MmxState *s, const uint8_t *rom, size_t rom_size) {
    memset(s, 0, sizeof(*s));
    s->rom = rom;
    s->rom_size = rom_size;
    s->apu = &answering_apu;
    s->bus = &video_bus;
    s->wram[WRAM_APU_HANDSHAKE] = 0x01u;
    s->sp = 0x1FFF;
    s->db = 0x7E;
    s->m8 = true;
    s->x8 = true;
}

static bool boot_rom_chip(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static MmxState in;
    static MmxState out;
    init_state(&in, rom, rom_size);
    in.db = 0x00u;
    for (uint16_t upload = 0; upload < 3u; upload++) {
        in.a = upload;
        in.y = 0x00F9u;
        if (!run_rom_routine(snes, &in, 0x0086C6u, false, &out)) {
            return false;
        }
        for (uint32_t i = 0; i < 1000u || snes->apu->outPorts[2] != 0x01u; i++) {
            if (i > 1000000u) {
                return false;
            }
            apu_runCycles(snes->apu, 16);
        }
        save_chip(&booted_chip, snes->apu);
        rom_chip = &booted_chip;
    }
    return true;
}

static bool test_prng_next(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const uint16_t seeds[] = {
        0x0000, 0x0001, 0x00FF, 0x0100, 0x1234, 0x55AA, 0x8000, 0xBEEF, 0xFFFF
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(seeds) / sizeof(seeds[0]); i++) {
        init_state(&in, rom, rom_size);
        mmx_wram_w16(&in, WRAM_PRNG, seeds[i]);
        in.a = (uint16_t)(0xA500u | (uint8_t)i);
        in.m8 = (i % 2u) == 0u;
        in.x8 = true;
        if (!run_rom_routine(snes, &in, 0x049086u, true, &expected)) {
            return false;
        }
        actual = in;
        prng_next(&actual);
        if (!compare_states("prng_next", &expected, &actual, REG_ALL, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_distance_long(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const uint16_t cases[][4] = {
        {0x0000, 0x0000, 0x0000, 0x0000},
        {0x0003, 0x0004, 0x0000, 0x0000},
        {0x0000, 0x0000, 0x0003, 0x0004},
        {0x0100, 0x0200, 0x0150, 0x0180},
        {0x0500, 0x0100, 0x0010, 0x0450},
        {0x2000, 0x0000, 0x0000, 0x1800},
        {0x0010, 0x00FF, 0x0010, 0x0000},
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68;
        in.db = 0x00;
        mmx_wram_w16(&in, WRAM_SCRATCH + 0u, cases[i][0]);
        mmx_wram_w16(&in, WRAM_SCRATCH + 2u, cases[i][1]);
        mmx_wram_w16(&in, WRAM_SCRATCH + 4u, cases[i][2]);
        mmx_wram_w16(&in, WRAM_SCRATCH + 6u, cases[i][3]);
        if (!run_rom_routine(snes, &in, 0x00CE9Au, true, &expected)) {
            return false;
        }
        actual = in;
        distance_long(&actual);
        if (!compare_states("distance_long", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }
    return true;
}

typedef struct {
    const char *name;
    uint32_t addr;
    void (*fn)(MmxState *);
} RoutineEntry;

static bool test_movement(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const RoutineEntry routines[] = {
        {"object_apply_accel_down_left", 0x028174u, object_apply_accel_down_left},
        {"object_apply_accel_down_right", 0x028195u, object_apply_accel_down_right},
        {"object_apply_accel_up_left", 0x0281B2u, object_apply_accel_up_left},
        {"object_apply_accel_up_right", 0x0281CFu, object_apply_accel_up_right},
        {"object_apply_accel_down", 0x0281E8u, object_apply_accel_down},
        {"object_apply_accel_up", 0x0281FBu, object_apply_accel_up},
        {"object_apply_speed", 0x02820Au, object_apply_speed},
        {"object_apply_speed_x", 0x02823Eu, object_apply_speed_x},
        {"object_apply_speed_y", 0x02825Du, object_apply_speed_y},
    };
    static const struct {
        uint8_t x_sub;
        uint16_t x_pos;
        uint8_t y_sub;
        uint16_t y_pos;
        uint16_t x_spd;
        uint16_t y_spd;
        uint8_t grav;
        uint8_t x_acc;
    } inputs[] = {
        {0x00, 0x0100, 0x00, 0x0100, 0x0000, 0x0000, 0x20, 0x10},
        {0x80, 0x01FF, 0x80, 0x0200, 0x01C0, 0x01C0, 0x40, 0x30},
        {0x40, 0x0300, 0x20, 0x0300, 0xFE80, 0xFD40, 0x38, 0x25},
        {0xFF, 0x0000, 0x00, 0x0000, 0x0001, 0x0001, 0xFF, 0xFF},
        {0x01, 0x0100, 0xFF, 0x0100, 0xFFFF, 0xFFFF, 0x01, 0x01},
    };
    MmxState in, expected, actual;
    for (size_t r = 0; r < sizeof(routines) / sizeof(routines[0]); r++) {
        for (size_t i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++) {
            init_state(&in, rom, rom_size);
            in.dp = 0x0E68;
            in.db = 0x7E;
            mmx_dp_w8(&in, OBJ_X_SUB, inputs[i].x_sub);
            mmx_dp_w16(&in, OBJ_X_POS, inputs[i].x_pos);
            mmx_dp_w8(&in, OBJ_Y_SUB, inputs[i].y_sub);
            mmx_dp_w16(&in, OBJ_Y_POS, inputs[i].y_pos);
            mmx_dp_w16(&in, OBJ_X_SPEED, inputs[i].x_spd);
            mmx_dp_w16(&in, OBJ_Y_SPEED, inputs[i].y_spd);
            mmx_dp_w8(&in, OBJ_GRAVITY, inputs[i].grav);
            mmx_dp_w8(&in, OBJ_X_ACCEL, inputs[i].x_acc);
            if (!run_rom_routine(snes, &in, routines[r].addr, true, &expected)) {
                return false;
            }
            actual = in;
            routines[r].fn(&actual);
            if (!compare_states(routines[r].name, &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
                return false;
            }
        }
    }
    return true;
}

static bool test_slots(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        const char *name;
        uint32_t addr;
        void (*fn)(MmxState *);
        uint16_t base;
        uint16_t stride;
        uint16_t count;
    } finders[] = {
        {"item_table_find_free", 0x0282B9u, item_table_find_free, 0x1628, 0x30, 16},
        {"obj_list_1928_find_free", 0x0282D3u, obj_list_1928_find_free, 0x1928, 0x20, 31},
        {"obj_list_0c98_find_free", 0x0282EDu, obj_list_0c98_find_free, 0x0C98, 0x20, 12},
        {"obj_list_1d08_find_free", 0x028307u, obj_list_1d08_find_free, 0x1D08, 0x10, 16},
        {"enemy_table_find_free", 0x028321u, enemy_table_find_free, 0x0E68, 0x40, 15},
        {"player_shot_table_find_free", 0x02833Eu, player_shot_table_find_free, 0x1228, 0x40, 8},
        {"enemy_shot_table_find_free", 0x028358u, enemy_shot_table_find_free, 0x1428, 0x40, 8},
    };
    MmxState in, expected, actual;
    for (size_t f = 0; f < sizeof(finders) / sizeof(finders[0]); f++) {
        uint16_t fill_counts[3] = {0, (uint16_t)(finders[f].count / 2u), finders[f].count};
        for (size_t c = 0; c < 3; c++) {
            init_state(&in, rom, rom_size);
            in.db = 0x7E;
            for (uint16_t k = 0; k < fill_counts[c]; k++) {
                mmx_wram_w16(&in, (uint32_t)(finders[f].base + k * finders[f].stride), 0x0001u);
            }
            if (!run_rom_routine(snes, &in, finders[f].addr, true, &expected)) {
                return false;
            }
            actual = in;
            finders[f].fn(&actual);
            if (!compare_states(finders[f].name, &expected, &actual, REG_X | REG_DP | REG_DB | REG_FLAGS, in.sp)) {
                return false;
            }
        }
    }

    for (uint16_t idx = 0; idx < 8; idx += 2) {
        init_state(&in, rom, rom_size);
        in.db = 0x7E;
        in.x8 = false;
        in.x = idx;
        if (!run_rom_routine(snes, &in, 0x0282ACu, true, &expected)) {
            return false;
        }
        actual = in;
        object_find_free_indexed(&actual);
        if (!compare_states("object_find_free_indexed", &expected, &actual, REG_X | REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }

    static const RoutineEntry deleters[] = {
        {"object_delete_mark_record", 0x028372u, object_delete_mark_record},
        {"object_delete", 0x028387u, object_delete},
        {"object_delete_keep_record", 0x028398u, object_delete_keep_record},
        {"object_delete_clear_2c", 0x0283A3u, object_delete_clear_2c},
    };
    static const uint16_t spawn_addrs[] = {0x0000, 0x1F20};
    for (size_t d = 0; d < sizeof(deleters) / sizeof(deleters[0]); d++) {
        for (size_t s_idx = 0; s_idx < 2; s_idx++) {
            init_state(&in, rom, rom_size);
            in.dp = 0x0E68;
            in.db = 0x86;
            mmx_dp_w16(&in, OBJ_ACTIVE, 0x0201u);
            mmx_dp_w16(&in, OBJ_SUB_STATE, 0x0403u);
            mmx_dp_w16(&in, OBJ_SCREEN_FLAGS, 0x0605u);
            mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, spawn_addrs[s_idx]);
            mmx_dp_w16(&in, 0x2Cu, 0xABCDu);
            mmx_wram_w8(&in, 0x1F20u, 0x55u);
            if (!run_rom_routine(snes, &in, deleters[d].addr, true, &expected)) {
                return false;
            }
            actual = in;
            deleters[d].fn(&actual);
            if (!compare_states(deleters[d].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
                return false;
            }
        }
    }
    return true;
}

static bool test_visibility(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        uint16_t cam_x;
        uint16_t cam_y;
        uint16_t obj_x;
        uint16_t obj_y;
        uint8_t list_idx;
        uint8_t list_count;
    } cases[] = {
        {0x0100, 0x0100, 0x0180, 0x0160, 0x00, 0x00},
        {0x0100, 0x0100, 0x0180, 0x0160, 0x04, 0x05},
        {0x0100, 0x0100, 0x0180, 0x0160, 0x80, 0x02},
        {0x0100, 0x0100, 0x0180, 0x0160, 0x08, 0x20},
        {0x0100, 0x0100, 0x00B0, 0x0160, 0x02, 0x01},
        {0x0100, 0x0100, 0x0260, 0x0160, 0x06, 0x01},
        {0x0100, 0x0100, 0x0180, 0x0240, 0x0A, 0x01},
        {0x0100, 0x0100, 0x0500, 0x0500, 0x00, 0x00},
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68;
        in.db = 0x7E;
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, cases[i].cam_x);
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, cases[i].cam_y);
        mmx_dp_w16(&in, OBJ_X_POS, cases[i].obj_x);
        mmx_dp_w16(&in, OBJ_Y_POS, cases[i].obj_y);
        mmx_dp_w8(&in, OBJ_SPRITE_LIST, cases[i].list_idx);
        for (uint32_t k = 0; k < 6; k++) {
            mmx_wram_w8(&in, WRAM_SPRITE_LIST_COUNTS + k, cases[i].list_count);
        }

        if (!run_rom_routine(snes, &in, 0x02806Eu, true, &expected)) {
            return false;
        }
        actual = in;
        object_test_out_of_range(&actual);
        if (expected.c != actual.c || !compare_states("object_test_out_of_range", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            fprintf(stderr, "FAIL object_test_out_of_range: C expected=%d actual=%d\n", expected.c, actual.c);
            return false;
        }

        if (!run_rom_routine(snes, &in, 0x02808Fu, true, &expected)) {
            return false;
        }
        actual = in;
        object_update_visibility_wide(&actual);
        if (!compare_states("object_update_visibility_wide", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }

        if (!run_rom_routine(snes, &in, 0x0280B4u, true, &expected)) {
            return false;
        }
        actual = in;
        object_update_visibility(&actual);
        if (!compare_states("object_update_visibility", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    static const RoutineEntry adders[] = {
        {"object_add_sprite_list_0", 0x0280F6u, object_add_sprite_list_0},
        {"object_add_sprite_list_1", 0x02810Bu, object_add_sprite_list_1},
        {"object_add_sprite_list_2", 0x028120u, object_add_sprite_list_2},
        {"object_add_sprite_list_3", 0x028135u, object_add_sprite_list_3},
        {"object_add_sprite_list_4", 0x02814Au, object_add_sprite_list_4},
        {"object_add_sprite_list_5", 0x02815Fu, object_add_sprite_list_5},
    };
    for (size_t a = 0; a < 6; a++) {
        uint8_t cnts[2] = {0x03, 0x20};
        for (size_t c = 0; c < 2; c++) {
            init_state(&in, rom, rom_size);
            in.dp = 0x0EA8;
            in.db = 0x7E;
            mmx_wram_w8(&in, WRAM_SPRITE_LIST_COUNTS + (uint32_t)a, cnts[c]);
            if (!run_rom_routine(snes, &in, adders[a].addr, true, &expected)) {
                return false;
            }
            actual = in;
            adders[a].fn(&actual);
            if (!compare_states(adders[a].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
                return false;
            }
        }
    }
    return true;
}

static bool test_animation(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        uint8_t obj_anim;
        uint8_t anim_idx;
    } starts[] = {
        {0x00, 0x00},
        {0x00, 0x01},
        {0x01, 0x00},
        {0x05, 0x00},
        {0x10, 0x00},
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(starts) / sizeof(starts[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x7E;
        mmx_dp_w8(&in, OBJ_ANIM, starts[i].obj_anim);
        in.a = starts[i].anim_idx;
        if (!run_rom_routine(snes, &in, 0x048F07u, true, &expected)) {
            return false;
        }
        actual = in;
        object_anim_start(&actual);
        if (!compare_states("object_anim_start", &expected, &actual, REG_X | REG_Y | REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }

        for (int step = 0; step < 12; step++) {
            in = expected;
            if (!run_rom_routine(snes, &in, 0x048EEAu, true, &expected)) {
                return false;
            }
            actual = in;
            object_anim_advance(&actual);
            if (!compare_states("object_anim_advance", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
                return false;
            }
        }
    }
    return true;
}

static bool test_player_control(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const RoutineEntry simple[] = {
        {"player_set_sub_state_16", 0x049F19u, player_set_sub_state_16},
        {"player_set_sub_state_8", 0x049F7Eu, player_set_sub_state_8},
        {"player_freeze", 0x049F8Au, player_freeze},
        {"player_unfreeze", 0x049FB2u, player_unfreeze},
        {"player_set_sub_state_1c", 0x049FCEu, player_set_sub_state_1c},
        {"player_restore_sub_state_1c", 0x049FE1u, player_restore_sub_state_1c},
        {"player_set_sub_state_1e", 0x049FEBu, player_set_sub_state_1e},
        {"player_set_sub_state_46", 0x049FF7u, player_set_sub_state_46},
        {"player_clear_sub_state", 0x04A003u, player_clear_sub_state},
        {"player_set_sub_state_36", 0x04A00Du, player_set_sub_state_36},
        {"player_set_sub_state_34", 0x04A019u, player_set_sub_state_34},
        {"player_set_sub_state_38", 0x04A022u, player_set_sub_state_38},
        {"player_set_sub_state_3c", 0x04A02Bu, player_set_sub_state_3c},
        {"player_set_sub_state_3e", 0x04A034u, player_set_sub_state_3e},
        {"player_set_sub_state_40", 0x04A03Du, player_set_sub_state_40},
        {"player_set_sub_state_3a", 0x04A046u, player_set_sub_state_3a},
        {"player_set_sub_state_2e", 0x04A052u, player_set_sub_state_2e},
        {"player_set_sub_state_30", 0x04A066u, player_set_sub_state_30},
        {"player_set_sub_state_32", 0x04A075u, player_set_sub_state_32},
    };
    MmxState in, expected, actual;
    static const uint8_t sub_states[] = {0x04, 0x18, 0x1C};
    for (size_t r = 0; r < sizeof(simple) / sizeof(simple[0]); r++) {
        for (size_t s_idx = 0; s_idx < 3; s_idx++) {
            init_state(&in, rom, rom_size);
            in.db = 0x7E;
            in.a = 0x002Au;
            mmx_wram_w8(&in, WRAM_PLAYER_SUB_STATE, sub_states[s_idx]);
            mmx_wram_w8(&in, WRAM_PLAYER_STEP, 0x07u);
            mmx_wram_w8(&in, WRAM_PLAYER_SAVED_SUB_STATE, 0x0Au);
            mmx_wram_w8(&in, WRAM_PLAYER_SAVED_SUB_STATE_1C, 0x0Cu);
            mmx_wram_w8(&in, WRAM_PLAYER_SCRIPT_HOLD, 0x01u);
            mmx_wram_w8(&in, WRAM_PLAYER_INVULNERABLE, 0x03u);
            mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
            mmx_wram_w8(&in, WRAM_CHECKPOINT, 0x02u);
            if (!run_rom_routine(snes, &in, simple[r].addr, true, &expected)) {
                return false;
            }
            actual = in;
            simple[r].fn(&actual);
            if (!compare_states(simple[r].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
                return false;
            }
        }
    }

    static const struct {
        uint8_t health;
        uint8_t dmg;
        uint8_t upgrades;
    } dmg_cases[] = {
        {0x10, 0x00, 0x00},
        {0x10, 0x03, 0x00},
        {0x10, 0x03, 0x04},
        {0x10, 0x04, 0x04},
        {0x04, 0x04, 0x00},
        {0x02, 0x05, 0x00},
        {0x90, 0x05, 0x04},
    };
    static const RoutineEntry dmg_fns[] = {
        {"player_apply_hit_damage", 0x049F2Au, player_apply_hit_damage},
        {"player_take_damage", 0x049F2Fu, player_take_damage},
    };
    for (size_t d = 0; d < 2; d++) {
        for (size_t i = 0; i < sizeof(dmg_cases) / sizeof(dmg_cases[0]); i++) {
            init_state(&in, rom, rom_size);
            in.db = 0x7E;
            mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, dmg_cases[i].health);
            mmx_wram_w8(&in, WRAM_PLAYER_HIT_DAMAGE, dmg_cases[i].dmg);
            mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, dmg_cases[i].upgrades);
            mmx_wram_w8(&in, WRAM_PLAYER_SUB_STATE, 0x04u);
            mmx_wram_w8(&in, WRAM_PLAYER_STEP, 0x02u);
            if (!run_rom_routine(snes, &in, dmg_fns[d].addr, true, &expected)) {
                return false;
            }
            actual = in;
            dmg_fns[d].fn(&actual);
            if (!compare_states(dmg_fns[d].name, &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
                return false;
            }
        }
    }
    return true;
}

static bool test_input(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const uint8_t default_cfg[6] = {0x80, 0x40, 0x20, 0x10, 0x08, 0x04};
    static const struct {
        uint8_t a7;
        uint8_t a8;
        uint16_t prev_pad;
    } cases[] = {
        {0x00, 0x00, 0x0000},
        {0xFF, 0xFF, 0x0000},
        {0xC0, 0x8F, 0x0000},
        {0x3C, 0x5A, 0xFFFF},
        {0xAA, 0x55, 0x1234},
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0000;
        in.db = 0x7E;
        for (uint32_t k = 0; k < 6; k++) {
            mmx_wram_w8(&in, WRAM_BUTTON_CONFIG + k, default_cfg[k]);
        }
        mmx_wram_w8(&in, 0x00A7u, cases[i].a7);
        mmx_wram_w8(&in, 0x00A8u, cases[i].a8);
        mmx_wram_w16(&in, WRAM_PLAYER_PAD_DATA, cases[i].prev_pad);
        if (!run_rom_routine(snes, &in, 0x00E543u, false, &expected)) {
            return false;
        }
        actual = in;
        player_pad_update(&actual);
        if (!compare_states("player_pad_update", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_checkpoint(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        uint8_t level_id;
        uint8_t checkpoint;
    } cases[] = {
        {0x00, 0x00},
        {0x00, 0x01},
        {0x01, 0x00},
        {0x04, 0x01},
        {0x07, 0x00},
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x86;
        mmx_wram_w8(&in, WRAM_LEVEL_ID, cases[i].level_id);
        mmx_wram_w8(&in, WRAM_CHECKPOINT, cases[i].checkpoint);

        if (!run_rom_routine(snes, &in, 0x00E673u, true, &expected)) {
            return false;
        }
        actual = in;
        checkpoint_place_object_long(&actual);
        if (!compare_states("checkpoint_place_object_long", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }

        if (!run_rom_routine(snes, &in, 0x00E5F7u, false, &expected)) {
            return false;
        }
        actual = in;
        checkpoint_place_cameras(&actual);
        if (!compare_states("checkpoint_place_cameras", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_palette(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        uint8_t level_id;
        uint8_t variant;
        uint8_t weap8;
        uint8_t weap14;
    } cases[] = {
        {0x00, 0x00, 0x00, 0x00},
        {0x01, 0x00, 0x00, 0x00},
        {0x04, 0x00, 0x00, 0x00},
        {0x04, 0x00, 0x00, 0x40},
        {0x06, 0x00, 0x00, 0x00},
        {0x06, 0x00, 0x40, 0x00},
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x86;
        mmx_wram_w8(&in, WRAM_LEVEL_ID, cases[i].level_id);
        mmx_wram_w8(&in, WRAM_STAGE_PALETTE_VARIANT, cases[i].variant);
        mmx_wram_w8(&in, WRAM_WEAPON_ENERGY + 8u, cases[i].weap8);
        mmx_wram_w8(&in, WRAM_WEAPON_ENERGY + 14u, cases[i].weap14);
        if (!run_rom_routine(snes, &in, 0x00B4DDu, true, &expected)) {
            return false;
        }
        actual = in;
        stage_palettes_load_long(&actual);
        if (!compare_states("stage_palettes_load_long", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_face_player(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        uint16_t px;
        uint16_t ox;
        uint8_t attr;
    } cases[] = {
        {0x0100, 0x0200, 0x00},
        {0x0200, 0x0100, 0x40},
        {0x0150, 0x0150, 0x45},
        {0x0010, 0x0300, 0x83},
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68;
        in.db = 0x7E;
        mmx_wram_w16(&in, WRAM_PLAYER_X_POS, cases[i].px);
        mmx_dp_w16(&in, OBJ_X_POS, cases[i].ox);
        mmx_dp_w8(&in, OBJ_ATTR, cases[i].attr);
        if (!run_rom_routine(snes, &in, 0x04ACA5u, true, &expected)) {
            return false;
        }
        actual = in;
        object_face_player(&actual);
        if (!compare_states("object_face_player", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_collision(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        uint16_t ax, ay;
        uint8_t a_attr;
        uint16_t a_hb;
        uint16_t bx, by;
        uint8_t b_attr;
        uint16_t b_hb;
    } cases[] = {
        {0x0100, 0x0100, 0x00, 0x0000, 0x0100, 0x0100, 0x00, 0x0000},
        {0x0100, 0x0100, 0x00, 0x8000, 0x0105, 0x0105, 0x00, 0x8000},
        {0x0100, 0x0100, 0x40, 0x8000, 0x0105, 0x0105, 0x40, 0x8000},
        {0x0100, 0x0100, 0x00, 0x8000, 0x0180, 0x0100, 0x00, 0x8000},
        {0x0100, 0x0100, 0x00, 0x8000, 0x0100, 0x0180, 0x00, 0x8000},
        {0x0110, 0x0110, 0x00, 0x8000, 0x0108, 0x0108, 0x00, 0x8000},
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68;
        in.db = 0x86;
        in.x8 = false;
        in.x = 0x0EA8;
        mmx_dp_w16(&in, OBJ_X_POS, cases[i].ax);
        mmx_dp_w16(&in, OBJ_Y_POS, cases[i].ay);
        mmx_dp_w8(&in, OBJ_ATTR, cases[i].a_attr);
        mmx_dp_w16(&in, OBJ_HITBOX, cases[i].a_hb);
        mmx_wram_w16(&in, 0x0EA8u + OBJ_X_POS, cases[i].bx);
        mmx_wram_w16(&in, 0x0EA8u + OBJ_Y_POS, cases[i].by);
        mmx_wram_w8(&in, 0x0EA8u + OBJ_ATTR, cases[i].b_attr);
        mmx_wram_w16(&in, 0x0EA8u + OBJ_HITBOX, cases[i].b_hb);
        if (!run_rom_routine(snes, &in, 0x049C0Eu, true, &expected)) {
            return false;
        }
        actual = in;
        object_test_hitbox_overlap(&actual);
        if (expected.c != actual.c || !compare_states("object_test_hitbox_overlap", &expected, &actual, REG_X | REG_Y | REG_DP | REG_DB, in.sp)) {
            fprintf(stderr, "FAIL object_test_hitbox_overlap: C expected=%d actual=%d\n", expected.c, actual.c);
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68;
    in.db = 0x86;
    mmx_dp_w8(&in, 0x27u, 0x10u);
    mmx_dp_w8(&in, OBJ_SCREEN_FLAGS, 0x81u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
    mmx_wram_w8(&in, 0x0EA8u + OBJ_ACTIVE, 0x01u);
    mmx_wram_w8(&in, 0x0EA8u + OBJ_TYPE, 0x22u);
    mmx_wram_w16(&in, 0x0EA8u + OBJ_X_POS, 0x0102u);
    mmx_wram_w16(&in, 0x0EA8u + OBJ_Y_POS, 0x0102u);
    mmx_wram_w16(&in, 0x0EA8u + OBJ_HITBOX, 0x8000u);
    if (!run_rom_routine(snes, &in, 0x049B7Eu, true, &expected)) {
        return false;
    }
    actual = in;
    enemy_test_other_enemies(&actual);
    if (!compare_states("enemy_test_other_enemies", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68;
    in.db = 0x86;
    mmx_dp_w8(&in, OBJ_SCREEN_FLAGS, 0x81u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
    mmx_wram_w8(&in, 0x1428u + OBJ_ACTIVE, 0x01u);
    mmx_wram_w8(&in, 0x1428u + 0x28u, 0x01u);
    mmx_wram_w16(&in, 0x1428u + OBJ_X_POS, 0x0102u);
    mmx_wram_w16(&in, 0x1428u + OBJ_Y_POS, 0x0102u);
    mmx_wram_w16(&in, 0x1428u + OBJ_HITBOX, 0x8000u);
    if (!run_rom_routine(snes, &in, 0x049BC8u, true, &expected)) {
        return false;
    }
    actual = in;
    object_test_enemy_shots(&actual);
    if (!compare_states("object_test_enemy_shots", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }
    return true;
}

static bool test_palette_cycle_and_tiles(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;
    for (uint8_t idx = 0; idx < 3; idx++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x1928;
        in.db = 0x86;
        in.a = idx;
        if (!run_rom_routine(snes, &in, 0x048F7Du, true, &expected)) {
            return false;
        }
        actual = in;
        palette_cycle_start(&actual);
        if (!compare_states("palette_cycle_start", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }

        for (int step = 0; step < 10; step++) {
            in = expected;
            if (!run_rom_routine(snes, &in, 0x048F52u, true, &expected)) {
                return false;
            }
            actual = in;
            palette_cycle_update(&actual);
            if (!compare_states("palette_cycle_update", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
                return false;
            }
        }
    }

    static const uint8_t frames[] = {0x00, 0x80, 0x81, 0x82};
    static const uint8_t queued[] = {0x00, 0xE0, 0xE8, 0xF0, 0xF8};
    for (size_t i = 0; i < sizeof(frames) * sizeof(queued); i++) {
        init_state(&in, rom, rom_size);
        mmx_wram_w8(&in, WRAM_VRAM_QUEUE_SIZE, queued[i / sizeof(frames)]);
        in.dp = 0x0BA8;
        in.db = 0x7E;
        mmx_dp_w8(&in, OBJ_GFX_SET, 0x00u);
        mmx_dp_w8(&in, OBJ_FRAME, frames[i % sizeof(frames)]);
        mmx_dp_w8(&in, OBJ_FRAME + 1u, 0x20u);
        mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA597u);
        mmx_wram_w16(&in, WRAM_GFX_SET_DEST, 0x4000u);
        if (!run_rom_routine(snes, &in, 0x048FCAu, true, &expected)) {
            return false;
        }
        actual = in;
        object_queue_sprite_tiles(&actual);
        if (!compare_states("object_queue_sprite_tiles", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_sound_queue(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        const char *name;
        uint32_t addr;
        bool is_long;
        void (*fn)(MmxState *);
    } fns[] = {
        {"apu_queue_command_ff", 0x008867u, false, apu_queue_command_ff},
        {"apu_queue_command_fe", 0x00886Du, false, apu_queue_command_fe},
        {"apu_queue_command_f6", 0x008873u, false, apu_queue_command_f6},
        {"apu_queue_stop_all", 0x008879u, false, apu_queue_stop_all},
        {"apu_queue_command_long", 0x00887Fu, true, apu_queue_command_long},
        {"apu_queue_sound", 0x00888Bu, false, apu_queue_sound},
        {"apu_queue_command", 0x00888Fu, false, apu_queue_command},
        {"apu_queue_sound_long", 0x0088CDu, true, apu_queue_sound_long},
    };
    MmxState in, expected, actual;
    static const uint8_t wr_ptrs[] = {0x00, 0x04, 0x1E};
    for (size_t f = 0; f < sizeof(fns) / sizeof(fns[0]); f++) {
        for (size_t w = 0; w < 3; w++) {
            init_state(&in, rom, rom_size);
            in.db = 0x7E;
            in.a = 0x0025u;
            in.y = 0x0012u;
            mmx_wram_w8(&in, WRAM_APU_QUEUE_WRITE, wr_ptrs[w]);
            if (!run_rom_routine(snes, &in, fns[f].addr, fns[f].is_long, &expected)) {
                return false;
            }
            actual = in;
            fns[f].fn(&actual);
            if (!compare_states(fns[f].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
                return false;
            }
        }
    }

    static const struct {
        uint16_t ox;
        uint16_t px;
    } pan_cases[] = {
        {0x0100, 0x0100},
        {0x0120, 0x0100},
        {0x0300, 0x0100},
        {0x00E0, 0x0100},
        {0x0000, 0x0300},
    };
    for (size_t i = 0; i < sizeof(pan_cases) / sizeof(pan_cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68;
        in.db = 0x7E;
        in.a = 0x0017u;
        mmx_dp_w16(&in, OBJ_X_POS, pan_cases[i].ox);
        mmx_wram_w16(&in, WRAM_PLAYER_X_POS, pan_cases[i].px);
        mmx_wram_w8(&in, WRAM_APU_QUEUE_WRITE, 0x1Eu);
        if (!run_rom_routine(snes, &in, 0x0088A2u, true, &expected)) {
            return false;
        }
        actual = in;
        apu_queue_sound_at_object_long(&actual);
        if (!compare_states("apu_queue_sound_at_object_long", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_terrain_probe(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;
    init_state(&in, rom, rom_size);
    in.dp = 0x0000;
    in.db = 0x7E;
    in.m8 = false;
    in.x8 = false;
    mmx_wram_w16(&in, WRAM_SCRATCH + 0u, 0x0134u);
    mmx_wram_w16(&in, WRAM_SCRATCH + 2u, 0x0258u);
    mmx_wram_w8(&in, 0xE800u + 0x0041u, 0x03u);
    mmx_wram_w8(&in, 0xEC00u + 0x0041u, 0x05u);
    if (!run_rom_routine(snes, &in, 0x049156u, true, &expected)) {
        return false;
    }
    actual = in;
    block_map_offset_at_long(&actual);
    if (!compare_states("block_map_offset_at_long", &expected, &actual, REG_X | REG_DP | REG_DB, in.sp)) {
        return false;
    }

    if (!run_rom_routine(snes, &in, 0x04915Eu, false, &expected)) {
        return false;
    }
    actual = in;
    block_map_layer2_offset_at(&actual);
    if (!compare_states("block_map_layer2_offset_at", &expected, &actual, REG_X | REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68;
    in.db = 0x7E;
    mmx_wram_w16(&in, WRAM_SCRATCH + 0u, 0x0134u);
    mmx_wram_w16(&in, WRAM_SCRATCH + 2u, 0x0258u);
    mmx_wram_w16(&in, WRAM_SCRATCH + 8u, 0x0042u);
    mmx_wram_w8(&in, 0xE800u + 0x0041u, 0x03u);
    if (!run_rom_routine(snes, &in, 0x049111u, true, &expected)) {
        return false;
    }
    actual = in;
    block_map_write_long(&actual);
    if (!compare_states("block_map_write_long", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    in = expected;
    if (!run_rom_routine(snes, &in, 0x049129u, true, &expected)) {
        return false;
    }
    actual = in;
    block_map_inc_long(&actual);
    if (!compare_states("block_map_inc_long", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    static const int8_t probes[][2] = {{0, 0}, {12, -8}, {-12, 16}};
    for (size_t i = 0; i < sizeof(probes) / sizeof(probes[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x7E;
        mmx_dp_w16(&in, OBJ_X_POS, 0x0134u);
        mmx_dp_w16(&in, OBJ_Y_POS, 0x0258u);
        mmx_dp_w8(&in, OBJ_PROBE_X, (uint8_t)probes[i][0]);
        mmx_dp_w8(&in, OBJ_PROBE_Y, (uint8_t)probes[i][1]);
        mmx_wram_w8(&in, 0xE800u + 0x0041u, 0x02u);
        mmx_wram_w16(&in, WRAM_LAYER1_BLOCK_MAP + 0x04A6u, 0x0007u);
        mmx_wram_w16(&in, WRAM_STAGE_COLLISION_PTR, 0xC000u);
        mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x7Eu);
        mmx_wram_w8(&in, 0xC007u, 0x38u);
        if (!run_rom_routine(snes, &in, 0x0490A0u, true, &expected)) {
            return false;
        }
        actual = in;
        object_probe_tile_long(&actual);
        if (!compare_states("object_probe_tile_long", &expected, &actual, REG_A | REG_Y | REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_walls_and_slopes(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;
    static const uint8_t vtiles[] = {0x00, 0x01, 0x03, 0x05, 0x09, 0x0D};
    for (size_t i = 0; i < sizeof(vtiles) / sizeof(vtiles[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68;
        in.db = 0x86;
        mmx_dp_w8(&in, OBJ_VERTICAL_TILE, vtiles[i]);
        if (!run_rom_routine(snes, &in, 0x049AABu, true, &expected)) {
            return false;
        }
        actual = in;
        object_floor_slope_class(&actual);
        if ((expected.a & 0xFFu) != (actual.a & 0xFFu) || !compare_states("object_floor_slope_class", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }

        static const uint16_t xspds[] = {0x0000, 0x0100, 0xFF00};
        for (size_t j = 0; j < 3; j++) {
            init_state(&in, rom, rom_size);
            in.dp = 0x0E68;
            in.db = 0x86;
            mmx_dp_w8(&in, OBJ_VERTICAL_TILE, vtiles[i]);
            mmx_dp_w16(&in, OBJ_X_SPEED, xspds[j]);
            mmx_dp_w8(&in, OBJ_ATTR, (j == 0) ? 0x40u : 0x00u);
            if (!run_rom_routine(snes, &in, 0x049ACDu, true, &expected)) {
                return false;
            }
            actual = in;
            object_floor_slope_index(&actual);
            if ((expected.a & 0xFFu) != (actual.a & 0xFFu) || !compare_states("object_floor_slope_index", &expected, &actual, REG_DP | REG_DB, in.sp)) {
                return false;
            }
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68;
    in.db = 0x86;
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0104u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0102u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0x8000u);
    if (!run_rom_routine(snes, &in, 0x049A02u, true, &expected)) {
        return false;
    }
    actual = in;
    object_mark_player_contact_always(&actual);
    if (!compare_states("object_mark_player_contact_always", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    static const struct {
        const char *name;
        uint32_t addr;
        void (*fn)(MmxState *);
    } touches[] = {
        { "object_mark_player_contact_always_y", 0x049A02u, object_mark_player_contact_always },
        { "object_solid_push_player_y", 0x02D7D7u, object_solid_push_player },
    };
    static const int16_t gaps[] = { -0x18, -0x10, -8, -2, 0, 2, 8, 0x10, 0x18 };
    for (size_t i = 0u; i < 2u * 2u * 9u * 9u; i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68u;
        in.db = 0x86u;
        in.x8 = i % 2u == 0u;
        in.y = in.x8 ? 0x0042u : 0x1742u;
        mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
        mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
        mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
        mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
        mmx_wram_w16(&in, WRAM_PLAYER_X_POS, (uint16_t)(0x0100 + gaps[i / 4u % 9u]));
        mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, (uint16_t)(0x0100 + gaps[i / 36u]));
        mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0x8000u);
        if (!run_rom_routine(snes, &in, touches[i / 2u % 2u].addr, true, &expected)) {
            return false;
        }
        actual = in;
        touches[i / 2u % 2u].fn(&actual);
        if (!compare_states(touches[i / 2u % 2u].name, &expected, &actual, REG_Y | REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    static const uint8_t tile_vals[] = {0x00, 0x35, 0x36, 0x3C};
    for (size_t i = 0; i < sizeof(tile_vals) / sizeof(tile_vals[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x86;
        mmx_dp_w16(&in, OBJ_X_POS, 0x0134u);
        mmx_dp_w16(&in, OBJ_Y_POS, 0x0258u);
        mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
        mmx_wram_w16(&in, WRAM_STAGE_COLLISION_PTR, 0xC000u);
        mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x7Eu);
        mmx_wram_w8(&in, 0xC000u, tile_vals[i]);
        if (!run_rom_routine(snes, &in, 0x049A24u, true, &expected)) {
            return false;
        }
        actual = in;
        player_test_wall_near(&actual);
        if (expected.c != actual.c || expected.v != actual.v || (expected.y & 0xFFu) != (actual.y & 0xFFu) ||
            !compare_states("player_test_wall_near", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            fprintf(stderr, "FAIL player_test_wall_near: C=%d/%d V=%d/%d Y=$%02X/$%02X\n",
                    expected.c, actual.c, expected.v, actual.v, expected.y & 0xFFu, actual.y & 0xFFu);
            return false;
        }
    }
    return true;
}

static bool test_angles(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        uint16_t ox, oy, px, py;
    } cases[] = {
        {0x0100, 0x0100, 0x0180, 0x0100},
        {0x0100, 0x0100, 0x0180, 0x0080},
        {0x0100, 0x0100, 0x0080, 0x0080},
        {0x0100, 0x0100, 0x0080, 0x0180},
        {0x0100, 0x0100, 0x0180, 0x0180},
        {0x0100, 0x0100, 0x0110, 0x0150},
        {0x0100, 0x0100, 0x0100, 0x0100},
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68;
        in.db = 0x86;
        mmx_dp_w16(&in, OBJ_X_POS, cases[i].ox);
        mmx_dp_w16(&in, OBJ_Y_POS, cases[i].oy);
        mmx_wram_w16(&in, WRAM_PLAYER_X_POS, cases[i].px);
        mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, cases[i].py);
        if (!run_rom_routine(snes, &in, 0x04A081u, true, &expected)) {
            return false;
        }
        actual = in;
        object_angle_to_player(&actual);
        if ((expected.a & 0xFFu) != (actual.a & 0xFFu) || !compare_states("object_angle_to_player", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            fprintf(stderr, "FAIL object_angle_to_player: A expected=$%02X actual=$%02X\n",
                    expected.a & 0xFFu, actual.a & 0xFFu);
            return false;
        }
    }
    return true;
}

static bool test_table_helpers(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    init_state(&in, rom, rom_size);
    in.db = 0x7E;
    for (uint16_t k = 0; k < 15; k++) {
        uint16_t slot = (uint16_t)(0x0E68u + k * 0x40u);
        mmx_wram_w16(&in, slot + OBJ_ACTIVE, 0x0101u);
        mmx_wram_w16(&in, slot + OBJ_SUB_STATE, 0x0202u);
        mmx_wram_w16(&in, slot + 0x27u, 0x0303u);
        mmx_wram_w16(&in, slot + OBJ_SCREEN_FLAGS, 0x0404u);
        mmx_wram_w8(&in, slot + OBJ_TYPE, (k == 3) ? 0x48u : 0x11u);
    }
    if (!run_rom_routine(snes, &in, 0x04A18Cu, true, &expected)) {
        return false;
    }
    actual = in;
    enemy_table_clear(&actual);
    if (!compare_states("enemy_table_clear", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    if (!run_rom_routine(snes, &in, 0x04A1ABu, true, &expected)) {
        return false;
    }
    actual = in;
    enemy_table_clear_except_storm_eagle_platform(&actual);
    if (!compare_states("enemy_table_clear_except_storm_eagle_platform", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    in.dp = 0x0E68u;
    mmx_dp_w8(&in, OBJ_TYPE, 0x11u);
    if (!run_rom_routine(snes, &in, 0x04A1D5u, true, &expected)) {
        return false;
    }
    actual = in;
    enemy_table_collect_same_type(&actual);
    if ((expected.y & 0xFFu) != (actual.y & 0xFFu) || !compare_states("enemy_table_collect_same_type", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x1D08u;
    in.db = 0x7E;
    for (uint16_t k = 0; k < 6; k++) {
        uint16_t slot = (uint16_t)(0x1D08u + k * 0x10u);
        mmx_wram_w16(&in, slot + OBJ_ACTIVE, 0x0001u);
        mmx_wram_w8(&in, slot + OBJ_TYPE, (k % 2 == 0) ? 0x05u : 0x09u);
    }
    if (!run_rom_routine(snes, &in, 0x04A20Au, true, &expected)) {
        return false;
    }
    actual = in;
    obj_list_1d08_collect_same_type(&actual);
    if ((expected.y & 0xFFu) != (actual.y & 0xFFu) || !compare_states("obj_list_1d08_collect_same_type", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x1928u;
    in.db = 0x7E;
    for (uint16_t k = 0; k < 6; k++) {
        uint16_t slot = (uint16_t)(0x1928u + k * 0x20u);
        mmx_wram_w16(&in, slot + OBJ_ACTIVE, 0x0001u);
        mmx_wram_w8(&in, slot + OBJ_TYPE, (k % 2 == 0) ? 0x07u : 0x08u);
    }
    if (!run_rom_routine(snes, &in, 0x04A23Fu, true, &expected)) {
        return false;
    }
    actual = in;
    obj_list_1928_collect_same_type(&actual);
    if ((expected.y & 0xFFu) != (actual.y & 0xFFu) || !compare_states("obj_list_1928_collect_same_type", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.db = 0x7E;
    for (uint16_t k = 0; k < 16; k++) {
        uint16_t slot = (uint16_t)(0x1628u + k * 0x30u);
        mmx_wram_w16(&in, slot + OBJ_ACTIVE, 0x0101u);
        mmx_wram_w16(&in, slot + OBJ_SUB_STATE, 0x0202u);
        mmx_wram_w16(&in, slot + OBJ_SCREEN_FLAGS, 0x0303u);
    }
    if (!run_rom_routine(snes, &in, 0x04A274u, true, &expected)) {
        return false;
    }
    actual = in;
    item_table_clear(&actual);
    if (!compare_states("item_table_clear", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.db = 0x7E;
    for (uint16_t k = 0; k < 8; k++) {
        uint16_t slot = (uint16_t)(0x1428u + k * 0x40u);
        mmx_wram_w16(&in, slot + OBJ_ACTIVE, 0x0101u);
        mmx_wram_w16(&in, slot + OBJ_SUB_STATE, 0x0202u);
        mmx_wram_w16(&in, slot + OBJ_SCREEN_FLAGS, 0x0303u);
    }
    if (!run_rom_routine(snes, &in, 0x04A290u, true, &expected)) {
        return false;
    }
    actual = in;
    enemy_shot_table_clear(&actual);
    if (!compare_states("enemy_shot_table_clear", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }
    return true;
}

static bool test_camera_shake(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const RoutineEntry fns[] = {
        {"camera_shake_x_start", 0x04A316u, camera_shake_x_start},
        {"camera_shake_x_start_at", 0x04A31Fu, camera_shake_x_start_at},
        {"camera_shake_y_start", 0x04A338u, camera_shake_y_start},
        {"camera_shake_y_start_at", 0x04A341u, camera_shake_y_start_at},
    };
    MmxState in, expected, actual;
    for (size_t i = 0; i < sizeof(fns) / sizeof(fns[0]); i++) {
        init_state(&in, rom, rom_size);
        in.db = 0x7E;
        in.a = 0x0018u;
        in.x = 0x0005u;
        in.y = 0x0002u;
        mmx_wram_w8(&in, WRAM_CAMERA_SHAKE_FLAGS, 0x04u);
        if (!run_rom_routine(snes, &in, fns[i].addr, true, &expected)) {
            return false;
        }
        actual = in;
        fns[i].fn(&actual);
        if (!compare_states(fns[i].name, &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_effects(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    init_state(&in, rom, rom_size);
    in.dp = 0x1228;
    in.db = 0x7E;
    mmx_dp_w16(&in, 0x33u, 0x0120u);
    mmx_dp_w16(&in, 0x35u, 0x0140u);
    if (!run_rom_routine(snes, &in, 0x04A524u, true, &expected)) {
        return false;
    }
    actual = in;
    shot_spawn_hit_effect(&actual);
    if (!compare_states("shot_spawn_hit_effect", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68;
    in.db = 0x7E;
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0160u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0150u);
    if (!run_rom_routine(snes, &in, 0x04A4B5u, true, &expected)) {
        return false;
    }
    actual = in;
    object_spawn_effect_here(&actual);
    if (!compare_states("object_spawn_effect_here", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68;
    in.db = 0x7E;
    mmx_dp_w16(&in, OBJ_X_POS, 0x0200u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0180u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x01C0u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x3456u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x04u);
    mmx_wram_w16(&in, WRAM_SCRATCH + 0u, 0xFFF0u);
    mmx_wram_w16(&in, WRAM_SCRATCH + 2u, 0xFFF0u);
    mmx_wram_w16(&in, WRAM_SCRATCH + 4u, 0x001Fu);
    mmx_wram_w16(&in, WRAM_SCRATCH + 6u, 0x001Fu);
    mmx_wram_w8(&in, WRAM_SCRATCH + 8u, 0x03u);
    if (!run_rom_routine(snes, &in, 0x04A4D0u, true, &expected)) {
        return false;
    }
    actual = in;
    object_spawn_effect_random(&actual);
    if (!compare_states("object_spawn_effect_random", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }
    return true;
}

static bool test_collision_full(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68;
    in.db = 0x86;
    in.x8 = false;
    in.x = 0x1228;
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
    mmx_wram_w16(&in, 0x1228u + OBJ_X_POS, 0x0104u);
    mmx_wram_w16(&in, 0x1228u + OBJ_Y_POS, 0x0104u);
    mmx_wram_w16(&in, 0x1228u + OBJ_HITBOX, 0x8000u);
    if (!run_rom_routine(snes, &in, 0x04A54Eu, true, &expected)) {
        return false;
    }
    actual = in;
    object_hitbox_overlap_center(&actual);
    if (!compare_states("object_hitbox_overlap_center", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    for (int mode = 0; mode < 2; mode++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68;
        in.db = 0x86;
        mmx_dp_w8(&in, 0x26u, 0x04u);
        mmx_dp_w8(&in, 0x27u, 0x10u);
        mmx_dp_w8(&in, OBJ_SCREEN_FLAGS, 0x81u);
        mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
        mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
        mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
        if (mode == 0) {
            mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
            mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0102u);
            mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0102u);
            mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0x8000u);
        } else {
            mmx_wram_w8(&in, WRAM_PLAYER_HIT_IMMUNE, 0x01u);
            mmx_wram_w8(&in, WRAM_RIDE_ARMOR_EXISTS, 0x01u);
            mmx_wram_w8(&in, 0x0E3Fu, 0x10u);
            mmx_wram_w16(&in, 0x0E18u + OBJ_X_POS, 0x0102u);
            mmx_wram_w16(&in, 0x0E18u + OBJ_Y_POS, 0x0102u);
            mmx_wram_w16(&in, 0x0E18u + OBJ_HITBOX, 0x8000u);
        }
        if (!run_rom_routine(snes, &in, 0x049B03u, true, &expected)) {
            return false;
        }
        actual = in;
        enemy_contact_damage(&actual);
        if ((expected.a & 0xFFu) != (actual.a & 0xFFu) || !compare_states("enemy_contact_damage", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    static const uint8_t hp_vals[] = {0x10u, 0x01u};
    for (size_t i = 0; i < 2; i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68;
        in.db = 0x86;
        mmx_dp_w8(&in, 0x27u, hp_vals[i]);
        mmx_dp_w8(&in, 0x28u, 0x01u);
        mmx_dp_w8(&in, OBJ_SCREEN_FLAGS, 0x81u);
        mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
        mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
        mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
        mmx_wram_w8(&in, 0x1228u + OBJ_ACTIVE, 0x01u);
        mmx_wram_w8(&in, 0x1228u + OBJ_TYPE, 0x00u);
        mmx_wram_w16(&in, 0x1228u + OBJ_X_POS, 0x0102u);
        mmx_wram_w16(&in, 0x1228u + OBJ_Y_POS, 0x0102u);
        mmx_wram_w16(&in, 0x1228u + OBJ_HITBOX, 0x8000u);
        if (!run_rom_routine(snes, &in, 0x049B43u, true, &expected)) {
            return false;
        }
        actual = in;
        enemy_test_player_shots(&actual);
        if ((expected.a & 0xFFu) != (actual.a & 0xFFu) || expected.v != actual.v ||
            !compare_states("enemy_test_player_shots", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68;
    in.db = 0x86;
    mmx_dp_w8(&in, 0x27u, 0x10u);
    mmx_dp_w8(&in, 0x28u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
    mmx_wram_w8(&in, WRAM_SHOT_FIRED_TYPE, 0x01u);
    if (!run_rom_routine(snes, &in, 0x049DCDu, true, &expected)) {
        return false;
    }
    actual = in;
    object_take_hit_from_fired_shot(&actual);
    if (!compare_states("object_take_hit_from_fired_shot", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }
    return true;
}

static bool test_dma_and_weapon_switch(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    in.x = 0x0030u;
    in.y = 0x0046u;
    if (!run_rom_routine(snes, &in, 0x028000u, true, &expected)) {
        return false;
    }
    actual = in;
    palette_load_set_at(&actual);
    if (!compare_states("palette_load_set_at", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    in.x8 = false;
    in.y = 0x0102u;
    if (!run_rom_routine(snes, &in, 0x028011u, true, &expected)) {
        return false;
    }
    actual = in;
    palette_load_set(&actual);
    if (!compare_states("palette_load_set", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    in.y = 0x0040u;
    if (!run_rom_routine(snes, &in, 0x008A7Bu, true, &expected)) {
        return false;
    }
    actual = in;
    vram_dma_list_queue_long(&actual);
    if (!compare_states("vram_dma_list_queue_long", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.db = 0x86;
    mmx_wram_w8(&in, WRAM_PLAYER_WEAPON, 0x06u);
    mmx_wram_w8(&in, WRAM_PLAYER_SHOT_COUNT, 0x02u);
    mmx_wram_w8(&in, WRAM_PLAYER_DASH_SHOT_COUNT, 0x01u);
    mmx_wram_w8(&in, WRAM_PLAYER_CHARGE_SHOT_COUNT, 0x01u);
    mmx_wram_w8(&in, WRAM_PLAYER_HADOUKEN_COUNT, 0x01u);
    mmx_wram_w8(&in, WRAM_PLAYER_CONTACT_IMMUNE, 0x01u);
    mmx_wram_w8(&in, WRAM_PLAYER_SHOT_INVULNERABLE, 0x01u);
    mmx_wram_w8(&in, 0x1F31u, 0x01u);
    for (uint16_t k = 0; k < 8; k++) {
        uint16_t slot = (uint16_t)(0x1228u + k * 0x40u);
        mmx_wram_w16(&in, slot + OBJ_ACTIVE, 0x0101u);
        mmx_wram_w8(&in, slot + OBJ_TYPE, (k == 2) ? 0x1Bu : 0x01u);
    }
    for (uint16_t k = 0; k < 12; k++) {
        uint16_t slot = (uint16_t)(0x0C98u + k * 0x20u);
        mmx_wram_w16(&in, slot + OBJ_ACTIVE, 0x0101u);
        mmx_wram_w8(&in, slot + OBJ_TYPE, (k == 1) ? 0x01u : 0x02u);
    }
    if (!run_rom_routine(snes, &in, 0x04A2ACu, true, &expected)) {
        return false;
    }
    actual = in;
    player_shots_cancel(&actual);
    if (!compare_states("player_shots_cancel", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    static const struct {
        uint8_t cur_weap;
        uint8_t pad_held;
        uint8_t pad_new;
    } sw_cases[] = {
        {0x00, 0x00, 0x10},
        {0x02, 0x00, 0x20},
        {0x06, 0x30, 0x00},
        {0x00, 0x00, 0x20},
        {0x10, 0x00, 0x10},
    };
    for (size_t i = 0; i < sizeof(sw_cases) / sizeof(sw_cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x86;
        mmx_dp_w8(&in, PLAYER_WEAPON, sw_cases[i].cur_weap);
        mmx_dp_w8(&in, PLAYER_PAD, sw_cases[i].pad_held);
        mmx_dp_w8(&in, PLAYER_PAD + 4u, sw_cases[i].pad_new);
        mmx_wram_w8(&in, WRAM_WEAPON_ENERGY + 1u, 0x40u);
        mmx_wram_w8(&in, WRAM_WEAPON_ENERGY + 5u, 0x40u);
        mmx_wram_w8(&in, WRAM_WEAPON_ENERGY + 15u, 0x40u);
        if (!run_rom_routine(snes, &in, 0x0199D3u, false, &expected)) {
            return false;
        }
        actual = in;
        player_weapon_switch(&actual);
        if (!compare_states("player_weapon_switch", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_player_enter_and_dash(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    static const uint8_t wall_tiles[] = {0x00, 0x35};
    for (size_t i = 0; i < 2; i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x86;
        mmx_dp_w16(&in, OBJ_X_POS, 0x0134u);
        mmx_dp_w16(&in, OBJ_Y_POS, 0x0258u);
        mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
        mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
        mmx_wram_w16(&in, WRAM_STAGE_COLLISION_PTR, 0xC000u);
        mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x7Eu);
        mmx_wram_w8(&in, 0xC000u, wall_tiles[i]);
        if (!run_rom_routine(snes, &in, 0x0499AFu, true, &expected)) {
            return false;
        }
        actual = in;
        player_test_wall_ahead(&actual);
        if (expected.c != actual.c || !compare_states("player_test_wall_ahead", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    static const RoutineEntry enters[] = {
        {"player_set_state_speed", 0x019934u, player_set_state_speed},
        {"player_face_dpad", 0x019580u, player_face_dpad},
        {"player_enter_stand", 0x0195D6u, player_enter_stand},
        {"player_enter_walk", 0x0195E1u, player_enter_walk},
        {"player_enter_jump", 0x0195ECu, player_enter_jump},
        {"player_enter_fall", 0x019662u, player_enter_fall},
        {"player_enter_land", 0x01966Fu, player_enter_land},
        {"player_enter_hurt", 0x019686u, player_enter_hurt},
        {"player_enter_wall_kick", 0x019691u, player_enter_wall_kick},
        {"player_enter_wall_slide", 0x0196A3u, player_enter_wall_slide},
        {"player_enter_dash", 0x0196C3u, player_enter_dash},
        {"player_enter_frozen", 0x0196CCu, player_enter_frozen},
        {"player_kill", 0x0196D5u, player_kill},
        {"player_enter_stage_clear", 0x0196E6u, player_enter_stage_clear},
        {"player_enter_ladder_grab", 0x0196EFu, player_enter_ladder_grab},
        {"player_enter_ladder_top_exit", 0x0196F8u, player_enter_ladder_top_exit},
        {"player_enter_ladder_top_enter", 0x019701u, player_enter_ladder_top_enter},
        {"player_enter_ladder", 0x01970Au, player_enter_ladder},
        {"player_enter_dash_end", 0x019713u, player_enter_dash_end},
    };
    for (size_t r = 0; r < sizeof(enters) / sizeof(enters[0]); r++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x86;
        in.y = 0x0040u;
        mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
        mmx_dp_w8(&in, 0x03u, 0x05u);
        mmx_dp_w8(&in, PLAYER_HEALTH, 0x10u);
        mmx_dp_w8(&in, PLAYER_DASH_MOMENTUM, 0x01u);
        mmx_dp_w8(&in, PLAYER_PAD + 1u, 0x01u);
        mmx_dp_w16(&in, OBJ_X_SPEED, 0x01C8u);
        mmx_dp_w8(&in, 0x69u, 0x40u);
        if (!run_rom_routine(snes, &in, enters[r].addr, false, &expected)) {
            return false;
        }
        actual = in;
        enters[r].fn(&actual);
        if (!compare_states(enters[r].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    for (uint8_t step = 0; step <= 2; step += 2) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x86;
        mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, 0x08u);
        mmx_dp_w8(&in, 0x54u, step);
        mmx_dp_w8(&in, 0x53u, 0x01u);
        mmx_dp_w8(&in, 0x51u, 0x05u);
        mmx_dp_w8(&in, PLAYER_PAD + 5u, 0x01u);
        mmx_dp_w8(&in, PLAYER_PAD + 1u, 0x01u);
        mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
        mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
        mmx_wram_w16(&in, WRAM_STAGE_COLLISION_PTR, 0xC000u);
        mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x7Eu);
        if (!run_rom_routine(snes, &in, 0x01971Cu, false, &expected)) {
            return false;
        }
        actual = in;
        player_double_tap_dash(&actual);
        if (!compare_states("player_double_tap_dash", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, 0x08u);
    mmx_dp_w8(&in, PLAYER_PAD + 4u, 0x80u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0x8000u);
    mmx_wram_w16(&in, WRAM_STAGE_COLLISION_PTR, 0xC000u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x7Eu);
    if (!run_rom_routine(snes, &in, 0x019793u, false, &expected)) {
        return false;
    }
    actual = in;
    player_dash_button(&actual);
    if (!compare_states("player_dash_button", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }
    return true;
}

static bool test_player_effects_and_charge(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    mmx_dp_w16(&in, OBJ_X_POS, 0x0150u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0140u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x42u);
    if (!run_rom_routine(snes, &in, 0x019A93u, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_victory_effect(&actual);
    if (!compare_states("player_spawn_victory_effect", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    mmx_dp_w16(&in, OBJ_X_POS, 0x0134u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0258u);
    mmx_dp_w16(&in, PLAYER_PREV_Y, 0x0250u);
    mmx_dp_w8(&in, PLAYER_HEALTH, 0x10u);
    mmx_wram_w16(&in, WRAM_STAGE_COLLISION_PTR, 0xC000u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x7Eu);
    mmx_wram_w8(&in, 0xC000u, 0x0Eu);
    if (!run_rom_routine(snes, &in, 0x019ACCu, false, &expected)) {
        return false;
    }
    actual = in;
    player_water_surface_check(&actual);
    if (!compare_states("player_water_surface_check", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0160u);
    mmx_dp_w8(&in, 0x74u, 0x05u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2345u);
    if (!run_rom_routine(snes, &in, 0x019B2Du, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_splash_bubbles(&actual);
    if (!compare_states("player_spawn_splash_bubbles", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0160u);
    mmx_dp_w8(&in, PLAYER_UNDERWATER, 0x01u);
    mmx_dp_w8(&in, PLAYER_HEALTH, 0x10u);
    mmx_dp_w8(&in, 0x71u, 0x3Bu);
    mmx_dp_w8(&in, PLAYER_FACING, 0x40u);
    if (!run_rom_routine(snes, &in, 0x019B7Bu, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_breath_bubbles(&actual);
    if (!compare_states("player_spawn_breath_bubbles", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0160u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x42u);
    mmx_dp_w8(&in, 0x4Eu, 0x40u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x04u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x4567u);
    if (!run_rom_routine(snes, &in, 0x019BBFu, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_slide_dust(&actual);
    if (!compare_states("player_spawn_slide_dust", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0160u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x02u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x04u);
    mmx_wram_w16(&in, WRAM_STAGE_COLLISION_PTR, 0xC000u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x7Eu);
    mmx_wram_w8(&in, 0xC000u, 0x00u);
    if (!run_rom_routine(snes, &in, 0x019C15u, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_dash_dust(&actual);
    if (!compare_states("player_spawn_dash_dust", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8;
    in.db = 0x86;
    in.a = 0x0003u;
    mmx_dp_w8(&in, OBJ_ATTR, 0x42u);
    if (!run_rom_routine(snes, &in, 0x019C70u, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_state_overlay(&actual);
    if (!compare_states("player_spawn_state_overlay", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.db = 0x86;
    mmx_wram_w16(&in, WRAM_PALETTE_BUFFER + 0x00u, 0x0000u);
    mmx_wram_w16(&in, WRAM_PALETTE_BUFFER + 0x02u, 0x7FFFu);
    mmx_wram_w16(&in, WRAM_PALETTE_BUFFER + 0x20u, 0x39CEu);
    if (!run_rom_routine(snes, &in, 0x019C8Fu, false, &expected)) {
        return false;
    }
    actual = in;
    palette_brighten_step(&actual);
    if (!compare_states("palette_brighten_step", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    static const struct {
        uint8_t cstate;
        uint8_t ctimer;
        uint8_t clevel;
        uint8_t cflash;
        uint8_t pad1;
    } charge_cases[] = {
        {0x00, 0x00, 0x00, 0x00, 0x40},
        {0x02, 0x97, 0x00, 0x00, 0x40},
        {0x02, 0xA0, 0x00, 0x00, 0x00},
        {0x04, 0x50, 0x03, 0x01, 0x40},
        {0x04, 0x01, 0x02, 0x02, 0x40},
        {0x04, 0x10, 0x02, 0x01, 0x00},
    };
    for (size_t i = 0; i < sizeof(charge_cases) / sizeof(charge_cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x86;
        mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, 0x02u);
        mmx_dp_w8(&in, PLAYER_HEALTH, 0x10u);
        mmx_dp_w8(&in, OBJ_SCREEN_FLAGS, 0x81u);
        mmx_dp_w8(&in, PLAYER_CHARGE_STATE, charge_cases[i].cstate);
        mmx_dp_w8(&in, PLAYER_CHARGE_TIMER, charge_cases[i].ctimer);
        mmx_dp_w8(&in, PLAYER_CHARGE_LEVEL, charge_cases[i].clevel);
        mmx_dp_w8(&in, PLAYER_CHARGE_FLASH_TIMER, charge_cases[i].cflash);
        mmx_dp_w8(&in, PLAYER_PAD + 1u, charge_cases[i].pad1);
        if (!run_rom_routine(snes, &in, 0x0197D2u, false, &expected)) {
            return false;
        }
        actual = in;
        player_charge_update(&actual);
        if (!compare_states("player_charge_update", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }
    return true;
}

static bool test_weapons_fire_and_demo(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    static const struct {
        uint8_t weapon;
        uint8_t shot_level;
        uint8_t dash_mom;
    } fire_cases[] = {
        {0x00, 0x00, 0x00},
        {0x00, 0x00, 0x01},
        {0x00, 0x02, 0x00},
        {0x02, 0x00, 0x00},
        {0x02, 0x04, 0x00},
    };
    for (size_t i = 0; i < sizeof(fire_cases) / sizeof(fire_cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8;
        in.db = 0x86;
        in.a = 0x0002u;
        mmx_dp_w8(&in, PLAYER_SHOT_LIMIT, 0x03u);
        mmx_dp_w8(&in, PLAYER_WEAPON, fire_cases[i].weapon);
        mmx_dp_w8(&in, PLAYER_SHOT_LEVEL, fire_cases[i].shot_level);
        mmx_dp_w8(&in, PLAYER_DASH_MOMENTUM, fire_cases[i].dash_mom);
        mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
        mmx_dp_w8(&in, OBJ_ANIM_TIMER, 0x05u);
        mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x01u);
        mmx_wram_w16(&in, WRAM_WEAPON_ENERGY + 0u, 0xDF00u);
        if (!run_rom_routine(snes, &in, 0x0193B2u, false, &expected)) {
            return false;
        }
        actual = in;
        player_fire_keep_frame(&actual);
        if (!compare_states("player_fire_keep_frame", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }

        if (!run_rom_routine(snes, &in, 0x019435u, false, &expected)) {
            return false;
        }
        actual = in;
        player_fire(&actual);
        if (!compare_states("player_fire", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0000;
    in.db = 0x7E;
    mmx_wram_w8(&in, WRAM_DEMO_STATE, 0x00u);
    mmx_wram_w8(&in, 0x1840Au, 0x11u);
    mmx_wram_w8(&in, 0x1840Bu, 0x02u);
    mmx_wram_w8(&in, 0x1840Cu, 0x01u);
    mmx_wram_w16(&in, 0x18406u, 0x4455u);
    mmx_wram_w16(&in, 0x1840Du, 0x0010u);
    mmx_wram_w8(&in, 0x18410u, 0xAAu);
    mmx_wram_w8(&in, 0x18440u, 0xCFu);
    mmx_wram_w8(&in, 0x18441u, 0xC4u);
    mmx_wram_w8(&in, 0x18442u, 0x33u);
    mmx_wram_w8(&in, 0x18443u, 0x82u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    for (int step = 0; step < 5; step++) {
        if (!run_rom_routine(snes, &in, 0x00E2BCu, false, &expected)) {
            return false;
        }
        actual = in;
        demo_pad_update(&actual);
        if (!compare_states("demo_pad_update", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
        in = expected;
    }
    return true;
}

static bool test_camera_and_bg2(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    init_state(&in, rom, rom_size);
    in.dp = 0x1E48;
    in.db = 0x7E;
    in.m8 = false;
    mmx_dp_w16(&in, 0x05u, 0x0100u);
    mmx_dp_w16(&in, 0x08u, 0x0200u);
    mmx_dp_w16(&in, 0x0Eu, 0x0080u);
    mmx_dp_w16(&in, 0x10u, 0x0300u);
    mmx_dp_w16(&in, 0x12u, 0x0100u);
    mmx_dp_w16(&in, 0x14u, 0x0300u);
    if (!run_rom_routine(snes, &in, 0x00DE19u, false, &expected)) {
        return false;
    }
    actual = in;
    camera_state_init(&actual);
    if (!compare_states("camera_state_init", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    in = expected;
    mmx_dp_w16(&in, 0x28u, 0x0060u);
    mmx_dp_w16(&in, 0x2Au, 0x0080u);
    mmx_dp_w16(&in, 0x2Cu, 0x0070u);
    mmx_dp_w16(&in, 0x2Eu, 0x0090u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x01C0u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x02B0u);
    if (!run_rom_routine(snes, &in, 0x00DE40u, false, &expected)) {
        return false;
    }
    actual = in;
    camera_state_follow(&actual);
    if (!compare_states("camera_state_follow", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    in = expected;
    mmx_dp_w8(&in, 0x30u, 0x03u);
    mmx_dp_w8(&in, 0x31u, 0x05u);
    mmx_dp_w8(&in, 0x32u, 0x05u);
    mmx_dp_w8(&in, 0x36u, 0x02u);
    mmx_dp_w8(&in, 0x37u, 0x02u);
    mmx_dp_w8(&in, 0x38u, 0x01u);
    mmx_dp_w8(&in, 0x39u, 0x01u);
    mmx_dp_w8(&in, 0x3Au, 0x04u);
    mmx_dp_w8(&in, 0x3Bu, 0x03u);
    mmx_dp_w8(&in, 0x3Cu, 0x80u);
    mmx_dp_w8(&in, 0x3Du, 0x80u);
    if (!run_rom_routine(snes, &in, 0x00E153u, false, &expected)) {
        return false;
    }
    actual = in;
    camera_shake_x(&actual);
    if (!compare_states("camera_shake_x", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    in = expected;
    if (!run_rom_routine(snes, &in, 0x00E184u, false, &expected)) {
        return false;
    }
    actual = in;
    camera_shake_y(&actual);
    if (!compare_states("camera_shake_y", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    in = expected;
    mmx_dp_w16(&in, 0x16u, 0x00C0u);
    mmx_dp_w16(&in, 0x18u, 0x0280u);
    mmx_dp_w16(&in, 0x20u, 0x0120u);
    mmx_dp_w16(&in, 0x26u, 0x02C0u);
    if (!run_rom_routine(snes, &in, 0x00E1B5u, false, &expected)) {
        return false;
    }
    actual = in;
    camera_approach_target_bounds(&actual);
    if (!compare_states("camera_approach_target_bounds", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    static const RoutineEntry bg2_fns[] = {
        {"bg2_scroll_state_init", 0x00DF1Au, bg2_scroll_state_init},
        {"bg2_scroll_state_parallax", 0x00DF23u, bg2_scroll_state_parallax},
        {"bg2_scroll_state_offset", 0x00DFB4u, bg2_scroll_state_offset},
        {"bg2_scroll_state_parallax_x", 0x00DFC7u, bg2_scroll_state_parallax_x},
        {"bg2_scroll_state_parallax_y", 0x00DFCCu, bg2_scroll_state_parallax_y},
        {"bg2_scroll_state_slide_in", 0x00DFDAu, bg2_scroll_state_slide_in},
        {"bg2_scroll_redraw_rows_init", 0x00E03Fu, bg2_scroll_redraw_rows_init},
        {"bg2_scroll_redraw_columns_track", 0x00E0B6u, bg2_scroll_redraw_columns_track},
    };
    for (size_t i = 0; i < sizeof(bg2_fns) / sizeof(bg2_fns[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x1E88;
        in.db = 0x7E;
        in.m8 = false;
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0240u);
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0180u);
        mmx_dp_w16(&in, 0x05u, 0x0100u);
        mmx_dp_w16(&in, 0x08u, 0x0100u);
        mmx_dp_w16(&in, 0x0Au, 0x0020u);
        mmx_dp_w16(&in, 0x0Cu, 0x0010u);
        mmx_dp_w16(&in, 0x22u, 0x0100u);
        mmx_dp_w16(&in, 0x24u, 0x0100u);
        if (!run_rom_routine(snes, &in, bg2_fns[i].addr, false, &expected)) {
            return false;
        }
        actual = in;
        bg2_fns[i].fn(&actual);
        if (!compare_states(bg2_fns[i].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.db = 0x7E;
    mmx_wram_w8(&in, WRAM_BG2_CAMERA_STATE, 0x02u);
    if (!run_rom_routine(snes, &in, 0x00E018u, true, &expected)) {
        return false;
    }
    actual = in;
    bg2_scroll_slide_in_long(&actual);
    if (!compare_states("bg2_scroll_slide_in_long", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    in = expected;
    if (!run_rom_routine(snes, &in, 0x00E008u, true, &expected)) {
        return false;
    }
    actual = in;
    bg2_scroll_stop_long(&actual);
    if (!compare_states("bg2_scroll_stop_long", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }
    return true;
}

static bool test_oam_and_hud(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    for (uint8_t st = 0; st < 8; st += 2) {
        init_state(&in, rom, rom_size);
        in.m8 = true;
        in.x8 = false;
        in.db = 0x00u;
        in.dp = 0x0000u;
        mmx_wram_w8(&in, 0x1F11u, st);
        mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, (st == 2) ? 0x8Cu : 0x10u);
        mmx_wram_w8(&in, WRAM_MAX_HEALTH, 0x20u);
        if (!run_rom_routine(snes, &in, 0x00D7CEu, false, &expected)) {
            return false;
        }
        actual = in;
        hud_health_bar_update(&actual);
        if (!compare_states("hud_health_bar_update", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.m8 = true;
    in.x8 = false;
    in.db = 0x00u;
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0xA8u);
    mmx_wram_w8(&in, WRAM_MAX_HEALTH, 0x10u);
    if (!run_rom_routine(snes, &in, 0x00D82Cu, false, &expected)) {
        return false;
    }
    actual = in;
    hud_health_bar_draw(&actual);
    if (!compare_states("hud_health_bar_draw_clamp", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    for (uint8_t st = 0; st < 8; st += 2) {
        for (uint8_t w = 0; w < 2; w++) {
            init_state(&in, rom, rom_size);
            in.m8 = true;
            in.x8 = false;
            in.db = 0x00u;
            mmx_wram_w8(&in, 0x1F12u, st);
            mmx_wram_w8(&in, WRAM_PLAYER_WEAPON, w);
            mmx_wram_w8(&in, WRAM_WEAPON_ENERGY, (st == 2) ? 0x95u : 0x12u);
            if (!run_rom_routine(snes, &in, 0x00D8F5u, false, &expected)) {
                return false;
            }
            actual = in;
            hud_weapon_bar_update(&actual);
            if (!compare_states("hud_weapon_bar_update", &expected, &actual, REG_DP | REG_DB, in.sp)) {
                return false;
            }
        }
    }

    init_state(&in, rom, rom_size);
    in.m8 = true;
    in.x8 = false;
    in.db = 0x00u;
    mmx_wram_w8(&in, WRAM_PLAYER_WEAPON, 1u);
    mmx_wram_w8(&in, WRAM_WEAPON_ENERGY, 0xBFu);
    if (!run_rom_routine(snes, &in, 0x00D94Au, false, &expected)) {
        return false;
    }
    actual = in;
    hud_weapon_bar_draw(&actual);
    if (!compare_states("hud_weapon_bar_draw_clamp", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    for (uint8_t st = 0; st < 10; st += 2) {
        init_state(&in, rom, rom_size);
        in.m8 = true;
        in.x8 = false;
        in.db = 0x00u;
        mmx_wram_w16(&in, 0x1F0Eu, (st == 8) ? 0x0000u : 0x0E68u);
        mmx_wram_w8(&in, 0x1F10u, st);
        mmx_wram_w8(&in, 0x0E68u + 0x27u, (st == 2) ? 0x93u : 0x15u);
        if (!run_rom_routine(snes, &in, 0x00DA0Eu, false, &expected)) {
            return false;
        }
        actual = in;
        hud_boss_bar_update(&actual);
        if (!compare_states("hud_boss_bar_update", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.m8 = true;
    in.x8 = false;
    in.db = 0x8Du;
    in.dp = 0x0000u;
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    mmx_wram_w8(&in, 0x00E4u, 0x10u);
    mmx_wram_w8(&in, 0x00E5u, 0x04u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0160u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x00E0u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_SCREEN_FLAGS, 0x01u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_ATTR, 0x42u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_ANIM, 0x00u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_FRAME, 0x01u);
    mmx_wram_w8(&in, 0x0BA8u + 0x18u, 0x04u);
    mmx_wram_w8(&in, 0x0BA8u + 0x19u, 0xFEu);
    if (!run_rom_routine(snes, &in, 0x00D69Cu, false, &expected)) {
        return false;
    }
    actual = in;
    oam_draw_player(&actual);
    if (!compare_states("oam_draw_player_flipped", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.m8 = true;
    in.x8 = false;
    in.db = 0x8Du;
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    mmx_wram_w8(&in, 0x00E4u, 0x10u);
    mmx_wram_w8(&in, 0x00E5u, 0x04u);
    mmx_wram_w8(&in, WRAM_OBJ_LIST_0C38, 0x01u);
    mmx_wram_w8(&in, WRAM_OBJ_LIST_0C38 + 14u, 0x01u);
    mmx_wram_w16(&in, WRAM_OBJ_LIST_0C38 + OBJ_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_OBJ_LIST_0C38 + OBJ_Y_POS, 0x00C0u);
    mmx_wram_w8(&in, WRAM_OBJ_LIST_0C38 + OBJ_ATTR, 0x02u);
    mmx_wram_w8(&in, WRAM_OBJ_LIST_0C38 + OBJ_ANIM, 0x00u);
    mmx_wram_w8(&in, WRAM_OBJ_LIST_0C38 + OBJ_FRAME, 0x00u);
    mmx_wram_w8(&in, WRAM_OBJ_LIST_0C38 + 64u, 0x01u);
    mmx_wram_w8(&in, WRAM_OBJ_LIST_0C38 + 78u, 0x01u);
    mmx_wram_w16(&in, WRAM_OBJ_LIST_0C38 + 64u + OBJ_X_POS, 0x0250u);
    mmx_wram_w16(&in, WRAM_OBJ_LIST_0C38 + 64u + OBJ_Y_POS, 0x00C0u);
    mmx_wram_w8(&in, WRAM_OBJ_LIST_0C38 + 64u + OBJ_ANIM, 0x00u);
    mmx_wram_w8(&in, WRAM_OBJ_LIST_0C38 + 64u + OBJ_FRAME, 0x00u);
    if (!run_rom_routine(snes, &in, 0x00D66Bu, false, &expected)) {
        return false;
    }
    actual = in;
    oam_draw_obj_list_0c38(&actual);
    if (!compare_states("oam_draw_obj_list_0c38", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.m8 = false;
    in.x8 = true;
    in.db = 0x7Eu;
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    mmx_wram_w8(&in, 0x00E3u, 0x28u);
    mmx_wram_w8(&in, 0x1F11u, 0x00u);
    mmx_wram_w8(&in, 0x1F12u, 0x00u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    mmx_wram_w8(&in, WRAM_MAX_HEALTH, 0x10u);
    mmx_wram_w8(&in, WRAM_PLAYER_WEAPON, 0x01u);
    mmx_wram_w8(&in, WRAM_WEAPON_ENERGY, 0x1Cu);
    mmx_wram_w16(&in, 0x1F0Eu, 0x0E68u);
    mmx_wram_w8(&in, 0x1F10u, 0x00u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x20u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_SCREEN_FLAGS, 0x01u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0160u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x00D0u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_ANIM, 0x00u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_FRAME, 0x01u);
    mmx_wram_w8(&in, 0x00E7u, 1u);
    mmx_wram_w16(&in, WRAM_SPRITE_LISTS, 0x0E68u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0180u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00D0u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ANIM, 0x00u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_FRAME, 0x02u);
    mmx_wram_w8(&in, 0x00ECu, 1u);
    mmx_wram_w16(&in, WRAM_SPRITE_LISTS + 320u, 0x0EA8u);
    mmx_wram_w16(&in, 0x0EA8u + OBJ_X_POS, 0x0120u);
    mmx_wram_w16(&in, 0x0EA8u + OBJ_Y_POS, 0x00C0u);
    mmx_wram_w8(&in, 0x0EA8u + OBJ_ANIM, 0x00u);
    mmx_wram_w8(&in, 0x0EA8u + OBJ_FRAME, 0x00u);
    if (!run_rom_routine(snes, &in, 0x00D56Fu, false, &expected)) {
        return false;
    }
    actual = in;
    oam_build(&actual);
    if (!compare_states("oam_build_full", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.m8 = true;
    in.x8 = false;
    in.db = 0x7Eu;
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    mmx_wram_w8(&in, 0x1F11u, 0x06u);
    mmx_wram_w8(&in, 0x1F12u, 0x06u);
    mmx_wram_w16(&in, 0x1F0Eu, 0x0000u);
    mmx_wram_w8(&in, 0x00E7u, 32u);
    for (uint16_t i = 0; i < 32u; i++) {
        mmx_wram_w16(&in, WRAM_SPRITE_LISTS + i * 2u, 0x0E68u);
    }
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0160u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00D0u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ANIM, 0x00u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_FRAME, 0x01u);
    if (!run_rom_routine(snes, &in, 0x00D56Fu, false, &expected)) {
        return false;
    }
    actual = in;
    oam_build(&actual);
    if (!compare_states("oam_build_overflow", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    return true;
}

static void setup_terrain_tile(MmxState *s, uint16_t col_addr, uint8_t tile_val) {
    mmx_wram_w16(s, WRAM_STAGE_COLLISION_PTR, col_addr);
    mmx_wram_w8(s, WRAM_STAGE_COLLISION_PTR + 2u, 0x7Eu);
    mmx_wram_w8(s, 0xE800u, 0x00u);
    for (uint32_t i = 0; i < 0x200u; i += 2u) {
        mmx_wram_w16(s, WRAM_LAYER1_BLOCK_MAP + i, 0x0001u);
    }
    mmx_wram_w8(s, (uint32_t)(col_addr + 1u), tile_val);
}

static bool test_terrain_collision(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    const uint8_t ceil_tiles[4] = { 0x00u, 0x34u, 0x3Cu, 0x3Cu };
    const uint8_t ceil_upg[4] = { 0x00u, 0x00u, 0x00u, 0x01u };
    for (int i = 0; i < 4; i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8u;
        in.db = 0x85u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0xA552u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0048u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0048u);
        mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, ceil_upg[i]);
        setup_terrain_tile(&in, 0x7000u, ceil_tiles[i]);
        if (!run_rom_routine(snes, &in, 0x049958u, true, &expected)) {
            return false;
        }
        actual = in;
        player_test_ceiling(&actual);
        if (!compare_states("player_test_ceiling", &expected, &actual, REG_DP | REG_DB, in.sp) ||
            actual.c != expected.c || actual.x8 != expected.x8) {
            fprintf(stderr, "FAIL player_test_ceiling: c=%d/%d x8=%d/%d\n", expected.c, actual.c, expected.x8, actual.x8);
            return false;
        }
    }

    const uint8_t wall_tiles[6] = { 0x34u, 0x11u, 0x33u, 0x33u, 0x3Eu, 0x3Fu };
    for (int i = 0; i < 6; i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8u;
        in.db = 0x85u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0xA552u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, (i % 2 == 0) ? 0x0052u : 0x004Eu);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_PREV_X, 0x0050u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0050u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_PREV_Y, 0x0050u);
        mmx_wram_w8(&in, 0x0BA8u + OBJ_ATTR, 0x42u);
        mmx_wram_w8(&in, 0x1F1Cu, 0x80u);
        mmx_wram_w8(&in, WRAM_WEAPON_ENERGY + 15u, (i == 3) ? 0x40u : 0x00u);
        mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
        setup_terrain_tile(&in, 0x7000u, wall_tiles[i]);
        if (!run_rom_routine(snes, &in, 0x0491BEu, true, &expected)) {
            return false;
        }
        actual = in;
        object_collide_terrain(&actual);
        if (!compare_states("object_collide_terrain_wall", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }

    const uint8_t ceil_col_tiles[7] = { 0x00u, 0x34u, 0x0Du, 0x11u, 0x33u, 0x3Eu, 0x3Fu };
    for (int i = 0; i < 7; i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8u;
        in.db = 0x85u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0xA552u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0050u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_PREV_X, 0x0050u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x004Cu);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_PREV_Y, 0x0050u);
        mmx_wram_w8(&in, 0x1F1Cu, 0x80u);
        mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
        setup_terrain_tile(&in, 0x7000u, ceil_col_tiles[i]);
        if (!run_rom_routine(snes, &in, 0x0491BEu, true, &expected)) {
            return false;
        }
        actual = in;
        object_collide_terrain(&actual);
        if (!compare_states("object_collide_terrain_ceil", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }

    const uint8_t floor_tiles[25] = {
        0x00u, 0x34u, 0x0Du, 0x11u, 0x37u, 0x38u, 0x39u, 0x3Au, 0x33u, 0x3Eu, 0x3Fu,
        0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u, 0x08u, 0x09u, 0x0Au, 0x0Bu, 0x0Cu,
        0x41u, 0x43u
    };
    for (int i = 0; i < 25; i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8u;
        in.db = 0x85u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0xA552u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0058u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_PREV_X, 0x0058u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0054u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_PREV_Y, 0x0050u);
        mmx_wram_w8(&in, 0x1F1Cu, 0x80u);
        mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
        setup_terrain_tile(&in, 0x7000u, floor_tiles[i]);
        if (floor_tiles[i] == 0x39u || floor_tiles[i] == 0x3Au) {
            for (uint32_t j = 0; j < 0xC0u; j += 2u) {
                mmx_wram_w16(&in, WRAM_LAYER1_BLOCK_MAP + j, 0x0002u);
            }
            mmx_wram_w8(&in, 0x7002u, 0x34u);
        }
        if (!run_rom_routine(snes, &in, 0x019D67u, true, &expected)) {
            return false;
        }
        actual = in;
        player_collide_terrain(&actual);
        if (!compare_states("player_collide_terrain_floor", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    return true;
}

static bool test_stage_and_platform_arc(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    init_state(&in, rom, rom_size);
    in.m8 = true;
    in.x8 = true;
    in.db = 0x7Eu;
    for (uint32_t i = 0x0BA8u; i < 0x1F4Au; i++) {
        mmx_wram_w8(&in, i, 0x5Au);
    }
    if (!run_rom_routine(snes, &in, 0x00DB3Fu, false, &expected)) {
        return false;
    }
    actual = in;
    object_ram_clear(&actual);
    if (!compare_states("object_ram_clear", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.m8 = true;
    in.x8 = true;
    in.db = 0x00u;
    for (uint32_t i = WRAM_STAGE_OBJECT_RECORDS; i < WRAM_STAGE_OBJECT_RECORDS + 0x400u; i++) {
        mmx_wram_w8(&in, i, 0xA5u);
    }
    if (!run_rom_routine(snes, &in, 0x00DB5Au, false, &expected)) {
        return false;
    }
    actual = in;
    stage_object_records_clear(&actual);
    if (!compare_states("stage_object_records_clear", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.m8 = true;
    in.x8 = true;
    in.db = 0x00u;
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x00u);
    if (!run_rom_routine(snes, &in, 0x00DB71u, false, &expected)) {
        return false;
    }
    actual = in;
    stage_object_lists_load(&actual);
    if (!compare_states("stage_object_lists_load", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    in = expected;
    in.sp = 0x02FFu;
    mmx_wram_w16(&in, WRAM_CAMERA_PREV_X, 0x0000u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0040u);
    mmx_wram_w16(&in, WRAM_CAMERA_PREV_Y, 0x0000u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0020u);
    if (!run_rom_routine(snes, &in, 0x00DC36u, false, &expected)) {
        return false;
    }
    actual = in;
    stage_objects_spawn_scroll(&actual);
    if (!compare_states("stage_objects_spawn_scroll", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    const uint8_t levels[4] = { 0x00u, 0x02u, 0x04u, 0x06u };
    for (int i = 0; i < 4; i++) {
        init_state(&in, rom, rom_size);
        in.m8 = true;
        in.x8 = true;
        in.db = 0x86u;
        mmx_wram_w8(&in, WRAM_LEVEL_ID, levels[i]);
        mmx_wram_w8(&in, WRAM_WEAPON_ENERGY, 0x40u);
        mmx_wram_w8(&in, WRAM_WEAPON_ENERGY + 8u, 0x40u);
        mmx_wram_w8(&in, WRAM_WEAPON_ENERGY + 14u, 0x40u);
        if (!run_rom_routine(snes, &in, 0x00BAC1u, false, &expected)) {
            return false;
        }
        actual = in;
        stage_layout_load(&actual);
        if (!compare_states("stage_layout_load", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68u;
    in.db = 0x85u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0100u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_HITBOX, 0xA552u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0104u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0xA552u);
    if (!run_rom_routine(snes, &in, 0x04AB56u, true, &expected)) {
        return false;
    }
    actual = in;
    object_mark_player_contact(&actual);
    if (!compare_states("object_mark_player_contact", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    for (int mode = 0; mode < 3; mode++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68u;
        in.db = 0x85u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w8(&in, 0x0E68u + 0x2Cu, (mode == 0) ? 1u : 0u);
        mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0104u);
        mmx_wram_w16(&in, 0x0E68u + OBJ_PREV_X, 0x0100u);
        mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x0102u);
        mmx_wram_w16(&in, 0x0E68u + OBJ_PREV_Y, 0x0100u);
        mmx_wram_w16(&in, 0x0E68u + OBJ_HITBOX, 0xA552u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, (mode == 1) ? 0x010Cu : 0x0104u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, (mode == 2) ? 0x0110u : 0x00F6u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0xA552u);
        if (!run_rom_routine(snes, &in, 0x04AB81u, true, &expected)) {
            return false;
        }
        actual = in;
        object_platform_collide_player(&actual);
        if (!compare_states("object_platform_collide_player", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }

    const uint8_t prng_a[4] = { 0x00u, 0x01u, 0x02u, 0x82u };
    for (int i = 0; i < 4; i++) {
        init_state(&in, rom, rom_size);
        in.m8 = true;
        in.x8 = true;
        in.db = 0x7Eu;
        in.a = prng_a[i];
        in.y = 0x01u;
        mmx_wram_w16(&in, WRAM_PRNG, (uint16_t)(0x1234u + i * 7u));
        if (!run_rom_routine(snes, &in, 0x04AC35u, true, &expected)) {
            return false;
        }
        actual = in;
        prng_step_signed_count(&actual);
        if (!compare_states("prng_step_signed_count", &expected, &actual, REG_A | REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.m8 = true;
    in.x8 = true;
    in.db = 0x7Eu;
    mmx_wram_w8(&in, 0x1628u + OBJ_ACTIVE, 1u);
    mmx_wram_w8(&in, 0x1628u + OBJ_TYPE, 0x01u);
    mmx_wram_w8(&in, 0x1658u + OBJ_ACTIVE, 1u);
    mmx_wram_w8(&in, 0x1658u + OBJ_TYPE, 0x03u);
    mmx_wram_w8(&in, 0x1688u + OBJ_ACTIVE, 1u);
    mmx_wram_w8(&in, 0x1688u + OBJ_TYPE, 0x0Bu);
    mmx_wram_w8(&in, 0x16B8u + OBJ_ACTIVE, 1u);
    mmx_wram_w8(&in, 0x16B8u + OBJ_TYPE, 0x08u);
    if (!run_rom_routine(snes, &in, 0x04AC6Du, true, &expected)) {
        return false;
    }
    actual = in;
    item_table_collect_pickups(&actual);
    if (!compare_states("item_table_collect_pickups", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    const uint16_t arc_cases[3][5] = {
        { 0x0180u, 0x0100u, 0x0100u, 0x0100u, 0x0400u },
        { 0x0080u, 0x0100u, 0x0100u, 0x00C0u, 0x0500u },
        { 0x0160u, 0x00C0u, 0x0100u, 0x0120u, 0x0600u },
    };
    for (int i = 0; i < 3; i++) {
        init_state(&in, rom, rom_size);
        in.m8 = true;
        in.x8 = true;
        in.db = 0x86u;
        mmx_wram_w16(&in, WRAM_SCRATCH + 0u, arc_cases[i][0]);
        mmx_wram_w16(&in, WRAM_SCRATCH + 2u, arc_cases[i][1]);
        mmx_wram_w16(&in, WRAM_SCRATCH + 4u, arc_cases[i][2]);
        mmx_wram_w16(&in, WRAM_SCRATCH + 6u, arc_cases[i][3]);
        mmx_wram_w16(&in, WRAM_SCRATCH + 8u, arc_cases[i][4]);
        if (!run_rom_routine(snes, &in, 0x04ACBEu, true, &expected)) {
            return false;
        }
        actual = in;
        object_solve_arc_speed(&actual);
        if (!compare_states("object_solve_arc_speed", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
            return false;
        }
    }

    return true;
}

static bool test_boss_defeat_and_bg_draw(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    for (uint8_t st = 0; st <= 24u; st += 2u) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68u;
        in.db = 0x7Eu;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w8(&in, 0x0E68u + 0x03u, st);
        mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0140u);
        mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00C0u);
        mmx_wram_w8(&in, 0x0E68u + OBJ_ATTR, 0x42u);
        mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
        mmx_wram_w8(&in, WRAM_LEVEL_ID, (st == 22u) ? 0x01u : 0x02u);
        mmx_wram_w8(&in, WRAM_PLAYER_WEAPON, (st == 22u) ? 0x04u : 0x00u);
        mmx_wram_w8(&in, 0x1E000u, (st == 18u) ? 0x00u : 0x01u);
        mmx_wram_w8(&in, 0x1E001u, 0x01u);
        mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
        for (uint16_t i = 0; i < 0x200u; i += 2u) {
            mmx_wram_w16(&in, WRAM_PALETTE_BUFFER + i, (uint16_t)(0x1084u + (i & 0x1Eu)));
            mmx_wram_w16(&in, 0x1E200u + i, 0x0421u);
            mmx_wram_w16(&in, 0x1E400u + i, 0x2108u);
        }
        if (!run_rom_routine(snes, &in, 0x04A677u, true, &expected)) {
            return false;
        }
        actual = in;
        boss_defeat_step(&actual);
        if (!compare_states("boss_defeat_step", &expected, &actual, REG_DP | REG_DB, in.sp) ||
            (actual.a & 0xFFu) != (expected.a & 0xFFu)) {
            fprintf(stderr, "FAIL boss_defeat_step: al expected=$%02X actual=$%02X\n",
                    expected.a & 0xFFu, actual.a & 0xFFu);
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68u;
    in.db = 0x7Eu;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w8(&in, 0x0E68u + 0x03u, 22u);
    mmx_wram_w8(&in, 0x1E000u, 0x01u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x09u);
    if (!run_rom_routine(snes, &in, 0x04A677u, true, &expected)) {
        return false;
    }
    actual = in;
    boss_defeat_step(&actual);
    if (!compare_states("boss_defeat_award_sigma", &expected, &actual, REG_DP | REG_DB, in.sp) ||
        (actual.a & 0xFFu) != (expected.a & 0xFFu)) {
        fprintf(stderr, "FAIL boss_defeat_award_sigma: al expected=$%02X actual=$%02X\n",
                expected.a & 0xFFu, actual.a & 0xFFu);
        return false;
    }

    for (uint8_t lvl = 1u; lvl <= 10u; lvl += 9u) {
        init_state(&in, rom, rom_size);
        in.m8 = true;
        in.x8 = true;
        in.db = 0x7Eu;
        mmx_wram_w8(&in, WRAM_LEVEL_ID, lvl);
        mmx_wram_w8(&in, WRAM_SUB_TANKS + 3u + (uint16_t)(lvl << 1), 0x40u);
        if (!run_rom_routine(snes, &in, 0x04AADDu, true, &expected)) {
            return false;
        }
        actual = in;
        boss_exit_if_beaten(&actual);
        if (!compare_states("boss_exit_if_beaten", &expected, &actual, REG_A | REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    MmxState stage_base;
    init_state(&stage_base, rom, rom_size);
    stage_base.m8 = true;
    stage_base.x8 = true;
    stage_base.db = 0x86u;
    mmx_wram_w8(&stage_base, WRAM_LEVEL_ID, 0x00u);
    stage_layout_load(&stage_base);

    in = stage_base;
    in.sp = 0x02FFu;
    mmx_wram_w16(&in, WRAM_VRAM_WRAM_QUEUE_SIZE, 0x0000u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0048u);
    mmx_wram_w16(&in, WRAM_CAMERA_PREV_X, 0x0040u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0028u);
    mmx_wram_w16(&in, WRAM_CAMERA_PREV_Y, 0x0020u);
    if (!run_rom_routine(snes, &in, 0x00B5D0u, false, &expected)) {
        return false;
    }
    actual = in;
    bg1_draw_scroll_edges(&actual);
    if (!compare_states("bg1_draw_scroll_edges", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    in = stage_base;
    in.sp = 0x02FFu;
    mmx_wram_w16(&in, WRAM_VRAM_WRAM_QUEUE_SIZE, 0x0000u);
    mmx_wram_w16(&in, WRAM_BG2_CAMERA_X, 0x0030u);
    mmx_wram_w16(&in, 0x1EAAu, 0x0038u);
    mmx_wram_w16(&in, WRAM_BG2_CAMERA_Y, 0x0010u);
    mmx_wram_w16(&in, 0x1EACu, 0x0018u);
    if (!run_rom_routine(snes, &in, 0x00B5DEu, false, &expected)) {
        return false;
    }
    actual = in;
    bg2_draw_scroll_edges(&actual);
    if (!compare_states("bg2_draw_scroll_edges", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    in = stage_base;
    in.sp = 0x02FFu;
    mmx_wram_w16(&in, WRAM_VRAM_WRAM_QUEUE_SIZE, 0x0000u);
    mmx_wram_w16(&in, WRAM_SCRATCH, 0x0060u);
    mmx_wram_w16(&in, WRAM_SCRATCH + 2u, 0x0040u);
    if (!run_rom_routine(snes, &in, 0x00B5AAu, false, &expected)) {
        return false;
    }
    actual = in;
    bg2_draw_row_at(&actual);
    if (!compare_states("bg2_draw_row_at", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    in = stage_base;
    in.sp = 0x02FFu;
    mmx_wram_w16(&in, WRAM_VRAM_WRAM_QUEUE_SIZE, 0x0000u);
    mmx_wram_w16(&in, WRAM_SCRATCH, 0x0060u);
    mmx_wram_w16(&in, WRAM_SCRATCH + 2u, 0x0040u);
    if (!run_rom_routine(snes, &in, 0x00B5BDu, false, &expected)) {
        return false;
    }
    actual = in;
    bg2_draw_column_at(&actual);
    if (!compare_states("bg2_draw_column_at", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    in = stage_base;
    in.sp = 0x02FFu;
    mmx_wram_w16(&in, WRAM_VRAM_WRAM_QUEUE_SIZE, 0x0000u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0040u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0020u);
    mmx_wram_w16(&in, WRAM_SCRATCH, 0x0080u);
    mmx_wram_w16(&in, WRAM_SCRATCH + 2u, 0x0060u);
    if (!run_rom_routine(snes, &in, 0x00B8C1u, true, &expected)) {
        return false;
    }
    actual = in;
    bg1_draw_block_long(&actual);
    if (!compare_states("bg1_draw_block_long", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    return true;
}

static bool test_player_helpers_bank_01(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    in.a = 0x09u;
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_SHOOT_POSE_TIMER, 0x00u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_ANIM_TIMER, 0x05u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_ANIM_FLAGS, 0x02u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_ANIM, 0x00u);
    if (!run_rom_routine(snes, &in, 0x019540u, false, &expected)) {
        return false;
    }
    actual = in;
    player_anim_step_keep_frame(&actual);
    if (!compare_states("player_anim_step_keep_frame", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    in.a = 0x22u;
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_SHOOT_POSE_TIMER, 0x00u);
    if (!run_rom_routine(snes, &in, 0x01956Au, false, &expected)) {
        return false;
    }
    actual = in;
    player_anim_step(&actual);
    if (!compare_states("player_anim_step", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    for (int u = 0; u < 2; u++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8u;
        in.db = 0x86u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, (uint8_t)u);
        if (!run_rom_routine(snes, &in, 0x019592u, false, &expected)) {
            return false;
        }
        actual = in;
        player_set_normal_anims(&actual);
        if (!compare_states("player_set_normal_anims", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }

        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8u;
        in.db = 0x86u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, (uint8_t)u);
        if (!run_rom_routine(snes, &in, 0x0195B4u, false, &expected)) {
            return false;
        }
        actual = in;
        player_set_stun_anims(&actual);
        if (!compare_states("player_set_stun_anims", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_FACING, 0x00u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_VERTICAL_TILE, 0x02u);
    if (!run_rom_routine(snes, &in, 0x01996Au, false, &expected)) {
        return false;
    }
    actual = in;
    player_set_slope_speed(&actual);
    if (!compare_states("player_set_slope_speed", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w16(&in, 0x0BA8u + PLAYER_RUN_SPEED, 0x0178u);
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_PAD + 1u, 0x02u);
    if (!run_rom_routine(snes, &in, 0x019982u, false, &expected)) {
        return false;
    }
    actual = in;
    player_steer_x(&actual);
    if (!compare_states("player_steer_x", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    for (uint8_t hp = 4u; hp <= 16u; hp += 12u) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8u;
        in.db = 0x86u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w8(&in, WRAM_MAX_HEALTH, 0x10u);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_HEALTH, hp);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_LOW_HEALTH_ANIM, (hp == 16u) ? 0x1Du : 0x00u);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_STEP, 0x02u);
        if (!run_rom_routine(snes, &in, 0x019A70u, false, &expected)) {
            return false;
        }
        actual = in;
        player_low_health_check(&actual);
        if (!compare_states("player_low_health_check", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x85u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0xA552u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0048u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0048u);
    mmx_wram_w8(&in, 0x0BA8u + 0x4Fu, 0x40u);
    setup_terrain_tile(&in, 0x7000u, 0x3Cu);
    if (!run_rom_routine(snes, &in, 0x019CDDu, false, &expected)) {
        return false;
    }
    actual = in;
    player_probe_slide_wall(&actual);
    if (!compare_states("player_probe_slide_wall", &expected, &actual, REG_DP | REG_DB, in.sp) ||
        actual.z != expected.z || actual.c != expected.c) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w16(&in, 0x0BA8u + PLAYER_PUSH_X_SPEED, 0xFF80u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_SUB, 0x1040u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_X_POS + 1u, 0x01u);
    if (!run_rom_routine(snes, &in, 0x019D0Au, false, &expected)) {
        return false;
    }
    actual = in;
    player_apply_push_x(&actual);
    if (!compare_states("player_apply_push_x", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    for (uint8_t f7e = 0x00u; f7e <= 0x40u; f7e += 0x40u) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0BA8u;
        in.db = 0x86u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w8(&in, 0x0BA8u + 0x7Eu, f7e);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_FACING, 0x40u);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_PAD, 0x80u);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_PAD + 1u, 0x01u);
        if (!run_rom_routine(snes, &in, 0x019D24u, false, &expected)) {
            return false;
        }
        actual = in;
        player_test_dash_held(&actual);
        if (!compare_states("player_test_dash_held", &expected, &actual, REG_DP | REG_DB, in.sp) ||
            actual.z != expected.z) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, 0x0Fu);
    if (!run_rom_routine(snes, &in, 0x019D88u, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_armor_parts(&actual);
    if (!compare_states("player_spawn_armor_parts", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0100u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x00C0u);
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_FACING, 0x40u);
    mmx_wram_w8(&in, 0x0BA8u + 0x81u, 0x01u);
    if (!run_rom_routine(snes, &in, 0x019DC8u, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_kick_spark(&actual);
    if (!compare_states("player_spawn_kick_spark", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0100u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x00C0u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x08u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_ANIM_FLAGS, 0x40u);
    if (!run_rom_routine(snes, &in, 0x019E4Fu, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_level_8_idle_effect(&actual);
    if (!compare_states("player_spawn_level_8_idle_effect", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    MmxState stage_base;
    init_state(&stage_base, rom, rom_size);
    stage_base.m8 = true;
    stage_base.x8 = true;
    stage_base.db = 0x86u;
    mmx_wram_w8(&stage_base, WRAM_LEVEL_ID, 0x00u);
    stage_layout_load(&stage_base);

    in = stage_base;
    in.dp = 0x0BA8u;
    in.sp = 0x02FFu;
    mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, 0x09u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0050u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0050u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_PROBE_X, 0x0Cu);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    if (!run_rom_routine(snes, &in, 0x0198FCu, false, &expected)) {
        return false;
    }
    actual = in;
    player_break_wall_block(&actual);
    if (!compare_states("player_break_wall_block", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    in = stage_base;
    in.dp = 0x0BA8u;
    in.sp = 0x02FFu;
    mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, 0x01u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0050u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0050u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    setup_terrain_tile(&in, 0x7000u, 0x3Cu);
    if (!run_rom_routine(snes, &in, 0x019EA1u, false, &expected)) {
        return false;
    }
    actual = in;
    player_head_break_blocks(&actual);
    if (!compare_states("player_head_break_blocks", &expected, &actual, REG_DP | REG_DB, in.sp) ||
        actual.z != expected.z) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0050u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0050u);
    setup_terrain_tile(&in, 0x7000u, 0x12u);
    if (!run_rom_routine(snes, &in, 0x019FBBu, false, &expected)) {
        return false;
    }
    actual = in;
    player_find_ladder(&actual);
    if (!compare_states("player_find_ladder", &expected, &actual, REG_DP | REG_DB, in.sp) ||
        actual.z != expected.z) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_WEAPON, 0x08u);
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_PAD + 1u, 0x40u);
    mmx_wram_w8(&in, 0x0BA8u + 0x78u, 0x01u);
    if (!run_rom_routine(snes, &in, 0x019FE1u, false, &expected)) {
        return false;
    }
    actual = in;
    player_weapon_autofire(&actual);
    if (!compare_states("player_weapon_autofire", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0100u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x00C0u);
    if (!run_rom_routine(snes, &in, 0x01A037u, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_ring_effect(&actual);
    if (!compare_states("player_spawn_ring_effect", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    const uint8_t had_pads[4] = { 0x04u, 0x05u, 0x01u, 0x40u };
    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_FACING, 0x40u);
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_HEALTH, 0x20u);
    mmx_wram_w8(&in, WRAM_CAPSULE_VISIT_COUNT, 0x80u);
    for (int step = 0; step < 4; step++) {
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_PAD + 1u, (step < 3) ? had_pads[step] : 0x00u);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_PAD + 5u, (step == 3) ? 0x40u : 0x00u);
        if (!run_rom_routine(snes, &in, 0x01A062u, false, &expected)) {
            return false;
        }
        actual = in;
        player_hadouken_input(&actual);
        if (!compare_states("player_hadouken_input", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
        in = expected;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    if (!run_rom_routine(snes, &in, 0x01A114u, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_hadouken_shot(&actual);
    if (!compare_states("player_spawn_hadouken_shot", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0BA8u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    if (!run_rom_routine(snes, &in, 0x01A127u, false, &expected)) {
        return false;
    }
    actual = in;
    player_spawn_ending_object(&actual);
    if (!compare_states("player_spawn_ending_object", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    return true;
}

static void init_player_state_base(MmxState *in, const uint8_t *rom, size_t rom_size) {
    init_state(in, rom, rom_size);
    in->dp = 0x0BA8u;
    in->db = 0x86u;
    in->m8 = true;
    in->x8 = true;
    mmx_wram_w16(in, 0x0BA8u + OBJ_X_POS, 0x0080u);
    mmx_wram_w16(in, 0x0BA8u + OBJ_Y_POS, 0x0080u);
    mmx_wram_w16(in, 0x0BA8u + OBJ_HITBOX, 0xA552u);
    mmx_wram_w16(in, 0x0BA8u + PLAYER_RUN_SPEED, 0x0178u);
    mmx_wram_w16(in, 0x0BA8u + PLAYER_MAX_FALL_SPEED, 0xFA80u);
    mmx_wram_w8(in, 0x0BA8u + PLAYER_FACING, 0x40u);
    mmx_wram_w8(in, 0x0BA8u + PLAYER_SHOOT_ANIM_OFFSET, 0x22u);
    mmx_wram_w8(in, 0x0BA8u + PLAYER_SHOOT_POSE_TIMER, 0xFFu);
    mmx_wram_w8(in, 0x0BA8u + PLAYER_SOLID_FLAGS, 0x04u);
    setup_terrain_tile(in, 0x7000u, 0x00u);
}

static bool test_player_states_part1(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    struct {
        const char *name;
        uint32_t addr;
        void (*fn)(MmxState *);
        uint8_t sub;
        uint8_t step;
        uint8_t pad1;
        uint8_t pad5;
        uint8_t solid;
    } cases[] = {
        { "stand_init", 0x0182EEu, player_state_stand, 0x00u, 0x00u, 0x00u, 0x00u, 0x04u },
        { "stand_walk", 0x0182EEu, player_state_stand, 0x00u, 0x02u, 0x01u, 0x00u, 0x04u },
        { "stand_jump", 0x0182EEu, player_state_stand, 0x00u, 0x02u, 0x80u, 0x80u, 0x04u },
        { "stand_fall", 0x0182EEu, player_state_stand, 0x00u, 0x02u, 0x00u, 0x00u, 0x00u },
        { "walk_start_init", 0x01839Du, player_state_walk_start, 0x02u, 0x00u, 0x01u, 0x00u, 0x04u },
        { "walk_init", 0x018408u, player_state_walk, 0x04u, 0x00u, 0x01u, 0x00u, 0x04u },
        { "walk_jump", 0x018408u, player_state_walk, 0x04u, 0x02u, 0x81u, 0x80u, 0x04u },
        { "jump_init", 0x018486u, player_state_jump, 0x06u, 0x00u, 0x81u, 0x00u, 0x00u },
        { "jump_release", 0x018486u, player_state_jump, 0x06u, 0x02u, 0x00u, 0x00u, 0x00u },
        { "fall_init", 0x018522u, player_state_fall, 0x08u, 0x00u, 0x01u, 0x00u, 0x00u },
        { "fall_land", 0x018522u, player_state_fall, 0x08u, 0x02u, 0x00u, 0x00u, 0x04u },
        { "land_init", 0x018600u, player_state_land, 0x0Au, 0x00u, 0x00u, 0x00u, 0x04u },
        { "hurt_init", 0x01865Bu, player_state_hurt, 0x0Eu, 0x00u, 0x00u, 0x00u, 0x00u },
        { "hurt_step", 0x01865Bu, player_state_hurt, 0x0Eu, 0x02u, 0x00u, 0x00u, 0x04u },
        { "wall_kick_init", 0x018718u, player_state_wall_kick, 0x10u, 0x00u, 0x80u, 0x00u, 0x00u },
        { "wall_kick_rise", 0x018718u, player_state_wall_kick, 0x10u, 0x04u, 0x80u, 0x00u, 0x00u },
        { "wall_slide_init", 0x01883Eu, player_state_wall_slide, 0x12u, 0x00u, 0x01u, 0x00u, 0x01u },
        { "dash_init", 0x01890Eu, player_state_dash, 0x14u, 0x00u, 0x01u, 0x00u, 0x04u },
        { "dash_end_init", 0x0189AAu, player_state_dash_end, 0x20u, 0x00u, 0x00u, 0x00u, 0x04u },
        { "warp_in_start", 0x0189FAu, player_state_warp_in, 0x22u, 0x00u, 0x00u, 0x00u, 0x00u },
        { "warp_in_fall", 0x0189FAu, player_state_warp_in, 0x22u, 0x02u, 0x00u, 0x00u, 0x04u },
        { "dead_init", 0x018A4Fu, player_state_dead, 0x0Cu, 0x00u, 0x00u, 0x00u, 0x00u },
        { "dead_flash", 0x018A4Fu, player_state_dead, 0x0Cu, 0x02u, 0x00u, 0x00u, 0x00u },
        { "dead_orbs", 0x018A4Fu, player_state_dead, 0x0Cu, 0x04u, 0x00u, 0x00u, 0x00u },
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_player_state_base(&in, rom, rom_size);
        mmx_wram_w8(&in, 0x0BA8u + OBJ_SUB_STATE, cases[i].sub);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_STEP, cases[i].step);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_PAD + 1u, cases[i].pad1);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_PAD + 5u, cases[i].pad5);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_SOLID_FLAGS, cases[i].solid);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_SPEED, 0x0400u);
        mmx_wram_w8(&in, 0x0BA8u + 0x4Eu, 0x04u);
        mmx_wram_w8(&in, 0x0BA8u + 0x4Fu, 0x40u);
        mmx_wram_w8(&in, 0x0BA8u + 0x8Bu, 0x01u);
        if (!run_rom_routine(snes, &in, cases[i].addr | 0x800000u, false, &expected)) {
            return false;
        }
        actual = in;
        cases[i].fn(&actual);
        if (!compare_states(cases[i].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    return true;
}

static bool test_player_states_part2(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    struct {
        const char *name;
        uint32_t addr;
        void (*fn)(MmxState *);
        uint8_t sub;
        uint8_t step;
        uint8_t solid;
    } cases[] = {
        { "caught_init", 0x018B3Bu, player_state_caught, 0x16u, 0x00u, 0x04u },
        { "frozen", 0x018B4Du, player_state_frozen, 0x18u, 0x00u, 0x04u },
        { "hold", 0x018B4Eu, player_state_hold, 0x1Cu, 0x00u, 0x04u },
        { "wait_init_air", 0x018B57u, player_state_wait, 0x1Eu, 0x00u, 0x00u },
        { "wait_init_gnd", 0x018B57u, player_state_wait, 0x1Eu, 0x00u, 0x04u },
        { "stage_clear_init", 0x018BB1u, player_state_stage_clear, 0x1Au, 0x00u, 0x04u },
        { "stage_clear_center", 0x018BB1u, player_state_stage_clear, 0x1Au, 0x04u, 0x04u },
        { "stage_clear_fanfare", 0x018BB1u, player_state_stage_clear, 0x1Au, 0x06u, 0x04u },
        { "stage_clear_beam", 0x018BB1u, player_state_stage_clear, 0x1Au, 0x0Cu, 0x04u },
        { "ladder_grab", 0x018D33u, player_state_ladder_grab, 0x24u, 0x00u, 0x00u },
        { "ladder_top_exit", 0x018D73u, player_state_ladder_top_exit, 0x26u, 0x00u, 0x00u },
        { "ladder_top_enter", 0x018DB5u, player_state_ladder_top_enter, 0x28u, 0x00u, 0x04u },
        { "ladder_init", 0x018DEBu, player_state_ladder, 0x2Au, 0x00u, 0x00u },
        { "ride_armor", 0x018E7Fu, player_state_ride_armor, 0x2Cu, 0x00u, 0x04u },
        { "stun_fall_init", 0x018E90u, player_state_stun_fall, 0x2Eu, 0x00u, 0x00u },
        { "stun_fall_land", 0x018E90u, player_state_stun_fall, 0x2Eu, 0x02u, 0x04u },
        { "stun_pose", 0x018F33u, player_state_stun_pose, 0x3Cu, 0x00u, 0x04u },
        { "pose_2", 0x018F4Bu, player_state_pose_2, 0x30u, 0x00u, 0x04u },
        { "health_refill_init", 0x018F58u, player_state_health_refill, 0x3Eu, 0x00u, 0x04u },
        { "health_refill_wait", 0x018F58u, player_state_health_refill, 0x3Eu, 0x02u, 0x04u },
        { "health_refill_tick", 0x018F58u, player_state_health_refill, 0x3Eu, 0x04u, 0x04u },
        { "scripted_charge_init", 0x018FBEu, player_state_scripted_charge, 0x40u, 0x00u, 0x04u },
        { "scripted_charge_wait", 0x018FBEu, player_state_scripted_charge, 0x40u, 0x02u, 0x04u },
        { "hadouken_start", 0x019017u, player_state_hadouken, 0x42u, 0x00u, 0x04u },
        { "hadouken_fire", 0x019017u, player_state_hadouken, 0x42u, 0x02u, 0x04u },
        { "ending_start_dash", 0x01905Bu, player_state_ending, 0x44u, 0x02u, 0x04u },
        { "ending_fade_white", 0x01905Bu, player_state_ending, 0x44u, 0x06u, 0x04u },
        { "ending_white_flash", 0x01905Bu, player_state_ending, 0x44u, 0x08u, 0x04u },
        { "scene_steps_0", 0x019186u, player_state_scene_steps, 0x32u, 0x00u, 0x04u },
        { "teleport_out_start", 0x0191E7u, player_state_teleport_out, 0x34u, 0x00u, 0x04u },
        { "teleport_out_launch", 0x0191E7u, player_state_teleport_out, 0x34u, 0x02u, 0x04u },
        { "knockdown_init", 0x019249u, player_state_knockdown, 0x36u, 0x00u, 0x00u },
        { "knockdown_fall", 0x019249u, player_state_knockdown, 0x36u, 0x02u, 0x04u },
        { "knockdown_recover", 0x019249u, player_state_knockdown, 0x36u, 0x06u, 0x04u },
        { "victory_pose", 0x0192F3u, player_state_victory_pose, 0x38u, 0x00u, 0x04u },
        { "scripted_walk_init", 0x019318u, player_state_scripted_walk, 0x3Au, 0x00u, 0x04u },
        { "scripted_walk_start", 0x019318u, player_state_scripted_walk, 0x3Au, 0x04u, 0x04u },
        { "scripted_walk_step", 0x019318u, player_state_scripted_walk, 0x3Au, 0x06u, 0x04u },
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_player_state_base(&in, rom, rom_size);
        mmx_wram_w8(&in, 0x0BA8u + OBJ_SUB_STATE, cases[i].sub);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_STEP, cases[i].step);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_SOLID_FLAGS, cases[i].solid);
        mmx_wram_w8(&in, 0x0BA8u + OBJ_TERRAIN_FLAGS, cases[i].solid);
        mmx_wram_w8(&in, 0x0BA8u + OBJ_ANIM_FLAGS, 0x80u);
        mmx_wram_w8(&in, 0x0BA8u + 0x8Bu, 0x01u);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_HEALTH, 0x0Fu);
        mmx_wram_w8(&in, WRAM_MAX_HEALTH, 0x10u);
        mmx_wram_w8(&in, 0x0BA8u + PLAYER_KNOCKDOWN_TIMER, 0x01u);
        mmx_wram_w8(&in, 0x1F3Cu, 0x01u);
        mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
        mmx_wram_w8(&in, WRAM_COLDATA_BLUE, 0x1Eu);
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0000u);
        if (!run_rom_routine(snes, &in, cases[i].addr | 0x800000u, false, &expected)) {
            return false;
        }
        actual = in;
        cases[i].fn(&actual);
        if (!compare_states(cases[i].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_player_state_base(&in, rom, rom_size);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x00u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    if (!run_rom_routine(snes, &in, 0x01812Eu, true, &expected)) {
        return false;
    }
    actual = in;
    player_update(&actual);
    if (!compare_states("player_update_init", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    in = expected;
    mmx_wram_w8(&in, 0x0BA8u + OBJ_SUB_STATE, 0x00u);
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_STEP, 0x00u);
    mmx_wram_w8(&in, 0x0BA8u + OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_wram_w8(&in, 0x0BA8u + PLAYER_HEALTH, 0x10u);
    mmx_wram_w8(&in, WRAM_MAX_HEALTH, 0x10u);
    if (!run_rom_routine(snes, &in, 0x01812Eu, true, &expected)) {
        return false;
    }
    actual = in;
    player_update(&actual);
    if (!compare_states("player_update_main", &expected, &actual, REG_DP | REG_DB | REG_FLAGS, in.sp)) {
        return false;
    }

    return true;
}

static bool test_weapon_shots_bank_01(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    struct {
        const char *name;
        uint32_t addr;
        void (*fn)(MmxState *);
        uint8_t type;
        uint8_t state;
        uint8_t sub;
    } cases[] = {
        { "shot_00_init", 0x81A228u, player_shot_buster, 0x00u, 0x00u, 0x00u },
        { "shot_00_move", 0x81A228u, player_shot_buster, 0x00u, 0x02u, 0x00u },
        { "shot_00_deflect", 0x81A228u, player_shot_buster, 0x00u, 0x04u, 0x00u },
        { "shot_00_hit", 0x81A228u, player_shot_buster, 0x00u, 0x06u, 0x00u },
        { "shot_01_init", 0x81A2D2u, player_shot_charge_1, 0x01u, 0x00u, 0x00u },
        { "shot_01_muzzle", 0x81A2D2u, player_shot_charge_1, 0x01u, 0x02u, 0x00u },
        { "shot_01_fly", 0x81A2D2u, player_shot_charge_1, 0x01u, 0x02u, 0x02u },
        { "shot_01_spark", 0x81A2D2u, player_shot_charge_1, 0x01u, 0x04u, 0x00u },
        { "shot_01_hit", 0x81A2D2u, player_shot_charge_1, 0x01u, 0x08u, 0x00u },
        { "shot_01_del", 0x81A2D2u, player_shot_charge_1, 0x01u, 0x08u, 0x04u },
        { "shot_05_init", 0x81A412u, player_shot_unused_spiral, 0x05u, 0x00u, 0x00u },
        { "shot_05_active", 0x81A412u, player_shot_unused_spiral, 0x05u, 0x02u, 0x00u },
        { "shot_05_deflect", 0x81A412u, player_shot_unused_spiral, 0x05u, 0x04u, 0x00u },
        { "shot_05_del", 0x81A412u, player_shot_unused_spiral, 0x05u, 0x08u, 0x00u },
        { "shot_06_init", 0x81A4CCu, player_shot_dash, 0x06u, 0x00u, 0x00u },
        { "shot_06_move", 0x81A4CCu, player_shot_dash, 0x06u, 0x02u, 0x00u },
        { "shot_06_deflect", 0x81A4CCu, player_shot_dash, 0x06u, 0x04u, 0x00u },
        { "shot_06_hit", 0x81A4CCu, player_shot_dash, 0x06u, 0x06u, 0x00u },
        { "shot_1c_init", 0x81A5B6u, player_shot_zero_buster, 0x1Cu, 0x00u, 0x00u },
        { "shot_1c_fly", 0x81A5B6u, player_shot_zero_buster, 0x1Cu, 0x02u, 0x02u },
        { "shot_1c_hit", 0x81A5B6u, player_shot_zero_buster, 0x1Cu, 0x08u, 0x00u },
        { "shot_1c_notify", 0x81A5B6u, player_shot_zero_buster, 0x1Cu, 0x08u, 0x02u },
        { "shot_19_init", 0x81A70Au, player_shot_ride_armor_punch, 0x19u, 0x00u, 0x00u },
        { "shot_1b_init", 0x81A75Bu, player_shot_block_debris, 0x1Bu, 0x00u, 0x00u },
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x1228u;
        in.db = 0x86u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w8(&in, 0x1228u + OBJ_ACTIVE, 0x01u);
        mmx_wram_w8(&in, 0x1228u + OBJ_TYPE, cases[i].type);
        mmx_wram_w8(&in, 0x1228u + OBJ_STATE, cases[i].state);
        mmx_wram_w8(&in, 0x1228u + OBJ_SUB_STATE, cases[i].sub);
        mmx_wram_w16(&in, 0x1228u + OBJ_X_POS, 0x0140u);
        mmx_wram_w16(&in, 0x1228u + OBJ_Y_POS, 0x00C0u);
        mmx_wram_w16(&in, 0x1228u + OBJ_X_SPEED, 0x0400u);
        mmx_wram_w8(&in, 0x1228u + OBJ_ATTR, 0x42u);
        mmx_wram_w8(&in, 0x1228u + OBJ_ANIM, 0x0Eu);
        mmx_wram_w16(&in, 0x1228u + OBJ_SPRITE_SET, 0xAAF3u);
        mmx_wram_w16(&in, 0x1228u + OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
        mmx_wram_w16(&in, 0x1228u + 0x33u, 0x0150u);
        mmx_wram_w16(&in, 0x1228u + 0x35u, 0x00C4u);
        mmx_wram_w16(&in, 0x1228u + 0x38u, 0x0600u);
        mmx_wram_w8(&in, 0x0E68u + OBJ_ACTIVE, 0x01u);
        mmx_wram_w8(&in, 0x0E68u + OBJ_TYPE, 0x2Bu);
        mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0120u);
        mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00B0u);
        mmx_wram_w8(&in, 0x0E3Fu, 0x01u);
        mmx_wram_w8(&in, 0x0E27u, 0x50u);
        mmx_wram_w16(&in, WRAM_RIDE_ARMOR_X_POS, 0x0130u);
        mmx_wram_w16(&in, WRAM_RIDE_ARMOR_Y_POS, 0x00B8u);
        mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
        mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00C0u);
        mmx_wram_w8(&in, 0x0BB9u, 0x42u);
        mmx_wram_w8(&in, WRAM_PLAYER_SHOT_COUNT, 0x02u);
        mmx_wram_w8(&in, WRAM_PLAYER_CHARGE_SHOT_COUNT, 0x01u);
        mmx_wram_w8(&in, WRAM_PLAYER_DASH_SHOT_COUNT, 0x01u);
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0080u);
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0040u);
        if (!run_rom_routine(snes, &in, cases[i].addr, true, &expected)) {
            return false;
        }
        actual = in;
        cases[i].fn(&actual);
        if (!compare_states(cases[i].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    return true;
}

static bool test_drops_and_items_bank_01(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    for (uint16_t seed = 0x0011u; seed < 0x0090u; seed += 0x13u) {
        init_state(&in, rom, rom_size);
        in.dp = 0x0E68u;
        in.db = 0x86u;
        in.m8 = true;
        in.x8 = true;
        in.a = 0x01u;
        mmx_wram_w16(&in, WRAM_PRNG, seed);
        mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0140u);
        mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00B0u);
        if (!run_rom_routine(snes, &in, 0x84A384u, true, &expected)) {
            return false;
        }
        actual = in;
        enemy_drop_item(&actual);
        if (!compare_states("enemy_drop_item", &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0140u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00B0u);
    if (!run_rom_routine(snes, &in, 0x84A44Au, true, &expected)) {
        return false;
    }
    actual = in;
    object_spawn_enemy_explosion(&actual);
    if (!compare_states("object_spawn_enemy_explosion", &expected, &actual, REG_DP | REG_DB, in.sp)) {
        return false;
    }

    struct {
        const char *name;
        uint32_t addr;
        void (*fn)(MmxState *);
        uint8_t state;
        uint8_t sub;
        uint8_t step;
    } icases[] = {
        { "item_weapon_energy_init", 0x81DEB7u, item_weapon_energy, 0x00u, 0x00u, 0x00u },
        { "item_weapon_energy_pop", 0x81DEB7u, item_weapon_energy, 0x02u, 0x00u, 0x00u },
        { "item_weapon_energy_fall", 0x81DEB7u, item_weapon_energy, 0x02u, 0x02u, 0x00u },
        { "item_weapon_energy_gnd", 0x81DEB7u, item_weapon_energy, 0x02u, 0x04u, 0x00u },
        { "item_weapon_energy_col_init", 0x81DEB7u, item_weapon_energy, 0x02u, 0x06u, 0x00u },
        { "item_weapon_energy_col_refill", 0x81DEB7u, item_weapon_energy, 0x02u, 0x06u, 0x02u },
        { "item_weapon_energy_col_unfreeze", 0x81DEB7u, item_weapon_energy, 0x02u, 0x06u, 0x04u },
        { "item_weapon_energy_del", 0x81DEB7u, item_weapon_energy, 0x04u, 0x00u, 0x00u },
        { "item_extra_life_init", 0x81E33Au, item_extra_life, 0x00u, 0x00u, 0x00u },
        { "item_extra_life_pop", 0x81E33Au, item_extra_life, 0x02u, 0x00u, 0x00u },
        { "item_extra_life_fall", 0x81E33Au, item_extra_life, 0x02u, 0x02u, 0x00u },
        { "item_extra_life_gnd_pickup", 0x81E33Au, item_extra_life, 0x02u, 0x04u, 0x00u },
        { "item_extra_life_del", 0x81E33Au, item_extra_life, 0x04u, 0x00u, 0x00u },
    };

    for (size_t i = 0; i < sizeof(icases) / sizeof(icases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x1628u;
        in.db = 0x85u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w8(&in, 0x1628u + OBJ_ACTIVE, 0x01u);
        mmx_wram_w8(&in, 0x1628u + OBJ_STATE, icases[i].state);
        mmx_wram_w8(&in, 0x1628u + OBJ_SUB_STATE, icases[i].sub);
        mmx_wram_w8(&in, 0x1628u + 0x03u, icases[i].step);
        mmx_wram_w16(&in, 0x1628u + OBJ_X_POS, 0x0080u);
        mmx_wram_w16(&in, 0x1628u + OBJ_Y_POS, 0x0080u);
        mmx_wram_w16(&in, 0x1628u + OBJ_HITBOX, 0xD8A5u);
        mmx_wram_w8(&in, 0x1628u + 0x26u, 0x01u);
        mmx_wram_w8(&in, 0x1628u + 0x27u, 0x04u);
        mmx_wram_w8(&in, 0x1628u + 0x28u, 0x01u);
        mmx_wram_w8(&in, 0x1628u + OBJ_TERRAIN_FLAGS, 0x04u);
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0020u);
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0020u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0080u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0080u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0xA552u);
        mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
        mmx_wram_w8(&in, WRAM_PLAYER_WEAPON, 0x01u);
        mmx_wram_w8(&in, WRAM_WEAPON_ENERGY, 0x50u);
        mmx_wram_w8(&in, WRAM_LIVES, 0x03u);
        if (!run_rom_routine(snes, &in, icases[i].addr, true, &expected)) {
            return false;
        }
        actual = in;
        icases[i].fn(&actual);
        if (!compare_states(icases[i].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    return true;
}

static bool test_pickups_and_tanks(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in, expected, actual;

    struct {
        const char *name;
        uint32_t addr;
        void (*fn)(MmxState *);
        uint8_t state;
        uint8_t sub;
        uint8_t step;
        uint8_t hp;
    } cases[] = {
        { "item_health_energy_init", 0x82E342u, item_health_energy, 0x00u, 0x00u, 0x00u, 0x0Cu },
        { "item_health_energy_pop", 0x82E342u, item_health_energy, 0x02u, 0x00u, 0x00u, 0x0Cu },
        { "item_health_energy_fall", 0x82E342u, item_health_energy, 0x02u, 0x02u, 0x00u, 0x0Cu },
        { "item_health_energy_gnd", 0x82E342u, item_health_energy, 0x02u, 0x04u, 0x00u, 0x0Cu },
        { "item_health_energy_col_hp", 0x82E342u, item_health_energy, 0x02u, 0x06u, 0x00u, 0x0Cu },
        { "item_health_energy_col_tank", 0x82E342u, item_health_energy, 0x02u, 0x06u, 0x00u, 0x10u },
        { "item_health_energy_refill", 0x82E342u, item_health_energy, 0x02u, 0x06u, 0x02u, 0x0Cu },
        { "item_health_energy_unfreeze", 0x82E342u, item_health_energy, 0x02u, 0x06u, 0x04u, 0x10u },
        { "item_health_energy_snd", 0x82E342u, item_health_energy, 0x02u, 0x06u, 0x06u, 0x10u },
        { "item_health_energy_del", 0x82E342u, item_health_energy, 0x04u, 0x00u, 0x00u, 0x10u },
        { "item_sub_tank_init", 0x81E4BBu, item_sub_tank, 0x00u, 0x00u, 0x00u, 0x10u },
        { "item_sub_tank_grant", 0x81E4BBu, item_sub_tank, 0x02u, 0x06u, 0x00u, 0x10u },
        { "item_sub_tank_wait", 0x81E4BBu, item_sub_tank, 0x02u, 0x06u, 0x02u, 0x10u },
        { "item_sub_tank_unfreeze", 0x81E4BBu, item_sub_tank, 0x02u, 0x06u, 0x04u, 0x10u },
        { "item_sub_tank_del", 0x81E4BBu, item_sub_tank, 0x04u, 0x00u, 0x00u, 0x10u },
        { "item_heart_tank_init", 0x81E992u, item_heart_tank, 0x00u, 0x00u, 0x00u, 0x10u },
        { "item_heart_tank_col_init", 0x81E992u, item_heart_tank, 0x02u, 0x06u, 0x00u, 0x10u },
        { "item_heart_tank_wait", 0x81E992u, item_heart_tank, 0x02u, 0x06u, 0x02u, 0x10u },
        { "item_heart_tank_grow", 0x81E992u, item_heart_tank, 0x02u, 0x06u, 0x04u, 0x10u },
        { "item_heart_tank_finish", 0x81E992u, item_heart_tank, 0x02u, 0x06u, 0x06u, 0x12u },
        { "item_heart_tank_del", 0x81E992u, item_heart_tank, 0x04u, 0x00u, 0x00u, 0x12u },
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        init_state(&in, rom, rom_size);
        in.dp = 0x1628u;
        in.db = 0x85u;
        in.m8 = true;
        in.x8 = true;
        mmx_wram_w8(&in, 0x1628u + OBJ_ACTIVE, 0x01u);
        mmx_wram_w8(&in, 0x1628u + OBJ_STATE, cases[i].state);
        mmx_wram_w8(&in, 0x1628u + OBJ_SUB_STATE, cases[i].sub);
        mmx_wram_w8(&in, 0x1628u + 0x03u, cases[i].step);
        mmx_wram_w8(&in, 0x1628u + OBJ_PARAM, (cases[i].addr == 0x82E342u) ? 0x00u : 0x02u);
        mmx_wram_w16(&in, 0x1628u + OBJ_X_POS, 0x0080u);
        mmx_wram_w16(&in, 0x1628u + OBJ_Y_POS, 0x0080u);
        mmx_wram_w16(&in, 0x1628u + OBJ_HITBOX, 0xD8A5u);
        mmx_wram_w8(&in, 0x1628u + 0x26u, 0x01u);
        mmx_wram_w8(&in, 0x1628u + 0x27u, 0x02u);
        mmx_wram_w8(&in, 0x1628u + 0x28u, 0x01u);
        mmx_wram_w8(&in, 0x1628u + OBJ_TERRAIN_FLAGS, 0x04u);
        mmx_wram_w8(&in, 0x1628u + OBJ_ANIM, 0x12u);
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0020u);
        mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0020u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_X_POS, 0x0080u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_Y_POS, 0x0080u);
        mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0xA552u);
        mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, cases[i].hp);
        mmx_wram_w8(&in, WRAM_MAX_HEALTH, 0x10u);
        mmx_wram_w8(&in, WRAM_SUB_TANKS, (cases[i].addr == 0x82E342u) ? 0x82u : 0x00u);
        for (uint16_t k = 0; k <= 0x18u; k += 4u) {
            mmx_wram_w8(&in, WRAM_OAM_BUFFER + 3u + k, 0x34u);
        }
        if (!run_rom_routine(snes, &in, cases[i].addr, true, &expected)) {
            return false;
        }
        actual = in;
        cases[i].fn(&actual);
        if (!compare_states(cases[i].name, &expected, &actual, REG_DP | REG_DB, in.sp)) {
            return false;
        }
    }

    return true;
}

static bool verify_routine(Snes *snes, const uint8_t *rom, size_t rom_size, const char *name, uint32_t addr, bool is_long, const MmxState *in, void (*fn)(MmxState *), unsigned reg_mask) {
    (void)rom;
    (void)rom_size;
    MmxState expected;
    MmxState actual;
    if (!run_rom_routine(snes, in, addr, is_long, &expected)) {
        return false;
    }
    actual = *in;
    fn(&actual);
    return compare_states(name, &expected, &actual, reg_mask, in->sp);
}

static void setup_ride_armor_env(MmxState *in, const uint8_t *rom, size_t rom_size, uint8_t sub_state, uint8_t flags, uint8_t terrain_flags) {
    init_state(in, rom, rom_size);
    in->dp = 0x0E18u;
    in->db = 0x86u;
    in->m8 = true;
    in->x8 = true;
    in->wram[WRAM_RIDE_ARMOR_EXISTS] = 0x01u;
    mmx_dp_w8(in, OBJ_STATE, 0x02u);
    mmx_dp_w8(in, OBJ_SUB_STATE, sub_state);
    mmx_dp_w8(in, RIDE_ARMOR_FLAGS, flags);
    mmx_dp_w16(in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w8(in, OBJ_ANIM, 0x4Au);
    mmx_dp_w8(in, OBJ_SPRITE_LIST, 0x02u);
    mmx_dp_w8(in, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(in, OBJ_TERRAIN_FLAGS, terrain_flags);
    mmx_dp_w8(in, ARMOR_HEALTH, 0x10u);
    mmx_dp_w8(in, ARMOR_FACING, 0x40u);
    mmx_dp_w16(in, OBJ_HITBOX, 0xBB42u);
    mmx_dp_w16(in, 0x34u, 0x0178u);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, 0x0080u);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_Y, 0x0020u);
    mmx_wram_w16(in, 0x1E56u, 0x0000u);
    mmx_wram_w16(in, 0x1E58u, 0x0200u);
    mmx_wram_w16(in, 0x1E5Cu, 0x0200u);
    mmx_wram_w8(in, WRAM_GFX_SET_VRAM + 73u, 0x44u);
    mmx_wram_w8(in, WRAM_GFX_SET_ATTR + 73u, 0x22u);
    mmx_wram_w8(in, WRAM_PLAYER_HEALTH, 0x10u);
    mmx_wram_w16(in, WRAM_PLAYER_X_POS, 0x0120u);
    mmx_wram_w16(in, WRAM_PLAYER_Y_POS, 0x00A0u);
    mmx_wram_w16(in, 0x0BC8u, 0xA552u);
    mmx_wram_w16(in, WRAM_PRNG, 0x1357u);
    mmx_wram_w8(in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
}

static bool test_ride_armor(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "armor_spawn_small_debris", 0x83CC46u, false, &in, armor_spawn_small_debris, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "armor_spawn_wreck_debris", 0x83CC52u, false, &in, armor_spawn_wreck_debris, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "armor_spawn_large_debris", 0x83CCBDu, false, &in, armor_spawn_large_debris, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    in.a = 0x000Cu;
    if (!verify_routine(snes, rom, rom_size, "armor_spawn_effect_armor_spark", 0x83CD18u, false, &in, armor_spawn_effect_armor_spark, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "armor_spawn_effect_dust", 0x83CD41u, false, &in, armor_spawn_effect_dust, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "armor_spawn_effect_pair", 0x83CD6Cu, false, &in, armor_spawn_effect_pair, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "armor_spawn_effect_trail", 0x83CDB3u, false, &in, armor_spawn_effect_trail, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_empty_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xBB4Cu);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_empty_mount", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x14u, 0x40u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_board_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x14u, 0x40u, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_board_done", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x02u, 0x40u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_stand_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x02u, 0x40u, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_wram_w16(&in, WRAM_PLAYER_PAD_DATA, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_stand_to_walk", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x02u, 0x40u, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_wram_w16(&in, WRAM_PLAYER_PAD_DATA + 4u, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_dash_btn", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x04u, 0x40u, 0x04u);
    mmx_wram_w16(&in, WRAM_PLAYER_PAD_DATA, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_walk_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x06u, 0x40u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_punch_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x08u, 0x40u, 0x00u);
    mmx_wram_w16(&in, WRAM_PLAYER_PAD_DATA, 0x8100u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_jump_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x0Au, 0x40u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_land_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x0Cu, 0x40u, 0x00u);
    mmx_wram_w16(&in, WRAM_PLAYER_PAD_DATA, 0x8100u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_air_punch_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x0Eu, 0x48u, 0x04u);
    mmx_wram_w16(&in, WRAM_PLAYER_PAD_DATA, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_dash_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x10u, 0x40u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_crouch_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x12u, 0x48u, 0x04u);
    mmx_dp_w8(&in, 0x2Cu, 0x10u);
    mmx_wram_w16(&in, WRAM_PLAYER_PAD_DATA, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_dash_punch_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x16u, 0x40u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_exit_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x18u, 0x40u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_fall_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x02u, 0x40u, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x80u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_fatal_hit", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x02u, 0xC0u, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, RIDE_ARMOR_DESTROY_STEP, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_destroy_init", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x02u, 0x84u, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, RIDE_ARMOR_DESTROY_STEP, 0x04u);
    mmx_dp_w8(&in, 0x2Cu, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_destroy_done", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x02u, 0x42u, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, RIDE_ARMOR_KNOCKBACK_STEP, 0x04u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_knockback_slide", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    setup_ride_armor_env(&in, rom, rom_size, 0x00u, 0x00u, 0x04u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "ride_armor_delete", 0x838000u, true, &in, ride_armor_main, 0)) return false;

    return true;
}

static void setup_shot_b3_env(MmxState *in, const uint8_t *rom, size_t rom_size, uint8_t state, uint8_t sub, uint8_t step) {
    init_state(in, rom, rom_size);
    in->dp = 0x14A8u;
    in->db = 0x86u;
    in->m8 = true;
    in->x8 = true;
    mmx_dp_w8(in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(in, OBJ_STATE, state);
    mmx_dp_w8(in, OBJ_SUB_STATE, sub);
    mmx_dp_w8(in, 0x03u, step);
    mmx_dp_w8(in, OBJ_ATTR, 0x46u);
    mmx_dp_w8(in, OBJ_SCREEN_FLAGS, 0x0Eu);
    mmx_dp_w16(in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(in, 0x33u, 0x0130u);
    mmx_dp_w16(in, 0x35u, 0x00A4u);
    mmx_dp_w16(in, 0x26u, 0xB800u);
    mmx_dp_w8(in, 0x28u, 0x7Fu);
    mmx_dp_w8(in, 0x3Cu, 0x02u);
    mmx_wram_w8(in, 0x0BB9u, 0x40u);
    mmx_wram_w16(in, WRAM_PLAYER_X_POS, 0x0100u);
    mmx_wram_w16(in, WRAM_PLAYER_Y_POS, 0x00A0u);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_X, 0x0080u);
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_Y, 0x0020u);
    mmx_wram_w8(in, WRAM_PLAYER_SHOT_COUNT, 0x02u);
    mmx_wram_w8(in, WRAM_PLAYER_CHARGE_SHOT_COUNT, 0x02u);
    mmx_wram_w8(in, WRAM_PLAYER_HADOUKEN_COUNT, 0x01u);
}

static bool test_weapon_shots_bank_03_part1(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_02_init_main", 0x83898Eu, true, &in, player_shot_charge_2, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "shot_02_init_split", 0x83898Eu, true, &in, player_shot_charge_2, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAAF3u);
    if (!verify_routine(snes, rom, rom_size, "shot_02_charge_start", 0x83898Eu, true, &in, player_shot_charge_2, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Eu);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAAF3u);
    if (!verify_routine(snes, rom, rom_size, "shot_02_split_spawn", 0x83898Eu, true, &in, player_shot_charge_2, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAAF3u);
    if (!verify_routine(snes, rom, rom_size, "shot_02_fly_init", 0x83898Eu, true, &in, player_shot_charge_2, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Eu);
    mmx_dp_w8(&in, 0x38u, 0x01u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAAF3u);
    if (!verify_routine(snes, rom, rom_size, "shot_02_fly_launch", 0x83898Eu, true, &in, player_shot_charge_2, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Eu);
    mmx_dp_w8(&in, 0x38u, 0x01u);
    mmx_dp_w8(&in, 0x39u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0600u);
    mmx_dp_w16(&in, OBJ_Y_SPEED, 0x0100u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0xC0u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAAF3u);
    if (!verify_routine(snes, rom, rom_size, "shot_02_fly_spiral", 0x83898Eu, true, &in, player_shot_charge_2, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAAF3u);
    if (!verify_routine(snes, rom, rom_size, "shot_02_impact_init", 0x83898Eu, true, &in, player_shot_charge_2, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAAF3u);
    if (!verify_routine(snes, rom, rom_size, "shot_02_end_mark", 0x83898Eu, true, &in, player_shot_charge_2, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x04u, 0x00u);
    mmx_dp_w8(&in, 0x38u, 0x01u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAAF3u);
    if (!verify_routine(snes, rom, rom_size, "shot_02_end_delete", 0x83898Eu, true, &in, player_shot_charge_2, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_03_init", 0x838C3Eu, true, &in, player_shot_full_charge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x9Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAB9Au);
    if (!verify_routine(snes, rom, rom_size, "shot_03_muzzle", 0x838C3Eu, true, &in, player_shot_full_charge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x9Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAB9Au);
    if (!verify_routine(snes, rom, rom_size, "shot_03_fly_init", 0x838C3Eu, true, &in, player_shot_full_charge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x9Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAB9Au);
    if (!verify_routine(snes, rom, rom_size, "shot_03_deflect", 0x838C3Eu, true, &in, player_shot_full_charge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x9Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAB9Au);
    if (!verify_routine(snes, rom, rom_size, "shot_03_hit_init", 0x838C3Eu, true, &in, player_shot_full_charge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x04u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_03_hit_del", 0x838C3Eu, true, &in, player_shot_full_charge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_04_init", 0x838DAFu, true, &in, player_shot_hadouken, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0xABu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA957u);
    if (!verify_routine(snes, rom, rom_size, "shot_04_fly_init", 0x838DAFu, true, &in, player_shot_hadouken, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0xABu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA957u);
    if (!verify_routine(snes, rom, rom_size, "shot_04_hit_init", 0x838DAFu, true, &in, player_shot_hadouken, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x04u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_04_hit_del", 0x838DAFu, true, &in, player_shot_hadouken, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_1d_init", 0x83A59Bu, true, &in, player_shot_charge_2_companion, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x54u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAB50u);
    if (!verify_routine(snes, rom, rom_size, "shot_1d_done", 0x83A59Bu, true, &in, player_shot_charge_2_companion, 0)) return false;

    return true;
}

static bool test_weapon_shots_bank_03_part2(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1228u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, 0x3Cu, 0x02u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ACTIVE, 0x01u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_SCREEN_FLAGS, 0x01u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w8(&in, 0x0E68u + 0x28u, 0x01u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0160u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "shot_07_init_target", 0x838E9Du, true, &in, player_shot_homing_torpedo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1228u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x10u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xABE5u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_dp_w8(&in, 0x37u, 0x08u);
    mmx_dp_w8(&in, 0x3Bu, 0x08u);
    mmx_dp_w8(&in, 0x3Du, 0x0Cu);
    mmx_dp_w8(&in, 0x38u, 0x01u);
    mmx_dp_w8(&in, 0x3Eu, 0x01u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ACTIVE, 0x01u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0160u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x0070u);
    if (!verify_routine(snes, rom, rom_size, "shot_07_homing_steer", 0x838E9Du, true, &in, player_shot_homing_torpedo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_07_hit", 0x838E9Du, true, &in, player_shot_homing_torpedo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_08_init_main", 0x8391D2u, true, &in, player_shot_chameleon_sting, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Fu);
    if (!verify_routine(snes, rom, rom_size, "shot_08_muzzle_init", 0x8391D2u, true, &in, player_shot_chameleon_sting, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Fu);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x20u);
    mmx_dp_w8(&in, OBJ_ANIM_TIMER, 0x05u);
    if (!verify_routine(snes, rom, rom_size, "shot_08_muzzle_spread", 0x8391D2u, true, &in, player_shot_chameleon_sting, 0)) return false;
    const MmxState spread = in;
    for (uint32_t i = 0; i < 160u; i++) {
        in = spread;
        mmx_dp_w16(&in, OBJ_Y_POS, (uint16_t)(0x0040u + (i / 5u) * 0x07u));
        for (uint32_t slot = 0; slot < 4u + i % 5u; slot++) {
            mmx_wram_w8(&in, 0x1228u + slot * 0x40u, 0x01u);
        }
        if (!verify_routine(snes, rom, rom_size, "shot_08_muzzle_spread_sweep", 0x8391D2u, true, &in, player_shot_chameleon_sting, 0)) return false;
    }

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Fu);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "shot_08_fly_init", 0x8391D2u, true, &in, player_shot_chameleon_sting, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_08_hit", 0x8391D2u, true, &in, player_shot_chameleon_sting, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_09_init", 0x8392ECu, true, &in, player_shot_rolling_shield, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x48u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAF87u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
    if (!verify_routine(snes, rom, rom_size, "shot_09_muzzle", 0x8392ECu, true, &in, player_shot_rolling_shield, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x48u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAF87u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0400u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x01u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
    if (!verify_routine(snes, rom, rom_size, "shot_09_roll_bounce", 0x8392ECu, true, &in, player_shot_rolling_shield, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x48u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAF87u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0400u);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
    if (!verify_routine(snes, rom, rom_size, "shot_09_roll_floor", 0x8392ECu, true, &in, player_shot_rolling_shield, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAF87u);
    if (!verify_routine(snes, rom, rom_size, "shot_09_hit", 0x8392ECu, true, &in, player_shot_rolling_shield, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_0a_init", 0x83943Du, true, &in, player_shot_fire_wave, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x46u);
    if (!verify_routine(snes, rom, rom_size, "shot_0a_start_init", 0x83943Du, true, &in, player_shot_fire_wave, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x46u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    if (!verify_routine(snes, rom, rom_size, "shot_0a_burn_done", 0x83943Du, true, &in, player_shot_fire_wave, 0)) return false;

    return true;
}

static bool test_weapon_shots_bank_03_part3(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_0b_init", 0x839550u, true, &in, player_shot_storm_tornado, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x87u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAE67u);
    if (!verify_routine(snes, rom, rom_size, "shot_0b_muzzle", 0x839550u, true, &in, player_shot_storm_tornado, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x87u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAE67u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0800u);
    if (!verify_routine(snes, rom, rom_size, "shot_0b_fly", 0x839550u, true, &in, player_shot_storm_tornado, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x04u, 0x00u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAE67u);
    if (!verify_routine(snes, rom, rom_size, "shot_0b_delete", 0x839550u, true, &in, player_shot_storm_tornado, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_0c_init", 0x83965Bu, true, &in, player_shot_electric_spark, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x47u);
    if (!verify_routine(snes, rom, rom_size, "shot_0c_fly_init", 0x83965Bu, true, &in, player_shot_electric_spark, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x47u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w8(&in, OBJ_WALL_TILE, 0x34u);
    if (!verify_routine(snes, rom, rom_size, "shot_0c_split_spawn", 0x83965Bu, true, &in, player_shot_electric_spark, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x04u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x47u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "shot_0c_child_fly", 0x83965Bu, true, &in, player_shot_electric_spark, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x47u);
    if (!verify_routine(snes, rom, rom_size, "shot_0c_fade", 0x83965Bu, true, &in, player_shot_electric_spark, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_0e_init_main", 0x839807u, true, &in, player_shot_shotgun_ice, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "shot_0e_init_shard", 0x839807u, true, &in, player_shot_shotgun_ice, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x44u);
    mmx_dp_w8(&in, 0x37u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0800u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xBF6Cu);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
    if (!verify_routine(snes, rom, rom_size, "shot_0e_fly_trail", 0x839807u, true, &in, player_shot_shotgun_ice, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x00u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0800u);
    if (!verify_routine(snes, rom, rom_size, "shot_0e_hit_burst", 0x839807u, true, &in, player_shot_shotgun_ice, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1228u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, 0x3Cu, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "shot_10_init_salvo", 0x83995Du, true, &in, player_shot_homing_torpedo_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1268u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w8(&in, 0x3Cu, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "shot_10_init_child", 0x83995Du, true, &in, player_shot_homing_torpedo_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_10_hit", 0x83995Du, true, &in, player_shot_homing_torpedo_charged, 0)) return false;

    return true;
}

static bool test_weapon_shots_bank_03_part4(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_11_init", 0x839B7Du, true, &in, player_shot_chameleon_sting_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w16(&in, 0x37u, 0x0169u);
    mmx_dp_w8(&in, 0x3Au, 0x01u);
    mmx_dp_w8(&in, 0x3Cu, 0x01u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    if (!verify_routine(snes, rom, rom_size, "shot_11_active_cycle", 0x839B7Du, true, &in, player_shot_chameleon_sting_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    mmx_wram_w8(&in, WRAM_PLAYER_SHOT_LIMIT, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "shot_11_end", 0x839B7Du, true, &in, player_shot_chameleon_sting_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_12_init", 0x839C53u, true, &in, player_shot_rolling_shield_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x8Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAFB9u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    if (!verify_routine(snes, rom, rom_size, "shot_12_open", 0x839C53u, true, &in, player_shot_rolling_shield_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x8Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAFB9u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    if (!verify_routine(snes, rom, rom_size, "shot_12_shield_init", 0x839C53u, true, &in, player_shot_rolling_shield_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x8Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAFB9u);
    mmx_dp_w8(&in, 0x3Cu, 0x01u);
    mmx_dp_w16(&in, 0x3Au, 0x018Cu);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    if (!verify_routine(snes, rom, rom_size, "shot_12_shield_pal", 0x839C53u, true, &in, player_shot_rolling_shield_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x8Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAFB9u);
    if (!verify_routine(snes, rom, rom_size, "shot_12_close_init", 0x839C53u, true, &in, player_shot_rolling_shield_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x8Eu);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAFB9u);
    if (!verify_routine(snes, rom, rom_size, "shot_12_close_del", 0x839C53u, true, &in, player_shot_rolling_shield_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
    if (!verify_routine(snes, rom, rom_size, "shot_13_init_main", 0x839DD4u, true, &in, player_shot_fire_wave_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x8Cu);
    if (!verify_routine(snes, rom, rom_size, "shot_13_arc_init", 0x839DD4u, true, &in, player_shot_fire_wave_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x8Cu);
    if (!verify_routine(snes, rom, rom_size, "shot_13_burn_init", 0x839DD4u, true, &in, player_shot_fire_wave_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x06u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x8Cu);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0180u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xBFCAu);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
    if (!verify_routine(snes, rom, rom_size, "shot_13_spread_init", 0x839DD4u, true, &in, player_shot_fire_wave_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x04u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_13_delete", 0x839DD4u, true, &in, player_shot_fire_wave_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_14_init_main", 0x839FAAu, true, &in, player_shot_storm_tornado_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x41u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAECFu);
    if (!verify_routine(snes, rom, rom_size, "shot_14_open", 0x839FAAu, true, &in, player_shot_storm_tornado_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x41u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAECFu);
    if (!verify_routine(snes, rom, rom_size, "shot_14_hold", 0x839FAAu, true, &in, player_shot_storm_tornado_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x04u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x41u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAECFu);
    if (!verify_routine(snes, rom, rom_size, "shot_14_close", 0x839FAAu, true, &in, player_shot_storm_tornado_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x06u, 0x00u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAECFu);
    if (!verify_routine(snes, rom, rom_size, "shot_14_delete", 0x839FAAu, true, &in, player_shot_storm_tornado_charged, 0)) return false;

    return true;
}

static bool test_weapon_shots_bank_03_complete(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_15_init", 0x83A0DAu, true, &in, player_shot_electric_spark_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x47u);
    if (!verify_routine(snes, rom, rom_size, "shot_15_muzzle_init", 0x83A0DAu, true, &in, player_shot_electric_spark_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x47u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    if (!verify_routine(snes, rom, rom_size, "shot_15_muzzle_spawn", 0x83A0DAu, true, &in, player_shot_electric_spark_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x47u);
    if (!verify_routine(snes, rom, rom_size, "shot_15_fly_init", 0x83A0DAu, true, &in, player_shot_electric_spark_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x0Au, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_15_delete", 0x83A0DAu, true, &in, player_shot_electric_spark_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1228u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_16_init_main", 0x83A1DBu, true, &in, player_shot_boomerang_cutter_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1228u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x97u);
    mmx_dp_w8(&in, 0x37u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0400u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xADA7u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "shot_16_fly_out", 0x83A1DBu, true, &in, player_shot_boomerang_cutter_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    in.dp = 0x1228u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x97u);
    mmx_dp_w8(&in, 0x37u, 0x01u);
    mmx_dp_w8(&in, 0x38u, 0x08u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xADA7u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "shot_16_orbit", 0x83A1DBu, true, &in, player_shot_boomerang_cutter_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_16_delete", 0x83A1DBu, true, &in, player_shot_boomerang_cutter_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_17_init", 0x83A391u, true, &in, player_shot_shotgun_ice_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x95u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB049u);
    if (!verify_routine(snes, rom, rom_size, "shot_17_form_done", 0x83A391u, true, &in, player_shot_shotgun_ice_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x95u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x40u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC020u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB049u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
    if (!verify_routine(snes, rom, rom_size, "shot_17_drop", 0x83A391u, true, &in, player_shot_shotgun_ice_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x04u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x95u);
    mmx_dp_w8(&in, 0x37u, 0x01u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC020u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB049u);
    if (!verify_routine(snes, rom, rom_size, "shot_17_wait_slide", 0x83A391u, true, &in, player_shot_shotgun_ice_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x06u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x95u);
    mmx_dp_w8(&in, OBJ_X_ACCEL, 0x10u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC020u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB049u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
    if (!verify_routine(snes, rom, rom_size, "shot_17_slide", 0x83A391u, true, &in, player_shot_shotgun_ice_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "shot_17_shatter", 0x83A391u, true, &in, player_shot_shotgun_ice_charged, 0)) return false;

    return true;
}

static bool test_password_and_effects(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    init_state(&in, rom, rom_size);
    in.dp = 0x0000u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w8(&in, 0x1E54u, 0x03u);
    mmx_wram_w8(&in, 0x1E55u, 0x05u);
    if (!verify_routine(snes, rom, rom_size, "password_digits_all", 0x878000u, true, &in, password_digits_update_all, REG_DP)) return false;

    init_state(&in, rom, rom_size);
    in.dp = 0x0000u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w8(&in, 0x1E4Fu, 0x02u);
    mmx_wram_w8(&in, 0x1E4Cu, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "password_cursor_init", 0x87807Eu, true, &in, password_cursor_update, REG_DP)) return false;

    init_state(&in, rom, rom_size);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w8(&in, WRAM_PAD1_PRESSED_HI, 0x09u);
    mmx_dp_w8(&in, 0x07u, 0x02u);
    mmx_dp_w8(&in, 0x04u, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "password_cursor_move", 0x878118u, true, &in, password_cursor_move, 0)) return false;

    init_state(&in, rom, rom_size);
    in.dp = 0x0000u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_wram_w8(&in, 0x1E4Fu, 0x01u);
    mmx_wram_w8(&in, 0x1E4Cu, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "password_items_init", 0x87813Bu, true, &in, password_items_update_all, REG_DP)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0C98u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x46u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    if (!verify_routine(snes, rom, rom_size, "shot_effect_ice_spark_init_shard", 0x878236u, true, &in, shot_effect_ice_spark, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x0C98u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x44u);
    mmx_dp_w8(&in, OBJ_X_ACCEL, 0x01u);
    mmx_wram_w8(&in, 0x1F31u, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "shot_effect_ice_spark_timer_del", 0x878236u, true, &in, shot_effect_ice_spark, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0C98u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x1228u);
    mmx_wram_w8(&in, 0x1228u + OBJ_PARAM, 0x08u);
    if (!verify_routine(snes, rom, rom_size, "shot_effect_boomerang_afterimage_init", 0x8782CCu, true, &in, shot_effect_boomerang_afterimage, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x0C98u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x97u);
    mmx_dp_w8(&in, OBJ_FRAME, 0x01u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x1228u);
    mmx_wram_w8(&in, 0x1228u + OBJ_ACTIVE, 0x01u);
    mmx_wram_w16(&in, 0x1228u + 0x28u, 0x0130u);
    mmx_wram_w16(&in, 0x1228u + 0x3Au, 0x00A4u);
    if (!verify_routine(snes, rom, rom_size, "shot_effect_boomerang_afterimage_follow", 0x8782CCu, true, &in, shot_effect_boomerang_afterimage, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "effect_zero_scene_prop_init", 0x88D859u, true, &in, effect_zero_scene_prop, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "effect_zero_scene_prop_track_del", 0x88D859u, true, &in, effect_zero_scene_prop, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x80u);
    if (!verify_routine(snes, rom, rom_size, "effect_wolf_sigma_part_init_neg", 0x88CF51u, true, &in, effect_wolf_sigma_part, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x08u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Eu);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w8(&in, OBJ_X_SPEED, 0x01u);
    mmx_dp_w8(&in, OBJ_X_SPEED + 1u, 0x03u);
    if (!verify_routine(snes, rom, rom_size, "effect_wolf_sigma_part_anim2_done", 0x88CF51u, true, &in, effect_wolf_sigma_part, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Eu);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    mmx_wram_w8(&in, WRAM_PLAYER_SCRIPT_HOLD, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "effect_vile_hold_ring_init", 0x88E36Bu, true, &in, effect_vile_hold_ring, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Eu);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0002u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    mmx_wram_w8(&in, WRAM_PLAYER_SCRIPT_HOLD, 0x01u);
    mmx_wram_w8(&in, WRAM_PLAYER_PAD_DATA + 5u, 0x80u);
    if (!verify_routine(snes, rom, rom_size, "effect_vile_hold_ring_break_free", 0x88E36Bu, true, &in, effect_vile_hold_ring, 0)) return false;

    return true;
}

static bool test_effects_bank_08_and_items_07(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x44u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_LOADING, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "effect_mandrill_ice_piece_init", 0x88E940u, true, &in, effect_mandrill_ice_piece, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_LOADING, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "effect_launch_octopus_piece_init", 0x88E9C1u, true, &in, effect_launch_octopus_piece, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x05u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x05u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x12u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_small_enemy_piece_init", 0x88EA3Au, true, &in, effect_small_enemy_piece, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_wram_w8(&in, 0x1F3Cu, 0x03u);
    if (!verify_routine(snes, rom, rom_size, "effect_credits_boss_init", 0x88EA6Bu, true, &in, effect_credits_boss, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "effect_sigma_cloak_init", 0x88EB4Bu, true, &in, effect_sigma_cloak, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "effect_sigma_cloak_anim", 0x88EB4Bu, true, &in, effect_sigma_cloak, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 91u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 91u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "item_drop_platform_init", 0x87EE82u, true, &in, item_drop_platform, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x5Cu);
    mmx_dp_w8(&in, 0x2Cu, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "item_drop_platform_trigger", 0x87EE82u, true, &in, item_drop_platform, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 97u, 0x30u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 97u, 0x22u);
    if (!verify_routine(snes, rom, rom_size, "item_blizzard_machine_init", 0x87EF92u, true, &in, item_blizzard_machine, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_X_SPEED + 1u, 0x01u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x11u, 0x40u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    if (!verify_routine(snes, rom, rom_size, "item_blizzard_machine_idle_wind", 0x87EF92u, true, &in, item_blizzard_machine, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w8(&in, 0x1F3Fu, 0x10u);
    if (!verify_routine(snes, rom, rom_size, "item_blizzard_machine_flash_push", 0x87EF92u, true, &in, item_blizzard_machine, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x08u);
    mmx_dp_w8(&in, OBJ_X_SPEED, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "item_blizzard_machine_ascend_del", 0x87EF92u, true, &in, item_blizzard_machine, 0)) return false;

    return true;
}

static bool test_tile_patches(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    init_state(&in, rom, rom_size);
    in.dp = 0x1628u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    in.a = 0x0000u;
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x00u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0000u);
    mmx_wram_w16(&in, WRAM_BG2_CAMERA_X, 0x0000u);
    mmx_wram_w16(&in, WRAM_BG2_CAMERA_Y, 0x0000u);
    mmx_wram_w16(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR, 0x8000u);
    mmx_wram_w8(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u, 0x86u);
    mmx_wram_w16(&in, WRAM_STAGE_LAYER2_BLOCKS_PTR, 0x8000u);
    mmx_wram_w8(&in, WRAM_STAGE_LAYER2_BLOCKS_PTR + 2u, 0x86u);
    if (!verify_routine(snes, rom, rom_size, "tile_patch_apply_0", 0x848000u, true, &in, tile_patch_apply, REG_DP | REG_DB)) return false;

    init_state(&in, rom, rom_size);
    in.dp = 0x1628u;
    in.db = 0x86u;
    in.m8 = true;
    in.x8 = true;
    in.a = 0x0000u;
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x01u);
    mmx_wram_w16(&in, 0x002Cu, 0x0040u);
    mmx_wram_w16(&in, 0x002Eu, 0x0040u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0000u);
    mmx_wram_w16(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR, 0x8000u);
    mmx_wram_w8(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u, 0x86u);
    if (!verify_routine(snes, rom, rom_size, "tile_patch_apply_at_1", 0x848011u, true, &in, tile_patch_apply_at, REG_DP | REG_DB)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0060u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0060u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 18u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 18u, 0x22u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
    if (!verify_routine(snes, rom, rom_size, "item_ceiling_rock_init", 0x87EF19u, true, &in, item_ceiling_rock, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x12u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    if (!verify_routine(snes, rom, rom_size, "effect_bospider_door_init", 0x82E292u, true, &in, effect_bospider_door, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x12u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0060u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0060u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w16(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR, 0x8000u);
    mmx_wram_w8(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u, 0x86u);
    if (!verify_routine(snes, rom, rom_size, "effect_bospider_door_open_done", 0x82E292u, true, &in, effect_bospider_door, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x80u);
    mmx_dp_w8(&in, OBJ_SPAWN_FLAG_ADDR, 0x00u);
    mmx_wram_w16(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR, 0x8000u);
    mmx_wram_w8(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u, 0x86u);
    if (!verify_routine(snes, rom, rom_size, "trigger_tile_patch_step0", 0x83FE44u, true, &in, trigger_tile_patch, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    mmx_wram_w8(&in, WRAM_SCRATCH, 0x80u);
    mmx_wram_w8(&in, WRAM_SCRATCH + 1u, 0x02u);
    mmx_wram_w16(&in, 0x002Cu, 0x0120u);
    mmx_wram_w16(&in, 0x002Eu, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "trigger_tile_patch_spawn", 0x83FE75u, true, &in, trigger_tile_patch_spawn_long, 0)) return false;

    return true;
}

static bool test_items_bank_03(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x0Du);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0500u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0200u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    if (!verify_routine(snes, rom, rom_size, "item_falling_rock_spawner_init", 0x83EF35u, true, &in, item_falling_rock_spawner, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_X_SPEED, 0x01u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0220u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0500u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0200u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x5678u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR, 0x00u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 1u, 0x80u);
    mmx_wram_w8(&in, WRAM_STAGE_COLLISION_PTR + 2u, 0x06u);
    if (!verify_routine(snes, rom, rom_size, "item_falling_rock_spawner_spawn", 0x83EF35u, true, &in, item_falling_rock_spawner, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 90u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 90u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "item_track_platform_init", 0x83EFFEu, true, &in, item_track_platform, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x5Bu);
    mmx_dp_w16(&in, OBJ_PROBE_X, 0x0001u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "item_track_platform_rect_turn", 0x83EFFEu, true, &in, item_track_platform, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x02u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x5Bu);
    mmx_dp_w16(&in, OBJ_PROBE_X, 0x0001u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "item_track_platform_poly_turn", 0x83EFFEu, true, &in, item_track_platform, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 91u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 91u, 0x24u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    if (!verify_routine(snes, rom, rom_size, "item_flamer_platform_init", 0x83F137u, true, &in, item_flamer_platform, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x5Cu);
    mmx_dp_w8(&in, OBJ_X_ACCEL, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_PROBE_X, 0x00E0u);
    if (!verify_routine(snes, rom, rom_size, "item_flamer_platform_rise_spawn", 0x83F137u, true, &in, item_flamer_platform, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x06u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 147u, 0x30u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 147u, 0x22u);
    if (!verify_routine(snes, rom, rom_size, "item_side_platform_init", 0x83F27Du, true, &in, item_side_platform, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x9Cu);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w16(&in, 0x1Eu, 0x0100u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "item_side_platform_move_turn", 0x83F27Du, true, &in, item_side_platform, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x82u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 90u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 90u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "item_square_track_platform_init", 0x83F360u, true, &in, item_square_track_platform, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x5Bu);
    mmx_dp_w8(&in, OBJ_PARAM, 0x82u);
    mmx_dp_w8(&in, 0x26u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "item_square_track_platform_move_turn", 0x83F360u, true, &in, item_square_track_platform, 0)) return false;

    return true;
}

static bool test_items_bank_02_complete(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 35u, 0x25u);
    if (!verify_routine(snes, rom, rom_size, "item_falling_road_init", 0x82E5D6u, true, &in, item_falling_road, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, 0x28u, 0x05u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_PLAYER_TERRAIN_FLAGS, 0x04u);
    mmx_wram_w16(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR, 0x8000u);
    mmx_wram_w8(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u, 0x86u);
    if (!verify_routine(snes, rom, rom_size, "item_falling_road_wait_drop", 0x82E5D6u, true, &in, item_falling_road, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 53u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 53u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "item_collapsing_road_init", 0x82E727u, true, &in, item_collapsing_road, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x30u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "item_collapsing_road_platform_fall", 0x82E727u, true, &in, item_collapsing_road, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 49u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 49u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "item_anglerge_lure_init", 0x82EAC4u, true, &in, item_anglerge_lure, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 49u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "item_anglerge_lure_fall_init", 0x82EAC4u, true, &in, item_anglerge_lure, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "item_cruiziler_ship_background_init", 0x82EBC8u, true, &in, item_cruiziler_ship_background, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x04u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w16(&in, 0x1Au, 0x0E68u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x1500u);
    mmx_wram_w8(&in, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    mmx_wram_w8(&in, WRAM_SUB_SCREEN_LAYERS, 0x13u);
    if (!verify_routine(snes, rom, rom_size, "item_cruiziler_ship_background_slide_setup", 0x82EBC8u, true, &in, item_cruiziler_ship_background, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w16(&in, 0x1Au, 0x0E68u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x1000u);
    if (!verify_routine(snes, rom, rom_size, "item_cruiziler_ship_background_hide_a", 0x82EBC8u, true, &in, item_cruiziler_ship_background, 0)) return false;

    return true;
}

static bool test_items_bank_01_complete(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, 0x29u, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ATTR, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "item_hoganmer_shield_init", 0x81E16Bu, true, &in, item_hoganmer_shield, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x02u);
    mmx_dp_w8(&in, 0x27u, 0x08u);
    mmx_dp_w16(&in, 0x29u, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_STATE, 0x02u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_SUB_STATE, 0x00u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0120u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ATTR, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "item_hoganmer_shield_follow_sync", 0x81E16Bu, true, &in, item_hoganmer_shield, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x22u);
    mmx_dp_w8(&in, 0x18u, 0x40u);
    mmx_dp_w16(&in, 0x29u, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ATTR, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "item_hoganmer_shield_break", 0x81E16Bu, true, &in, item_hoganmer_shield, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 25u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 25u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "item_boss_door_init", 0x81E6C5u, true, &in, item_boss_door, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0xFFu);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Bu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0120u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_SPEED, 0x0074u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0128u);
    mmx_wram_w16(&in, 0x1E60u, 0x0128u);
    if (!verify_routine(snes, rom, rom_size, "item_boss_door_walk_done", 0x81E6C5u, true, &in, item_boss_door, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 25u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 25u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "item_scripted_door_init", 0x81EBB8u, true, &in, item_scripted_door, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x01u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "item_scripted_door_timer_fire", 0x81EBB8u, true, &in, item_scripted_door, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 25u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 25u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "item_storm_eagle_door_init", 0x81EC50u, true, &in, item_storm_eagle_door, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x00u, 0x00u);
    in.dp = 0x1628u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0xFFu);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Bu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0120u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0110u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_SPEED, 0xFF8Cu);
    if (!verify_routine(snes, rom, rom_size, "item_storm_eagle_door_walk_done", 0x81EC50u, true, &in, item_storm_eagle_door, 0)) return false;

    return true;
}

static bool test_boomerang_and_effect_zero_scene_actor(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x05u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 0x10u, 0x22u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 0x10u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "enemy_init_common", 0x82827Du, true, &in, enemy_init_common, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1228u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, 0x0BB9u, 0x40u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "player_shot_boomerang_cutter_init", 0x8283B0u, true, &in, player_shot_boomerang_cutter, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1228u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x05u);
    mmx_dp_w8(&in, 0x37u, 0x01u);
    mmx_dp_w8(&in, 0x38u, 0x08u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0480u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xBF68u);
    if (!verify_routine(snes, rom, rom_size, "player_shot_boomerang_cutter_fly_out_turn", 0x8283B0u, true, &in, player_shot_boomerang_cutter, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    in.dp = 0x1228u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x05u);
    mmx_dp_w8(&in, 0x37u, 0x01u);
    mmx_dp_w8(&in, 0x38u, 0x14u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xBF68u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0xBF68u);
    mmx_wram_w8(&in, WRAM_PLAYER_SHOT_COUNT, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "player_shot_boomerang_cutter_homing_catch", 0x8283B0u, true, &in, player_shot_boomerang_cutter, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0800u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0500u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x059Fu);
    mmx_wram_w8(&in, WRAM_PLAYER_TERRAIN_FLAGS, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "effect_zero_scene_actor_init", 0x88E3E5u, true, &in, effect_zero_scene_actor, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x05u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0800u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x05A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_zero_scene_actor_fall_land", 0x88E3E5u, true, &in, effect_zero_scene_actor, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x08u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x08u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0800u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    if (!verify_routine(snes, rom, rom_size, "effect_zero_scene_actor_wait_spawn", 0x88E3E5u, true, &in, effect_zero_scene_actor, 0)) return false;

    return true;
}

static bool test_obj_1928_bank_07(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x2Eu);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "effect_light_window_init", 0x87F110u, true, &in, effect_light_window, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x80u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0200u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "effect_light_window_band_spawn", 0x87F110u, true, &in, effect_light_window, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ATTR, 0x40u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0120u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, 0x0E68u + 0x36u, 0x01u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 105u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 105u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "effect_kuwanger_afterimage_init", 0x87F3C0u, true, &in, effect_kuwanger_afterimage, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 0x10u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 0x10u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "effect_fire_plume_base_init", 0x87F42Au, true, &in, effect_fire_plume_base, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x01u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, OBJ_SPAWN_FLAG_ADDR, 0x01u);
    mmx_dp_w16(&in, OBJ_GRAVITY, 0x0010u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x05u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    if (!verify_routine(snes, rom, rom_size, "effect_smoke_emitter_emit_spark", 0x87F477u, true, &in, effect_smoke_emitter, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x80u);
    mmx_dp_w8(&in, OBJ_SPAWN_FLAG_ADDR, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_smoke_init_fly", 0x87F56Fu, true, &in, effect_smoke, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    if (!verify_routine(snes, rom, rom_size, "effect_screen_darkness_init", 0x87F5FFu, true, &in, effect_screen_darkness, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x17u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x01u);
    mmx_dp_w8(&in, OBJ_X_ACCEL, 0x05u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    if (!verify_routine(snes, rom, rom_size, "effect_screen_darkness_fade_in", 0x87F5FFu, true, &in, effect_screen_darkness, 0)) return false;

    return true;
}

static bool test_obj_1d08_bank_02(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x1B80u);
    if (!verify_routine(snes, rom, rom_size, "trigger_death_rogumer_start_lock", 0x82FB36u, true, &in, trigger_death_rogumer_start, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x01u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x01u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x1B00u);
    if (!verify_routine(snes, rom, rom_size, "trigger_death_rogumer_start_spawn", 0x82FB36u, true, &in, trigger_death_rogumer_start, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x04u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "trigger_sea_attacker_spawner_spawn", 0x82FB74u, true, &in, trigger_sea_attacker_spawner, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0200u);
    if (!verify_routine(snes, rom, rom_size, "trigger_water_level_init", 0x82FCB0u, true, &in, trigger_water_level, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, 0x04u, 0xFFu);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0240u);
    if (!verify_routine(snes, rom, rom_size, "trigger_color_fade_tint", 0x82FD0Au, true, &in, trigger_color_fade, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x01u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_SCREEN_FLAGS, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x08u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    if (!verify_routine(snes, rom, rom_size, "trigger_water_drop_spawner_spawn", 0x82FDCDu, true, &in, trigger_water_drop_spawner, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_wram_w8(&in, WRAM_WEAPON_ENERGY + 9u, 0x40u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0080u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0040u);
    if (!verify_routine(snes, rom, rom_size, "trigger_beaten_stage_exit_trigger", 0x82FE0Eu, true, &in, trigger_beaten_stage_exit, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x01u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "trigger_utuboros_start_spawn", 0x82FE50u, true, &in, trigger_utuboros_start, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "trigger_slide_cannon_platform_init_spawn", 0x82FE7Bu, true, &in, trigger_slide_cannon_platform, 0)) return false;

    return true;
}

static bool test_obj_1d08_banks_03_07_08(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "stage_gfx_load_task_start_long", 0x80B071u, true, &in, stage_gfx_load_task_start_long, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "stage_vram_upload_task_start_long", 0x80B416u, true, &in, stage_vram_upload_task_start_long, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0900u);
    mmx_wram_w8(&in, 0x1F7Du, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "trigger_hideout_graphics_load_gfx", 0x88EBC1u, true, &in, trigger_hideout_graphics, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x15u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x35u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    if (!verify_routine(snes, rom, rom_size, "trigger_stage_graphics_switch_cross_in_gfx", 0x83FD7Bu, true, &in, trigger_stage_graphics_switch, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_wram_w8(&in, WRAM_CHECKPOINT, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "trigger_boss_gate_blocks_init", 0x87F797u, true, &in, trigger_boss_gate_blocks, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "trigger_empty_init", 0x87F8A0u, true, &in, trigger_empty, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0600u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0640u);
    if (!verify_routine(snes, rom, rom_size, "trigger_rt_55j_arena_wait_player", 0x87FB40u, true, &in, trigger_rt_55j_arena, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x06u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "trigger_rt_55j_arena_wait_item", 0x87FB40u, true, &in, trigger_rt_55j_arena, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x01u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "trigger_travelling_spark_spawner_spawn", 0x87FCE7u, true, &in, trigger_travelling_spark_spawner, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x1B60u);
    mmx_wram_w16(&in, 0x1E60u, 0x1B60u);
    mmx_wram_w8(&in, 0x1F49u, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "trigger_storm_eagle_start_spawn_boss", 0x87FD4Fu, true, &in, trigger_storm_eagle_start, 0)) return false;

    return true;
}

static bool test_obj_1d08_bank_01(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x00u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "trigger_camera_region_load_region", 0x81F6ABu, true, &in, trigger_camera_region, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0940u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0120u);
    if (!verify_routine(snes, rom, rom_size, "trigger_unused_window_mask_hdma", 0x81F772u, true, &in, trigger_unused_window_mask, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x03u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "trigger_background_section_slide", 0x81F885u, true, &in, trigger_background_section, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x02u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "trigger_line_crossing_set_cam", 0x81F92Au, true, &in, trigger_line_crossing, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x02u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "trigger_line_crossing_check_0e", 0x81F92Au, true, &in, trigger_line_crossing, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "trigger_sine_faller_spawner_spawn", 0x81FC57u, true, &in, trigger_sine_faller_spawner, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    if (!verify_routine(snes, rom, rom_size, "trigger_launch_octopus_spawner_spawn", 0x81FCEDu, true, &in, trigger_launch_octopus_spawner, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    if (!verify_routine(snes, rom, rom_size, "trigger_chill_penguin_spawner_spawn", 0x81FD7Cu, true, &in, trigger_chill_penguin_spawner, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1D08u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_CHECKPOINT, 0x00u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x3579u);
    if (!verify_routine(snes, rom, rom_size, "trigger_debris_shower_explode", 0x81FE09u, true, &in, trigger_debris_shower, 0)) return false;

    return true;
}

static bool test_obj_1928_bank_01(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 4u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "effect_planty_fragment_init", 0x81EE2Bu, true, &in, effect_planty_fragment, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x05u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_explosion_init", 0x81EE97u, true, &in, effect_explosion, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x08u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 137u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 137u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "effect_falling_particle_init", 0x81EEC7u, true, &in, effect_falling_particle, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_hoganmer_shield_piece_init", 0x81EF1Au, true, &in, effect_hoganmer_shield_piece, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x04u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "effect_chain_ball_link_sub_init", 0x81EF7Bu, true, &in, effect_chain_ball_link, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x80u);
    mmx_dp_w8(&in, OBJ_SPAWN_FLAG_ADDR, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_puff_init", 0x81F001u, true, &in, effect_puff, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "effect_unused_screen_center_init", 0x81F091u, true, &in, effect_unused_screen_center, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_player_overlay_init", 0x81F0D7u, true, &in, effect_player_overlay, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 24u, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "effect_splash_init", 0x81F12Du, true, &in, effect_splash, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0EA8u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ACTIVE, 0x01u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ATTR, 0x20u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0100u);
    mmx_wram_w16(&in, 0x0E68u + 0x31u, 0x0140u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 22u, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "effect_grappling_arm_link_init_follow", 0x81F1EBu, true, &in, effect_grappling_arm_link, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_death_orb_init", 0x81F2D6u, true, &in, effect_death_orb, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, 0x0Cu, 0x0E68u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0120u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_road_attacker_piece_init", 0x81F36Eu, true, &in, effect_road_attacker_piece, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 30u, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "effect_crusher_claw_link_init", 0x81F400u, true, &in, effect_crusher_claw_link, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 30u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 30u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "effect_crusher_debris_init", 0x81F437u, true, &in, effect_crusher_debris, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "effect_cruiziler_ship_init", 0x81F493u, true, &in, effect_cruiziler_ship, 0)) return false;

    return true;
}

static bool test_obj_1928_bank_03(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.a = 0x0015u;
    if (!verify_routine(snes, rom, rom_size, "text_box_task_start", 0x80E9D8u, true, &in, text_box_task_start, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_scrap_robo_piece_init", 0x83F40Fu, true, &in, effect_scrap_robo_piece, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    if (!verify_routine(snes, rom, rom_size, "effect_storm_eagle_debris_init", 0x83F49Du, true, &in, effect_storm_eagle_debris, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x01u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_X_SUB, 0x80u);
    mmx_dp_w8(&in, OBJ_X_POS, 0x70u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x05u);
    if (!verify_routine(snes, rom, rom_size, "effect_dialogue_window_init", 0x83F51Au, true, &in, effect_dialogue_window, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    mmx_wram_w8(&in, WRAM_SCRATCH + 0u, 0x80u);
    mmx_wram_w8(&in, WRAM_SCRATCH + 2u, 0x70u);
    mmx_wram_w8(&in, WRAM_SCRATCH + 4u, 0x40u);
    mmx_wram_w8(&in, WRAM_SCRATCH + 6u, 0x20u);
    mmx_wram_w8(&in, WRAM_SCRATCH + 8u, 0x05u);
    if (!verify_routine(snes, rom, rom_size, "effect_dialogue_window_spawn_long", 0x83F74Au, true, &in, effect_dialogue_window_spawn_long, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "effect_ending_window_init", 0x83F781u, true, &in, effect_ending_window, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x2Bu);
    mmx_dp_w8(&in, OBJ_PARAM, 0x82u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    if (!verify_routine(snes, rom, rom_size, "effect_debris_init", 0x83F945u, true, &in, effect_debris, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 73u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 73u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "effect_armor_spark_init", 0x83F9F4u, true, &in, effect_armor_spark, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 38u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 38u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "effect_death_rogumer_smoke_init", 0x83FA36u, true, &in, effect_death_rogumer_smoke, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x2Fu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0500u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0200u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0400u);
    mmx_wram_w16(&in, WRAM_CAMERA_PREV_X, 0x0400u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "effect_background_wave_init", 0x83FACFu, true, &in, effect_background_wave, 0)) return false;

    return true;
}

static bool test_obj_1928_bank_02_part1(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 0x10u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 0x10u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "effect_dust_init", 0x82EDA5u, true, &in, effect_dust, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 35u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 35u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "effect_unused_piece_init", 0x82EE20u, true, &in, effect_unused_piece, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 41u, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "effect_water_bubble_init", 0x82EE69u, true, &in, effect_water_bubble, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x18u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 41u, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "effect_water_surface_init", 0x82EF14u, true, &in, effect_water_surface, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x02u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0200u);
    if (!verify_routine(snes, rom, rom_size, "effect_stage_layer_setup_lv2", 0x82F03Au, true, &in, effect_stage_layer_setup, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "effect_stage_layer_setup_lv0", 0x82F03Au, true, &in, effect_stage_layer_setup, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_FRAME, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "effect_utuboros_wreck_init", 0x82F116u, true, &in, effect_utuboros_wreck, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 24u, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "effect_weaving_bubble_arc_init", 0x82F192u, true, &in, effect_weaving_bubble, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 49u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 49u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "effect_anglerge_falling_part_init", 0x82F35Au, true, &in, effect_anglerge_falling_part, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ACTIVE, 0x01u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 49u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 49u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "effect_anglerge_lit_part_init", 0x82F3D0u, true, &in, effect_anglerge_lit_part, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 45u, 0x25u);
    if (!verify_routine(snes, rom, rom_size, "effect_bee_blader_rotor_init", 0x82F465u, true, &in, effect_bee_blader_rotor, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 56u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 56u, 0x24u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x3579u);
    if (!verify_routine(snes, rom, rom_size, "effect_water_drop_init", 0x82F4E7u, true, &in, effect_water_drop, 0)) return false;

    return true;
}

static bool test_obj_1928_bank_02_complete(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x21u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x08u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    if (!verify_routine(snes, rom, rom_size, "effect_highway_traffic_init", 0x82F554u, true, &in, effect_highway_traffic, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_crumble_dust_init", 0x82F618u, true, &in, effect_crumble_dust, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_road_fragment_init", 0x82F63Eu, true, &in, effect_road_fragment, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_falling_road_piece_init", 0x82F690u, true, &in, effect_falling_road_piece, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "effect_bee_blader_piece_init", 0x82F6F6u, true, &in, effect_bee_blader_piece, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 63u, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "effect_cruiziler_core_init", 0x82F765u, true, &in, effect_cruiziler_core, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x27u);
    mmx_wram_w16(&in, WRAM_BG2_CAMERA_Y, 0x02D0u);
    if (!verify_routine(snes, rom, rom_size, "effect_water_wave_init", 0x82F7C8u, true, &in, effect_water_wave, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "effect_rising_puff_init", 0x82F905u, true, &in, effect_rising_puff, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0120u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 92u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 92u, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "effect_thunder_slimer_overlay_init", 0x82F949u, true, &in, effect_thunder_slimer_overlay, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x33u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "effect_palette_cycle_init", 0x82F9E1u, true, &in, effect_palette_cycle, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 37u, 0x24u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    if (!verify_routine(snes, rom, rom_size, "effect_capsule_spark_init", 0x82FA71u, true, &in, effect_capsule_spark, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1928u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0120u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 143u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 143u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "effect_rangda_bangda_nose_overlay_init", 0x82FAF1u, true, &in, effect_rangda_bangda_nose_overlay, 0)) return false;

    return true;
}

static bool test_enemy_shots_bank_08(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x05u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_dodge_blaster_init", 0x829B82u, true, &in, enemy_shot_dodge_blaster, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_wolf_sigma_lightning_init", 0x88E8A5u, true, &in, enemy_shot_wolf_sigma_lightning, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_sigma_charged_init", 0x88D0BAu, true, &in, enemy_shot_sigma_charged, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x03u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_sigma_falling_init", 0x88D142u, true, &in, enemy_shot_sigma_falling, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_rangda_bangda_init", 0x888000u, true, &in, enemy_shot_rangda_bangda, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 138u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_mandrill_spark_init", 0x88803Cu, true, &in, enemy_shot_mandrill_spark, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x05u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_velguarder_init", 0x888108u, true, &in, enemy_shot_velguarder, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_STATE, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_bospider_spiderling_init", 0x888162u, true, &in, enemy_shot_bospider_spiderling, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_sigma_slash_init", 0x8882C4u, true, &in, enemy_shot_sigma_slash, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_sigma_aimed_init", 0x88833Cu, true, &in, enemy_shot_sigma_aimed, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x05u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_vile_splitting_init", 0x8883BEu, true, &in, enemy_shot_vile_splitting, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x05u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_vile_hold_init", 0x8884B0u, true, &in, enemy_shot_vile_hold, 0)) return false;

    return true;
}

static bool test_enemy_shots_bank_07(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 32u, 0x20u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_chameleon_spike_init_p0", 0x878328u, true, &in, enemy_shot_chameleon_spike, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 32u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_chameleon_spike_init_p2", 0x878328u, true, &in, enemy_shot_chameleon_spike, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 107u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_octopus_whirlpool_init", 0x8783FFu, true, &in, enemy_shot_octopus_whirlpool, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 106u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_octopus_missile_init", 0x8784D8u, true, &in, enemy_shot_octopus_missile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_leaking_pipe_drop_init", 0x87858Fu, true, &in, enemy_shot_leaking_pipe_drop, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 1u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_mammoth_fireball_init", 0x878637u, true, &in, enemy_shot_mammoth_fireball, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 1u, 0x20u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_mammoth_oil_init", 0x8786E2u, true, &in, enemy_shot_mammoth_oil, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_ray_bit_init", 0x8788B5u, true, &in, enemy_shot_ray_bit, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_snow_shooter_init", 0x878968u, true, &in, enemy_shot_snow_shooter, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_storm_eagle_gust_init", 0x8789BFu, true, &in, enemy_shot_storm_eagle_gust, 0)) return false;

    return true;
}

static bool test_enemy_shots_bank_03(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_metall_bullet_init", 0x83A605u, true, &in, enemy_shot_metall_bullet, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_cannon_bullet_init", 0x83A652u, true, &in, enemy_shot_cannon_bullet, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_pickaxe_init", 0x83A6B4u, true, &in, enemy_shot_pickaxe, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_crag_man_rock_init_p0", 0x83A73Eu, true, &in, enemy_shot_crag_man_rock, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_crag_man_rock_init_p1", 0x83A73Eu, true, &in, enemy_shot_crag_man_rock, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 92u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_thunder_slimer_slime_init", 0x83A8BDu, true, &in, enemy_shot_thunder_slimer_slime, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 105u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_kuwanger_boomerang_init", 0x83AB58u, true, &in, enemy_shot_kuwanger_boomerang, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_sensor_turret_init", 0x83AC6Au, true, &in, enemy_shot_sensor_turret, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_mega_tortoise_bomb_init", 0x83AD4Bu, true, &in, enemy_shot_mega_tortoise_bomb, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_cannon_angled_bullet_init", 0x83AE3Fu, true, &in, enemy_shot_cannon_angled_bullet, 0)) return false;

    return true;
}

static bool test_enemy_shots_bank_01_part1(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, 0x33u, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ATTR, 0x42u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_chain_ball_init", 0x81A7A3u, true, &in, enemy_shot_chain_ball, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w8(&in, 0x35u, 0x08u);
    mmx_dp_w16(&in, 0x33u, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ATTR, 0x40u);
    mmx_wram_w8(&in, 0x0E68u + 0x27u, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_chain_ball_aim", 0x81A7A3u, true, &in, enemy_shot_chain_ball, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x42u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_flammingle_init", 0x81AB2Eu, true, &in, enemy_shot_flammingle, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x3Cu, 0x42u);
    mmx_dp_w8(&in, 0x27u, 0x04u);
    mmx_dp_w16(&in, 0x3Au, 0x0E68u);
    mmx_wram_w16(&in, 0x0E68u + OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x09u);
    mmx_dp_w8(&in, OBJ_ANIM_TIMER, 0x05u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_flammingle_aim", 0x81AB2Eu, true, &in, enemy_shot_flammingle, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_iworm_init", 0x81AC06u, true, &in, enemy_shot_iworm, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x0Bu);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC0B2u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_iworm_rise", 0x81AC06u, true, &in, enemy_shot_iworm, 0)) return false;

    return true;
}

static bool test_enemy_shots_bank_01_complete(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ATTR, 0x42u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_grappling_arm_init", 0x81AE28u, true, &in, enemy_shot_grappling_arm, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SPAWN_FLAG_ADDR, 0x00u);
    mmx_dp_w8(&in, OBJ_SPAWN_FLAG_ADDR + 1u, 0x04u);
    mmx_dp_w16(&in, 0x37u, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ACTIVE, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_axe_max_log_init", 0x81B191u, true, &in, enemy_shot_axe_max_log, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 73u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_armor_soldier_init", 0x81B383u, true, &in, enemy_shot_armor_soldier, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 80u, 0x20u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_vile_stun_init", 0x81B3E3u, true, &in, enemy_shot_vile_stun, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 92u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_thunder_slimer_lightning_init", 0x81B4A6u, true, &in, enemy_shot_thunder_slimer_lightning, 0)) return false;

    return true;
}

static bool test_enemy_shots_bank_02_part1(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 30u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_crusher_claw_init", 0x8285A2u, true, &in, enemy_shot_crusher_claw, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x20u);
    mmx_dp_w8(&in, 0x27u, 0x04u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0E68u);
    mmx_wram_w8(&in, 0x0E68u + OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_crusher_claw_active_idle", 0x8285A2u, true, &in, enemy_shot_crusher_claw, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_road_attacker_bullet_init", 0x828BFAu, true, &in, enemy_shot_road_attacker_bullet, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_bomb_been_bomb_init", 0x828C53u, true, &in, enemy_shot_bomb_been_bomb, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_amenhopper_bomb_init", 0x828D9Eu, true, &in, enemy_shot_amenhopper_bomb, 0)) return false;

    return true;
}

static bool test_enemy_shots_bank_02_complete(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_bee_blader_missile_init_p0", 0x828E79u, true, &in, enemy_shot_bee_blader_missile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_bee_blader_missile_init_p1", 0x828E79u, true, &in, enemy_shot_bee_blader_missile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_gun_volt_missile_init_p0", 0x82902Fu, true, &in, enemy_shot_gun_volt_missile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_gun_volt_missile_init_p1", 0x82902Fu, true, &in, enemy_shot_gun_volt_missile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 49u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_anglerge_torpedo_init_p0", 0x829111u, true, &in, enemy_shot_anglerge_torpedo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 49u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_anglerge_torpedo_init_p1", 0x829111u, true, &in, enemy_shot_anglerge_torpedo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0120u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_unused_init", 0x829524u, true, &in, enemy_shot_unused, 0)) return false;

    return true;
}

static bool test_boss_flame_mammoth(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x0Du);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x05u);
    mmx_wram_w8(&in, 0x1F26u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "flame_mammoth_init_sub0", 0x8791A7u, true, &in, boss_flame_mammoth, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x0Du);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "flame_mammoth_init_done", 0x8791A7u, true, &in, boss_flame_mammoth, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x06u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "flame_mammoth_intro_setup", 0x8791A7u, true, &in, boss_flame_mammoth, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x06u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC839u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "flame_mammoth_jump_init", 0x8791A7u, true, &in, boss_flame_mammoth, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x06u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC839u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "flame_mammoth_oil_init", 0x8791A7u, true, &in, boss_flame_mammoth, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x06u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC839u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "flame_mammoth_fire_init", 0x8791A7u, true, &in, boss_flame_mammoth, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x06u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC839u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "flame_mammoth_conveyor_init", 0x8791A7u, true, &in, boss_flame_mammoth, 0)) return false;

    return true;
}

static bool test_boss_storm_eagle(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x52u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x04u);
    mmx_wram_w8(&in, 0x1F26u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "storm_eagle_init_sub0", 0x87D85Cu, true, &in, boss_storm_eagle, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x52u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "storm_eagle_init_done", 0x87D85Cu, true, &in, boss_storm_eagle, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x89u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "storm_eagle_intro_setup", 0x87D85Cu, true, &in, boss_storm_eagle, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x89u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD407u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "storm_eagle_gust_init", 0x87D85Cu, true, &in, boss_storm_eagle, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x89u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD407u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "storm_eagle_dive_init", 0x87D85Cu, true, &in, boss_storm_eagle, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x89u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD407u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "storm_eagle_tornado_init", 0x87D85Cu, true, &in, boss_storm_eagle, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x89u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD407u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "storm_eagle_egg_init", 0x87D85Cu, true, &in, boss_storm_eagle, 0)) return false;

    return true;
}

static bool test_boss_boomer_kuwanger(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x0Au);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x06u);
    mmx_wram_w8(&in, 0x1F26u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "boomer_kuwanger_init_sub0", 0x878A7Eu, true, &in, boss_boomer_kuwanger, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x0Au);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "boomer_kuwanger_init_done", 0x878A7Eu, true, &in, boss_boomer_kuwanger, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x75u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "boomer_kuwanger_intro_setup", 0x878A7Eu, true, &in, boss_boomer_kuwanger, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x75u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC58Du);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "boomer_kuwanger_dash_init", 0x878A7Eu, true, &in, boss_boomer_kuwanger, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x75u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC58Du);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "boomer_kuwanger_throw_init", 0x878A7Eu, true, &in, boss_boomer_kuwanger, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x75u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC58Du);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "boomer_kuwanger_teleport_init", 0x878A7Eu, true, &in, boss_boomer_kuwanger, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x75u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC58Du);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "boomer_kuwanger_grab_init", 0x878A7Eu, true, &in, boss_boomer_kuwanger, 0)) return false;

    return true;
}

static bool test_boss_spark_mandrill(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x02u);
    mmx_wram_w8(&in, 0x1F26u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "spark_mandrill_init_sub0", 0x889BE1u, true, &in, boss_spark_mandrill, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "spark_mandrill_init_done", 0x889BE1u, true, &in, boss_spark_mandrill, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x57u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "spark_mandrill_spark_init", 0x889BE1u, true, &in, boss_spark_mandrill, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x57u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "spark_mandrill_climb_init", 0x889BE1u, true, &in, boss_spark_mandrill, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x57u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "spark_mandrill_punch_init", 0x889BE1u, true, &in, boss_spark_mandrill, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x57u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "spark_mandrill_leap_init", 0x889BE1u, true, &in, boss_spark_mandrill, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x57u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w8(&in, 0x2Fu, 0xFFu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "spark_mandrill_frozen_init", 0x889BE1u, true, &in, boss_spark_mandrill, 0)) return false;

    return true;
}

static bool test_boss_sting_chameleon(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x0Cu);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x07u);
    mmx_wram_w8(&in, 0x1F26u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sting_chameleon_init_sub0", 0x88853Eu, true, &in, boss_sting_chameleon, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x0Cu);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sting_chameleon_init_done", 0x88853Eu, true, &in, boss_sting_chameleon, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sting_chameleon_jump_init", 0x88853Eu, true, &in, boss_sting_chameleon, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sting_chameleon_cloak_init", 0x88853Eu, true, &in, boss_sting_chameleon, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1234u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sting_chameleon_stealth_init", 0x88853Eu, true, &in, boss_sting_chameleon, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sting_chameleon_hang_init", 0x88853Eu, true, &in, boss_sting_chameleon, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sting_chameleon_sting_init", 0x88853Eu, true, &in, boss_sting_chameleon, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sting_chameleon_tongue_init", 0x88853Eu, true, &in, boss_sting_chameleon, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Cu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sting_chameleon_hop_init", 0x88853Eu, true, &in, boss_sting_chameleon, 0)) return false;

    return true;
}

static bool test_boss_armored_armadillo(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x56u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x05u);
    if (!verify_routine(snes, rom, rom_size, "armored_armadillo_init_sub0", 0x83B144u, true, &in, boss_armored_armadillo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x56u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x05u);
    mmx_wram_w16(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR, 0x8000u);
    mmx_wram_w8(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u, 0x86u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 93u, 0x2Bu);
    if (!verify_routine(snes, rom, rom_size, "armored_armadillo_init_done", 0x83B144u, true, &in, boss_armored_armadillo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x62u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC94Fu);
    if (!verify_routine(snes, rom, rom_size, "armored_armadillo_roll_init", 0x83B144u, true, &in, boss_armored_armadillo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x62u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC94Fu);
    if (!verify_routine(snes, rom, rom_size, "armored_armadillo_fire_init", 0x83B144u, true, &in, boss_armored_armadillo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x62u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC94Fu);
    if (!verify_routine(snes, rom, rom_size, "armored_armadillo_idle_init", 0x83B144u, true, &in, boss_armored_armadillo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x62u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC94Fu);
    if (!verify_routine(snes, rom, rom_size, "armored_armadillo_release_init", 0x83B144u, true, &in, boss_armored_armadillo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x62u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC94Fu);
    if (!verify_routine(snes, rom, rom_size, "armored_armadillo_shock_init_short", 0x83B144u, true, &in, boss_armored_armadillo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x62u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC94Fu);
    if (!verify_routine(snes, rom, rom_size, "armored_armadillo_shock_init_strip", 0x83B144u, true, &in, boss_armored_armadillo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_armored_armadillo_init_straight", 0x83B93Bu, true, &in, enemy_shot_armored_armadillo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x03u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_armored_armadillo_init_spread", 0x83B93Bu, true, &in, enemy_shot_armored_armadillo, 0)) return false;

    return true;
}

static bool test_boss_rangda_bangda(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x1420u);
    if (!verify_routine(snes, rom, rom_size, "rangda_bangda_intro_wait_player", 0x88A985u, true, &in, boss_rangda_bangda, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_wram_w16(&in, 0x1E56u, 0x1400u);
    if (!verify_routine(snes, rom, rom_size, "rangda_bangda_intro_spawn_parts", 0x88A985u, true, &in, boss_rangda_bangda, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x3Bu, 0x01u);
    mmx_dp_w8(&in, 0x3Eu, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "rangda_bangda_intro_palette_step", 0x88A985u, true, &in, boss_rangda_bangda, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w16(&in, 0x33u, 0x0EA8u);
    mmx_dp_w16(&in, 0x35u, 0x0EE8u);
    mmx_dp_w16(&in, 0x37u, 0x0F28u);
    mmx_wram_w8(&in, 0x0EA8u + 0x27u, 0x0Au);
    mmx_wram_w8(&in, 0x0EE8u + 0x27u, 0x0Bu);
    mmx_wram_w8(&in, 0x0F28u + 0x27u, 0x0Cu);
    if (!verify_routine(snes, rom, rom_size, "rangda_bangda_attack_pick", 0x88A985u, true, &in, boss_rangda_bangda, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x02u);
    mmx_dp_w16(&in, 0x33u, 0x0EA8u);
    mmx_dp_w16(&in, 0x35u, 0x0EE8u);
    mmx_dp_w16(&in, 0x37u, 0x0F28u);
    if (!verify_routine(snes, rom, rom_size, "rangda_bangda_attack_spawn_wave", 0x88A985u, true, &in, boss_rangda_bangda, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w16(&in, 0x33u, 0x0EA8u);
    mmx_dp_w16(&in, 0x35u, 0x0EE8u);
    mmx_dp_w16(&in, 0x37u, 0x0F28u);
    if (!verify_routine(snes, rom, rom_size, "rangda_bangda_phase_reset", 0x88A985u, true, &in, boss_rangda_bangda, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    if (!verify_routine(snes, rom, rom_size, "rangda_bangda_defeat_clear_table", 0x88A985u, true, &in, boss_rangda_bangda, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x3Bu, 0xB8u);
    mmx_dp_w8(&in, 0x3Du, 0x05u);
    if (!verify_routine(snes, rom, rom_size, "rangda_bangda_defeat_explode", 0x88A985u, true, &in, boss_rangda_bangda, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_wram_w8(&in, WRAM_COLDATA_RED, 0x01u);
    mmx_wram_w8(&in, WRAM_COLDATA_GREEN, 0x01u);
    mmx_wram_w8(&in, WRAM_COLDATA_BLUE, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "rangda_bangda_defeat_fade_exit", 0x88A985u, true, &in, boss_rangda_bangda, 0)) return false;

    return true;
}

static bool test_boss_d_rex(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD59Du);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0170u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00A0u);
    mmx_wram_w16(&in, 0x0BA8u + OBJ_HITBOX, 0x8000u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    if (!verify_routine(snes, rom, rom_size, "object_solid_push_player_side", 0x82D7D7u, true, &in, object_solid_push_player, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x61u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 152u, 0x0Bu);
    if (!verify_routine(snes, rom, rom_size, "d_rex_init", 0x88B689u, true, &in, boss_d_rex, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0xA0u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0230u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD59Du);
    if (!verify_routine(snes, rom, rom_size, "d_rex_attack_a_init", 0x88B689u, true, &in, boss_d_rex, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0xA0u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0270u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD59Du);
    mmx_dp_w8(&in, 0x34u, 0x40u);
    if (!verify_routine(snes, rom, rom_size, "d_rex_attack_b_init", 0x88B689u, true, &in, boss_d_rex, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0xA0u);
    mmx_dp_w8(&in, 0x27u, 0x0Eu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1160u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0230u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD59Du);
    mmx_dp_w8(&in, 0x34u, 0x40u);
    if (!verify_routine(snes, rom, rom_size, "d_rex_reposition_init", 0x88B689u, true, &in, boss_d_rex, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0xA0u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1160u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0230u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD59Du);
    mmx_dp_w8(&in, 0x34u, 0x40u);
    if (!verify_routine(snes, rom, rom_size, "d_rex_attack_c_init", 0x88B689u, true, &in, boss_d_rex, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Cu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0xA0u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1160u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0230u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD59Du);
    mmx_dp_w8(&in, 0x34u, 0x40u);
    if (!verify_routine(snes, rom, rom_size, "d_rex_barrage_init", 0x88B689u, true, &in, boss_d_rex, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Eu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0xA0u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1160u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0230u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD59Du);
    mmx_dp_w16(&in, 0x37u, 0x0EA8u);
    mmx_wram_w16(&in, 0x0EA8u + OBJ_X_POS, 0x11A0u);
    mmx_dp_w8(&in, 0x34u, 0x40u);
    if (!verify_routine(snes, rom, rom_size, "d_rex_dash_init", 0x88B689u, true, &in, boss_d_rex, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1160u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0230u);
    if (!verify_routine(snes, rom, rom_size, "d_rex_defeat_clear_table", 0x88B689u, true, &in, boss_d_rex, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_d_rex_energy_ball_init", 0x88BDB4u, true, &in, enemy_shot_d_rex_energy_ball, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0xA0u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1160u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0230u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_d_rex_energy_ball_sub0", 0x88BDB4u, true, &in, enemy_shot_d_rex_energy_ball, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x1428u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Cu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0xA0u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1160u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0260u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD5AFu);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0220u);
    if (!verify_routine(snes, rom, rom_size, "enemy_shot_d_rex_energy_ball_sub_aim_y", 0x88BDB4u, true, &in, enemy_shot_d_rex_energy_ball, 0)) return false;

    return true;
}

static bool test_boss_sigma(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sigma_wait_trigger", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "sigma_velguarder_spawn", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Au);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Du);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00D0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sigma_p1_slash_init", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Au);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Du);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00D0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sigma_p1_jump_init", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Au);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Du);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00D0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sigma_p1_guard", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Au);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Du);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00D0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sigma_p1_wall_jump_init", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Au);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Eu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Du);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00D0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "sigma_p1_beam_fire", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x10u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x33u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Eu);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0080u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x003Eu);
    if (!verify_routine(snes, rom, rom_size, "sigma_p2_pick_attack", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x10u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x33u, 0x01u);
    mmx_dp_w8(&in, 0x38u, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Eu);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0080u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x003Eu);
    if (!verify_routine(snes, rom, rom_size, "sigma_p2_fire_left", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x10u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x33u, 0x01u);
    mmx_dp_w8(&in, 0x38u, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Eu);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0080u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x003Eu);
    if (!verify_routine(snes, rom, rom_size, "sigma_p2_fire_right", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x12u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0080u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x003Eu);
    if (!verify_routine(snes, rom, rom_size, "sigma_p2_defeat_freeze", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x12u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x10u);
    mmx_dp_w8(&in, 0x39u, 0x10u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    mmx_wram_w8(&in, WRAM_COLDATA_RED, 0x17u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0080u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x003Eu);
    if (!verify_routine(snes, rom, rom_size, "sigma_p2_defeat_fade_out", 0x88C3B2u, true, &in, boss_sigma, 0)) return false;

    return true;
}

static bool test_enemy_thunder_slimer(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0C30u);
    mmx_wram_w16(&in, 0x1E56u, 0x0B00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_thunder_slimer_intro_setup", 0x84AE47u, true, &in, enemy_thunder_slimer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x30u);
    mmx_dp_w8(&in, 0x33u, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0C80u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0340u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC4CBu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0x1928u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0C30u);
    if (!verify_routine(snes, rom, rom_size, "enemy_thunder_slimer_sub_jump_init", 0x84AE47u, true, &in, enemy_thunder_slimer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x30u);
    mmx_dp_w8(&in, 0x33u, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0C70u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0340u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC4CBu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0x1928u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "enemy_thunder_slimer_hover_start", 0x84AE47u, true, &in, enemy_thunder_slimer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x30u);
    mmx_dp_w8(&in, 0x33u, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0C80u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0340u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC4CBu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0x1928u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "enemy_thunder_slimer_rise_start", 0x84AE47u, true, &in, enemy_thunder_slimer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x30u);
    mmx_dp_w8(&in, 0x33u, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0C80u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0340u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC4CBu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0x1928u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "enemy_thunder_slimer_wave_drop_init", 0x84AE47u, true, &in, enemy_thunder_slimer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0C80u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0340u);
    if (!verify_routine(snes, rom, rom_size, "enemy_thunder_slimer_defeat_init", 0x84AE47u, true, &in, enemy_thunder_slimer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w16(&in, OBJ_TILE_BASE, 0x0002u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0C80u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0340u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "enemy_thunder_slimer_defeat_stretch", 0x84AE47u, true, &in, enemy_thunder_slimer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w16(&in, OBJ_TILE_BASE, 0x0008u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0C80u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0340u);
    if (!verify_routine(snes, rom, rom_size, "enemy_thunder_slimer_defeat_collapse", 0x84AE47u, true, &in, enemy_thunder_slimer, 0)) return false;

    return true;
}

static bool test_enemy_anglerge(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0380u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0120u);
    if (!verify_routine(snes, rom, rom_size, "enemy_anglerge_intro_init_active", 0x82AE18u, true, &in, enemy_anglerge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0380u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0120u);
    if (!verify_routine(snes, rom, rom_size, "enemy_anglerge_intro_init_submerged", 0x82AE18u, true, &in, enemy_anglerge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x1928u);
    mmx_dp_w16(&in, OBJ_Y_SPEED, 0x1628u);
    mmx_dp_w16(&in, OBJ_ANIM_FLAGS, 0x1968u);
    mmx_dp_w16(&in, 0x34u, 0x0040u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0380u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0120u);
    if (!verify_routine(snes, rom, rom_size, "enemy_anglerge_intro_raise", 0x82AE18u, true, &in, enemy_anglerge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x01u);
    mmx_dp_w8(&in, OBJ_PROBE_X, 0x40u);
    mmx_dp_w8(&in, 0x27u, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCBAAu);
    if (!verify_routine(snes, rom, rom_size, "enemy_anglerge_sub_idle_pick", 0x82AE18u, true, &in, enemy_anglerge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_PROBE_X, 0x40u);
    mmx_dp_w8(&in, 0x27u, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCBAAu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0020u);
    if (!verify_routine(snes, rom, rom_size, "enemy_anglerge_sub_window_init", 0x82AE18u, true, &in, enemy_anglerge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCBAAu);
    if (!verify_routine(snes, rom, rom_size, "enemy_anglerge_sub_charge_beam_init", 0x82AE18u, true, &in, enemy_anglerge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x20u);
    mmx_dp_w8(&in, 0x27u, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCBAAu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00A8u);
    if (!verify_routine(snes, rom, rom_size, "enemy_anglerge_sub_charge_beam_pull", 0x82AE18u, true, &in, enemy_anglerge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCBAAu);
    if (!verify_routine(snes, rom, rom_size, "enemy_anglerge_sub_shots_init", 0x82AE18u, true, &in, enemy_anglerge, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_anglerge_state_die_init", 0x82AE18u, true, &in, enemy_anglerge, 0)) return false;

    return true;
}

static bool test_enemy_velguarder(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x26u);
    mmx_dp_w8(&in, 0x35u, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "enemy_velguarder_init_done", 0x82C83Au, true, &in, enemy_velguarder, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_wram_w8(&in, 0x1F3Fu, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "enemy_velguarder_intro_wait_trigger", 0x82C83Au, true, &in, enemy_velguarder, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_velguarder_jump_init", 0x82C83Au, true, &in, enemy_velguarder, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_velguarder_charge_init", 0x82C83Au, true, &in, enemy_velguarder, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_velguarder_volley_init", 0x82C83Au, true, &in, enemy_velguarder, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_velguarder_dash_init", 0x82C83Au, true, &in, enemy_velguarder, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_velguarder_dash_rebound", 0x82C83Au, true, &in, enemy_velguarder, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w8(&in, 0x35u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCD11u);
    if (!verify_routine(snes, rom, rom_size, "enemy_velguarder_sub_idle_pick", 0x82C83Au, true, &in, enemy_velguarder, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Cu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_velguarder_hop_init", 0x82C83Au, true, &in, enemy_velguarder, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x35u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_velguarder_retreat_wait", 0x82C83Au, true, &in, enemy_velguarder, 0)) return false;

    return true;
}

static bool test_enemy_vile_armor_highway(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_state_init", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_sub_drop_in", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, 0x0Cu, 0x0EA8u);
    mmx_wram_w8(&in, 0x0EA8u + 0x13u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_sub_intro_wait", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_sub_decide", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x00A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_sub_walk", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Cu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0040u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_sub_dash", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x18u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_stun_shot_jump", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x1Au);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x00B0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_script_grab_init", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x1Cu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_zero_hit_init", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x24u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_intro_enter_jump", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x26u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x32u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_highway_charge_init", 0x83CF70u, true, &in, enemy_vile_armor_highway, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, 0x32u, 0x02u);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x20u);
    mmx_dp_w8(&in, 0x3Bu, 0x25u);
    mmx_dp_w8(&in, 0x39u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "armor_knockback_init", 0x83CBB2u, false, &in, armor_knockback_step, 0)) return false;

    return true;
}

static bool test_enemy_vile_armor_hideout(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x67u);
    mmx_wram_w8(&in, 0x1F7Du, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_hideout_state_init", 0x83E7E1u, true, &in, enemy_vile_armor_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x67u);
    mmx_wram_w8(&in, 0x1F7Du, 0x02u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_hideout_state_init_phase2", 0x83E7E1u, true, &in, enemy_vile_armor_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x1Au);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x67u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0A80u);
    mmx_wram_w16(&in, 0x1E56u, 0x0A80u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_hideout_sub_wait_camera", 0x83E7E1u, true, &in, enemy_vile_armor_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x67u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0AE0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_hideout_sub_decide", 0x83E7E1u, true, &in, enemy_vile_armor_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x67u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0AE0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_hideout_sub_walk", 0x83E7E1u, true, &in, enemy_vile_armor_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x67u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0A80u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_hideout_sub_dash", 0x83E7E1u, true, &in, enemy_vile_armor_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x14u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x67u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_hideout_stun_shot_jump", 0x83E7E1u, true, &in, enemy_vile_armor_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x16u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x67u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0AE0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_hideout_script_grab_init", 0x83E7E1u, true, &in, enemy_vile_armor_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x16u);
    mmx_dp_w8(&in, 0x03u, 0x08u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x67u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0AC0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0xFE88u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_hideout_script_grab_carry_left", 0x83E7E1u, true, &in, enemy_vile_armor_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x18u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x67u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x7Fu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_armor_hideout_charge_init", 0x83E7E1u, true, &in, enemy_vile_armor_hideout, 0)) return false;

    return true;
}

static bool test_enemy_vile(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x69u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_state_init", 0x88DADAu, true, &in, enemy_vile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0000u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_intro_setup", 0x88DADAu, true, &in, enemy_vile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x27u, 0x10u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_intro_fill_bar", 0x88DADAu, true, &in, enemy_vile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD820u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0AE0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_jump_shot_init", 0x88DADAu, true, &in, enemy_vile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD820u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0AE0u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0590u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_aim_shot_init", 0x88DADAu, true, &in, enemy_vile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x01u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, 0x3Cu, 0xFE00u);
    mmx_dp_w16(&in, 0x3Eu, 0x0100u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD820u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_aim_shot_fire", 0x88DADAu, true, &in, enemy_vile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD820u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0AC0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_dash_init", 0x88DADAu, true, &in, enemy_vile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, OBJ_SPAWN_FLAG_ADDR, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD820u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0AC0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_sub_face_player", 0x88DADAu, true, &in, enemy_vile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_defeat_clear_table", 0x88DADAu, true, &in, enemy_vile, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SPAWN_FLAG_ADDR, 0xA0u);
    mmx_dp_w8(&in, 0x3Bu, 0x05u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B30u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x059Bu);
    if (!verify_routine(snes, rom, rom_size, "enemy_vile_defeat_explode", 0x88DADAu, true, &in, enemy_vile, 0)) return false;

    return true;
}

static bool test_enemy_zero_hideout(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x66u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x08u);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_hideout_state_init", 0x88D1B8u, true, &in, enemy_zero_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0880u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0500u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD7BDu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_hideout_appear_sfx", 0x88D1B8u, true, &in, enemy_zero_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0880u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0500u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD7BDu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_hideout_dialog_init", 0x88D1B8u, true, &in, enemy_zero_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0880u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0500u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD7BDu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_hideout_dash_init", 0x88D1B8u, true, &in, enemy_zero_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0880u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0500u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD7BDu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_hideout_wait_player_set_state", 0x88D1B8u, true, &in, enemy_zero_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B60u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x058Eu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD7BDu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_hideout_cage_init", 0x88D1B8u, true, &in, enemy_zero_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x03u, 0x06u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B60u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x058Eu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD7BDu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_hideout_sac_grab", 0x88D1B8u, true, &in, enemy_zero_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Cu);
    mmx_dp_w8(&in, 0x03u, 0x04u);
    mmx_dp_w8(&in, 0x3Bu, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0B60u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x058Eu);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_hideout_explode_clear_table", 0x88D1B8u, true, &in, enemy_zero_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Eu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_hideout_aftermath_init", 0x88D1B8u, true, &in, enemy_zero_hideout, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Eu);
    mmx_dp_w8(&in, 0x03u, 0x06u);
    mmx_dp_w8(&in, 0x3Bu, 0x20u);
    mmx_wram_w16(&in, 0x1E56u, 0x0B38u);
    mmx_wram_w16(&in, 0x1E5Eu, 0x0B38u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_hideout_aftermath_dialog", 0x88D1B8u, true, &in, enemy_zero_hideout, 0)) return false;

    return true;
}

static bool test_enemy_road_attacker(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x11u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_road_attacker_state_init", 0x81D551u, true, &in, enemy_road_attacker, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x11u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_road_attacker_state_init_carrier", 0x81D551u, true, &in, enemy_road_attacker, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x05u);
    mmx_dp_w16(&in, 0x38u, 0xC8DFu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC8DFu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_road_attacker_sub_drop", 0x81D551u, true, &in, enemy_road_attacker, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x05u);
    mmx_dp_w8(&in, 0x36u, 0x01u);
    mmx_dp_w16(&in, 0x33u, 0x0EA8u);
    mmx_dp_w16(&in, 0x38u, 0xC8DFu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC8DFu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_road_attacker_sub_charge", 0x81D551u, true, &in, enemy_road_attacker, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x05u);
    mmx_dp_w16(&in, 0x38u, 0xC8DFu);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC8DFu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_road_attacker_sub_brake", 0x81D551u, true, &in, enemy_road_attacker, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, 0x33u, 0x0EA8u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0100u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_road_attacker_riding_init", 0x81D551u, true, &in, enemy_road_attacker, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, 0x33u, 0x0EA8u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xC8DFu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_road_attacker_carried_init", 0x81D551u, true, &in, enemy_road_attacker, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x08u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, 0x38u, 0xC8DFu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_road_attacker_state_explode", 0x81D551u, true, &in, enemy_road_attacker, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x3Bu, 0x02u);
    mmx_dp_w8(&in, 0x3Cu, 0x02u);
    mmx_dp_w16(&in, 0x38u, 0xC8DFu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_road_attacker_state_shake", 0x81D551u, true, &in, enemy_road_attacker, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Cu);
    mmx_dp_w8(&in, 0x35u, 0x05u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w16(&in, 0x0EA8u + OBJ_X_POS, 0x0180u);
    mmx_wram_w16(&in, 0x0EA8u + OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, 0x38u, 0xC8DFu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_road_attacker_follow_path_down", 0x81D551u, true, &in, enemy_road_attacker, 0)) return false;

    return true;
}

static bool test_enemy_utuboros(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x23u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0400u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_state_init_p0", 0x82BD6Bu, true, &in, enemy_utuboros, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x23u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0140u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_state_init_p1", 0x82BD6Bu, true, &in, enemy_utuboros, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x39u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x48u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0400u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x02E0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCC30u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_rise_init", 0x82BD6Bu, true, &in, enemy_utuboros, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x39u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x48u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0400u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x02E0u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCC30u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0380u);
    mmx_wram_w16(&in, 0x1E56u, 0x0300u);
    mmx_wram_w16(&in, 0x1E58u, 0x0500u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_dive_init", 0x82BD6Bu, true, &in, enemy_utuboros, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x48u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0400u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCC30u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_sweep_init", 0x82BD6Bu, true, &in, enemy_utuboros, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x48u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0400u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCC30u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0380u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x01A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_charge_init", 0x82BD6Bu, true, &in, enemy_utuboros, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, 0x36u, 0x20u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x48u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0400u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0xFF00u);
    mmx_dp_w16(&in, OBJ_Y_SPEED, 0x0080u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCC30u);
    mmx_wram_w16(&in, 0x1E56u, 0x0200u);
    mmx_wram_w16(&in, 0x1E58u, 0x0500u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_charge_move", 0x82BD6Bu, true, &in, enemy_utuboros, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x33u, 0x40u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x48u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0400u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCC30u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0380u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x01A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_follow_path_init", 0x82BD6Bu, true, &in, enemy_utuboros, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0400u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0180u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_die_init", 0x82BD6Bu, true, &in, enemy_utuboros, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_wram_w16(&in, 0x1D700u, 0x0100u);
    mmx_wram_w16(&in, 0x1D702u, 0x0200u);
    mmx_wram_w16(&in, 0x1D704u, 0x0300u);
    mmx_wram_w16(&in, 0x1D706u, 0x0400u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_die_finish", 0x82BD6Bu, true, &in, enemy_utuboros, 0)) return false;

    return true;
}

static bool test_enemy_armor_soldier(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x2Fu);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    if (!verify_routine(snes, rom, rom_size, "enemy_armor_soldier_state_init_p0", 0x83C5ABu, true, &in, enemy_armor_soldier, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x2Fu);
    mmx_dp_w8(&in, OBJ_PARAM, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_armor_soldier_state_init_mounted", 0x83C5ABu, true, &in, enemy_armor_soldier, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x03u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF31u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    if (!verify_routine(snes, rom, rom_size, "enemy_armor_soldier_wait_init", 0x83C5ABu, true, &in, enemy_armor_soldier, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x03u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF31u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_RIDE_ARMOR_X_POS, 0x01A0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_armor_soldier_approach_armor", 0x83C5ABu, true, &in, enemy_armor_soldier, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_armor_soldier_sub_idle", 0x83C5ABu, true, &in, enemy_armor_soldier, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0130u);
    if (!verify_routine(snes, rom, rom_size, "enemy_armor_soldier_sub_walk", 0x83C5ABu, true, &in, enemy_armor_soldier, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Cu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_armor_soldier_sub_jump_init", 0x83C5ABu, true, &in, enemy_armor_soldier, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x10u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF3Bu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_armor_soldier_sub_dash", 0x83C5ABu, true, &in, enemy_armor_soldier, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x14u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x1Eu);
    mmx_dp_w8(&in, ARMOR_HEALTH, 0x03u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCF31u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_armor_soldier_fire_start", 0x83C5ABu, true, &in, enemy_armor_soldier, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x10u, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_armor_soldier_state_die", 0x83C5ABu, true, &in, enemy_armor_soldier, 0)) return false;

    return true;
}

static bool test_enemy_upgrade_capsule(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x4Du);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x02u);
    mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_upgrade_capsule_state_init_lv2", 0x87CA7Bu, true, &in, enemy_upgrade_capsule, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x4Du);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x03u);
    mmx_wram_w8(&in, WRAM_CAPSULE_VISIT_COUNT, 0x04u);
    mmx_wram_w8(&in, WRAM_UPGRADE_FLAGS, 0xFFu);
    mmx_wram_w8(&in, WRAM_HEART_TANK_FLAGS, 0xFFu);
    mmx_wram_w8(&in, 0x1F7Cu, 0x40u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "enemy_upgrade_capsule_state_init_hadouken", 0x87CA7Bu, true, &in, enemy_upgrade_capsule, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB2E0u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x02u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_upgrade_capsule_sub_descend", 0x87CA7Bu, true, &in, enemy_upgrade_capsule, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB2E0u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_upgrade_capsule_sub_wait_trigger", 0x87CA7Bu, true, &in, enemy_upgrade_capsule, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB2E0u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x02u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    mmx_wram_w16(&in, WRAM_CAMERA_PREV_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_CAMERA_PREV_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_upgrade_capsule_open_wait_camera", 0x87CA7Bu, true, &in, enemy_upgrade_capsule, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB2E0u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_upgrade_capsule_open_start_anim", 0x87CA7Bu, true, &in, enemy_upgrade_capsule, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB2E0u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_upgrade_capsule_grant_init", 0x87CA7Bu, true, &in, enemy_upgrade_capsule, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x04u);
    mmx_dp_w8(&in, 0x33u, 0x15u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w8(&in, 0x35u, 0x01u);
    mmx_dp_w8(&in, 0x36u, 0x01u);
    mmx_dp_w8(&in, 0x37u, 0x01u);
    mmx_dp_w8(&in, 0x38u, 0x04u);
    mmx_dp_w8(&in, 0x3Au, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB2E0u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x02u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_upgrade_capsule_grant_beam_in", 0x87CA7Bu, true, &in, enemy_upgrade_capsule, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x0Cu);
    mmx_dp_w8(&in, 0x33u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB2E0u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_upgrade_capsule_grant_demo_init", 0x87CA7Bu, true, &in, enemy_upgrade_capsule, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x0Eu);
    mmx_dp_w8(&in, 0x3Bu, 0x00u);
    mmx_dp_w8(&in, 0x3Cu, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xB2E0u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x02u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_upgrade_capsule_grant_demo_step", 0x87CA7Bu, true, &in, enemy_upgrade_capsule, 0)) return false;

    return true;
}

static bool test_enemy_hotarion(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x37u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    if (!verify_routine(snes, rom, rom_size, "enemy_hotarion_state_init", 0x87A45Fu, true, &in, enemy_hotarion, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x37u);
    mmx_wram_w8(&in, 0x1F2Cu, 0xC0u);
    if (!verify_routine(snes, rom, rom_size, "enemy_hotarion_state_init_refused", 0x87A45Fu, true, &in, enemy_hotarion, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w8(&in, 0x2Du, 0x40u);
    mmx_dp_w8(&in, 0x2Fu, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0xFA00u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD0C6u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_hotarion_move_enable", 0x87A45Fu, true, &in, enemy_hotarion, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w8(&in, 0x2Du, 0x40u);
    mmx_dp_w8(&in, 0x2Fu, 0x02u);
    mmx_dp_w8(&in, 0x1Eu, 0x18u);
    mmx_dp_w8(&in, 0x3Bu, 0x31u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0xFA00u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD0C6u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_hotarion_move_track", 0x87A45Fu, true, &in, enemy_hotarion, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x27u, 0x00u);
    mmx_dp_w8(&in, 0x2Du, 0x40u);
    mmx_dp_w8(&in, 0x2Fu, 0x02u);
    mmx_dp_w8(&in, 0x1Eu, 0x18u);
    mmx_dp_w8(&in, 0x1Fu, 0xD8u);
    mmx_dp_w8(&in, 0x3Bu, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, 0x36u, 0x0040u);
    mmx_wram_w8(&in, 0x1F2Cu, 0x40u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_hotarion_shrink_release", 0x87A45Fu, true, &in, enemy_hotarion, 0)) return false;

    return true;
}

static bool test_enemy_cruiziler_and_0d(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_cruiziler_state_init", 0x82D520u, true, &in, enemy_cruiziler, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, 0x27u, 0x40u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x10u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0200u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_SPEED, 0x0040u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0180u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_cruiziler_state_active", 0x82D520u, true, &in, enemy_cruiziler, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0200u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_cruiziler_crash_init", 0x82D520u, true, &in, enemy_cruiziler, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x33u, 0x14u);
    mmx_dp_w8(&in, 0x35u, 0x10u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x08u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0200u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_cruiziler_crash_fall", 0x82D520u, true, &in, enemy_cruiziler, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, 0x10u, 0x01u);
    mmx_wram_w16(&in, WRAM_BG2_CAMERA_X, 0x0123u);
    mmx_wram_w16(&in, WRAM_BG2_CAMERA_Y, 0x0045u);
    if (!verify_routine(snes, rom, rom_size, "enemy_cruiziler_state_detach", 0x82D520u, true, &in, enemy_cruiziler, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x0Du);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rush_roader_state_init", 0x888F2Au, true, &in, enemy_rush_roader, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x06u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAA2Du);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rush_roader_walk_init", 0x888F2Au, true, &in, enemy_rush_roader, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, 0x27u, 0x06u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0xFE00u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAA2Du);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rush_roader_turn_init", 0x888F2Au, true, &in, enemy_rush_roader, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x23u);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_dp_w8(&in, 0x27u, 0x06u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAA2Du);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rush_roader_attack_init", 0x888F2Au, true, &in, enemy_rush_roader, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xAA2Du);
    if (!verify_routine(snes, rom, rom_size, "enemy_rush_roader_state_die", 0x888F2Au, true, &in, enemy_rush_roader, 0)) return false;

    return true;
}

static bool test_enemy_gulpfer_and_22(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x1Du);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 0x1Du, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 0x1Du, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "enemy_gulpfer_state_init", 0x82A341u, true, &in, enemy_gulpfer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x0Au);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_gulpfer_state_approach", 0x82A341u, true, &in, enemy_gulpfer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, OBJ_ATTR, 0x40u);
    mmx_dp_w8(&in, 0x27u, 0x0Au);
    mmx_dp_w8(&in, 0x33u, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0140u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCB2Eu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0160u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0100u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    mmx_wram_w8(&in, 0x0BB6u, 0x01u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_gulpfer_idle_pull", 0x82A341u, true, &in, enemy_gulpfer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x0Au);
    mmx_dp_w8(&in, 0x34u, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, 0x31u, 0x0180u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_gulpfer_state_patrol", 0x82A341u, true, &in, enemy_gulpfer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x08u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x02u);
    mmx_dp_w8(&in, 0x27u, 0x0Au);
    mmx_dp_w8(&in, 0x33u, 0x10u);
    mmx_dp_w8(&in, 0x3Du, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, 0x31u, 0x0180u);
    mmx_wram_w8(&in, WRAM_PLAYER_PAD_DATA + 5u, 0x80u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_gulpfer_turn_walk_struggle", 0x82A341u, true, &in, enemy_gulpfer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x22u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    mmx_wram_w16(&in, 0x1E5Eu, 0x0000u);
    mmx_wram_w16(&in, 0x1E60u, 0x0800u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 0x22u, 0x20u);
    mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 0x22u, 0x24u);
    if (!verify_routine(snes, rom, rom_size, "enemy_bee_blader_state_init", 0x82B896u, true, &in, enemy_bee_blader, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, 0x35u, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_SPEED, 0x0040u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_bee_blader_state_hover", 0x82B896u, true, &in, enemy_bee_blader, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x08u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, 0x35u, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_SPEED, 0x0040u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_bee_blader_state_rapid_fire", 0x82B896u, true, &in, enemy_bee_blader, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Cu);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, 0x35u, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_SPEED, 0x0040u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_bee_blader_state_spawn_bee", 0x82B896u, true, &in, enemy_bee_blader, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Eu);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x3Eu, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_bee_blader_crash_init", 0x82B896u, true, &in, enemy_bee_blader, 0)) return false;

    return true;
}

static bool test_enemy_d_rex_lower_half_and_33(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_MAIN_SCREEN_LAYERS, 0x17u);
    if (!verify_routine(snes, rom, rom_size, "enemy_d_rex_lower_half_intro_setup", 0x88BF48u, true, &in, enemy_d_rex_lower_half, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x11C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x01E8u);
    mmx_wram_w8(&in, WRAM_BG2_SLIDE_ACTIVE, 0x00u);
    mmx_wram_w8(&in, WRAM_MAIN_SCREEN_LAYERS, 0x15u);
    if (!verify_routine(snes, rom, rom_size, "enemy_d_rex_lower_half_intro_finish_slide", 0x88BF48u, true, &in, enemy_d_rex_lower_half, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w16(&in, 0x35u, 0x0EA8u);
    mmx_wram_w8(&in, 0x0EA8u + 0x02u, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x11C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x01E8u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD643u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x1100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0180u);
    if (!verify_routine(snes, rom, rom_size, "enemy_d_rex_lower_half_slam_init", 0x88BF48u, true, &in, enemy_d_rex_lower_half, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w16(&in, 0x35u, 0x0EA8u);
    mmx_wram_w8(&in, 0x0EA8u + 0x02u, 0x04u);
    mmx_wram_w8(&in, 0x0EA8u + 0x27u, 0x0Cu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x11C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x01E8u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xD643u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x1100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0180u);
    if (!verify_routine(snes, rom, rom_size, "enemy_d_rex_lower_half_pick_init", 0x88BF48u, true, &in, enemy_d_rex_lower_half, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x33u, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x11C0u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x01E8u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x20u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    if (!verify_routine(snes, rom, rom_size, "enemy_d_rex_lower_half_defeat_shake", 0x88BF48u, true, &in, enemy_d_rex_lower_half, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x33u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w8(&in, WRAM_LEVEL_ID, 0x09u);
    mmx_wram_w8(&in, 0x00D3u, 0x00u);
    mmx_wram_w8(&in, 0x1F7Cu, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_rescue_state_init", 0x88A382u, true, &in, enemy_zero_rescue, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Eu);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x10u, 0x51u);
    mmx_dp_w8(&in, 0x33u, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_rescue_intro_anim_1", 0x88A382u, true, &in, enemy_zero_rescue, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, 0x10u, 0x51u);
    mmx_dp_w8(&in, 0x33u, 0x40u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x03u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x41u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_rescue_rescue_fire", 0x88A382u, true, &in, enemy_zero_rescue, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x00u);
    mmx_dp_w8(&in, 0x10u, 0x51u);
    mmx_dp_w8(&in, 0x33u, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_rescue_walk_init", 0x88A382u, true, &in, enemy_zero_rescue, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x04u);
    mmx_dp_w8(&in, 0x10u, 0x51u);
    mmx_dp_w8(&in, 0x33u, 0x40u);
    mmx_dp_w8(&in, OBJ_SCREEN_FLAGS, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_SPEED, 0x0AA6u);
    mmx_dp_w16(&in, OBJ_SPRITE_SET, 0xA96Eu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_zero_rescue_leave_exit", 0x88A382u, true, &in, enemy_zero_rescue, 0)) return false;

    return true;
}

static bool test_enemy_rangda_bangda_eyes_and_09(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x5Eu);
    mmx_dp_w8(&in, OBJ_ATTR, 0x3Eu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rangda_bangda_eyes_state_init", 0x88AE0Bu, true, &in, enemy_rangda_bangda_eyes, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w8(&in, 0x33u, 0x40u);
    mmx_dp_w8(&in, 0x3Bu, 0x2Au);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rangda_bangda_eyes_swoop_aim", 0x88AE0Bu, true, &in, enemy_rangda_bangda_eyes, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x03u, 0x04u);
    mmx_dp_w8(&in, 0x38u, 0x01u);
    mmx_dp_w8(&in, 0x3Bu, 0x2Cu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rangda_bangda_eyes_shot_b_fire", 0x88AE0Bu, true, &in, enemy_rangda_bangda_eyes, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, 0x03u, 0x04u);
    mmx_dp_w8(&in, 0x38u, 0x01u);
    mmx_dp_w8(&in, 0x3Au, 0x02u);
    mmx_dp_w8(&in, 0x3Bu, 0x2Cu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rangda_bangda_eyes_hide_reappear", 0x88AE0Bu, true, &in, enemy_rangda_bangda_eyes, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x01u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rangda_bangda_eyes_state_die", 0x88AE0Bu, true, &in, enemy_rangda_bangda_eyes, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x09u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rt_55j_state_init", 0x81CC13u, true, &in, enemy_rt_55j, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rt_55j_jump_init", 0x81CC13u, true, &in, enemy_rt_55j, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x40u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rt_55j_wait_turn", 0x81CC13u, true, &in, enemy_rt_55j, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x08u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x40u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rt_55j_spawn_low", 0x81CC13u, true, &in, enemy_rt_55j, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Au);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x10u);
    mmx_dp_w8(&in, 0x35u, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_rt_55j_die_smoke", 0x81CC13u, true, &in, enemy_rt_55j, 0)) return false;

    return true;
}

static bool test_enemy_mine_cart_1a_2c(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x2Bu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_mine_cart_state_init", 0x8897BAu, true, &in, enemy_mine_cart, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, 0x03u, 0x01u);
    mmx_dp_w8(&in, 0x33u, 0x40u);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCE43u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_mine_cart_sub_aim", 0x8897BAu, true, &in, enemy_mine_cart, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x33u, 0x40u);
    mmx_dp_w8(&in, OBJ_TERRAIN_FLAGS, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_Y_SPEED, 0xFC00u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCE43u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_mine_cart_sub_impact", 0x8897BAu, true, &in, enemy_mine_cart, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x03u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_mine_cart_finish_debris", 0x8897BAu, true, &in, enemy_mine_cart, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_death_rogumer_intro_setup", 0x8893A4u, true, &in, enemy_death_rogumer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SCREEN_FLAGS, 0x01u);
    mmx_dp_w8(&in, 0x39u, 0x05u);
    mmx_dp_w16(&in, 0x37u, 0xFFFFu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1B80u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0140u);
    mmx_wram_w16(&in, 0x1E58u, 0x1B00u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x1B40u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    if (!verify_routine(snes, rom, rom_size, "enemy_death_rogumer_choose_action", 0x8893A4u, true, &in, enemy_death_rogumer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x08u);
    mmx_dp_w8(&in, OBJ_SCREEN_FLAGS, 0x01u);
    mmx_dp_w8(&in, 0x39u, 0x05u);
    mmx_dp_w16(&in, 0x37u, 0x0001u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1B80u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0140u);
    mmx_wram_w16(&in, 0x1E58u, 0x1B00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_death_rogumer_sync_parts", 0x8893A4u, true, &in, enemy_death_rogumer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x03u, 0x08u);
    mmx_dp_w8(&in, 0x39u, 0x05u);
    mmx_dp_w8(&in, 0x3Au, 0x01u);
    mmx_dp_w16(&in, 0x37u, 0xFFFFu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x1B80u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0140u);
    mmx_wram_w8(&in, 0x0040u, 0x00u);
    if (!verify_routine(snes, rom, rom_size, "enemy_death_rogumer_phase_spawn", 0x8893A4u, true, &in, enemy_death_rogumer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x2Cu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0108u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_mole_borer_state_init", 0x83BF44u, true, &in, enemy_mole_borer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, OBJ_FRAME, 0x83u);
    mmx_dp_w8(&in, 0x27u, 0x3Cu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0140u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCE79u);
    mmx_wram_w16(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR, 0x7000u);
    mmx_wram_w8(&in, WRAM_STAGE_LAYER1_BLOCKS_PTR + 2u, 0x7Eu);
    mmx_wram_w16(&in, WRAM_BG_DRAW_BLOCK_DATA, 0x8000u);
    mmx_wram_w8(&in, WRAM_BG_DRAW_BLOCK_DATA + 2u, 0x86u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_mole_borer_state_dig", 0x83BF44u, true, &in, enemy_mole_borer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x40u);
    mmx_dp_w8(&in, 0x27u, 0x3Cu);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCE79u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_mole_borer_state_fall", 0x83BF44u, true, &in, enemy_mole_borer, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, 0x33u, 0x10u);
    mmx_dp_w8(&in, 0x3Eu, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_mole_borer_die_flash", 0x83BF44u, true, &in, enemy_mole_borer, 0)) return false;

    return true;
}

static bool test_enemy_tombot_49_6b(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x3Au);
    mmx_dp_w8(&in, OBJ_PARAM, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x01C0u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_tombot_state_init", 0x83E404u, true, &in, enemy_tombot, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w8(&in, 0x27u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_tombot_swoop_pull_up", 0x83E404u, true, &in, enemy_tombot, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w8(&in, 0x27u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x03u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, 0x3Cu, 0x0180u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_tombot_wait_flag", 0x83E404u, true, &in, enemy_tombot, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x08u);
    mmx_dp_w8(&in, 0x27u, 0x01u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x81u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_tombot_state_turn", 0x83E404u, true, &in, enemy_tombot, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x49u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    if (!verify_routine(snes, rom, rom_size, "enemy_sky_claw_state_init", 0x87C387u, true, &in, enemy_sky_claw, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x03u, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, 0x37u, 0x0180u);
    mmx_dp_w16(&in, OBJ_X_SPEED, 0x0180u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0182u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_sky_claw_patrol_chase", 0x87C387u, true, &in, enemy_sky_claw, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, 0x03u, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x02u);
    mmx_dp_w8(&in, 0x33u, 0x10u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w8(&in, 0x35u, 0x04u);
    mmx_dp_w8(&in, 0x36u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, 0x37u, 0x0180u);
    mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
    mmx_wram_w8(&in, WRAM_PLAYER_PAD_DATA + 4u, 0x80u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_sky_claw_grab_carry", 0x87C387u, true, &in, enemy_sky_claw, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x37u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w8(&in, 0x0C26u, 0x01u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    if (!verify_routine(snes, rom, rom_size, "enemy_sky_claw_state_die", 0x87C387u, true, &in, enemy_sky_claw, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x6Bu);
    mmx_dp_w8(&in, OBJ_PARAM, 0x80u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0000u);
    if (!verify_routine(snes, rom, rom_size, "enemy_wolf_sigma_hand_state_init", 0x88E546u, true, &in, enemy_wolf_sigma_hand, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w8(&in, 0x37u, 0x04u);
    mmx_dp_w16(&in, 0x35u, 0x00D6u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x02u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0000u);
    if (!verify_routine(snes, rom, rom_size, "enemy_wolf_sigma_hand_state_orbit", 0x88E546u, true, &in, enemy_wolf_sigma_hand, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x3Eu);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00D6u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0070u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0080u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x00B0u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0000u);
    if (!verify_routine(snes, rom, rom_size, "enemy_wolf_sigma_hand_sweep_aim", 0x88E546u, true, &in, enemy_wolf_sigma_hand, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Au);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, 0x38u, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x00D6u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0070u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0000u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0000u);
    if (!verify_routine(snes, rom, rom_size, "enemy_wolf_sigma_hand_die_explode", 0x88E546u, true, &in, enemy_wolf_sigma_hand, 0)) return false;

    return true;
}

static bool test_enemy_spiky_24_2d(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x15u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x01C0u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_spiky_state_init", 0x829BD2u, true, &in, enemy_spiky, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w8(&in, 0x39u, 0x06u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCA2Bu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_spiky_sub_walk", 0x829BD2u, true, &in, enemy_spiky, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x01u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0xC0u);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w16(&in, 0x36u, 0x0180u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCA2Bu);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_spiky_sub_fall", 0x829BD2u, true, &in, enemy_spiky, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, 0x3Bu, 0x01u);
    mmx_dp_w8(&in, 0x34u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    if (!verify_routine(snes, rom, rom_size, "enemy_spiky_state_die", 0x829BD2u, true, &in, enemy_spiky, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 46u, 0x20u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_body_state_init", 0x82C393u, true, &in, enemy_utuboros_body, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x30u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w8(&in, 0x0EA8u + 0x27u, 0x10u);
    mmx_wram_w16(&in, 0x0EA8u + 0x34u, 0x0040u);
    in.wram[0x1D200u + 0x38u] = 0x80u;
    in.wram[0x1D201u + 0x38u] = 0x01u;
    in.wram[0x1D202u + 0x38u] = 0x00u;
    in.wram[0x1D203u + 0x38u] = 0x01u;
    in.wram[0x1D204u + 0x38u] = 0x42u;
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_body_state_follow", 0x82C393u, true, &in, enemy_utuboros_body, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x30u);
    mmx_dp_w16(&in, OBJ_SPAWN_FLAG_ADDR, 0x0EA8u);
    mmx_wram_w16(&in, 0x0EA8u + 0x34u, 0x0040u);
    mmx_wram_w8(&in, WRAM_FRAME_COUNTER_EFFECTIVE, 0x01u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_body_die_init", 0x82C393u, true, &in, enemy_utuboros_body, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x25u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x08u);
    mmx_dp_w8(&in, 0x37u, 0x01u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCCC2u);
    mmx_wram_w16(&in, 0x1E5Cu, 0x0080u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    if (!verify_routine(snes, rom, rom_size, "enemy_utuboros_body_die_fall", 0x82C393u, true, &in, enemy_utuboros_body, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x2Du);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_batton_bone_state_init", 0x87A07Fu, true, &in, enemy_batton_bone, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x4Bu);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_batton_bone_sub_emerge", 0x87A07Fu, true, &in, enemy_batton_bone, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x4Bu);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w8(&in, 0x37u, 0x01u);
    mmx_dp_w8(&in, 0x38u, 0x14u);
    mmx_dp_w16(&in, 0x33u, 0x0100u);
    mmx_dp_w16(&in, 0x3Cu, 0x0180u);
    mmx_dp_w16(&in, 0x3Eu, 0x0100u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, 0x0120u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_batton_bone_sub_walk", 0x87A07Fu, true, &in, enemy_batton_bone, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x4Bu);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w16(&in, 0x33u, 0x0001u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_batton_bone_rise_wait", 0x87A07Fu, true, &in, enemy_batton_bone, 0)) return false;

    return true;
}

static bool test_enemy_ball_de_voux_2a_20(Snes *snes, const uint8_t *rom, size_t rom_size) {
    MmxState in;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x27u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x80u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x01C0u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_ball_de_voux_state_init", 0x82D1E5u, true, &in, enemy_ball_de_voux, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x02u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x30u);
    mmx_dp_w8(&in, 0x27u, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCD48u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_ball_de_voux_drop_fall", 0x82D1E5u, true, &in, enemy_ball_de_voux, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x01u);
    mmx_dp_w8(&in, 0x27u, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCD48u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_ball_de_voux_state_climb", 0x82D1E5u, true, &in, enemy_ball_de_voux, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x04u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCD52u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_ball_de_voux_crawl_step", 0x82D1E5u, true, &in, enemy_ball_de_voux, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x2Au);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x01C0u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_scrap_robo_state_init", 0x879B70u, true, &in, enemy_scrap_robo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x00u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x30u);
    mmx_dp_w8(&in, 0x27u, 0x08u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCE16u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x1357u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_scrap_robo_state_idle", 0x879B70u, true, &in, enemy_scrap_robo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x06u);
    mmx_dp_w8(&in, OBJ_PARAM, 0x00u);
    mmx_dp_w8(&in, OBJ_ANIM, 0x03u);
    mmx_dp_w8(&in, OBJ_ANIM_FLAGS, 0x80u);
    mmx_dp_w8(&in, 0x36u, 0x01u);
    mmx_dp_w8(&in, 0x27u, 0x08u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCE16u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_scrap_robo_move_b_fire", 0x879B70u, true, &in, enemy_scrap_robo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x0Au);
    mmx_dp_w8(&in, 0x33u, 0x01u);
    mmx_dp_w8(&in, 0x3Au, 0x04u);
    mmx_dp_w8(&in, 0x27u, 0x08u);
    mmx_dp_w8(&in, OBJ_GRAVITY, 0x10u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCE16u);
    mmx_wram_w16(&in, WRAM_PRNG, 0x2468u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_scrap_robo_state_burn", 0x879B70u, true, &in, enemy_scrap_robo, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x00u);
    mmx_dp_w8(&in, OBJ_TYPE, 0x20u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_amenhopper_state_init", 0x82AAD7u, true, &in, enemy_amenhopper, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    setup_terrain_tile(&in, 0x7000u, 0x35u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x02u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCB6Au);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_amenhopper_drop_init", 0x82AAD7u, true, &in, enemy_amenhopper, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x04u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w16(&in, 0x36u, 0x0180u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCB6Au);
    mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0140u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_amenhopper_walk_init", 0x82AAD7u, true, &in, enemy_amenhopper, 0)) return false;

    setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
    in.dp = 0x0E68u;
    in.db = 0x86u;
    mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
    mmx_dp_w8(&in, OBJ_STATE, 0x08u);
    mmx_dp_w8(&in, OBJ_SUB_STATE, 0x00u);
    mmx_dp_w8(&in, 0x27u, 0x02u);
    mmx_dp_w16(&in, OBJ_X_POS, 0x0180u);
    mmx_dp_w16(&in, OBJ_Y_POS, 0x0100u);
    mmx_dp_w16(&in, OBJ_HITBOX, 0xCB6Au);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, 0x0100u);
    mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0080u);
    if (!verify_routine(snes, rom, rom_size, "enemy_amenhopper_jump_init", 0x82AAD7u, true, &in, enemy_amenhopper, 0)) return false;

    return true;
}

typedef struct {
    const char *name;
    uint32_t addr;
    void (*fn)(MmxState *);
    uint8_t type;
    uint8_t anim_count;
    uint8_t state_count;
    uint8_t states[13][2];
} EnemySweep;

static uint32_t sweep_next(uint32_t *seed) {
    uint32_t v = *seed;
    v ^= v << 13;
    v ^= v >> 17;
    v ^= v << 5;
    *seed = v;
    return v >> 8;
}

static void setup_sweep_terrain(MmxState *in, uint8_t layout, uint8_t tile) {
    setup_terrain_tile(in, 0x7000u, tile);
    for (uint32_t row = 0; row < 16u; row++) {
        for (uint32_t col = 0; col < 16u; col++) {
            bool solid = layout == 1u ||
                ((layout == 2u || layout == 5u || layout == 6u) && row >= 9u) ||
                ((layout == 3u || layout == 5u) && col >= 9u) ||
                ((layout == 4u || layout == 6u) && col <= 7u) ||
                (layout == 7u && row >= 9u && col >= 8u) ||
                (layout == 8u && col >= 7u && col <= 9u);
            mmx_wram_w16(in, WRAM_LAYER1_BLOCK_MAP + row * 32u + col * 2u, solid ? 0x0001u : 0x0000u);
        }
    }
}

static bool verify_enemy_sweep(Snes *snes, const uint8_t *rom, size_t rom_size, const EnemySweep *sweep) {
    static const uint8_t tiles[] = { 0x34u, 0x35u, 0x35u, 0x0Du, 0x0Eu, 0x33u, 0x3Eu, 0x3Fu, 0x01u, 0x04u, 0x06u, 0x0Bu };
    static const uint8_t timers[] = { 0x01u, 0x02u, 0x29u, 0x08u };
    static const uint16_t speeds[] = { 0x0000u, 0x0180u, 0xFE80u, 0xFC00u, 0xF700u, 0x001Cu, 0xFFE4u, 0x0006u, 0xFFFAu };
    static const uint8_t params[] = { 0x00u, 0x00u, 0x01u, 0x80u };
    uint32_t seed = 0x2A6D365Bu ^ sweep->type;

    for (uint32_t st = 0; st < sweep->state_count; st++) {
        for (uint32_t i = 0; i < 400u; i++) {
            MmxState in;
            char name[64];
            uint8_t state = sweep->states[st][0];
            setup_shot_b3_env(&in, rom, rom_size, 0x00u, 0x00u, 0x00u);
            in.dp = 0x0E68u;
            in.db = 0x86u;
            mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
            mmx_dp_w8(&in, OBJ_TYPE, sweep->type);
            mmx_dp_w8(&in, OBJ_PARAM, params[sweep_next(&seed) % 4u]);
            mmx_dp_w16(&in, OBJ_X_POS, 0x0188u);
            mmx_dp_w16(&in, OBJ_Y_POS, (uint16_t)(0x0170u + sweep_next(&seed) % 0x20u));
            mmx_wram_w16(&in, WRAM_OBJ_CAMERA_X, (sweep_next(&seed) % 16u == 0u) ? 0x0400u : 0x0100u);
            mmx_wram_w16(&in, WRAM_OBJ_CAMERA_Y, 0x0100u);
            mmx_wram_w16(&in, 0x1E58u, 0x0800u);
            mmx_wram_w16(&in, 0x1E5Cu, 0x0800u);
            mmx_wram_w16(&in, WRAM_PRNG, (uint16_t)sweep_next(&seed));
            mmx_wram_w8(&in, 0x1F2Du, (uint8_t)(sweep_next(&seed) % 16u));
            mmx_wram_w8(&in, WRAM_WEAPON_ENERGY + 15u, (sweep_next(&seed) % 4u == 0u) ? 0x40u : 0x00u);
            mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 69u, 0x31u);
            mmx_wram_w8(&in, WRAM_GFX_SET_VRAM + 71u, 0x32u);
            mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 69u, 0x2Fu);
            mmx_wram_w8(&in, WRAM_GFX_SET_ATTR + 71u, 0x24u);
            mmx_wram_w8(&in, WRAM_PLAYER_HEALTH, 0x10u);
            mmx_wram_w8(&in, WRAM_PLAYER_TERRAIN_FLAGS, (uint8_t)(sweep_next(&seed) & 0x04u));
            mmx_wram_w16(&in, 0x0BC8u, 0xA552u);
            mmx_wram_w16(&in, WRAM_PLAYER_X_POS, (uint16_t)(0x0148u + sweep_next(&seed) % 0x80u));
            mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, (uint16_t)(0x0150u + sweep_next(&seed) % 0x40u));
            setup_sweep_terrain(&in, (uint8_t)(sweep_next(&seed) % 9u), tiles[sweep_next(&seed) % 12u]);

            if (sweep_next(&seed) % 4u == 0u) {
                mmx_wram_w16(&in, WRAM_PLAYER_X_POS, 0x0188u);
                uint16_t gap = (uint16_t)(0x0Cu + sweep_next(&seed) % 0x18u);
                if (sweep_next(&seed) & 1u) {
                    gap = (uint16_t)(0u - gap);
                }
                mmx_wram_w16(&in, WRAM_PLAYER_Y_POS, (uint16_t)(mmx_dp_r16(&in, OBJ_Y_POS) + gap));
            }

            if (state != 0u) {
                sweep->fn(&in);
                in.dp = 0x0E68u;
                in.db = 0x86u;
                in.m8 = true;
                in.x8 = true;
                in.a = (uint16_t)(sweep_next(&seed) % sweep->anim_count);
                object_anim_start(&in);
                for (uint32_t ticks = sweep_next(&seed) % 80u; ticks > 0u; ticks--) {
                    object_anim_advance(&in);
                }
                mmx_dp_w8(&in, OBJ_ACTIVE, 0x01u);
                mmx_dp_w8(&in, OBJ_SCREEN_FLAGS, 0x01u);
                mmx_dp_w8(&in, OBJ_STATE, state);
                mmx_dp_w8(&in, OBJ_SUB_STATE, sweep->states[st][1]);
                mmx_dp_w8(&in, OBJ_ATTR, (uint8_t)((sweep_next(&seed) & 0x40u) | 0x08u));
                mmx_dp_w8(&in, OBJ_ANIM_TIMER, (uint8_t)(1u + sweep_next(&seed) % 2u));
                mmx_dp_w8(&in, OBJ_FRAME, (uint8_t)(mmx_dp_r8(&in, OBJ_FRAME) | (sweep_next(&seed) & 0x80u)));
                mmx_dp_w16(&in, OBJ_X_SPEED, speeds[sweep_next(&seed) % 9u]);
                mmx_dp_w16(&in, OBJ_Y_SPEED, speeds[sweep_next(&seed) % 9u]);
                mmx_dp_w8(&in, OBJ_X_ACCEL, (sweep_next(&seed) & 1u) ? 0x1Cu : 0x06u);
                mmx_dp_w16(&in, OBJ_PREV_X, (uint16_t)(mmx_dp_r16(&in, OBJ_X_POS) + sweep_next(&seed) % 9u - 4u));
                mmx_dp_w16(&in, OBJ_PREV_Y, (uint16_t)(mmx_dp_r16(&in, OBJ_Y_POS) + sweep_next(&seed) % 9u - 4u));
                mmx_dp_w8(&in, 0x2Fu, (sweep_next(&seed) & 1u) ? 0xFFu : 0x00u);
                mmx_dp_w8(&in, 0x34u, timers[sweep_next(&seed) % 4u]);
                if (sweep->type == 0x27u) {
                    mmx_dp_w8(&in, 0x34u, (sweep_next(&seed) % 8u == 0u) ? 0x01u : 0x00u);
                }
                if (sweep->type == 0x20u) {
                    mmx_dp_w8(&in, 0x35u, timers[sweep_next(&seed) % 4u]);
                    mmx_dp_w16(&in, 0x36u, (uint16_t)(0x0088u + (sweep_next(&seed) % 3u) * 0x0100u));
                    mmx_dp_w8(&in, 0x38u, (uint8_t)(sweep_next(&seed) & 1u));
                }
                if (sweep->type == 0x2Au) {
                    mmx_dp_w8(&in, 0x33u, timers[sweep_next(&seed) % 4u]);
                    mmx_dp_w8(&in, 0x34u, 0x08u);
                    mmx_dp_w8(&in, 0x35u, (sweep_next(&seed) % 4u == 0u) ? 0x01u : 0x00u);
                    mmx_dp_w8(&in, 0x36u, (uint8_t)(sweep_next(&seed) & 1u));
                    mmx_dp_w8(&in, 0x37u, (uint8_t)(sweep_next(&seed) & 1u));
                    mmx_dp_w8(&in, 0x38u, (sweep_next(&seed) % 4u == 0u) ? 0x01u : 0x00u);
                    mmx_dp_w8(&in, 0x39u, (sweep_next(&seed) % 4u == 0u) ? 0x01u : 0x00u);
                    mmx_dp_w8(&in, 0x3Au, (uint8_t)(1u + sweep_next(&seed) % 4u));
                    if (sweep_next(&seed) % 3u == 0u) {
                        mmx_wram_w8(&in, 0x0EA8u + OBJ_ACTIVE, 0x01u);
                        mmx_wram_w8(&in, 0x0EA8u + OBJ_TYPE, 0x39u);
                        mmx_wram_w8(&in, 0x0EA8u + OBJ_STATE, (sweep_next(&seed) & 1u) ? 0x06u : 0x04u);
                        mmx_wram_w16(&in, 0x0EA8u + OBJ_HITBOX, 0xCE16u);
                        mmx_wram_w16(&in, 0x0EA8u + OBJ_X_POS, mmx_dp_r16(&in, OBJ_X_POS));
                        mmx_wram_w16(&in, 0x0EA8u + OBJ_Y_POS, mmx_dp_r16(&in, OBJ_Y_POS));
                    }
                }
                if (sweep_next(&seed) % 8u == 0u) {
                    for (uint32_t slot = 0x1428u; slot < 0x1D08u; slot += (slot < 0x1628u) ? 0x40u : 0x20u) {
                        if (slot < 0x1628u || slot >= 0x1928u) {
                            mmx_wram_w8(&in, slot, 0x01u);
                        }
                    }
                }
                if (sweep_next(&seed) % 4u == 0u) {
                    mmx_dp_w8(&in, 0x27u, (sweep_next(&seed) & 1u) ? 0x01u : 0x10u);
                    mmx_wram_w8(&in, 0x1228u + OBJ_ACTIVE, 0x01u);
                    mmx_wram_w8(&in, 0x1228u + OBJ_STATE, 0x02u);
                    mmx_wram_w16(&in, 0x1228u + OBJ_HITBOX, 0xA552u);
                    mmx_wram_w16(&in, 0x1228u + OBJ_X_POS, mmx_dp_r16(&in, OBJ_X_POS));
                    mmx_wram_w16(&in, 0x1228u + OBJ_Y_POS, mmx_dp_r16(&in, OBJ_Y_POS));
                }
            }

            snprintf(name, sizeof(name), "%s_s%02X_%02X_case_%u", sweep->name, (unsigned)state, (unsigned)sweep->states[st][1], (unsigned)i);
            if (!verify_routine(snes, rom, rom_size, name, sweep->addr, true, &in, sweep->fn, REG_DP | REG_DB)) return false;
        }
    }
    return true;
}

static bool test_enemy_ball_de_voux_2a_20_sweep(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const EnemySweep sweeps[] = {
        { "enemy_ball_de_voux", 0x82D1E5u, enemy_ball_de_voux, 0x27u, 5u, 7u,
          { { 0x00u, 0x00u }, { 0x02u, 0x00u }, { 0x02u, 0x02u }, { 0x04u, 0x00u }, { 0x06u, 0x00u }, { 0x06u, 0x02u }, { 0x06u, 0x04u } } },
        { "enemy_scrap_robo", 0x879B70u, enemy_scrap_robo, 0x2Au, 5u, 6u,
          { { 0x00u, 0x00u }, { 0x02u, 0x00u }, { 0x04u, 0x00u }, { 0x06u, 0x00u }, { 0x08u, 0x00u }, { 0x0Au, 0x00u } } },
        { "enemy_amenhopper", 0x82AAD7u, enemy_amenhopper, 0x20u, 6u, 13u,
          { { 0x00u, 0x00u }, { 0x02u, 0x00u }, { 0x02u, 0x02u }, { 0x02u, 0x04u }, { 0x02u, 0x06u }, { 0x04u, 0x00u }, { 0x04u, 0x02u },
            { 0x04u, 0x04u }, { 0x04u, 0x06u }, { 0x06u, 0x00u }, { 0x08u, 0x00u }, { 0x08u, 0x02u }, { 0x08u, 0x04u } } }
    };
    bool ok = true;
    for (size_t i = 0; i < sizeof(sweeps) / sizeof(sweeps[0]); i++) {
        if (!verify_enemy_sweep(snes, rom, rom_size, &sweeps[i])) {
            ok = false;
        }
    }
    return ok;
}

static unsigned part_index;
static unsigned part_total;
static unsigned part_next;

static bool in_part(void) {
    return part_total == 0u || part_next++ % part_total == part_index;
}

#include "enemy_sweeps.h"
#include "engine_tests.h"

int main(int argc, char **argv) {
    const char *rom_path = NULL;
    if (argc > 1) {
        rom_path = argv[1];
    } else {
        rom_path = getenv("MMX_ROM");
    }
    if (!rom_path || !rom_path[0]) {
        rom_path = "Mega Man X (USA) (Rev 1).sfc";
    }

    size_t rom_size = 0;
    uint8_t *rom = read_file_bytes(rom_path, &rom_size);
    if (!rom) {
        fprintf(stderr, "Failed to read ROM: %s\n", rom_path);
        return 1;
    }

    Snes *snes = snes_init();
    if (!snes || !snes_loadRom(snes, rom, (int)rom_size)) {
        fprintf(stderr, "Failed to load ROM into LakeSnes\n");
        free(rom);
        return 1;
    }

    video = snes_init();
    if (!video || !snes_loadRom(video, rom, (int)rom_size)) {
        fprintf(stderr, "Failed to start the C side's graphics chip\n");
        return 1;
    }
    snes_reset(video, true);

    if (!boot_rom_chip(snes, rom, rom_size)) {
        fprintf(stderr, "Failed to start the sound driver\n");
        return 1;
    }

    if (argc > 3 && strcmp(argv[2], "--part") == 0) {
        if (sscanf(argv[3], "%u/%u", &part_index, &part_total) != 2 || part_index >= part_total) {
            fprintf(stderr, "Bad part: %s\n", argv[3]);
            return 1;
        }
    } else if (argc > 2) {
        bool ok = strcmp(argv[2], "engine") == 0
            ? test_engine(snes, rom, rom_size, argc > 3 ? atoi(argv[3]) : -1)
            : test_enemy_runs(snes, rom, rom_size, argv[2]);
        snes_free(snes);
        free(rom);
        return ok ? 0 : 1;
    }

    int failures = 0;
    if (in_part() && !test_prng_next(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_distance_long(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_movement(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_slots(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_visibility(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_animation(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_player_control(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_input(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_checkpoint(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_palette(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_face_player(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_collision(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_palette_cycle_and_tiles(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_sound_queue(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_terrain_probe(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_walls_and_slopes(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_angles(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_table_helpers(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_camera_shake(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_effects(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_collision_full(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_dma_and_weapon_switch(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_player_enter_and_dash(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_player_effects_and_charge(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_weapons_fire_and_demo(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_camera_and_bg2(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_oam_and_hud(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_terrain_collision(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_stage_and_platform_arc(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boss_defeat_and_bg_draw(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_player_helpers_bank_01(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_player_states_part1(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_player_states_part2(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_weapon_shots_bank_01(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_drops_and_items_bank_01(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_pickups_and_tanks(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_ride_armor(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_weapon_shots_bank_03_part1(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_weapon_shots_bank_03_part2(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_weapon_shots_bank_03_part3(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_weapon_shots_bank_03_part4(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_weapon_shots_bank_03_complete(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_password_and_effects(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_effects_bank_08_and_items_07(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_tile_patches(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_items_bank_03(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_items_bank_02_complete(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_items_bank_01_complete(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boomerang_and_effect_zero_scene_actor(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_obj_1928_bank_07(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_obj_1d08_bank_02(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_obj_1d08_banks_03_07_08(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_obj_1d08_bank_01(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_obj_1928_bank_01(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_obj_1928_bank_03(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_obj_1928_bank_02_part1(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_obj_1928_bank_02_complete(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_shots_bank_08(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_shots_bank_07(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_shots_bank_03(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_shots_bank_01_part1(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_shots_bank_01_complete(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_shots_bank_02_part1(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_shots_bank_02_complete(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boss_flame_mammoth(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boss_storm_eagle(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boss_boomer_kuwanger(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boss_spark_mandrill(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boss_sting_chameleon(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boss_armored_armadillo(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boss_rangda_bangda(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boss_d_rex(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_boss_sigma(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_thunder_slimer(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_anglerge(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_velguarder(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_vile_armor_highway(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_vile_armor_hideout(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_vile(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_zero_hideout(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_road_attacker(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_utuboros(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_armor_soldier(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_upgrade_capsule(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_hotarion(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_cruiziler_and_0d(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_gulpfer_and_22(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_d_rex_lower_half_and_33(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_rangda_bangda_eyes_and_09(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_mine_cart_1a_2c(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_tombot_49_6b(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_spiky_24_2d(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_ball_de_voux_2a_20(snes, rom, rom_size)) {
        failures++;
    }
    if (in_part() && !test_enemy_ball_de_voux_2a_20_sweep(snes, rom, rom_size)) {
        failures++;
    }
    if (!test_engine(snes, rom, rom_size, -1)) {
        failures++;
    }
    if (!test_enemy_runs(snes, rom, rom_size, NULL)) {
        failures++;
    }

    snes_free(snes);
    free(rom);

    if (failures > 0) {
        fprintf(stderr, "FAILED: %d suite(s)\n", failures);
        return 1;
    }
    if (part_total != 0u) {
        printf("ROUTINE HARNESS PART %u/%u PASSED\n", part_index, part_total);
        return 0;
    }
    printf("ALL ROUTINE HARNESS TESTS PASSED\n");
    return 0;
}
