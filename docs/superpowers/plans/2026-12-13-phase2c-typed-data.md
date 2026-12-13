# Phase 2c: Typed Data References Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make code-to-data references in ROM symbolic, so one routine in bank `$01` can grow by one byte and the ROM still boots.

**Architecture:** Phase 2b made every code-to-code reference a label. What still pins addresses is data: about 110 data-bank and long reads into bank `$01`, pointers written into object fields, and data pointer tables still written as `db`. The tracer learns the data bank register (DB) from the `PHK`/`PHB`/`PEA`/`PHA` … `PLB` patterns the game uses (127 `PLB`s in traced code), the emitter writes ROM data operands as `data_BBAAAA` labels when DB is known, and a new hint types data pointer tables. A research wave types the bank `$01` data, and a shift tool builds a ROM with one `nop` inserted so a person can boot it. The tasks open with the clean-ups the Phase 2b review asked for before more research. The SPC700 driver and asset extraction move to Phase 2d.

**Tech Stack:** Python 3.12 + pytest, asar 1.91, Snes9x or Mesen2 (person boots the shifted ROM).

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, Phase 2 milestones 2 ("Data is typed", pointer tables only) and 4 ("Relocatable build").

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`; every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/` and `*.cdl` are never committed.
- Never work on `main`; branch is `feature/phase2c-typed-data`. Git work by a Sonnet agent.
- Test-driven for every tool change, new tests run red first; research tasks are gated by `check_build` MATCH and the report numbers instead.
- No code comments or docstrings; explanations go in `docs/`.
- Hints use `"$BB:AAAA"` address strings. Unused hints are investigated, and removed only when wrong.
- Labels sit at canonical addresses (bank bit 23 clear). An operand with bit 23 set is written `label|$800000`; a 16-bit use of a label in another bank is written `label&$FFFF`.
- A reference whose target is unknown (DB unknown, target not in ROM) stays a number. Code bytes must not drop below 192,568.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **DB unknown at a read.** A ROM-range absolute operand where DB is unknown stays a number and is counted. Test in Task 4 and Task 5.
2. **Two DB values meet.** An instruction reached with two different DB values gets DB unknown. Test in Task 4.
3. **Data target inside an instruction.** A data reference that lands inside a placed instruction is written as that instruction's label plus an offset, never as a new label that splits it. Test in Task 5.
4. **Data label inside a `db` run.** Splitting a `db` line at a new label leaves the bytes unchanged. Test in Task 5.
5. **Same hint in both hint files.** The same address in `hints.yaml` and `hints_generated.yaml` is an error. Test in Task 1.

---

### Task 1: Generated hints in their own file, with a validator

**Files:**
- Create: `config/hints_generated.yaml`, `tools/validate_hints.py`, `tests/test_validate_hints.py`
- Modify: `tools/hints.py`, `tools/trace.py` (`trace_project`), `config/hints.yaml`, `CLAUDE.md`
- Test: `tests/test_hints.py`

**Interfaces:**
- Produces: `load_project_hints(root) -> Hints` merging `config/hints.yaml` and, if present, `config/hints_generated.yaml`; a section key present in both raises `ValueError` naming the address and both files.
- Produces: `validate(rom, hints, cm) -> list[Problem]`, `Problem(kind: str, at: int, detail: str)`, kinds `operand_mismatch`, `table_too_long`, `bad_target`, `target_mid_instruction`; CLI `python -m tools.validate_hints` prints one line per problem and exits 1 if any.

- [ ] **Step 1: Write the failing tests**

```python
def test_merge_two_files(tmp_path):
    assert len(load_project_hints(tmp_path).jump_tables) == 2

def test_same_address_in_both_files_errors(tmp_path):
    with pytest.raises(ValueError, match=r"\$00:8010"):
        load_project_hints(tmp_path)

def test_table_running_past_lowest_target_flagged():
    assert [p.kind for p in validate(rom, hints, cm)] == ["table_too_long"]

def test_target_decoding_to_brk_flagged():
    assert validate(rom, hints, cm)[0].kind == "bad_target"

def test_real_hints_validate_clean():
    assert validate(real_rom, real_hints, real_cm) == []
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement; move the 278 generated jump tables (the entries added in commit 67cdecb, minus the 5 hand-set counts, which stay in `hints.yaml`) into `config/hints_generated.yaml`. Table length is bounded by the lowest target; a hand-set count shorter than that is allowed.**
- [ ] **Step 4: Full suite, check_build MATCH, `python -m tools.validate_hints` clean; add the command to CLAUDE.md.**
- [ ] **Step 5: Commit, including this plan file.**

### Task 2: Emitter clean-up and zero raw jumps

**Files:**
- Modify: `tools/emit.py`, `tools/trace.py`, `tools/check_build.py`, `tools/report.py`
- Test: `tests/test_emit.py`, `tests/test_trace.py`

**Interfaces:**
- Produces: `emit()` split into `_place(rom, cm) -> placed`, `_select_tables(cm, placed) -> tables`, `_render_bank(...) -> list[str]`; output unchanged on the real ROM.
- Produces: a JSR/JMP/JSL/JML target inside a placed instruction written `label+N`; `raw_jumps` counts only targets outside any placed instruction.
- Produces: entries of a skipped table added to `raw_table_words`; `tables skipped: N` printed by check_build and in the report.
- Produces: in the trace, two uses of one table address with different counts keep the larger count.

- [ ] **Step 1: Write the failing tests**

```python
def test_jsr_into_mid_instruction_uses_label_offset():
    assert "jsr.w code_008010+1" in text and assembled == original
    assert written.raw_jumps == 0

def test_skipped_table_entries_count_as_raw():
    assert written.raw_table_words == 2

def test_shared_table_keeps_larger_count():
    assert cm.tables[0x8020].count == 4

def test_real_rom_output_unchanged_by_split():
    assert emitted_text == text_before_split
```

- [ ] **Step 2: Run them; they fail (the last one is written against the pre-split emitter's output, captured in the test's setup).**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Full suite, check_build MATCH, real `raw jumps: 0`.**
- [ ] **Step 5: Commit.**

### Task 3: Faster real-ROM tests

**Files:**
- Modify: `tests/conftest.py`, `tests/test_check_build.py`, `tests/test_report.py`, `CLAUDE.md`

**Interfaces:**
- Produces: a session-scoped fixture `real_check` that runs trace, emit and asar once and is shared by every real-ROM test; the duplicate real check-build test is merged.

- [ ] **Step 1:** Measure `python -m pytest -q --durations=10` and record the top entries.
- [ ] **Step 2:** Add the fixture and route the real-ROM tests through it; no assertion is dropped.
- [ ] **Step 3:** Full suite passes; total time at most 60% of the Step 1 time. Update the time in CLAUDE.md.
- [ ] **Step 4:** Commit.

### Task 4: Track the data bank register

**Files:**
- Modify: `tools/trace.py`, `tools/hints.py`
- Test: `tests/test_trace.py`, `tests/test_hints.py`

**Interfaces:**
- Produces: `CodeMap.data_bank: dict[int, int | None]`, the DB value (raw byte, bit 7 kept) in force at each instruction, `None` when unknown.
- Produces: hint section `data_banks: {"$BB:AAAA": "$BB"}` setting DB at an instruction.

Rules: entries start unknown; `PHK` pushes the instruction's bank; `PHB` pushes the current DB; `PEA` pushes two bytes, high first; `PHA` after `LDA #imm` in 8-bit A pushes the immediate; `PLB` pops one byte into DB (unknown if the byte is unknown); `MVN`/`MVP` set DB to their destination bank; a call passes the caller's DB to the callee and the caller keeps its DB after the return; two different values meeting at one instruction give `None`.

- [ ] **Step 1: Write the failing tests**

```python
def test_phk_plb_sets_instruction_bank():
    assert cm.data_bank[0x018005] == 0x01

def test_lda_pha_plb_sets_immediate():
    assert cm.data_bank[0x008006] == 0x86

def test_pea_plb_takes_low_byte_first():
    assert cm.data_bank[0x008004] == 0x7E and cm.data_bank[0x008005] == 0x86

def test_two_values_meet_unknown():
    assert cm.data_bank[0x008020] is None

def test_mvn_sets_destination_bank():
    assert cm.data_bank[0x008004] == 0x7F

def test_data_banks_hint_sets_value():
    assert cm.data_bank[0x008000] == 0x05
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement as a second pass over the finished trace, so instrs, flags, labels, stops and conflicts are unchanged.**
- [ ] **Step 4: Full suite, check_build MATCH; record in the report how many instructions with ROM-range absolute operands have DB known.**
- [ ] **Step 5: Commit.**

### Task 5: Data labels

**Files:**
- Modify: `tools/emit.py`, `tools/check_build.py`, `tools/report.py`
- Test: `tests/test_emit.py`

**Interfaces:**
- Consumes: `CodeMap.data_bank` from Task 4.
- Produces: non-jump absolute operands (`absolute`, `absolute_x`, `absolute_y`) with DB a ROM bank and operand ≥ `$8000`, and `long`/`long_x` operands into ROM, written as labels: `data_BBAAAA` when the target is not inside a placed instruction (the label is inserted into the `db` run, splitting the line), `code_label+N` when it is. `Emitted.raw_data_refs` counts ROM-range absolute operands left as numbers; check_build prints `raw data refs: N`; report key `raw_data_refs`.

- [ ] **Step 1: Write the failing tests** (asar round trip in each)

```python
def test_lda_abs_x_into_rom_data_labelled():
    assert "lda.w data_01A000,x" in text and assembled == original

def test_long_read_mirror_bank():
    assert "lda.l data_01A000|$800000" in text

def test_data_label_splits_db_line():
    assert "data_01A003:" in text and assembled == original

def test_data_ref_inside_instruction_uses_code_offset():
    assert "code_018010+1" in text and "data_018011" not in text

def test_unknown_db_stays_number():
    assert "lda.w $A000,x" in text and written.raw_data_refs == 1

def test_wram_operand_untouched():
    assert "lda.w $1F80" in text
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement. DB `$7E`/`$7F` and operands below `$8000` with DB in `$00`-`$3F`/`$80`-`$BF` (WRAM and registers) are not ROM and stay numbers without counting.**
- [ ] **Step 4: Full suite, check_build MATCH; record the real `raw data refs` count, total and inside bank `$01`.**
- [ ] **Step 5: Commit.**

### Task 6: Research wave 5 — data used by bank $01

Research task, run on Opus, no commits by the researcher; a Sonnet agent commits after review.

**Files:**
- Modify: `config/hints.yaml`, `symbols/*.txt`, `docs/HISTORY.md`, `docs/COVERAGE.md`, relevant `docs/systems/*.md`
- Create: `docs/systems/data_tables.md`

- [ ] **Step 1:** List every raw data ref and every ROM-pointer immediate that targets bank `$01` (from Task 5 counts and `tools.suggest`).
- [ ] **Step 2:** Resolve each with a `data_banks` hint where DB is set in a way the tracer cannot follow, or a `data_tables` hint (`{table, count, bank, stride?, long?}`, add it to `tools/hints.py` with a test first if missing, emitted as `dw data_…`/`dl data_…`) for pointer tables; confirm each by reading the code.
- [ ] **Step 3:** Document the object-field pointers (`+$1A`, `+$1C`, `+$20`) in `docs/systems/objects.md`: what each points to and in which bank.
- [ ] **Step 4:** Write `docs/systems/data_tables.md`: each typed table, what it holds, who reads it, still untyped.
- [ ] **Step 5:** Report, pytest, check_build, validate_hints; dated HISTORY line with raw data refs before/after.

Stop when raw data refs into bank `$01` are zero, or each remaining one is listed with the reason.

### Task 7: The one-nop shift build

**Files:**
- Create: `tools/shift_build.py`, `tests/test_shift_build.py`
- Modify: `CLAUDE.md`, `README.md`

**Interfaces:**
- Produces: `shift_build(rom, root, at: int, out: str) -> ShiftResult(ok: bool, reason: str)`; CLI `python -m tools.shift_build --at '$01:AAAA' [--out build/shifted.sfc]`. It emits the asm, inserts a `nop` before the instruction at `at`, removes one byte of the trailing `db` free space in that bank, assembles, and writes the ROM. It fails with a clear reason when the bank has no trailing free byte or asar reports an error.

- [ ] **Step 1: Write the failing tests**

```python
def test_shift_moves_following_code_by_one(tmp_path):
    assert out_bytes[pc + 1:pc + 4] == original[pc:pc + 3]

def test_shift_updates_label_reference(tmp_path):
    assert the_jsr_operand_in_out == target_addr + 1

def test_no_free_space_reports_reason(tmp_path):
    assert not result.ok and "free space" in result.reason
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Full suite, check_build MATCH. Build `build/shifted.sfc` with `--at` at the first routine of bank `$01`; add a README section "Relocation check" telling a person to boot it in Snes9x, play the intro stage, and report what breaks.**
- [ ] **Step 5: Commit.**

## After this plan (Phase 2d)

- SPC700 sound driver disassembly in `asm/spc/`.
- Assets (graphics, tilemaps, palettes, level layouts) extracted by `tools/extract_assets.py` and re-inserted by `incbin`.
- Typed data for the remaining banks, until a shift anywhere in the ROM boots.

## Your part (in parallel)

Boot `build/shifted.sfc` after Task 7 and play the intro stage. A Mesen2 code/data log (`python -m tools.import_cdl build/mmx.cdl`) also shows which data the game reads, and a breakpoint at `$02:E99F` with item type 9 on screen tells us whether the crash path found in wave 3 is reachable.
