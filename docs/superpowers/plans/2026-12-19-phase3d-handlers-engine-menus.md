# Phase 3d: Object Handlers in Banks $01-$02, Engine Code in Banks $00 and $04, and Menus Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Name and document the 99 object type handlers in banks $01 and $02 that are still `code_01`/`code_02`, the rest of the bank $04 helpers and the busiest bank $00 engine routines, then the bank $01 menu, password and save code.

**Architecture:**
- `asm/engine/object_types.asm` still dispatches 36 types to `code_01xxxx` and 63 to `code_02xxxx`. Bank $02 has 558 unnamed routines and 93 of the first 150 `name_queue` lines. Task 1 takes those handlers and the bank $02 queue.
- Bank $04 has 133 unnamed routines left, many with 3 callers. Bank $00 has 527, ordered by callers. Task 2 names all of bank $04 and the head of bank $00: stage loading, scrolling and the sound interface (`sound.md`, `camera.md`, `stage_objects.md`).
- Task 3 takes bank $01 code that is not an object handler: the menus, the password screen and the save path (`option_and_password.md`, `pause_menu.md`, `stage_select.md`).
- All three are research waves. Naming changes asm text only; every byte and every shifted ROM's sha1 stays the same. No tool changes are planned; a wave that needs one makes it test-first and says why.

**Tech Stack:** Python 3.12 + pytest (+ pytest-xdist), asar 1.91.

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, "Phase 3: Names, file layout and documentation". Milestones: 1 split by meaning; 2 name everything, most-called first, RAM with struct-style names; 3 one note per system; 4 headers in prose, counted by `progress.py`.

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`. Every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/`, `*.cdl` and Mesen logs are never committed. `tools/mesen/db_trace.lua` has the user's uncommitted change: never stage, commit, stash, restore or discard it. `.superpowers/` is never committed.
- Never work on `main`. The branch is `feature/phase3d-handlers-engine-menus`, from `feature/phase3c-enemies-and-bosses` at 4388846 (Phase 3c is not merged yet). All git work is done by a Sonnet agent.
- Research tasks run on Opus, do not commit, and are gated by `check_build` MATCH and their numbers; a Sonnet agent commits after review. A task that must change a tool does it test-first and says why.
- No code comments or docstrings. Explanations go in `docs/`.
- No new dependency without the user's approval in chat.
- Names: `snake_case` for routines and RAM; `UPPER_SNAKE` for constants, hardware registers and struct fields. Symbols are renamed only with `python -m tools.rename_symbols`.
- Naming is asm-only. No task may change a byte of `build/mmx.sfc` or of any shifted ROM. At the end of every task, rebuild and compare: `build/shifted_00.sfc` afdcece72957dde85f6ba7cd0723d7eda00cc150, `build/shifted_05.sfc` d67d98312305902a31a3b2da6b09b619ff83258f, `build/shifted_1A.sfc` 2bedf42a72f26a382227babd831cbf67f3a56a8c. A changed sha1 is a bug: stop and report it.
- check_build counts must not get worse: raw data refs at most 22; raw indirect, raw jumps, raw table words 0; data table words at least 1,100; long data table words at least 4,355; data pointer immediates at least 87; tables skipped 0; spc code bytes at least 2,518; spc pointer words at least 114; unplaced symbols 0. The named-operand counts are pinned exactly in `tests/test_check_build.py` (ram 5735 or as pinned at task start, struct 11332, index struct 230, index struct yield-dependent 110, and the rest as pinned); a task that changes one re-pins it and gives the before and after numbers with the reason.
- A wrong name still builds a matching ROM, so the byte check cannot catch it. Every naming rule that depends on the data bank, the direct page or an index register must name nothing when that value is unknown.
- A struct field (in any struct or variant) is added only when its meaning holds for every handler that struct is used in. A field is never added by analogy with another struct. A handler that reuses obj bytes gets a variant and a `direct_pages` hint, as `enemies.md` "Variants" describes.
- Names say what the code does. A real enemy, boss or object name (`enemy_mettaur`) needs evidence from the code (spawn stage, graphics set, behaviour, award), written in the note. Until then, name by list and type (`obj_1928_type_NN`, `enemy_type_NN`).
- Every named routine is named in a note under `docs/systems/`, and no note names a routine start only by address. Progress numbers in `docs/HISTORY.md` come from a fresh `python -m tools.progress` run.
- Suite time: full `python -m pytest` about 50 s on xdist on a quiet machine; this machine has measured 71-131 s for the same code. No task may add more than about 3 s, measured against a HEAD copy in alternating runs. Report the time at the end of every task.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied. Data Crystal and TASVideos text is never copied.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **A handler named for the wrong list.** A routine reached from two type tables (or from a type table and a direct `JSL`) must be named for what it does in all of them, or by its list only if one list owns it. Each Task 1 handler name cites the table entry that reaches it.
2. **A "spawned by" or "called by" credit that is wrong.** Phase 3c's review found about a dozen. Every credit in a note is checked against a traced call or spawn site before it is written.
3. **A sound or menu name that guesses the effect.** A sound routine is named for what it writes to the APU ports or the queue, not for the sound it is assumed to play; a menu routine for the screen state it handles, proved from the game mode tables.
4. **A password or save name that claims an encoding.** Names and notes for the password code describe the bytes it reads and writes; an encoding claim needs a worked example from the code (input digits to RAM values) in the note.
5. **A layout piece that splits a fall-through.** A piece boundary between a routine and the code it falls into must still match; check_build MATCH catches the bytes, and the reviewer checks that no piece starts in the middle of a named routine's body.

---

### Task 1: Research wave 19 — object type handlers in banks $01 and $02

**Files:**
- Modify: `symbols/rom.txt`, `symbols/ram.txt`, `config/structs.yaml`, `config/hints.yaml`, `config/layout.yaml`, `docs/systems/objects.md`, `docs/systems/enemies.md`, `docs/systems/weapons.md`, `docs/systems/stage_objects.md`, `docs/systems/ram_map.md`, `docs/ISSUES.md`, `docs/HISTORY.md`, `tests/test_check_build.py` (pins)

**Interfaces:**
- Consumes: every earlier tool, the variants from Phase 3c.
- Produces: handler names and variants that Tasks 2-3 and the C port use.

Scope:
- Every `code_01xxxx` and `code_02xxxx` that a type table in `asm/engine/object_types.asm` reaches (36 and 63 at plan time), with the routines its state tables reach.
- The first 100 routines of `python -m tools.name_queue --bank '$02' --limit 100` as it stands at the start of the task.
- Every bank $01/$02 routine a note names only by address.
- Rename the `code_00F3xx` stubs in `object_types.asm` that only `JSL` a handler and `RTS` to `<handler>_stub`, as `obj_1928_type_35_stub` already is.
- Layout pieces under `objects/`, `enemies/` or `items/`, one per handler or shared family, only for runs of named routines.
- Notes: each handler gets a row in the list's table in `objects.md`, `enemies.md`, `weapons.md` or `stage_objects.md` (what it does, its states, the variant it uses, what spawns it, its routines).
- `docs/HISTORY.md`: a wave 19 entry and the old file → new file table.

- [ ] **Step 1: Record the starting numbers**: `python -m tools.progress`, the check_build counts, the list of unnamed type-table targets and the bank $02 queue, saved in the scratchpad.
- [ ] **Step 2: Name, type and lay out**, MATCH after each batch.
- [ ] **Step 3: Write the notes and update `ram_map.md`.**
- [ ] **Step 4: Run the gate**: `python -m pytest`, `python -m tools.validate_hints` (prints nothing), `python tools/check_build.py` (MATCH), `python -m tools.report`, the three shifted ROMs. Re-pin the named-operand counts exactly.
- [ ] **Step 5: Report** the before and after numbers, every name added, and every name left out with the reason. A Sonnet agent commits: `Name and lay out the bank $01 and $02 object handlers`.

### Task 2: Research wave 20 — bank $04 helpers and bank $00 engine code

**Files:**
- Modify: `symbols/rom.txt`, `symbols/ram.txt`, `config/hints.yaml`, `config/layout.yaml`, `docs/systems/objects.md`, `docs/systems/collision.md`, `docs/systems/animation.md`, `docs/systems/camera.md`, `docs/systems/sound.md`, `docs/systems/stage_objects.md`, `docs/systems/screen.md`, `docs/systems/ram_map.md`, `docs/ISSUES.md`, `docs/HISTORY.md`, `tests/test_check_build.py` (pins)

**Interfaces:**
- Consumes: Task 1.
- Produces: engine names (stage load, scrolling, sound requests) the C port's main loop uses.

Scope:
- Every unnamed routine in bank $04 (`python -m tools.name_queue --bank '$04' --limit 200`, 133 at plan time).
- The first 100 routines of `python -m tools.name_queue --bank '$00' --limit 100` as it stands at the start of the task.
- The routines that write the APU ports ($2140-$2143) or the sound request queue in `sound.md`, wherever they are in banks $00-$04; name the request interface (`sound_play`, `music_play`, or what the code shows) and document its arguments.
- Every bank $00/$04 routine a note names only by address.
- Layout pieces under `engine/`, `objects/` or `sound/`, only for runs of named routines.
- `docs/HISTORY.md`: a wave 20 entry and the old file → new file tables.

- [ ] **Step 1: Record the starting numbers** as in Task 1, with both queues.
- [ ] **Step 2: Name, type and lay out**, MATCH after each batch.
- [ ] **Step 3: Write the notes and update `ram_map.md`.** `sound.md` gains a "Requests from the game" section: each entry point, its arguments, the RAM it writes, and its callers by system.
- [ ] **Step 4: Run the gate** as in Task 1.
- [ ] **Step 5: Report** as in Task 1. A Sonnet agent commits: `Name the bank $04 helpers and bank $00 engine code`.

### Task 3: Research wave 21 — menus, password and save in bank $01

**Files:**
- Modify: `symbols/rom.txt`, `symbols/ram.txt`, `config/hints.yaml`, `config/layout.yaml`, `docs/systems/option_and_password.md`, `docs/systems/pause_menu.md`, `docs/systems/stage_select.md`, `docs/systems/game_modes.md`, `docs/systems/text_box.md`, `docs/systems/ram_map.md`, `docs/ISSUES.md`, `docs/HISTORY.md`, `tests/test_check_build.py` (pins)

**Interfaces:**
- Consumes: Tasks 1-2.
- Produces: menu and password names the C port's front end uses.

Scope:
- The first 120 routines of `python -m tools.name_queue --bank '$01' --limit 120` as it stands at the start of the task.
- Every routine the game mode tables in `game_modes.md` reach for the title, option, password, stage select and pause screens, in any bank, that is still unnamed.
- The password code: the routine that turns the 8-digit entry into RAM (weapons, hearts, tanks, armor parts, stages cleared) and the one that builds the digits from RAM. Document the encoding in `option_and_password.md` with one worked example traced through the code.
- Every bank $01 routine a note names only by address.
- Layout pieces under `menus/` (for example `menus/password.asm`), only for runs of named routines.
- `docs/HISTORY.md`: a wave 21 entry and the old file → new file table.

- [ ] **Step 1: Record the starting numbers** as in Task 1.
- [ ] **Step 2: Name, type and lay out**, MATCH after each batch.
- [ ] **Step 3: Write the notes and update `ram_map.md`.**
- [ ] **Step 4: Run the gate** as in Task 1.
- [ ] **Step 5: Report** as in Task 1. A Sonnet agent commits: `Name and lay out the menus, password and save code`.

## After this plan

Later Phase 3 plans, in `name_queue` order: the rest of banks $00-$03, $07 and $08, the open tool items in `docs/ISSUES.md` (indexed struct fields through X, callees that return to their caller's caller), then Phase 4, the behavioural C port.

## Your part (in parallel)

- Boot `build/shifted_1A.sfc` and `build/shifted_05.sfc` as README "Relocation check" describes.
- Record a longer Mesen trace with `tools/mesen/db_trace.lua` (the password screen, a boss fight, a death) and send the log path. A password entry in the trace would let Task 3 check its encoding at run time.
