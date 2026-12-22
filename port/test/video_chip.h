#include "dma.h"
#include "ppu.h"

#define VBLANK_LINE 226u

static Snes *video;
static const Snes *rom_video;
static bool video_used;
static bool video_noise;
static bool video_interrupts;
static uint16_t video_pads[2];

static void hold_in_vblank(Snes *snes) {
    if (snes->vPos < VBLANK_LINE || snes->vPos > VBLANK_LINE + 8u) {
        snes->vPos = VBLANK_LINE;
    }
    snes->inVblank = true;
}

static uint8_t video_read(void *ctx, const MmxState *s, uint16_t reg) {
    (void)ctx;
    (void)s;
    video_used = true;
    return snes_read(video, reg);
}

static void video_write(void *ctx, MmxState *s, uint16_t reg, uint8_t value) {
    (void)ctx;
    video_used = true;
    snes_write(video, reg, value);
    if (reg == HW_MDMAEN) {
        memcpy(video->ram, s->wram, MMX_WRAM_SIZE);
        for (unsigned i = 0; i < 2u; i++) {
            hold_in_vblank(video);
            dma_handleDma(video->dma, 8);
        }
        hold_in_vblank(video);
        memcpy(s->wram, video->ram, MMX_WRAM_SIZE);
    }
}

static const MmxBus video_bus = { NULL, video_read, video_write };

static void set_video_start(Snes *snes) {
    if (video_noise) {
        for (unsigned reg = 0x2100u; reg < 0x2134u; reg++) {
            snes_write(snes, reg, (uint8_t)(reg * 37u + 0x5Bu));
            snes_write(snes, reg, (uint8_t)(reg * 53u + 0x36u));
        }
        for (unsigned reg = 0x4300u; reg < 0x4380u; reg++) {
            snes_write(snes, reg, (uint8_t)(reg * 29u + 0x47u));
        }
        snes_write(snes, HW_HDMAEN, 0x5Au);
        for (unsigned i = 0; i < 0x8000u; i++) {
            snes->ppu->vram[i] = (uint16_t)(i * 40503u + 0x1357u);
        }
        for (unsigned i = 0; i < 0x100u; i++) {
            snes->ppu->cgram[i] = (uint16_t)((i * 263u + 0x135u) & 0x7FFFu);
            snes->ppu->oam[i] = (uint16_t)(i * 911u + 0x2461u);
        }
    }
    snes->inNmi = video_interrupts;
    snes->inIrq = video_interrupts;
    snes->portAutoRead[0] = video_pads[0];
    snes->portAutoRead[1] = video_pads[1];
    hold_in_vblank(snes);
}

static void start_video(Snes *snes) {
    rom_video = snes;
    if (video_used) {
        snes_reset(video, false);
        video_used = false;
    }
    set_video_start(snes);
    set_video_start(video);
    video_used = video_noise;
}

static bool same_video(const char *name, const char *what, const void *expected, const void *actual, size_t size) {
    const uint8_t *e = (const uint8_t *)expected;
    const uint8_t *a = (const uint8_t *)actual;
    if (memcmp(e, a, size) == 0) {
        return true;
    }
    size_t i = 0;
    while (e[i] == a[i]) {
        i++;
    }
    fprintf(stderr, "FAIL %s: %s byte $%04X expected=$%02X actual=$%02X\n",
            name, what, (unsigned)i, (unsigned)e[i], (unsigned)a[i]);
    return false;
}

#define SAME(part, field) same_video(name, #field, &rom_video->part field, &video->part field, sizeof(video->part field))

static bool compare_dma(const char *name) {
    for (unsigned i = 0; i < 8u; i++) {
        const DmaChannel *e = &rom_video->dma->channel[i];
        const DmaChannel *a = &video->dma->channel[i];
        if (e->bAdr != a->bAdr || e->aAdr != a->aAdr || e->aBank != a->aBank || e->size != a->size || e->indBank != a->indBank ||
            e->mode != a->mode || e->fixed != a->fixed || e->decrement != a->decrement || e->indirect != a->indirect ||
            e->fromB != a->fromB || e->hdmaActive != a->hdmaActive) {
            fprintf(stderr, "FAIL %s: DMA channel %u expected=(b=%02X a=%02X%04X size=%04X mode=%u hdma=%d) actual=(b=%02X a=%02X%04X size=%04X mode=%u hdma=%d)\n",
                    name, i, (unsigned)e->bAdr, (unsigned)e->aBank, (unsigned)e->aAdr, (unsigned)e->size, (unsigned)e->mode, e->hdmaActive,
                    (unsigned)a->bAdr, (unsigned)a->aBank, (unsigned)a->aAdr, (unsigned)a->size, (unsigned)a->mode, a->hdmaActive);
            return false;
        }
    }
    return true;
}

static bool compare_video(const char *name) {
    return SAME(ppu->, vram) && SAME(ppu->, vramPointer) && SAME(ppu->, vramIncrementOnHigh) && SAME(ppu->, vramIncrement) &&
        SAME(ppu->, vramRemapMode) && SAME(ppu->, cgram) && SAME(ppu->, cgramPointer) && SAME(ppu->, cgramSecondWrite) &&
        SAME(ppu->, oam) && SAME(ppu->, highOam) && SAME(ppu->, oamAdrWritten) && SAME(ppu->, oamInHighWritten) &&
        SAME(ppu->, objTileAdr1) && SAME(ppu->, objTileAdr2) && SAME(ppu->, objSize) && SAME(ppu->, bgLayer) &&
        SAME(ppu->, scrollPrev) && SAME(ppu->, scrollPrev2) && SAME(ppu->, mosaicSize) && SAME(ppu->, layer) &&
        SAME(ppu->, windowLayer) && SAME(ppu->, window1left) && SAME(ppu->, window1right) && SAME(ppu->, window2left) &&
        SAME(ppu->, window2right) && SAME(ppu->, clipMode) && SAME(ppu->, preventMathMode) && SAME(ppu->, addSubscreen) &&
        SAME(ppu->, subtractColor) && SAME(ppu->, halfColor) && SAME(ppu->, mathEnabled) && SAME(ppu->, fixedColorR) &&
        SAME(ppu->, fixedColorG) && SAME(ppu->, fixedColorB) && SAME(ppu->, forcedBlank) && SAME(ppu->, brightness) &&
        SAME(ppu->, mode) && SAME(ppu->, bg3priority) && SAME(, hIrqEnabled) && SAME(, vIrqEnabled) && SAME(, nmiEnabled) &&
        SAME(, autoJoyRead) && SAME(, hTimer) && SAME(, vTimer) && SAME(, fastMem) && SAME(, inNmi) && SAME(, inIrq) && compare_dma(name);
}
