# Bank $05

Research wave 8 (Phase 2f Task 5, 2026-12-14). Bank $05 holds no code. It is palettes, palette cycles, sprite frame sets and the stage object lists. This page lists every reference into it and the hint that types each one, so that the bank can move. With these hints a one-byte insert at $05:8000 passes the strict shift check (see "Shift check").

## Who reads bank $05

The tracer gives every instruction a data bank. Only these code ranges run with DB $85 (each sets it with `PEA $8685`/`PLB` or `LDA #$85`/`PHA`/`PLB`):

| Range | Routine | Reads |
| --- | --- | --- |
| $00:B54C-$00:B566 | stage palette load (in `stage_palettes_load`, $00:B4E7) | 16 colours from each pointer in a weapon palette record |
| $00:DB80-$00:DC1C, $00:DD3A-$00:DD96 | `stage_object_lists_load` ($00:DB71) and the spawner after it | `stage_object_list_table` and the object entries |
| $04:8F62-$04:8FC7 | `palette_cycle_update` ($04:8F52), `palette_cycle_start` ($04:8F7D) | `palette_cycle_table`, cycle records, palettes |
| $04:8FE6-$04:9083 | `object_queue_sprite_tiles` ($04:8FCA) | the sprite set at +$31 and its frames |

$02:82AC-$02:82AE also runs with DB $85 (called from $00:DD50) but only jumps through a table in its own bank.

Other ways in:

- Long reads: `LDA $85:81F6,X` at $01:DA9C, `LDA $85:827E,X` at $01:DACE and `LDA $85:D8E0,X` at $01:F5FD. All three were already labels.
- `[dp]` pointers with bank $85: `palette_load_set` ($02:8011, and `palette_load_set_at` $02:8000) stores `#$85` in $16 at $02:802B; the weapon palette load stores `#$0085` in $12 at $00:B53B. The 16-bit pointers come from records in bank $06 (below).
- DMA: `tilemap_patch_upload` ($00:CB19) copies $05:8000 (16 bytes) to VRAM $50A7 and $05:8010 (18 bytes) to VRAM $50C6, with `LDA #$85` at $00:CB1E/$00:CB48 and `LDA #$8000`/`#$8010` at $00:CB2F/$00:CB59. No other DMA source bank is $85: the HDMA queue at $0AA2 uses $86 and $00, the sprite tile queue at $0500 takes its bank from the frame entries ($AD, $AE, $AF, $8C or $7F), and the other channels use $7E, $7F, $86 or bank $00.
- No `MVN`/`MVP` reads bank $05, and no other `#$85` or `#$0085` immediate feeds a bank register or pointer.

The fields +$20, +$27 and +$38 are read with DB $86 (see `objects.md`), so they point into bank $06, not $05.

## What the bank holds

| Range | What | Read by |
| --- | --- | --- |
| $05:8000-$05:8021 | `tilemap_patch_50a7` (16 bytes), `tilemap_patch_50c6` (18 bytes): tilemap words for VRAM | DMA in `tilemap_patch_upload` |
| $05:8022-$05:805D | `palette_cycle_table`: 30 pointers to cycle records | `palette_cycle_start`, index A |
| $05:805E-$05:81F5 | 24 palette cycle records | `palette_cycle_start`, `palette_cycle_update` |
| $05:81F6-$05:827D | 68 words, added to an object's position by `enemy_11_follow_path_down` ($01:DA96) | $01:DA9C |
| $05:827E-$05:82C1 | 34 words, the same use in `enemy_11_follow_path_across` ($01:DAC8) | $01:DACE |
| $05:82C2-$05:82E1 | `stage_object_list_table`: 16 pointers, one per `wram_level_id` | `stage_object_lists_load` |
| $05:82E2-$05:A593 | stage object lists | `stage_object_lists_load`, the spawner at $00:DD2F |
| $05:A594-$05:A596 | three $FF bytes, the targets of table entries 13-15 | nothing in play reaches them |
| $05:A597-$05:B381 | sprite sets (frame offset tables and frame entries) | `object_queue_sprite_tiles` through +$31 |
| $05:B382-$05:B6FF | $FF padding (894 bytes) | |
| $05:B700-$05:FF9F | palettes (32 bytes each, some loaded in runs) | the palette loaders |
| $05:FFA0-$05:FFFF | $FF padding (96 bytes) | `shift_build` removes one byte here |

### Palette cycles

`palette_cycle_start` doubles A and reads `palette_cycle_table`. A record is:

- 1 byte: palette slot. Doubled, it is the offset into the colour buffer at $0300.
- Entries of 3 bytes: a frame count (non-zero), then a 16-bit pointer into bank $05 to 16 colours. Each entry is copied to the buffer when it starts.
- An end entry: a $00 byte, then a 16-bit offset relative to the address of the offset word, which leads back to an entry of the same record (the cycle loops).

The relative offsets move with the records. The pointers do not: 104 of them, each typed by a `record_pointers` run.

### Palette sets (records in bank $06)

`palette_load_set` takes a set number in Y (doubled) and reads the 16-bit pointer table at $86:8133 (255 used entries; see "Assumptions"). Each record in bank $06 ($86:8333-$86:8874) is a list of 4-byte entries ended by a $00 byte: a colour count, a 16-bit pointer into bank $05, and a slot (doubled, the offset into $0300). 251 records, 274 distinct pointer words, each typed by a `record_pointers` run with bank $05. One pair of records shares its last entry: the record at $06:83A7 ends in the record at $06:83AB.

### Weapon palettes (records in bank $06)

`stage_palettes_load` ($00:B4E7) picks a record by `wram_level_id` and the palette variant in $1F0A (`wram_stage_palette_variant`, taken from the checkpoint record; see `checkpoint.md`) through `weapon_palette_offsets` ($86:A260). All offsets are relative to $86:A260: 13 words per stage lead to 56 second-level words, which lead to 50 records at $86:A2EA-$86:A551. A record is a list of 3-byte entries ended by $FFFF: a 16-bit pointer into bank $05 to 16 colours, then a slot byte. 172 pointer words, each typed by a `record_pointers` run with bank $05. The relative offsets stay as they are, because bank $06 does not move here.

### Stage object lists

`stage_object_lists_load` reads `stage_object_list_table` by `wram_level_id` and walks one list into a RAM index at $7E:F800 and records at $7E:FA02. A list is a run of groups: a column byte, then 7-byte entries, the last of the group with bit 7 of its seventh byte set. The list ends with a column byte equal to the one before. The RAM record keeps the address of each entry (`TXA`, $00:DBFE), and the spawner at $00:DD2F later reads the entry back through that address with DB $85. The address is computed from the cursor, so only the 16 table words need typing.

Entries 13-15 of the table point at $05:A594-$05:A596, three $FF bytes just before the player sprite set. Read as lists they would run into sprite data; no level with those numbers was found.

### Sprite sets

+$31 of an object holds the address of its sprite set. `object_queue_sprite_tiles` reads the frame number from +$17, reads the 16-bit offset at set + 2 × frame, and adds the set address to reach the frame. A frame is a list of 5-byte entries (a $00 first byte is an empty frame): size, 16-bit offset of the tiles from the object's base at $7F:8000, source bank, and a byte whose bit 7 ends the frame. Each entry becomes one DMA in the sprite tile queue at $0500. All offsets are relative to the set, so only the set address needs typing.

The set addresses are 16-bit immediates stored to +$31 (`LDA #imm`/`STA $31`, 16-bit A) at 29 sites, and to the player's +$31 at $0BD9 at $03:865E and $03:86BE. All 31 are typed with `data_pointers`. They point at 19 sets: `sprite_set_player` ($05:A597, 9 sites), $A8A5, $A8E8, $A957, $A96E, $AA2D, $AAF3, $ABE5, $ACA5, $AD8A, $ADA7, $AE67, $AECF, $AF87, $B049, $B0F5, $B2E0, $B307, $B32E.

One handler loads +$31 from a table: $07:D05F does `LDA sprite_sets_by_param,X` / `STA $31` with X = 2 × +$0B (the spawn parameter) and DB $86, and the same handler calls `object_queue_sprite_tiles` at $07:D07A. `sprite_sets_by_param` ($86:D3C5) holds 4 words, `sprite_set_param_0` to `sprite_set_param_3` ($05:B19C, $05:B1ED, $05:B23E, $05:B28F); the next word, $1C1E, is not a pointer. It is typed with `data_tables` (count 4, bank $05).

Six more pointers are pairs of 8-bit immediates, `LDA #lo`/`STA $31` then `LDA #hi`/`STA $32`, typed with `data_pointer_halves`: $01:8EB5/$01:8EB9 ($A597), $01:8EE8/$01:8EEC and $01:8F3C/$01:8F40 ($A886), $03:8C6C/$03:8C70 ($AB9A), $03:9C86/$03:9C8A ($AFB9) and $03:A5C4/$03:A5C8 ($AB50). The set at $AB50 ends at $AB99 and a separate set starts at $AB9A.

So 27 sets are referenced. Each one parses as a set whose frames have source banks $AD, $AE, $AF, $8C or $7F.

The tile source of a frame entry is its word plus `$7F:8000` + 2 × (+$10), the object's stream offset in the decompression buffer ($04:8FEF, $04:9032-$04:9039). The add is done for every bank. So for an entry with a ROM bank ($AD, $AE, $AF or $8C) the word is a ROM address only if that slot holds 0. The evidence says it does, but it is not proved (`graphics_banks.md`, "Bank $05 sprite set frames"). So the entries stay untyped, and they block a shift of $2D, $2E and the lower part of $2F (Phase 2i Task 4).

Other writes to +$31 do not hold a bank $05 address: the other 8-bit stores belong to handlers that use +$31 as a counter, and the six pairs of 8-bit immediates listed above are pointer halves, not counters; `ADC $31` at $01:B02C/$01:B04E adds a step to a set address already there (relative, so it still lands right); $01:AED2, $02:A3E5 and $02:B948 store a position or a camera limit. $07:D062 is the table-fed store above.

## Hints added

| Key | File | Count | What |
| --- | --- | --- | --- |
| `data_pointer_pairs` | `hints.yaml` | 2 | $00:CB2F/$00:CB1E and $00:CB59/$00:CB48, the DMA sources |
| `data_pointer_halves` | `hints.yaml` | 6 | the six pairs of 8-bit immediates that hold a sprite set address ($A597, $A886 twice, $AB9A, $AFB9, $AB50) |
| `data_pointers` | `hints.yaml` | 31 | sprite set addresses (29 stores to +$31, 2 to $0BD9) |
| `data_tables` | `hints.yaml` | 3 | `palette_cycle_table` (30), `stage_object_list_table` (16), `sprite_sets_by_param` (4, in bank $06) |
| `record_pointers` | `hints.yaml` | 325 | 104 cycle entries in bank $05, 274 palette set pointers and 172 weapon palette pointers in bank $06 |

A pointer that sits inside a mixed record is a word of a `record_pointers` run. The word's address gets a label (`data_06xxxx` or `data_05xxxx`) and the word becomes `dw label`.

`check_build` now prints `data table words: 731` (131 before) and `data pointer immediates: 35` (31 immediates plus both halves of 2 pairs). Raw data refs stay 22 and the code bytes stay 192,568.

### Record pointer entries

The 550 pointer words inside mixed records are 325 `record_pointers` entries in `config/hints.yaml`. An entry names the first record of a run, the record size (`stride`), the byte offset of the 16-bit pointer inside a record (`offset`), and where the run stops. Each pointer is emitted as `dw label` with the same label naming as a one-word `data_tables` entry. Runs may not overlap, and a run that reaches the end of the bank without a terminator is refused.

| Kind | Entries | Start | Stride | Offset | Stop | Pointers |
| --- | --- | --- | --- | --- | --- | --- |
| Palette cycle records (bank $05) | 24 | record address + 1 (past the slot byte) | 3 | 1 | `end_byte: "$00"` | 104 |
| Palette set records (bank $06) | 251 | record address | 4 | 1 | `end_byte: "$00"` | 274 |
| Weapon palette records (bank $06) | 50 | record address | 3 | 0 | `end: "$FFFF"` | 172 |

The run starts come from the three tables that point at the records: the 30 words of `palette_cycle_table` (24 distinct records), the 255 used words at $86:8133 (251 distinct starts), and the 56 second-level words of the weapon palette offsets (50 distinct records, from $86:A260 plus the word). The weapon palette first level (13 words) and second level (56 words) are offsets relative to $86:A260, not pointers, so they are left untyped; only the record runs are entries. The palette set record at $06:83A7 is a `count: 1` run, because the next record starts at its second entry ($86:83AB is the shared tail).

`tests/test_hints.py` walks the same three structures from the ROM and checks that the `record_pointers` entries cover exactly the 550 words (104, 274 and 172).

## Assumptions

- `palette_load_set` reads the table at $8133 with the caller's data bank. $02:8021/$02:8026 are two of the 22 raw data refs (unknown bank in the strict view); the other callers run with $86, and the words at $86:8133 form an ascending pointer table into the records that follow it. So the table and records are taken to be in bank $06.
- Entry 255 of that table is $8875, the address just past the last record. The bytes there do not parse as a record (a colour count of 224 and a pointer of $2000), so it is left out.
- Table entries 13-15 of `stage_object_list_table` are typed like the others; their targets move with the bank, so the words stay right whatever they mean.

## Not referenced

Since 2026-12-22 the three ranges that did not parse are split into seven sets that do, each an `offset_tables` entry of its own: $A929-$A943 and $A944-$A956; $AF18-$AF2E, $AF2F-$AF61 and $AF62-$AF86; $AFB9-$B02E (referenced) and $B02F-$B048. The seventh offset of $A929 is negative ($FE8B): it reuses a frame of the set before it, at $A7B4. $B020 is not a start; it is inside the $AFB9 set, whose frames also cover $B000-$B01F. Two palette set records name $05:B000, $05:B100 and $05:B120, which are inside sprite sets; those palette sets would load garbage and are probably leftovers.

These parts of the bank are not reached by any reference found. They move with the bank and need nothing.

- Sprite sets with no store of their address: the data at $05:A929-$05:A956, $05:AAC7-$05:AAF2, $05:AD65-$05:AD89, $05:AF18-$05:AF86, $05:B020-$05:B048 and $05:B075-$05:B0F4 (the starts $A886, $AB50 and $AFB9 are referenced by the half pairs under "What the bank holds"). No immediate, table or data word in banks $00-$08 holds their start, and no handler builds it.
- Palettes at $05:C0E0-$05:C11F, $05:C620, $05:CB60, $05:DEC0 and $05:F2C0-$05:F2FF, and the last 24 bytes of the palette at $05:FF80.

How this was checked: a script marks every byte reached from the references above (table words, cycle records and their palettes, palette set and weapon palette records with their colour counts, stage lists, the sprite sets and their frames). 1,645 bytes stay unmarked: the parts listed here (655 bytes), the padding at $05:B382 (894) and the padding at the bank end (96). A search of every 16-bit immediate and every code-free word in banks $00-$08 for the start of each part found nothing but values that are not pointers.

Tables with DB $86 that feed +$31 were checked too: every `STA $31` in traced code, and every raw `LDA abs`, `LDA abs,X`, `LDA abs,Y`, `LDA long` or `LDA long,X` followed by `STA $31` in banks $00-$0F. $07:D05F is the only store fed by a table; the other raw match, $02:B945, loads $1E60 from RAM.

## Shift check

`python -m tools.shift_build --at '$05:8000' --force` inserts a `$00` byte at $05:8000 and removes the last $FF of the bank at $05:FFFF. A scratch copy of the strict classifier in `tests/test_shift_build.py` (with the inserted byte $00) compared the result with the ROM shifted by one byte:

- Grew by exactly one and point into the moved range: 36 operands (31 `data_pointers` immediates, 3 long reads, 2 absolute reads with DB $85), 600 data table words (the 46 in bank $05's own tables, the 4 in `sprite_sets_by_param` and the 550 one-word tables), 2 `data_pointer_pairs`.
- Bad: 0. Unexplained bytes: 0. Missed among the references the classifier knows: 0. The classifier only judges typed or labelled references; it cannot see a pointer nobody has found, so this does not prove there is no other one.
- An extra check over every reference listed on this page (631 words) found none that did not grow.

Verdict: bank $05 can move. Phase 2f Task 6 put it in `test_real_rom_shift_each_bank`, removed it from `UNTYPED_POINTER_BANKS` and built `build/shifted_05.sfc` with `shift_build` and no `--force`. The build has not been run on hardware or in an emulator.

## Relative structures

Two kinds of structure in the bank hold offsets, not addresses, so an insert inside one breaks it even though every pointer to it follows:

- Sprite sets ($05:A597-$05:B381): the frame offsets are relative to the set's start.
- Palette cycle records ($05:805E-$05:81F5): the end entry's offset is relative to the address of the offset word.

Both are `offset_tables` entries in `config/hints.yaml`: 32 for the sprite sets and one for the 24 palette cycle records, which run back to back. `shift_build` refuses an insert after a base and up to its end unless `--force` is given; an insert at a base, or anywhere else in the bank such as $05:8000, is allowed.

How each end is found, by `test_real_rom_offset_table_ends_are_walked_from_the_rom`:

- The 33 sprite set starts are the 27 referenced ones and the 6 unreferenced range starts in "Not referenced".
- A referenced set: the offset table runs from the set start to the smallest offset; each offset leads to a frame of 5-byte entries ended by bit 7 of the fifth byte (or a single $00 byte for an empty frame). The end is the last byte any frame reaches. Each of the 27 ends before the next start that parses as a set or is referenced; only the $AFB9 walk crosses a start ($B020), which is an unreferenced start that does not parse as a set, and the test skips such starts when it checks the bound.
- An unreferenced start: the end is the byte before the next start, or the walk's end if the walk parses and reaches further. $A929 and $B020 do not parse as sets (offsets $FE8B and $F880). The walk from $AFB9 parses and reaches $B02E, past $B020, so $B020 is not a set start but part of the $AFB9 data, and $AFB9-$B048 is one entry. So 33 starts give 32 entries, and they cover $05:A597-$05:B381 with no gap. (The bytes $B000-$B01F, left out of both ranges in "Not referenced", are frames of the $AFB9 data.)
- Palette cycle records: the 24 distinct records that `palette_cycle_table` points at, each walked to its $00 end entry; every end offset leads back into its own record. The first record starts at $05:805E and the last ends at $05:81F5.

## Untyped word scan

The strict classifier cannot see a reference nobody typed, so `test_real_rom_no_untyped_word_equals_a_bank_five_sprite_set_start` looks for one. It takes every untyped 16-bit word in banks $00-$0F (two bytes in the same untyped `db` run, at an even or odd offset, and every 16-bit immediate or `PEA` operand of a traced instruction with no hint) and fails on any whose value equals the start of one of the 33 sprite sets: the 27 referenced ones, found from the `data_pointers` and `data_pointer_halves` hints and the `sprite_set_*` symbols, and the 6 range starts listed under "Not referenced".

`test_real_rom_every_bank_five_sprite_set_half_pair_is_typed` closes the gap the scan leaves for pairs: it finds every pair of 8-bit immediates stored to N and N+1 (load then store of the same register, or `LDA #`/`XBA`/`LDA #`) whose joined value is a sprite set start and fails unless it is a `data_pointer_halves` hint.

Why only sprite sets: a scan against all 640 bank $05 labels finds 13,382 words (a pointer to a palette or a cycle record can be any value in $8000-$FFFF, and about 2 words in 100 match by chance), and against the 39 starts of structures with a named table, a long-read base or a sprite set it finds 300. The sprite set addresses are the ones code stores as immediates into RAM fields, which is the kind of reference a missed hint would leave behind. The wider scans stay a research check, not a test.

Result: 35 words found, 35 allowed, none missing from the list. Why each is not a pointer:

- $04:84B6 is instruction bytes (`STZ $29`, `LDA #$30`, `STA $2B`) in the unreached block $04:833D-$04:8EE9.
- $04:8A50 joins the end of a jump-table-like run to an `AD B2 00` opcode in the same block.
- $05:A671, $05:AB2F, $05:AB34, $05:ACDB, $05:ACE0, $05:ACE5, $05:ACEA, $05:AD2B, $05:AD30, $05:AD35 and $05:AD3A (11 words): each is the high byte of a frame entry's tile offset followed by its source bank byte ($AD, $AE or $AF), inside a parsed frame of the player set or of the sets at $AAF3 and $ACA5. Frame entries are read by field, never as a word across fields.
- $05:A819: the tile offset field of one frame entry of the player set, a distance from $7F:8000.
- $05:C0A5, $05:C35F, $05:C43F, $05:CC25, $05:D8B3 and $05:EEC9: odd addresses inside the 32-byte-aligned palettes from $05:B700, so each word straddles two colours.
- $06:82EC: read one byte later, the same bytes are the run $878B, $8794, $879D, $87A6, $87AF, $87B8, $87C1, a table of bank $06 addresses with a step of 9. The hit is the high byte of one entry joined to the low byte of the next.
- $06:992E straddles two entries of the word table that follows the lists at $86:98C5. Its entries sit at odd addresses ($06:9927, $06:9929, ...) and run $9A8B, $9A93, $9A9B, $9AA3, $9AAB, $9AB3, so the word read at the even address is the high byte $9A of one entry joined to the low byte $AB of the next.
- $06:BBFE is a straddle inside a numeric pair table at $06:BBD7 (values $10xx-$1Bxx).
- $06:FA3D is the middle and bank bytes of a long pointer, in records of a size byte and a long pointer (this one leads to $AA:F31A). Since Phase 2i Task 3 those records, the graphics stream headers at $86:F6F7, are typed (`graphics_banks.md`), so the word is no longer untyped and the test's allowed list must drop it.
- $0D:8C1E, $0D:8C27, $0D:9464 and $0D:9CE6: the low two bytes of a 3-byte pointer whose bank byte is $8E, $8F or $90 (a table of long pointers into banks $0E-$10), not a bank $05 address.
- $0D:92A1 straddles a 3-byte long-pointer table: a bank byte $8F and the low byte of $8D:BAB2.
- $0D:C935, $0D:C9CE, $0E:B206, $0E:B20A, $0F:AD2D and $0F:ADF6 are byte pairs inside 4-byte metasprite entries (x, y, tile, attribute).

`test_real_rom_every_bank_five_sprite_set_half_pair_is_typed` has limits. It takes its starts from the `sprite_set_*` `offset_tables` bases, so deleting a hint turns it red. It pairs a load with the next store of the same register within 6 instructions and 40 bytes, with the same store mode and consecutive destinations; a pair stored with different modes (for example one `STA dp` and one `STA abs`) or separated by a `JSR`, `JSL`, `JMP`, `BRA` or `RTS` is not seen.

A wide check against all 545 typed bank $05 targets found about 13,000 hits. Of these, 381 are unhinted immediates, all round constants, masks, speeds, +$20 hitbox values, RAM, OAM or `MVN` addresses, or arithmetic; the only two under data bank $85 are $00:DB8C `#$F800` (a RAM index) and $04:903E `#$FF00` (a mask). The rest are `db` noise in graphics and metasprite data. That is why the test scans sprite set starts only.

