# Bank $06

Bank $06 is the game's main data bank: tables, records, HDMA and DMA lists, read with DB $86 almost everywhere ([data_tables.md](data_tables.md)). It also holds one object handler, `effect_fire_plume_ember`, at $06:E3A0-$06:E3E9, and 1,468 bytes of $FF padding at the end ($06:FA44-$06:FFFF). This page lists the references into the bank and the hints that type them.

Every pointer into the bank is typed, and the bank shifts without `--force` ([shift_blockers.md](shift_blockers.md)). An insert at $06:8000 plays every test movie the same as the original ROM ([rom_facts.md](rom_facts.md), "Playing a shifted ROM").

## Who reads bank $06

| Kind | Count | State |
| --- | --- | --- |
| Absolute reads with DB $86 proved by the tracer | most of the data reads in the game | labels |
| Absolute reads after a task yield (yield-dependent) | 765 | labels; the logged bank is $86 at every one ([rom_facts.md](rom_facts.md)) |
| Absolute reads the tracer could not give a bank | 22 | labels; the logged bank is $86 (see "Reads with a logged bank") |
| Long reads `$86:xxxx` / `$06:xxxx` | all | labels |
| 16-bit immediates used as a bank $06 address | 439 | `data_pointers` |
| Pairs of 8-bit immediates used as a bank $06 address | 30 | `data_pointer_halves` |
| Pointer tables inside bank $06 | 24 tables, 783 words | `data_tables` |
| Pointers inside records | 9 words into bank $06, 550 into bank $05 | `record_pointers` |
| Offset words | 5 structures | `offset_tables` with a `form` (see "Task 5c") |

### Reads with a logged bank

The 22 reads run with whatever bank the scheduler had at task start, so the tracer has no proof: 20 in the graphics tasks and 2 in `palette_load_set`, whose other 86 callers all run with $86.

| Reads | Target |
| --- | --- |
| $00:B0AE-$00:B0E4 | `stage_gfx_load_offsets` ($86:ACEE) |
| $00:B171 | `graphics_set_offsets` ($86:F1B7) |
| $00:B275, $00:B284, $00:B289 | `gfx_stream_headers` ($86:F6F7) |
| $00:B395 | `gfx_list_table` ($86:F56F); a `data_banks` hint, because nothing that ran leads to it |
| $00:B44D-$00:B4C8 | `stage_vram_upload_offsets` ($86:A1D5) |
| $02:8021, $02:8026 | `palette_set_table` ($86:8133) |

Read in banks $00, $02, $03, $07 or $08, each of them would land on code or on a jump table. Read in bank $04, the ones at $F1B7-$F6FB would land on $FF padding and the others on code. Only bank $06 holds the matching tables.

## Map from $06:E3A0

| Range | What | Read by |
| --- | --- | --- |
| $06:E3A0-$06:E3E9 | `effect_fire_plume_ember` (code) | `JSL` from its bank $00 type stub; long read at $00:F53E |
| $06:E3EA-$06:E4E1 | small tables: speeds ($E3EA), bytes ($E3FA-$E3FD), words at $E40A read in pairs by $07:F68E/$07:F695 with X = +$0B + 8 (stored to +$1A/+$1C), 6-byte records from base $E41A read through `#$E41A` + 6 × +$0B at $07:F7E1 (the two views overlap), index bytes ($E444-$E4DC) | absolute reads with DB $86 in banks $01, $02, $03, $07, $08 |
| $06:E4E2-$06:E4FB | `camera_region_table`: 13 pointers, one per `wram_level_id` | $01:F6CF |
| $06:E4FC-$06:E645 | second level: 13 lists, 165 pointers in all, to region records | $01:F6D7 (`LDA $0000,X`) |
| $06:E646-$06:ECCF | 163 region records | $01:F6E3-$01:F702 |
| $06:ECD0-$06:EDE7 | `camera_region_writes`: 70 used 4-byte entries (RAM address, value); entries 70-71 ($00C0/$00C9) are never selected | $01:F711/$01:F715 |
| $06:EDE8-$06:EE0F | bit masks | |
| $06:EE10-$06:EF36 | hex digit characters ($EE10), bit masks ($EE20), sine and cosine words ($EE37-$EF36) | many readers |
| $06:EF37-$06:F1B6 | `damage_table_offsets`: 20 words of offsets from $EF37, then byte rows | $04:9E2A-$04:9E73 |
| $06:F1B7-$06:F308 | `graphics_set_offsets`: 169 words of offsets from $F1B7, one per graphics set | $00:B171 |
| $06:F309-$06:F52D | graphics set records | $00:B183 (`LDA $0000,Y`) |
| $06:F52E-$06:F56E | a rising byte table (0, 3, 6, 9, ...) that no offset reaches | |
| $06:F56F-$06:F5E6 | `gfx_list_table`: 60 pointers to graphics lists | $00:B2EF, $00:C5B6 and $00:B395 |
| $06:F5E7-$06:F6F6 | graphics lists | $00:B2F8, $00:B39E |
| $06:F6F7-$06:FA43 | `gfx_stream_headers`: 169 decompression headers of 5 bytes (length, address, bank $9A-$AA) | $00:B275, $00:B284, $00:B289 |
| $06:FA44-$06:FFFF | $FF padding | `shift_build` removes one byte here |

### Camera regions

`trigger_camera_region_load_region` ($01:F6B8) reads `camera_region_table` by `wram_level_id` (index 2 × $1F7A), adds 2 × the spawn parameter +$0B, and reads the second-level word with `LDA $0000,X` (DB $86). That word is a region record:

- 4 words: right, left, bottom and top bounds. The routine skips the record when `wram_player_x_pos` ≥ word 0 or < word 1, or `wram_player_y_pos` ≥ word 2 or < word 3.
- bytes, ended by $00: each byte n (1-70) selects entry n-1 of `camera_region_writes`, whose RAM address ($1E5E, $1E60, $1E68 or $1E6E) gets the value. These sit next to `wram_obj_camera_x` ($1E4D), so they are probably camera limits.

The first level is ascending and each list runs to the start of the next one, so the 13 lists hold 4, 8, 11, 25, 12, 11, 17, 14, 18, 15, 12, 17 and 1 words. Every one of the 165 words is the start of a record, the 163 records parse back to back from $06:E646, and the last one ends at $06:ECCF. One record ($06:ECC6) is the target of three words, every other record of one.

Each list is a `data_tables` entry, and so is the first level: `{table: "$06:E4E2", count: 13, bank: "$06"}`. Its words point at the exact start of the lists, which a data table word may do ([data_tables.md](data_tables.md), "Typed tables"). The count is 13 because the table ends at $06:E4FB and the first list starts at $06:E4FC.

### Graphics lists and sets

`gfx_list_table` is read by `gfx_list_load_inline` ($00:B2EB) with Y = 2 × list number and DB $86 (its callers $00:C59B and $00:C5A3 run with $86), by $00:C5B6 with DB $86, and by `gfx_list_load_task` at $00:B395. Each word is used with `LDA ($10),Y`, so the 60 words are bank $06 pointers; they are one `data_tables` entry. A list is an id byte (ended by $FF), then words that become a VRAM address and size in the queue at $0500; it holds no pointer into bank $06.

`graphics_set_offsets` holds offsets, not pointers: $00:B171 reads the word and $00:B175 adds `#$F1B7`, which is a `data_pointers` hint.

`gfx_stream_headers` holds long pointers into banks $9A-$AA, not into bank $06. They are one `record_pointers` run (`{start: "$06:F6F7", stride: 5, offset: 2, count: 169, long: true}`, 169 long data table words), each emitted `dl gfx_NN|$800000` ([graphics_banks.md](graphics_banks.md)).

### Base pointer $07:F7E1

The handler at $07:F7D5 computes 6 × +$0B, adds `#$E41A` and keeps the sum in $0C; later it reads `LDA ($0C)` with DB $86 three times, two bytes apart. So `#$E41A` is the start of a table of 6-byte records in bank $06. It is a `data_pointers` hint (bank $06), emitted as `adc.w #data_06E41A&$FFFF`.

## Pointer tables

Each of the first seven ends exactly where its first target starts, and no word in it points backwards.

| Table | Words | Holds |
| --- | --- | --- |
| `palette_set_table` $06:8133 | 256 | palette sets ([bank_05.md](bank_05.md)) |
| `coldata_hdma_tables` $06:8988 | 20 | HDMA tables |
| `vram_dma_lists` $06:98C5 | 80 | DMA record lists |
| `tilemap_rect_table` $06:9AB4 | 32 | tilemap rectangles |
| `stage_intro_text_table` $06:9C17 | 8 | level intro texts |
| `tilemap_dma_table` $06:A116 | 9 | tilemap records at $06:A128, whose own source words are one `record_pointers` run (stride 5, offset 2, bank $06) |
| `ram_write_lists` $06:A6DE | 9 | RAM write lists |
| $06:910B | 117 | text lists (see "Task 5b") |
| $06:A03F | 14 | HDMA tables (see "Task 5b") |
| `camera_region_table` $06:E4E2 and its 13 lists | 13 + 165 | region records |
| `gfx_list_table` $06:F56F | 60 | graphics lists |

The nine long tables at $06:8D24-$06:910A (`stage_layer1_layout_ptrs` to `stage_layer2_block_ptrs`, 333 words) point into the stage banks ([stage_banks.md](stage_banks.md)). `sprite_sets_by_param` ($06:D3C5) points into bank $05 ([bank_05.md](bank_05.md)).

## Pointers in code

### MVN sources

Every `MVN` whose source bank byte is $86 copies from bank $06 to bank $00 (RAM), and its source address is the `LDX #imm` a few instructions before it (no `TAX`, `INX`, `DEX` or other X write in between). The 35 sites, all typed with `data_pointers` (bank $06):

$00:8F18, $00:8F24, $00:C37F, $00:C3A6, $00:C3CD, $00:C3F4, $02:AE38, $02:B159, $02:B17F, $02:E00A, $02:E016, $02:F7E5, $03:F5A5, $03:F7C1, $03:FAE9, $04:AF05, $04:B342, $04:B6F1, $04:B6FD, $07:A5BF, $07:A5CE, $07:A5F8, $07:A61E, $07:A64D, $07:A673, $07:F174, $07:F18A, $08:AC49, $08:AC55, $08:BC37, $08:BC43, $08:D5A2, $08:D5AE, $08:E1A3, $08:E1AF.

They copy 6, 7, 10, 14 or 20 bytes (A + 1) into the HDMA queues at $0AA1 and $0B22 (destinations $0AA1, $0AA8, $0AAF, $0ABD, $0B22, $0B36). All sources are below $06:E3A0. The other `MVN`/`MVP` instructions have sources $00, $7F or $8C.

### Hitbox pointers

379 immediates are stored to +$20 (six of them to the player's $0BC8, through D = $0BA8) and all are `data_pointers`. The direct page is an object at each store: the tracer proves it for 375, and the log shows enemy slots for the other four ($03:E1C6, $03:E1D3, $03:E3E6, $03:E3F7). `ADC #$F000` at $00:B7AC is a step, not a pointer.

29 more hitbox pointers are stored as 8-bit halves (`LDA #lo`/`STA $20`, `LDA #hi`/`STA $21`) in banks $01, $02, $03, $07 and $08, with values $BF02-$D5AF. They are `data_pointer_halves` hints, pinned by `test_real_rom_bank_six_hitbox_half_pairs_are_the_listed_29`.

### Other pointers

22 more `data_pointers`: $00:8021 (`LDX #$8000`, `boot_register_writes`, the table of start-up register writes), $00:A478, $00:B175, the six HDMA addresses at $00:C17E-$00:C1DD, $00:F2F5, $01:D866, $01:D9FB, $01:DEDE, $01:E84B, $01:E8EC, $01:EDCE, $02:E369, $02:EA7C, $03:E311, $07:9C90, $07:B955 and $08:8D5B. $01:D866 and $01:D9FB store $C8E9, the start of a hitbox record, to +$38, which nothing reads. $03:E311 and $07:9C90 load a hitbox address that is thrown away.

With the 35 `MVN` sources, `#$E41A` at $07:F7E1 and the two HDMA bases in "Task 5b", that is 439 `data_pointers` into bank $06.

Not bank $06: `#$DA3C` and `#$DA1A` at $02:F834-$02:F8A2 are buffers in $7F ($02:F8C1 and $02:F8E8 write them), `#$B800` at $03:89F3 is stored with bank $7F, and `LDA #$8000` at $00:8ACC is the second half of a record that `vram_dma_list_queue` ($00:8A87) splits at a bank end (source $8000 of the next bank; no record in the ROM is split).

### How the immediates were sorted

594 untyped 16-bit immediates in traced code had a value from $8000 to $FA43. 379 are the hitbox stores. The other 215 were read one by one with the instructions after them: 22 are the pointers above, and the rest are speeds and positions, masks, `MVN`/`MVP` addresses in $7F, buffer addresses in $7E or $7F, and VRAM or DMA lengths. A scan for loads from a bank $06 table that are then used as an address found only the tables in "Pointer tables".

## Task 5b

HDMA and text tables.

### `data_pointer_halves` at $00:A4E6/$00:A4EB

`hdma_channel_add_coldata` ($00:A4C9) finds a free 7-byte slot in the HDMA queue at $0AA1 and fills it: mode $00 (one byte per line), register $32 (colour data), then `LDA #$B0` at $00:A4E6 to +3, `LDA #$89` at $00:A4EB to +4 and `#$86` to +5 and +6. So $00:A4EB is the high byte and $00:A4E6 the low byte of `$86:89B0`, the target of word 0 of `coldata_hdma_tables` ($86:8988). The hint `{hi: "$00:A4EB", lo: "$00:A4E6", bank: "$06"}` emits `lda.b #(data_0689B0>>8)&$FF` and `lda.b #data_0689B0&$FF`.

### `$86:910B`: 117 words

`text_print` ($00:89E1) masks A with $7F, doubles it and reads the word with `lda $910B,y` and `lda $910C,y` (8-bit). The second read lands inside an entry, so it is emitted `data_06910B+1` ([data_tables.md](data_tables.md), "Typed tables"). Its 19 callers, all `JSR` in bank $00, pass:

- the immediates $01, $04, $05, $06, $10, $15, $16, $1C, $20, $35, $36, $40, $41, $42 and $43;
- `$3C`+$10, where $3C is a menu cursor wrapped to 0-2 at $00:9277-$00:928D (so $10-$12);
- the 10 bytes of `data_06BCDB` ($1F, $1D, $2D, $21, $23, $25, $40, $29, $2B, $27) in the loop at $00:EA37;
- `wram_level_id`+$37 at $00:9846. The other writes to $1F7A that were checked store $23 ($00:A690, $00:A6DD) and $24 ($00:A881), add or subtract $1A ($00:AC0E, $00:AC1A, $00:AC85, $00:AC99), or load it from $7F:840B ($00:9065, $00:E3D9). $1F7A has 25 writes and not all were checked; the one from the title screen at $00:86BB is cleared at $00:86A6 before a stage starts.

The count 117 rests on the structure, not on a proved range of ids. Word 0 is $91F5, which is base + 234 = $910B + 2 × 117, so the table ends right before the first list, and word 117 ($2002) is not a pointer. Words 68-116 (and word 15) all hold $98C5, the first byte after the lists, as the filler for unused ids. All the known values plus $37 stay at $5D (word 93) or below. The highest id the logged movies used is $41 ([rom_facts.md](rom_facts.md)).

### `$86:A03F`: 14 words

`pause_weapon_hdma_set` ($00:C770) reads `data_06A03F` with X = 2 × $0A and stores the word to $0AA4, then `#$86` to $0AA6 and $0AA7. The 14 words point at HDMA tables $A05B-$A0E6, and the first target $A05B is $A03F + 28, so the table has exactly 14 words. $0A is the weapon menu cursor: it starts as `wram_player_weapon`/2 and the cursor routines `pause_cursor_other_column` ($00:C787), `pause_cursor_prev` ($00:C7F6) and `pause_cursor_next` ($00:C856) only store values 0-13 (`CMP #$0E` wraps to 0; the fixed values are $0B, $0C and $0D).

### Indirect-HDMA bases

`stage_select_hdma_scroll_set` ($00:C2E9) sets DB $7F and writes `A × 32 + $9EA2` ($00:C2F9) to 14 HDMA lines at $7F:D001-$7F:D028 and `A × 16 + $9FA2` ($00:C32E) to 14 lines at $7F:D101-$7F:D128. The HDMA channel setup records at $86:A022-$86:A039 (not `MVN` records) make the HDMA queue entries for those tables: mode $42 (indirect), source $7F:D000 or $7F:D100, indirect bank $86. So both bases are bank $06 addresses; they are `data_pointers` and emit `adc.w #data_069EA2&$FFFF` and `adc.w #data_069FA2&$FFFF`.

## Task 5c

Offset tables. Five structures hold words that are offsets from their own start. They are `offset_tables` entries in `config/hints.yaml`, each with a `form` that names its walk in `tools/offset_words.py`, so the words are emitted as `dw target-base` ([data_tables.md](data_tables.md), "Offset tables"). An insert at or before the base, after the end, or at a record start inside works; other places inside are refused without `--force`.

Each end is the last byte any offset can reach, found by walking every record from the ROM bytes with the reader's own rules (`test_real_rom_offset_table_ends_are_walked_from_the_rom`). In all five the records run back to back with no gap, from the first record the lists point at to the end.

| Note | Form | Base | End | Reader | Structure |
| --- | --- | --- | --- | --- | --- |
| `stage_vram_upload_offsets` | `vram_upload` | $06:A1D5 | $06:A25F | `stage_vram_upload_task` $00:B44D | 13 first-level words (indexed by `wram_level_id`), 13 second-level words from $A1EF (indexed by $1F09), then 9-byte records (size word, VRAM word, source word, bank byte, palette set word) ended by a zero size word. 12 distinct records from $A209; the last ends at $A25F, the byte before $A260. |
| `weapon_palette_offsets` | `weapon_palette` | $06:A260 | $06:A551 | $00:B4F2 | 13 first-level words, 56 second-level words from $A27A, then 50 distinct records of 3-byte entries ended by $FFFF ([bank_05.md](bank_05.md)). The last record starts at $A547 and its $FFFF ends at $A551. |
| `stage_gfx_load_offsets` | `stage_gfx` | $06:ACEE | $06:B9B0 | `stage_gfx_load_task` $00:B0AE | 36 first-level words ($00-$47; word 0 is $48, the size of the table), lists of record offsets from $AD36 to $AE3B, then 6-byte records ended by $FF from $AE3C. 131 list words, all distinct, give 131 records back to back to the last $FF at $B9B0. |
| `damage_table_offsets` | `damage` | $06:EF37 | $06:F1B6 | $04:9E15 | 20 first-level words, then 30-byte rows (one byte per object type in +$0A). The 19 row starts $46, $64, ... $262 are 30 apart, and the last row ends at $F1B6, the byte before the next structure. The end rests on the row length, not on a proved range of +$0A. |
| `graphics_set_offsets` | `graphics_set` | $06:F1B7 | $06:F52D | `gfx_set_queue_vram` $00:B15B | 169 words, 126 distinct records from $F309 made of 2-byte entries (size, flag; a $FF before an entry is skipped), ended by a zero size byte or an entry with bit 7 set in the flag. The last record is the single byte $00 at $F52D. The bytes $F52E-$F56E are not records. |

The five do not overlap: $A25F and $A260 touch, and an insert at $A260 (the base of the next one) is allowed.

## DMA records into $2B-$2F

The DMA records in this bank that name banks $AB-$AF have their source words typed. Each run is a `record_pointers` entry with `long: true`: 20 lists from `vram_dma_lists` ($86:98C5, 38 records), the 19 records at $86:9AF4-$86:9B78 from `tilemap_rect_table` ($86:9AB4), and 6 record lists in `stage_vram_upload_offsets` (7 records). That is 64 long data table words. [graphics_banks.md](graphics_banks.md) ("Tile banks $2B-$2F") has the formats and the records that stay untyped: the four `$7F` records, the false record at $9AB4 that words 64-79 of `$86:98C5` point at, and the $03:0100 record at $9B79.

## Hints

| Key | Count | What |
| --- | --- | --- |
| `data_tables` | 24 tables, 783 words | "Pointer tables" |
| `data_pointers` | 439 | 379 hitbox stores, 35 `MVN` sources, 22 others, $07:F7E1, $00:C2F9, $00:C32E |
| `data_pointer_halves` | 30 | 29 hitbox pairs and $00:A4E6/$00:A4EB |
| `record_pointers` | 1 run into bank $06, 28 long runs | the $06:A128 tilemap records; `gfx_stream_headers` and the 27 DMA record runs |
| `offset_tables` | 5 | "Task 5c" |
| `data_banks` | 1 | $00:B395 |

`check_build` prints `raw data refs: 0`, `data table words: 1523`, `data pointer immediates: 546` and `offset words: 3566` for the whole ROM.

## Shift check

[shift_blockers.md](shift_blockers.md) has the method. Both tests build without `--force` and run the strict classifier with 0 bad, 0 unexplained and 0 missed:

| Test | Insert | Grew by one |
| --- | --- | --- |
| `test_real_rom_shift_bank_six` | `nop` at $06:E3A0 | 163 operands, 238 data table words |
| `test_real_rom_shift_bank_six_at_its_start` | `$00` at $06:8000 | 1,240 operands, 792 data table words, 30 `data_pointer_halves` pairs |

`test_real_rom_no_raw_data_ref_is_left` pins that no absolute read is left as a number.

## Untyped word scan

`test_real_rom_no_untyped_word_equals_a_bank_six_structure_start` looks for a pointer nobody typed. It takes every untyped 16-bit word in banks $00-$0F (two bytes in one untyped `db` run, at any offset, and every 16-bit immediate or `PEA` of a traced instruction with no hint) and keeps those equal to a structure start in $06:E3A0-$06:F6FB. The 59 starts are every `data_06xxxx`/`code_06xxxx` label that an instruction operand names in that range, the named symbols, the 13 camera list starts, $F1B7, $F6F7, $F6F9 and $F6FB. Records reached only through a typed table are left out.

It finds 150 words. Each is allowed by a region rule or a hand-listed word; the test fails on any other word and on any rule that matches nothing. The scan only finds words that equal a start; a pointer to the middle of a structure, or one built by arithmetic, would not show.

Region rules (the readers decide the region, not the value, except the frame rule):

| Region | Why its words are not bank $06 pointers | Words found there |
| --- | --- | --- |
| $0D-$0F | Read only by the sprite builder at $00:D582-$00:D7CD, which runs with DB $8D, and by its long reads of `$8D:8000`/`$8D:8002`. It reads metasprite entries and 3-byte long pointers; no value is used as an address with DB $86. The table and lists in $0D:8000-$0D:AA56 are typed `dl` words, so the scan skips them. | most of the 150 |
| $0C | After the sound sample sets, read only as a source with bank $8C: sprite frame entries name bank $8C for their tile DMA, and the `MVN` at $00:9038 copies from $8C to $7F. These bytes are tiles. | such as $D0B4, $DBAE, $DD2A, $DD39, $DE19, $FD7B, $FD9A |
| $05:B700-$05:FF9F | Palettes. The words are at odd addresses inside the 32-byte-aligned palettes, so each straddles two colours. | such as $BFC3, $BFD1, $C4E9, $C6AB, $CAF3, $CF6B, $DC2F, $EE23, $EF6F, $F127 |
| $05:A597-$05:B382, value $E47F only | The source bank byte $7F of a 5-byte frame entry followed by the entry's last byte $E4. Frame entries are read by field. | such as $AAE6, $AAEC, $AAF1, $B0CB, $B0DF, $B0EE, $B0F3, $B375 |
| $00:E2CB-$00:E3A7 | Unreached fragment. $00:E338 is the operand of `REP #$10` and the opcode of `INC $0001`. | |
| $02:FCED-$02:FD08 | Dead code after `BRA $FD09` at $02:FCEB with nothing branching in: $02:FCF6, $02:FCFD (`LDA $E47F,X`) and $02:FD03 (`LDA $E480,X`). | |
| $02:FD92-$02:FD9E | Dead code after `BRA $FD9F` at $02:FD90: $02:FD97 (`SBC $E4BC`). These are real reads of bank $06 tables, but they never run. | |
| $04:833D-$04:8EE9 | Unreached block. $04:8B62 is the bytes of a `BNE` (`D0 EC`). | |

Hand-listed words:

| Word | What it is |
| --- | --- |
| $06:8ADF, $06:8B5D | An HDMA line count $04 and a one-byte value $E5, inside the HDMA tables that `coldata_hdma_tables` points at. The queue entry made at $00:A4D9-$00:A4F5 uses mode 0 (one byte per line) to register $32. |
| $06:CCD2 | Bytes of the signed byte table at $86:CCD0; $02:C610 reads it with `LDA $CCD0,X` and `ORA #$FF00`, so only the low byte is used. |
| $06:CD5B | Bytes of the table at $86:CD37, read 8-bit by $02:D17C. |
| $06:CFCC | The x and y bytes of a 5-byte hitbox record at $86:CFCC (the bytes repeat every 5); $08:9D9E sets +$20 to `#$CF94` plus a record offset. |

$06:99F4, the source address word of a 7-byte DMA record (size, VRAM address, source address, source bank $AE) reached from `vram_dma_lists`, is a typed long record word, so the scan no longer finds it.
