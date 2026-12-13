# Phase 2e: Shiftable Banks Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make every code bank ($00-$08) and the sound-upload banks shiftable, starting with the risks the Phase 2d review ranked first: the data bank after a task yield, and the untyped sound upload table.

**Architecture:** Phase 2c proved bank $01 can move (the user booted the shifted ROM). Phase 2d disassembled the sound driver and added assets. Phase 2e first makes the tracer honest about the data bank after a task yield and adds a check_build count for references that depend on it. Then it types the sound upload table and the block headers, so banks $09-$0C can move, and splits the bank $0A blob into per-block assets. Last, a research wave finds what blocks a shift in each of banks $02-$08, and a final task fixes those blockers and adds a real-ROM shift test per bank.

**Tech Stack:** Python 3.12 + pytest, asar 1.91, Mesen2 (optional, for checking the data bank at yields).

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, Phase 2 milestone 2 ("Data is typed"; a shift anywhere still boots).

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`; every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/` and `*.cdl` are never committed.
- Never work on `main`; branch is `feature/phase2e-shiftable-banks`. Git work by a Sonnet agent.
- Test-driven for every tool change, new tests run red first; research tasks are gated by `check_build` MATCH and the report numbers.
- No code comments or docstrings; explanations go in `docs/`.
- Configs use `"$BB:AAAA"` address strings; sound-RAM addresses are `"$AAAA"`.
- Raw counts printed by check_build (raw jumps 0, raw table words 0, raw indirect 0, raw data refs 22, spc raw branches 0) must not rise; 65816 code bytes stay at least 192,568; spc code bytes stay at least 2,518.
- The bank $01 shift (`python -m tools.shift_build --at '$01:8000'`) must keep producing sha1 `0ac61378023be42763ac27bed9cc7b31bdd43552`, unless a task explains a change that is still a valid shift.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **Bad config line.** A typo'd key, unknown `kind`, string length, duplicate name or out-of-range address in `config/spc.yaml` is an error naming the line's block, never silently ignored. Test in Task 1.
2. **Yield-dependent data label.** A data reference whose data bank is known only because a yield kept it is counted, and the conservative rule turns it unknown. Test in Task 2.
3. **Upload table entry that no longer matches its block.** The typed table and headers are label expressions, so moving a block moves its table entry and its header length. Test in Task 3 (shift a synthetic block, the table follows).
4. **Asset that does not line up with an upload block.** In banks $09-$0C an asset must start at a block payload and end at its end (or at the bank end for a bank-crossing payload). Test in Task 4.
5. **A shift in a bank with no free space.** shift_build reports "no free space" for that bank rather than corrupting it; the per-bank test lists such banks as skipped with that reason. Test in Task 6.

---

### Task 1: Loader hardening and Phase 2d minors

**Files:**
- Modify: `tools/rom.py`, `tools/hints.py`, `tools/extract_assets.py`, `tools/spc_trace.py`, `tools/emit.py`, `tools/report.py`, `tools/trace.py`, `CLAUDE.md`
- Test: `tests/test_rom.py`, `tests/test_spc_trace.py`, `tests/test_extract_assets.py`, `tests/test_emit.py`, `tests/test_trace.py`

**Interfaces:**
- Produces: `parse_snes_addr(text: str) -> int` in `tools/rom.py` (canonical, bit 23 clear), used by hints, assets and spc loaders; `parse_aram_addr(text) -> int`.
- Produces: `load_spc_blocks(path)` rejects unknown keys, unknown `kind` (driver, music, samples, data), non-int `length`, duplicate names, ROM address below `$8000`, `aram + length > $10000`, overlapping blocks; errors name the block.
- Produces: check_build's `unplaced symbols` counts only `symbols/rom.txt` names that end up as no label at all.
- Produces: jump and table operands use the same mirror suffix rule as data operands (`|$800000` comes from the operand's mirror bits).
- Produces: `summarize_callee_db` re-walks only callers of routines whose summary changed; real `callee_db_exit` unchanged.

- [ ] **Step 1: Write the failing tests**

```python
def test_parse_snes_addr_canonical():
    assert parse_snes_addr("$81:8000") == 0x018000

def test_spc_unknown_key_errors(tmp_path):
    with pytest.raises(ValueError, match="entires"):
        load_spc_blocks(path)

def test_spc_unknown_kind_errors(tmp_path):
    with pytest.raises(ValueError, match="drvier"):
        load_spc_blocks(path)

def test_emitted_data_name_not_counted_unplaced():
    assert written.unplaced == 0

def test_callee_summary_worklist_same_result():
    assert summarize_callee_db(cm) == reference
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement. Also: report.py passes the loaded assets; asset names `^[a-z][a-z0-9_]*$` (rename the seed to lowercase); SPC code running off the block end is counted in `spc raw branches`; CLAUDE.md gets the real suite time and lists `config/assets.yaml`, `config/spc.yaml`, `assets/`, `extract_assets`, `spc_opcodes`, `spc_decode`, `spc_trace`.**
- [ ] **Step 4: Full suite, check_build MATCH; report real unplaced count and `trace_project` time before and after.**
- [ ] **Step 5: Commit, including this plan file.**

### Task 2: Data bank after a yield

**Files:**
- Modify: `tools/trace.py`, `tools/emit.py`, `tools/check_build.py`, `tools/report.py`, `docs/systems/data_tables.md`, `docs/systems/task_scheduler.md`
- Test: `tests/test_trace.py`, `tests/test_emit.py`

**Interfaces:**
- Produces: `CodeMap.yield_db: int | None`: the join of the DB at every yield site (TCS/TXS exits reached from the scheduler's yield routines); after a yield, the caller's DB is `yield_db`, not its own.
- Produces: `CodeMap.yield_dependent: set[int]`: instructions whose DB was known under the old keep rule but not under the join rule; check_build prints `yield-dependent refs: N` (data operands among them).
- Produces: a `data_banks` hint at a yield return still sets the DB, so a verified site can be restored by hand.

- [ ] **Step 1: Write the failing tests**

```python
def test_yield_db_is_join_of_yield_sites():
    assert cm.yield_db is None

def test_after_yield_caller_takes_yield_db():
    assert cm.data_bank[0x008010] is None

def test_yield_dependent_counted():
    assert 0x008010 in cm.yield_dependent

def test_data_banks_hint_restores_after_yield():
    assert cm.data_bank[0x008010] == 0x86
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Full suite, check_build MATCH. Record the real yield_db, yield-dependent instruction and data-ref counts, and raw data refs. If raw data refs rise, add `data_banks` hints only where code proves the DB (a `PLB`/`LDA #$86 PHA PLB` after the yield return, or the task's own setup), each with its evidence in `docs/systems/data_tables.md`; raw data refs must end at or below 22.**
- [ ] **Step 5: Commit.**

### Task 3: Typed sound upload table and headers

**Files:**
- Modify: `tools/emit.py`, `tools/spc_trace.py`, `config/spc.yaml` (only if a field is needed), `docs/systems/sound.md`
- Test: `tests/test_emit.py`, `tests/test_spc_trace.py`

**Interfaces:**
- Consumes: `config/spc.yaml` blocks; `spc_upload_table` at `$09:8000` (73 three-byte entries: word offset with bit 15 clear, then a bank byte that `apu_upload` adds `$89` to, see `docs/systems/sound.md`).
- Produces: each used table entry written as label expressions pointing at its upload's first header (`spc_upload_NN`), unused entries stay numeric; each block header written as `dw <payload_end>-<payload_start>, $AAAA` with labels `spc_block_<name>` and `spc_block_<name>_end`; end headers `dw 0, $AAAA`.
- Produces: the bank adjustment constant `$89` named `SPC_UPLOAD_BANK_BIAS` in the asm (`!SPC_UPLOAD_BANK_BIAS = $89`) and used both in the table expressions and in `apu_upload`'s `adc`.

- [ ] **Step 1: Write the failing tests** (asar round trip in each)

```python
def test_upload_table_entry_is_label_expression():
    assert "spc_upload_00" in text and assembled == original

def test_block_header_length_is_expression():
    assert "dw spc_block_drv_end-spc_block_drv" in text

def test_moving_a_block_updates_its_table_entry():
    assert read_entry(shifted, 0) == new_address
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Full suite, check_build MATCH; shifted sha1 at `$01:8000` unchanged.**
- [ ] **Step 5: Commit.**

### Task 4: Upload blocks as assets

**Files:**
- Modify: `config/assets.yaml`, `tools/extract_assets.py`, `tools/emit.py`
- Test: `tests/test_extract_assets.py`, `tests/test_emit.py`

**Interfaces:**
- Consumes: Task 3's labels and `config/spc.yaml`.
- Produces: every non-driver upload payload in banks `$09`-`$0C` is an asset named after its block (`spc_music_10.bin`, …); a payload crossing a bank is split into `<name>_a` and `<name>_b` at the bank boundary, with the header length still covering both; the whole-bank `$0A` asset is removed.
- Produces: an asset in an upload bank must line up with a payload (start at its first byte, end at its end or at the bank end for part `_a`); error names the asset and block.

- [ ] **Step 1: Write the failing tests**

```python
def test_payload_asset_lines_up():
    assert 'incbin "../assets/spc_music_10.bin"' in text and assembled == original

def test_bank_crossing_payload_split():
    assert names == ["spc_common_samples_a", "spc_common_samples_b"]

def test_misaligned_asset_refused():
    with pytest.raises(ValueError, match="spc_music_10"):
        emit(rom, cm, symbols, out, assets)
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement; generate the asset list from `config/spc.yaml` with a small CLI option (`python -m tools.extract_assets --from-spc`) that rewrites `config/assets.yaml`.**
- [ ] **Step 4: Full suite, check_build MATCH; report asset count and bytes covered.**
- [ ] **Step 5: Commit.**

### Task 5: Research wave 7 — shift blockers in banks $02-$08

Research task, run on Opus, no commits by the researcher; a Sonnet agent commits after review.

**Files:**
- Create: `docs/systems/shift_blockers.md`
- Modify: `config/hints.yaml` (only hints the code proves), `symbols/*.txt`, `docs/HISTORY.md`

- [ ] **Step 1:** For each bank `$00` and `$02`-`$08`, repeat wave 5's checks: 16-bit immediates and pushes that equal a placed instruction start in that bank and reach a jump, call, `RTS`/`RTL` trick or stored code pointer; pointer tables in `db`; data-bank reads into the bank; tamper checks that compare code bytes; untraced code holding addresses in the bank.
- [ ] **Step 2:** Classify the 22 raw data refs and the yield-dependent refs by which banks they could point into.
- [ ] **Step 3:** For each bank give: trailing free space, the blockers found (address, kind, proposed fix: hint, typed table, or tool change), and whether a shift at the bank's first instruction should boot.
- [ ] **Step 4:** Add only the hints the code proves; run `python -m tools.validate_hints`; record names.
- [ ] **Step 5:** pytest and check_build MATCH; dated HISTORY line.

### Task 6: Fix blockers and a shift test per bank

**Files:**
- Modify: `tools/emit.py` and other tools as the wave 7 findings require, `tests/test_shift_build.py`, `README.md`
- Test: `tests/test_shift_build.py`

**Interfaces:**
- Consumes: `docs/systems/shift_blockers.md`.
- Produces: `test_real_rom_shift_each_bank[bank]`, parametrized over `$00`-`$08` and `$09`: shift at the bank's first placed instruction (for `$09`, before the first upload block), and every differing byte is an operand or table word or header word whose value moved by +1 and targets the shifted bank after the insert, or the inserted byte, or the header checksum; banks with no free space are skipped with that reason.
- Produces: `build/shifted_BB.sfc` for each shiftable bank via `python -m tools.shift_build --at '$BB:AAAA' --out build/shifted_BB.sfc`; README "Relocation check" lists them for the user to boot.

- [ ] **Step 1: Write the failing test** (parametrized as above).
- [ ] **Step 2: Run it; the banks with blockers fail.**
- [ ] **Step 3: Fix each blocker the wave found, test first for each tool change.**
- [ ] **Step 4: Full suite, check_build MATCH; build the shifted ROMs and report their sha1s and diff summaries.**
- [ ] **Step 5: Commit.**

## After this plan (Phase 2f)

- Typed level data and graphics: decode formats and split the stage banks into named assets.
- Music data and samples typed from the block list (BRR samples, song sequences).
- A data-insert mode in `shift_build` (insert a byte at a data address, not before a placed instruction) to prove banks $05, $06, $09-$0C and the stage banks shiftable; the bank $09 shift test of this plan was dropped because `shift_build` needs a placed instruction at `--at`.
- Begin Phase 3 planning (C port) once every bank is shiftable.

## Your part (in parallel)

Booting each `build/shifted_BB.sfc` after Task 6 and playing the intro stage is the real test. Before Task 2, a Mesen trace that logs the data bank each time `task_yield` returns would settle the yield question directly.
