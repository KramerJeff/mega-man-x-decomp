#define ROM_TASK_IDLE 0x80A1u

static void noise_words(uint8_t *wram, uint32_t from, uint32_t to, uint32_t *seed) {
    for (uint32_t i = from; i < to; i++) {
        wram[i] = (uint8_t)sweep_next(seed);
    }
}

static void random_dma_source(uint8_t *entry, uint32_t *seed) {
    static const uint8_t banks[] = { 0x7Eu, 0x7Fu, 0x06u, 0x86u, 0x2Du };
    uint16_t addr = (uint16_t)(0x8000u + sweep_next(seed) % 0x7000u);
    entry[0] = (uint8_t)addr;
    entry[1] = (uint8_t)(addr >> 8);
    entry[2] = banks[sweep_next(seed) % sizeof(banks)];
}

static void random_vram_queue(MmxState *in, uint32_t *seed) {
    uint32_t count = sweep_next(seed) % 5u;
    for (uint32_t i = 0; i < count; i++) {
        uint8_t *entry = &in->wram[WRAM_VRAM_QUEUE + i * 8u];
        uint16_t size = (uint16_t)(1u + sweep_next(seed) % 0x300u);
        entry[0] = sweep_chance(seed, 3u) ? 0x81u : 0x80u;
        entry[1] = (uint8_t)sweep_next(seed);
        entry[2] = (uint8_t)(sweep_next(seed) & 0x7Fu);
        entry[3] = (uint8_t)size;
        entry[4] = (uint8_t)(size >> 8);
        random_dma_source(&entry[5], seed);
    }
    in->wram[WRAM_VRAM_QUEUE_SIZE] = (uint8_t)(count * 8u);
}

static uint16_t random_data_queue(uint8_t *queue, uint32_t limit, uint32_t *seed) {
    uint32_t at = 0u;
    uint32_t count = sweep_next(seed) % 6u;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t size = 2u + (sweep_next(seed) & 0x3Eu);
        if (at + 4u + size >= limit) {
            break;
        }
        queue[at] = sweep_chance(seed, 2u) ? 0x81u : 0x80u;
        queue[at + 1u] = (uint8_t)sweep_next(seed);
        queue[at + 2u] = (uint8_t)(sweep_next(seed) & 0x7Fu);
        queue[at + 3u] = (uint8_t)size;
        noise_words(queue, at + 4u, at + 4u + size, seed);
        at += 4u + size;
    }
    return (uint16_t)at;
}

static void interrupt_state(MmxState *in, const uint8_t *rom, size_t rom_size, uint32_t *seed) {
    init_state(in, rom, rom_size);
    noise_words(in->wram, 0x00A7u, 0x00D1u, seed);
    noise_words(in->wram, WRAM_PALETTE_BUFFER, 0x0500u, seed);
    noise_words(in->wram, WRAM_OAM_BUFFER, 0x0920u, seed);
    noise_words(in->wram, WRAM_HDMA_CHANNEL_TABLE, WRAM_APU_QUEUE, seed);
    noise_words(in->wram, 0x8000u, 0xF000u, seed);
    noise_words(in->wram, 0x18000u, 0x1F000u, seed);
    if (sweep_chance(seed, 4u)) {
        memset(&in->wram[WRAM_HDMA_CHANNEL_TABLE], 0, 49u);
    } else {
        for (uint32_t i = 0; i < 7u; i++) {
            in->wram[WRAM_HDMA_CHANNEL_TABLE + i * 7u] = (uint8_t)sweep_chance(seed, 2u);
        }
    }
    in->wram[WRAM_PALETTE_UPLOAD_FLAG] = (uint8_t)sweep_chance(seed, 2u);
    in->wram[WRAM_VRAM_CLEAR_MASK] = sweep_chance(seed, 2u) ? (uint8_t)(sweep_next(seed) & 0x3Fu) : 0u;
    random_vram_queue(in, seed);
    in->wram[WRAM_VRAM_INLINE_QUEUE_SIZE] = (uint8_t)random_data_queue(&in->wram[WRAM_VRAM_INLINE_QUEUE], 0x100u, seed);
    mmx_wram_w16(in, WRAM_VRAM_WRAM_QUEUE_SIZE, random_data_queue(&in->wram[WRAM_VRAM_WRAM_QUEUE], 0x800u, seed));
    in->wram[WRAM_VRAM_DMA_LOAD] = (uint8_t)sweep_next(seed);
    in->wram[WRAM_FRAME_COUNTER_TRUE] = (uint8_t)sweep_next(seed);
    in->wram[WRAM_GAME_RUN_FLAG] = sweep_chance(seed, 3u) ? 0xFFu : 0u;
    in->wram[WRAM_IRQ_PENDING] = sweep_chance(seed, 4u) ? 0xFFu : 0u;
    in->wram[WRAM_NMI_FRAME_MODE] = sweep_chance(seed, 2u) ? 2u : 0u;
    in->wram[WRAM_NMITIMEN_SHADOW] = sweep_chance(seed, 2u) ? 0xB1u : 0x81u;
    in->wram[WRAM_MENU_SPLIT_LAYERS] = sweep_chance(seed, 3u) ? (uint8_t)(1u + sweep_next(seed) % 0xFFu) : 0u;
    in->wram[0x1E08u] = (uint8_t)sweep_next(seed);
    in->wram[0x1F48u] = sweep_chance(seed, 4u) ? 1u : 0u;
    mmx_wram_w16(in, WRAM_OBJ_CAMERA_Y, (uint16_t)sweep_next(seed));
    mmx_wram_w16(in, WRAM_SPLIT_TOP, (uint16_t)(mmx_wram_r16(in, WRAM_OBJ_CAMERA_Y) + sweep_next(seed) % 0x180u - 0x20u));
    mmx_wram_w16(in, WRAM_SPLIT_BOTTOM, (uint16_t)(mmx_wram_r16(in, WRAM_OBJ_CAMERA_Y) + sweep_next(seed) % 0x180u - 0x20u));
    in->wram[WRAM_APU_QUEUE] = (uint8_t)sweep_next(seed);
    in->wram[WRAM_APU_QUEUE_WRITE] = sweep_chance(seed, 2u) ? 2u : 0u;
    video_pads[0] = sweep_chance(seed, 4u) ? (uint16_t)sweep_next(seed) : (uint16_t)(sweep_next(seed) & 0xFFF0u);
    video_pads[1] = sweep_chance(seed, 4u) ? (uint16_t)sweep_next(seed) : (uint16_t)(sweep_next(seed) & 0xFFF0u);
    in->sp = 0x02FFu;
    in->dp = (uint16_t)(sweep_next(seed) & 0x1FFFu);
    in->db = (uint8_t)sweep_next(seed);
    in->m8 = sweep_chance(seed, 2u) != 0u;
    in->x8 = sweep_chance(seed, 2u) != 0u;
    in->a = (uint16_t)sweep_next(seed);
    in->x = (uint16_t)(sweep_next(seed) & (in->x8 ? 0xFFu : 0xFFFFu));
    in->y = (uint16_t)(sweep_next(seed) & (in->x8 ? 0xFFu : 0xFFFFu));
    in->c = sweep_chance(seed, 2u) != 0u;
    in->z = sweep_chance(seed, 2u) != 0u;
    in->v = sweep_chance(seed, 2u) != 0u;
    in->n = sweep_chance(seed, 2u) != 0u;
}

static uint8_t sent_ports[4];

static uint8_t ready_apu_read(void *ctx, uint8_t port) {
    (void)ctx;
    return port == 2u ? 0x01u : 0x00u;
}

static void ready_apu_write(void *ctx, uint8_t port, uint8_t value) {
    (void)ctx;
    sent_ports[port] = value;
}

static const MmxApu ready_apu = { NULL, ready_apu_read, ready_apu_write };

static bool verify_interrupt(Snes *snes, const char *name, uint32_t addr, const MmxState *in, void (*fn)(MmxState *)) {
    static MmxState expected;
    static MmxState actual;
    begin_rom_routine(snes, in, addr, true);
    uint8_t flags = (uint8_t)((in->n << 7) | (in->v << 6) | (in->m8 << 5) | (in->x8 << 4) | 0x04u | (in->z << 1) | in->c);
    snes->ram[in->sp - 2u] = (uint8_t)(SENTINEL_PC + 1u);
    snes->ram[snes->cpu->sp--] = flags;
    if (!finish_rom_routine(snes, in, addr, true, &expected)) {
        return false;
    }
    actual = *in;
    actual.apu = &ready_apu;
    memcpy(sent_ports, booted_chip.apu.inPorts, sizeof(sent_ports));
    fn(&actual);
    if (memcmp(sent_ports, snes->apu->inPorts, sizeof(sent_ports)) != 0) {
        fprintf(stderr, "FAIL %s: sound ports differ\n", name);
        return false;
    }
    return compare_states(name, &expected, &actual, REG_ALL, in->sp);
}

static bool test_interrupts(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static MmxState in;
    uint32_t seed = 0x14A00001u;
    char name[64];
    bool ok = true;
    video_noise = true;
    video_interrupts = true;
    for (uint32_t i = 0; ok && i < 1500u; i++) {
        interrupt_state(&in, rom, rom_size, &seed);
        snprintf(name, sizeof(name), "nmi_handler %u", (unsigned)i);
        ok = verify_interrupt(snes, name, 0x008168u, &in, nmi_handler);
        if (ok && i % 4u == 0u) {
            in.wram[WRAM_IRQ_MODE] = (uint8_t)((i / 4u) % 5u * 2u);
            if (in.wram[WRAM_IRQ_MODE] == 8u) {
                in.wram[WRAM_IRQ_MODE] = 0x80u;
            }
            snprintf(name, sizeof(name), "irq_handler mode %02X", (unsigned)in.wram[WRAM_IRQ_MODE]);
            ok = verify_interrupt(snes, name, 0x0084A1u, &in, irq_handler);
        }
    }
    video_interrupts = false;
    video_noise = false;
    return ok;
}

static bool test_register_setup(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const RoutineEntry routines[] = {
        { "init_bg_registers", 0x0088ECu, init_bg_registers },
        { "screen_registers_reset", 0x00891Bu, screen_registers_reset },
        { "vram_write_solid_tiles", 0x008B90u, vram_write_solid_tiles },
        { "hdma_channels_clear", 0x008BCBu, hdma_channels_clear },
    };
    static MmxState in;
    uint32_t seed = 0x14A00002u;
    bool ok = true;
    video_noise = true;
    for (uint32_t i = 0; ok && i < 4u * 8u; i++) {
        interrupt_state(&in, rom, rom_size, &seed);
        in.dp = 0x0000u;
        in.db = 0x06u;
        in.m8 = true;
        in.x8 = true;
        in.x = (i / 4u) & 1u;
        in.y = 0x0000u;
        ok = verify_engine(snes, routines[i % 4u].name, routines[i % 4u].addr, false, &in, routines[i % 4u].fn, REG_DP | REG_DB);
    }
    video_noise = false;
    return ok;
}

static bool stop_waiting(void *ctx, MmxState *s) {
    (void)ctx;
    (void)s;
    return false;
}

static bool verify_restart(Snes *snes, const char *name, uint32_t addr, const MmxState *in, void (*fn)(MmxState *)) {
    static MmxState expected;
    static MmxState actual;
    MmxTaskHost host = { NULL, NULL, NULL, NULL, stop_waiting };
    begin_rom_routine(snes, in, addr, true);
    uint32_t steps = 0;
    while (snes->cpu->pc != ROM_TASK_IDLE && steps < MAX_STEPS) {
        cpu_runOpcode(snes->cpu);
        hold_in_vblank(snes);
        steps++;
    }
    end_rom_routine(snes, in, &expected);
    actual = *in;
    actual.tasks = &host;
    fn(&actual);
    if (steps == MAX_STEPS || expected.sp != actual.sp) {
        fprintf(stderr, "FAIL %s: %u steps, SP expected=$%04X actual=$%04X\n", name, (unsigned)steps, (unsigned)expected.sp, (unsigned)actual.sp);
        return false;
    }
    return compare_states(name, &expected, &actual, REG_DP | REG_DB, 0x02FFu);
}

static bool test_reset(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static MmxState in;
    uint32_t seed = 0x14A00003u;
    bool ok = true;
    video_noise = true;
    for (uint32_t i = 0; ok && i < 4u; i++) {
        init_state(&in, rom, rom_size);
        noise_words(in.wram, 0u, MMX_WRAM_SIZE, &seed);
        in.db = 0x00u;
        in.sp = 0x02FFu;
        ok = verify_restart(snes, "reset_init", 0x808007u, &in, reset_init) &&
            verify_restart(snes, "game_restart", 0x808016u, &in, game_restart);
    }
    video_noise = false;
    return ok;
}
