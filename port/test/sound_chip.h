#include "apu.h"
#include "dsp.h"
#include "spc.h"

typedef struct {
    Apu apu;
    Spc spc;
    Dsp dsp;
} SoundChip;

static SoundChip booted_chip;
static const SoundChip *rom_chip;

static void save_chip(SoundChip *chip, const Apu *apu) {
    chip->apu = *apu;
    chip->spc = *apu->spc;
    chip->dsp = *apu->dsp;
}

static void load_chip(Apu *apu, const SoundChip *chip) {
    Snes *snes = apu->snes;
    Spc *spc = apu->spc;
    Dsp *dsp = apu->dsp;
    *apu = chip->apu;
    apu->snes = snes;
    apu->spc = spc;
    apu->dsp = dsp;
    *spc = chip->spc;
    spc->mem = apu;
    *dsp = chip->dsp;
    dsp->apu = apu;
}

static uint8_t real_apu_read(void *ctx, uint8_t port) {
    Apu *apu = (Apu *)ctx;
    apu_runCycles(apu, 16);
    return apu->outPorts[port];
}

static void real_apu_write(void *ctx, uint8_t port, uint8_t value) {
    ((Apu *)ctx)->inPorts[port] = value;
}

static struct {
    uint8_t echo;
    uint8_t count;
    bool ready;
} answers;

static uint8_t answering_apu_read(void *ctx, uint8_t port) {
    (void)ctx;
    switch (port) {
    case 0:
        answers.ready = !answers.ready;
        return answers.ready ? 0xAAu : answers.echo;
    case 1:
        return 0xBBu;
    default:
        return answers.count++;
    }
}

static void answering_apu_write(void *ctx, uint8_t port, uint8_t value) {
    (void)ctx;
    if (port == 0u) {
        answers.echo = value;
    }
}

static const MmxApu answering_apu = { NULL, answering_apu_read, answering_apu_write };
