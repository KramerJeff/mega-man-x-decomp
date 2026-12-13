# Phase 2d: Sound Driver and Assets Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Disassemble the SPC700 sound driver into matching asar source, move large data blocks out of the asm into extracted asset files, and finish the clean-ups the Phase 2c review asked for, while the build keeps matching.

**Architecture:** Phase 2c proved code can move: one `nop` in bank `$01` builds a ROM that boots (confirmed by the user on 2026-12-13). The sound CPU runs its own code, uploaded from the ROM at boot, so it needs its own decoder and an emitter that writes `arch spc700` blocks with a `base` at their sound-RAM address. Large data (graphics, music, level data) moves to `assets/*.bin`, extracted from the user's ROM by a tool and pulled back in by `incbin`, so the asm gets smaller and data becomes named files. The tasks open with the Phase 2c clean-ups, then the asset framework, the SPC700 decoder, research to find the driver upload, the SPC700 emitter, and the bank `$00` vectors as labels.

**Tech Stack:** Python 3.12 + pytest, asar 1.91 (`arch spc700`), Mesen2 (optional, for checking the driver's sound-RAM layout).

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, Phase 2 milestones 2 ("Data is typed", assets) and 3 ("SPC700 sound driver").

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`; every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/` and `*.cdl` are never committed. Asset files are always regenerated from the user's ROM.
- Never work on `main`; branch is `feature/phase2d-sound-assets`. Git work by a Sonnet agent.
- Test-driven for every tool change, new tests run red first; research tasks are gated by `check_build` MATCH and the report numbers.
- No code comments or docstrings; explanations go in `docs/`.
- Hints and configs use `"$BB:AAAA"` address strings; sound-RAM addresses are `"$AAAA"`.
- Raw counts printed by check_build (raw jumps, table words, data refs, indirect) must not rise; code bytes must not drop below 192,568.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **Asset overlapping code or a label.** An asset range that covers a placed instruction, a table entry or a label is refused with a clear error, never written as `incbin`. Test in Task 3.
2. **Missing asset file.** check_build extracts assets before assembling, so a fresh clone with only the ROM still matches. Test in Task 3.
3. **SPC700 branch outside the block.** A relative branch whose target lies outside the decoded block stays a raw offset and is counted. Test in Task 6.
4. **Driver block boundaries.** An SPC700 block's bytes before and after its code (headers, data) stay `db` and the round trip matches. Test in Task 6.
5. **Callee that changes DB.** A caller after a call that changes DB takes the callee's exit DB, or unknown if the callee's exits disagree. Test in Task 2.

---

### Task 1: Phase 2c clean-ups

**Files:**
- Create: `tools/emit_data.py`
- Modify: `tools/emit.py`, `tools/validate_hints.py`, `tools/hints.py`, `docs/HISTORY.md`, `README.md`
- Test: `tests/test_emit.py`, `tests/test_validate_hints.py`, `tests/test_hints.py`

**Interfaces:**
- Produces: `tools/emit_data.py` holding `data_target`, `indirect_target` and the data-label planning that `emit.py` imports; real output unchanged except label names below.
- Produces: indirect jump table labels named `jtbl_BBAAAA` (instead of `data_BBAAAA`) when the address has no symbol name.
- Produces: validator kinds for `code_tables` (same checks as jump tables), `code_pointers` (site is an immediate load whose value matches a placed start) and `data_banks` (address is a traced instruction); duplicate keys inside one hints file are an error.

- [ ] **Step 1: Write the failing tests**

```python
def test_jump_table_label_named_jtbl():
    assert "jmp.w (jtbl_008010,x)" in text and assembled == original

def test_duplicate_key_in_one_file_errors(tmp_path):
    with pytest.raises(ValueError, match=r"\$00:8010"):
        load_hints(path)

def test_code_pointer_site_not_immediate_flagged():
    assert validate(rom, hints, cm)[0].kind == "code_pointer_mismatch"

def test_data_banks_on_non_instruction_flagged():
    assert validate(rom, hints, cm)[0].kind == "at_not_traced"
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement; move data helpers to `emit_data.py`. Add a dated HISTORY line and a README note that the shifted ROM boots (user, 2026-12-13).**
- [ ] **Step 4: Full suite, check_build MATCH, validate_hints clean.**
- [ ] **Step 5: Commit, including this plan file.**

### Task 2: Callee data-bank summaries

**Files:**
- Modify: `tools/trace.py`
- Test: `tests/test_trace.py`

**Interfaces:**
- Produces: `CodeMap.callee_db_exit: dict[int, int | None | "keeps"]` per called routine: the DB at every exit if all agree, `"keeps"` if every exit has the entry DB unchanged by the routine, `None` otherwise. After a call, the caller's DB is the callee's exit value, its own DB for `"keeps"`, or `None`.

- [ ] **Step 1: Write the failing tests**

```python
def test_callee_sets_db_caller_takes_it():
    assert cm.data_bank[0x008006] == 0x7E

def test_callee_restores_db_caller_keeps():
    assert cm.data_bank[0x008006] == 0x86

def test_callee_exits_disagree_caller_unknown():
    assert cm.data_bank[0x008006] is None
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement as part of the DB pass, iterating to a fixed point.**
- [ ] **Step 4: Full suite, check_build MATCH; record real-ROM DB-known count before/after and any change in raw data refs (must not rise).**
- [ ] **Step 5: Commit.**

### Task 3: Asset framework

**Files:**
- Create: `config/assets.yaml`, `tools/extract_assets.py`, `tests/test_extract_assets.py`
- Modify: `tools/emit.py`, `tools/check_build.py`, `CLAUDE.md`
- Test: `tests/test_emit.py`, `tests/test_check_build.py`

**Interfaces:**
- Produces: `config/assets.yaml` list of `{name, start: "$BB:AAAA", length, kind}`; `kind` is free text for now (`graphics`, `music`, `level`, `spc_block`, `data`).
- Produces: `load_assets(path) -> list[Asset]`, `extract(rom, assets, out_dir)`; CLI `python -m tools.extract_assets` writes `assets/<name>.bin`.
- Produces: the emitter writes `incbin "../assets/<name>.bin"` for an asset range in place of `db` lines; an asset range may not contain a placed instruction, table entry or any label (error naming the asset and address); an asset may not cross a bank boundary.
- Produces: `check_build` runs extraction before assembling.

- [ ] **Step 1: Write the failing tests**

```python
def test_asset_written_as_incbin():
    assert 'incbin "../assets/font.bin"' in text and assembled == original

def test_asset_over_code_refused():
    with pytest.raises(ValueError, match="font"):
        emit(rom, cm, symbols, out, assets)

def test_asset_crossing_bank_refused():
    with pytest.raises(ValueError, match="bank"):
        load_assets(path)

def test_check_build_extracts_missing_assets(tmp_path):
    assert check(root=tmp_path) == 0
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement. Seed `config/assets.yaml` with one real, obviously-data range (the largest run of untraced, unlabelled bytes in bank `$09` or above), proving the path end to end.**
- [ ] **Step 4: Full suite, check_build MATCH; add the command and "assets are regenerated, never committed" to CLAUDE.md.**
- [ ] **Step 5: Commit.**

### Task 4: SPC700 decoder

**Files:**
- Create: `tools/spc_opcodes.py`, `tools/spc_decode.py`, `tests/test_spc_decode.py`

**Interfaces:**
- Produces: `SPC_OPCODES: dict[int, SpcOp(mnemonic, mode, size)]` for all 256 opcodes; `spc_decode(data, pos, addr) -> SpcInstr(addr, opcode, mnemonic, mode, size, operands)`; `format_spc(instr, names=None) -> str` in asar `arch spc700` syntax.

- [ ] **Step 1: Write the failing tests**

```python
def test_all_256_opcodes_defined():
    assert len(SPC_OPCODES) == 256

def test_mov_a_imm():
    assert format_spc(spc_decode(b"\xE8\x12", 0, 0x0400)) == "mov a,#$12"

def test_bbs_relative_target():
    assert spc_decode(b"\x03\x10\x05", 0, 0x0400).operands[-1] == 0x0408

def test_every_opcode_round_trips_through_asar():
    assert assembled == original_bytes
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement from the SPC700 instruction set; the last test assembles one instruction per opcode with asar `arch spc700` and compares bytes.**
- [ ] **Step 4: Full suite.**
- [ ] **Step 5: Commit.**

### Task 5: Research wave 6 — find the sound driver

Research task, run on Opus, no commits by the researcher; a Sonnet agent commits after review.

**Files:**
- Create: `config/spc.yaml`, `docs/systems/sound.md`
- Modify: `symbols/*.txt`, `docs/HISTORY.md`

- [ ] **Step 1:** Find the boot routine that uploads code to the sound CPU through `$2140`-`$2143` and the routines that later upload music or samples.
- [ ] **Step 2:** Work out the upload block format and list every block: ROM location, sound-RAM address, length, and whether it is driver code, music data or samples.
- [ ] **Step 3:** Record the blocks in `config/spc.yaml` as `{name, rom: "$BB:AAAA", aram: "$AAAA", length, kind, entry?: "$AAAA"}`; mark the driver entry point.
- [ ] **Step 4:** Write `docs/systems/sound.md`: upload protocol, block list, how game code sends commands (link to `apu_queue_command`), what is still unknown. No byte dumps, nothing copied.
- [ ] **Step 5:** pytest and check_build MATCH; dated HISTORY line.

### Task 6: SPC700 emitter

**Files:**
- Create: `tools/spc_trace.py`, `tests/test_spc_trace.py`
- Modify: `tools/emit.py`, `tools/check_build.py`, `tools/report.py`
- Test: `tests/test_emit.py`

**Interfaces:**
- Consumes: `config/spc.yaml` from Task 5, the decoder from Task 4.
- Produces: `spc_trace(block_bytes, aram, entries) -> SpcMap(instrs, labels, raw_branches)`, following calls, jumps and branches inside the block.
- Produces: the emitter writes each `kind: driver` block as `arch spc700` / `base $AAAA` … `base off` / `arch 65816`, code as instructions with `spc_XXXX` labels, other bytes `db`; check_build prints `spc code bytes: N` and `spc raw branches: N`; report rows for both.

- [ ] **Step 1: Write the failing tests** (asar round trip in each)

```python
def test_driver_block_written_as_spc700():
    assert "arch spc700" in text and "base $0400" in text and assembled == original

def test_spc_branch_inside_block_uses_label():
    assert "bne spc_0410" in text

def test_spc_branch_outside_block_stays_raw():
    assert spc.raw_branches == 1

def test_block_header_bytes_stay_db():
    assert assembled == original
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Full suite, check_build MATCH; record real SPC code bytes and raw branches.**
- [ ] **Step 5: Commit.**

### Task 7: Bank $00 vectors and header as labels

**Files:**
- Modify: `tools/emit.py`
- Test: `tests/test_emit.py`

**Interfaces:**
- Produces: the native and emulation vector tables at `$00:FFE4`-`$00:FFFF` written as `dw label` (with `&$FFFF` where needed) when the vector points at a placed instruction; the internal header at `$00:FFC0`-`$00:FFDF` stays `db` under a `rom_header:` label.
- Produces: long reads of mirror bank `$40` that alias a placed bank-`$00` byte written `label|$400000` (the copy check at `$04:A418` and the two `cmp.l $408000,x`), lowering raw data refs by 3.

- [ ] **Step 1: Write the failing tests**

```python
def test_reset_vector_written_as_label():
    assert "dw reset_init" in text and assembled == original

def test_mirror_40_long_read_labelled():
    assert "|$400000" in text and written.raw_data_refs == 0
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Full suite, check_build MATCH; real raw data refs 22.**
- [ ] **Step 5: Commit.**

## After this plan (Phase 2e)

- Make each code bank shiftable: a wave-5-style scan per bank (`$02`-`$08`), then a shift test per bank.
- Typed level data and graphics: decode formats and split assets by meaning (tilesets, palettes, stage layouts).
- Music data and samples typed from the SPC block list.

## Your part (in parallel)

A Mesen2 sound-RAM dump taken on the title screen helps Task 5 check where the driver lands.
