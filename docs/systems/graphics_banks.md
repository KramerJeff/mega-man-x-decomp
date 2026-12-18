# Compressed graphics banks $1A-$2A

Research wave 11 (Phase 2i Task 3, 2026-12-17). Banks $1A-$2A hold 169 compressed graphics streams and nothing else. The only references into them are the 169 long pointers in the header table at $86:F6F7. The table is typed with a `record_pointers` entry (`long: true`), and every stream is a named asset.

## The decompressor

`decompress_task_start` ($00:B23C) creates `decompress_task` ($00:B25B) with `task_create` and sets $F4 to 1. The caller then yields until the task clears $F4. The stream number is in $98 and the output offset in $F8.

`decompress_task`:

1. Stores $F8 at $7F:8000 + 2 × $98. This is the stream's offset in the buffer at $7F:0000.
2. Reads the header at $F6F7 + 5 × $98: a length word ($F6F7), an address word ($F6F9) and a bank byte ($F6FB). The bank goes to $F7, the address to Y, and `[$F5],Y` reads the stream.
3. Runs (length + 7) / 8 groups. A group is a control byte and a fill byte, then 8 output bytes from bit 7 down to bit 0. A set bit copies the next stream byte. A clear bit writes the fill byte. Output goes to $7F:0000,X.
4. After each read, `INY` / `BNE` / `LDY #$8000` / `INC $F7` moves to the next bank when Y wraps. So a stream may cross a bank boundary at any byte.
5. Yields with `task_yield_if_frame_over` every 32 groups.
6. Ends with `CPX #$8000` / `BCS` to itself: the game hangs if the output reaches $7F:8000. Then it stores X in $F8, so the next stream follows straight on, and it clears $F4.

`tools/gfx_decompress.py` does the same thing (`read_headers`, `decompress`, `stream_end`). `stream_end` counts the bytes without building the output.

All 169 lengths are from $0020 to $7E00. The streams decompress to 719,808 bytes in total.

## The header table

`$86:F6F7-$86:FA43`: 169 records of 5 bytes (length word, address word, bank byte). The bank bytes are $9A-$AA, so every entry is emitted `dl gfx_NN|$800000`. The hint is `{start: "$06:F6F7", stride: 5, offset: 2, count: 169, long: true}`. It adds 169 long data table words (333 to 502).

### The count is 169

- The largest stream number any caller stores to $98 is $A8, so the table needs at least 169 records.
- The next byte, $86:FA44, starts a run of $FF that reaches the end of the bank ($86:FA44-$86:FFFF, 1,468 bytes). Read as a header, it would give a length of $FFFF, which is not a valid length, and bank $FF. So there is no 170th record.

### Who stores the stream number

Only five traced instructions store to $98. A byte scan of banks $00-$08 for `STA`, `STX` and `STY $98` finds those five plus eight `STY`/`STX` byte pairs in untraced `db` runs. `$0098` is never written as an absolute or long address.

| Store | Routine | Where the number comes from |
| --- | --- | --- |
| $00:B0C2 | `stage_gfx_load_task` ($00:B091) | byte 0 of each 6-byte record in `stage_gfx_load_offsets` ($86:ACEE), up to a $FF. The 131 record lists hold 467 records: 123 distinct numbers, the largest $A5 |
| $00:B305 | $00:B2EB (48 `JSR` callers in bank $00) | the id bytes of the graphics lists reached through `gfx_list_table` ($86:F56F) |
| $00:B3AB | `gfx_list_load_task` ($00:B38D) | the same lists |
| $00:C5BF | the routine at $00:C5B6 | the first byte of list 2 × $1F7A + 4 in `gfx_list_table` |
| $00:A6ED | after `stage_gfx_load_task` with $1F7A = $23 | `LDA #$9D` |

Each of the 60 lists holds one id: 44 distinct numbers, the largest $A8. With $9D, the callers name 166 of the 169 streams. $4F, $88 and $90 are named by none of them. They are still records of the table, and their streams lie between their neighbours.

There are two more ways in, both in untraced `db` in bank $00: `JSR decompress_task_start` / `RTL` at $00:B238, and `JSR $B15B` / `RTL` at $00:B157. No `JSL` to either exists in banks $00-$08.

Fixed reads of the per-stream tables give the same picture. The 152 fixed `LDA`/`ORA` long reads of $7F:8200+n and $7F:8300+n in banks $01-$08 use stream numbers up to $9E.

### Raw operands

`LDA $F6F7,Y` ($00:B275), `LDA $F6FB,Y` ($00:B284) and `LDX $F6F9,Y` ($00:B289) stay raw data refs. They run with whatever data bank the scheduler had when the task started, and that waits for the Mesen trace. Typing the table does not change them.

Because a record pointer run puts no label on the table start, `$06:F6F7` has no name. A name in `symbols/rom.txt` would count as an unplaced symbol (1 instead of 0), so none was added. The emitter does label each pointer entry ($06:F6F9, $06:F6FE, ... `data_06FA41`).

## The per-stream tables at $7F:8000

| Table | Written by | Read by |
| --- | --- | --- |
| $7F:8000 + 2n | `decompress_task` ($00:B271): the stream's offset in $7F:0000 | `code_00B15B` ($00:B16B), $00:B2EB ($00:B31D), `gfx_list_load_task` ($00:B3C3), `object_queue_sprite_tiles` ($04:8FEF) |
| $7F:8200 + n | `code_00B15B` ($00:B22D): the VRAM address in $48-$49, shifted right by 4 | object code in banks $00-$08 (the tile base for the stream) |
| $7F:8300 + n | `stage_gfx_load_task` ($00:B0FB): an attribute byte built from that address, the record's palette byte, and $20 | object code (the attribute bits for the stream) |

$00:B117 clears $7F:8000-$7F:83FF. The untraced `db` at $00:B12A-$00:B14E holds three more clear loops for $7F:8200, $7F:8300 and $7F:8000.

`object_queue_sprite_tiles` reads the object's stream number at +$10 and loads its buffer offset from $7F:8000,X at $04:8FEF. It adds that offset to each frame entry's tile offset to build the DMA queue entries at $0500. Every DMA source is in $7F:0000, so nothing here reads the compressed banks directly.

## Map

The streams sit in header order with no gap, from $1A:8000 to $2A:F908 (555,273 bytes). Every stream ends where the next one starts: `stream_end` was checked on all 169, and `test_real_rom_streams_tile_banks_1a_to_2a` pins it. No stream spans three banks. 16 streams cross a bank boundary, one at each boundary from $1A/$1B to $29/$2A. Each is split into `gfx_NN_a` and `gfx_NN_b` at the boundary, so there are 185 assets of kind `gfx_compressed`. NN is the header index in hex. Each stream start is named `gfx_NN` in `symbols/rom.txt`.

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

## Other references

Every other way to name an address in $1A-$2A or $9A-$AA was checked. None is used.

- Long operands: no traced instruction has a long operand into $1A-$2A or $9A-$AA.
- `[dp]` pointers: `[$F5]` at $00:B28F, $00:B29B and $00:B2B3 is the only one whose bank byte can be $9A-$AA, and it comes from the header. The other bank bytes are listed in `stage_banks.md` ("Other references"). The three `[dp]` bases whose bank byte shares a direct page address with an object field stored below are $14 (bank byte at $16), $18 ($1A) and $1A ($1C). Each routine sets its own bank byte first: `#$85` at $02:802D for `[$14]` at $02:8058, `#$7E` at $04:825C for $04:8268-$04:8312, `#$7F` at $01:A179 for `[$1A]` at $01:A19D, and the level loader's own $1A for `[$18]`.
- `MVN`/`MVP`: the bank operands are only $00, $7F, $86 and $8C.
- DMA sources: `$4304` gets the immediates $7E, $85, $86 and $7F, the DMA queue's +7 byte, or the HDMA table's $0AA6 (`#$86` or `#$00`). The queue's +7 byte gets `#$7F` ($00:B1E9, $00:B356, $00:B3FA, $02:F090, $07:F0E5, $07:FB35), `#$86` ($00:A4B8), or a bank byte from these records:
  - $86:98C5 and $86:9AB4 (`stage_banks.md`);
  - $86:A1D5, which holds only $AB and $AC (all 12 records walked here);
  - the bank $05 sprite frames (`stage_banks.md`).

  None of these is $9A-$AA.
- 8-bit immediates `#$9A`-`#$AA` in traced code of banks $00-$08: 51 sites. All are constants:
  - **H-IRQ timer** (`STA $4207`): $00:8430, $00:84CE.
  - **Palette set number** in Y for `palette_load_set` ($02:8011): $00:960A, $00:9E3D, $00:C675, $08:BD90.
  - **Sound number** for `apu_queue_sound_long`: $07:95EC, $08:C657.
  - **Stream numbers**: $00:A6EB (`#$9D` to $98), and $08:A7AD (`#$9E` to +$10, the stream number `object_queue_sprite_tiles` reads; $08:A7B5 then reads $7F:839E).
  - **Animation number** at +$16 for $04:8F07 (as in `stage_banks.md`): $00:A968, $00:AB5F, $01:95BD (`STX`), $02:FB09, $03:8C74, $03:F28C, $08:801A, $08:82DA, $08:834E, $08:B47C, $08:BDDB, $08:D86E, $08:EB62, $08:EB8D.
  - **Halves of bank $05 sprite set addresses** at +$31/+$32: $01:8EB9, $01:8EEC, $01:8F40, $03:8C6C. These are already `data_pointer_halves`.
  - **Low bytes of hitbox addresses** at +$20 (with +$21 = $CD or $D5, in bank $06): $02:D978, $08:B6B4, $08:BE10.
  - **Window settings**: `$2125` and its shadow $C8 at $00:C1FD and $07:F628; HDMA line counts at $0B22, $0B25 and $0B28 at $08:8D2F.
  - **RAM fills and counters**: `#$AA` into $0900-$0905 and $0742 ($00:D7F2, $00:D7FD, $00:DA34, $00:DA64); $7E:FFC9 at $00:EC78 and $00:EC81.
  - **Other single-byte fields**, none of which a long read takes as a bank: $0BCF ($00:9DC5); $CA ($01:9163, $03:F583, $08:9C7B); $CD ($03:F596); $0C48, $0C68 and $0C88 ($01:95C1); object +$08 ($00:C91E), +$8B ($01:8AD0), +$03 ($02:FF75), +$1A ($08:CFF7) and +$1C ($08:A6E2, a word with +$1D = $0A).

  The brief expected 31 sites. This scan counts every traced 8-bit `LDA`/`LDX`/`LDY`/`CMP`/`ADC` immediate, which gives 51. The brief does not say how it counted.
- 16-bit immediates with a high byte of $9A-$AA in banks $00-$08: 39 sites. All are 16-bit values, not bank bytes:
  - sprite set addresses in bank $05 stored to +$31 or to the player's $0BD9;
  - the hitbox address $A552 stored to +$20 or $0BC8;
  - HDMA window data words at $0B23-$0B32;
  - tile words stored to $7F:D001 and $7F:D101;
  - `MVN` sources in bank $86 ($00:C37F-$00:C3F4);
  - the DMA source $A400 in bank $7F ($00:CDDB, $00:CE0E);
  - `#$A600` to $1FAB ($00:BAAE), an addend read with `ADC $1FAB` at $00:B6D9, whose layer 1 value is $2000. At $00:BAB1 A is 16-bit, so `LDA $0B98 / STA $1FAD` and then `LDA $0B99 / STA $1FAE` put $0B99 in $1FAE and $0B9A in $1FAF, so $1FAF comes from $0B9A, not from the constant.
- Untyped 3-byte values: a scan of the untyped `db` runs of banks $00-$08 finds 1,968 windows with a middle byte of $80 or more and a third byte of $9A-$AA or $1A-$2A. Only one equals a stream start: $06:A23E-$06:A240 (`00 80 1A`). It is the second byte of the zero word that ends a record list in $86:A1D5 at $A23D, followed by the size word $1A80 of the next record at $A23F. It is not a pointer. The rest are constants for the same reason as in `stage_banks.md`: no reader above can take a bank byte from them.

## Shift verdicts

`python -m tools.shift_build --at <first stream start> --out <scratch>` was run for each bank. The builds were written to the scratchpad, not `build/`.

| Bank | Result | Verdict |
| --- | --- | --- |
| $2A | built at $2A:82BC | shiftable directly. The removed byte is the last $FF at $2A:FFFF. $2A:82BC-$2A:F908 moves one later, the 14 headers gfx_9b-gfx_a8 grow by one, nothing else changes besides the header checksum, and all 169 streams decompress to the same bytes. sha1 eee4c2951de48eaa675a6d1ab23322ddd3ddf4ba |
| $1A-$29 | refused: no free byte, and the last bytes are not an upload payload | shiftable only by a cascade chain (Task 7). Each of these banks ends with the `_a` part of a crossing stream, and the decompressor crosses banks at any byte, so one byte can move into the next bank all the way to the $FF padding in $2A |

The tool also accepts `--at '$2A:8000'`, the start of the asset `gfx_9a_b`, and writes a ROM (sha1 0a5199c8d54c8b5276cf68b044d0cb41719b79db). That ROM is wrong: the `$00` lands inside stream $9A, which then decompresses to different bytes. The only good insert point in $2A is $2A:82BC.
