# Phase 2h: Bank $0A Cascade and Stage Banks Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Bring the suite back under 70 s and make `validate_hints` catch every overlapping table. Let bank $0A move by pushing its last byte into bank $0B. Type the level data in stage banks $12-$19, split it into named assets, and prove a shift for each stage bank that has a free byte.

**Architecture:** The suite takes 89-90 s. Most of the extra time comes from whole-ROM `shift_build` runs in worker processes, from refusal tests that retrace and re-emit the ROM, and from scans that run twice. Task 1 cuts these. Task 2 makes the overlap check cover every table kind. Bank $0A ends inside music chain 1a, which already crosses into bank $0B, and `apu_upload` reads a chain byte by byte across banks. So a one-byte insert in $0A can push the last payload byte of 1a into $0B, where `$0B`'s own last chain filler absorbs it (Task 3). The stage banks hold only index-based level structures. Every reference to them is a 24-bit pointer in nine tables in bank $06. So a new `long_data_tables` key (Task 4) and a research wave (Task 5) type them, and Task 6 proves the shifts.

**Tech Stack:** Python 3.12 + pytest, asar 1.91.

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, Phase 2 milestone 2 ("Data is typed"; level layouts go out as assets; a shift anywhere still boots).

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`. Every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/`, `*.cdl` and Mesen logs are never committed.
- Never work on `main`. The branch is `feature/phase2h-cascade-stage-banks`, stacked on `feature/phase2g-bank-06`. Git work is done by a Sonnet agent.
- Test-driven for every tool change, with new tests run red first. Research tasks are gated by `check_build` MATCH and the report numbers. They run on Opus and do not commit; a Sonnet agent commits after review.
- No code comments or docstrings. Explanations go in `docs/`.
- No new dependency without the user's approval in chat.
- check_build counts must not get worse:
  - raw jumps 0, raw table words 0, raw indirect 0
  - raw data refs at most 22, spc raw branches 0
  - data table words at least 1100, data pointer immediates at least 75
  - 65816 code bytes at least 192,568, spc code bytes at least 2,518
  - after Task 5: long data table words at least 333
- The eleven shifted ROMs keep their sha1s unless a task explains a change that is still a valid shift:
  - `build/shifted.sfc` 0ac61378
  - `_00` afdcece7, `_02` bf269192, `_03` 39258143, `_04` 1c5ae755
  - `_05` 0af3fbfd, `_07` fe879dd8, `_08` aaade9c0, `_09` 30bb9ac0
  - `_0B` ba23060a, `_0C` ed706cc8
  - The cascade builds `_0A` on its own and must not change `_0B`. If `_0B`'s sha1 changes, stop and report why.
  - Task 4 changes bank $06's asm, not its bytes, so no sha1 may change there.
- Full suite at most 70 s on an idle machine after Task 1, and after every later task. Fast loop at most 30 s.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied. Data Crystal and TASVideos text is never copied.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **A cascade that moves a byte that cannot cross a bank.** Only the last payload byte of an SPC upload block that already crosses into the next bank may move. A bank ending in code, untyped `db`, a stage structure or an asset that is not an upload payload is refused, with a reason naming the bank. Test in Task 3.
2. **A cascade that would reach a third bank.** If the next bank has no free byte of its own, the insert is refused; the tool never takes a byte from bank +2. Test in Task 3.
3. **Asset overrides leaking into the repo.** The re-split payload files exist only in the temporary build folder; `assets/` is byte-identical before and after. Test in Task 3.
4. **A run of `$00` at a bank end that is data.** Bank $12 ends with 49 `$00` bytes that belong to a screen. They must never be taken as padding. Test in Task 6.
5. **Long pointers lose the mirror bit or break `table+2` reads.** `dl` entries keep bit 7 of the bank byte. Reads of the bank byte at `table+2` (for example `lda data_068D26,x`) are emitted as `table+offset`. Test in Task 4.
6. **The wider overlap check flagging legitimate sharing.** Two `jump_tables` hints for one table, read from different dispatch sites, are one owner and not an overlap. Test in Task 2.

---

### Task 1: Suite back under 70 s

Measured on 2026-12-17 (idle, 12 cores), `python -m pytest --durations=25 -q`: 956 passed in 90.44 s, and 89.18 s on a second run. The per-file sums are `test_shift_build.py` 38.5 s, `test_emit.py` 22.9 s (157 tests, 28 of them over 0.25 s), `test_check_build.py` 11.6 s, `test_trace.py` 5.6 s, `test_report.py` 2.8 s.

| Time | Test |
| --- | --- |
| 10.06 s setup | `test_check_build.py::test_check_build_on_real_rom` (the `real_check` session build) |
| 6.10 s setup | `test_shift_build.py::test_real_rom_shift_each_bank[0]` (`shifted` and `end_to_end_runs`) |
| 3.83 s | `test_real_rom_every_offset_table_refuses_an_insert_after_its_base` (5 whole `shift_build` calls) |
| 3.13 s | `test_trace.py::test_callee_summary_worklist_same_result_real_rom` |
| 2.79 s | `test_real_rom_no_untyped_word_equals_a_bank_six_structure_start` |
| 2.68 s | `test_real_rom_no_untyped_word_equals_a_bank_five_sprite_set_start` |
| 2.44 s | `test_real_rom_fast_shift_matches_shift_build[0]` |
| 1.87 s | `test_trace.py::test_keep_rule_summaries_reuse_matches_full_run` |
| 0.9-1.4 s each | `test_real_rom_shift_each_bank[*]` (12 builds) |

The setup time hides 8 worker processes from `end_to_end_runs`. Each one retraces the ROM, re-emits it and runs asar, even the 5 that only check a refusal (4 `CHAIN_REFUSAL_ATS` and the bank $0A refusal). They compete for the CPU with the rest of the module.

**Files:**
- Modify: `tools/emit.py`, `tools/shift_build.py`, `tests/test_shift_build.py`, `tests/test_emit.py`, `docs/ISSUES.md`
- Test: `tests/test_shift_build.py`, `tests/test_emit.py`

**Interfaces:**
- Produces: `emit.mark_problem(rom, cm, symbols, assets, spc_blocks, at) -> str | None`. It gives the same text as `emitted.mark_error` without writing any file. `shift_build._shift` calls it before it emits, and returns the refusal without emitting the banks.
- Produces: the in-chain refusal tests call `mark_problem` with `real_check.codemap`, in-process. `end_to_end_runs` keeps only real builds: $00, $05 and $0B now, and $0A after Task 3.
- Produces: one module fixture `untyped_words` shared by both untyped-word scans, and one `sprite_set_starts` fixture.
- Produces: the offset table test runs `offset_table_refusal` for every table and only one whole `shift_build` refusal, for the first bank $06 table.

- [ ] **Step 1: Write the failing tests.**

```python
def test_mark_problem_matches_the_emitted_mark_error(tmp_path, chain_case):
    assert mark_problem(rom, cm, Symbols(), assets, spc, at) == emit(rom, cm, Symbols(), tmp_path, assets, spc, (at, "m")).mark_error

def test_mark_problem_writes_nothing(tmp_path):
    assert list(tmp_path.iterdir()) == []

def test_refused_mark_skips_bank_emission(tmp_path, monkeypatch):
    assert not result.ok and emitted_banks == []
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.** Then make these cuts, each with its time before and after in the task report:
  - in-chain refusals in-process
  - shared scan fixtures
  - one whole `shift_build` in the offset table test
  - in `test_emit.py`, synthetic ROMs no larger than the banks a test reads, only where the bank number is not under test
- [ ] **Step 4: Full suite three times; report the times and `--durations=15`.** The suite must take at most 70 s. If it does not, stop and report. The fallback is `pytest-xdist` with real-ROM tests in one `xdist_group`, and that needs the user's approval for the dependency. Then run check_build MATCH and confirm the eleven sha1s are unchanged.
- [ ] **Step 5: Commit, including this plan file. Mark the 87-92 s issue fixed in `docs/ISSUES.md`.**

### Task 2: Overlap check for every table kind

`_table_cover` in `tools/validate_hints.py` records owners for jump, code and data tables, but `table_overlap` is only raised while walking data tables. A jump table overlapping a code table, two jump tables with different starts, or two code tables with different starts go unreported. On the current hints, a scratch run finds no byte with more than one owner, so the change must not report anything on the real ROM.

**Files:**
- Modify: `tools/validate_hints.py`, `docs/ISSUES.md`
- Test: `tests/test_validate_hints.py`

**Interfaces:**
- Produces: `validate_hints._overlap_problems(cover) -> list[Problem]`. It returns one `table_overlap` per pair of owners that share a byte, at the later start, with detail `table bytes overlap <kind> table at $BB:AAAA`. Owners are `("jump", table)`, `("code", table)`, `("data", index)`, and `("long", table)` once Task 4 adds it. Two jump hints with the same `table` are one owner.
- Produces: the data-table loop no longer raises `table_overlap` itself, so nothing is reported twice.

- [ ] **Step 1: Write the failing tests.**

```python
def test_jump_table_overlapping_a_code_table_is_reported():
    assert kinds(problems) == ["table_overlap"] and "code table at $00:8102" in problems[0].detail

def test_two_jump_tables_with_different_starts_that_overlap_are_reported():
    assert [p.at for p in problems if p.kind == "table_overlap"] == [0x008104]

def test_two_code_tables_with_different_starts_that_overlap_are_reported():
    assert [p.kind for p in problems] == ["table_overlap"]

def test_two_jump_hints_sharing_one_table_are_not_an_overlap():
    assert problems == []

def test_data_table_overlap_is_reported_once():
    assert [p.kind for p in problems].count("table_overlap") == 1
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: `python -m tools.validate_hints` prints nothing. Full suite under 70 s, check_build MATCH.**
- [ ] **Step 5: Commit. Add the fixed line to `docs/ISSUES.md`.**

### Task 3: Bank $0A cascade into $0B

Research (2026-12-17):
- Bank $0A is upload chains 10-1a after the tail of chain 02 (common samples, `spc_common_samples_b`, ends $0A:B180). Its only `$FF` filler is $0A:B184, just before the first head at $0A:B185.
- Chain 1a's head is at $0A:FF05. Its payload `spc_music_1a` is split at the bank boundary into `spc_music_1a_a` ($0A:FF09, 247 bytes) and `spc_music_1a_b` ($0B:8000, 1,123 bytes), and its end header is $0B:8463-$0B:8466. Chain 1b follows at once at $0B:8467, with no filler.
- Bank $0B's fillers sit before chains 41, 42, 43, 44 and 45. The last one is $0B:FB71, before chain 45, whose payload crosses into $0C.
- `apu_upload` ($00:86C6) reads every header and payload byte with `lda [$10],y` / `iny` / `bpl`, and on overflow it does `ldy #0` / `inc $12` ($00:871B-$00:877F). So a chain is a byte stream that crosses banks anywhere, headers included.
- The length expression for a crossing block (`end-start-$8000*(bank difference)`) keeps its value when both labels move by one.

So the cascade is sound for sound banks. Insert `$00` at $0A:B185. Every byte from $0A:B185 to $0A:FFFE moves one later, and the old last byte of $0A (the last byte of `spc_music_1a_a`) becomes $0B:8000. Bank $0B then takes out its last filler at $0B:FB71, so chains 1b-44 move one later and chain 45 stays put. The file offsets $0A:B185-$0B:FB70 are contiguous, so the proof is the same one-range diff the classifier already uses. 53 upload table offsets grow by one (chains 10-44). No bank byte changes, because no head crosses a bank, and no header length changes.

The same move is unsound for the stage banks. Their structures are read with `[dp],y` and DB-relative addressing inside one bank: $13:FFFF+1 is $14:0000, which is not ROM. So the cascade only accepts an upload payload that already crosses.

**Files:**
- Modify: `tools/shift_build.py`, `tests/test_shift_build.py`, `README.md` (Relocation check table, bank $0A row), `docs/systems/shift_blockers.md`, `docs/systems/sound.md`, `docs/ISSUES.md`, `docs/HISTORY.md`
- Test: `tests/test_shift_build.py`

**Interfaces:**
- Consumes: `shift_lines`, `_trim_padding`, `_trim_chain_filler`, `assemble_lines` from Phase 2g; `config/spc.yaml` and `config/assets.yaml` for the split names.
- Produces: `shift_build.crossing_payload(lines, next_lines, spc_blocks) -> tuple[str, str] | None`. It returns `(name_a, name_b)` when the bank's last line is `incbin "../assets/<X>_a.bin"`, the next bank's first line after `org` is `incbin "../assets/<X>_b.bin"`, and `<X>` is a non-driver block in `spc.yaml`.
- Produces: `shift_build.cascade_lines(lines, next_lines, index, payload_a, payload_b) -> Cascade | None`, with `Cascade(files: dict[str, list[str]], assets: dict[str, bytes])`. The bank gets `db $00` at `index`. The asset overrides are `<X>_a = payload_a[:-1]` and `<X>_b = payload_a[-1:] + payload_b`. The next bank is trimmed with `_trim_padding`, else `_trim_chain_filler(next_lines, 1)`. It returns `None` if the next bank has no free byte.
- Produces: `assemble_lines(files, asm_dir, assets=None)`. It writes the overrides into the temporary `assets/` copy only.
- Produces: `_shift` tries the cascade only after `shift_lines` fails on a data insert. New refusals:
  - `bank $BB has no free byte and its last bytes are not an upload payload that crosses into bank $CC`
  - `cascade into bank $CC found no free byte in bank $CC`
- Produces: the test helper `_classify` judges "inside the moved range" by file offset, so a range over two banks works. `_site(0x0A)` returns `($0A:B185, pc($0B:FB71) + 1, 0x00)`, and `shifted` builds $0A as a cascade.
- Produces: `build/shifted_0A.sfc` (`python -m tools.shift_build --at '$0A:B185' --out build/shifted_0A.sfc`) and its sha1 in README and HISTORY.

- [ ] **Step 1: Write the failing tests.** The synthetic tests use two sound banks built with the existing `_run_data` helpers and a payload split `_a`/`_b`.

```python
def test_cascade_moves_the_last_payload_byte_into_the_next_bank(tmp_path):
    assert built == rom[:pc] + b"\x00" + rom[pc:filler] + rom[filler + 1:]
    assert built[next_bank_start] == rom[next_bank_start - 1]

def test_cascade_keeps_the_crossing_block_length(tmp_path):
    assert built[header + 1:header + 3] == rom[header:header + 2]

def test_cascade_refused_when_the_bank_ends_in_plain_data(tmp_path):
    assert not result.ok and "not an upload payload that crosses into bank $02" in result.reason

def test_cascade_refused_when_the_next_bank_has_no_free_byte(tmp_path):
    assert not result.ok and "found no free byte in bank $02" in result.reason

def test_cascade_leaves_repo_assets_untouched(tmp_path):
    assert before == snapshot(tmp_path / "assets")

def test_real_rom_shift_bank_0a_cascades_into_0b(rom, real_check, shifted):
    assert grown == {"upload_offset": 53} and not bad and not unexplained and not missed
    assert built[snes_to_pc(0x0B8000)] == rom[snes_to_pc(0x0AFFFF)]
```

  Replace `test_real_rom_bank_0a_has_no_free_byte_after_its_first_chain_head` with the last test above. Add $0A to `E2E_BANKS` in place of the removed refusal run, so the process count does not grow.
- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Full suite under 70 s, check_build MATCH. Build `build/shifted_0A.sfc` and record its sha1. Rebuild `_0B` and confirm `ba23060a`.**
- [ ] **Step 5: Update the docs.** Give $0A a row in the README table. Mark $0A shiftable in `shift_blockers.md` with the cascade rule and the 53 grown offsets. Close the $0A issue. Add a dated HISTORY line. Commit.

### Task 4: long_data_tables hint key

Every pointer into the stage banks is a 3-byte long pointer in bank $06. No current key types a 24-bit data word: `data_tables` is 16-bit, and `code_tables` with `long` is for code.

**Files:**
- Modify: `tools/hints.py`, `tools/trace.py`, `tools/validate_hints.py`, `tools/emit_data.py`, `tools/emit.py`, `tools/check_build.py`, `tests/test_check_build.py`, `CLAUDE.md` (Hint keys, after the user approves), `docs/systems/data_tables.md`
- Test: `tests/test_hints.py`, `tests/test_validate_hints.py`, `tests/test_emit.py`, `tests/test_shift_build.py`

**Interfaces:**
- Produces: `long_data_tables: [{table: "$BB:AAAA", count: N}]`. Each 3-byte entry is a 24-bit data address, emitted `dl label` or `dl label|$800000` to keep bit 7 of the bank byte. Each target gets one shared label. A label goes at the table start.
- Produces: `validate_hints` problems:
  - `bad_target` for an entry outside the ROM or below $8000
  - `target_in_code` for an entry that is placed code
  - `target_in_table` for an entry inside any table, unless it is the exact start of a data or long table
  - `table_overlap` through Task 2's owners, with kind `long`
- Produces: a read inside a long table entry is emitted as `table+offset`, the same as for `data_tables`. For example, `lda.w data_068D24+2&$FFFF,x`.
- Produces: `check_build` prints `long data table words: N` after `data table words`. The raw counts test pins N.
- Produces: the shift test classifier adds a 3-byte `long_data_table` item per entry, judged by the folded bank of the old value.

- [ ] **Step 1: Write the failing tests.**

```python
def test_long_data_tables_parse_and_reject_unknown_fields():
    assert hints.long_data_tables == [LongDataTable(0x068D24, 37)]

def test_long_data_table_emits_dl_with_mirror_bit(tmp_path):
    assert "dl data_128000|$800000" in text and assemble(out / "main.asm") == rom

def test_read_of_the_bank_byte_inside_a_long_entry_uses_table_offset(tmp_path):
    assert "lda.w data_068D24+2&$FFFF,x" in text

def test_long_table_target_in_code_is_reported():
    assert [p.kind for p in problems] == ["target_in_code"]

def test_long_table_overlapping_a_data_table_is_reported():
    assert "table_overlap" in kinds(problems)

def test_classifier_explains_a_grown_long_table_word():
    assert grown == {"long_data_table": 1} and not bad
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.** The committed hints do not change in this task.
- [ ] **Step 4: Full suite under 70 s, check_build MATCH with `long data table words: 0`, validate_hints clean, sha1s unchanged.**
- [ ] **Step 5: Commit. Ask the user before editing the `CLAUDE.md` Hint keys line. If they approve, commit it separately.**

### Task 5: Research wave 10 — stage banks $12-$19

This is a research task on Opus with no commits by the researcher. A Sonnet agent commits after review.

Survey (2026-12-17, scratch scripts on the real ROM). Banks $12-$19 have no code, no labels and no hints today; they are emitted as raw `db`.
- The level loader at $00:BAC1 indexes nine bank $06 tables by `wram_level_id` × 3. The tables have 37 three-byte entries each and sit back to back at $86:8D24-$86:910A, just before the typed `$86:910B`.
- Entries 0-12 are the 13 levels. Entry 13 repeats level 4 for layer 1 and level 2 for layer 2. Entries 14-36 repeat two values each.

| Table | Read by | Points to | Structure |
| --- | --- | --- | --- |
| $86:8D24, $86:8F4F | `[$10]` at $00:BB54 | $12:8000-$12:847F | layout: width, height, screen count, then width × height screen numbers (copied to $7E:E800) |
| $86:8D93, $86:8FBE | `[$18]` at $00:BBBB | $12:9000 to about $15:C07F | screens: 128 bytes each, 8 × 8 words, each a chunk number |
| $86:8E02, $86:902D | `[$20]` at $00:BBBB | $16:8000 to about $17:F6xx | chunks: 8 bytes each, four 16-bit block numbers (written to $7E:2000) |
| $86:8E71, $86:909C | `$0B95`/`$0B97`, then `$1FAD`/`$1FAF` with DB = bank ($00:B6F7, $00:B815, $00:B9xx, $04:8288) | $18, $19, $15:9000-$15:BFFF | blocks: 8 bytes each, four tile words |
| $86:8EE0 | `$0B92`/`$0B94`, `[$10],y` ($01:F1AA, $02, $03, $04:9xxx) | $15:D800-$15:FABF | collision: one byte per block |

Inside the structures there are only indices, no addresses. So the 333 long words are the whole job.
- Free space:
  - $12: a 2,944-byte `$FF` gap at $12:8480-$12:8FFF between the layouts and the screens. The 49 `$00` bytes at its end are screen data.
  - $13 and $14: none; screens fill both banks.
  - $15-$19: trailing `$FF` runs of 1,082, 72, 2,432, 376 and 192 bytes. Whether the runs in $18 and $19 are padding is not proved.
- Open questions:
  - Level 2's layer 1 chunk table ($96:8000, 643 chunks by its screens' largest index) has 42 words with high bits set near its end.
  - About 6,672 bytes of $15 are not reached by the walk.
  - Eight 8-bit immediates `#$92`-`#$97` in banks $00-$08 (for example `adc #$93`) are not yet sorted into bank bytes and constants.

**Files:**
- Modify: `config/hints.yaml`, `config/assets.yaml`, `symbols/rom.txt`, `docs/systems/shift_blockers.md`, `docs/systems/data_tables.md`, `docs/HISTORY.md`
- Create: `docs/systems/stage_banks.md`

- [ ] **Step 1:** Prove the nine tables and their count of 37. Name them, for example `stage_layer1_layout_ptrs`. Add them as `long_data_tables` and run validate_hints. Record which entries are used, and how entries 13-36 are reached or why they are not.
- [ ] **Step 2:** Walk every structure from the tables. Fix each start and length: a structure ends at the next structure start or at its largest index, whichever comes first. Explain the level 2 chunk words with high bits, the unreached bytes of $15 and the trailing runs of $18 and $19. Do not type anything by guess.
- [ ] **Step 3:** List every other possible reference into $12-$19:
  - long operands and `[dp]` bank bytes
  - the eight `#$92`-`#$97` immediates
  - DMA source banks
  - untyped 3-byte values `$92xxxx`-`$99xxxx` in `db` runs of banks $00-$0F
  
  Each is a pointer (type it) or a constant (give the reason). Expected: none besides the tables.
- [ ] **Step 4:** Split each structure into a named asset in `config/assets.yaml`, with kinds `layout`, `screens`, `chunks`, `blocks` and `collision`. Example names: `stage_03_layer1_screens`, `stage_blocks_988000`. Shared structures get one asset. Gaps stay `db`. Name the asset start labels in `symbols/rom.txt`.
- [ ] **Step 5:** Write `docs/systems/stage_banks.md`: the tables, each format with its reader, a map of every bank, the free space per bank, and the shift verdict per bank. Expected verdicts:
  - $12: by its gap, before the screens.
  - $15-$19: by their end runs, where Step 2 proves they are padding.
  - $13 and $14: not shiftable. There is no free byte, and a cascade would split a screen table across banks.
  
  Update `shift_blockers.md` and add a dated HISTORY line.
- [ ] **Step 6:** pytest under 70 s, check_build MATCH with `long data table words: 333` and every other count unchanged, validate_hints clean. Run `shift_build --at '$BB:8000'` into the scratchpad for each bank and list the result.

### Task 6: Prove the stage bank shifts

**Files:**
- Modify: `tests/test_shift_build.py`, `tools/shift_build.py` (only if a test shows a gap), `README.md`, `docs/systems/shift_blockers.md`, `docs/systems/stage_banks.md`, `docs/ISSUES.md`

**Interfaces:**
- Consumes: Task 4's classifier item and Task 5's hints and assets.
- Produces: a `STAGE_BANKS` list of the banks Task 5 found shiftable. `test_real_rom_shift_each_bank` covers each one with a `$00` at $BB:8000 and the strict classifier: 0 bad, 0 unexplained, 0 missed. It pins the grown `long_data_table` count per bank. `_site` takes the removed byte from the asset map (for $12, the `$FF` byte before the screens), not from the bank end.
- Produces: `test_real_rom_stage_bank_without_free_space_is_refused` for $13 and $14. The reason names free space, and no file is written.
- Produces: `test_real_rom_bank_12_end_zeros_are_not_padding`. An insert in $12 leaves $12:FFCF-$12:FFFF unchanged.
- Produces: `build/shifted_BB.sfc` per shiftable stage bank, with its sha1 in the README.

- [ ] **Step 1: Write the failing tests.**

```python
@pytest.mark.parametrize("bank", STAGE_BANKS)
def test_real_rom_shift_each_stage_bank(rom, real_check, shifted, bank):
    assert grown["long_data_table"] == LONG_WORDS_INTO[bank] and not bad and not unexplained and not missed

@pytest.mark.parametrize("bank", [0x13, 0x14])
def test_real_rom_stage_bank_without_free_space_is_refused(real_check, bank):
    assert not ok and "free space" in reason

def test_real_rom_bank_12_end_zeros_are_not_padding(rom, shifted):
    assert shifted(0x12)[snes_to_pc(0x12FFCF):snes_to_pc(0x12FFFF) + 1] == rom[snes_to_pc(0x12FFCF):snes_to_pc(0x12FFFF) + 1]
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Fix each gap, test first for any tool change.** A bank that cannot be proved stays out of `STAGE_BANKS`, with its reason in `stage_banks.md`.
- [ ] **Step 4: Full suite at most 70 s idle, check_build MATCH. Build the ROMs. Report their sha1s and the classifier counts, and confirm the eleven older sha1s.**
- [ ] **Step 5: README rows, `shift_blockers.md` table, HISTORY line. Commit.**

## After this plan (Phase 2i)

- Import the user's Mesen log. Bank $06 leaves the refusal list only if every yield-dependent ref is verified with no contradictions.
- Banks $0D-$11 and $1A-$2F: graphics and other data, typed and split the same way.
- Music sequences and BRR samples typed from the upload blocks.
- Then Phase 3 planning (C port).

## Your part (in parallel)

- Boot the shifted ROMs, $0A included: `build/shifted_0A.sfc` after Task 3, then the stage banks after Task 6, then the eleven older files. For $0A, listen to the music of every stage that uses chains 10-44; the stage select and the intro stage are a good start. For the stage banks, play the stage whose data moved and watch for wrong tiles or walls you pass through.
- Run `tools/mesen/db_trace.lua` (README "Data bank trace") and send the log path.
