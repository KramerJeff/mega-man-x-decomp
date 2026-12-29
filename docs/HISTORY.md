# History

One entry per phase, in date order. Every phase ended with `python tools/check_build.py` printing `MATCH`. Open work is in `ISSUES.md`. The current numbers are in the README and in `COVERAGE.md`.

## Phase 1: foundation tools (2026-12-12)

- Built the ROM loader, LoROM address math, the 65816 decoder, the tracer, the emitter, `check_build`, the symbol files, `import_cdl`, `rename_symbols` and `progress`.
- First trace, from the five vectors with no hints: 228 instructions, 477 code bytes, 29 labels, 2 indirect stops, 0 conflicts. The vectors point at `JML` stubs into bank $80.

## Phase 2: full disassembly (2026-12-12 to 2026-12-17)

Goal: every reachable instruction is text, every pointer is a label, and any bank can move by one byte.

| Phase | Date | What was done | Result |
| --- | --- | --- | --- |
| 2a code coverage | 12-12 | Coverage report, automatic inline jump tables, hints for code pointers, data tables and inline arguments. Waves 1-2: boot, NMI, IRQ, task scheduler, game modes. | Code bytes 477 to 38,050. |
| 2a clean-up | 12-13 | Hints moved to `tools/hints.py`. Unknown keys are errors. Unused hints are reported. | Done. |
| 2b symbolic code | 12-13 | Jumps, calls, tables and code-pointer immediates are emitted as labels. Wave 3: object engine (10 type dispatch tables). Wave 4: 278 handler state tables. | Code bytes 192,568. Raw jumps and raw table words 0. Stops left: the scheduler at $00:80E6, `plp_unknown` at $00:80F4 and 2 overlap stops from stale calls in $1D08 type $0A. 560 conflicts, all at joins that decode the same. |
| 2c typed data | 12-13 | `config/hints_generated.yaml` and `validate_hints`. Data bank tracking. Data labels. `shift_build`. Wave 5: nothing points into bank $01 untyped. | `build/shifted.sfc` (one `nop` at $01:8000) booted and played by the user. |
| 2d sound and assets | 12-13 | Asset framework (`config/assets.yaml`, `extract_assets`). SPC700 decoder, tracer and emitter. Wave 6: `apu_upload`, the upload table at $09:8000, 79 blocks in `config/spc.yaml`. Vectors and header are labels. | The driver ($02C0-$0D84) is matching source; 2,518 SPC code bytes. Raw data refs 25 to 22. |
| 2e shiftable banks | 12-13 | Data bank after a task yield is counted (yield-dependent refs). The upload table and headers are typed, upload blocks are assets. Wave 7: blockers in banks $00, $02-$08. New keys `code_pointer_halves` and `data_tables`. | Banks $00-$04, $07 and $08 shift. |
| 2f data banks | 12-14 | `tools/emit_spc.py` split out. Data-insert mode in `shift_build`. `tools/mesen/db_trace.lua` and `import_db_trace`. New keys `data_pointers` and `data_pointer_pairs`. Wave 8: bank $05 fully typed. | Banks $05, $09, $0B and $0C shift. |
| 2g bank $06 | 12-14 to 12-17 | `record_pointers` replaces 550 generated one-word tables. Trace stacks are decoded in Python. New keys `data_pointer_halves` and `offset_tables`. Wave 9: bank $06 tables and pointers. | Forced shifts at $06:E3A0 and $06:8000 proved among known references. Bank $06 stayed refused until 12-22. |
| 2h cascade and stage banks | 12-17 | Faster suite. `validate_hints` reports every table overlap. `shift_build` cascades a byte into the next bank. New key `long_data_tables`. Wave 10: nine stage pointer tables (333 long words) and 126 stage assets in $12-$19. | Banks $0A, $12 and $15-$19 shift. $13 and $14 have no free byte. |
| 2i graphics and music | 12-17 | `tools/gfx_decompress.py`. Long `record_pointers`. Waves 11-13: 169 compressed streams in $1A-$2A, metasprites in $0D-$11, the animation table in $2F, tile banks, BRR samples and sound data layouts. Cascades through any number of banks. | Banks $0D-$11, $1A-$2A, $2C and $2F shift. Long data table words 4,355. 86 SPC assets. |

Other events:
- 2026-12-18: first Mesen2 data bank trace imported (123 sites, 0 contradicted). The user booted `build/shifted_00.sfc` and played the intro stage; it works.
- 2026-12-18: pytest-xdist added. Full suite about 50 s, fast loop about 20 s.

## Phase 3: names, file layout and notes (2026-12-18 to 2026-12-19)

Goal: every routine named, the source split by system, one note per system in `docs/systems/`. The pieces are listed in `config/layout.yaml` and in `COVERAGE.md`, "File layout".

| Phase | Date | What was done | Result |
| --- | --- | --- | --- |
| 3a naming tools | 12-18 | RAM, hardware register and struct field operand names. Direct page tracking. `name_queue`. `config/layout.yaml`. Wave 14: bank $00 engine. | Bank $00 split into 26 files under `asm/engine/`. 16 new notes. Named routines 132 to 311. |
| 3b objects and player | 12-18 | Index register tracking (`index_registers`), `indexed_bases`, SRAM names. Wave 15: shared helpers in banks $02 and $04 (7 files in `asm/objects/`). Wave 16: player state machine and weapons in bank $01 (9 files in `asm/player/` and `asm/weapons/`). | Named routines 567. |
| 3c enemies and bosses | 12-18 | Struct variants (`extends`, `drop`). Pushes and pulls paired by register, which removed 63 workaround hints. Wave 17: bank $03 (22 files). Wave 18: banks $07 and $08 (74 files). Levels tied to stages from the ROM, so the eight Maverick bosses have real names. | Named routines 903. |
| 3d handlers, engine, menus | 12-19 | Wave 19: object handlers in banks $01 and $02 (38 files, 312 stubs named). Wave 20: the rest of bank $04 and the top 100 of bank $00. Wave 21: menus and the password encoding. | Named routines 1,817. |
| 3e remaining routines | 12-19 | Waves 22-32: every unnamed routine left in banks $00-$04 and $06-$08, bank by bank. No hint, layout or tool changes. | Named and documented routines 4,312 of 4,315. The 3 left are stale-call targets, not real routines. |

## Phase 4: behavioural C port (2026-12-19 to 2026-12-23)

Goal: every routine in C, proved equal to the ROM. Details are in `systems/c_port.md`.

| Tasks | Date | What was done | Ported routines |
| --- | --- | --- | --- |
| 1 | 12-19 | Harness: `port/`, headless LakeSnes, `routine_harness`, `tools/build_port.py`. First routine `prng_next`. Each routine runs in the ROM and in C, and all 128 KB of work RAM plus registers and flags must match. | 1 |
| 2-17 | 12-19 | Shared helpers: movement, slots, visibility, animation, input, checkpoints, palettes, collision, sound queue, terrain, camera, OAM and HUD, stage objects and layout, boss defeat, background drawing. | 326 |
| 18-29 | 12-19 | The player (all of `asm/player/`) and every weapon shot (all of `asm/weapons/`). | 818 |
| 30-44 | 12-19 to 12-20 | Items, password objects, ride armor, and every active `$1928` and `$1D08` object. | 1,309 |
| 45-51 | 12-20 | Every enemy shot. | 1,572 |
| 52-60 | 12-20 to 12-21 | The bosses in `asm/bosses/`. | 1,991 |
| 61-82 | 12-21 | Every enemy. From Task 81 a generic sweep (`port/test/enemy_sweeps.h`) plays each enemy from random starts against the ROM. Five original quirks written up in `systems/bugs.md`. | 3,471 |
| 83-84 | 12-21 to 12-22 | Bank file leftovers (Chill Penguin, Launch Octopus, boss 63), the object loop and type tables, the rest of the camera, sound upload and songs. The harness starts the real sound driver. | 3,690 |
| 85-91 | 12-22 | Passwords, stage select, the task scheduler (C routines can pause), graphics loading, text boxes, interrupts and hardware registers (`MmxBus`), pause menu, option mode, story scenes, the game loop, title and boot. The harness also compares the graphics chip, timers and DMA. | 4,018 |
| 92 | 12-22 | `build/port/mmx.exe` runs the whole game in C. `--verify` compares it with the ROM every frame. `python -m tools.verify_port`: 714,232 frames in 99 movies match. | 4,018 |
| 93 | 12-22 | `mmx.exe --record FILE` saves and replays button presses. The first full run came on 12-28 (see "After the phases"). | 4,018 |
| 94 | 12-23 | The SPC700 sound driver in C (`port/src/sound_driver.c`, `port/src/sound_voices.c`). All songs and sound effects match the original, tick by tick. | 4,306 (see below) |

Not ported: `trigger_unused_camera`, which is dead code that calls stale addresses.

## After the phases

- 2026-12-22, open issues closed (47 of 47): `tools/rom_facts.py` logs the original ROM over 107 test movies. That proves the data bank of every read the tracer could not, so raw data refs went from 22 to 0 and unverified yield-dependent refs from 732 to 0. Every pointer into bank $06 is typed. 3,566 words inside offset tables are label differences. Banks $06, $2D and $2F can move. One ROM with an extra byte in every bank that has room (`shift_build --all`) plays 57 movies the same as the original (`tools/play_shifted.py`). The tracer follows a routine that returns to its caller's caller. All sound track and effect pointers are labels. 191 enemy and object notes were checked against their code; 60 had mistakes. Fields read through another object's slot are named (230 to 2,049 operands).
- 2026-12-23, progress table: "Ported to C" is now a share of routines, not of all labels (33.3% to 99.8%, 4,306 routines). Stubs count when their target is in C, merged pieces when `config/port_merged.yaml` lists them. `tools.progress` takes about 15 seconds instead of over 110.
- 2026-12-28, full run: `tools/import_tas.py` turns a Snes9x 1.43 TAS into a movie, and movies can now hold the original's lag frames. FractalFusion's any% TAS plays the whole game in C and matches the ROM on all 136,572 frames. It exposed three C port bugs, now fixed (`ISSUES.md`, "C port"). This finishes Phase 4.
- 2026-12-28, enemy names: the last 49 `enemy_type_NN` names say what the enemy is, across symbols, asm files, C port and docs. Shots, items, effects and triggers follow (1,320 symbols).

## Shifted ROM sha1s (builds of 2026-12-17)

First 8 hex digits of the sha1 of `build/shifted_BB.sfc`. Later hint changes may have changed these builds.

`00` afdcece7, `05` d67d9831, `09` 30bb9ac0, `0A` 5c1e2189, `0B` ba23060a, `0C` ed706cc8, `0D` 154d4500, `0E` 76a69a74, `0F` e37ac94d, `10` f10e6f62, `11` 2a0a7b45, `12` e75d681f, `15` 2dbf733b, `16` 3a10f5c6, `17` 35aa6921, `18` b49e7f9c, `19` 1bfaf863, `1A` 2bedf42a, `1B` d9f7c33a, `1C` 18b01313, `1D` 72706386, `1E` 6dcdf994, `1F` 16dfe391, `20` 56373234, `21` d4f73a2a, `22` f411ec3a, `23` 5cf814e5, `24` 9cf9507a, `25` 4e4d2ea2, `26` 80bea9a1, `27` a0656c21, `28` 5be640bd, `29` 7a7cf8bc, `2A` eee4c295, `2C` be0e6a61, `2F` df32ee57.
