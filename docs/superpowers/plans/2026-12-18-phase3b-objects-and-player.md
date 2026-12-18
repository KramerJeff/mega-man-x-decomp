# Phase 3b: Object Slots Through X, and the Object and Player Waves Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Name object fields that are read through an index register, fix misleading indexed names, name the SRAM probe. Then use the tools on the most-called routines in the game: the shared object helpers in banks $02 and $04, and the player and weapons in bank $01.

**Architecture:**
- Phase 3a named fields read through the direct page (9,061 operands). Code that walks a slot list uses X instead: `ldx.w #$1628` then `lda.w $0000,x`. There are 2,629 operands of the form `lda.w $00NN,x`, all still numeric.
- Not every one of them is a field. `ldx.b OBJ_HITBOX` then `lda.w $0002,x` reads a hitbox record in ROM, and `ldx.b OBJ_SPAWN_FLAG_ADDR` reads a flag byte. So the tracker must prove that X holds the start of a slot before a field name is used. It follows X and Y the same way Phase 3a follows D (`tools/trace.py`, `_Flow`, `_stack_step`).
- The 7 struct operands read with `,x`/`,y` through a struct direct page are unproven (X can be a pointer, as in `lda.w $0BA8,x; tax; cmp.b $00,x`). They go back to numbers.
- Tasks 1-2 are tools, each test-driven. Tasks 3-4 are research waves that use them.
- Naming changes asm text only. Every byte, and every shifted ROM's sha1, stays the same.

**Tech Stack:** Python 3.12 + pytest (+ pytest-xdist), asar 1.91.

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, "Phase 3: Names, file layout and documentation". Milestones: 1 split by meaning (`asm/player/dash.asm`, ...); 2 name everything, smallest and most-called first, RAM with struct-style names (`obj_` fields); 3 one note per system (object/actor engine, player state machine, weapons, collision, ...); 4 headers in prose, counted by `progress.py`.

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`. Every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/`, `*.cdl` and Mesen logs are never committed. `tools/mesen/db_trace.lua` has the user's uncommitted change: never stage, commit, stash, restore or discard it.
- Never work on `main`. The branch is `feature/phase3b-objects-and-player`, from main at ae05f9d. All git work is done by a Sonnet agent.
- Test-driven for every tool change; new tests are run red first. Research tasks (3, 4) run on Opus, do not commit, and are gated by `check_build` MATCH and their numbers; a Sonnet agent commits after review.
- No code comments or docstrings. Explanations go in `docs/`.
- No new dependency without the user's approval in chat.
- Names: `snake_case` for routines and RAM (`sram_` prefix for SRAM); `UPPER_SNAKE` for constants, hardware registers and struct fields. Symbols are renamed only with `python -m tools.rename_symbols`.
- Naming is asm-only. No task may change a byte of `build/mmx.sfc` or of any shifted ROM. At the end of every task, rebuild and compare: `build/shifted_00.sfc` afdcece72957dde85f6ba7cd0723d7eda00cc150, `build/shifted_05.sfc` d67d98312305902a31a3b2da6b09b619ff83258f, `build/shifted_1A.sfc` 2bedf42a72f26a382227babd831cbf67f3a56a8c. A changed sha1 is a bug: stop and report it.
- check_build counts must not get worse: raw data refs at most 22; raw indirect, raw jumps, raw table words 0; data table words at least 1,100; long data table words at least 4,355; data pointer immediates at least 87; tables skipped 0; spc code bytes at least 2,518; spc pointer words at least 114; unplaced symbols 0. The named-operand counts are pinned exactly in `tests/test_check_build.py` (ram 5278, hardware 370, ram yield-dependent 4231, hardware yield-dependent 194, struct 9061); a task that changes one re-pins it and gives the before and after numbers with the reason.
- A wrong name still builds a matching ROM, so the byte check cannot catch it. Every naming rule that depends on the data bank, the direct page or an index register must name nothing when that value is unknown.
- Suite time: full `python -m pytest` about 50 s on xdist on a quiet machine. No task may add more than about 3 s, measured against a HEAD copy on the same machine. Report the time at the end of every task.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied. Data Crystal and TASVideos text is never copied.
- `CLAUDE.md` lines for a new hint key, config field, count line or tool are updated in the task that adds it, and the final report lists them for the user.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **X holding a ROM or flag pointer.** After `ldx.b OBJ_HITBOX` (or `OBJ_SPAWN_FLAG_ADDR`), `lda.w $0002,x` is not a slot field and must stay numeric. Test in Task 1.
2. **A slot loop that steps by the wrong amount.** `txa; clc; adc.w #$0002; tax` in a loop that started at `#$0E68` is not a slot step, so X is unknown at the loop head. Test in Task 1.
3. **A callee that returns with a different X.** `JSL item_table_find_free` returns a found slot in X. The callee writes X, so X is unknown after the call, not the caller's X. Test in Task 1.
4. **8-bit index registers.** With `x8`, `ldx.b #$28` holds $28, not a slot address. Test in Task 1.
5. **An indexed name pinned to the wrong symbol by a hint.** An `indexed_bases` entry whose symbol is more than $FF bytes from the operand, or at an instruction that is not indexed, must be refused. Test in Task 2.

---

### Task 1: Index registers that hold an object slot

**Files:**
- Modify: `tools/trace.py`, `tools/structs.py`, `config/structs.yaml`, `tools/hints.py`, `tools/validate_hints.py`, `tools/emit.py`, `tools/check_build.py`, `CLAUDE.md` (Gate line, Hint keys: `index_registers`, Layout: `lists` in `config/structs.yaml`)
- Test: `tests/test_trace.py`, `tests/test_structs.py`, `tests/test_hints.py`, `tests/test_emit.py`, `tests/test_check_build.py`

**Interfaces:**
- Consumes: `_Flow`, `_stack_step`, the D tracking and callee summaries in `tools/trace.py`; `load_structs`, `Struct.field_at` in `tools/structs.py`; `_plan_operands` and `direct_operand` in `tools/emit.py`.
- Produces:
  - `config/structs.yaml`: a struct may carry `lists: [{base, stride, count}]`. A slot start is `base + k × stride` for `0 <= k < count`. Seed `obj` with the lists in `docs/systems/objects.md` "Slot lists": $0C38/$20/3, $0C98/$20/12, $0E18/$40/1, $0E68/$40/15, $1228/$40/8, $1428/$40/8, $1628/$30/16, $1928/$20/31, $1D08/$10/16. `player` gets no list (it has `base`).
  - `Struct.slot_starts() -> set[int]` and `slot_struct(structs, value) -> str | None` in `tools/structs.py` (`player` matches $0BA8 through its `base`).
  - `trace_project` loads `config/structs.yaml` once and passes the structs to the index tracker; a project with no structs file tracks nothing.
  - `cm.index_regs: dict[int, dict[str, str]]`: at each instruction, `{"x": struct, "y": struct}` for each register known to hold a slot start. Absent means unknown.
  - Hint key `index_registers`: `{at, reg: x|y, struct}`. It forces the register from that instruction on, along the flow, until the register is written.
  - `emitted.index_struct_operands`, printed by check_build as `index struct operands named: N`.

Tracking rules (16-bit index registers only; with `x8` every write gives unknown):
- `LDX`/`LDY #imm` where imm is a slot start → that struct.
- `TDC` sets the tracked A to D (number or struct). `TAX`/`TAY` copy a tracked A that is a struct, or a number that is a slot start.
- Slot step: `TXA`, `CLC`, `ADC #n`, `TAX` (or the `Y` forms) in one straight run, where n is the stride of a list of that struct → the struct stays. Any other arithmetic → unknown.
- `TXY`/`TYX` copy. `PHX`/`PHY`/`PLX`/`PLY` go through `_stack_step`.
- Any other write to the register (`LDX` from memory, `INX`, `DEX`, `PLX` of an unknown, `TSX`) → unknown.
- A routine entry's state is the meet of its callers'. After `JSR`/`JSL`, a register is kept only if the callee summary keeps it: the callee and all its callees never write it, or restore it with a matching push and pull.

Emit rules:
- Absolute indexed (`,x`/`,y`) with operand below $0100, register = struct S, and DB known in $00-$3F, $7E or $80-$BF → the field of S: `FIELD,x` or `FIELD+k,x`. No field at that offset → numeric.
- Direct indexed with D = 0 and register = S → the field, same form.
- Direct indexed with D = a struct (or a number equal to a struct `base`) → numeric. This takes back the 7 operands that are named today.

- [ ] **Step 1: Write the failing tests**
- `tests/test_structs.py`: `test_slot_starts_from_lists` (a list $0E68/$40/15 gives $0E68, $0EA8 and $0E68 + 14 × $40, and not $0E68 + 15 × $40); `test_slot_struct_matches_base_struct` (`slot_struct(structs, 0x0BA8) == "player"`); `test_list_rejects_zero_count`.
- `tests/test_trace.py`:
  - `test_ldx_slot_start_sets_index_struct` (`rep #$30; ldx #$1628; lda $0000,x` → x is `obj` at the `LDA`);
  - `test_ldx_8bit_is_not_a_slot` (x8, `ldx #$28` → unknown);
  - `test_slot_loop_keeps_struct` (`ldx #$0E68`, loop body, `txa; clc; adc #$0040; tax; cpx #$1228; bcc loop` → `obj` at the loop head);
  - `test_wrong_step_loses_struct` (the same loop with `adc #$0002` → unknown at the loop head);
  - `test_ldx_from_field_is_unknown` (D `obj`, `ldx $20; lda $0002,x` → unknown);
  - `test_callee_that_writes_x_loses_it` (a callee that does `ldx #$1628; rtl` → unknown after the `JSL`);
  - `test_callee_that_saves_x_keeps_it` (`phx; ldx #$0000; plx; rts` → kept);
  - `test_tdc_tax_copies_struct_d` (D `obj`, `tdc; tax` → x is `obj`);
  - `test_index_registers_hint_forces_struct`;
  - `test_entry_index_is_meet_of_callers` (one caller with x `obj`, one with unknown → unknown).
- `tests/test_hints.py`: `index_registers` loads; a bad `reg` is an error; an unknown struct is an error.
- `tests/test_emit.py`: `test_absolute_x_slot_field_is_named` (DB $00, x `obj`, `lda.w $000A,x` → `lda.w OBJ_TYPE,x`); `test_absolute_x_unknown_stays_numeric`; `test_absolute_x_db_7f_stays_numeric`; `test_direct_x_d_zero_slot_field_is_named`; `test_direct_x_struct_d_stays_numeric` (D `obj`, `cmp.b $00,x` → `cmp.b $00,x`); `test_index_named_operands_assemble_to_same_bytes`.
- `tests/test_check_build.py`: the real output has `index struct operands named: N` with N > 0.

- [ ] **Step 2: Run them and watch them fail**

Run: `python -m pytest tests/test_structs.py tests/test_trace.py tests/test_hints.py tests/test_emit.py tests/test_check_build.py -n 0 -k "slot or index or struct"`
Expected: the new tests FAIL.

- [ ] **Step 3: Implement the lists, the tracking, the hint key, the emit rules and the count line.** Share the flow code with the D tracker; do not copy it.

- [ ] **Step 4: Run the gate**

Run: `python -m pytest`, `python -m tools.validate_hints` (prints nothing), `python tools/check_build.py`, then the three shifted ROMs.
Expected: all pass, MATCH, same sha1s. `struct operands named` drops from 9061 by the operands of the third emit rule (expected 7). Pin it and `index struct operands named` exactly. Report how many of the 2,629 `lda.w $00NN,x`-style operands are now named, and the 10 most common reasons the rest are not (last writer of the register).

- [ ] **Step 5: Commit** (Sonnet agent) `Track index registers that hold an object slot`

### Task 2: Indexed names pinned by hints, and SRAM names

**Files:**
- Modify: `tools/hints.py`, `tools/validate_hints.py`, `tools/emit.py`, `tools/symbols.py`, `config/hints.yaml`, `symbols/ram.txt`, `docs/systems/ram_map.md`, `docs/systems/objects.md` ("Copy check"), `docs/ISSUES.md`, `CLAUDE.md` (Hint keys: `indexed_bases`; Rules: `sram_` names)
- Test: `tests/test_hints.py`, `tests/test_emit.py`, `tests/test_symbols.py`, `tests/test_validate_hints.py`

**Interfaces:**
- Consumes: the RAM naming in `_plan_operands` (`RamNames`).
- Produces:
  - Hint key `indexed_bases`: `{at, symbol}`. At an indexed absolute or long instruction, the operand is written relative to that RAM symbol: `symbol-d,x` or `symbol+d,x`, d = operand − symbol address. Refused when the instruction is not traced, not indexed, the symbol is not a RAM name, or |d| > $FF.
  - SRAM: `symbols/ram.txt` accepts names at $70:0000-$7D:7FFF. Long operands in that range are named like RAM, and absolute operands with DB $70-$7D below $8000 are too.

- [ ] **Step 1: Write the failing tests**
- `tests/test_emit.py`: `test_indexed_bases_writes_relative_name` (`lda.w $1F85,x` with `{at, symbol: wram_weapon_energy}` at $7E:1F87 → `lda.w wram_weapon_energy-2,x`); `test_long_sram_operand_named` (`sta.l $700800` with `sram_test` at $70:0800 → `sta.l sram_test`); `test_indexed_bases_assemble_to_same_bytes`.
- `tests/test_hints.py` and `tests/test_validate_hints.py`: `indexed_bases` loads; refused for a non-indexed instruction, for an unknown symbol, and for |d| = $100.
- `tests/test_symbols.py`: an SRAM line loads; a name at $70:8000 is refused.

- [ ] **Step 2: Run them and watch them fail**

Run: `python -m pytest tests/test_emit.py tests/test_hints.py tests/test_validate_hints.py tests/test_symbols.py -n 0 -k "indexed_bases or sram"`
Expected: FAIL.

- [ ] **Step 3: Implement**, then use it:
  - Add `indexed_bases` entries for every `wram_sub_tanks+2,x`/`+3,x`/`,y` operand that reaches `wram_weapon_energy` (the sites in `docs/systems/ram_map.md` and the 2026-12-18 ISSUES line). For each site, write in `ram_map.md` why the index is at least 2 (weapon × 2 or level × 2 with weapon/level ≥ 1). A site you cannot prove stays as it is and is listed.
  - Name the four SRAM addresses the copy check uses ($70:0505, $70:0800, $70:0804, $70:1000), after reading the code that reads and writes them. Explain it in the "Copy check" section of `objects.md`.
  - Mark the 2026-12-18 ISSUES lines on wrong-array names and SRAM names as fixed, or narrowed to the sites left.

- [ ] **Step 4: Run the gate** as in Task 1. Re-pin `ram operands named` with the before and after numbers.

- [ ] **Step 5: Commit** (Sonnet agent) `Pin indexed names by hint and name the SRAM probe`

### Task 3: Research wave 15 — shared object helpers (banks $02 and $04)

**Files:**
- Modify: `symbols/rom.txt`, `symbols/ram.txt`, `config/structs.yaml` (fields), `config/hints.yaml` (`direct_pages`, `index_registers`), `config/layout.yaml`, `docs/systems/objects.md`, `docs/systems/ram_map.md`, `docs/HISTORY.md`, `tests/test_check_build.py` (pins)
- Create: `docs/systems/collision.md`, `docs/systems/animation.md`

**Interfaces:**
- Consumes: Tasks 1-2, and every Phase 3a tool.
- Produces: names, fields, hints, layout pieces and notes that the player wave and later object waves build on.

Scope:
- Name every bank $02 and bank $04 routine among the first 120 lines of `python -m tools.name_queue` as it stands at the start of the task, plus every bank $02/$04 routine a note names only by address. These are the most-called routines in the game: `code_048F07` alone has 1,014 callers.
- Name the RAM and the `obj` fields those routines read and write. A field is added only when a note says what it does.
- Add `index_registers` hints where a helper is entered with X or Y at a slot and the tracker cannot prove it, each with its reason in the note.
- Layout pieces under `objects/` for runs of named routines that share one job, for example `objects/movement.asm`, `objects/animation.asm`, `objects/collision.asm`, `objects/slots.asm`. A run that does not share one job stays in the bank file.
- `collision.md` covers the terrain tile tests and hitbox overlap; `animation.md` covers animation scripts and sprite frames; `objects.md` keeps the slot engine and gains the helpers' list.
- `docs/HISTORY.md` gets a Phase 3b wave 15 entry and the old file → new file table for the new pieces.

- [ ] **Step 1: Record the starting numbers**: `python -m tools.progress`, the check_build counts, and `python -m tools.name_queue --limit 120` saved to the task report.
- [ ] **Step 2: Name, type and lay out**, re-running `python tools/check_build.py` after each batch; MATCH every time.
- [ ] **Step 3: Write the notes and update `ram_map.md`.**
- [ ] **Step 4: Run the gate**: `python -m pytest`, `python -m tools.validate_hints` (prints nothing), `python tools/check_build.py` (MATCH), `python -m tools.report`, the three shifted ROMs (same sha1s). Re-pin the named-operand counts exactly.
- [ ] **Step 5: Report** the before and after numbers, every name added, and every name left out with the reason. A Sonnet agent commits: `Name and lay out the shared object helpers`.

### Task 4: Research wave 16 — player state machine and weapons (bank $01)

**Files:**
- Modify: `symbols/rom.txt`, `symbols/ram.txt`, `config/structs.yaml` (`player` fields), `config/hints.yaml`, `config/layout.yaml`, `docs/systems/player.md`, `docs/systems/ram_map.md`, `docs/HISTORY.md`, `tests/test_check_build.py` (pins)
- Create: `docs/systems/weapons.md`

**Interfaces:**
- Consumes: Tasks 1-3.
- Produces: the player and weapon names the C port's first systems will use.

Scope:
- Name the first 80 routines of `python -m tools.name_queue --bank '$01' --limit 80` as it stands at the start of the task, plus every state handler reached from `player_update`'s jump tables, and every bank $01 routine a note names only by address.
- Name the RAM those routines use, including the weapon energy, charge and shot-limit values.
- Add `player` fields only when a note says what they do.
- Layout pieces under `player/` (for example `player/states.asm`, `player/dash.asm`, `player/wall_kick.asm`, `player/damage.asm`) and `weapons/` (for example `weapons/buster.asm`, `weapons/shots.asm`), only for runs of named routines that share one job.
- `player.md` gains the state machine (each state, how it is entered and left, a state diagram); `weapons.md` covers weapon selection, charge, energy use and the shot objects.
- `docs/HISTORY.md` gets a wave 16 entry and the old file → new file table.

- [ ] **Step 1: Record the starting numbers**: `python -m tools.progress`, the check_build counts, and `python -m tools.name_queue --bank '$01' --limit 80` saved to the task report.
- [ ] **Step 2: Name, type and lay out**, MATCH after each batch.
- [ ] **Step 3: Write the notes and update `ram_map.md`.**
- [ ] **Step 4: Run the gate** as in Task 3.
- [ ] **Step 5: Report** as in Task 3. A Sonnet agent commits: `Name and lay out the player and weapons`.

## After this plan

Later Phase 3 plans, in `name_queue` order: enemy AI (banks $03, $07, $08); bosses; stage loading and scrolling; menus and passwords; the sound driver interface. A field that holds a slot pointer (`points_to` in `config/structs.yaml`, so `ldx.b FIELD` gives a slot) waits until a wave finds a field that needs it.

## Your part (in parallel)

- Boot `build/shifted_1A.sfc` and `build/shifted_05.sfc` as README "Relocation check" describes.
- Record a longer Mesen trace with `tools/mesen/db_trace.lua` (a boss fight, a death, the password screen, another stage) and send the log path.
