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

    snes_free(snes);
    free(rom);

    if (failures > 0) {
        fprintf(stderr, "FAILED: %d suite(s)\n", failures);
        return 1;
    }
    printf("ALL ROUTINE HARNESS TESTS PASSED\n");
    return 0;
}
