# Phase 3a: Naming Tools and the Engine Wave Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Give the generated asm the means to carry names: RAM, hardware register and struct field operands, a queue of what to name next, and files split by meaning. Then use them on the engine in bank $00.

**Architecture:**
- Today 160 of 12,068 labels have names. The 126 RAM names in `symbols/ram.txt` never reach the asm: every RAM operand is a raw number.
- Object handlers read their own fields through the direct page (`TCD` to a slot, then `lda.b $01`). So struct names need the tracer to follow the D register, the same way it already follows the data bank (`tools/trace.py`, `_step`).
- `asm/` is generated and never committed, because it holds ROM bytes. So "split by meaning" is done by a layout config that the emitter reads, not by moving hand-owned files.
- Tasks 1-4 are tools, each test-driven. Task 5 is a research wave that uses them on bank $00.
- Naming changes asm text only. Every byte, and every shifted ROM's sha1, stays the same.

**Tech Stack:** Python 3.12 + pytest (+ pytest-xdist), asar 1.91.

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, "Phase 3: Names, file layout and documentation". Milestones: 1 split by meaning; 2 name everything, smallest and most-called routines first, RAM with struct-style names (`obj_` fields); 3 one note per system; 4 headers in prose, counted by `progress.py`.

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`. Every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/`, `*.cdl` and Mesen logs are never committed.
- Never work on `main`. The branch is `feature/phase3a-naming-tools`, from main at ce8f4f2. All git work is done by a Sonnet agent.
- Test-driven for every tool change; new tests are run red first. The research task (Task 5) runs on Opus, does not commit, and is gated by `check_build` MATCH and its numbers; a Sonnet agent commits after review.
- No code comments or docstrings. Explanations go in `docs/`.
- No new dependency without the user's approval in chat.
- Names: `snake_case` for routines and RAM; `UPPER_SNAKE` for constants, which includes hardware registers and struct field offsets. Symbols are renamed only with `python -m tools.rename_symbols`.
- Naming is asm-only. No task may change a byte of `build/mmx.sfc` or of any shifted ROM. The 42 shifted-ROM sha1s in `docs/HISTORY.md` must not change. At the end of every task, rebuild these three and compare: `build/shifted_00.sfc` afdcece72957dde85f6ba7cd0723d7eda00cc150, `build/shifted_05.sfc` d67d9831, `build/shifted_1A.sfc` 2bedf42a. A changed sha1 is a bug: stop and report it.
- check_build counts must not get worse: raw data refs at most 22; raw indirect, raw jumps, raw table words 0; data table words at least 1,100; long data table words at least 4,355; data pointer immediates at least 87; tables skipped 0; spc code bytes at least 2,518; spc pointer words at least 114; unplaced symbols 0.
- Suite time: full `python -m pytest` about 50 s on xdist. No task may add more than about 3 s. Report the suite time at the end of every task.
- A wrong name still builds a matching ROM, so the byte check cannot catch it. Every naming rule that depends on the data bank or the direct page must name nothing when that value is unknown.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied. Data Crystal and TASVideos text is never copied. Hardware register names are the standard SNES ones (`INIDISP`, `NMITIMEN`, ...).
- `CLAUDE.md` lines for a new hint key, tool or config file are updated in the task that adds it (ruling P1 from Phase 2i), and the final report lists them for the user.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **A $7F data bank.** With DB = $7F, `lda.w $1F0C` reads $7F:1F0C, not the low-RAM mirror. A name from the $7E table there is wrong but builds. Test in Task 1.
2. **Hardware names when DB = $7E.** With DB = $7E, `sta.w $2100` writes WRAM, not `INIDISP`. Test in Task 1.
3. **Object field offsets read through X.** `lda.w $000A,x` with X pointing at a slot is a struct field, not `wram_scratch+$0A`. Indexed absolute operands below $0100 are never given RAM names. Test in Task 1.
4. **D after a call.** A callee that ends with a different D (an unmatched `PLD` or a `TCD`) must leave D unknown after the `JSR`/`JSL`. It must not carry the caller's struct forward. Test in Task 2.
5. **Tools that read `asm/bank_XX.asm` after the split.** `shift_build`, `tests/conftest.py` `asm_lines` and the shift tests read bank files as one list of lines. After Task 4 a bank file is an `org` plus `incsrc` lines. Each reader must see the same lines as before, and the shifted ROMs must keep their sha1s. Test in Task 4.

---

### Task 1: RAM and hardware register operands

**Files:**
- Create: `tools/hardware.py`
- Modify: `tools/emit.py`, `tools/check_build.py`, `CLAUDE.md` (Gate line: new count lines)
- Test: `tests/test_emit.py`, `tests/test_hardware.py`, `tests/test_check_build.py`

**Interfaces:**
- Consumes: `Symbols.name_for(addr)`, `Symbols.size_for(name)` (`tools/symbols.py`); the data bank at an instruction as the emitter already reads it for data refs (`cm.db_at` or its current name in `tools/trace.py`).
- Produces: `HARDWARE: dict[int, str]` in `tools/hardware.py`, mapping $2100-$21FF and $4200-$43FF register addresses to names, with the DMA channel registers as `DMAPn`, `BBADn`, `A1TnL`, `A1TnH`, `A1Bn`, `DASnL`, `DASnH`, `DASBn`, `A2AnL`, `A2AnH`, `NTRLn` for n = 0-7. `ram_operand(sym, addr, db, mode) -> str | None` and `hardware_operand(addr, db, mode) -> str | None` in `tools/emit.py`. `emitted.ram_operands` and `emitted.hardware_operands` counts.

Rules for an operand of an absolute (`.w`) or long (`.l`) mode instruction that is not already a ROM or data ref:
- Long, bank $7E or $7F: look up the 24-bit address.
- Absolute, below $2000, DB known and in $00-$3F, $7E or $80-$BF: look up $7E:addr. DB = $7F: look up $7F:addr. DB unknown: no name.
- Absolute, $2000-$FFFF, DB = $7E or $7F: look up $7E:addr or $7F:addr.
- Indexed absolute (`,x` or `,y`) below $0100: no RAM name.
- A hit is the symbol whose range (start, start+size) holds the address. It is written as `name` at the start and `name+k` inside. A symbol with no size covers only its start byte.
- Hardware: absolute $2100-$21FF or $4200-$43FF with DB known and in $00-$3F or $80-$BF, or long $00-$3F/$80-$BF:$2100-$43FF, is written by its `HARDWARE` name.
- The definitions go out as `name = $BBAAAA` lines, RAM names at the top of `main.asm` and hardware names in a generated `asm/hardware.asm` that `main.asm` includes first. asar 1.91 accepts `lda.w name` with a 24-bit value and keeps the low 16 bits, as checked on 2026-12-18.

- [ ] **Step 1: Write the failing tests**

In `tests/test_emit.py`, using a small hand-built codemap the way the existing emit tests do:
- `test_absolute_low_ram_operand_uses_ram_name`: DB $00, `lda.w $1F0C`, a RAM symbol at $7E:1F0C → the line is `lda.w wram_test`.
- `test_absolute_operand_inside_sized_symbol_uses_offset`: symbol $7E:0030 size 4, `sta.w $0032` → `sta.w wram_test+2`.
- `test_db_7f_reads_bank_7f_names`: DB $7F, `lda.w $1F0C`, names at $7E:1F0C and $7F:1F0C → the $7F name.
- `test_unknown_db_leaves_low_ram_operand_numeric`: DB unknown → `lda.w $1F0C`.
- `test_indexed_operand_below_0100_is_not_named`: DB $00, `lda.w $000A,x`, a symbol covering $7E:0000-$000F → `lda.w $000A,x`.
- `test_long_ram_operand_uses_name`: `lda.l $7E1F0C` → `lda.l wram_test`.
- `test_hardware_operand_named_in_system_bank`: DB $80, `sta.w $2100` → `sta.w INIDISP`.
- `test_hardware_operand_not_named_when_db_is_7e`: DB $7E, `sta.w $2100` → `sta.w $2100`, or the $7E:2100 RAM name if one exists.
- `test_named_operands_assemble_to_same_bytes`: assemble one emitted bank with names through asar and compare bytes with the numeric version.

In `tests/test_hardware.py`: `test_hardware_table_has_core_registers` asserts `HARDWARE[0x2100] == "INIDISP"`, `HARDWARE[0x4200] == "NMITIMEN"`, `HARDWARE[0x420B] == "MDMAEN"`, `HARDWARE[0x4300] == "DMAP0"`, `HARDWARE[0x4372] == "A1T7H"`, and that every name is UPPER_SNAKE (letters, digits, underscores).

In `tests/test_check_build.py`: the real-ROM output has `ram operands named: N` and `hardware operands named: M` lines with N > 0 and M > 0.

- [ ] **Step 2: Run them and watch them fail**

Run: `python -m pytest tests/test_emit.py tests/test_hardware.py tests/test_check_build.py -n 0 -k "ram or hardware or operand"`
Expected: FAIL (no `tools.hardware`, numeric operands).

- [ ] **Step 3: Implement `tools/hardware.py`, `ram_operand`, `hardware_operand`, the definitions output and the two count lines**

- [ ] **Step 4: Run the gate**

Run: `python -m pytest`, then `python tools/check_build.py`.
Expected: all pass. MATCH. Write down the two new counts and pin them as floors in `tests/test_check_build.py`.

- [ ] **Step 5: Commit** (Sonnet agent) `Name RAM and hardware register operands`

### Task 2: Direct page tracking and structs

**Files:**
- Create: `config/structs.yaml`, `tools/structs.py`
- Modify: `tools/trace.py`, `tools/hints.py`, `tools/validate_hints.py`, `tools/emit.py`, `tools/rename_symbols.py`, `CLAUDE.md` (Hint keys: `direct_pages`; Layout: `config/structs.yaml`)
- Test: `tests/test_trace.py`, `tests/test_structs.py`, `tests/test_emit.py`, `tests/test_hints.py`, `tests/test_rename_symbols.py`

**Interfaces:**
- Consumes: the data bank stack machinery in `tools/trace.py` (`_step`, `_track`, callee summaries).
- Produces:
  - `cm.direct_page: dict[int, int | str]`: at each instruction, D as a number or a struct name. Absent means unknown.
  - Hint key `direct_pages` with entries `{at, value}` or `{at, struct}`. It forces D from that instruction on, along the flow, until D changes.
  - `config/structs.yaml`: `structs: {<name>: {base: <int or null>, fields: [{name, offset, size}]}}`. A struct with a `base` is matched when D equals that value. `base: null` is used only through `direct_pages` hints.
  - `load_structs(path) -> dict[str, Struct]` in `tools/structs.py`, with `Struct.field_at(offset) -> tuple[str, int] | None` returning the field name and the offset inside it.
  - `emitted.struct_operands` count, printed by check_build as `struct operands named: N`.

D tracking rules, alongside the data bank:
- `PEA #v` then `PLD` gives D = v. `PHD` pushes D. `PLD` pops it. `TCD` gives D = the tracked immediate in A if there is one, otherwise unknown. `TDC` and `PHD`/`PLA` change nothing.
- A routine entry's D is the meet of its callers' D (equal values stay, different values become unknown), as for the data bank.
- After a `JSR`/`JSL`, D is unchanged only if the callee's summary says it returns with the D it was entered with: no `TCD`, and every `PLD` restores a `PHD` from the same routine. Otherwise D becomes unknown.
- Direct-mode operands (`direct`, `direct_x`, `direct_y` and the indirect direct modes) are named when D is a struct, or a number that matches a struct `base`. The name is the field: `FIELD` or `FIELD+k`. D = 0 uses the RAM names of Task 1. Any other D: no name.
- Field names are UPPER_SNAKE and start with the struct's prefix (`OBJ_` for `obj`). The definitions go out as `NAME = $NN` lines in a generated `asm/structs.asm`, included after `hardware.asm`.
- `rename_symbols` renames struct fields too (`OBJ_FOO=OBJ_BAR`), in `config/structs.yaml` and in `docs/`.

- [ ] **Step 1: Write the failing tests**
- `tests/test_trace.py`:
  - `test_pea_pld_sets_direct_page`: `PEA $0BA8; PLD; LDA $01` → D $0BA8 at the `LDA`.
  - `test_phd_pld_pair_restores_direct_page`: D known, then `PHD`, `PEA`, `PLD`, ..., `PLD` → the first D again.
  - `test_callee_that_changes_d_leaves_it_unknown_after_call`: a callee that does `PEA $1000; PLD; RTS` → D unknown after the `JSR`.
  - `test_callee_that_restores_d_keeps_it_after_call`: a callee that does `PHD; PEA; PLD; PLD; RTS` → D kept.
  - `test_entry_d_is_meet_of_callers`: two callers with D $0BA8 and $0E68 → the callee's D is unknown.
  - `test_direct_pages_hint_forces_struct`: a hint `{at, struct: obj}` → D is `"obj"` from that instruction on.
- `tests/test_structs.py`: `test_field_at_finds_inner_offset` (field X_POS at 5, size 2: `field_at(6) == ("OBJ_X_POS", 1)`); `test_struct_rejects_overlapping_fields`; `test_field_names_must_carry_prefix`.
- `tests/test_emit.py`: `test_direct_operand_uses_struct_field` (D `"obj"`, `lda.b $01` → `lda.b OBJ_STATE`); `test_direct_operand_unknown_d_stays_numeric`; `test_direct_operand_d_zero_uses_ram_name`.
- `tests/test_hints.py`: `direct_pages` loads; an entry with both `value` and `struct` is an error; an unknown struct is an error.
- `tests/test_rename_symbols.py`: `test_rename_struct_field` updates `config/structs.yaml`.

- [ ] **Step 2: Run them and watch them fail**

Run: `python -m pytest tests/test_trace.py tests/test_structs.py tests/test_emit.py tests/test_hints.py tests/test_rename_symbols.py -n 0`
Expected: the new tests FAIL.

- [ ] **Step 3: Implement the tracking, the config, the emitter rule, the hint key and the rename**

Seed `config/structs.yaml` with `obj` (`base: null`) holding the fields from `docs/systems/objects.md` "Slot fields": `OBJ_ACTIVE` +$00 size 1, `OBJ_STATE` +$01 1, `OBJ_SUB_STATE` +$02 1, `OBJ_X_SUB` +$04 1, `OBJ_X_POS` +$05 2, `OBJ_Y_SUB` +$07 1, `OBJ_Y_POS` +$08 2, `OBJ_TYPE` +$0A 1, `OBJ_PARAM` +$0B 1, `OBJ_SPAWN_FLAG_ADDR` +$0C 2, `OBJ_SCREEN_FLAGS` +$0E 1, `OBJ_ATTR` +$11 1, `OBJ_SPRITE_LIST` +$12 1. Add one `direct_pages` hint for the handler call in `objects_update_all` ($00:D1ED), found by reading the routine, so the count is above 0.

- [ ] **Step 4: Run the gate**

Run: `python -m pytest`, `python -m tools.validate_hints` (prints nothing), `python tools/check_build.py`.
Expected: all pass, MATCH, `struct operands named` above 0. Pin it as a floor.

- [ ] **Step 5: Commit** (Sonnet agent) `Track the direct page and name struct fields`

### Task 3: Name queue and routine progress

**Files:**
- Create: `tools/name_queue.py`
- Modify: `tools/progress.py`, `tools/report.py` if it renders the progress table, `CLAUDE.md` (Commands and Layout)
- Test: `tests/test_name_queue.py`, `tests/test_progress.py`

**Interfaces:**
- Consumes: `trace_project(rom, root)` codemap (instructions, entries, labels); `load_symbols`.
- Produces:
  - `routines(cm) -> dict[int, Routine]`. A routine is every `JSR`/`JSL` target, every jump table or code table target and every hint entry. `Routine` has `addr`, `size` (bytes of placed instructions reached from the entry before an `RTS`/`RTL`/`RTI`, without following calls), `callers` (the number of call sites), and `callees` (a set of addresses).
  - `queue(cm, symbols, bank=None) -> list[Routine]`: unnamed routines sorted by callers descending, then size ascending, then address.
  - CLI `python -m tools.name_queue [--bank $BB] [--limit N]` prints `code_BBAAAA  size  callers  named callees/callees` per line, `--limit` default 30.
  - `progress()` gains the keys `routines`, `named_routines` and `documented_routines`, printed as table rows "Routines", "Named routines" and "Documented routines".

- [ ] **Step 1: Write the failing tests**
- `tests/test_name_queue.py`:
  - `test_routine_size_stops_at_return_and_does_not_follow_calls`;
  - `test_queue_orders_most_called_first_then_smallest`: three routines with callers 5/5/2 and sizes 10/4/1 → order sizes 4, 10, 1;
  - `test_queue_skips_named_routines`;
  - `test_bank_filter`;
  - `test_cli_prints_limit_lines`.
- `tests/test_progress.py`: `test_progress_counts_routines` (a codemap with 3 routines, one named and one of those named in a doc → 3/1/1).

- [ ] **Step 2: Run them and watch them fail**

Run: `python -m pytest tests/test_name_queue.py tests/test_progress.py -n 0`
Expected: FAIL.

- [ ] **Step 3: Implement**

- [ ] **Step 4: Run the gate**

Run: `python -m pytest`, `python tools/check_build.py`, `python -m tools.name_queue --bank '$00' --limit 10`.
Expected: all pass, MATCH, ten lines. Put the routine counts in the report.

- [ ] **Step 5: Commit** (Sonnet agent) `Add the name queue and routine progress`

### Task 4: Layout by meaning

**Files:**
- Create: `config/layout.yaml`, `tools/layout.py`
- Modify: `tools/emit.py`, `tools/shift_build.py`, `tests/conftest.py` (`asm_lines`), `tools/report.py` (file layout table in `docs/COVERAGE.md`), `README.md` (where it names `asm/bank_XX.asm`), `CLAUDE.md` (Layout)
- Test: `tests/test_layout.py`, `tests/test_emit.py`, `tests/test_shift_build.py`

**Interfaces:**
- Consumes: the per-bank line lists the emitter builds today, before it writes `bank_XX.asm`.
- Produces:
  - `config/layout.yaml`: `files: [{path: engine/task_scheduler.asm, start: task_scheduler, end: <name or $BB:AAAA>}]`. `start` is a symbol or address; `end` is exclusive. Both are in the same bank.
  - `load_layout(path, symbols) -> list[Piece]`, `Piece(path, bank, start, end)`. It refuses overlapping pieces, a piece across banks, a path that is not lower-case `dir/name.asm` with `snake_case` parts, a path named `bank_XX.asm` or `main.asm`, and two pieces with one path.
  - `split_bank(bank, lines, pieces) -> tuple[list[str], dict[str, list[str]]]`: returns the bank file's lines and each piece's lines. A piece starts at the line of the label for `start` and ends before the label line for `end`. If that label line does not exist, the error names the address. The bank file keeps its `org` line and every line outside the pieces, with `incsrc "<path>"` in place of each piece.
  - `bank_view(asm_dir, bank) -> list[str]`: reads `bank_XX.asm` and inlines each `incsrc` once, giving the same list of lines the emitter had before the split. `shift_build` and `asm_lines` read banks only through `bank_view`. `assemble_lines` copies the whole `asm/` tree, subfolders included.
  - `docs/COVERAGE.md` gets a "File layout" table: path, bank, start, end, bytes.

- [ ] **Step 1: Write the failing tests**
- `tests/test_layout.py`:
  - `test_split_bank_replaces_piece_with_incsrc`;
  - `test_bank_view_inverts_split`: `bank_view` after writing equals the original lines, for two pieces and lines between them;
  - `test_start_without_label_line_is_refused`;
  - `test_overlapping_pieces_are_refused`;
  - `test_piece_across_banks_is_refused`;
  - `test_bad_path_is_refused` for `Engine/X.asm`, `bank_00.asm`, `main.asm` and `engine/x.txt`.
- `tests/test_emit.py`: `test_split_layout_assembles_to_same_bytes`, with a two-piece layout through asar.
- `tests/test_shift_build.py`: `test_shift_with_layout_keeps_sha1`. With a temporary layout of two pieces in bank $00, the `$00:8000` shift gives sha1 `afdcece72957dde85f6ba7cd0723d7eda00cc150`. Put it in the existing threaded shift fixture, so it adds no serial build time.

- [ ] **Step 2: Run them and watch them fail**

Run: `python -m pytest tests/test_layout.py tests/test_emit.py tests/test_shift_build.py -n 0 -k "layout or split or bank_view"`
Expected: FAIL.

- [ ] **Step 3: Implement.** Commit `config/layout.yaml` with `files: []`, so that the real build does not change yet.

- [ ] **Step 4: Run the gate**

Run: `python -m pytest`, `python tools/check_build.py`, then `python -m tools.shift_build --at '$00:8000' --out build/shifted_00.sfc` and compare its sha1 with the pinned value.
Expected: all pass, MATCH, same sha1.

- [ ] **Step 5: Commit** (Sonnet agent) `Split asm files by a layout config`

### Task 5: Research wave 14 — the engine in bank $00

**Files:**
- Modify: `symbols/rom.txt`, `symbols/ram.txt` (only through `rename_symbols` for renames; new names are added as lines), `config/structs.yaml`, `config/hints.yaml` (`direct_pages`), `config/layout.yaml`, `docs/systems/*.md`, `docs/HISTORY.md`, `tests/test_check_build.py` (floors)
- Create: `docs/systems/ram_map.md`

**Interfaces:**
- Consumes: Tasks 1-4.
- Produces: names, struct fields, layout pieces and notes that later waves build on.

Scope:
- Name the first 80 routines of `python -m tools.name_queue --bank '$00' --limit 80`, as it stands at the start of the task, plus every bank $00 routine that a note in `docs/systems/` names only by address.
- Name the RAM those routines read and write, in `symbols/ram.txt` with sizes.
- Find the D the object handlers run with and add `direct_pages` hints so `obj` fields are named in every handler the dispatcher reaches through a hint. Add fields to `obj` only when a note says what they do.
- Add a `player` struct with `base: 0x0BA8` for the fields `player_update` reads, naming only fields a note explains.
- Add layout pieces for bank $00 under `engine/`:
  - `engine/reset.asm`, `engine/interrupts.asm`, `engine/task_scheduler.asm`, `engine/dma.asm`, `engine/palette.asm`, `engine/objects.asm`, `engine/game_modes.asm`;
  - more files only where a run of named routines shares one system.
- Each named routine is named in a note under `docs/systems/`, one note per system. A routine counts as documented when a note names it, so `progress.py` counts it.
- `docs/systems/ram_map.md` lists every named RAM range by address, with the note that explains it.
- `docs/HISTORY.md` gets a Phase 3a entry and a table of old file → new file for bank $00.

- [ ] **Step 1: Record the starting numbers**: `python -m tools.progress` (routines, named, documented), the check_build counts, and `python -m tools.name_queue --bank '$00' --limit 80` saved to the task report.
- [ ] **Step 2: Name, type and lay out**, re-running `python tools/check_build.py` after each batch; MATCH every time.
- [ ] **Step 3: Write the notes and `ram_map.md`.**
- [ ] **Step 4: Run the gate**: `python -m pytest`, `python -m tools.validate_hints` (prints nothing), `python tools/check_build.py` (MATCH), `python -m tools.report`, and rebuild `build/shifted_00.sfc` (same sha1). Pin new floors for `ram operands named`, `hardware operands named` and `struct operands named` in `tests/test_check_build.py`.
- [ ] **Step 5: Report** the before and after numbers, every name added and every name left out with the reason. A Sonnet agent commits: `Name and lay out the bank $00 engine`.

## After this plan

Later Phase 3 plans run the same wave per system, with the order set by `name_queue`:
- the player state machine and weapons (bank $01 and its callers);
- objects and enemy AI (banks $02-$04);
- bosses;
- stage loading and scrolling;
- collision;
- menus and passwords;
- the sound driver interface.

Indexed struct fields read through X (`lda.w $000A,x` with X at a slot) and SRAM names ($70:xxxx) are left for a later tool task; `docs/ISSUES.md` gets one line each.

## Your part (in parallel)

- Play `build/shifted_00.sfc`, `build/shifted_1A.sfc` and `build/shifted_05.sfc` as README "Relocation check" describes.
- Run `tools/mesen/db_trace.lua` when you can, and send the log path.
