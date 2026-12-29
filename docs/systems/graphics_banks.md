# Graphics banks $1A-$2F

Banks $1A-$2A hold 169 compressed graphics streams and nothing else; `decompress_task` in bank $00 unpacks them to $7F:0000 (`tools/gfx_decompress.py` does the same). Banks $2B-$2F hold uncompressed tiles and tilemap blocks that DMA copies straight from ROM; see "Tile banks $2B-$2F".

## Compressed graphics banks $1A-$2A

The only references into $1A-$2A are the 169 long pointers in the header table at $86:F6F7. The table is typed with a `record_pointers` entry (`long: true`), and every stream is a named asset.

## Decompressor

`decompress_task_start` ($00:B23C) creates `decompress_task` ($00:B25B) with `task_create` and sets $F4 to 1. The caller then yields until the task clears $F4. The stream number is in $98 (`wram_decompress_set`) and the output offset in $F8 (`wram_decompress_dest`). The routines that load whole sets are in [gfx_load.md](gfx_load.md).

`decompress_task`:

1. Stores $F8 at $7F:8000 + 2 × $98. This is the stream's offset in the buffer at $7F:0000.
2. Reads the header at $F6F7 + 5 × $98: a length word ($F6F7), an address word ($F6F9) and a bank byte ($F6FB). The bank goes to $F7, the address to Y, and `[$F5],Y` reads the stream.
3. Runs (length + 7) / 8 groups. A group is a control byte and a fill byte, then 8 output bytes from bit 7 down to bit 0. A set bit copies the next stream byte. A clear bit writes the fill byte. Output goes to $7F:0000,X.
4. After each read, `INY` / `BNE` / `LDY #$8000` / `INC $F7` moves to the next bank when Y wraps. So a stream may cross a bank boundary at any byte.
5. Yields with `task_yield_if_frame_over` every 32 groups.
6. Ends with `CPX #$8000` / `BCS` to itself: the game hangs if the output reaches $7F:8000. Then it stores X in $F8, so the next stream follows straight on, and it clears $F4.

`tools/gfx_decompress.py` does the same thing (`read_headers`, `decompress`, `stream_end`). `stream_end` counts the bytes without building the output.

All 169 lengths are from $0020 to $7E00. The streams decompress to 719,808 bytes in total.

## Header table

`$86:F6F7-$86:FA43`: 169 records of 5 bytes (length word, address word, bank byte). The bank bytes are $9A-$AA, so every entry is emitted `dl gfx_NN|$800000`. The hint is `{start: "$06:F6F7", stride: 5, offset: 2, count: 169, long: true}`. It adds 169 long data table words (333 to 502).

### The count is 169

- The largest stream number any caller stores to $98 is $A8, so the table needs at least 169 records.
- The next byte, $86:FA44, starts a run of $FF that reaches the end of the bank ($86:FA44-$86:FFFF, 1,468 bytes). Read as a header, it would give a length of $FFFF, which is not a valid length, and bank $FF. So there is no 170th record.

### Who stores the stream number

Only five traced instructions store to $98. A byte scan of banks $00-$08 for `STA`, `STX` and `STY $98` finds those five plus eight `STY`/`STX` byte pairs in untraced `db` runs. `$0098` is never written as an absolute or long address.

| Store | Routine | Where the number comes from |
| --- | --- | --- |
| $00:B0C2 | `stage_gfx_load_task` ($00:B091) | byte 0 of each 6-byte record in `stage_gfx_load_offsets` ($86:ACEE), up to a $FF. The 131 record lists hold 467 records: 123 distinct numbers, the largest $A5 |
| $00:B305 | `gfx_list_load_inline` $00:B2EB (48 `JSR` callers in bank $00) | the id bytes of the graphics lists reached through `gfx_list_table` ($86:F56F) |
| $00:B3AB | `gfx_list_load_task` ($00:B38D) | the same lists |
| $00:C5BF | the routine at $00:C5B6 | the first byte of list 2 × $1F7A + 4 in `gfx_list_table` |
| $00:A6ED | after `stage_gfx_load_task` with $1F7A = $23 | `LDA #$9D` |

Each of the 60 lists holds one id: 44 distinct numbers, the largest $A8. With $9D, the callers name 166 of the 169 streams. $4F, $88 and $90 are named by none of them. They are still records of the table, and their streams lie between their neighbours.

There are two more ways in, both in untraced `db` in bank $00: `JSR decompress_task_start` / `RTL` at $00:B238, and `JSR gfx_set_queue_vram` ($B15B) / `RTL` at $00:B157. No `JSL` to either exists in banks $00-$08.

Fixed reads of the per-stream tables give the same picture. The 152 fixed `LDA`/`ORA` long reads of $7F:8200+n and $7F:8300+n in banks $01-$08 use stream numbers up to $9E.

### Raw operands

`LDA $F6F7,Y` ($00:B275), `LDA $F6FB,Y` ($00:B284) and `LDX $F6F9,Y` ($00:B289) run with whatever data bank the scheduler had when the task started, so the tracer cannot prove their bank. `config/db_facts.yaml` lists all three ([rom_facts.md](rom_facts.md)). Typing the table does not change them.

Because a record pointer run puts no label on the table start, `$06:F6F7` has no name. A name in `symbols/rom.txt` would count as an unplaced symbol (1 instead of 0), so it has none. The emitter does label each pointer entry ($06:F6F9, $06:F6FE, ... `data_06FA41`).

## Per-stream tables at $7F:8000

| Table | Written by | Read by |
| --- | --- | --- |
| $7F:8000 + 2n | `decompress_task` ($00:B271): the stream's offset in $7F:0000 | `gfx_set_queue_vram` ($00:B16B), `gfx_list_load_inline` ($00:B31D), `gfx_list_load_task` ($00:B3C3), `object_queue_sprite_tiles` ($04:8FEF) |
| $7F:8200 + n | `gfx_set_queue_vram` ($00:B22D): the VRAM address in $48-$49, shifted right by 4 | object code in banks $00-$08 (the tile base for the stream) |
| $7F:8300 + n | `stage_gfx_load_task` ($00:B0FB): an attribute byte built from that address, the record's palette byte, and $20 | object code (the attribute bits for the stream) |

`gfx_set_tables_clear` ($00:B117) clears $7F:8000-$7F:83FF. The untraced `db` at $00:B12A-$00:B14E holds three more clear loops for $7F:8200, $7F:8300 and $7F:8000.

`object_queue_sprite_tiles` reads the object's stream number at +$10 and loads its buffer offset from $7F:8000,X at $04:8FEF. It adds that offset to each frame entry's tile offset to build the DMA queue entries at $0500. Every DMA source is in $7F:0000, so nothing here reads the compressed banks directly.

## Map of $1A-$2A

The streams sit in header order with no gap, from $1A:8000 to $2A:F908 (555,273 bytes). Every stream ends where the next one starts (`stream_end` on all 169; pinned by `test_real_rom_streams_tile_banks_1a_to_2a`). No stream spans three banks. 16 streams cross a bank boundary, one at each boundary from $1A/$1B to $29/$2A. Each is split into `gfx_NN_a` and `gfx_NN_b` at the boundary, so there are 185 assets of kind `gfx_compressed`. NN is the header index in hex. Each stream start is named `gfx_NN` in `symbols/rom.txt`.

| Bank | Starts with | Streams starting here | First start | Ends with |
| --- | --- | --- | --- | --- |
| $1A | nothing | gfx_00-gfx_0c (13) | $1A:8000 | gfx_0c_a |
| $1B | gfx_0c_b ($1B:8000-$1B:B951) | gfx_0d (1) | $1B:B952 | gfx_0d_a |
| $1C | gfx_0d_b ($1C:8000-$1C:9BB5) | gfx_0e-gfx_10 (3) | $1C:9BB6 | gfx_10_a |
| $1D | gfx_10_b ($1D:8000-$1D:D8AC) | gfx_11-gfx_13 (3) | $1D:D8AD | gfx_13_a |
| $1E | gfx_13_b ($1E:8000-$1E:840E) | gfx_14-gfx_1c (9) | $1E:840F | gfx_1c_a |
| $1F | gfx_1c_b ($1F:8000-$1F:81ED) | gfx_1d-gfx_27 (11) | $1F:81EE | gfx_27_a |
| $20 | gfx_27_b ($20:8000-$20:96B4) | gfx_28-gfx_31 (10) | $20:96B5 | gfx_31_a |
| $21 | gfx_31_b ($21:8000-$21:8A85) | gfx_32-gfx_37 (6) | $21:8A86 | gfx_37_a |
| $22 | gfx_37_b ($22:8000-$22:8709) | gfx_38-gfx_44 (13) | $22:870A | gfx_44_a |
| $23 | gfx_44_b ($23:8000-$23:9915) | gfx_45-gfx_51 (13) | $23:9916 | gfx_51_a |
| $24 | gfx_51_b ($24:8000-$24:816C) | gfx_52-gfx_60 (15) | $24:816D | gfx_60_a |
| $25 | gfx_60_b ($25:8000-$25:ADF5) | gfx_61-gfx_6a (10) | $25:ADF6 | gfx_6a_a |
| $26 | gfx_6a_b ($26:8000-$26:81E4) | gfx_6b-gfx_79 (15) | $26:81E5 | gfx_79_a |
| $27 | gfx_79_b ($27:8000-$27:8129) | gfx_7a-gfx_8a (17) | $27:812A | gfx_8a_a |
| $28 | gfx_8a_b ($28:8000-$28:8BB2) | gfx_8b-gfx_91 (7) | $28:8BB3 | gfx_91_a |
| $29 | gfx_91_b ($29:8000-$29:93C8) | gfx_92-gfx_9a (9) | $29:93C9 | gfx_9a_a |
| $2A | gfx_9a_b ($2A:8000-$2A:82BB) | gfx_9b-gfx_a8 (14) | $2A:82BC | gfx_a8, then $FF from $2A:F909 to $2A:FFFF (1,783 bytes, left as `db`) |

## Other references into $1A-$2A

No other way to name an address in $1A-$2A or $9A-$AA is used.

- Long operands: no traced instruction has a long operand into $1A-$2A or $9A-$AA.
- `[dp]` pointers: `[$F5]` at $00:B28F, $00:B29B and $00:B2B3 is the only one whose bank byte can be $9A-$AA, and it comes from the header. The other bank bytes are listed in [stage_banks.md](stage_banks.md) ("Other references"). The three `[dp]` bases whose bank byte shares a direct page address with an object field stored below are $14 (bank byte at $16), $18 ($1A) and $1A ($1C). Each routine sets its own bank byte first: `#$85` at $02:802D for `[$14]` at $02:8058, `#$7E` at $04:825C for $04:8268-$04:8312, `#$7F` at $01:A179 for `[$1A]` at $01:A19D, and the level loader's own $1A for `[$18]`.
- `MVN`/`MVP`: the bank operands are only $00, $7F, $86 and $8C.
- DMA sources: `$4304` gets the immediates $7E, $85, $86 and $7F, the DMA queue's +7 byte, or the HDMA table's $0AA6 (`#$86` or `#$00`). The queue's +7 byte gets `#$7F` ($00:B1E9, $00:B356, $00:B3FA, $02:F090, $07:F0E5, $07:FB35), `#$86` ($00:A4B8), or a bank byte from these records:
  - $86:98C5 and $86:9AB4 ([stage_banks.md](stage_banks.md));
  - $86:A1D5, which holds only $AB and $AC in all 12 record lists;
  - the bank $05 sprite frames ([stage_banks.md](stage_banks.md)).

  None of these is $9A-$AA.
- 8-bit immediates `#$9A`-`#$AA` in traced code of banks $00-$08: 51 sites. All are constants:
  - **H-IRQ timer** (`STA $4207`): $00:8430, $00:84CE.
  - **Palette set number** in Y for `palette_load_set` ($02:8011): $00:960A, $00:9E3D, $00:C675, $08:BD90.
  - **Sound number** for `apu_queue_sound_long`: $07:95EC, $08:C657.
  - **Stream numbers**: $00:A6EB (`#$9D` to $98), and $08:A7AD (`#$9E` to +$10, the stream number `object_queue_sprite_tiles` reads; $08:A7B5 then reads $7F:839E).
  - **Animation number** at +$16 for `object_anim_start` ($04:8F07) (as in [stage_banks.md](stage_banks.md)): $00:A968, $00:AB5F, $01:95BD (`STX`), $02:FB09, $03:8C74, $03:F28C (the first instruction of `item_side_platform_init`), $08:801A, $08:82DA, $08:834E, $08:B47C, $08:BDDB, $08:D86E, $08:EB62, $08:EB8D.
  - **Halves of bank $05 sprite set addresses** at +$31/+$32: $01:8EB9, $01:8EEC, $01:8F40, $03:8C6C. These are already `data_pointer_halves`.
  - **Low bytes of hitbox addresses** at +$20 (with +$21 = $CD or $D5, in bank $06): $02:D978, $08:B6B4, $08:BE10.
  - **Window settings**: `$2125` and its shadow $C8 at $00:C1FD and $07:F628; HDMA line counts at $0B22, $0B25 and $0B28 in `sting_chameleon_build_hdma_table` ($08:8D2F).
  - **RAM fills and counters**: `#$AA` into $0900-$0905 and $0742 ($00:D7F2, $00:D7FD, $00:DA34, $00:DA64); $7E:FFC9 at $00:EC78 and $00:EC81.
  - **Other single-byte fields**, none of which a long read takes as a bank: $0BCF ($00:9DC5); $CA ($01:9163, $03:F583, $08:9C7B); $CD ($03:F596); $0C48, $0C68 and $0C88 ($01:95C1); object +$08 ($00:C91E), +$8B ($01:8AD0), +$03 ($02:FF75), +$1A ($08:CFF7) and +$1C ($08:A6E2, a word with +$1D = $0A).

  The 51 counts every traced 8-bit `LDA`/`LDX`/`LDY`/`CMP`/`ADC` immediate.
- 16-bit immediates with a high byte of $9A-$AA in banks $00-$08: 39 sites. All are 16-bit values, not bank bytes:
  - sprite set addresses in bank $05 stored to +$31 or to the player's $0BD9;
  - the hitbox address $A552 stored to +$20 or $0BC8;
  - HDMA window data words at $0B23-$0B32;
  - tile words stored to $7F:D001 and $7F:D101;
  - `MVN` sources in bank $86 ($00:C37F-$00:C3F4);
  - the DMA source $A400 in bank $7F ($00:CDDB, $00:CE0E);
  - `#$A600` to $1FAB ($00:BAAE), an addend read with `ADC $1FAB` at $00:B6D9, whose layer 1 value is $2000. At $00:BAB1 A is 16-bit, so `LDA $0B98 / STA $1FAD` and then `LDA $0B99 / STA $1FAE` put $0B99 in $1FAE and $0B9A in $1FAF, so $1FAF comes from $0B9A, not from the constant.
- Untyped 3-byte values: a scan of the untyped `db` runs of banks $00-$08 finds 1,968 windows with a middle byte of $80 or more and a third byte of $9A-$AA or $1A-$2A. Only one equals a stream start: $06:A23E-$06:A240 (`00 80 1A`). It is the second byte of the zero word that ends a record list in $86:A1D5 at $A23D, followed by the size word $1A80 of the next record at $A23F. It is not a pointer. The rest are constants for the same reason as in [stage_banks.md](stage_banks.md): no reader above can take a bank byte from them.

## Shift verdicts for $1A-$2A

The method is in [shift_blockers.md](shift_blockers.md). Each bank is built with `python -m tools.shift_build --at <first stream start>`; the proofs are in "Shift proofs".

| Bank | Result | Verdict |
| --- | --- | --- |
| $2A | built at $2A:82BC | shiftable directly. The removed byte is the last $FF at $2A:FFFF. $2A:82BC-$2A:F908 moves one later, the 14 headers gfx_9b-gfx_a8 grow by one, nothing else changes besides the header checksum, and all 169 streams decompress to the same bytes. sha1 eee4c2951de48eaa675a6d1ab23322ddd3ddf4ba |
| $1A-$29 | built by a cascade chain; a plain insert has no free byte to remove | shiftable only by a cascade chain. Each of these banks ends with the `_a` part of a crossing stream, and the decompressor crosses banks at any byte, so one byte can move into the next bank all the way to the $FF padding in $2A |

`--at '$2A:8000'`, the start of the asset `gfx_9a_b`, is refused (`inside bank-crossing asset gfx_9a`): the `$00` would land inside stream $9A, which would then decompress to different bytes. The only good insert point in $2A is $2A:82BC.

## Tile banks $2B-$2F

Banks $2B-$2F hold uncompressed tiles and tilemap blocks that DMA copies straight from ROM. Bank $2F also holds the animation table and its structures from $2F:A000 ([sprite_banks.md](sprite_banks.md)). The references into these banks are the DMA records below, typed as `record_pointers` runs, and the bank $05 sprite set frames, which are untyped.

## Sprite tile queue at $0500

Most DMA into VRAM goes through 8-byte entries at $0500,X (X from $A3), which the NMI handler runs: +0 is $80 for a used entry, +1 the VRAM word address, +3 the byte count, +5 the source word and +7 the source bank. Five readers fill entries with a bank byte from ROM data:

| Source | Reader | Record | Banks in $AB-$AF |
| --- | --- | --- | --- |
| lists from the word table `$86:98C5` | `vram_dma_list_queue` $00:8A87 (`JSL` entry `vram_dma_list_queue_long` $00:8A7B) | 7 bytes: size word, VRAM word, source word, bank byte | $AB, $AC, $AD, $AE, $AF |
| the word table `$86:9AB4` | `vram_tilemap_rect_queue_long` $00:8BE4 | 7 bytes: row length / 2, row count, VRAM word, source word, bank byte | $AC |
| `stage_vram_upload_offsets` ($86:A1D5) | `stage_vram_upload_task` ($00:B436) | 9 bytes: size word, VRAM word, source word, bank byte, palette set word | $AB, $AC |
| bank $05 sprite set frames | `object_queue_sprite_tiles` ($04:8FCA) | 5 bytes: tile count, source word, bank byte, VRAM slot | $AD, $AE, $AF |
| `$86:A116` | $00:CBB6 (direct DMA, not the queue) | source word | none: the bank is `LDA #$86` at $00:CBD1 |

Every other source bank written to the queue or to `$4304` is an immediate: `#$7F` ($00:B1E9, $00:B356, $00:B3FA, $02:F090, $07:F0E5, $07:FB35), `#$86` ($00:A4B8), or `#$7E`, `#$85`, `#$86`, `#$7F`, `#$00` to `$4304`. None is $AB-$AF or $2B-$2F.

### `$86:98C5` lists

- The table has 80 words. Its first word is $9965 = $98C5 + 2 × 80, the first list.
- A list is a run of 7-byte records ended by a word with bit 0 set. Sizes are even, so every end word found has $FF as its low byte.
- Several table words point one byte into a record or an end word ($996D, $9986, $99C6, $99C7, $99C8, $99D1, $9A82, $9AB3). The word read there is odd, so the list is empty.
- Words 64-79 point at $9AB4, the start of the next table. Read as a record, it gives size $9AF4, VRAM $9AFB and source $09:9B02, so it is not a record and is not typed.
- 20 lists hold 38 records with a source bank of $AB-$AF. 4 lists hold one record each with source bank $7F (RAM), which stay as they are.
- The reader splits a record that runs past $FFFF into two queue entries. The second half is `LDA #$8000` at $00:8ACC and the bank byte plus one ($00:8AD4-$00:8AD7). So `#$8000` there is the start of the next bank, not a pointer. No record crosses a bank, and the two that end at $FFFF exactly ($AB:F8E0, size $0720) are not split.
- The callers pass a fixed Y, a RAM value plus `#$3E` ($00:B002, $00:CE42, $01:9A42), or a value plus +$30, doubled ($07:F004, $07:F047). The range of those numbers is not proved, so neither is the table count. Only the records are typed, so that does not matter.
- List 16 ($86:99C9) copies $AF:E000-$AF:E7FF to VRAM $5800. That range is inside the animation structures ([sprite_banks.md](sprite_banks.md)), so the list is probably unused. Its word is still typed, because `vram_dma_list_queue` uses it as an address.

Each of the 20 lists is a `record_pointers` run `{start, stride: 7, offset: 4, end_byte: "$FF", long: true}`.

### `$86:9AB4` records

- The table has 32 words. Its first word is $9AF4 = $9AB4 + 2 × 32.
- 19 records follow ($86:9AF4-$86:9B78), one per word for words 0-19. Words 7 and 8 share $9B25.
- `vram_tilemap_rect_queue_long` ($00:8BE4) copies `row count` rows of 2 × `row length` bytes each, adding $20 to the VRAM address per row. So these are tilemap blocks of 6 × 6 or 12 × 12 entries, all in bank $AC.
- Words 19-31 point at $9B79. That record (`01 02 00 03 00 01 03`) names source $03:0100, which is the WRAM mirror, so it is not typed.

The hint is one run: `{start: "$06:9AF4", stride: 7, offset: 4, count: 19, long: true}`.

### `stage_vram_upload_offsets` records

The 12 record lists after the two offset levels hold 7 records in 6 non-empty lists ($A20F, $A220, $A22B with two records, $A23F, $A24A and $A255). Each list is a run `{start, stride: 9, offset: 4, end: "$0000", long: true}`. The task copies at most $400 bytes per frame and adds the running offset to the source word with no bank carry, so a record must stay in one bank. All of them do. The table stays an `offset_tables` entry. Typing the record words does not change the offsets.

### Bank $05 sprite set frames

`object_queue_sprite_tiles` builds the source word as the entry's word plus `$7F:8000,X`, with X = 2 × the object's stream number at +$10 ($04:8FEF, $04:9032-$04:9039). The add does not depend on the bank. For a `$7F` entry it is the stream's offset in the decompression buffer. For a ROM entry the word is a ROM address only if that slot holds 0.

- The 27 referenced sets have 96 entries with bank $AD, 307 with $AE, 54 with $AF and 32 with $8C (bank $0C, not covered here).
- Taken with offset 0, the ROM entries cover $AD:8140-$AD:FEBF, $AE:8000-$AE:FFFF (with the `$98C5` records) and $AF:8400-$AF:9FFF, each with no gap.
- One $AE entry ends exactly at $AE:FFFF, so any non-zero offset would carry it out of the bank.
- The slot is written only by `decompress_task` ($00:B271) and cleared by `gfx_set_tables_clear` ($00:B117). Every graphics list load starts with `STZ $F8` ($00:B097, $00:B2ED, $00:B391), so the first stream of each load gets offset 0. The player's +$10 is $0BB8, and the only absolute store to it is `LDA #$01` at $00:8D74. Stores through D = object (`STA $10`) were not followed.

The code alone does not prove that the offset is 0 for objects with ROM sets. The log does: the added value is 0 for every entry the game loads ([rom_facts.md](rom_facts.md), "Sprite frames loaded from ROM"). So the entries are typed and the banks they name shift (see "Shift verdicts for $2B-$2F").

## Map of $2B-$2F

| Bank | Range | Content | Reference |
| --- | --- | --- | --- |
| $2B | $8000-$AADF | $FF (10,976 bytes) | none |
| | $AAE0-$E0DF, $E0E0-$F0DF | tiles | `stage_vram_upload_offsets` records $A220, $A255 |
| | $F0E0-$F8DF, $F8E0-$FFFF | tiles | `$98C5` lists 7 and 52/53 |
| $2C | $8000-$CB9F | tiles (3 ranges) | `stage_vram_upload_offsets` $A23F, $A24A, $A22B |
| | $CBA0-$DC1F | tiles (5 ranges) | `$98C5` lists 9 and 41-51 |
| | $DC20-$DC9F | 128 bytes of $00 | none found |
| | $DCA0-$EC17 | 19 tilemap blocks | `$9AB4` records |
| | $EC18-$FC17 | tiles | `stage_vram_upload_offsets` $A20F and $A22B |
| | $FC18-$FFFF | $FF (1,000 bytes) | none |
| $2D | $8000-$813F | tiles | `$98C5` list 11 |
| | $8140-$FEBF | sprite tiles | bank $05 sprite sets (untyped) |
| | $FEC0-$FFFF | $FF (320 bytes) | none |
| $2E | $8000-$FFFF | sprite and weapon tiles | `$98C5` lists 10 and 18-39, bank $05 sprite sets (untyped); ends with 18 $00 bytes of tile data |
| $2F | $8000-$823F | tiles | `$98C5` list 2 |
| | $8240-$83FF | $FF (448 bytes) | none |
| | $8400-$9FFF | sprite tiles | bank $05 sprite sets (untyped) |
| | $A000-$E990 | `sprite_anim_table` and 158 animation structures | [sprite_banks.md](sprite_banks.md) |
| | $E991-$FFFF | $FF (5,743 bytes), the end of the ROM | none |

## Hints and assets

- 27 `record_pointers` runs with `long: true` (20 `$98C5` lists, 1 `$9AB4` run, 6 `stage_vram_upload_offsets` lists): 64 long data table words (38 + 19 + 7). Each word is emitted `dl data_2Bxxxx|$800000` and so on.
- 60 assets, 58,488 bytes: 41 of kind `tiles` and 19 of kind `tilemap` (`tilemap_2cdca0` to `tilemap_2ceaf8`), named by start. Each one is a range that a typed record fixes at both ends, and no other source starts strictly inside it.
  - $2B: 4 assets ($2B:AAE0 to the end of the bank).
  - $2C: 28 assets, all of $2C:8000-$FC17 except $DC20-$DC9F.
  - $2D-$2F: 28 small ranges that only `$98C5` records name.
  - Two `$98C5` ranges are left as `db`: $AE:8000-$83FF, because sprite set entries start inside it, and $AF:E000-$E7FF, which holds animation structures.
- The sprite set ranges stay `db`, so a later typing of the entries can label them.

The 60 assets cost no measurable `check_build` time. The 3,600 labels of the metasprite lists do.

## Other references into $2B-$2F

- **Long operands:** only `LDA $AFA000,X` and `LDA $AFA002,X` ($04:8F1C, $04:8F24), emitted as `sprite_anim_table` and `sprite_anim_table+2`.
- **`[dp]` pointers:** no base gets a bank byte of $AB-$AF. The bases and where their bank bytes come from are listed in "Other references into $1A-$2A" and in [stage_banks.md](stage_banks.md).
- **`MVN`/`MVP`:** banks $00, $7F, $86 and $8C only.
- **Data bank:** $AF only in the animation routines ($04:8EF2, $04:8F24), reading the structures.
- **8-bit immediates `#$8C`-`#$91` and `#$AB`-`#$AF`** in traced code of banks $00-$08: 36 sites. All but two are constants:
  - **Data bank** (the two that are not constants): `#$8D` at $00:D57E (sprite builder) and `#$AF` at $04:8EF2 (animation advance). Both are pushed and pulled as DB for the reads described in [sprite_banks.md](sprite_banks.md).
  - **Sprite number** stored to +$16: $00:A25D, $00:A2E0, $00:A38A, $00:A43F (`#$AD`), $01:EEDB (`#$90`), $03:8E00 (`#$AB`), $03:9C8E (`#$8E`), $03:9E21 (`#$8C`), $07:9906 (`#$8D`), $08:8061 and $08:E94C (`#$91`), $08:A7B1 (`#$AC`).
  - **High byte of a sprite set address** stored to +$32 (already `data_pointer_halves`): $03:8C70, $03:9C8A, $03:A5C8.
  - **Low byte of a hitbox address** stored to +$20: $03:9CDB (`#$AE`, with +$21 = $BF), $08:BE9D and $08:BEC5 (with +$21 = $D5).
  - **Sound number** for `apu_queue_sound_long`: $01:9041 (`#$AF`), $08:A875 (`#$AE`).
  - **Text box number** for `text_box_task_start`: $00:A74F (`#$8F`), $00:A8C1 (`#$90`).
  - **Colour math** `$2131` and its shadow $CA: $07:F645, $08:9C0C (`#$AF`).
  - **RAM fill**: `#$90` into $7F:D000-$7F:D027 and $7F:D100-$7F:D127 at $00:C403.
  - **Object fields**: +$37 at $02:922E (`#$8C`) and $02:9240 (`#$AE`); +$03 at $07:C063 (`#$8C`).
  - **Compares**: $02:E4FA, $02:E50A, $02:E517 (`CMP #$8E` with the counter $1F83,X); $08:D626 (`CMP #$AF` after `CMP #$B0`).
  - **Arithmetic**: $03:B7B9 (`ADC #$90` to a 4-bit value, then doubled into Y) and $07:80E5 (`ADC #$AB` into $08).
- **`PEA`** with a byte in range: only `PEA $0Exx` (13 sites), which set the direct page.
- **Untyped 3-byte values:** the untyped `db` runs of banks $00-$08 hold 1,480 windows with a middle byte of $80 or more and a third byte of $0D-$11, $2B-$2F or their mirrors. 324 equal a metasprite table, list or frame start, an animation structure start, or a DMA source start:
  - 301 are the source words of bank $05 sprite set frame entries (15 of them have the same start as a `$98C5` record). Frame entries are read by field; they are the open blocker in "Bank $05 sprite set frames".
  - 1 is in bank $00 in the untraced bytes at $00:8B17, `A9 00 80 8D 02 43` (`LDA #$8000` / `STA $4302`), which straddle an operand and an opcode.
  - 7 are in untraced code bytes of bank $04 (`E2 10 DA AE 10` and similar).
  - 10 are in the bank $05 stage object lists ($05:82E2-$05:A593), whose 7-byte entries are read by field with DB $85.
  - 5 are in bank $06 tables read with DB $86 as 8- or 16-bit values ($06:9822, $06:CF75, $06:E235, $06:E324, $06:E4BC).
  
  None is read as a 24-bit pointer. The only readers that take a bank byte of $8D-$91 or $AB-$AF from ROM data are the sprite builder (from `metasprite_table` and the lists) and the five DMA readers above.

## Shift verdicts for $2B-$2F

Each bank is built with `python -m tools.shift_build --at <addr>` and checked against the ROM shifted by one ([sprite_banks.md](sprite_banks.md), "Shift verdicts").

| Bank | Result | Verdict |
| --- | --- | --- |
| $2B | every reference is typed. The free bytes are the $FF run at the start ($2B:8000-$2B:AADF). An insert after the first data drops one $FF of that run, so the data between $2B:AAE0 and the insert moves one byte earlier (`test_real_rom_bank_2b_insert_moves_the_tiles_before_it`). `--at '$2B:AAE0'` would move nothing and is refused (`test_real_rom_bank_2b_has_no_usable_free_byte`) | shifts backward only; not in `GRAPHICS_BANKS` |
| $2C | every reference is typed. `--at '$2C:8000'` builds (sha1 be0e6a61): the 29 record words into $2C grow, the last $FF at $2C:FFFF goes, and every record source reads the same bytes | shiftable |
| $2D | the bank $05 sprite set frame entries into $AD:8140-$FEBF are typed, because the value added to them at run time is 0 for every entry the game loads ([rom_facts.md](rom_facts.md), "Sprite frames loaded from ROM") | shiftable; `$2D:8000` is in the all-bank ROM |
| $2E | no free byte: the 18 trailing $00 bytes ($2E:FFEE-$2E:FFFF) are tile data, not padding (`test_real_rom_bank_2e_has_no_free_byte`, `test_real_rom_forced_shift_in_bank_2e_does_not_trim_tile_data`) | not shiftable |
| $2F | the sprite set entries into $AF:8400-$9FFF are typed like those of $2D. `--at '$2F:A000'` and `--at '$2F:A210'` sit among typed references | shiftable at `$2F:8000` (in the all-bank ROM) and, from $2F:A000 up, at a structure start |

## Shift proofs

`test_real_rom_shift_each_graphics_bank` builds each bank in `GRAPHICS_BANKS` in memory with the site below, runs the strict classifier (0 bad, 0 unexplained, 0 missed) and pins the exact count of words that grew (`GROWN_INTO`). The suite builds only `SAMPLE_GRAPHICS_BANKS` ($0D, $29, $2A and $2F); `MMX_SHIFT_ALL=1` builds all 24.

| Banks | Site | Words that grew |
| --- | --- | --- |
| $0D | `$0D:8000` | 2 operands, 840 long data table words |
| $0E-$11 | `$BB:8000` | 763, 733, 703 and 574 long data table words |
| $1A-$2A | $1A:8000, then the first stream start of each bank (`$1B:B952`, `$1C:9BB6`, and so on to `$2A:82BC`); one cascade chain down to $2A | 169, 156, 155, 152, 149, 140, 129, 119, 113, 100, 87, 72, 62, 47, 30, 23 and 14 long record words |
| $2C | `$2C:8000` | 29 long record words |
| $2F | `$2F:A000` | 2 operands, 176 long data table words, 1 long record word |

The sha1 of each build is in `HISTORY.md`. `test_real_rom_bank_1a_cascade_moves_one_byte_into_every_bank_to_2a` checks the first byte of every bank from $1B to $2A and that nothing after $2A:FFFF moves. The trailing-byte trim refuses a byte inside an asset or a DMA record range (the size and source of the `$86:98C5` and `stage_vram_upload_offsets` records), so `--force` does not drop tile data at $2E:FFFF. The all-bank ROM plays the test movies the same as the original ([rom_facts.md](rom_facts.md), "Playing a shifted ROM").
