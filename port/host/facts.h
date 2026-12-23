#ifndef MMX_FACTS_H
#define MMX_FACTS_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "snes.h"

typedef struct Facts Facts;

Facts *facts_open(const char *path);
void facts_op(Facts *facts, const Cpu *cpu, const uint8_t *ram);
void facts_read(Facts *facts, uint32_t address);
void facts_dma(Facts *facts, const Dma *dma, uint8_t channels);
bool facts_close(Facts *facts);

#endif
