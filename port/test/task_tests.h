#include <setjmp.h>

#define ROM_TASK_SWITCHED 0x80B9u
#define ROM_TASK_RESTARTED 0x8099u
#define ROM_TASK_WAITING 0x80A1u
#define ROM_TASK_START 0x80DAu
#define ROM_TASK_RESUME 0x80E9u

typedef void (*TaskWorld)(uint8_t *wram, uint32_t *seed);

typedef struct {
    Snes *snes;
    const char *name;
    TaskWorld world;
    uint32_t seed;
    unsigned pauses;
    unsigned restarts;
    bool ok;
    jmp_buf exit;
} TaskRun;

static unsigned pause_limit;

static uint16_t task_stack_top(uint8_t slot) {
    return (uint16_t)(0x013Fu + (slot << 2));
}

static bool run_rom_until_pause(Snes *snes) {
    Cpu *cpu = snes->cpu;
    for (uint32_t steps = 0; steps < MAX_STEPS; steps++) {
        if ((cpu->k & 0x7Fu) == 0u && (cpu->pc == ROM_TASK_SWITCHED || cpu->pc == ROM_TASK_RESTARTED)) {
            return true;
        }
        if (cpu->pc == SENTINEL_PC + 1u) {
            return false;
        }
        cpu_runOpcode(cpu);
        hold_in_vblank(snes);
    }
    return false;
}

static bool compare_task_memory(const char *name, const uint8_t *expected, const uint8_t *actual) {
    bool same_above_stack = memcmp(&expected[0x0300u], &actual[0x0300u], MMX_WRAM_SIZE - 0x0300u) == 0;
    uint32_t end = same_above_stack ? 0x0100u : MMX_WRAM_SIZE;
    for (uint32_t i = 0; i < end; i++) {
        bool stack = i >= 0x0100u && i < 0x0300u;
        bool saved_sp = i >= 0x0030u && i < 0x00A0u && ((i & 0x0Fu) == 4u || (i & 0x0Fu) == 5u);
        if (!stack && !saved_sp && i != 0x000Fu && expected[i] != actual[i]) {
            fprintf(stderr, "FAIL %s: WRAM[$%05X] expected=$%02X actual=$%02X\n",
                    name, (unsigned)i, (unsigned)expected[i], (unsigned)actual[i]);
            return false;
        }
    }
    return compare_video(name);
}

static void lockstep_pause(void *ctx, MmxState *s) {
    TaskRun *run = (TaskRun *)ctx;
    Cpu *cpu = run->snes->cpu;
    char name[96];
    snprintf(name, sizeof(name), "%s pause %u", run->name, run->pauses);
    if (!run_rom_until_pause(run->snes)) {
        fprintf(stderr, "FAIL %s: the ROM did not pause\n", name);
        run->ok = false;
        longjmp(run->exit, 1);
    }
    bool restarted = cpu->pc == ROM_TASK_RESTARTED;
    uint8_t slot = s->wram[s->dp + 0x00A0u];
    uint32_t state = s->dp + 0x0030u + slot;
    memcpy(&s->wram[state + 4u], &run->snes->ram[state + 4u], 2u);
    run->ok = compare_task_memory(name, run->snes->ram, s->wram);
    if (run->ok && (cpu->db != s->db || cpu->dp != s->dp || restarted != s->frame_restart)) {
        fprintf(stderr, "FAIL %s: expected db=%02X dp=%04X restart=%d actual db=%02X dp=%04X restart=%d\n", name,
                (unsigned)cpu->db, (unsigned)cpu->dp, restarted, (unsigned)s->db, (unsigned)s->dp, s->frame_restart);
        run->ok = false;
    }
    run->pauses++;
    run->restarts += restarted ? 1u : 0u;
    if (!run->ok || s->wram[state] == 0u || run->pauses == pause_limit) {
        longjmp(run->exit, 1);
    }
    uint32_t seed = run->seed;
    run->world(run->snes->ram, &seed);
    run->world(s->wram, &run->seed);
    run->snes->ram[state] = 0x03u;
    s->wram[state] = 0x03u;
    s->frame_restart = false;
    cpu->pc = ROM_TASK_RESUME;
    cpu->mf = true;
    cpu->xf = true;
    cpu->x = slot;
}

static bool verify_task(Snes *snes, const char *name, uint32_t addr, bool is_long, const MmxState *in, void (*fn)(MmxState *), TaskWorld world, uint32_t seed, unsigned reg_mask, TaskRun *run) {
    static MmxState expected;
    static MmxState actual;
    static MmxState start;
    start = *in;
    start.sp = task_stack_top(start.wram[0x00A0u]);
    start.wram[0x0030u + start.wram[0x00A0u]] = 0x03u;
    run->snes = snes;
    run->name = name;
    run->world = world;
    run->seed = seed;
    run->pauses = 0u;
    run->restarts = 0u;
    run->ok = true;
    MmxTaskHost host = { run, NULL, NULL, lockstep_pause, NULL };
    start.tasks = &host;
    actual = start;
    begin_rom_routine(snes, &start, addr, is_long);
    if (setjmp(run->exit) != 0) {
        return run->ok;
    }
    fn(&actual);
    if (run_rom_until_pause(snes) || snes->cpu->pc != SENTINEL_PC + 1u) {
        fprintf(stderr, "FAIL %s: the ROM did not return after %u pauses\n", name, run->pauses);
        return false;
    }
    end_rom_routine(snes, &start, &expected);
    if (!compare_task_memory(name, expected.wram, actual.wram)) {
        return false;
    }
    memcpy(actual.wram, expected.wram, MMX_WRAM_SIZE);
    return compare_states(name, &expected, &actual, reg_mask, start.sp);
}

static void task_state(MmxState *in, const uint8_t *rom, size_t rom_size, uint8_t slot, uint32_t *seed) {
    init_state(in, rom, rom_size);
    in->db = 0x86u;
    in->wram[0x00A0u] = slot;
    in->x = sweep_next(seed) & 0xFFu;
    in->y = sweep_next(seed) & 0xFFu;
    in->a = (uint16_t)sweep_next(seed);
}

static void task_world(uint8_t *wram, uint32_t *seed) {
    wram[WRAM_VRAM_QUEUE_SIZE] = sweep_chance(seed, 4u) ? (uint8_t)(sweep_next(seed) & 0xF8u) : 0u;
    wram[WRAM_VRAM_INLINE_QUEUE_SIZE] = sweep_chance(seed, 4u) ? (uint8_t)sweep_next(seed) : 0u;
    wram[WRAM_VRAM_DMA_LOAD] = sweep_chance(seed, 3u) ? (uint8_t)sweep_next(seed) : 0u;
    wram[WRAM_FRAME_COUNTER_EFFECTIVE] = (uint8_t)sweep_next(seed);
    wram[WRAM_PLAYER_PAD_DATA] = sweep_chance(seed, 3u) ? (uint8_t)sweep_next(seed) : 0u;
    wram[WRAM_PLAYER_PAD_DATA + 1u] = sweep_chance(seed, 3u) ? (uint8_t)sweep_next(seed) : 0u;
    wram[WRAM_GAME_RUN_FLAG] = sweep_chance(seed, 2u) ? 0xFFu : 0u;
}

static void loading_world(uint8_t *wram, uint32_t *seed) {
    static const uint8_t text_sizes[] = { 0x00u, 0x06u, 0x0Cu, 0x18u, 0x44u, 0x50u };
    task_world(wram, seed);
    wram[WRAM_VRAM_INLINE_QUEUE_SIZE] = sweep_chance(seed, 4u) ? text_sizes[sweep_next(seed) % 6u] : 0u;
    if (sweep_chance(seed, 2u)) {
        wram[WRAM_DECOMPRESS_BUSY] = 0u;
        wram[WRAM_DECOMPRESS_BUSY + 1u] = 0u;
        uint32_t set = wram[WRAM_DECOMPRESS_SET];
        wram[WRAM_GFX_SET_DEST + set * 2u] = (uint8_t)(sweep_next(seed) & 0xE0u);
        wram[WRAM_GFX_SET_DEST + set * 2u + 1u] = (uint8_t)(sweep_next(seed) & 0x7Fu);
    } else {
        wram[WRAM_DECOMPRESS_BUSY] = sweep_chance(seed, 2u) ? 1u : 0u;
        wram[WRAM_DECOMPRESS_BUSY + 1u] = 1u;
    }
}

static bool test_task_primitives(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const RoutineEntry routines[] = {
        { "task_yield", 0x008100u, task_yield },
        { "task_sleep", 0x00810Cu, task_sleep },
        { "task_yield_if_frame_over", 0x008121u, task_yield_if_frame_over },
        { "task_exit", 0x0080F8u, task_exit },
        { "vram_dma_load_wait", 0x00E9C2u, vram_dma_load_wait },
    };
    static MmxState in;
    static TaskRun run;
    uint32_t seed = 0x7A5C0001u;
    for (uint32_t i = 0; i < 400u; i++) {
        const RoutineEntry *r = &routines[i % 5u];
        task_state(&in, rom, rom_size, (uint8_t)((sweep_next(&seed) % 7u) << 4), &seed);
        in.wram[WRAM_GAME_RUN_FLAG] = sweep_chance(&seed, 2u) ? 0xFFu : 0u;
        in.wram[WRAM_VRAM_DMA_LOAD] = (uint8_t)sweep_next(&seed);
        in.m8 = i % 5u == 4u || sweep_chance(&seed, 2u);
        in.x8 = sweep_chance(&seed, 2u);
        in.c = sweep_chance(&seed, 2u);
        in.v = sweep_chance(&seed, 2u);
        unsigned mask = REG_X | REG_Y | REG_DP | REG_DB | (i % 5u < 3u ? REG_FLAGS : 0u);
        if (!verify_task(snes, r->name, r->addr, false, &in, r->fn, task_world, seed, mask, &run)) {
            return false;
        }
    }
    return true;
}

static bool test_fades(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const RoutineEntry routines[] = {
        { "fade_in", 0x008973u, fade_in },
        { "fade_in_steps", 0x008979u, fade_in_steps },
        { "fade_out", 0x008995u, fade_out },
        { "fade_out_steps", 0x00899Bu, fade_out_steps },
        { "fade_in_task", 0x0089C9u, fade_in_task },
        { "fade_out_task", 0x0089DBu, fade_out_task },
        { "fade_in_task_start", 0x0089BDu, fade_in_task_start },
        { "fade_out_task_start", 0x0089CFu, fade_out_task_start },
        { "screen_clear_and_yield", 0x008A45u, screen_clear_and_yield },
    };
    static MmxState in;
    static TaskRun run;
    uint32_t seed = 0xFADE0001u;
    for (uint32_t bright = 0; bright < 0x100u; bright++) {
        for (uint32_t i = 0; i < sizeof(routines) / sizeof(routines[0]); i++) {
            task_state(&in, rom, rom_size, 0x40u, &seed);
            in.wram[WRAM_SCREEN_BRIGHTNESS] = (uint8_t)bright;
            in.wram[WRAM_VRAM_CLEAR_MASK] = (uint8_t)sweep_next(&seed);
            in.y = (uint16_t)(1u + sweep_next(&seed) % 3u);
            if (!verify_task(snes, routines[i].name, routines[i].addr, false, &in, routines[i].fn, task_world, seed, REG_X | REG_Y | REG_DP | REG_DB, &run)) {
                return false;
            }
        }
    }
    return true;
}

static bool test_screen_queues(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static MmxState in;
    uint32_t seed = 0x0A3C0001u;
    for (uint32_t i = 0; i < 600u; i++) {
        task_state(&in, rom, rom_size, 0x00u, &seed);
        in.wram[WRAM_VRAM_QUEUE_SIZE] = (uint8_t)(sweep_next(&seed) & 0xF8u);
        in.wram[WRAM_VRAM_INLINE_QUEUE_SIZE] = (uint8_t)sweep_next(&seed);
        in.wram[WRAM_VRAM_CLEAR_MASK] = (uint8_t)sweep_next(&seed);
        for (uint32_t k = 0; k < 0x220u; k++) {
            in.wram[WRAM_OAM_BUFFER + k] = (uint8_t)sweep_next(&seed);
        }
        for (uint32_t k = 0; k < 0x410u; k++) {
            in.wram[WRAM_GFX_SET_DEST + k] = (uint8_t)sweep_next(&seed);
        }
        if (!verify_engine(snes, "oam_clear", 0x008A4Fu, false, &in, oam_clear, REG_X | REG_DP | REG_DB) ||
            !verify_engine(snes, "bg2_tilemap_clear_request", 0x008A71u, false, &in, bg2_tilemap_clear_request, REG_X | REG_Y) ||
            !verify_engine(snes, "gfx_set_tables_clear", 0x00B117u, false, &in, gfx_set_tables_clear, REG_DP | REG_DB) ||
            !verify_engine(snes, "decompress_task_start", 0x00B23Cu, false, &in, decompress_task_start, REG_X | REG_Y | REG_DP | REG_DB) ||
            !verify_engine(snes, "gfx_list_load_task_start", 0x00B374u, false, &in, gfx_list_load_task_start, REG_X | REG_Y | REG_DP | REG_DB) ||
            !verify_engine(snes, "gfx_list_load_task_start_long", 0x00B370u, true, &in, gfx_list_load_task_start_long, REG_X | REG_Y | REG_DP | REG_DB)) {
            return false;
        }
        in.a = (uint16_t)((i % 68u == 15u ? 0u : i % 68u) | (sweep_chance(&seed, 2u) ? 0x80u : 0u));
        if (!verify_engine(snes, "text_print", 0x0089E1u, false, &in, text_print, REG_X | REG_DP | REG_DB)) {
            return false;
        }
        in.y = (uint16_t)((i % 32u) * 2u);
        in.dp = 0x0E68u;
        if (!verify_engine(snes, "vram_tilemap_rect_queue_long", 0x008BE4u, true, &in, vram_tilemap_rect_queue_long, REG_X | REG_Y | REG_DP | REG_DB)) {
            return false;
        }
    }
    return true;
}

static bool test_gfx_loads(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static MmxState in;
    static TaskRun run;
    uint32_t seed = 0x6F8C0001u;
    unsigned mask = REG_X | REG_Y | REG_DP | REG_DB;
    unsigned decompress_restarts = 0u;
    for (uint32_t set = 0; set < 169u; set++) {
        for (uint32_t i = 0; i < 6u; i++) {
            task_state(&in, rom, rom_size, 0x10u, &seed);
            loading_world(in.wram, &seed);
            in.wram[WRAM_DECOMPRESS_SET] = (uint8_t)set;
            mmx_wram_w16(&in, WRAM_GFX_SET_DEST + set * 2u, (uint16_t)(sweep_next(&seed) & 0x7FE0u));
            mmx_wram_w16(&in, 0x0048u, (uint16_t)sweep_next(&seed));
            in.x8 = false;
            in.dp = 0x0000u;
            if (!verify_task(snes, "gfx_set_queue_vram", 0x00B15Bu, false, &in, gfx_set_queue_vram, loading_world, seed, mask, &run)) {
                return false;
            }
        }
        uint32_t entry = 0x376F7u + set * 5u;
        uint32_t size = (uint32_t)rom[entry] | ((uint32_t)rom[entry + 1u] << 8);
        task_state(&in, rom, rom_size, 0x60u, &seed);
        in.wram[WRAM_DECOMPRESS_SET] = (uint8_t)set;
        in.wram[WRAM_DECOMPRESS_BUSY] = 1u;
        in.c = true;
        uint32_t room = size < 0x7FF0u ? 0x7FF0u - size : 1u;
        mmx_wram_w16(&in, WRAM_DECOMPRESS_DEST, (uint16_t)(sweep_next(&seed) % room & 0xFFF8u));
        in.wram[WRAM_GAME_RUN_FLAG] = 0xFFu;
        if (!verify_task(snes, "decompress_task", 0x00B25Bu, false, &in, decompress_task, task_world, seed, mask, &run)) {
            return false;
        }
        decompress_restarts += run.restarts;
    }
    if (decompress_restarts == 0u) {
        fprintf(stderr, "FAIL decompress_task: never gave way to a new frame\n");
        return false;
    }
    for (uint32_t i = 0; i < 60u * 6u; i++) {
        task_state(&in, rom, rom_size, 0x10u, &seed);
        loading_world(in.wram, &seed);
        in.y = (uint16_t)((i % 60u) * 2u);
        in.wram[0x00F1u] = (uint8_t)in.y;
        if (!verify_task(snes, "gfx_list_load_inline", 0x00B2EBu, false, &in, gfx_list_load_inline, loading_world, seed, mask, &run) ||
            !verify_task(snes, "gfx_list_load_task", 0x00B38Du, false, &in, gfx_list_load_task, loading_world, seed, mask, &run)) {
            return false;
        }
    }
    for (uint32_t level = 0; level < 36u; level++) {
        for (uint32_t part = 0; part < 4u; part++) {
            task_state(&in, rom, rom_size, 0x10u, &seed);
            in.wram[WRAM_LEVEL_ID] = (uint8_t)level;
            in.wram[WRAM_STAGE_GFX_VARIANT] = (uint8_t)part;
            uint32_t list = (uint32_t)rom[0x32CEEu + level * 2u] | ((uint32_t)rom[0x32CEFu + level * 2u] << 8);
            if (list + part * 2u < 0x014Eu &&
                !verify_task(snes, "stage_gfx_load_task", 0x00B091u, false, &in, stage_gfx_load_task, loading_world, seed, mask, &run)) {
                return false;
            }
            in.wram[0x00A0u] = 0x20u;
            in.wram[0x1F09u] = (uint8_t)(level % 13u >= 9u ? 0u : part % 2u);
            in.wram[WRAM_LEVEL_ID] = (uint8_t)(level % 13u);
            if (!verify_task(snes, "stage_vram_upload_task", 0x00B436u, false, &in, stage_vram_upload_task, loading_world, seed, mask, &run)) {
                return false;
            }
        }
    }
    return true;
}

static bool test_draw_screens(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const EnemyRun scene = { .type = 0x01u, .dp = 0x0E68u };
    static MmxState in;
    static TaskRun run;
    uint32_t seed = 0xB6D70001u;
    for (uint32_t i = 0; i < 120u; i++) {
        run_setup(&in, rom, rom_size, &scene, &seed);
        randomize_camera(&in, &seed);
        in.dp = 0x0000u;
        in.db = 0x06u;
        in.m8 = sweep_chance(&seed, 2u);
        in.x8 = sweep_chance(&seed, 2u);
        in.wram[0x00A0u] = 0x00u;
        if (!verify_task(snes, "bg1_draw_screen", 0x00B56Eu, false, &in, bg1_draw_screen, task_world, seed, REG_DP | REG_DB, &run) ||
            !verify_task(snes, "bg2_draw_screen", 0x00B577u, false, &in, bg2_draw_screen, task_world, seed, REG_DP | REG_DB, &run)) {
            return false;
        }
        if (run.pauses != 7u) {
            fprintf(stderr, "FAIL bg2_draw_screen: %u pauses\n", run.pauses);
            return false;
        }
    }
    return true;
}

static bool test_text_double_tiles(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const uint8_t script[] = { 0x84u, 0x12u, 0x41u, 0x85u, 0x34u, 0x42u, 0x82u };
    static MmxState in;
    static TaskRun run;
    uint8_t *patched = (uint8_t *)malloc(rom_size);
    if (!patched) {
        return false;
    }
    memcpy(patched, rom, rom_size);
    memcpy(&patched[0x24B5Bu], script, sizeof(script));
    uint8_t *saved = snes->cart->rom;
    snes->cart->rom = patched;
    uint32_t seed = 0x84850001u;
    bool ok = true;
    for (uint32_t i = 0; i < 32u && ok; i++) {
        task_state(&in, patched, rom_size, 0x30u, &seed);
        in.wram[0x1F32u] = (uint8_t)(0x02u | (sweep_chance(&seed, 2u) ? 0x40u : 0u));
        in.wram[0x1F33u] = 0x01u;
        ok = verify_task(snes, "text_box_task double tiles", 0x00E6B1u, false, &in, text_box_task, task_world, seed, REG_DP | REG_DB, &run);
    }
    snes->cart->rom = saved;
    free(patched);
    return ok;
}

static bool test_text_boxes(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static MmxState in;
    static TaskRun run;
    uint32_t seed = 0x7E870001u;
    for (uint32_t i = 0; i < 35u * 8u; i++) {
        task_state(&in, rom, rom_size, 0x30u, &seed);
        task_world(in.wram, &seed);
        in.wram[0x1F32u] = (uint8_t)((i % 35u) | (sweep_chance(&seed, 2u) ? 0x40u : 0u));
        in.wram[0x1F33u] = (uint8_t)(sweep_chance(&seed, 3u) ? 0x80u : 1u + sweep_next(&seed) % 4u);
        in.wram[0x1F34u] = (uint8_t)(1u + sweep_next(&seed) % 4u);
        in.wram[0x1F35u] = (uint8_t)sweep_chance(&seed, 2u);
        in.wram[0x1F37u] = (uint8_t)sweep_chance(&seed, 2u);
        in.wram[WRAM_ENDING_FLAG] = (uint8_t)sweep_chance(&seed, 3u);
        mmx_wram_w16(&in, WRAM_PRNG, (uint16_t)sweep_next(&seed));
        char name[64];
        snprintf(name, sizeof(name), "text_box_task message %u", (unsigned)(i % 35u));
        if (!verify_task(snes, name, 0x00E6B1u, false, &in, text_box_task, task_world, seed, REG_DP | REG_DB, &run)) {
            return false;
        }
        if (run.pauses < 3u) {
            fprintf(stderr, "FAIL %s: only %u pauses\n", name, run.pauses);
            return false;
        }
    }
    return test_text_double_tiles(snes, rom, rom_size);
}

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define ROM_TASK_STARTING 0x80E6u
#define ROM_TASK_RESUMING 0x80F4u

typedef struct {
    Snes *snes;
    MmxState *state;
    void *scheduler;
    void *tasks[7];
    uint32_t seed;
    unsigned frames;
    unsigned starts[7];
    unsigned resumes[7];
    unsigned restarts;
    bool spawn;
    bool ok;
} FiberHost;

static bool scheduler_sync(FiberHost *host, uint16_t pc, uint8_t slot) {
    Cpu *cpu = host->snes->cpu;
    char name[64];
    if (!host->ok) {
        return false;
    }
    for (uint32_t steps = 0;; steps++) {
        cpu_runOpcode(cpu);
        hold_in_vblank(host->snes);
        if ((cpu->k & 0x7Fu) == 0u && (cpu->pc == ROM_TASK_STARTING || cpu->pc == ROM_TASK_RESUMING ||
            (cpu->pc == ROM_TASK_WAITING && host->snes->ram[WRAM_GAME_RUN_FLAG] == 0u))) {
            break;
        }
        if (steps >= MAX_STEPS) {
            fprintf(stderr, "FAIL task_scheduler: the ROM stopped at $%02X:%04X\n", (unsigned)cpu->k, (unsigned)cpu->pc);
            host->ok = false;
            return false;
        }
    }
    snprintf(name, sizeof(name), "task_scheduler frames left %u", host->frames);
    if (cpu->pc != pc || (pc != ROM_TASK_WAITING && host->snes->ram[host->state->dp + 0x00A0u] != slot)) {
        fprintf(stderr, "FAIL %s: expected $%04X slot %02X actual $%04X slot %02X\n", name,
                (unsigned)cpu->pc, (unsigned)host->snes->ram[host->state->dp + 0x00A0u], (unsigned)pc, (unsigned)slot);
        host->ok = false;
        return false;
    }
    for (uint32_t saved_sp = host->state->dp + 0x0034u; saved_sp < host->state->dp + 0x00A0u; saved_sp += 0x10u) {
        memcpy(&host->state->wram[saved_sp], &host->snes->ram[saved_sp], 2u);
    }
    host->ok = compare_task_memory(name, host->snes->ram, host->state->wram);
    if (host->ok && (cpu->db != host->state->db || cpu->dp != host->state->dp)) {
        fprintf(stderr, "FAIL %s: DB expected=$%02X actual=$%02X\n", name, (unsigned)cpu->db, (unsigned)host->state->db);
        host->ok = false;
    }
    return host->ok;
}

static void frame_ends_early(FiberHost *host, uint8_t slot) {
    if (slot == 0x60u && sweep_chance(&host->seed, 2u)) {
        host->snes->ram[WRAM_GAME_RUN_FLAG] = 0xFFu;
        host->state->wram[WRAM_GAME_RUN_FLAG] = 0xFFu;
    }
}

static void __stdcall fiber_entry(void *param) {
    FiberHost *host = (FiberHost *)param;
    if (!task_run(host->state)) {
        fprintf(stderr, "FAIL task_scheduler: no C task for this start address\n");
        host->ok = false;
    }
    for (;;) {
        SwitchToFiber(host->scheduler);
    }
}

static void fiber_start(void *ctx, MmxState *s, uint8_t slot) {
    FiberHost *host = (FiberHost *)ctx;
    (void)s;
    if (!scheduler_sync(host, ROM_TASK_STARTING, slot)) {
        return;
    }
    frame_ends_early(host, slot);
    void **task = &host->tasks[slot >> 4];
    if (*task) {
        DeleteFiber(*task);
    }
    host->starts[slot >> 4]++;
    *task = CreateFiber(0, fiber_entry, host);
    SwitchToFiber(*task);
}

static void fiber_resume(void *ctx, MmxState *s, uint8_t slot) {
    FiberHost *host = (FiberHost *)ctx;
    (void)s;
    if (!scheduler_sync(host, ROM_TASK_RESUMING, slot)) {
        return;
    }
    frame_ends_early(host, slot);
    host->resumes[slot >> 4]++;
    SwitchToFiber(host->tasks[slot >> 4]);
}

static void fiber_pause(void *ctx, MmxState *s) {
    FiberHost *host = (FiberHost *)ctx;
    host->restarts += s->frame_restart ? 1u : 0u;
    SwitchToFiber(host->scheduler);
}

static void start_task_in(uint8_t *wram, uint8_t slot, uint16_t addr) {
    wram[0x30u + slot] = 0x01u;
    wram[0x31u + slot] = 0x01u;
    wram[0x32u + slot] = (uint8_t)addr;
    wram[0x33u + slot] = (uint8_t)(addr >> 8);
}

static void end_frame(uint8_t *wram, uint32_t *seed, bool spawn) {
    static const uint16_t fades[] = { 0x89C9u, 0x89DBu };
    wram[WRAM_VRAM_QUEUE_SIZE] = 0u;
    wram[WRAM_VRAM_INLINE_QUEUE_SIZE] = 0u;
    wram[WRAM_VRAM_DMA_LOAD] = 0u;
    wram[WRAM_FRAME_COUNTER_EFFECTIVE]++;
    wram[WRAM_PLAYER_PAD_DATA] = sweep_chance(seed, 8u) ? (uint8_t)sweep_next(seed) : 0u;
    wram[WRAM_GAME_RUN_FLAG] = 0xFFu;
    if (!spawn) {
        return;
    }
    if (wram[0x40u] == 0u && sweep_chance(seed, 8u)) {
        bool list = sweep_chance(seed, 3u);
        wram[WRAM_LEVEL_ID] = (uint8_t)(sweep_next(seed) % 13u);
        wram[WRAM_STAGE_GFX_VARIANT] = 0u;
        wram[0x00F1u] = (uint8_t)((sweep_next(seed) % 60u) * 2u);
        start_task_in(wram, 0x10u, list ? 0xB38Du : 0xB091u);
    }
    if (wram[0x50u] == 0u && sweep_chance(seed, 8u)) {
        start_task_in(wram, 0x20u, 0xB436u);
    }
    if (wram[0x60u] == 0u && sweep_chance(seed, 8u)) {
        wram[0x1F32u] = (uint8_t)(sweep_next(seed) % 35u);
        start_task_in(wram, 0x30u, 0xE6B1u);
    }
    if (wram[0x70u] == 0u && sweep_chance(seed, 8u)) {
        start_task_in(wram, 0x40u, fades[sweep_next(seed) % 2u]);
    }
    if (sweep_chance(seed, 200u)) {
        uint32_t slot = 0x10u * (2u + sweep_next(seed) % 3u);
        wram[0x30u + slot] = 0u;
        wram[0x31u + slot] = 0u;
    }
}

static bool fiber_wait_frame(void *ctx, MmxState *s) {
    FiberHost *host = (FiberHost *)ctx;
    if (!scheduler_sync(host, ROM_TASK_WAITING, 0u) || host->frames == 0u) {
        return false;
    }
    host->frames--;
    uint32_t seed = host->seed;
    end_frame(host->snes->ram, &seed, host->spawn);
    end_frame(s->wram, &host->seed, host->spawn);
    return true;
}

static bool run_scheduler(Snes *snes, MmxState *state, FiberHost *host) {
    MmxTaskHost tasks = { host, fiber_start, fiber_resume, fiber_pause, fiber_wait_frame };
    state->tasks = &tasks;
    host->snes = snes;
    host->state = state;
    host->seed = 0x5C4ED001u;
    host->ok = true;
    begin_rom_routine(snes, state, 0x008099u, false);
    host->scheduler = ConvertThreadToFiber(NULL);
    task_scheduler(state);
    for (uint32_t slot = 0; slot < 7u; slot++) {
        if (host->tasks[slot]) {
            DeleteFiber(host->tasks[slot]);
        }
    }
    ConvertFiberToThread();
    if (host->ok && host->frames != 0u) {
        fprintf(stderr, "FAIL task_scheduler: stopped with %u frames left\n", host->frames);
        host->ok = false;
    }
    return host->ok;
}

static void scheduler_state(MmxState *state, const uint8_t *rom, size_t rom_size, uint16_t dp) {
    init_state(state, rom, rom_size);
    state->dp = dp;
    state->db = 0x06u;
    state->sp = 0x02FFu;
    state->wram[0x1F33u] = 0x01u;
    state->wram[0x1F34u] = 0x02u;
    for (uint32_t slot = 0; slot < 7u; slot++) {
        mmx_wram_w16(state, state->dp + 0x36u + slot * 0x10u, (uint16_t)(0x013Fu + slot * 0x40u));
    }
}

static bool test_task_scheduler(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static MmxState state;
    static FiberHost host;
    memset(&host, 0, sizeof(host));
    scheduler_state(&state, rom, rom_size, 0x0000u);
    host.frames = 4000u;
    host.spawn = true;
    bool ok = run_scheduler(snes, &state, &host);
    for (uint32_t slot = 1; slot < 7u && ok; slot++) {
        if (slot != 5u && (host.starts[slot] < 2u || host.resumes[slot] < 2u)) {
            fprintf(stderr, "FAIL task_scheduler: slot %u ran %u starts, %u resumes\n", (unsigned)slot, host.starts[slot], host.resumes[slot]);
            ok = false;
        }
    }
    if (ok && host.restarts == 0u) {
        fprintf(stderr, "FAIL task_scheduler: slot 6 never gave way to a new frame\n");
        ok = false;
    }
    if (!ok) {
        return false;
    }
    memset(&host, 0, sizeof(host));
    scheduler_state(&state, rom, rom_size, 0x0000u);
    start_task_in(state.wram, 0x50u, 0xB25Bu);
    start_task_in(state.wram, 0x40u, 0x89C9u);
    host.frames = 40u;
    ok = run_scheduler(snes, &state, &host);
    if (ok && (host.restarts == 0u || host.starts[5] != 1u)) {
        fprintf(stderr, "FAIL task_scheduler: slot 5 never restarted the frame\n");
        ok = false;
    }
    if (!ok) {
        return false;
    }
    memset(&host, 0, sizeof(host));
    scheduler_state(&state, rom, rom_size, 0x1E48u);
    start_task_in(&state.wram[0x1E48u], 0x40u, 0x0000u);
    mmx_wram_w16(&state, WRAM_TASK_START_ADDR + 0x40u, 0x89C9u);
    host.frames = 40u;
    ok = run_scheduler(snes, &state, &host);
    if (ok && (host.starts[4] != 1u || host.resumes[4] < 2u)) {
        fprintf(stderr, "FAIL task_scheduler: the slot at another direct page did not run\n");
        ok = false;
    }
    return ok;
}
#endif
