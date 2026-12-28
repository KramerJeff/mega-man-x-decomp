# Mega Man X decompilation

## Goal
Turn Mega Man X (USA) Rev 1 (sha1 c65216760ba99178100a10d98457cf11496c2097) into a byte-matching asar disassembly, then a behavioural C port.

## Environment
- Python: `C:\Users\jeffk\AppData\Local\Programs\Python\Python312\python.exe` (call by full path; `python` on PATH is a Store stub).
- asar 1.91: `tools/bin/asar.exe`
- Snes9x: `C:\Program Files\Snes9x`
- Mesen2: `C:\Tools\Mesen2`
- ROM: the `.sfc` in the repo root, or the path in env `MMX_ROM`.

## Gate
Run `python -m pytest`, then `python tools/check_build.py`. The second prints `raw data refs: N`, `raw indirect: N`, `raw jumps: N`, `raw table words: N`, `long data table words: N`, `offset words: N`, `ram operands named: N`, `hardware operands named: N`, `ram operands yield-dependent: N`, `hardware operands yield-dependent: N`, `struct operands named: N`, `index struct operands named: N` and `index struct operands yield-dependent: N` lines, then must print `MATCH c65216760ba99178100a10d98457cf11496c2097`.

## Commands
- `python -m pytest` (full suite, the gate; runs on pytest-xdist by default, about 50 seconds; one worker builds the real ROM once and shares it)
- `python -m pytest -n 0` (the same suite run serially, about 100 seconds; `-p no:xdist` fails because `pytest.ini` passes `-n`)
- `python -m pytest -m "not real_rom"` (fast edit loop, about 20 seconds; skips every test that uses the real ROM or the session `real_check` fixture)
- `python -m tools.suggest [--bank $BB] [--limit N]`
- `python -m tools.validate_hints` (checks every hint; must print nothing); `--redundant` lists `direct_pages` and `index_registers` hints the tracker already proves, removing candidates one at a time (slow, about 17 minutes; not part of the gate)
- `python tools/check_build.py [--no-emit]`
- `python -m tools.trace`
- `python -m tools.symbols export`
- `python -m tools.rename_symbols old=new [--dry-run]` (the only way to rename a symbol)
- `python -m tools.name_queue [--bank $BB] [--limit N]` (unnamed routines, most called first, then smallest; prints `code_BBAAAA  size  callers  named callees/callees`)
- `python -m tools.progress`
- `python -m tools.build_port` (builds the C port and runs the routine harness; `--build-only` skips the harness)
- `python -m tools.verify_port [--only NAME] [--frames N] [--seeds N]` (plays the whole C game in step with the ROM; see `docs/systems/c_port.md`, "Whole game")
- `python -m tools.import_tas LOG MOVIE [--ending N]` (turns a log from `tools/snes9x/tas_log.lua` into a movie for `mmx.exe`; see README "Import a TAS")
- `python -m tools.report` (regenerates `docs/COVERAGE.md`)
- `python -m tools.shift_build --at '$01:8000' [--out build/shifted.sfc]` (builds a ROM with one `nop` inserted before an instruction, or one `$00` byte before data; see README "Relocation check")
- `python -m tools.shift_build --all --out build/shifted_all.sfc` (one ROM with an extra byte in every bank that has room)
- `python -m tools.play_shifted OTHER_ROM [--only NAME] [--frames N] [--seeds N]` (plays the original and another ROM in step and compares the screen and sound memory; about 15 minutes)
- `python -m tools.rom_facts [--only NAME] [--add] [--save]` (logs what the original ROM does on every test movie into `build/facts/`, over an hour; `--save` writes `config/db_facts.yaml`; see `docs/systems/rom_facts.md`)
- `python -m tools.import_cdl file.cdl`
- `python -m tools.import_db_trace LOG` (merges a Mesen2 log from `tools/mesen/db_trace.lua` into `config/db_trace.yaml`; see README "Data bank trace")
- `python -m tools.extract_assets` (writes `assets/<name>.bin` for every range in `config/assets.yaml`; `assets/` is regenerated from the ROM on every `check_build` run and never committed); `--from-spc` rewrites `config/assets.yaml` from `config/spc.yaml`, one asset per layout piece (BRR sample, part or track) for blocks with a layout, and one per non-driver upload payload otherwise, split at a bank boundary into `_a`/`_b`

## Rules
- Target ROM: `Mega Man X (USA) (Rev 1).sfc`, 1,572,864 bytes, sha1 `c65216760ba99178100a10d98457cf11496c2097`. LoROM.
- The ROM, and any file holding bytes copied from it (`assets/`, generated `asm/` with `db` blocks), is never committed. Add both to `.gitignore` before the first commit.
- Every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- Never work on `main`; one branch per feature. All git work is done by a Sonnet agent.
- Test-driven: every tool gets its failing test first.
- No code comments in source or tools. Explanations go in `docs/`.
- Recomp code is PolyForm Noncommercial. Read it and compare against it, never copy its code into this repo.
- Names are `snake_case` for routines and RAM (`player_dash_update`, `wram_player_x_pos`, `sram_copy_check_player_update` for $70:0000-$7D:7FFF), `UPPER_SNAKE` for constants.

## C port rules
- No inline assembly and no `__asm__` blocks in the C port.
- No code whose only purpose is to make the RAM comparison pass. If the C and the original disagree, fix the C to do what the original does.
- Keep an original-game bug only when the disassembly shows it. Write each one up in `docs/systems/bugs.md` with the routine and what it does wrong.

## Research loop
1. `python -m tools.report` and `python -m tools.suggest` list stops, candidates and unused hints.
2. Trace a system by hand, then add hints to `config/hints.yaml`. Script-generated jump tables live in `config/hints_generated.yaml`; an address may not appear in both files. Pointers inside mixed records are `record_pointers` entries in `config/hints.yaml` (see `docs/systems/bank_05.md`, "Record pointer entries").
3. Run `python -m tools.validate_hints`, then re-run the gate; coverage must not drop. Investigate unused hints and remove one only if it is wrong; returns hints whose callers are not traced yet are listed as waiting for callers.
4. Write findings to `docs/systems/<name>.md`.

`docs/COVERAGE.md` is generated; never edit it by hand. Hand-written lists go in `docs/systems/`.

## Hint keys
`jump_tables` (at, table, count, bank), `code_tables` (table, count, bank, m8, x8, stride, long), `data_tables` (table, count, bank; stride 2, 16-bit pointers into data, emitted as `dw label`), `long_data_tables` (table, count; 3-byte 24-bit pointers into data, emitted as `dl label`, or `dl label|$800000` when bit 7 of the bank byte is set; a read inside an entry is emitted as `table+offset`), `record_pointers` (start, stride, offset, bank, then exactly one of count, end or end_byte; a run of records with a 16-bit data pointer at `offset` in each, emitted as `dw label`; with `long: true` the pointer is 24 bits, there is no `bank`, and it is emitted as `dl label` with the mirror bit kept; `end` stops at the first record whose word at offset 0 equals it, `end_byte` at the first whose byte at offset 0 equals it, and a run that reaches the end of the bank without one is refused; runs may not overlap), `code_pointers` (at, bank, m8, x8; immediate operands only), `code_pointer_halves` (hi, lo, bank, m8, x8; two 8-bit `LDA #imm` sites that hold the high and low byte of a code address), `data_pointers` (at, bank; a 16-bit immediate of LDA, LDX, LDY, ADC, CMP, CPX, CPY or PEA that holds an offset into data in ROM bank `bank`, emitted `#label&$FFFF`), `data_pointer_pairs` (lo, bank_at, bank; a 16-bit immediate offset and an 8-bit immediate bank byte that together name one data address; `bank` is the bank the byte must name; the bank byte keeps its $80 mirror bit), `data_pointer_halves` (hi, lo, bank; two 8-bit immediates, `LDA #imm` with m8 or `LDX`/`LDY #imm` with x8, that hold the high and low byte of an offset into data in ROM bank `bank`, emitted `#(label>>8)&$FF` and `#label&$FF`), `offset_tables` (base, end, note, optional form; a structure whose words are offsets from `base`, `end` its last byte, same bank, `base` before `end`, no two ranges overlap; `form` names the walk in `tools/offset_words.py` that finds the words, which are then emitted as `dw target-base`, and the walk must end at `end`; `shift_build` refuses an insert after `base` and up to `end`, unless it is at a record start of a table with a `form`, or `--force` is given), `not_routines` (list of addresses that look like unnamed routines but are not; `name_queue` skips them), `returns` (callee: [m8, x8]), `inline_args` (callee: byte count), `entries` (addr, m8, x8), `data_banks` (instruction: DB byte; bit 7 is kept, mask it before use), `direct_pages` (at, then exactly one of value or struct; forces the direct page at that traced instruction and along the flow until D changes; `value` is a word, `struct` a name in `config/structs.yaml`; direct-mode operands without an index are named by struct field when D is a struct or a number equal to a struct `base`, by RAM name when D is 0; `,x` and `,y` direct operands are named only when D is 0 and the index register holds a slot, by the field of that slot's struct), `index_registers` (at, reg: x or y, struct; forces the 16-bit index register to hold that struct (a plain struct or a variant; not checked against slot starts) from that instruction on, along the flow, until the register is written; a variant meets its parent's slot starts at their nearest shared struct), `indexed_bases` (at, symbol; at an indexed absolute or long instruction, writes the operand relative to that RAM symbol as `symbol-d,x` or `symbol+d,x`; refused when the instruction is not traced or not indexed, the symbol is not a RAM name or the distance is over $FF; `rename_symbols` rewrites `symbol:` in `config/hints.yaml` and `config/hints_generated.yaml`), `reject` (instruction addresses). Unknown keys are errors.

## Layout
- `config/`: `hints.yaml` (entry points, jump tables, returns), `hints_generated.yaml` (script-generated jump tables), `db_trace.yaml` (data bank values logged at task resumes and starts, merged by `tools/import_db_trace.py`), `db_facts.yaml` (data bank of every absolute data read the tracer cannot prove, logged from the real ROM; written by `tools.rom_facts --save`), `assets.yaml` (ROM ranges extracted to `assets/`), `spc.yaml` (sound-RAM blocks and the SPC700 driver; layout kinds `pointers`, `directory`, `records`, `brr`, `split`, `tracks` and `sequences`, see `docs/systems/sound.md`, "Typed layouts"), `port_merged.yaml` (routines with no C function of their own because their work is done inside another C function or table; `tools.progress` counts them as ported), `structs.yaml` (direct page structs: `structs: {name: {base, fields: [{name, offset, size, holds}], lists: [{base, stride, count}]}}`; `holds` is optional, on a 2-byte field: the word is a slot of that struct, so an index register loaded from it holds the struct; `lists` is optional and gives the slot starts `base + k * stride` for `0 <= k < count`, which the index register tracker matches; `base: null` means the struct is used only through `direct_pages` hints; a variant has `extends: <struct>` and optional `drop: [FIELD, ...]`, takes its parent's fields minus `drop` plus its own (own fields carry the variant's prefix, may reuse a dropped offset), has no `base` and no `lists`, and is named by `direct_pages` and `index_registers` hints; two struct values meet at their nearest common ancestor, and a struct meets a slot start or base number at the nearest common ancestor with that slot's struct; field names are UPPER_SNAKE with the struct's prefix, written to the generated `asm/structs.asm`; renamed with `rename_symbols`), `layout.yaml` (`files: [{path, start, end}]`; moves the lines from the label of `start` up to the label of `end` (exclusive, same bank; a symbol or `$BB:AAAA`) out of `asm/bank_XX.asm` into `asm/<path>`, which is lower-case `dir/name.asm` with `snake_case` parts, and leaves `incsrc "<path>"` in the bank file; `end` is required; pieces may not overlap or share a path)
- `symbols/`: `rom.txt` and `ram.txt` (name = address ; size; `ram.txt` takes $7E-$7F and SRAM at $70:0000-$7D:7FFF)
- `tools/`: rom, opcodes, decode, hints, trace, suggest, name_queue, validate_hints, report, layout, emit, emit_data, emit_spc, hardware, structs, check_build, symbols, rename_symbols, import_cdl, import_db_trace, import_tas, progress, extract_assets, gfx_decompress, spc_opcodes, spc_decode, spc_trace, spc_track, offset_words, bank_facts, rom_facts, play_shifted
- `tools/snes9x/`: Snes9x 1.43 rerecording Lua scripts (`tas_log.lua` logs the pad and lag of a TAS)
- `port/movies/`: movies kept in the repo (`full_run.txt`, a full any% run)
- `tools/mesen/`: Mesen2 Lua scripts (`db_trace.lua` logs the data bank at task resumes and starts)
- `tests/`: pytest, one file per tool
- `assets/`: extracted binary ranges (ignored by git)
- `asm/`: generated asm (ignored by git): `main.asm`, `bank_XX.asm`, `hardware.asm`, `structs.asm` and the `dir/name.asm` pieces from `config/layout.yaml`; tools read a bank through `tools.layout.bank_view`, which inlines its pieces
- `docs/`: README (index of every doc), HISTORY, ISSUES (open and fixed problems), generated COVERAGE.md
- `docs/systems/`: hand-written notes per game system
