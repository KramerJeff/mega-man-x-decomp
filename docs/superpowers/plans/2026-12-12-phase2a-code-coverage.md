# Phase 2a: Code Coverage Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Grow the share of the ROM that the tracer knows is code, from 477 bytes today toward every reachable routine, while the build keeps matching.

**Architecture:** Survey of the real ROM (2026-12-12) shows why the trace is shallow. Reset sets up a stack switch at `$00:8060`, loads code addresses `$852C` and `$8580` as immediates (task start points for a task scheduler), then idles in `BRA $8097`. NMI and IRQ dispatch through inline jump tables placed right after `JMP ($xxxx,X)` at `$83E8` and `$84B8`. Adding those two tables by hand grows the trace to 1,318 bytes and leaves zero stops, because the rest of the game is reached through scheduler tasks, not calls. So this phase teaches the tracer three more ways code is reached (inline jump tables, code addresses held in data or immediates, calls followed by inline arguments), adds a report that shows every gap, then runs research waves that read the code and add hints. Coverage from a Mesen2 playthrough (user-driven) feeds in at any time through `tools/import_cdl.py`.

**Tech Stack:** Python 3.12 + pytest, asar 1.91, Mesen2 (user).

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, Phase 2 milestone 1 ("Every reachable instruction is text"), plus the final Phase 1 review notes in this plan's Global Constraints.

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`; every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/` and `*.cdl` are never committed.
- Never work on `main`; branch is `feature/phase2-disassembly`. Git work by a Sonnet agent.
- Test-driven for every tool change; research tasks are gated by `check_build` MATCH and the report numbers instead.
- No code comments or docstrings; explanations go in `docs/`.
- Hints in `config/hints.yaml` use `"$BB:AAAA"` address strings.
- An automatic guess never overrides a hand-written hint; every automatic guess is listed in the report so a person can confirm or reject it.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied.

## Review Focus

1. **Inline table runs into code.** The inline-table guess must stop at the lowest target address, so the code right after a table is never read as pointers. Test in Task 2.
2. **A non-code immediate taken as a code address.** `LDA #$8000` used as a number must not become an entry without a hint. Test in Task 3.
3. **Inline-argument bytes decoded as code.** After a call with inline arguments the tracer must resume after them, and the emitter must write them as `db`. Test in Task 4.
4. **Hint rejection.** A hint marked `reject` for an automatic guess must suppress it permanently. Test in Task 2.
5. **Report drift.** The report must agree with `check_build` on overlap and unplaced counts. Test in Task 1.

---

## File Structure

```
tools/trace.py        + overlap stops, auto inline tables, code_pointers, code_tables, inline_args
tools/emit.py         + db for inline-argument bytes, raw-offset branch count
tools/report.py       new: coverage and gap report (markdown to stdout and docs/COVERAGE.md)
tools/suggest.py      new: candidate code addresses from immediates and tables, for research waves
config/hints.yaml     grows with each research wave
docs/COVERAGE.md      generated report, committed (counts and addresses only, no ROM bytes)
docs/systems/*.md     one note per system the research waves explain
docs/HISTORY.md       one line of numbers per wave
```

---

### Task 1: Coverage report and overlap stops

**Files:** Create `tools/report.py`, `tests/test_report.py`. Modify `tools/trace.py`, `tools/emit.py`, `tests/test_trace.py`.

**Interfaces:**
- Consumes: `trace_project(rom, root)`, `emit(...)` (its `skipped` and `unplaced` counts), `load_symbols`.
- Produces: tracer adds `Stop(addr, "overlap")` when a path starts decoding on a byte owned by an already-decoded instruction, and stops that path. `emit` exposes `raw_branches` (count of branch operands written as raw offsets). `report(rom, cm, symbols, emitted) -> dict` with keys `code_bytes`, `code_bytes_by_bank` (dict bank → bytes), `stops_by_reason`, `stops` (list of `(addr, reason)`), `conflicts`, `skipped_overlaps`, `unplaced_symbols`, `raw_branches`, `auto_tables` (list of guessed tables, filled in Task 2), `code_pointer_candidates` (Task 3). `render_markdown(r) -> str`. CLI `python -m tools.report` prints the markdown and writes `docs/COVERAGE.md`.

- [ ] **Step 1: Failing tests**: an entry landing inside an earlier instruction yields one `overlap` stop and no duplicate bytes in `code_bytes`; `report` on a synthetic ROM returns per-bank bytes that sum to `code_bytes`; `render_markdown` contains a row per stop reason; on the real ROM, `report` `skipped_overlaps` and `unplaced_symbols` equal what `check()` prints.
- [ ] **Steps 2-5:** run → fail, implement, run → pass, commit. Run `python -m tools.report`, commit `docs/COVERAGE.md`.

### Task 2: Automatic inline jump tables

**Files:** Modify `tools/trace.py`, `tests/test_trace.py`, `tools/report.py`.

**Interfaces:**
- Produces: `trace(..., auto_tables=True)`; when a `JMP (abs,X)` or `JSR (abs,X)` has no hint and its table starts at the byte right after the instruction, the tracer reads 16-bit pointers (each ≥ `$8000`) until the table reaches the lowest target seen so far, and treats them as a `JumpTable` with `auto=True`. Hints gain `reject: ["$BB:AAAA", ...]` (instruction addresses whose guess is suppressed). `CodeMap.auto_tables: list[JumpTable]`.

- [ ] **Step 1: Failing tests**:

```python
def test_inline_table_stops_at_lowest_target():
    rom = make_rom({0x8000: b"\x7C\x03\x80" + b"\x09\x80\x0A\x80" + b"\x00" + b"\x60\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert [t.count for t in cm.auto_tables] == [2] and {0x8009, 0x800A} <= cm.labels

def test_rejected_guess_is_a_stop():
    rom = make_rom({0x8000: b"\x7C\x03\x80\x09\x80\x0A\x80\x00\x60\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(reject=[0x8000]))
    assert cm.auto_tables == [] and cm.stops[0].reason == "indirect"

def test_hint_beats_guess():
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8003, count=1, bank=0)])
    rom = make_rom({0x8000: b"\x7C\x03\x80\x09\x80\x0A\x80\x00\x60\x60"})
    assert trace(rom, [Entry(0x8000, True, True)], hints).auto_tables == []
```

- [ ] **Steps 2-5:** run → fail, implement, run → pass, commit.
- [ ] **Step 6:** Real ROM: expect the `$83E8` (3 entries) and `$84B8` (4 entries) tables to be found automatically and code bytes ≥ 1,318. Regenerate `docs/COVERAGE.md`, confirm `check_build` MATCH, commit.

### Task 3: Code addresses held in immediates and data tables

**Files:** Modify `tools/trace.py`, `tests/test_trace.py`. Create `tools/suggest.py`, `tests/test_suggest.py`.

**Interfaces:**
- Produces: Hints gain `code_pointers: [{at: "$BB:AAAA", bank: "$BB", m8: bool, x8: bool}]` (the instruction at `at` has a 16-bit immediate that is a code address in `bank`; the target becomes an entry with the given widths) and `code_tables: [{table, count, bank, m8, x8}]` (a table of 16-bit code addresses that is not jumped through directly, such as task start tables; `stride` optional, default 2; `long: true` for 24-bit entries). `suggest(rom, cm) -> list[Candidate]` where `Candidate(at:int, target:int, kind:str, score:int)`; a candidate is a 16-bit immediate ≥ `$8000` loaded in 16-bit mode, or a run of ≥ 3 words ≥ `$8000` in untraced bytes, whose target decodes ≥ 8 instructions without BRK, COP, STP, WDM or running into traced data; `score` is the decoded length. CLI `python -m tools.suggest [--bank BB]` prints candidates, best first.

- [ ] **Step 1: Failing tests**: a `code_pointers` hint makes the immediate's target an entry and a label; without the hint the same immediate adds nothing; `suggest` ranks an immediate pointing at real synthetic code above one pointing at `00 00 00` bytes; a `code_tables` hint with `count=3` adds three entries; `long: true` reads 3-byte entries.
- [ ] **Steps 2-5:** run → fail, implement, run → pass, commit.

### Task 4: Calls followed by inline arguments

**Files:** Modify `tools/trace.py`, `tools/emit.py`, tests for both.

**Interfaces:**
- Produces: Hints gain `inline_args: {"$BB:AAAA": N}`: after any `JSR`/`JSL` to that callee the next `N` bytes are arguments, the path resumes after them, and those bytes are recorded in `CodeMap.inline_data: dict[int, int]` (start → length). `emit` writes recorded inline-argument bytes as `db` even if another path decoded them, and they count in the report as data, not gaps. If the callee's argument bytes contain code addresses, a separate `code_tables` hint covers them (no automatic inference).

- [ ] **Step 1: Failing tests**: with `inline_args` 2 for callee `$8010`, `JSR $8010; dw $1234; RTS` traces the `RTS` at `$8005` and never decodes `$8003`; the emitted bank file contains `db $34,$12` and reassembles byte-exact; without the hint the bytes decode as code (documenting the default).
- [ ] **Steps 2-5:** run → fail, implement, run → pass, commit.

### Task 5: Research wave 1 — boot, NMI, IRQ and the task scheduler

A reading task, done by an agent with the tools, not TDD code. Gate: `check_build` MATCH, `pytest` green, report numbers up.

**Files:** Modify `config/hints.yaml`, `symbols/rom.txt`, `docs/HISTORY.md`, `docs/COVERAGE.md`. Create `docs/systems/boot_and_interrupts.md`, `docs/systems/task_scheduler.md`.

- [ ] **Step 1:** Read the traced code from reset (`$00:8000`), the stack switch at `$8060`, the immediates at `$807F`/`$8088`, the idle loop at `$8097`, NMI (`$8168`), IRQ (`$84A1`) and the two inline tables. Work out how a task is created, stored, and resumed (which RAM holds task slots, how the stack pointer and return address are saved).
- [ ] **Step 2:** Add `code_pointers` / `code_tables` / `inline_args` / `returns` hints that encode what Step 1 found; use `python -m tools.suggest` for candidates and confirm each by reading the target.
- [ ] **Step 3:** Name each routine you understand in `symbols/rom.txt` with `python -m tools.rename_symbols code_BBAAAA=name`.
- [ ] **Step 4:** Write the two system notes: what the code does, the RAM it uses, the routines by name, in plain English.
- [ ] **Step 5:** Run `python -m tools.report`, `pytest`, `check_build`; add a line to `docs/HISTORY.md` with before/after code bytes; commit.

### Task 6: Research wave 2 — the game-mode dispatcher and first scheduler tasks

Same shape as Task 5, starting from the task entry points Task 5 found (`$852C`, `$8580` and any others). Goal: reach the title screen and game-mode state machine, name its states, and write `docs/systems/game_modes.md`. Stop the wave when code bytes have at least doubled from the Task 5 result or after the dispatcher's every state is traced, whichever is first, and list what is still unreached in `docs/COVERAGE.md`.

---

## After this plan (Phase 2b, separate plan)

- More research waves, bank by bank, until the report shows zero stops and zero conflicts and every CDL-code byte is traced.
- Relocatable output: raw-offset branches become `label+N`, absolute operands become symbols.
- Typed data: pointer tables as `dw label`, assets extracted by `tools/extract_assets.py`.
- SPC700 sound driver disassembly.

## Your part (in parallel)

The fastest single boost is a Mesen2 playthrough with the code/data logger on (README, "Coverage from play"), then `python -m tools.import_cdl build/mmx.cdl`. Even ten minutes covering the title screen and one stage will expose code that static reading takes many waves to reach.
