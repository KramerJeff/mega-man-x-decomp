# Mega Man X (SNES) Decompilation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Turn the Mega Man X (USA) Rev 1 ROM into readable, named, documented source that rebuilds to a byte-identical ROM, then into C that behaves identically frame by frame.

**Architecture:** Mega Man X was written by hand in 65816 assembly, not compiled from C, so there is no original C to "match" the way rogue_squadron64 matches gcc output. The project therefore has two layers. Layer 1 is a **matching disassembly**: asar source that reassembles to the exact ROM (the same "the build always matches" rule rogue_squadron64 lives by). Layer 2 is a **behavioural C port**: each routine rewritten in C and proven equal by running it next to the original in an emulator core and comparing RAM, the method zelda3 and Dream use.

**Tech Stack:** Python 3.12 (Windows, `C:\Users\jeffk\AppData\Local\Programs\Python\Python312`) with pytest; asar 1.91 (65816 assembler); Snes9x 1.60 (playtesting, already installed); Mesen2 (debugger, trace logger and code/data logger, to install); C17 + CMake + LakeSnes core (Layer 2).

**Spec:** The user request of 2026-12-12 (fully decompiled MMX, use rogue_squadron64 methods, rename files and document them, assess recomps). No separate spec file.

## Global Constraints

- Target ROM: `Mega Man X (USA) (Rev 1).sfc`, 1,572,864 bytes, sha1 `c65216760ba99178100a10d98457cf11496c2097`. LoROM.
- The ROM, and any file holding bytes copied from it (`assets/`, generated `asm/` with `db` blocks), is never committed. Add both to `.gitignore` before the first commit.
- Every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- Never work on `main`; one branch per feature. All git work is done by a Sonnet agent.
- Test-driven: every tool gets its failing test first.
- No code comments in source or tools. Explanations go in `docs/`.
- Recomp code is PolyForm Noncommercial. Read it and compare against it, never copy its code into this repo.
- Names are `snake_case` for routines and RAM (`player_dash_update`, `wram_player_x_pos`), `UPPER_SNAKE` for constants.

## Review Focus

1. **M/X width ambiguity.** A routine reached with both 8-bit and 16-bit accumulator states must not be decoded once and silently wrong; the tracer must flag the conflict. Test in Task 4.
2. **Code read as data / data read as code.** Jump tables and pointer tables after a `JSR (abs,X)` must come from hints, not guessing. Test in Task 4.
3. **FastROM mirrors.** `$80:8000` and `$00:8000` are the same byte; labels must not be emitted twice. Test in Task 2.
4. **Bank-crossing code.** A routine that runs past `$xx:FFFF` must stop and be reported, never wrap. Test in Task 4.
5. **Rename collisions.** Renaming a symbol to a name already in use must refuse and change nothing. Test in Task 8.

---

## File Structure

```
mega-man-x-decomp/
  CLAUDE.md                     agent rules for this repo (build, gate, layout)
  README.md                     overview, progress table, setup, docs index
  .gitignore                    *.sfc *.smc build/ asm/ assets/ (until Task 7 makes asm/ text-only)
  config/
    mmx.yaml                    ROM facts: sha1, map mode, banks, data ranges
    hints.yaml                  entry points, jump tables, forced M/X, data regions
  symbols/
    rom.txt                     "name = $BB:AAAA ; size" per routine and table
    ram.txt                     "name = $7E:AAAA ; size" per WRAM field
  tools/
    rom.py                      load + verify ROM, LoROM address math
    opcodes.py                  the 256-entry 65816 opcode table
    decode.py                   one instruction from bytes, given M/X
    trace.py                    recursive code walk from vectors and hints
    emit.py                     writes asm/*.asm in asar syntax
    check_build.py              runs asar, compares sha1
    symbols.py                  reads/writes symbols/*.txt, exports .mlb/.sym
    rename_symbols.py           safe project-wide rename
    import_cdl.py               merges a Mesen2 .cdl into hints
    progress.py                 coverage table for the README
  tests/                        pytest, one file per tool
  asm/                          generated, then hand-owned (see Phase 3)
  docs/
    rom_map.md  ram_map.md      living maps
    systems/<system>.md         one note per game system
    HISTORY.md  ROADMAP.md      same roles as in rogue_squadron64
  port/                         Layer 2 C port (Phase 4)
```

---

## Phase 1: Foundation tools (detailed tasks)

### Task 0: Repository setup

**Files:** Create `.gitignore`, `CLAUDE.md`, `README.md`, `pytest.ini`, `requirements.txt` (`pytest`, `pyyaml`).

- [ ] **Step 1:** Sonnet agent runs `git init -b main`, commits only `.gitignore` and this plan, then creates branch `feature/foundation-tools`.
- [ ] **Step 2:** Confirm `git status --ignored` lists the `.sfc` as ignored.
- [ ] **Step 3:** Install asar 1.91 to `tools/bin/asar.exe` (ignored by git) and Mesen2 to `C:\Tools\Mesen2`. Confirm `tools/bin/asar.exe --version` prints `1.91`.
- [ ] **Step 4:** Write `CLAUDE.md` with the Global Constraints, the build command and the gate (`pytest && python tools/check_build.py`).
- [ ] **Step 5:** Commit.

### Task 1: ROM loading and verification

**Files:** Create `tools/rom.py`, `tests/test_rom.py`.

**Interfaces:**
- Produces: `load_rom(path: str) -> bytes`, `verify_rom(data: bytes) -> None` (raises `RomMismatch`), `ROM_SHA1: str`, `rom_path() -> str` (env `MMX_ROM` or the repo-root `.sfc`).

- [ ] **Step 1: Write failing tests**

```python
def test_verify_accepts_target(rom):
    verify_rom(rom)

def test_verify_rejects_one_flipped_byte(rom):
    bad = bytearray(rom); bad[0x1234] ^= 1
    with pytest.raises(RomMismatch):
        verify_rom(bytes(bad))

def test_header_checksum_and_complement_sum(rom):
    assert int.from_bytes(rom[0x7FDC:0x7FDE], "little") ^ int.from_bytes(rom[0x7FDE:0x7FE0], "little") == 0xFFFF
```

`rom` is a session fixture in `tests/conftest.py` that skips the test when the ROM is absent.

- [ ] **Step 2:** `pytest tests/test_rom.py -v` → FAIL (`ModuleNotFoundError: tools.rom`).
- [ ] **Step 3:** Implement with `hashlib.sha1`.
- [ ] **Step 4:** `pytest tests/test_rom.py -v` → 3 passed.
- [ ] **Step 5:** Commit.

### Task 2: LoROM address math

**Files:** Modify `tools/rom.py`, `tests/test_rom.py`.

**Interfaces:**
- Produces: `snes_to_pc(addr: int) -> int` (raises `ValueError` for non-ROM addresses), `pc_to_snes(offset: int, fast: bool = False) -> int`, `canonical(addr: int) -> int` (folds `$80-$FF` mirrors to `$00-$7F`).

- [ ] **Step 1: Failing tests**

```python
@pytest.mark.parametrize("snes,pc", [(0x008000, 0x0), (0x018000, 0x8000), (0x02FFFF, 0x17FFF), (0x808000, 0x0), (0x2FFFFF, 0x17FFFF)])
def test_snes_to_pc(snes, pc): assert snes_to_pc(snes) == pc

def test_pc_to_snes_roundtrip():
    for pc in (0, 0x7FFF, 0x8000, 0x17FFFF): assert snes_to_pc(pc_to_snes(pc)) == pc

def test_wram_is_not_rom():
    with pytest.raises(ValueError): snes_to_pc(0x7E0000)

def test_canonical_folds_mirror(): assert canonical(0x818917) == 0x018917
```

- [ ] **Steps 2-5:** run → fail, implement, run → pass, commit.

### Task 3: 65816 decoder

**Files:** Create `tools/opcodes.py`, `tools/decode.py`, `tests/test_decode.py`.

**Interfaces:**
- Produces: `@dataclass Instr(addr:int, opcode:int, mnemonic:str, mode:str, size:int, operand:int|None)`; `decode(data: bytes, pc: int, addr: int, m8: bool, x8: bool) -> Instr`. `mode` is one of the 24 65816 addressing-mode names in `opcodes.MODES`.

- [ ] **Step 1: Failing tests**

```python
def test_lda_imm_follows_m():
    assert decode(b"\xA9\x34\x12", 0, 0x8000, m8=False, x8=True).size == 3
    assert decode(b"\xA9\x34\x12", 0, 0x8000, m8=True,  x8=True).size == 2

def test_ldx_imm_follows_x():
    assert decode(b"\xA2\x00\x10", 0, 0x8000, m8=True, x8=False).size == 3

def test_jsl_long():
    i = decode(b"\x22\x56\x34\x12", 0, 0x8000, True, True)
    assert (i.mnemonic, i.mode, i.operand) == ("JSL", "long", 0x123456)

def test_branch_target_is_absolute():
    assert decode(b"\x80\xFE", 0, 0x8010, True, True).operand == 0x8010

def test_every_opcode_has_entry():
    assert len(OPCODES) == 256
```

- [ ] **Steps 2-5:** run → fail, implement the table, run → pass, commit.

### Task 4: Code tracer

**Files:** Create `tools/trace.py`, `config/hints.yaml`, `tests/test_trace.py`.

**Interfaces:**
- Consumes: `decode`, `snes_to_pc`, `canonical`.
- Produces: `@dataclass CodeMap(instrs: dict[int, Instr], flags: dict[int, tuple[bool,bool]], labels: set[int], conflicts: list[Conflict], stops: list[Stop])`; `trace(rom: bytes, entries: list[Entry], hints: Hints) -> CodeMap`; `Entry(addr:int, m8:bool, x8:bool)`; `load_hints(path) -> Hints`.

Rules the tracer follows: `REP`/`SEP` change M/X; `PHP`…`PLP` restores the pushed state; `JSR`/`JSL` targets are new entries with the current M/X; return state of a callee is assumed unchanged unless `hints.returns` says otherwise; `RTS/RTL/RTI/JMP/BRA/BRL` end a path; indirect jumps end a path and are reported as `Stop("indirect")` unless `hints.jump_tables` lists them; a path that crosses `$xxFFFF` stops with `Stop("bank_cross")`; reaching an address already traced with different M/X adds a `Conflict`.

- [ ] **Step 1: Failing tests** (synthetic ROMs built in the test with a helper `make_rom({snes_addr: bytes})`)

```python
def test_rep_widens_following_immediate():
    cm = trace(make_rom({0x8000: b"\xC2\x20\xA9\x00\x10\x60"}), [Entry(0x8000, True, True)], Hints())
    assert cm.instrs[0x8002].size == 3

def test_jsr_target_becomes_label():
    cm = trace(make_rom({0x8000: b"\x20\x10\x80\x60", 0x8010: b"\x60"}), [Entry(0x8000, True, True)], Hints())
    assert 0x8010 in cm.labels

def test_conflicting_widths_reported():
    rom = make_rom({0x8000: b"\x20\x20\x80\xC2\x20\x20\x20\x80\x60", 0x8020: b"\xA9\x01\x00\x60"})
    assert trace(rom, [Entry(0x8000, True, True)], Hints()).conflicts[0].addr == 0x8020

def test_jump_table_from_hints():
    rom = make_rom({0x8000: b"\x7C\x10\x80", 0x8010: b"\x20\x80\x30\x80", 0x8020: b"\x60", 0x8030: b"\x60"})
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=2, bank=0x00)])
    assert {0x8020, 0x8030} <= trace(rom, [Entry(0x8000, True, True)], hints).labels

def test_unhinted_indirect_is_a_stop():
    cm = trace(make_rom({0x8000: b"\x7C\x10\x80"}), [Entry(0x8000, True, True)], Hints())
    assert cm.stops[0].reason == "indirect"

def test_bank_cross_stops():
    cm = trace(make_rom({0xFFFE: b"\xEA\xEA"}), [Entry(0xFFFE, True, True)], Hints())
    assert cm.stops[0].reason == "bank_cross"
```

- [ ] **Steps 2-5:** run → fail, implement, run → pass, commit.
- [ ] **Step 6:** Run on the real ROM from the reset, NMI and IRQ vectors (`$00:FFFC/FFEA/FFEE`, native and emulation). Write the counts of instructions, stops and conflicts to `docs/HISTORY.md`. This is a measurement, not a pass/fail.

### Task 5: Emitter and matching build

**Files:** Create `tools/emit.py`, `tools/check_build.py`, `tests/test_emit.py`, `tests/test_check_build.py`.

**Interfaces:**
- Consumes: `CodeMap`, `load_symbols` (Task 6; until then, auto names).
- Produces: `emit(rom: bytes, cm: CodeMap, symbols: Symbols, out_dir: str) -> list[str]` writing `asm/main.asm` (header, `incsrc` per bank) and `asm/bank_XX.asm`; untraced bytes become `db` lines of 16; each label is `name:` with auto name `code_BBAAAA` / `data_BBAAAA`; each instruction is written with an explicit size suffix (`lda.w`, `lda.b`, `rep #$20`) so asar never chooses. `build(out: str) -> bytes`; `check() -> int` printing `MATCH <sha1>` (exit 0) or `DIFF first=$BB:AAAA count=N` (exit 1).

- [ ] **Step 1: Failing tests**

```python
def test_all_data_roundtrips(tmp_path):
    rom = make_rom({0x8000: b"\x01\x02\x03"})
    emit(rom, CodeMap.empty(), Symbols(), tmp_path)
    assert assemble(tmp_path / "main.asm") == rom

def test_code_roundtrips(tmp_path):
    rom = make_rom({0x8000: b"\xC2\x20\xA9\x00\x10\x60"})
    emit(rom, trace(rom, [Entry(0x8000, True, True)], Hints()), Symbols(), tmp_path)
    assert assemble(tmp_path / "main.asm") == rom

def test_code_is_text_not_db(tmp_path):
    rom = make_rom({0x8000: b"\x22\x56\x34\x12"})
    emit(rom, trace(rom, [Entry(0x8000, True, True)], Hints()), Symbols(), tmp_path)
    assert "jsl.l $123456" in (tmp_path / "bank_00.asm").read_text().lower()

def test_check_build_on_real_rom(rom):
    assert check() == 0
```

- [ ] **Steps 2-5:** run → fail, implement, run → pass, commit.

### Task 6: Symbol files and debugger export

**Files:** Create `tools/symbols.py`, `symbols/rom.txt`, `symbols/ram.txt`, `tests/test_symbols.py`.

**Interfaces:**
- Produces: `Symbols` with `name_for(addr:int) -> str|None`, `addr_for(name:str) -> int`; `load_symbols(dir) -> Symbols`; `export_mlb(sym, path)` (Mesen2) and `export_sym(sym, path)` (bsnes-plus `.sym`). Line format `player_dash_update = $01:8917 ; 0x40`.

- [ ] **Step 1: Failing tests**: parse one ROM and one RAM line; a duplicate name raises `SymbolError`; a mirror address `$81:8917` resolves to the same symbol as `$01:8917`; `export_mlb` writes `PRG:8917:player_dash_update` for `$01:8917` (PRG offset `0x8917`).
- [ ] **Steps 2-5:** run → fail, implement, run → pass, commit.
- [ ] **Step 6:** Seed `symbols/ram.txt` and `symbols/rom.txt` by hand from the Data Crystal RAM/ROM maps and the TASVideos RAM map (addresses are facts; write our own names and descriptions). Re-emit, confirm `check_build.py` still prints `MATCH`, commit.

### Task 7: Coverage from play (Mesen2 code/data log)

**Files:** Create `tools/import_cdl.py`, `tests/test_import_cdl.py`.

Static tracing stops at every pointer table. Mesen2 records, while you play, which ROM bytes ran as code (with M/X) and which were read as data. That fills the gaps the way rogue_squadron64 relied on splat's file-boundary finder.

**Interfaces:**
- Produces: `read_cdl(path: str, rom_size: int) -> list[CdlByte]` (flags: code, data, m8, x8, jump target, sub entry); `cdl_to_entries(cdl) -> list[Entry]`; `merge_into_hints(hints_path, entries)` that never removes a hand-written hint.

- [ ] **Step 1: Failing tests** on a synthetic `.cdl` byte array: a byte flagged `code|sub_entry|m8` yields `Entry(addr, True, ?)`; a data-only byte yields no entry; merging twice adds nothing the second time.
- [ ] **Steps 2-5:** run → fail, implement, run → pass, commit.
- [ ] **Step 6:** Play every stage, intro to ending, in Mesen2 with CDL on; save `build/mmx.cdl`; import; re-trace; record coverage in `docs/HISTORY.md`.

### Task 8: Rename tool and progress table

**Files:** Create `tools/rename_symbols.py`, `tools/progress.py`, tests for both.

Modelled on rogue_squadron64's `rename_symbols.py` and `naming_progress.py`.

**Interfaces:**
- Produces: `rename(pairs: list[tuple[str,str]], root: str, dry_run=False) -> list[str]` (changed files); refuses, writing nothing, if any new name is not a valid label, already exists in `symbols/` or `asm/`, or any old name is unknown. `progress(root) -> dict` with byte counts for: traced as code, labelled, named (not `code_`/`data_`), documented (has a `docs/` reference), ported to C.

- [ ] **Step 1: Failing tests**: a rename updates `symbols/rom.txt` and every whole-word use in `asm/` and `docs/`; a rename onto an existing name raises and leaves every file unchanged (compare mtimes and content); `progress` on a fixture tree returns the expected counts.
- [ ] **Steps 2-5:** run → fail, implement, run → pass, commit.

---

## Phase 2: Full disassembly (milestones)

Each milestone ends with `check_build.py` → `MATCH` and an updated `progress.py` table in the README.

1. **Every reachable instruction is text.** Work bank by bank (`$00`-`$2F`): resolve each `Stop("indirect")` by adding a jump table to `hints.yaml`, resolve each `Conflict` with a `returns` or forced-width hint. Goal: zero stops, zero conflicts, CDL-code bytes ⊆ traced bytes.
2. **Data is typed.** Pointer tables become `dw label` lists instead of raw `db`, so code can move. Graphics, tilemaps, palettes, level layouts and SPC700 audio go out as files under `assets/` (git-ignored, extracted by `tools/extract_assets.py`, re-inserted by `incbin`).
3. **SPC700 sound driver** disassembled separately (`asm/spc/`), it runs on the audio CPU and needs its own opcode table.
4. **Relocatable build.** Add one `nop` in bank 01 on a throwaway branch; the ROM must still boot and play in Snes9x. This proves no hard-coded address is left.

## Phase 3: Names, file layout and documentation (milestones)

This is the "rename the files and document them" goal, done the rogue_squadron64 way.

1. **Split by meaning.** Bank files become named files: `asm/player/dash.asm`, `asm/enemies/mettaur.asm`, `asm/bosses/chill_penguin.asm`, `asm/engine/nmi.asm`, `asm/engine/dma.asm`, `asm/stage/load.asm`. `docs/HISTORY.md` keeps the table of old bank file → new file.
2. **Name everything.** Waves of renames through `rename_symbols.py`, smallest and most-called routines first (they teach the RAM layout). RAM gets struct-style names (`obj_` fields for the object/actor table).
3. **One note per system** in `docs/systems/`: main loop and NMI, object/actor engine, player state machine, weapons, enemy AI, bosses, stage loading and scrolling, collision, palette and DMA, menus and passwords, sound driver interface, save/password encoding. Each note says what the system does, its RAM, its routines, and a diagram.
4. **Headers in prose, not comments.** Because the project forbids code comments, each routine's explanation lives in its system note, linked by routine name, and `progress.py` counts a routine as documented when a note names it.

## Phase 4: Behavioural C port (milestones)

The "fully decompiled" end state: readable C for every routine, proven equal.

1. **Harness first.** `port/` builds with CMake. It links the LakeSnes core (MIT) to run the real ROM, and our C. `port/test/routine_harness.c` loads a RAM snapshot, runs one routine in the core and in C, and compares all of WRAM plus registers. Snapshots come from Mesen2 save states taken across the CDL playthrough.
2. **Per routine, TDD.** For each routine: add its snapshot test (fails, C function missing), write the C, run until RAM matches on every snapshot, commit. Leaf routines first, the same order rogue_squadron64 used for small functions.
3. **Whole-game lockstep.** `port/mmx --verify` runs the ROM and the C side by side every frame on recorded input movies (one per stage plus a full run) and stops at the first RAM, VRAM, CGRAM or OAM difference, as zelda3 does.
4. **Done** when every routine in `symbols/rom.txt` has a C version, lockstep passes the full-run movie, and the C build plays start to finish with no ROM code executed except asset loading.

---

## What the recomps are worth to us

| Project | What it is | Use to us |
|---|---|---|
| [mstan/megamanxsnesrecomp](https://raw.githubusercontent.com/mstan/megamanxsnesrecomp/HEAD/README.md) | Playable PC port of MMX. C is **generated** from the ROM at build time, hand-written C on top. Targets our exact ROM (sha1 `c652…2097`). PolyForm Noncommercial. | **High as a reference, low as source.** Its per-bank `recomp/bank*.cfg` files list function entry points and dispatch hints, which tell us where our tracer is missing code. Its replay tool shows how to diff WRAM per frame. Its generated C is machine output with no names, so it is not the readable C we want, and its license stops us copying it. |
| [snesrecomp](https://github.com/mstan/snesrecomp) (now RetroPortingToolKit) | The 65816→C recompiler behind it. Tracks M/X, cosimulates against Snes9x/bsnes libretro cores, fuzzes the CPU. | **Medium.** A second opinion on M/X and function boundaries, and a model for the Phase 4 harness. Licence again rules out copying. |
| [MegaManX2Recomp](https://raw.githubusercontent.com/mstan/MegaManX2Recomp/HEAD/README.md) | Same pipeline for X2. Imports DiztinGUIsh annotations (CPU modes for 32k instructions). | **Low for X1.** Confirms that DiztinGUIsh projects for these games exist and that X2/X3 share engine ideas, useful later. |
| [snesrev/zelda3](https://github.com/snesrev/zelda3) | Hand-written C reimplementation of ALttP, verified by per-frame RAM comparison, LakeSnes for PPU/DSP. | **High as a method.** Phase 4 copies its approach (not its code). |
| [nathanialf/dream](https://raw.githubusercontent.com/nathanialf/dream/HEAD/README.md) | Byte-identical asar disassembly, then a C port with lockstep checks. MIT. | **Highest as a template.** Same two-layer plan as ours; its tracer design matches Task 4. |
| Data Crystal / TASVideos maps | RAM and ROM address lists for Rev 1. | **High.** Seed for `symbols/` in Task 6. |
| DiztinGUIsh | GUI SNES disassembler with CPU-mode tracking. | **Optional.** Useful for eyeballing hard banks; our own tracer stays the source of truth so the build is scripted. |

Bottom line: the recomps will speed up finding code and checking behaviour, but they do not replace the decompilation. They produce a working game, not readable, named, documented source.

## How rogue_squadron64's methods carry over

| rogue_squadron64 | Here |
|---|---|
| splat + yaml + symbol files, never hand-edit `asm/` early | `trace.py` + `hints.yaml` + `symbols/`, re-emit instead of editing until Phase 3 |
| Full build always matches, sha1 gate | `check_build.py` gate on every commit |
| `check_func.py` per function | Phase 4 `routine_harness` per routine |
| `match_queue.py` / `depth_queue.py` | `progress.py` and the tracer's stop/conflict lists |
| `rename_symbols.py`, `naming_progress.py` | Task 8 |
| Orchestrator + one worker per file, `HANDOFF.md` / `WORKER_BRIEF.md` | Same in Phases 2-4, one worker per bank or system file |
| `docs/` per system, `HISTORY.md`, `ROADMAP.md` | Same |
| m2c, permuter, compiler pinning | No equivalent needed: no compiler to match |
