# Bank $06

Research wave 9 (Phase 2g Task 4, 2026-12-14). Bank $06 is data, plus one object handler at $06:E3A0-$06:E3E9 and 1,468 bytes of $FF padding at the end ($06:FA44-$06:FFFF). The game runs with DB $86 almost everywhere (`data_tables.md`), so every absolute data read with a known bank lands here. This page lists the references into the bank, the hints that type them, and what is still open.

Verdict: not shiftable yet. The insert the plan uses, at $06:E3A0, still has 6 references that point into the moved part and stay numbers: 5 raw data refs in the graphics tasks and the base `ADC #$F1B7`. An insert at $06:8000 has those and several hundred more. See "Open blockers".

## Who reads bank $06

| Kind | Count | State |
| --- | --- | --- |
| Absolute reads with DB $86 (strict view) | most of the data reads in the game | labels |
| Absolute reads with DB $86 only in the keep view (yield-dependent) | 767 | labels; only a Mesen trace can verify them |
| Long reads `$86:xxxx` / `$06:xxxx` | all | labels |
| Absolute reads with unknown DB (raw data refs) | 22 | numbers; see "Raw data refs" |
| `MVN` with source bank $86 | 35 | the `LDX #imm` source is now a `data_pointers` hint |
| 16-bit immediates used as a bank $06 address | about 400 | 3 typed ($07:F7E1, $00:C2F9, $00:C32E); the rest open |
| Pointer tables inside bank $06 | 17 typed, at least 7 open | see below |
| DMA and HDMA sources in bank $86 | 5 sites | 1 typed (`$86:89B0` halves); the rest open |

## The moved part of an insert at $06:E3A0

| Range | What | Read by |
| --- | --- | --- |
| $06:E3A0-$06:E3E9 | object handler (code) | `JSL` from its bank $00 type stub; long read at $00:F53E |
| $06:E3EA-$06:E4E1 | small tables: speeds ($E3EA), bytes ($E3FA-$E3FD), words at $E40A read in pairs by $07:F68E/$07:F695 with X = +$0B + 8 (stored to +$1A/+$1C), 6-byte records from base $E41A read through `#$E41A` + 6 × +$0B at $07:F7E1 (the two views overlap), index bytes ($E444-$E4DC) | absolute reads with DB $86 in banks $01, $02, $03, $07, $08 |
| $06:E4E2-$06:E4FB | `camera_region_table`: 13 pointers, one per `wram_level_id` | $01:F6CF |
| $06:E4FC-$06:E645 | second level: 13 lists, 165 pointers in all, to region records | $01:F6D7 (`LDA $0000,X`) |
| $06:E646-$06:ECCF | 163 region records | $01:F6E3-$01:F702 |
| $06:ECD0-$06:EDE7 | `camera_region_writes`: 70 used 4-byte entries (RAM address, value); entries 70-71 ($00C0/$00C9) are never selected | $01:F711/$01:F715 |
| $06:EDE8-$06:EE0F | bit masks | |
| $06:EE10-$06:EF36 | hex digit characters ($EE10), bit masks ($EE20), sine and cosine words ($EE37-$EF36) | many readers, all labels |
| $06:EF37-$06:F1B6 | damage table: 20 words of offsets from $EF37, then byte rows | $04:9E2A-$04:9E73 |
| $06:F1B7-$06:F308 | 169 words of offsets from $F1B7, one per graphics set | $00:B171, raw |
| $06:F309-$06:F52D | graphics set records | $00:B183 (`LDA $0000,Y`) |
| $06:F52E-$06:F56E | a rising byte table (0, 3, 6, 9, ...) that no offset reaches | |
| $06:F56F-$06:F5E6 | `gfx_list_table`: 60 pointers to graphics lists | $00:B2EF, $00:C5B6 (DB $86) and $00:B395 (raw) |
| $06:F5E7-$06:F6F6 | graphics lists | $00:B2F8, $00:B39E |
| $06:F6F7-$06:FA43 | 169 decompression headers of 5 bytes (length, address, bank $9A-$AA); the long pointers are typed (`record_pointers`, `long: true`, Phase 2i Task 3) | $00:B275, $00:B284, $00:B289, raw |
| $06:FA44-$06:FFFF | $FF padding | `shift_build` removes one byte here |

### Camera regions

`obj_1d08_00_load_region` ($01:F6B8) reads `camera_region_table` by `wram_level_id` (index 2 × $1F7A), adds 2 × the spawn parameter +$0B, and reads the second-level word with `LDA $0000,X` (DB $86). That word is a region record:

- 4 words: right, left, bottom and top bounds. The routine skips the record when `wram_player_x_pos` ≥ word 0 or < word 1, or `wram_player_y_pos` ≥ word 2 or < word 3.
- bytes, ended by $00: each byte n (1-70) selects entry n-1 of `camera_region_writes`, whose RAM address ($1E5E, $1E60, $1E68 or $1E6E) gets the value. These sit next to `wram_obj_camera_x` ($1E4D), so they are probably camera limits.

The first level is ascending and each list runs to the start of the next one, so the 13 lists hold 4, 8, 11, 25, 12, 11, 17, 14, 18, 15, 12, 17 and 1 words. Every one of the 165 words is the start of a record, the 163 records parse back to back from $06:E646, and the last one ends at $06:ECCF. One record ($06:ECC6) is the target of three words, every other record of one. Each list is a `data_tables` entry.

The first level is typed too: `camera_region_table` is `{table: "$06:E4E2", count: 13, bank: "$06"}`. `validate_hints` and the emitter accept a data table word that points at the exact first byte of another data table, whatever the order of the hints; a word into the middle of another table, or anywhere in its own table, is still refused. The count is 13 because the table ends at $06:E4FB and the first list starts at $06:E4FC, and the 13 lists are the ones above. After a forced insert at $06:E3A0 the 13 words grow by one.

### Graphics lists and sets

`gfx_list_table` is read by `gfx_list_load_inline` ($00:B2EB) with Y = 2 × list number and DB $86 (its callers $00:C59B and $00:C5A3 run with $86), and by $00:C5B6 with DB $86. Each word is used with `LDA ($10),Y`, so the 60 words are bank $06 pointers; they are one `data_tables` entry. A list is an id byte (ended by $FF), then words that become a VRAM address and size in the queue at $0500; it holds no pointer into bank $06.

The table at $F1B7 holds offsets, not pointers: $00:B171 reads the word and $00:B175 adds `#$F1B7`. The table and its records move together, so the offsets stay right for any insert outside $F1B7-$F52D. The decompression headers at $F6F7 hold long pointers into banks $9A-$AA, not into bank $06. Phase 2i Task 3 typed them as one `record_pointers` run (`{start: "$06:F6F7", stride: 5, offset: 2, count: 169, long: true}`, 169 long data table words), each emitted `dl gfx_NN|$800000`; see `graphics_banks.md`. The raw operands at $00:B275, $00:B284 and $00:B289 do not change.

### Base pointer $07:F7E1

The handler at $07:F7D5 computes 6 × +$0B, adds `#$E41A` and keeps the sum in $0C; later it reads `LDA ($0C)` with DB $86 three times, two bytes apart. So `#$E41A` is the start of a table of 6-byte records in bank $06. It is a `data_pointers` hint (bank $06), emitted as `adc.w #data_06E41A&$FFFF`.

## MVN sources

Every `MVN` whose source bank byte is $86 copies from bank $06 to bank $00 (RAM), and its source address is the `LDX #imm` a few instructions before it (no `TAX`, `INX`, `DEX` or other X write in between). The 35 sites, all typed with `data_pointers` (bank $06):

$00:8F18, $00:8F24, $00:C37F, $00:C3A6, $00:C3CD, $00:C3F4, $02:AE38, $02:B159, $02:B17F, $02:E00A, $02:E016, $02:F7E5, $03:F5A5, $03:F7C1, $03:FAE9, $04:AF05, $04:B342, $04:B6F1, $04:B6FD, $07:A5BF, $07:A5CE, $07:A5F8, $07:A61E, $07:A64D, $07:A673, $07:F174, $07:F18A, $08:AC49, $08:AC55, $08:BC37, $08:BC43, $08:D5A2, $08:D5AE, $08:E1A3, $08:E1AF.

They copy 6, 7, 10, 14 or 20 bytes (A + 1) into the HDMA queues at $0AA1 and $0B22 (destinations $0AA1, $0AA8, $0AAF, $0ABD, $0B22, $0B36). All sources are below $06:E3A0. The other `MVN`/`MVP` instructions have sources $00, $7F or $8C.

## Hints added

| Key | Count | Words | What |
| --- | --- | --- | --- |
| `data_tables` | 13 | 165 | the 13 second-level camera region lists, $06:E4FC-$06:E645 |
| `data_tables` | 1 | 60 | `gfx_list_table` ($06:F56F) |
| `data_pointers` | 1 | | $07:F7E1 `ADC #$E41A` |
| `data_pointers` | 35 | | the `MVN` sources above |

`check_build` now prints `data table words: 956` (731 before) and `data pointer immediates: 71` (35 before). Raw data refs stay 22 and yield-dependent refs 767.

Names added to `symbols/rom.txt`: `camera_region_table` ($06:E4E2), `camera_region_writes` ($06:ECD0), `gfx_list_table` ($06:F56F). The offset table at $F1B7 and the headers at $F6F7 have no name, because only raw operands point at them and a name needs a label to sit on. Typing the headers in Phase 2i Task 3 did not change that: a `record_pointers` run labels each pointer entry ($06:F6F9, $06:F6FE, ...), not the table start, so `gfx_stream_headers` would be an unplaced symbol.

## Shift check

Both builds were made with `python -m tools.shift_build --force` and checked with the strict classifier in `tests/test_shift_build.py` (`test_real_rom_forced_shift_bank_six` for $06:E3A0).

| Insert | Grew by one | Bad | Unexplained | Missed |
| --- | --- | --- | --- | --- |
| $06:E3A0 (`nop`) | 157 operands, 238 data table words | 0 | 0 | 0 |
| $06:8000 (`$00`) | 815 operands, 225 data table words | 0 | 0 | 0 |

The classifier only judges typed or labelled references. A second check looked at the 19 known untyped references into the moved part of the $06:E3A0 insert: all 19 point into the moved part and did not grow, so both builds are wrong at those places. For the $06:8000 insert the untyped references in "Open blockers" break it too.

## Untyped word scan ($06:E3A0 insert)

Like the bank $05 scan, this takes every untyped 16-bit word in banks $00-$0F (two bytes in one untyped `db` run, at any offset, and every 16-bit immediate or `PEA` of a traced instruction with no hint) and keeps those equal to a structure start in the moved part. The scratch scan's starts were the 55 places code reaches directly: every data label from $06:E3A0 up to $06:F6FB that an instruction reads, $E41A, $F1B7, $F6F7, $F6F9, $F6FB and the 13 list starts. Records reached only through a typed table are left out, as palettes were for bank $05.

Result of the first scratch scan: 166 words. The test in "The scan as a test" uses a stricter start definition (59 starts, 157 words), so its numbers differ. 19 are the known blockers (`ADC #$F1B7` at $00:B175 and the 13 words of `camera_region_table`, plus the raw operands, which the scan does not list because they are operands of absolute reads, not immediates). The rest are not pointers:

- Banks $0D-$0F (115 words). The only code that reads these banks is the sprite builder at $00:D582-$00:D7CD, which runs with DB $8D, and its long reads of `$8D:8000`/`$8D:8002`; it reads metasprite entries and 3-byte long pointers. No value read from these banks is used as an address with DB $86. Since Phase 2i Task 4 the table and lists in $0D:8000-$0D:AA56 are typed `dl` words (`sprite_banks.md`), so the 5 words found there are gone and the test finds 151 words, not 157.
- Bank $0C (7 words: $D0B4, $DBAE, $DD2A, $DD39, $DE19, $FD7B, $FD9A). Bank $0C after the sound sample sets is read only as a source with bank $8C: sprite frame entries name bank $8C for their tile DMA, and the `MVN` at $00:9038 copies from $8C to $7F. These bytes are tiles.
- Bank $05 sprite frames (8 words: $AAE6, $AAEC, $AAF1, $B0CB, $B0DF, $B0EE, $B0F3, $B375). Each is the source bank byte $7F of a 5-byte frame entry followed by the entry's last byte $E4. Frame entries are read by field.
- Bank $05 palettes (10 words: $BFC3, $BFD1, $C4E9, $C6AB, $CAF3, $CF6B, $DC2F, $EE23, $EF6F, $F127). All are at odd addresses inside the 32-byte-aligned palettes from $05:B700, so each straddles two colours.
- $00:E338: the operand of `REP #$10` and the opcode of `INC $0001`, in the unreached fragment $00:E2CB-$00:E3A7.
- $02:FCF6, $02:FCFD (`LDA $E47F,X`) and $02:FD03 (`LDA $E480,X`): dead code at $02:FCED-$02:FD08, after `BRA $FD09` at $02:FCEB with nothing branching in. $02:FD97 (`SBC $E4BC`): dead code at $02:FD92-$02:FD9E, after `BRA $FD9F` at $02:FD90. These are real reads of bank $06 tables, but they never run.
- $04:8B62: the bytes of a `BNE` (`D0 EC`) in the unreached block $04:833D-$04:8EE9.
- $06:8ADF and $06:8B5D: an HDMA line count $04 and a one-byte value $E5, inside the HDMA tables that `$86:8988` points at. The queue entry made at $00:A4D9-$00:A4F5 uses mode 0 (one byte per line) to register $32 (colour data).
- $06:99F4: the source address word of a 7-byte DMA record (size, VRAM address, source address, source bank $AE) reached from `$86:98C5` and read by `vram_dma_list_queue` ($00:8A87). It is an address in bank $AE. Since Phase 2i Task 4 it is part of a typed long record word (`dl`), so the test no longer finds it.
- $06:CCD2: bytes of the signed byte table at $86:CCD0; $02:C610 reads it with `LDA $CCD0,X` and `ORA #$FF00`, so only the low byte is used.
- $06:CD5B: bytes of the table at $86:CD37, read 8-bit by $02:D17C.
- $06:CFCC: the x and y bytes of a 5-byte hitbox record at $86:CFCC (the bytes repeat every 5); $08:9D9E sets +$20 to `#$CF94` plus a record offset.

So no pointer into the moved part was found beyond the 19 blockers. The scan only finds words that equal a start; a pointer to the middle of a structure, or one built by arithmetic, would not show.

### The scan as a test

`test_real_rom_no_untyped_word_equals_a_bank_six_structure_start` runs the scan on every build. It uses 59 starts (every `data_06xxxx`/`code_06xxxx` label that an instruction operand names in the range $E3A0-$F6FB, the three named tables, the 13 camera list starts, $F1B7, $F6F7, $F6F9, $F6FB) and finds 157 untyped words. Each is allowed by a region rule or a hand-listed word; the test fails on any other word and on any rule that matches nothing. The one word left open is the blocker `ADC #$F1B7` at $00:B175.

Region rules (the readers decide the region, not the value, except the frame rule):

- $0D-$0F: read only by the sprite builder under DB $8D and by long reads; no value is used as a DB $86 address.
- $0C: after the sample sets, read only as a source with bank $8C.
- $05:B700-$05:FF9F: palettes.
- $05:A597-$05:B382, value $E47F only: the bank byte $7F and last byte $E4 of a 5-byte frame entry.
- $00:E2CB-$00:E3A7, $02:FCED-$02:FD08, $02:FD92-$02:FD9E, $04:833D-$04:8EE9: unreached or dead code.

Hand-listed words, each with its reason in the list above: $06:8ADF and $06:8B5D (HDMA line count and value), $06:99F4 (a bank $AE source address), $06:CCD2, $06:CD5B (bytes of byte tables) and $06:CFCC (hitbox x and y bytes).

### The forced shift as a test

`test_real_rom_forced_shift_bank_six` shifts $06:E3A0 in memory and runs the strict classifier: 157 operands and 238 data table words grew by one, 0 bad, 0 unexplained, 0 missed. It also pins the stale set, the references that point into the moved part and did not grow: the five raw data refs (`$00:B171`, `$00:B275`, `$00:B284`, `$00:B289`, `$00:B395`) and the base `ADC #$F1B7` at `$00:B175`. The test fails if the set grows or shrinks. No ROM is built, because it would be wrong at those six places.

### The forced shift at $06:8000 as a test

`test_real_rom_forced_shift_bank_six_at_its_start` inserts a `$00` byte at $06:8000 in memory (no ROM is written) and runs the strict classifier: 817 operands, 369 data table words and 1 `data_pointer_halves` pair grew by one, 0 bad, 0 unexplained, and the classifier's missed list is empty. Its stale set is pinned: all 22 raw data refs and the base `ADC #$F1B7` at $00:B175. A raw data ref counts as stale only if its target bank is the shifted bank; the test file maps each of the 22 raw refs to bank $06 (`RAW_REF_TARGET_BANKS`, from "Trace clears") and fails if the set of raw refs changes. The many untyped immediates that break this insert (see "Task 5b", "Still not growing at $06:8000") are not in either list, because the classifier cannot see an untyped immediate.

## Open blockers

### Trace clears

These run with a data bank the code does not prove. A Mesen trace of the data bank at `task_scheduler_start_task` ($00:80DA) for the two graphics tasks, and at `palette_load_set`, would show it; then each can get a label or a `data_banks` hint. Until then they stay numbers.

| Site | Target | In the $06:E3A0 moved part |
| --- | --- | --- |
| $00:B171 `LDA $F1B7,X`, $00:B175 `ADC #$F1B7` (`gfx_set_queue_vram`, $00:B15B) | graphics set offsets | yes |
| $00:B275 `LDA $F6F7,Y`, $00:B284 `LDA $F6FB,Y`, $00:B289 `LDX $F6F9,Y` (task at $00:B25B) | decompression headers | yes |
| $00:B395 `LDA $F56F,Y` (`gfx_list_load_task`) | `gfx_list_table` | yes |
| $00:B0AE, $00:B0B5, $00:B0BB, $00:B0CE, $00:B0D3, $00:B0DB, $00:B0DF, $00:B0E4 (`stage_gfx_load_task`) | $86:ACEE-$86:ACF3 | no |
| $00:B44D, $00:B454, $00:B458, $00:B498, $00:B49E, $00:B4B1, $00:B4C8 | $86:A1D5-$86:A1DC | no |
| $02:8021, $02:8026 (`palette_load_set`) | the palette set table at $86:8133 | no |

A bank for the $ACEE and $A1D5 reads does not make those structures shiftable on its own; they hold offsets (see "Needs typing").
| the 767 yield-dependent refs | all over the bank | some |

The yield-dependent refs are labels already, so they follow a shift; they are only wrong if the bank does not survive the yield.

### Needs typing

Each of these holds a bank $06 address as a plain number.

- Done: `camera_region_table` ($06:E4E2, 13 words) is typed. The $06:E3A0 insert is left with the 5 raw refs and the `ADC #$F1B7` base, all needing the Mesen trace.
- Hitbox pointers: 378 immediates, 376 stored to +$20 (340 `LDA #`/`LDX #` straight before `STA $20`/`STX $20`, 29 `ADC #base` before `STA $20`, 7 `LDA #` before `STA $0020,X`) and 2 to the player's +$20 at $0BC8 ($03:8664 `#$BB56`, $03:86B8 `#$A552`). `object_test_hitbox_overlap` ($04:9C0E) reads +$20 of both objects with DB $86. 294 distinct values from $A552 to $DE03, all below $06:E3A0. Not counted: `ADC #$F000` before `STA $20` at $00:B7AC adds a step of -$1000, and two stores of small values ($10, $04). Recounted in the final fix wave (2026-12-17). Typing them needs proof that D is an object slot at each store; the tracer does not track D.
- Hitbox pointers stored as halves: 29 more hitbox pointers are built from two 8-bit immediates: `LDA #lo` and `STA $20`, then `LDA #hi` and `STA $21`, with a combined value from $BF02 to $D5AF (all below $06:E3A0). They are not among the 378 above and no hint key types them. The address is the `LDA #lo`; the value is the combined pointer: $01:A770 `#$C036`, $02:C3F9 `#$CCC2`, $02:D978 `#$CDA4`, $03:934C `#$BF0C`, $03:9358 `#$BF02`, $03:9CAD `#$BFB2`, $03:9CDB `#$BFAE`, $03:9E12 `#$BFCA`, $03:AA46 `#$C307`, $03:CB98 `#$CF3B`, $07:C3DA `#$D2F1`, $07:C3F4 `#$D2E8`, $07:C618 `#$D2ED`, $07:C63D `#$D2E8`, $07:C954 `#$D2FD`, $07:C96A `#$D2F9`, $07:CBC7 `#$D336`, $07:CC90 `#$D33A`, $08:8012 `#$C3C5`, $08:9867 `#$CE4D`, $08:9873 `#$CE51`, $08:987F `#$CE43`, $08:AE2A `#$D537`, $08:B235 `#$D55B`, $08:B474 `#$D575`, $08:B6B4 `#$D59D`, $08:BE10 `#$D5A7`, $08:BE9D `#$D5AB`, $08:BEC5 `#$D5AF`. A shift of bank $06 would break all 29. `_field_half_pairs(real_check, 0x20)` in `tests/test_shift_build.py` finds every `LDA #`/`STA` pair stored to $20 and $21 (direct, or absolute X), and `test_real_rom_bank_six_hitbox_half_pairs_are_the_listed_29` pins its result to exactly these 29 (`HITBOX_HALF_PAIRS`). Typing them waits for the same proof as the 378 hitbox immediates (D is an object slot) (`docs/ISSUES.md`).
- Other field pointers: +$27 at $01:E84B (`ADC #$D8CB`), $01:E8EC (`ADC #$D913`), $01:EDCE (`#$DBB6`), each read back with `LDA ($27)`; +$38 at $01:D866 and $01:D9FB (`#$C8E9`, no reader found); +$26 at $02:EA7C (`ADC #$DA5F`); table bases at $01:DEDE and $02:E369 (`LDX #$D8A5`), $01:F591 (`#$DE03`), $02:F834, $02:F849, $02:F8A2 (`#$DA3C`), $02:F875, $02:F88F (`#$DA1A`), $03:89F3 (`#$B800`), $03:E311 (`#$D156`), $07:9C90 (`#$CE16`), $07:B955 (`LDX #$D214`), $00:A478 (`ADC #$88E8`), $00:F2F5 (`ADC #$BD6F`), and the HDMA queue addresses at $00:C17E-$00:C1DD and $08:8D5B (`#$9BA3`, `#$9BA7`, `#$9BB7`, `ADC #$C7AF`). Each needs its reader checked. Done (Task 5b): the indirect-HDMA bases $00:C2F9 `ADC #$9EA2` and $00:C32E `ADC #$9FA2` are `data_pointers` (bank $06). See "Task 5b".
- Pointer tables in bank $06 that are read with DB $86 and used as pointers: $86:8988 (HDMA table addresses, $00:A4FF; 20 words before its first target $89B0), $86:98C5 ($00:8A89), $86:9AB4 ($00:8BEB), $86:A116 ($00:CBB6; its records hold DMA source words for bank $86, see below) and $86:A6DE ($01:80F1). $86:910B and $86:A03F are typed (see "Task 5b"). $98C5 needs record-level work, not only the `table+offset` change: its lists are read with `LDA ($10),Y` and end on a word with bit 0 set, its words include byte-adjacent entry points ($996D/$996E, $9986/$9987), and $9AB3 is the $FF byte before $9AB4, not a table start. The table counts are not proved yet.
- `palette_load_set`'s table at $86:8133 (255 used words into the palette set records): typed only when its reads at $02:8021/$02:8026 get a bank.
- DMA and HDMA sources in bank $86: the HDMA queue entry at $00:A4E6/$00:A4EB (`$86:89B0`) is typed (see "Task 5b"); `tilemap` DMA at $00:CBC0 takes its source from records reached from $86:A116 with bank `#$86` at $00:CBD1; `$0505` sprite-queue sources at $00:8ACC, $02:F086, $07:F0DB, $07:FB2B and the DMA at $00:CDDB/$00:CE0E (`#$A400`) need their bank byte checked.
- Relative offsets: `weapon_palette_offsets` ($86:A260-$86:A551), the graphics set offsets ($86:F1B7-$86:F52D), the stage graphics table read by `stage_gfx_load_task` ($86:ACEE-$86:B9B0), the VRAM upload table read by `stage_vram_upload_task` ($86:A1D5-$86:A25F) and the damage table ($86:EF37-$86:F1B6, offsets from $EF37 read back with `LDA $EF37,Y`). No hint key rewrites an "offset from a base"; `shift_build` refuses an insert inside any of them (see "Task 5c"), and a relative-offset key is still open. The trace can give the 16 raw refs into $ACEE and $A1D5 a bank, but that only fixes the operands. The $06:E3A0 and $06:8000 inserts are outside all five.

## Task 5b

### `data_pointer_halves` at $00:A4E6/$00:A4EB

`hdma_channel_add_coldata` ($00:A4C9) finds a free 7-byte slot in the HDMA queue at $0AA1 and fills it: mode $00, register $32 (colour data), then `LDA #$B0` at $00:A4E6 to +3, `LDA #$89` at $00:A4EB to +4 and `#$86` to +5 and +6. So $00:A4EB is the high byte and $00:A4E6 the low byte of `$86:89B0`, the target of word 0 of `$86:8988`. The new key `data_pointer_halves` (`{hi: "$00:A4EB", lo: "$00:A4E6", bank: "$06"}`) emits `lda.b #(data_0689B0>>8)&$FF` and `lda.b #data_0689B0&$FF`.

### Reads inside a typed data table

An absolute or long read with a known bank that lands inside an entry of a typed data table (not on an entry's first byte) is emitted as `label+N`, with `label` the table start and `N` the byte offset. Before, it was a raw data ref. Reads into jump and code table entries still stay numbers. Reads at an entry's first byte keep their own label, as before.

### `$86:910B`: 117 words

`text_print` ($00:89E1) masks A with $7F, doubles it and reads the word with `lda $910B,y` and `lda $910C,y` (8-bit). Its 19 callers, all `JSR` in bank $00, pass:

- the immediates $01, $04, $05, $06, $10, $15, $16, $1C, $20, $35, $36, $40, $41, $42 and $43;
- `$3C`+$10, where $3C is a menu cursor wrapped to 0-2 at $00:9277-$00:928D (so $10-$12);
- the 10 bytes of `data_06BCDB` ($1F, $1D, $2D, $21, $23, $25, $40, $29, $2B, $27) in the loop at $00:EA37;
- `wram_level_id`+$37 at $00:9846. The other writes to $1F7A that were checked store $23 ($00:A690, $00:A6DD) and $24 ($00:A881), add or subtract $1A ($00:AC0E, $00:AC1A, $00:AC85, $00:AC99), or load it from $7F:840B ($00:9065, $00:E3D9). $1F7A has 25 writes and not all were checked; the one from the title screen at $00:86BB is cleared at $00:86A6 before a stage starts.

The count 117 rests on the structure, not on a proved range of ids. Word 0 is $91F5, which is base + 234 = $910B + 2 x 117, so the table ends right before the first list, and word 117 ($2002) is not a pointer. Words 68-116 (and word 15) all hold $98C5, the first byte after the lists, as the filler for unused ids. All the known values plus $37 stay at $5D (word 93) or below, so every read that was checked lands inside the 117 words, and 117 is the count in `hints.yaml`. After the change above, `lda $910C,y` is `data_06910B+1` and raw data refs stay at 22.

### `$86:A03F`: 14 words

`pause_weapon_hdma_set` ($00:C770) reads `data_06A03F` with X = 2 × $0A and stores the word to $0AA4, then `#$86` to $0AA6 and $0AA7. The 14 words point at HDMA tables $A05B-$A0E6, and the first target $A05B is $A03F + 28, so the table has exactly 14 words. $0A is the weapon menu cursor: it starts as `wram_selected_weapon`/2 and the cursor routines `pause_cursor_other_column` ($00:C787), `pause_cursor_prev` ($00:C7F6) and `pause_cursor_next` ($00:C856) only store values 0-13 (`CMP #$0E` wraps to 0; the fixed values are $0B, $0C and $0D).

### Indirect-HDMA bases

`stage_select_hdma_scroll_set` ($00:C2E9) sets DB $7F and writes `A × 32 + $9EA2` ($00:C2F9) to 14 HDMA lines at $7F:D001-$7F:D028 and `A × 16 + $9FA2` ($00:C32E) to 14 lines at $7F:D101-$7F:D128. The HDMA channel setup records at $86:A022-$86:A039 (not `MVN` records) make the HDMA queue entries for those tables: mode $42 (indirect), source $7F:D000 or $7F:D100, indirect bank $86. So both bases are bank $06 addresses; they are `data_pointers` and emit `adc.w #data_069EA2&$FFFF` and `adc.w #data_069FA2&$FFFF`.

### Counts

`check_build`: raw data refs 22, data table words 1,100 (969 before), data pointer immediates 75 (71 before).

### Forced shifts

| Insert | Grew by one | Bad | Unexplained | Missed |
| --- | --- | --- | --- | --- |
| $06:E3A0 (`nop`) | 157 operands, 238 data table words | 0 | 0 | 0 |
| $06:8000 (`$00`) | 817 operands, 369 data table words, 1 `data_pointer_halves` pair | 0 | 0 | 0 |

Still not growing at $06:E3A0: the 5 raw data refs $00:B171, $00:B275, $00:B284, $00:B289, $00:B395 and the base `ADC #$F1B7` at $00:B175. Nothing typed in this task is in that moved part.

Still not growing at $06:8000:

- all 22 raw data refs (the 6 above, $00:B0AE-$00:B0E4 into $ACEE, $00:B44D-$00:B4C8 into $A1D5, $02:8021/$02:8026 into $8133);
- 378 immediates stored straight to +$20 or $0BC8 (the hitbox pointers), and `ADC #$F000` at $00:B7AC;
- 799 other untyped 16-bit immediates with a value from $8000 to $FA43. Most are constants that happen to be in range; the field and table bases listed in "Needs typing" are among them. They are not sorted yet;
- the untyped pointer tables $86:8988, $86:98C5, $86:9AB4, $86:A116, $86:A6DE and $86:8133;
- the relative offsets in $86:A260, $86:F1B7, $86:ACEE, $86:A1D5 and $86:EF37 (an insert at $06:8000 is before all five bases, so it moves each with its offsets; `shift_build` refuses only inserts inside them);
- the DMA sources in bank $86 listed in "Needs typing".

## Task 5c

### Offset tables

Five structures hold words that are offsets from their own start. An insert after the base and up to the last byte changes what the offsets reach, so `config/hints.yaml` lists them under `offset_tables` (base, end, note) and `shift_build` refuses such an insert unless `--force` is given. An insert at or before the base moves the whole structure and its offsets together, so it is allowed; an insert after the end is allowed too. The key only guards inserts; it does not type anything, and a hint that rewrites the offsets (a relative-offset key) is still open.

Each end is the last byte any offset can reach, found by walking every record from the ROM bytes with the reader's own rules. In all five the records run back to back with no gap, from the first record the lists point at to the end.

| Note | Base | End | Reader | Structure |
| --- | --- | --- | --- | --- |
| `stage_vram_upload_offsets` | $06:A1D5 | $06:A25F | `stage_vram_upload_task` $00:B44D | 13 first-level words (indexed by `wram_level_id`), 13 second-level words from $A1EF (indexed by $1F09), then 9-byte records (size word, VRAM word, source word, bank byte, palette set word) ended by a zero size word. 12 distinct records from $A209; the last ends at $A25F, the byte before $A260. |
| `weapon_palette_offsets` | $06:A260 | $06:A551 | $00:B4F2 | 13 first-level words, 56 second-level words from $A27A, then 50 distinct records of 3-byte entries ended by $FFFF. The last record starts at $A547 and its $FFFF ends at $A551. |
| `stage_gfx_load_offsets` | $06:ACEE | $06:B9B0 | `stage_gfx_load_task` $00:B0AE | 36 first-level words ($00-$47; word 0 is $48, the size of the table), lists of record offsets from $AD36 to $AE3B, then 6-byte records ended by $FF from $AE3C. 131 list words, all distinct, give 131 records back to back to the last $FF at $B9B0. |
| `damage_table_offsets` | $06:EF37 | $06:F1B6 | $04:9E15 | 20 first-level words, then 30-byte rows (one byte per object type in +$0A). The 19 row starts $46, $64, ... $262 are 30 apart, and the last row ends at $F1B6, the byte before the next structure. The end rests on the row length, not on a proved range of +$0A. |
| `graphics_set_offsets` | $06:F1B7 | $06:F52D | `gfx_set_queue_vram` $00:B15B | 169 words, 126 distinct records from $F309 made of 2-byte entries (size, flag; a $FF before an entry is skipped), ended by a zero size byte or an entry with bit 7 set in the flag. The last record is the single byte $00 at $F52D. The bytes $F52E-$F56E are not records: they are a separate rising byte table (0, 3, 6, 9, ...) that no offset reaches. |

`weapon_palette_offsets` was written as $A260-$A551 before; the range is the same. The old text gave $F1B7-$F56E for the graphics sets, which included that byte table.

The five do not overlap: $A25F and $A260 touch, and `shift_build` allows an insert at $A260 (the base of the next one).

## Not moved by the $06:E3A0 insert

Everything below $06:E3A0 stays where it is, so the hitbox records, the field tables, the palette set and weapon palette records, the HDMA tables and the pointer tables listed above do not need typing for that insert. They are what blocks a whole-bank shift.

## Phase 2i Task 4: DMA records into $2B-$2F

The DMA records in this bank that name banks $AB-$AF now have their source words typed. Each run is a `record_pointers` entry with `long: true`: 20 lists from `$86:98C5` (38 records), the 19 records at $86:9AF4-$86:9B78 from `$86:9AB4`, and 6 record lists in `stage_vram_upload_offsets` (7 records). That is 64 long data table words. The tables `$86:98C5` and `$86:9AB4` themselves stay untyped. `graphics_banks.md` ("Tile banks $2B-$2F") has the formats and the records that stay untyped: the four `$7F` records, the false record at $9AB4 that words 64-79 of `$86:98C5` point at, and the $03:0100 record at $9B79.

`LDA #$8000` at $00:8ACC is not a pointer into bank $06 or any other bank. It is the second half of a record that `vram_dma_list_queue` ($00:8A87) splits at a bank end: source $8000 of the next bank. No record in the ROM is split.
