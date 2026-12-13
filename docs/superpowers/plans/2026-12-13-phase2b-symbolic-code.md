# Phase 2b: Symbolic Code References Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make every reference from traced code to traced code a label in the emitted asm, and push coverage into the object engine, while the build keeps matching.

**Architecture:** Today the emitter writes labels only for branches. `JSR`, `JMP`, `JSL`, `JML`, jump-table words and code-pointer immediates are still raw numbers, so moving any routine would break the ROM. This phase records every table the trace used in the `CodeMap`, then teaches the emitter to write those references as label expressions that assemble to the same bytes, and counts what is still raw. Two research waves then follow the largest open stops: the object-type dispatch tables at `$00:D2CD`-`$00:D544` that lead into banks `$01`-`$03`, and the remaining bank `$04` tables. Typed data, asset extraction, the SPC700 driver and the one-`nop` relocation proof move to Phase 2c, because they need data tables typed first.

**Tech Stack:** Python 3.12 + pytest, asar 1.91.

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, Phase 2 milestones 1 ("Every reachable instruction is text") and 4 ("Relocatable build"), code references only.

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`; every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/` and `*.cdl` are never committed.
- Never work on `main`; branch is `feature/phase2b-symbolic-code`. Git work by a Sonnet agent.
- Test-driven for every tool change; research tasks are gated by `check_build` MATCH and the report numbers instead.
- No code comments or docstrings; explanations go in `docs/`.
- Hints in `config/hints.yaml` use `"$BB:AAAA"` address strings. Unused hints are investigated, and removed only when wrong.
- Labels sit at canonical addresses (bank bit 23 clear). A reference whose original operand has bit 23 set is written `label|$800000`.
- A reference whose target is not a placed instruction start stays a number. Code bytes must not drop below 38,050.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **Mirror bank on long references.** `JSL $80B071` must assemble back to `22 71 B0 80`, not `22 71 B0 00`. Test in Task 2.
2. **Target not an instruction start.** A `JSR` into the middle of an instruction, into data or into a skipped instruction keeps its number. Test in Task 2.
3. **16-bit reference to another bank.** A table word or code-pointer immediate whose target bank differs from the bank it is written in must still assemble to the same two bytes. Test in Task 3.
4. **Table target that is not code.** A table entry pointing at a non-start keeps its number and is counted as raw. Test in Task 3.
5. **Report drift.** The raw-reference counts printed by `check_build` and written by the report must agree. Test in Task 4.

---

### Task 1: Record tables in the CodeMap

**Files:**
- Modify: `tools/trace.py`
- Test: `tests/test_trace.py`

**Interfaces:**
- Produces: `CodeMap.tables: dict[int, TableUse]` keyed by canonical table address, and `TableUse(table: int, count: int, stride: int, long: bool, bank: int, kind: str)` in `tools/trace.py`, `kind` one of `"jump"`, `"auto"`, `"code"`. Every hinted jump table, auto table and code table the trace applied appears once.
- Produces: `CodeMap.code_pointer_sites: dict[int, int]` mapping the address of each applied code-pointer instruction to its canonical target.

- [ ] **Step 1: Write the failing tests**

```python
def test_hinted_jump_table_recorded():
    cm = trace(rom_with_jump_table(), entries, hints_with_table_at(0x8010, count=2))
    assert cm.tables[0x8010] == TableUse(0x8010, 2, 2, False, 0x00, "jump")

def test_auto_table_recorded_as_auto():
    assert next(iter(cm.tables.values())).kind == "auto"

def test_code_table_long_recorded_with_stride_3():
    assert cm.tables[0x9000].stride == 3 and cm.tables[0x9000].long

def test_code_pointer_site_recorded():
    assert cm.code_pointer_sites == {0x8000: 0x852C}

def test_unapplied_hint_not_recorded():
    assert 0x8010 not in cm_unreached.tables
```

- [ ] **Step 2: Run `python -m pytest tests/test_trace.py -q`; the new tests fail.**
- [ ] **Step 3: Fill `tables` and `code_pointer_sites` where the trace applies each hint or guess.**
- [ ] **Step 4: Run the full suite and `python tools/check_build.py`; pass and MATCH.**
- [ ] **Step 5: Commit, including this plan file.**

### Task 2: Labels for jumps and calls

**Files:**
- Modify: `tools/emit.py`
- Test: `tests/test_emit.py`

**Interfaces:**
- Consumes: `CodeMap.instrs`, the placed-start set the emitter already builds.
- Produces: `format_instr(instr, names=None)` writes `JSR`/`JMP` absolute (opcodes `$20`, `$4C`) and `JSL`/`JML` long (opcodes `$22`, `$5C`) operands as a label when the target (same bank as the instruction for absolute) is a placed start; `Emitted.raw_jumps: int` counts those still written as numbers.

- [ ] **Step 1: Write the failing tests** (each assembles the emitted file with asar and compares bytes)

```python
def test_jsr_to_placed_start_uses_label():
    assert "jsr.w code_008010" in text

def test_jsl_mirror_bank_keeps_bit_23():
    assert "jsl.l code_00B071|$800000" in text
    assert assembled == original

def test_jsl_to_low_bank_has_no_mirror_suffix():
    assert "jsl.l code_01C000" in text

def test_jsr_into_mid_instruction_stays_number():
    assert "jsr.w $8011" in text and written.raw_jumps == 1

def test_target_label_is_emitted():
    assert "code_008010:" in text
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Add jump targets that are placed starts to `wanted`, pass names through, count `raw_jumps`.** Indirect forms (`JMP ($xxxx)`, `JMP ($xxxx,X)`, `JML [$xxxx]`) are out of scope here.
- [ ] **Step 4: Full suite and check_build; pass and MATCH.**
- [ ] **Step 5: Commit.**

### Task 3: Labels in tables and code-pointer immediates

**Files:**
- Modify: `tools/emit.py`
- Test: `tests/test_emit.py`

**Interfaces:**
- Consumes: `CodeMap.tables`, `CodeMap.code_pointer_sites` from Task 1.
- Produces: table bytes written as `dw` (stride 2) or `dl` (long) lines, one entry per line, label when the entry's target is a placed start, number otherwise; code-pointer immediates written `lda.w #label` (or the instruction's own mnemonic). A 16-bit label use whose label bank differs from the bank it is written in is written `label&$FFFF`. `Emitted.raw_table_words: int` counts entries still written as numbers.

- [ ] **Step 1: Write the failing tests** (asar round trip in each)

```python
def test_jump_table_written_as_dw_labels():
    assert "dw code_008020" in text and "dw code_008030" in text

def test_long_code_table_written_as_dl():
    assert "dl code_01C000" in text

def test_table_word_into_other_bank_masked():
    assert "dw code_018000&$FFFF" in text and assembled == original

def test_table_entry_not_a_start_stays_number():
    assert "dw $8021" in text and written.raw_table_words == 1

def test_code_pointer_immediate_uses_label():
    assert "lda.w #code_00852C" in text and assembled == original
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Emit table ranges as data lines before falling back to `db`, and route code-pointer sites through names.**
- [ ] **Step 4: Full suite and check_build; pass and MATCH.**
- [ ] **Step 5: Commit.**

### Task 4: Count what is still raw

**Files:**
- Modify: `tools/check_build.py`, `tools/report.py`, `CLAUDE.md`
- Test: `tests/test_check_build.py`, `tests/test_report.py`

**Interfaces:**
- Consumes: `Emitted.raw_jumps`, `Emitted.raw_table_words`.
- Produces: `check_build` prints `raw jumps: N` and `raw table words: N` before the MATCH line; report keys `raw_jumps`, `raw_table_words` in the summary table.

- [ ] **Step 1: Write the failing tests**

```python
def test_check_build_prints_raw_counts(capsys):
    assert "raw jumps:" in out and "raw table words:" in out

def test_report_raw_counts_match_emit():
    assert r["raw_jumps"] == emitted.raw_jumps
    assert r["raw_table_words"] == emitted.raw_table_words
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Wire the counts; add the two lines to CLAUDE.md's gate description; regenerate `docs/COVERAGE.md`.**
- [ ] **Step 4: Full suite and check_build; pass and MATCH. Record the real-ROM raw counts in the report.**
- [ ] **Step 5: Commit.**

### Task 5: Research wave 3 — object engine

Research task, run on Opus, no commits by the researcher; a Sonnet agent commits after review.

**Files:**
- Modify: `config/hints.yaml`, `symbols/rom.txt`, `symbols/ram.txt`, `docs/HISTORY.md`, `docs/COVERAGE.md` (via report)
- Create: `docs/systems/objects.md`

- [ ] **Step 1:** Read `docs/systems/game_modes.md` ("Still unreached") and `docs/COVERAGE.md`.
- [ ] **Step 2:** Resolve the 10 object-type dispatch tables at `$00:D2CD`-`$00:D544` with hints, each confirmed by reading where the table ends and that every target decodes sensibly. Follow what they open up in banks `$01`-`$03`.
- [ ] **Step 3:** Work out the object slot layout (base, stride, count, the fields the dispatcher reads) and add RAM names; name routines only when confident.
- [ ] **Step 4:** Check every new conflict for length changes; resolve or list it.
- [ ] **Step 5:** Write `docs/systems/objects.md` in plain English: slot layout, dispatch, object types found, routines by name and address, still unreached. No byte dumps, nothing copied.
- [ ] **Step 6:** Run report, pytest, check_build; add one dated HISTORY line with before/after code bytes, stops, conflicts, raw counts.

Stop when code bytes reach 76,100 (double 38,050) or every object-type table is resolved.

### Task 6: Research wave 4 — remaining stops

Same rules as Task 5.

**Files:**
- Modify: `config/hints.yaml`, `symbols/*.txt`, `docs/HISTORY.md`, `docs/COVERAGE.md`, the relevant `docs/systems/*.md`

- [ ] **Step 1:** Resolve the bank `$04` tables with unclear counts and any indirect stop still open after Task 5, using code ending and target sanity to fix counts.
- [ ] **Step 2:** For each "waiting for callers" hint, check whether its callers are now traced.
- [ ] **Step 3:** Update the system notes those findings belong to; add a "Still unreached" list to each touched note.
- [ ] **Step 4:** Report, pytest, check_build; dated HISTORY line.

Stop when indirect stops are zero, or every remaining stop is listed with the reason it cannot be resolved statically (for example the scheduler's `JMP ($32,X)`).

## After this plan (Phase 2c)

- Typed data: data pointer tables as `dw label`, assets extracted by `tools/extract_assets.py` and re-inserted by `incbin`.
- SPC700 sound driver disassembly in `asm/spc/`.
- The relocation proof: one `nop` added in bank `$01` on a throwaway branch, and the ROM still boots and plays in Snes9x.

## Your part (in parallel)

A Mesen2 playthrough with the code/data logger on, then `python -m tools.import_cdl build/mmx.cdl`, still gives the biggest single boost to coverage.
