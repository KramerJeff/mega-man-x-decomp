# Bank $05

Bank $05 holds no code. It is palettes, palette cycles, sprite frame sets and the stage object lists. This page lists what the bank holds, every reference into it and the hint that types each one. The bank shifts outside its sprite sets and palette cycle records ([shift_blockers.md](shift_blockers.md)).

## Who reads bank $05

Only these code ranges run with DB $85 (each sets it with `PEA $8685`/`PLB` or `LDA #$85`/`PHA`/`PLB`):

| Range | Routine | Reads |
| --- | --- | --- |
| $00:B54C-$00:B566 | stage palette load (in `stage_palettes_load`, $00:B4E7) | 16 colours from each pointer in a weapon palette record |
| $00:DB80-$00:DC1C, $00:DD3A-$00:DD96 | `stage_object_lists_load` ($00:DB71) and the spawner after it | `stage_object_list_table` and the object entries |
| $04:8F62-$04:8FC7 | `palette_cycle_update` ($04:8F52), `palette_cycle_start` ($04:8F7D) | `palette_cycle_table`, cycle records, palettes |
| $04:8FE6-$04:9083 | `object_queue_sprite_tiles` ($04:8FCA) | the sprite set at +$31 and its frames |

$02:82AC-$02:82AE also runs with DB $85 (called from $00:DD50) but only jumps through a table in its own bank.

Other ways in:

- Long reads: `LDA $85:81F6,X` at $01:DA9C, `LDA $85:827E,X` at $01:DACE and `LDA $85:D8E0,X` at $01:F5FD. The two absolute reads with DB $85 are at $00:DB87 and $04:8F89. All are labels.
- `[dp]` pointers with bank $85: `palette_load_set` ($02:8011, and `palette_load_set_at` $02:8000) stores `#$85` in $16 at $02:802B; the weapon palette load stores `#$0085` in $12 at $00:B53B. The 16-bit pointers come from records in bank $06 (below).
- DMA: `tilemap_patch_upload` ($00:CB19) copies $05:8000 (16 bytes) to VRAM $50A7 and $05:8010 (18 bytes) to VRAM $50C6, with `LDA #$85` at $00:CB1E/$00:CB48 and `LDA #$8000`/`#$8010` at $00:CB2F/$00:CB59. No other DMA source bank is $85: the HDMA queue at $0AA2 uses $86 and $00, the sprite tile queue at $0500 takes its bank from the frame entries ($AD, $AE, $AF, $8C or $7F), and the other channels use $7E, $7F, $86 or bank $00.
- No `MVN`/`MVP` reads bank $05, and no other `#$85` or `#$0085` immediate feeds a bank register or pointer.

The fields +$20, +$27 and +$38 are read with DB $86 ([objects.md](objects.md)), so they point into bank $06, not $05.

## What the bank holds

| Range | What | Read by |
| --- | --- | --- |
| $05:8000-$05:8021 | `tilemap_patch_50a7` (16 bytes), `tilemap_patch_50c6` (18 bytes): tilemap words for VRAM | DMA in `tilemap_patch_upload` |
| $05:8022-$05:805D | `palette_cycle_table`: 30 pointers to cycle records | `palette_cycle_start`, index A |
| $05:805E-$05:81F5 | 24 palette cycle records | `palette_cycle_start`, `palette_cycle_update` |
| $05:81F6-$05:827D | 68 words, added to an object's position by `enemy_road_attacker_follow_path_down` ($01:DA96) | $01:DA9C |
| $05:827E-$05:82C1 | 34 words, the same use in `enemy_road_attacker_follow_path_across` ($01:DAC8) | $01:DACE |
| $05:82C2-$05:82E1 | `stage_object_list_table`: 16 pointers, one per `wram_level_id` | `stage_object_lists_load` |
| $05:82E2-$05:A593 | stage object lists | `stage_object_lists_load`, the spawner at $00:DD2F |
| $05:A594-$05:A596 | three $FF bytes, the targets of table entries 13-15 | nothing in play reaches them |
| $05:A597-$05:B381 | 36 sprite sets (frame offset tables and frame entries) | `object_queue_sprite_tiles` through +$31 |
| $05:B382-$05:B6FF | $FF padding (894 bytes) | |
| $05:B700-$05:FF9F | palettes (32 bytes each, some loaded in runs) | the palette loaders |
| $05:FFA0-$05:FFFF | $FF padding (96 bytes) | `shift_build` removes one byte here |

### Palette cycles

`palette_cycle_start` doubles A and reads `palette_cycle_table`. A record is:

- 1 byte: palette slot. Doubled, it is the offset into the colour buffer at $0300.
- Entries of 3 bytes: a frame count (non-zero), then a 16-bit pointer into bank $05 to 16 colours. Each entry is copied to the buffer when it starts.
- An end entry: a $00 byte, then a 16-bit offset relative to the address of the offset word, which leads back to an entry of the same record (the cycle loops).

The 104 pointers are `record_pointers` words. The end offsets are offset words (see "Relative structures").

### Palette sets (records in bank $06)

`palette_load_set` takes a set number in Y (doubled) and reads `palette_set_table` at $86:8133 (256 words, 255 used). Each record in bank $06 ($86:8333-$86:8874) is a list of 4-byte entries ended by a $00 byte: a colour count, a 16-bit pointer into bank $05, and a slot (doubled, the offset into $0300). 251 records, 274 distinct pointer words, each a `record_pointers` word with bank $05. One pair of records shares its last entry: the record at $06:83A7 ends in the record at $06:83AB.

- `palette_load_set` reads the table with the caller's data bank. The tracer cannot prove the bank at $02:8021/$02:8026; the logged bank is $86 ([bank_06.md](bank_06.md), "Reads with a logged bank").
- Entry 255 is $8875, the address just past the last record. The bytes there do not parse as a record (a colour count of 224 and a pointer of $2000).
- Two records name $05:B000, $05:B100 and $05:B120, which are inside sprite sets. Those palette sets would load garbage and are probably leftovers.

### Weapon palettes (records in bank $06)

`stage_palettes_load` ($00:B4E7) picks a record by `wram_level_id` and the palette variant in $1F0A (`wram_stage_palette_variant`, taken from the checkpoint record; see [checkpoint.md](checkpoint.md)) through `weapon_palette_offsets` ($86:A260). All offsets are relative to $86:A260: 13 words per stage lead to 56 second-level words, which lead to 50 records at $86:A2EA-$86:A551. A record is a list of 3-byte entries ended by $FFFF: a 16-bit pointer into bank $05 to 16 colours, then a slot byte. The 172 pointers are `record_pointers` words with bank $05. The offsets are offset words ([bank_06.md](bank_06.md), "Task 5c").

### Stage object lists

`stage_object_lists_load` reads `stage_object_list_table` by `wram_level_id` and walks one list into a RAM index at $7E:F800 and records at $7E:FA02. A list is a run of groups: a column byte, then 7-byte entries, the last of the group with bit 7 of its seventh byte set. The list ends with a column byte equal to the one before. The RAM record keeps the address of each entry (`TXA`, $00:DBFE), and the spawner at $00:DD2F later reads the entry back through that address with DB $85. The address is computed from the cursor, so only the 16 table words need typing.

Entries 13-15 of the table point at $05:A594-$05:A596, three $FF bytes just before the player sprite set. Read as lists they would run into sprite data; no level with those numbers was found. They are typed like the others; their targets move with the bank.

### Sprite sets

+$31 of an object holds the address of its sprite set. `object_queue_sprite_tiles` reads the frame number from +$17, reads the 16-bit offset at set + 2 × frame, and adds the set address to reach the frame. A frame is a list of 5-byte entries (a $00 first byte is an empty frame): size, 16-bit offset of the tiles from the object's base at $7F:8000, source bank, and a byte whose bit 7 ends the frame. Each entry becomes one DMA in the sprite tile queue at $0500.

The tile source of a frame entry is its word plus `$7F:8000` + 2 × (+$10), the object's stream offset in the decompression buffer ($04:8FEF, $04:9032-$04:9039). The add is done for every bank. For an entry with a ROM bank ($AD, $AE, $AF or $8C) the log shows the added value is 0 ([rom_facts.md](rom_facts.md), "Sprite frames loaded from ROM"), so the word is a ROM address. The 311 such entries are typed as 23 `record_pointers` runs with `long: true` (stride 5, offset 1); [graphics_banks.md](graphics_banks.md) ("Bank $05 sprite set frames") has the detail.

27 sets are referenced. Each one parses as a set whose frames have source banks $AD, $AE, $AF, $8C or $7F.

| Reference | Sites | Sets | Hint |
| --- | --- | --- | --- |
| 16-bit immediate stored to +$31 (`LDA #imm`/`STA $31`, 16-bit A) | 29, plus the player's +$31 at $0BD9 at $03:865E and $03:86BE | 19: `sprite_set_player` ($05:A597, 9 sites), $A8A5, $A8E8, $A957, $A96E, $AA2D, $AAF3, $ABE5, $ACA5, $AD8A, $ADA7, $AE67, $AECF, $AF87, $B049, $B0F5, $B2E0, $B307, $B32E | 31 `data_pointers` |
| Table: $07:D05F does `LDA sprite_sets_by_param,X` / `STA $31` with X = 2 × +$0B (the spawn parameter) and DB $86; the same handler calls `object_queue_sprite_tiles` at $07:D07A | 1 | 4: `sprite_set_param_0` to `sprite_set_param_3` ($05:B19C, $05:B1ED, $05:B23E, $05:B28F). `sprite_sets_by_param` is at $86:D3C5; the next word, $1C1E, is not a pointer | `data_tables` (count 4, bank $05) |
| Pair of 8-bit immediates, `LDA #lo`/`STA $31` then `LDA #hi`/`STA $32` | 6: $01:8EB5/$01:8EB9 ($A597), $01:8EE8/$01:8EEC and $01:8F3C/$01:8F40 ($A886), $03:8C6C/$03:8C70 ($AB9A), $03:9C86/$03:9C8A ($AFB9), $03:A5C4/$03:A5C8 ($AB50) | 4 new: $A886, $AB50, $AB9A, $AFB9. The set at $AB50 ends at $AB99 and a separate set starts at $AB9A | 6 `data_pointer_halves` |

Other writes to +$31 do not hold a bank $05 address: the other 8-bit stores belong to handlers that use +$31 as a counter; `ADC $31` at $01:B02C/$01:B04E adds a step to a set address already there (relative, so it still lands right); $01:AED2, $02:A3E5 and $02:B948 store a position or a camera limit. Every `STA $31` in traced code was checked, and every raw `LDA abs`, `LDA abs,X`, `LDA abs,Y`, `LDA long` or `LDA long,X` followed by `STA $31` in banks $00-$0F: $07:D05F is the only store fed by a table; the other raw match, $02:B945, loads $1E60 from RAM.

## Not referenced

These parts of the bank are not reached by any reference found. They move with the bank and need nothing.

- Nine sprite sets with no store of their address: $A929-$A943, $A944-$A956, $AAC7-$AAF2, $AD65-$AD89, $AF18-$AF2E, $AF2F-$AF61, $AF62-$AF86, $B02F-$B048 and $B075-$B0F4. All parse as sets. The seventh offset of $A929 is negative ($FE8B): it reuses a frame of the set before it, at $A7B4. Two entries of $A929 hold $AF:0000 and $AF:0140, which are not ROM addresses; they stay bytes. $B020 is not a start; it is inside the referenced $AFB9 set ($AFB9-$B02E), whose frames also cover $B000-$B01F. No immediate, table or data word in banks $00-$08 holds a start of the nine, and no handler builds one.
- Palettes at $05:C0E0-$05:C11F, $05:C620, $05:CB60, $05:DEC0 and $05:F2C0-$05:F2FF, and the last 24 bytes of the palette at $05:FF80.

A script marked every byte reached from the references above (table words, cycle records and their palettes, palette set and weapon palette records with their colour counts, stage lists, the sprite sets and their frames). 1,645 bytes stay unmarked: the parts listed here (655 bytes), the padding at $05:B382 (894) and the padding at the bank end (96). A search of every 16-bit immediate and every code-free word in banks $00-$08 for the start of each part found nothing but values that are not pointers.

## Hints

| Key | Count | What |
| --- | --- | --- |
| `data_pointer_pairs` | 2 | $00:CB2F/$00:CB1E and $00:CB59/$00:CB48, the DMA sources |
| `data_pointer_halves` | 6 | the six pairs of 8-bit immediates that hold a sprite set address |
| `data_pointers` | 31 | sprite set addresses (29 stores to +$31, 2 to $0BD9) |
| `data_tables` | 3 | `palette_cycle_table` (30), `stage_object_list_table` (16), `sprite_sets_by_param` (4, in bank $06) |
| `record_pointers` | 325 | 104 cycle entries in bank $05, 274 palette set pointers and 172 weapon palette pointers in bank $06 |
| `record_pointers`, `long: true` | 23 | the 311 sprite frame entries with a ROM bank |
| `offset_tables` | 37 | 36 sprite sets and the palette cycle records |

### Record pointer entries

The 550 pointer words inside mixed records are 325 `record_pointers` entries in `config/hints.yaml`. An entry names the first record of a run, the record size (`stride`), the byte offset of the 16-bit pointer inside a record (`offset`), and where the run stops. Each pointer's address gets a label (`data_06xxxx` or `data_05xxxx`) and the word is emitted as `dw label`, with the same label naming as a one-word `data_tables` entry. Runs may not overlap, and a run that reaches the end of the bank without a terminator is refused.

| Kind | Entries | Start | Stride | Offset | Stop | Pointers |
| --- | --- | --- | --- | --- | --- | --- |
| Palette cycle records (bank $05) | 24 | record address + 1 (past the slot byte) | 3 | 1 | `end_byte: "$00"` | 104 |
| Palette set records (bank $06) | 251 | record address | 4 | 1 | `end_byte: "$00"` | 274 |
| Weapon palette records (bank $06) | 50 | record address | 3 | 0 | `end: "$FFFF"` | 172 |

The run starts come from the three tables that point at the records: the 30 words of `palette_cycle_table` (24 distinct records), the 255 used words at $86:8133 (251 distinct starts), and the 56 second-level words of the weapon palette offsets (50 distinct records, from $86:A260 plus the word). The palette set record at $06:83A7 is a `count: 1` run, because the next record starts at its second entry ($86:83AB is the shared tail).

`tests/test_hints.py` walks the same three structures from the ROM and checks that the `record_pointers` entries cover exactly the 550 words (104, 274 and 172).

## Relative structures

Two kinds of structure in the bank hold offsets, not addresses:

- Sprite sets ($05:A597-$05:B381): the frame offsets are relative to the set's start.
- Palette cycle records ($05:805E-$05:81F5): the end entry's offset is relative to the address of the offset word.

Both are `offset_tables` entries in `config/hints.yaml`: 36 `sprite_set_xxxx` entries with form `sprite_set`, which cover $05:A597-$05:B381 with no gap, and one `palette_cycle_records` entry with form `palette_cycle` for the 24 records, which run back to back. The words are emitted as `dw target-base` ([data_tables.md](data_tables.md), "Offset tables"). `shift_build` refuses an insert after a base and up to its end unless it is at a record start or `--force` is given (`test_real_rom_bank_five_refuses_an_insert_inside_a_sprite_set` pins $05:A600); an insert at a base, or anywhere else in the bank such as $05:8000, is allowed.

How each end is found, by `test_real_rom_offset_table_ends_are_walked_from_the_rom`:

- The 36 sprite set starts are the 27 referenced ones and the 9 in "Not referenced".
- A sprite set: the offset table runs from the set start to the smallest offset; each offset leads to a frame of 5-byte entries ended by bit 7 of the fifth byte (or a single $00 byte for an empty frame). The end is the last byte any frame reaches. Each referenced set ends before the next start; an unreferenced one runs at least to the byte before the next start.
- Palette cycle records: the 24 distinct records that `palette_cycle_table` points at, each walked to its $00 end entry; every end offset leads back into its own record. The first record starts at $05:805E and the last ends at $05:81F5.

## Shift check

[shift_blockers.md](shift_blockers.md) has the method. `test_real_rom_shift_each_bank` inserts a `$00` byte at $05:8000 and removes the last $FF of the bank at $05:FFFF. Grew by exactly one:

- 36 operands (31 `data_pointers` immediates, 3 long reads, 2 absolute reads with DB $85);
- 600 data table words (the 46 in bank $05's own tables, the 4 in `sprite_sets_by_param` and the 550 record pointers);
- 2 `data_pointer_pairs` and 6 `data_pointer_halves` pairs.

0 bad, 0 unexplained, 0 missed.

## Untyped word scan

The strict classifier cannot see a reference nobody typed, so `test_real_rom_no_untyped_word_equals_a_bank_five_sprite_set_start` looks for one. It takes every untyped 16-bit word in banks $00-$0F (two bytes in the same untyped `db` run, at an even or odd offset, and every 16-bit immediate or `PEA` operand of a traced instruction with no hint) and fails on any whose value equals the start of one of the 36 sprite sets, unless the word is in its allow-list. It also fails if an allowed word is no longer found.

The 15 allowed words:

| Words | Why not a pointer |
| --- | --- |
| $04:84B6 | Instruction bytes (`STZ $29`, `LDA #$30`, `STA $2B`) in the unreached block $04:833D-$04:8EE9. |
| $04:8A50 | Joins the end of a jump-table-like run to an `AD B2 00` opcode in the same block. |
| $05:C0A5, $05:C35F, $05:C43F, $05:CC25, $05:DDFD, $05:DEBD, $05:E09D, $05:EEC9 | Odd addresses inside the 32-byte-aligned palettes from $05:B700, so each word straddles two colours. |
| $06:BBFE | A straddle inside a numeric pair table at $06:BBD7 (values $10xx-$1Bxx). |
| $0D:C935, $0D:C9CE, $0F:AD2D, $0F:ADF6 | Byte pairs inside 4-byte metasprite entries (x, y, tile, attribute). |

`test_real_rom_every_bank_five_sprite_set_half_pair_is_typed` closes the gap the scan leaves for pairs. It finds every pair of 8-bit immediates stored to N and N+1 (load then store of the same register, or `LDA #`/`XBA`/`LDA #`) whose joined value is a sprite set start and fails unless it is a `data_pointer_halves` hint; it finds the 6. Its limits: it takes its starts from the `sprite_set_*` `offset_tables` bases; it pairs a load with the next store of the same register within 6 instructions and 40 bytes, with the same store mode and consecutive destinations; a pair stored with different modes (for example one `STA dp` and one `STA abs`) or separated by a `JSR`, `JSL`, `JMP`, `BRA` or `RTS` is not seen.

Why only sprite sets: a scan against all 640 bank $05 labels finds 13,382 words (a pointer to a palette or a cycle record can be any value in $8000-$FFFF, and about 2 words in 100 match by chance), and against the 39 starts of structures with a named table, a long-read base or a sprite set it finds 300. The sprite set addresses are the ones code stores as immediates into RAM fields, which is the kind of reference a missed hint would leave behind.

A wide check against all 545 typed bank $05 targets found about 13,000 hits. Of these, 381 are unhinted immediates, all round constants, masks, speeds, +$20 hitbox values, RAM, OAM or `MVN` addresses, or arithmetic; the only two under data bank $85 are $00:DB8C `#$F800` (a RAM index) and $04:903E `#$FF00` (a mask). The rest are `db` noise in graphics and metasprite data.
