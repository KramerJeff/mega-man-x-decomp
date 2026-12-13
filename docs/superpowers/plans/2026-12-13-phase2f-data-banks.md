# Phase 2f: Data Banks Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make data move as safely as code now does: give `shift_build` a data-insert mode, add hint keys for data pointers held in immediates, type bank $05, and give the user a Mesen script whose log turns the data-bank-after-yield assumption into checked facts.

**Architecture:** Phase 2e made banks $00-$04, $07 and $08 shiftable, but every data shift is still unproven: `shift_build` can only insert before an instruction, data pointers in immediates (object fields, DMA sources) have no hint key, and the 767 references into bank $06 rest on an untested assumption. This phase splits the sound code out of `emit.py` first, then adds the data-insert mode (which also delivers the bank $09 test Phase 2e deferred), then the Mesen trace path (a Lua script the user runs, and an importer that turns its log into a checked config the tracer uses). The new hint keys come next, then a research wave that types bank $05 with them, and a last task that proves banks $05 and $09-$0C shift. Bank $06 and the stage banks wait for the user's trace log; this plan only builds the path for it.

**Tech Stack:** Python 3.12 + pytest, asar 1.91, Mesen2 Lua scripting (`C:\Tools\Mesen2`; the user runs it, agents never launch it).

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, Phase 2 milestone 2 ("Data is typed"; a shift anywhere still boots).

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`; every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/`, `*.cdl` and Mesen logs are never committed.
- Never work on `main`; branch is `feature/phase2f-data-banks`. Git work by a Sonnet agent.
- Test-driven for every tool change, new tests run red first; research tasks are gated by `check_build` MATCH and the report numbers.
- No code comments or docstrings, in Python or Lua; explanations go in `docs/`.
- Configs use `"$BB:AAAA"` address strings.
- check_build counts must not get worse: raw jumps 0, raw table words 0, raw indirect 0, raw data refs 22, spc raw branches 0, data table words at least 131, 65816 code bytes at least 192,568, spc code bytes at least 2,518.
- The seven existing shifted ROMs keep their sha1s (`build/shifted.sfc` 0ac61378023be42763ac27bed9cc7b31bdd43552 and the six `build/shifted_BB.sfc`), unless a task explains a change that is still a valid shift.
- `python -m pytest -m "not real_rom"` stays the fast loop; new real-ROM tests use the session fixture.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **Data insert inside a run that something points into the middle of.** A data shift at an address strictly inside a typed table, an asset or an spc block is refused with a reason naming it; it never splits one. Test in Task 2.
2. **A trace log from a different ROM or a partial run.** The importer checks the ROM sha1 in the log header and refuses a mismatch; sites the log never reached stay unverified, never assumed. Test in Task 3.
3. **A trace showing a bank other than $86 at a resume.** The importer records it; the refs at that site become raw (or take the traced bank if all hits agree), and `shift_build` refuses that bank too. Test in Task 3.
4. **A data-pointer immediate whose bank half is set far from its offset half.** The hint names both sites; validation checks both are placed immediates of the right width, and the emitter writes both halves from one label. Test in Task 4.
5. **A shift in a bank whose only free space is inside an asset.** `shift_build` reports "no free space" rather than trimming an asset. Test in Task 2.

---

### Task 1: Split sound code out of emit.py

**Files:**
- Create: `tools/emit_spc.py`
- Modify: `tools/emit.py`, `CLAUDE.md`
- Test: `tests/test_emit.py`, `tests/test_emit_spc.py`

**Interfaces:**
- Produces: `tools/emit_spc.py` holding the upload planning, bias override, payload alignment and driver rendering that `emit.py` now imports; real asm byte-identical.
- Produces: `_render_bank` takes one context object instead of 11 parameters; data tables are told apart by type, not `getattr(use, "data", False)`.

- [ ] **Step 1: Write the failing test**

```python
def test_emit_spc_module_exposes_planning():
    assert callable(plan_uploads) and callable(bias_overrides)
```

- [ ] **Step 2: Run it; it fails.**
- [ ] **Step 3: Move the code; no behaviour change. Diff the real asm against a saved copy: identical.**
- [ ] **Step 4: Full suite, check_build MATCH, all seven shifted sha1s unchanged.**
- [ ] **Step 5: Commit, including this plan file.**

### Task 2: Data-insert mode for shift_build

**Files:**
- Modify: `tools/shift_build.py`, `README.md`
- Test: `tests/test_shift_build.py`

**Interfaces:**
- Produces: `shift_build --at '$BB:AAAA'` accepts an address that starts a `db`/`dw` line, an asset, an spc block header or a data label, not only an instruction; it inserts one `$00` byte (`db $00`) there and removes one padding byte from the bank as today.
- Produces: refusal when `at` is strictly inside a typed table, an asset, an instruction or an spc driver block (reason names it).
- Produces: `test_real_rom_shift_each_bank` gains `$09` (insert before the first upload header after `spc_upload_table`) with the same strict classifier; header length words and upload table entries count as explained words.

- [ ] **Step 1: Write the failing tests**

```python
def test_data_insert_before_data_label_moves_reference():
    assert read_word(shifted, ref_site) == old + 1

def test_data_insert_inside_table_refused():
    assert "inside table" in result.reason

def test_free_space_only_inside_asset_refused():
    assert "no free space" in result.reason
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement; build `build/shifted_09.sfc`; add it to the README "Relocation check" table.**
- [ ] **Step 4: Full suite, check_build MATCH; report shifted_09 sha1 and the classifier result (0 unexplained, 0 missed).**
- [ ] **Step 5: Commit.**

### Task 3: Mesen data-bank trace path

**Files:**
- Create: `tools/mesen/db_trace.lua`, `tools/import_db_trace.py`, `tests/test_import_db_trace.py`, `config/db_trace.yaml` (only an empty `sites: {}` header until the user supplies a log)
- Modify: `tools/trace.py`, `tools/shift_build.py`, `tools/check_build.py`, `docs/systems/data_tables.md`, `README.md`

**Interfaces:**
- Produces: `db_trace.lua` for Mesen2: on execution of `$00:80DA` (task start) and `$00:80E9` (task resume) it writes `pc,task_slot,db` lines (task slot from X) to a text log, with the ROM sha1 on the first line; README "Data bank trace" section says how to load it and which game modes to play through.
- Produces: `python -m tools.import_db_trace LOG` writes `config/db_trace.yaml`: per resume site and task slot, the set of DB values seen and the hit count; refuses a log whose sha1 differs.
- Produces: the tracer reads `config/db_trace.yaml`; a yield return whose traced DB set is a single value uses it (strict view becomes known there); check_build prints `yield-dependent refs verified: N` and `unverified: N`; `shift_build`'s refusal list is computed from unverified refs plus the banks of any traced non-$86 values, replacing the hard-coded `UNPROVEN_BANKS`.

- [ ] **Step 1: Write the failing tests**

```python
def test_import_rejects_wrong_rom_sha(tmp_path):
    with pytest.raises(ValueError, match="sha1"):
        import_log(log, rom_sha)

def test_single_db_value_verifies_site():
    assert cm.strict_db(0x008010) == 0x86

def test_traced_other_bank_is_refused_for_shift():
    assert 0x12 in refused_banks(emitted, trace)

def test_unreached_site_stays_unverified():
    assert 0x008020 in cm.yield_dependent
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement; the Lua script is checked by a small test that parses it for the two addresses and the sha1 line.**
- [ ] **Step 4: Full suite, check_build MATCH with an empty trace config (counts unchanged: 767 unverified).**
- [ ] **Step 5: Commit.**

### Task 4: Hint keys for data pointers in immediates

**Files:**
- Modify: `tools/hints.py`, `tools/validate_hints.py`, `tools/trace.py`, `tools/emit_data.py`, `tools/emit.py`, `CLAUDE.md`
- Test: `tests/test_hints.py`, `tests/test_validate_hints.py`, `tests/test_emit.py`

**Interfaces:**
- Produces: `data_pointers: [{at: "$BB:AAAA", bank: "$BB"}]`: a 16-bit immediate at `at` is a pointer into `bank`; emitted `#label&$FFFF` (label at the target, `data_BBAAAA` if none).
- Produces: `data_pointer_pairs: [{lo: "$BB:AAAA", bank_at: "$BB:AAAA"}]`: a 16-bit immediate offset at `lo` and an 8-bit immediate bank byte at `bank_at` together name one address; emitted `#label&$FFFF` and `#(label>>16)|$80` or `#label>>16` matching the original byte (mirror bit kept).
- Produces: validation (placed immediates of the right width; target in ROM and not inside an instruction; no address in two keys); check_build `data pointer immediates: N`.

- [ ] **Step 1: Write the failing tests** (asar round trip in each)

```python
def test_data_pointer_immediate_labelled():
    assert "lda.w #data_058123&$FFFF" in text and assembled == original

def test_data_pointer_pair_keeps_mirror_bit():
    assert "#(data_058000>>16)|$80" in text and assembled == original

def test_pair_bank_site_not_immediate_flagged():
    assert validate(rom, hints, cm)[0].kind == "data_pointer_mismatch"
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Full suite, check_build MATCH, shifted sha1s unchanged.**
- [ ] **Step 5: Commit.**

### Task 5: Research wave 8 — type bank $05

Research task, run on Opus, no commits by the researcher; a Sonnet agent commits after review.

**Files:**
- Modify: `config/hints.yaml`, `symbols/*.txt`, `docs/systems/shift_blockers.md`, `docs/systems/objects.md`, `docs/HISTORY.md`
- Create: `docs/systems/bank_05.md`

- [ ] **Step 1:** List every reference into bank $05: data reads under DB $85, long reads, 16-bit immediates stored to object fields (+$31 animation pointers, +$20/+$27/+$38) whose bank is $85, DMA source pairs (`LDA #$8000`/`#$8010` … `LDA #$85`), pointer tables in banks $05/$06 whose entries point into $05.
- [ ] **Step 2:** For each, add the proving hint (`data_pointers`, `data_pointer_pairs`, `data_tables`), validated; record what the data is (animation records, sprite tiles, DMA lists) in `docs/systems/bank_05.md`.
- [ ] **Step 3:** Run `shift_build --at '$05:8000' --force` into the scratchpad with the strict classifier; list anything unexplained or missed as an open blocker.
- [ ] **Step 4:** Update `shift_blockers.md` with the bank $05 verdict.
- [ ] **Step 5:** pytest and check_build MATCH; validate_hints clean; dated HISTORY line.

### Task 6: Prove the data banks shift

**Files:**
- Modify: `tools/shift_build.py`, `tests/test_shift_build.py`, `README.md`, `docs/systems/shift_blockers.md`

**Interfaces:**
- Consumes: Task 2's data-insert mode, Task 5's hints.
- Produces: `test_real_rom_shift_each_bank` gains `$05` (if Task 5 found no open blocker) and `$0A`, `$0B`, `$0C` (insert before each bank's first upload header); bank $05 leaves the refusal list once its test passes.
- Produces: `build/shifted_05.sfc`, `build/shifted_0A.sfc`, `build/shifted_0B.sfc`, `build/shifted_0C.sfc` and README entries.

- [ ] **Step 1: Write the failing test** (the new parameters).
- [ ] **Step 2: Run it; banks with blockers fail.**
- [ ] **Step 3: Fix each remaining blocker, test first for each tool change; a bank still blocked after that stays refused with its reason documented.**
- [ ] **Step 4: Full suite, check_build MATCH; report sha1s and classifier results.**
- [ ] **Step 5: Commit.**

## After this plan (Phase 2g)

- Import the user's Mesen log; type bank $06 with the verified data banks and the new hint keys; prove its shift.
- Stage banks $12-$19 and graphics banks: decode formats and split into named assets, with a shift test per bank.
- Music sequences and BRR samples typed from the upload blocks.
- Then Phase 3 planning (C port).

## Your part (in parallel)

- Boot the six Phase 2e ROMs (`build/shifted_00.sfc`, `_02`, `_03`, `_04`, `_07`, `_08`) and play the intro stage.
- After Task 3: load `tools/mesen/db_trace.lua` in Mesen2, play the intro stage, the stage select and one full stage, and send the log path. That unlocks bank $06 in Phase 2g.
- After Task 6: boot `build/shifted_05.sfc` and `_09`-`_0C` and check the music and sprites.
