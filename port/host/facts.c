#include "facts.h"

#include <stdlib.h>
#include <string.h>

#define ROM_BYTES 0x180000u
#define ROM_MIRROR 0x1FFFFFu
#define MAX_DBS 8u
#define MAX_DPS 96u
#define MAX_TASK_LINES 65536u
#define TASK_LINE_BYTES 160u
#define STACK_BYTES 64u
#define TASK_START 0x80DAu
#define TASK_RESUME 0x80E9u
#define CHANNELS 8u

typedef struct {
    uint8_t dbs[MAX_DBS];
    uint8_t db_count;
    uint8_t m_seen;
    uint8_t x_seen;
    uint8_t dp_count;
    uint16_t dps[MAX_DPS];
    uint16_t x_min;
    uint16_t x_max;
    uint16_t y_min;
    uint16_t y_max;
} OpFacts;

struct Facts {
    FILE *file;
    OpFacts *ops;
    uint32_t *readers;
    uint32_t *dma_sizes;
    char (*tasks)[TASK_LINE_BYTES];
    uint32_t task_count;
    uint32_t reader;
};

static bool rom_offset(uint32_t address, uint32_t *offset) {
    if ((address & 0x8000u) == 0u || (address & 0x7E0000u) == 0x7E0000u) {
        return false;
    }
    *offset = (((address & 0x7F0000u) >> 1) | (address & 0x7FFFu)) & ROM_MIRROR;
    return *offset < ROM_BYTES;
}

static unsigned rom_address(uint32_t offset) {
    return (unsigned)(((offset & 0x1F8000u) << 1) | 0x8000u | (offset & 0x7FFFu));
}

Facts *facts_open(const char *path) {
    Facts *facts = calloc(1u, sizeof(*facts));
    if (!facts) {
        return NULL;
    }
    facts->file = fopen(path, "w");
    facts->ops = calloc(ROM_BYTES, sizeof(*facts->ops));
    facts->readers = calloc(ROM_BYTES, sizeof(*facts->readers));
    facts->dma_sizes = calloc(ROM_BYTES, sizeof(*facts->dma_sizes));
    facts->tasks = calloc(MAX_TASK_LINES, sizeof(*facts->tasks));
    if (!facts->file || !facts->ops || !facts->readers || !facts->dma_sizes || !facts->tasks) {
        fprintf(stderr, "cannot write %s\n", path);
        return NULL;
    }
    return facts;
}

static uint16_t word_at(const uint8_t *ram, uint32_t at) {
    return (uint16_t)(ram[at] | (ram[at + 1u] << 8));
}

static void add_task_line(Facts *facts, const char *line) {
    for (uint32_t i = 0u; i < facts->task_count; i++) {
        if (strcmp(facts->tasks[i], line) == 0) {
            return;
        }
    }
    if (facts->task_count < MAX_TASK_LINES) {
        strcpy(facts->tasks[facts->task_count++], line);
    }
}

static void task_switch(Facts *facts, const Cpu *cpu, const uint8_t *ram) {
    char line[TASK_LINE_BYTES];
    uint32_t x = cpu->x & 0xFFu;
    if (cpu->pc == TASK_START) {
        snprintf(line, sizeof(line), "start,%02X%04X,%u,%02X", (unsigned)cpu->k, (unsigned)word_at(ram, 0x32u + x), (unsigned)(x / 16u),
                 (unsigned)cpu->db);
    } else {
        uint32_t sp = word_at(ram, (uint32_t)cpu->dp + 0x34u + x);
        uint32_t top = word_at(ram, 0x36u + x);
        uint32_t saved = (ram[sp + 1u] & 0x10u) ? 2u : 4u;
        uint32_t last = top < sp + STACK_BYTES ? top : sp + STACK_BYTES;
        int length = snprintf(line, sizeof(line), "resume,%02X%04X,%u,%02X,", (unsigned)cpu->k,
                              (unsigned)((word_at(ram, sp + 2u + saved) + 1u) & 0xFFFFu), (unsigned)(x / 16u), (unsigned)cpu->db);
        for (uint32_t at = sp + 1u; at <= last && at < 0x2000u; at++) {
            length += snprintf(line + length, sizeof(line) - (size_t)length, "%02X", (unsigned)ram[at]);
        }
    }
    add_task_line(facts, line);
}

void facts_op(Facts *facts, const Cpu *cpu, const uint8_t *ram) {
    uint32_t offset;
    facts->reader = ((uint32_t)(cpu->k & 0x7Fu) << 16) | cpu->pc;
    if (!rom_offset(facts->reader, &offset)) {
        return;
    }
    OpFacts *op = &facts->ops[offset];
    if (op->db_count == 0u) {
        op->x_min = 0xFFFFu;
        op->y_min = 0xFFFFu;
    }
    uint32_t i = 0u;
    while (i < op->db_count && op->dbs[i] != cpu->db) {
        i++;
    }
    if (i == op->db_count && i < MAX_DBS) {
        op->dbs[op->db_count++] = cpu->db;
    }
    i = 0u;
    while (i < op->dp_count && op->dps[i] != cpu->dp) {
        i++;
    }
    if (i == op->dp_count && i < MAX_DPS) {
        op->dps[op->dp_count++] = cpu->dp;
    }
    op->m_seen |= cpu->mf ? 2u : 1u;
    op->x_seen |= cpu->xf ? 2u : 1u;
    op->x_min = cpu->x < op->x_min ? cpu->x : op->x_min;
    op->x_max = cpu->x > op->x_max ? cpu->x : op->x_max;
    op->y_min = cpu->y < op->y_min ? cpu->y : op->y_min;
    op->y_max = cpu->y > op->y_max ? cpu->y : op->y_max;
    if ((cpu->k & 0x7Fu) == 0u && (cpu->pc == TASK_START || cpu->pc == TASK_RESUME)) {
        task_switch(facts, cpu, ram);
    }
}

void facts_read(Facts *facts, uint32_t address) {
    uint32_t offset;
    bool fetch = ((address ^ facts->reader) & 0x7F0000u) == 0u && ((address - facts->reader) & 0xFFFFu) < 4u;
    if (!fetch && rom_offset(address, &offset) && facts->readers[offset] == 0u) {
        facts->readers[offset] = facts->reader;
    }
}

void facts_dma(Facts *facts, const Dma *dma, uint8_t channels) {
    for (uint32_t i = 0u; i < CHANNELS; i++) {
        const DmaChannel *channel = &dma->channel[i];
        uint32_t offset;
        uint32_t size = channel->size ? channel->size : 0x10000u;
        if ((channels & (1u << i)) && !channel->fromB && rom_offset(((uint32_t)channel->aBank << 16) | channel->aAdr, &offset) &&
            facts->dma_sizes[offset] < size) {
            facts->dma_sizes[offset] = channel->fixed ? 1u : size;
        }
    }
}

static void write_op(const Facts *facts, uint32_t offset) {
    static const char *const seen[] = { "", "0", "1", "0;1" };
    const OpFacts *op = &facts->ops[offset];
    fprintf(facts->file, "op %06X %s %s ", rom_address(offset), seen[op->m_seen], seen[op->x_seen]);
    for (uint32_t i = 0u; i < op->db_count; i++) {
        fprintf(facts->file, "%s%02X", i ? ";" : "", (unsigned)op->dbs[i]);
    }
    for (uint32_t i = 0u; i < op->dp_count; i++) {
        fprintf(facts->file, "%s%04X", i ? ";" : " ", (unsigned)op->dps[i]);
    }
    fprintf(facts->file, " %04X %04X %04X %04X\n", (unsigned)op->x_min, (unsigned)op->x_max, (unsigned)op->y_min, (unsigned)op->y_max);
}

bool facts_close(Facts *facts) {
    for (uint32_t offset = 0u; offset < ROM_BYTES; offset++) {
        if (facts->ops[offset].db_count) {
            write_op(facts, offset);
        }
    }
    for (uint32_t start = 0u, end; start < ROM_BYTES; start = end) {
        end = start + 1u;
        while (end < ROM_BYTES && (end & 0x7FFFu) && facts->readers[end] == facts->readers[start]) {
            end++;
        }
        if (facts->readers[start]) {
            fprintf(facts->file, "read %06X %u %06X\n", rom_address(start), (unsigned)(end - start), (unsigned)facts->readers[start]);
        }
    }
    for (uint32_t offset = 0u; offset < ROM_BYTES; offset++) {
        if (facts->dma_sizes[offset]) {
            fprintf(facts->file, "dma %06X %u\n", rom_address(offset), (unsigned)facts->dma_sizes[offset]);
        }
    }
    for (uint32_t i = 0u; i < facts->task_count; i++) {
        fprintf(facts->file, "task %s\n", facts->tasks[i]);
    }
    bool ok = !ferror(facts->file);
    return fclose(facts->file) == 0 && ok;
}
