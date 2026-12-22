#include "mmx_scene.h"

static void scene_world(uint8_t *wram, uint32_t *seed) {
    loading_world(wram, seed);
    for (uint32_t pad = WRAM_PAD1_HELD; pad < WRAM_PAD1_HELD + 6u; pad++) {
        wram[pad] = 0u;
    }
    if (sweep_chance(seed, 6000u)) {
        wram[WRAM_PAD1_HELD_HI] = 0x10u;
    }
    wram[SCENE_GFX_TASK] = sweep_chance(seed, 2u) ? 0x03u : 0x00u;
    wram[SCENE_VRAM_TASK] = sweep_chance(seed, 2u) ? 0x03u : 0x00u;
    wram[SCENE_TEXT_TASK] = sweep_chance(seed, 4u) ? 0x00u : 0x03u;
    wram[WRAM_FRAME_COUNTER_LOADING] = (uint8_t)sweep_next(seed);
    if (sweep_chance(seed, 12u)) {
        wram[0x1F3Cu] = (uint8_t)(sweep_next(seed) % 15u);
    }
}

static bool test_scenes(Snes *snes, const uint8_t *rom, size_t rom_size) {
    static const struct {
        RoutineEntry routine;
        unsigned pauses;
        unsigned at_least;
    } scenes[] = {
        { { "final_stage_clear_scene", 0x00A028u, final_stage_clear_scene }, 0u, 1000u },
        { { "ending_loop", 0x00A50Au, ending_loop }, 600u, 600u },
        { { "opening_scene_run", 0x00A638u, opening_scene_run }, 0u, 200u },
        { { "weapon_get_scene", 0x00AB9Au, weapon_get_scene }, 0u, 400u },
    };
    static MmxState in;
    static TaskRun run;
    char name[64];
    uint32_t seed = 0x5CE4E001u;
    unsigned longest[4] = { 0u };
    bool ok = true;
    video_noise = true;
    for (uint32_t i = 0; ok && i < 44u; i++) {
        uint32_t scene = i % 4u;
        const RoutineEntry *routine = &scenes[scene].routine;
        task_state(&in, rom, rom_size, 0x00u, &seed);
        random_progress(&in, &seed);
        mmx_wram_w16(&in, WRAM_PRNG, (uint16_t)(sweep_next(&seed) | 1u));
        in.wram[WRAM_LEVEL_ID] = (uint8_t)(1u + (i / 4u) % 8u);
        in.db = 0x06u;
        in.dp = 0x0000u;
        in.m8 = true;
        in.x8 = true;
        snprintf(name, sizeof(name), "%s %u", routine->name, (unsigned)(i / 4u));
        pause_limit = scenes[scene].pauses;
        ok = verify_task(snes, name, routine->addr, false, &in, routine->fn, scene_world, seed, REG_DP | REG_DB, &run);
        pause_limit = 0u;
        seed += 0x9E3779B9u;
        longest[scene] = run.pauses > longest[scene] ? run.pauses : longest[scene];
    }
    video_noise = false;
    for (uint32_t scene = 0; ok && scene < 4u; scene++) {
        if (longest[scene] < scenes[scene].at_least) {
            fprintf(stderr, "FAIL %s: longest run was %u pauses\n", scenes[scene].routine.name, longest[scene]);
            ok = false;
        }
    }
    return ok;
}
