# Phase 3c: Struct Variants, Stack Pairing, and the Enemy and Boss Waves Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Let one handler or one slot list use its own field names without breaking the shared ones, remove the terrain hints that only work around a tracker gap, then name the enemy code in bank $03 and the enemies and bosses in banks $07 and $08.

**Architecture:**
- Phase 3b kept one `obj` struct for every slot list. Its field names describe what the shared helpers do with each byte, but private handlers reuse some bytes for timers and flags (`docs/ISSUES.md`, 2026-12-18). Task 1 adds struct variants: a struct may extend another, drop fields that do not hold, and add its own. A `direct_pages` hint at a handler entry then picks the variant.
- About 70 terrain hints exist only because the stack model misreads a shared `PLP`/`PLX`/`PLD` tail (`docs/systems/collision.md`, "Hints"). Task 2 pairs pushes and pulls by register, not by decoded width, and adds a check that finds hints the tracker no longer needs.
- Tasks 1-2 are tools, each test-driven. Tasks 3-4 are research waves, ordered by `name_queue`: 54 of its first 150 lines are bank $03, 29 bank $07, 17 bank $08.
- Naming changes asm text only. Every byte, and every shifted ROM's sha1, stays the same.

**Tech Stack:** Python 3.12 + pytest (+ pytest-xdist), asar 1.91.

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, "Phase 3: Names, file layout and documentation". Milestones: 1 split by meaning (`asm/enemies/mettaur.asm`, `asm/bosses/chill_penguin.asm`, ...); 2 name everything, most-called first, RAM with struct-style names; 3 one note per system (enemy AI, bosses, ...); 4 headers in prose, counted by `progress.py`.

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`. Every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/`, `*.cdl` and Mesen logs are never committed. `tools/mesen/db_trace.lua` has the user's uncommitted change: never stage, commit, stash, restore or discard it.
- Never work on `main`. The branch is `feature/phase3c-enemies-and-bosses`, from main at 361a093. All git work is done by a Sonnet agent.
- Test-driven for every tool change; new tests are run red first. Research tasks (3, 4) run on Opus, do not commit, and are gated by `check_build` MATCH and their numbers; a Sonnet agent commits after review. A research task that must change a tool does it test-first and says why.
- No code comments or docstrings. Explanations go in `docs/`.
- No new dependency without the user's approval in chat.
- Names: `snake_case` for routines and RAM; `UPPER_SNAKE` for constants, hardware registers and struct fields. Symbols are renamed only with `python -m tools.rename_symbols`.
- Naming is asm-only. No task may change a byte of `build/mmx.sfc` or of any shifted ROM. At the end of every task, rebuild and compare: `build/shifted_00.sfc` afdcece72957dde85f6ba7cd0723d7eda00cc150, `build/shifted_05.sfc` d67d98312305902a31a3b2da6b09b619ff83258f, `build/shifted_1A.sfc` 2bedf42a72f26a382227babd831cbf67f3a56a8c. A changed sha1 is a bug: stop and report it.
- check_build counts must not get worse: raw data refs at most 22; raw indirect, raw jumps, raw table words 0; data table words at least 1,100; long data table words at least 4,355; data pointer immediates at least 87; tables skipped 0; spc code bytes at least 2,518; spc pointer words at least 114; unplaced symbols 0. The named-operand counts are pinned exactly in `tests/test_check_build.py` (ram 5735, hardware 370, ram yield-dependent 4560, hardware yield-dependent 194, struct 11079, index struct 230, index struct yield-dependent 110); a task that changes one re-pins it and gives the before and after numbers with the reason.
- A wrong name still builds a matching ROM, so the byte check cannot catch it. Every naming rule that depends on the data bank, the direct page or an index register must name nothing when that value is unknown.
- A struct field (in any struct or variant) is added only when its meaning holds for every handler that struct is used in. A field is never added by analogy with another struct.
- Every named routine is named in a note under `docs/systems/`, and no note names a routine start only by address. Progress numbers in `docs/HISTORY.md` come from a fresh `python -m tools.progress` run.
- Suite time: full `python -m pytest` about 50 s on xdist on a quiet machine; this machine has measured 71-113 s for the same code. No task may add more than about 3 s, measured against a HEAD copy on the same machine. Report the time at the end of every task.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied. Data Crystal and TASVideos text is never copied.
- `CLAUDE.md` lines for a new hint key, config field, count line or tool are updated in the task that adds it.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **A variant used where its parent's caller meets it.** Two callers of a shared helper, one with D = `obj` and one with D = a variant of `obj`, must give the helper D = `obj` (the nearest shared ancestor), not unknown and not the variant. Test in Task 1.
2. **A dropped field read through the variant.** With D = a variant that drops `OBJ_ANIM_FLAGS`, `lda.b $0F` stays numeric (or takes the variant's own field at +$0F). Test in Task 1.
3. **A rename of a parent field.** `rename_symbols OBJ_X=OBJ_Y` must also rename it in every `drop:` list. Test in Task 1.
4. **A pull that really is a different width.** Pairing a `PLX` with its `PHX` must not hide a routine that pushes 16 bits and pulls 8 on purpose, or pulls something it did not push. Such a routine must still lose X. Test in Task 2.
5. **Removing a hint that only looks redundant.** A hint the tracker matches with all other hints in place may still be needed if another hint is removed in the same pass. The redundancy check removes hints one at a time and re-checks. Test in Task 2.

---

### Task 1: Struct variants

**Files:**
- Modify: `tools/structs.py`, `tools/trace.py` (meet of struct values), `tools/emit.py`, `tools/rename_symbols.py`, `tools/validate_hints.py`, `CLAUDE.md` (Layout: `extends`, `drop` in `config/structs.yaml`)
- Test: `tests/test_structs.py`, `tests/test_trace.py`, `tests/test_emit.py`, `tests/test_rename_symbols.py`

**Interfaces:**
- Consumes: `Struct`, `load_structs`, `slot_struct` (`tools/structs.py`); the D and index trackers' meet (`tools/trace.py`); `direct_operand` and the index rules (`tools/emit.py`).
- Produces:
  - `config/structs.yaml`: a struct may carry `extends: <struct name>` and `drop: [FIELD, ...]`. Its fields are the parent's fields (recursively), minus `drop`, plus its own. Own fields carry its own prefix; inherited fields keep the parent's names. A variant has no `base` and no `lists`.
  - `Struct.all_fields() -> list[Field]` (effective fields, cached) and `Struct.field_at` working on them. `ancestors() -> list[str]` (self first).
  - `common_struct(structs, a, b) -> str | None` in `tools/structs.py`: the nearest struct both `a` and `b` descend from (or are).
  - Load errors: unknown parent; a cycle; a `drop` name not in the parent's fields; an own field that overlaps a kept inherited field; `base` or `lists` on a variant.
  - The D and index trackers meet two struct values with `common_struct` instead of making them unknown. Numbers still meet as before; a struct and a number meet to the struct only if the number is a slot start or base of that struct (as `slot_struct` decides), otherwise unknown.
  - `asm/structs.asm` defines each field once, by the struct that declares it.

- [ ] **Step 1: Write the failing tests**
- `tests/test_structs.py`: `test_variant_inherits_parent_fields`; `test_variant_drops_field` (`drop: [OBJ_ANIM_FLAGS]` → `field_at(0x0F)` is None); `test_variant_own_field_fills_dropped_offset` (own `ENEMY_05_TIMER_HI` at +$0F after the drop); `test_variant_rejects_unknown_parent`; `test_variant_rejects_cycle`; `test_variant_rejects_drop_not_in_parent`; `test_variant_rejects_overlap_with_kept_field`; `test_variant_rejects_lists`; `test_common_struct_finds_nearest_ancestor` (`obj` ← `enemy` ← `enemy_05` and `obj` ← `item`: `common_struct(enemy_05, item) == "obj"`, `common_struct(enemy_05, enemy) == "enemy"`).
- `tests/test_trace.py`: `test_entry_d_meets_variant_and_parent_to_parent`; `test_entry_d_meets_unrelated_structs_to_unknown`; `test_index_meet_uses_common_struct`.
- `tests/test_emit.py`: `test_variant_field_named_by_inherited_name` (D variant, `lda.b $05` → `OBJ_X_POS`); `test_variant_dropped_field_stays_numeric`; `test_variant_own_field_named`; `test_structs_asm_defines_each_field_once`; `test_variant_names_assemble_to_same_bytes`.
- `tests/test_rename_symbols.py`: `test_rename_parent_field_updates_drop_lists`.

- [ ] **Step 2: Run them and watch them fail**

Run: `python -m pytest tests/test_structs.py tests/test_trace.py tests/test_emit.py tests/test_rename_symbols.py -n 0 -k "variant or common_struct or drop or meet"`
Expected: the new tests FAIL.

- [ ] **Step 3: Implement.** Do not add any variant to `config/structs.yaml` yet; the real build must not change.

- [ ] **Step 4: Run the gate**: `python -m pytest`, `python -m tools.validate_hints` (prints nothing), `python tools/check_build.py` (MATCH, every count unchanged unless the new meet names more; if a count moves, report every operand class that changed and re-pin), the three shifted ROMs.

- [ ] **Step 5: Commit** (Sonnet agent) `Add struct variants`

### Task 2: Pair pushes and pulls by register, and find redundant hints

**Files:**
- Modify: `tools/trace.py` (`_stack_step` and the callee summaries), `tools/validate_hints.py`, `config/hints.yaml`, `docs/systems/collision.md` ("Hints"), `docs/ISSUES.md`, `CLAUDE.md` (Commands: the new flag)
- Test: `tests/test_trace.py`, `tests/test_validate_hints.py`

**Interfaces:**
- Consumes: `_stack_step`, `_routine_keeps`, `_track_regs`, the hint bookkeeping in `tools/validate_hints.py`.
- Produces:
  - Stack entries pushed by `PHD`, `PHX`, `PHY`, `PHA`, `PHP` carry the register and width they were pushed with. A `PLD`/`PLX`/`PLY` whose decoded width differs from the matching push, where the push and pull are of the same register and a `PLP` in between restores the processor flags pushed after it, restores the pushed value. Any other mismatch (a different register on top, a pull with no matching push, no restoring `PLP`) leaves the register unknown, as now.
  - `python -m tools.validate_hints --redundant` lists `direct_pages` and `index_registers` hints whose forced value equals what the tracker computes at that instruction with that hint removed. It removes candidates one at a time and re-traces before each check. Without the flag, `validate_hints` behaves as now.

- [ ] **Step 1: Write the failing tests**
- `tests/test_trace.py`: `test_shared_tail_plx_restores_wide_x` (the `terrain_probe_tile` shape: entry A `PHD; REP #$10; PHX; PHP; SEP #$10; ...; PLP; PLX; PLD; RTL` and entry B that reaches the same tail with 8-bit X: a caller of entry A keeps D and X); `test_plx_without_matching_phx_loses_x`; `test_plx_after_pha_loses_x`; `test_width_change_without_plp_loses_x` (16-bit push, `SEP #$10`, 8-bit pull, no `PLP` → unknown).
- `tests/test_validate_hints.py`: `test_redundant_lists_hint_tracker_already_proves`; `test_redundant_keeps_hint_needed_after_another_is_removed` (two hints that each cover the other's gap: only one is listed); `test_default_output_unchanged_without_flag`.

- [ ] **Step 2: Run them and watch them fail**

Run: `python -m pytest tests/test_trace.py tests/test_validate_hints.py -n 0 -k "tail or plx or width or redundant"`
Expected: FAIL.

- [ ] **Step 3: Implement**, then run `python -m tools.validate_hints --redundant`, remove every hint it lists from `config/hints.yaml`, and rewrite collision.md "Hints" to say which hints remain and why. Mark the 2026-12-18 ISSUES line on PHX/PLX pairing fixed.

- [ ] **Step 4: Run the gate.** Every named-operand count must be unchanged after the hints are removed (a drop means a hint was not redundant: put it back). Report how many hints were removed.

- [ ] **Step 5: Commit** (Sonnet agent) `Pair stack pulls by register and drop redundant hints`

### Task 3: Research wave 17 — enemy code in bank $03

**Files:**
- Modify: `symbols/rom.txt`, `symbols/ram.txt`, `config/structs.yaml` (variants and fields), `config/hints.yaml`, `config/layout.yaml`, `docs/systems/objects.md`, `docs/systems/ram_map.md`, `docs/systems/player.md`, `docs/ISSUES.md`, `docs/HISTORY.md`, `tests/test_check_build.py` (pins)
- Create: `docs/systems/enemies.md`

**Interfaces:**
- Consumes: Tasks 1-2 and every earlier tool.
- Produces: enemy names, variants, layout pieces and the enemy note that Task 4 extends.

Scope:
- Name the first 80 routines of `python -m tools.name_queue --bank '$03' --limit 80` as it stands at the start of the task, every enemy, enemy shot, item and $1928/$1D08 type handler in bank $03 that the type tables reach (`asm/engine/object_types.asm`), and every bank $03 routine a note names only by address.
- Name handlers by list and type (`enemy_type_NN`, `enemy_shot_type_NN`, ...) until a note can say which enemy it is; rename to the enemy's name (`enemy_mettaur`) only with evidence from the code (the stage it spawns in, its graphics set, its behaviour) written in `enemies.md`.
- Where a handler reuses obj bytes for its own purpose, add a variant of `obj` (or of a per-list variant) that drops those fields and names its own, and a `direct_pages` hint at the handler entry. Start with the four handlers `objects.md` lists as reusing bytes.
- Carry-over from Phase 3b:
  - Split `wram_armor_parts_data` ($0C30-$0C37): it overlaps player +$88-$8F, and +$8A ($0C32) is read in banks $01, $02, $03, $07 and $08 as a hit-immune test (`docs/ISSUES.md`). Rename or narrow it with evidence; close the ISSUES line.
  - Align the six RAM names that disagree with the player field names at the same address (`wram_player_y_accel`/`PLAYER_GRAVITY`, `wram_player_sprite`/`PLAYER_FRAME`, `wram_player_x_vel`/`PLAYER_X_SPEED`, `wram_player_bullet_count`/`PLAYER_SHOT_COUNT`, `wram_buster_display_timer`/`PLAYER_SHOOT_POSE_TIMER`, `wram_selected_weapon`/`PLAYER_WEAPON`) with `rename_symbols`, choosing the name the notes support.
- Layout pieces under `enemies/` (for example `enemies/type_0a.asm` or `enemies/mettaur.asm`), one file per enemy or per shared family, only for runs of named routines.
- `enemies.md`: per enemy type in bank $03, what it does (states, movement, attacks, what it spawns), the variant it uses, and its routines.
- `docs/HISTORY.md`: a wave 17 entry and the old file → new file table for bank $03.

- [ ] **Step 1: Record the starting numbers**: `python -m tools.progress`, the check_build counts, and `python -m tools.name_queue --bank '$03' --limit 80` saved in the scratchpad.
- [ ] **Step 2: Name, type and lay out**, MATCH after each batch.
- [ ] **Step 3: Write the notes and update `ram_map.md`.**
- [ ] **Step 4: Run the gate**: `python -m pytest`, `python -m tools.validate_hints` (prints nothing), `python tools/check_build.py` (MATCH), `python -m tools.report`, the three shifted ROMs. Re-pin the named-operand counts exactly.
- [ ] **Step 5: Report** the before and after numbers, every name added, and every name left out with the reason. A Sonnet agent commits: `Name and lay out the bank $03 enemies`.

### Task 4: Research wave 18 — enemies and bosses in banks $07 and $08

**Files:**
- Modify: `symbols/rom.txt`, `symbols/ram.txt`, `config/structs.yaml`, `config/hints.yaml`, `config/layout.yaml`, `docs/systems/enemies.md`, `docs/systems/objects.md`, `docs/systems/ram_map.md`, `docs/systems/stage_banks.md`, `docs/HISTORY.md`, `tests/test_check_build.py` (pins)
- Create: `docs/systems/bosses.md`

**Interfaces:**
- Consumes: Tasks 1-3.
- Produces: enemy and boss names the C port's object systems will use.

Scope:
- Name the first 60 routines of each of `python -m tools.name_queue --bank '$07' --limit 60` and `--bank '$08' --limit 60` as they stand at the start of the task, every boss handler (starting from the boss handlers that set `$1F7B`: $02:E0B2, $08:ACD4, $08:BCCE, $08:CE74, and the `boss_defeat_*` helpers' callers), and every bank $07/$08 routine a note names only by address.
- Name bosses by evidence only: the stage they run in (level number), the weapon they award, or a graphics set a note ties to them. Until then, `boss_NN` by type.
- Variants and hints as in Task 3.
- Layout pieces under `enemies/` and `bosses/` (for example `bosses/chill_penguin.asm`), only for runs of named routines.
- `bosses.md`: per boss, its states and attack pattern, how it is spawned and defeated, the weapon it awards, and its routines. `enemies.md` gains the bank $07/$08 enemies.
- `docs/HISTORY.md`: a wave 18 entry and the old file → new file tables.

- [ ] **Step 1: Record the starting numbers**: progress, the check_build counts, and both queues saved in the scratchpad.
- [ ] **Step 2: Name, type and lay out**, MATCH after each batch.
- [ ] **Step 3: Write the notes and update `ram_map.md`.**
- [ ] **Step 4: Run the gate** as in Task 3.
- [ ] **Step 5: Report** as in Task 3. A Sonnet agent commits: `Name and lay out the bank $07 and $08 enemies and bosses`.

## After this plan

Later Phase 3 plans, in `name_queue` order: the rest of banks $00-$02 (stage loading and scrolling, menus and passwords), the sound driver interface, and the save/password encoding. Then Phase 4, the behavioural C port.

## Your part (in parallel)

- Boot `build/shifted_1A.sfc` and `build/shifted_05.sfc` as README "Relocation check" describes.
- Record a longer Mesen trace with `tools/mesen/db_trace.lua` (a boss fight, a death, the password screen, another stage) and send the log path. A boss fight in the trace would let Task 4 confirm boss names from run time.
