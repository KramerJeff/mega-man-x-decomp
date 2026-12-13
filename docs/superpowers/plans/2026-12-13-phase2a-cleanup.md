# Phase 2a cleanup

Fixes from the Phase 2a final review, done on `feature/phase2-disassembly` before merge.

## Global constraints
- `python tools/check_build.py` prints `MATCH c65216760ba99178100a10d98457cf11496c2097` after every commit.
- Test first for every behaviour change. No code comments or docstrings.
- Real coverage must not drop: code bytes stay 38,050 unless a change is explained in the report.
- ROM, asm/, build/, assets/, *.cdl never committed.

## Tasks

### 1. Split hints out of trace.py
- Move the hint dataclasses (`JumpTable`, `CodePointer`, `CodeTable`, `Hints`), `parse_addr` and `load_hints` into `tools/hints.py`. `tools/trace.py` re-imports them so existing imports keep working.
- Move `_pc_or_none` to `tools/rom.py` as public `pc_or_none(rom, addr)`; update trace.py and suggest.py.
- Add one address formatter `fmt_addr(addr) -> "$BB:AAAA"` in `tools/rom.py` and use it in every hint error and report line that prints an address.

### 2. Strict hint loading
- Unknown top-level keys raise `ValueError` naming the key.
- One helper checks required keys per item and raises `ValueError("<section>[<index>]: missing <key>")` instead of a bare KeyError.
- `count` and `stride` must be positive integers; otherwise `ValueError`.
- `returns` accepts both the current `[m8, x8]` list and `{m8:, x8:}` mapping.
- `CodeTable(long=True)` built directly defaults to stride 3 (`__post_init__`).
- A malformed or out-of-ROM table hint gets stop reason `bad_hint`, not `non_rom_target`.

### 3. Unused-hint reporting
- `CodeMap` gains `unused_hints`: a sorted list of `(kind, "$BB:AAAA")` for each jump_table, code_pointer, code_table, returns, inline_args or entry hint the trace never applied (code_pointer reached with an 8-bit immediate or never reached; returns callee never called by JSR/JSL; jump_table `at` never reached; etc).
- code_pointers fire only on immediate operands, not absolute ones.
- report.py adds an "Unused hints" section and key `unused_hints`.
- Remove the two unused returns hints `$02:8307` and `$02:8321` from config/hints.yaml once the report confirms they are unused.

### 4. Auto-table fixes
- In `_guess_table`, only lower `lowest` when the target is at or above the table start; a backward target must not end the table.
- Guessed and hinted table bytes are recorded as data owned by the table; a path that decodes into them stops with reason `overlap`, including the fall-through after a `JSR (abs,X)` whose table follows it directly.

### 5. Determinism and report clean-up
- Trace work list processed in a fixed order so reversing entry/hint order gives identical `conflicts`, flags and labels. Test: trace with entries reversed equals trace with entries forward.
- Report lists auto tables and conflicts sorted by address.
- Summary shows the real table-candidate total (not the 50 cap); key renamed `table_candidates`, list still capped at 50.
- `report()` takes `with_suggest=True`; the real-ROM report test passes False where it does not check candidates.
- Remove leftover `getattr` defaults in report.py; replace `vars()` on auto tables with explicit fields.
- `code_bytes` excludes instructions emit skipped as overlapping inline bytes.

### 6. CLAUDE.md
Add the suggest command, that docs/COVERAGE.md is generated (hand lists go in docs/systems/), the research loop, a short hint-key summary, rename only via tools.rename_symbols, docs/systems/ and tools hints/suggest/report in Layout, and that the full suite takes about a minute.
