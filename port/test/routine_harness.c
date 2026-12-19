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
#define MAX_STEPS 100000u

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

static bool run_rom_routine(Snes *snes, const MmxState *in, uint32_t addr, bool is_long, MmxState *out) {
    snes_reset(snes, true);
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

    uint8_t target_bank = is_long ? SENTINEL_BANK : cpu->k;
    uint16_t target_pc = (uint16_t)(SENTINEL_PC + 1u);

    uint32_t steps = 0;
    while (steps < MAX_STEPS) {
        if (cpu->k == target_bank && cpu->pc == target_pc) {
            break;
        }
        cpu_runOpcode(cpu);
        steps++;
    }
    if (steps >= MAX_STEPS) {
        fprintf(stderr, "TIMEOUT at $%02X:%04X (ended at $%02X:%04X)\n",
                (unsigned)((addr >> 16) & 0xFFu), (unsigned)(addr & 0xFFFFu),
                (unsigned)cpu->k, (unsigned)cpu->pc);
        return false;
    }

    memcpy(out->wram, snes->ram, MMX_WRAM_SIZE);
    out->rom = in->rom;
    out->rom_size = in->rom_size;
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
    return true;
}

static bool compare_states(const char *name, const MmxState *expected, const MmxState *actual, uint32_t reg_mask, uint16_t stack_hi) {
    for (uint32_t i = 0; i < MMX_WRAM_SIZE; i++) {
        if (i >= (uint32_t)(stack_hi - 32u) && i <= (uint32_t)stack_hi) {
            continue;
        }
        if (expected->wram[i] != actual->wram[i]) {
            fprintf(stderr, "FAIL %s: WRAM[$%05X] expected=$%02X actual=$%02X\n",
                    name, (unsigned)i, (unsigned)expected->wram[i], (unsigned)actual->wram[i]);
            return false;
        }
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
    s->sp = 0x1FFF;
    s->db = 0x7E;
    s->m8 = true;
    s->x8 = true;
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

    int failures = 0;
    if (!test_prng_next(snes, rom, rom_size)) {
        failures++;
    }
    if (!test_distance_long(snes, rom, rom_size)) {
        failures++;
    }
    if (!test_movement(snes, rom, rom_size)) {
        failures++;
    }
    if (!test_slots(snes, rom, rom_size)) {
        failures++;
    }

    snes_free(snes);
    free(rom);

    if (failures > 0) {
        fprintf(stderr, "FAILED: %d suite(s)\n", failures);
        return 1;
    }
    printf("ALL ROUTINE HARNESS TESTS PASSED\n");
    return 0;
}
