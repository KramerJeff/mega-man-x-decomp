# Data tables and bank $01 references

This page lists the tables and stored addresses that point into bank $01, and every reference into bank $01 that the emitted asm still writes as a number. The goal (Phase 2c) is that one routine in bank $01 can grow by one byte, with the free space at the end of the bank shrinking by one, and the ROM still runs. Anything that holds a bank $01 address as a plain number breaks that, if the address is after the inserted byte.

Wave 5 (2026-12-13) found no pointer table and no immediate that needs a new hint. It found one emitter gap that breaks a shift: the operands of the 131 `JMP (table,X)` / `JSR (table,X)` instructions in bank $01 (see "Still hard-coded").

## What bank $01 holds

Bank $01 is code (31,433 bytes), its own jump tables, seven short unreached code fragments written as `db`, and $FF padding at the end. It holds no data that other code reads, apart from four tamper checks that read its own code bytes (below).

## References that are already labels

| Kind | Count | How it is emitted |
| --- | --- | --- |
| Jump tables inside bank $01 (61 hinted, 70 found automatically) | 131 tables, 547 entries | `dw code_01xxxx` |
| `JSL`/`JML` into bank $01 from other banks | 78 from bank $00, 3 from bank $02 | `jsl.l name\|$800000` |
| `JSR`/`JMP`/branches inside bank $01 | all | labels |
| Object type tables ($00:F320-$00:F8DD) | 8 tables | they point at the 5-byte stubs in bank $00, whose `JSL` is a label |
| Long reads of code bytes (tamper checks) at $01:943C, $01:960C, $01:995A, $01:995E | 4 | `cmp.l code_018544`, `lda.l code_018544+1`, `lda.l code_01853D`, `cmp.l code_019674` |

No table outside bank $01 has bank $01 entries, and no `code_pointers` hint into bank $01 is needed.

## Why no immediate is a bank $01 code address

A 16-bit immediate can only act as a code address if some code jumps through it. The traced code has no `JMP (abs)`, no `JML [abs]`, no `PER`, no push followed by `RTS` or `RTL`, and no writes to the stack with `n,S`. Every `PEA` pushes a data bank (`$8685`, `$867E`, `$867F`, `$8684`) or a direct page (`$0000`, `$0BA8`, `$0E68`, ...). All 673 indirect jumps are `JMP`/`JSR (abs,X)`; 672 have typed tables and the last is the scheduler's `JMP ($32,X)` in bank $00, whose tasks are all in bank $00.

The 16-bit immediates in bank $01 code that fall inside bank $01's address range are either masks and constants (`ORA #$FF00`, `AND #$8000`, `LDX #$FE88` and the like) or object-field values: speeds stored to +$1A/+$1C and pointers stored to +$20, +$27, +$31 and +$38. They are read with DB $86 (or $85), so they point into banks $06 and $05. See "Field pointers and speeds" in `objects.md`.

## Data bank

The data bank is $86 almost everywhere (set in `reset_init`). Every `PLB` in traced code takes its value from one of: `PEA $86xx` (DB $85, $7E, $7F or $84), `LDA #$7E`/`#$7F`/`#$84`/`#$85`/`#$86`/`#$8D`/`#$AF`/`#$00` then `PHA`, `LDX #$7F` then `PHX`, `PHK` in the NMI and IRQ handlers (bank $80), an `MVN`/`MVP` destination ($00 or $7F), a saved `PHB`, the bank byte of the animation table at $AF:A000 (always $AF), or `$1FAF`, which is the bank byte of a stage pointer ($92-$99). No path sets DB to $01 or $81, so no absolute data read can land in bank $01. The 22 reads with unknown DB are in the scheduler tasks in bank $00 ($00:B0AE-$00:B4C8) and in $02:8021/$02:8026; whatever their DB, it is not $01 or $81.

No `MVN`/`MVP` has bank $01 or $81 as its source (sources are $86, $7F, $8C and $00).

## Long pointer tables checked

These tables hold 24-bit pointers read with `[dp]` addressing. None of them points into bank $01, so none needs typing for the shift. They stay `db` until assets are extracted (Phase 2d).

| Table | Entries | Points into | Read by |
| --- | --- | --- | --- |
| $86:8D24, then every $6F bytes up to $86:909C | 9 tables of 37 three-byte entries, one per stage | banks $92-$99 | stage setup at $00:BAD4-$00:BB4C, into $10/$18/$20/$0B92/$0B95/$0B98 |
| $AF:A000 | 176 three-byte entries, indexed by +$16 | bank $AF | $04:8F07 (animation start), which also loads DB from the bank byte |
| $86:F6F7 | headers for `decompress_task`, bank byte at +4 | banks $9A-$A4 | $00:B275-$00:B289 |
| $89:8000 | three-byte entries, bank byte relative to $89 | bank $89 | $00:86D3-$00:86E9 |
| $8D:8000 | three-byte entries | bank $8D | $00:D6E2-$00:D6EC |

The other `[dp]` reads take their bank from `#$7E`, `#$7F`, `#$85` or from these tables.

A byte scan of every non-code byte in the ROM found 313 three-byte runs that end in $01 or $81 and whose first two bytes are a bank $01 call target. The ones next to data labels in bank $06 (for example `data_06C11F`, `data_06BE81`) are tables of speeds and offsets read one byte or word at a time; no code reads any of them as a pointer. Runs of 16-bit words matching bank $01 call targets are repeated values ($8000, $C040, ...) in graphics banks.

## Still hard-coded

| Where | What | Why it is not typed | Effect |
| --- | --- | --- | --- |
| 131 sites in bank $01 (list below) | The table operand of `JMP (table,X)` and `JSR (table,X)`, emitted as `jmp.w ($B51B,x)` | The emitter labels table entries but not the table operand of an indirect jump. Needs an emitter change: put a label at each table start and write `jmp.w (label,x)`. Not a `data_tables` hint, so left for Task 7 | **Breaks a shift.** Every table after the inserted byte moves and its jump still reads the old address. Task 7's planned `nop` at the first routine of bank $01 moves all 131 |
| $01:9999 (`db`) | `JSR $999E` / `RTL`, a long-call wrapper with its target in the same unreached fragment | Unreached; nothing in the ROM holds $01:9999 as a pointer | Harmless |
| $01:9D63 (`db`) | `JSR $9D67` / `RTL`, a long-call wrapper for the routine at $01:9D67 | Unreached; nothing holds $01:9D63 as a pointer (`objects_update_all` calls $01:9D67 itself) | Harmless while unreached; would jump to the wrong place after a shift before $9D67 if it were ever called |
| $01:FEBB, $01:FEF6 | Stale calls of $1D08 type $0A to $01:A274 and $01:A290 (`jsr.w code_01A273+1`, `code_01A28F+1`) and to $01:9F8A, $01:A18C, $01:9FB2 | Already symbolic; they keep the same wrong target relative to the code | Harmless (the type looks unused) |
| $01:A19D, $01:A1B7 | `LDA [$1A],Y` in the routine at $01:A18C, reached only by the stale call above | Its pointer comes from the caller's slot | Harmless |
| End of bank $01 | $FF padding emitted as `db` | Task 7 removes one byte | Needed by the shift |
| $00:FFDC-$00:FFDF | Header checksum | `check_build` assembles with `--fix-checksum=off`; a shifted ROM keeps the old checksum | Harmless for the game (it never reads it); some emulators warn |

The game checks its own code bytes in four places in bank $01: `cmp.l code_018544` at $01:943C, `lda.l code_018544+1` at $01:960C (the operand of `INC $1F9E`, compared with `#$1F9E`), `lda.l code_01853D` at $01:995A and `cmp.l code_019674` at $01:995E. Each sets bit $80 of $1F9E on a mismatch. $04:9F9C-$04:9FA6 compare code bytes in bank $04 with each other. All are labels, so they still match after a shift.

### Indirect jumps in bank $01 with a numeric table operand

$01:8007, $01:8162, $01:82A3, $01:82F0, $01:839F, $01:840A, $01:8488, $01:8524, $01:8602, $01:865D, $01:871A, $01:8840, $01:8910, $01:89FC, $01:8A51, $01:8B59, $01:8BB3, $01:8E92, $01:8F5A, $01:8FC0, $01:9019, $01:905D, $01:9188, $01:91E9, $01:924B, $01:931A, $01:972A, $01:9841, $01:A064, $01:A22A, $01:A2D4, $01:A330, $01:A397, $01:A3D0, $01:A414, $01:A4CE, $01:A5B8, $01:A61A, $01:A678, $01:A6B1, $01:A70C, $01:A75D, $01:A7A5, $01:A7DE, $01:A8F7, $01:AA80, $01:AB0F, $01:AB30, $01:AB6E, $01:AC08, $01:AC73, $01:AE30, $01:B0C5, $01:B1AA, $01:B45A, $01:B518, $01:B583, $01:B638, $01:B701, $01:B798, $01:B890, $01:B93D, $01:B9FE, $01:BAC1, $01:BB8F, $01:BC93, $01:BE29, $01:C036, $01:C06F, $01:C17C, $01:C24D, $01:C29A, $01:C435, $01:C49A, $01:C540, $01:C5EF, $01:C6A0, $01:C8C8, $01:C940, $01:CB14, $01:CC19, $01:CCBB, $01:CD13, $01:CDC6, $01:D039, $01:D11B, $01:D17D, $01:D2E5, $01:D3C1, $01:D4B7, $01:D557, $01:D6F3, $01:D817, $01:D9A4, $01:DB6A, $01:DCE9, $01:DD4D, $01:DEB9, $01:DF16, $01:E039, $01:E16D, $01:E1B4, $01:E1E6, $01:E24C, $01:E2AC, $01:E33C, $01:E38D, $01:E4BD, $01:E51F, $01:E63A, $01:E6C7, $01:E994, $01:E9ED, $01:EAD8, $01:EBBA, $01:EC52, $01:EE2D, $01:EF1C, $01:EF7D, $01:EFAE, $01:F1F3, $01:F2D8, $01:F4E2, $01:F6AD, $01:F8A7, $01:F8B3, $01:F931, $01:F953, $01:F967, $01:F976, $01:FE98.
