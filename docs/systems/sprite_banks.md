# Sprite banks $0D-$11 and the animation table in $2F

Banks $0D-$11 hold the metasprites: `metasprite_table` (176 long pointers), 176 lists of long pointers, and 3,143 frames, read by the sprite builder `oam_draw_object` in bank $00. Bank $2F holds `sprite_anim_table` at $AF:A000 and 158 animation structures after it, read by `object_anim_start` and `object_anim_advance` in bank $04. The tile banks $2B-$2F and their DMA records are in [graphics_banks.md](graphics_banks.md).

## What +$16 and +$17 mean

Every object has a sprite number at +$16 and a frame number at +$17.

- `object_anim_start` ($04:8F07) uses +$16 to pick an animation from `sprite_anim_table`. Each animation step writes a frame number with bit 7 set to +$17.
- The sprite builder uses +$16 to pick a list from `metasprite_table`, and +$17 & $7F to pick a frame from that list.
- `object_queue_sprite_tiles` ($04:8FCA) uses +$17 & $7F to pick a frame of the object's bank $05 sprite set, which says which tiles to copy by DMA ([bank_05.md](bank_05.md)). It runs only when bit 7 of +$17 is set, and clears it.

## Metasprite table

`metasprite_table` ($0D:8000): 176 entries of 3 bytes. The hint is `{table: "$0D:8000", count: 176}` under `long_data_tables`, and the entries are emitted `dl metasprite_list_NN|$800000`.

The reader is the sprite builder. `$00:D57E` pushes `#$8D` as the data bank. For each drawn object, `oam_draw_object` ($00:D6A7) does:

1. `LDA $16,X` / `AND #$FF`, times 3, into X. `LDA $8D8000,X` / `STA $1C` and `LDA $8D8002,X` / `STA $1E` ($00:D6E2, $00:D6E8) load the list pointer. These two reads are emitted as `metasprite_table` and `metasprite_table+2`.
2. `LDA $17,X` / `AND #$7F`, times 3, into Y. `LDA [$1C],Y` twice ($00:D6FB, $00:D700) loads the frame pointer into $18-$1A.
3. Reads the frame with `[$18],Y` (see "Frames").

### The count is 176

- The first entry is $8D:8210, which is $8000 + 3 × 176. The table ends right where the first list starts.
- The 176 entries are distinct and in rising order, and each one starts a list.
- `sprite_anim_table` at $AF:A000 has the same shape: its first entry is $AF:A210 = $A000 + 3 × 176. Both tables are indexed by the same +$16.
- Of the 181 traced `LDA #imm` / `STA $16` (or `LDX`/`STX`, `LDY`/`STY`) pairs in banks $00-$08, the largest value is $AD, except for `LDA #$FF` / `STA $16` at $02:AFF4. That handler counts +$16 down with `DEC $16` at $02:AFF9. Other handlers do the same ($02:B008 stores `#$14` and counts down at $02:B014), so in some handlers +$16 is a timer, not a sprite number. 19 more stores to $16 do not follow an immediate load (they take a table value, a RAM value or a sum, or follow a branch target). They are not bounded.

So the count rests on the table shape, as for the other long tables. The bounded stores all stay below 176.

## Lists

The 176 lists fill $8D:8210-$8D:AA56 with 3,437 long words. Each list is one `long_data_tables` entry named `metasprite_list_NN` (NN is the sprite number in hex, 00-af). Its count is the distance to the next list start divided by 3. The last list, `metasprite_list_af`, runs to $8D:AA56, the byte before the first frame. Lists hold 1 to 93 entries. Every list word is a pointer with bank $8D-$91.

## Frames

A frame is a piece count n, then n pieces of 4 bytes, so it is 1 + 4n bytes long. n is 1 to 49. The pieces, as read by $00:D711-$00:D7CD:

| Byte | Use |
| --- | --- |
| +1 | X offset, signed. If +$11 bit 6 (horizontal flip) is set, it is negated and moved by 8 or 16 for the piece size |
| +2 | Y offset, signed |
| +3 | tile number, added to the object's tile base |
| +4 | attributes: bit 5 picks the large sprite size; bits 7, 6 and 3-1 (flips and palette) are kept, bits 0-5 of +$11 are ORed in, and +$11 bit 6 flips |

The builder steps $18 by 4 with a 16-bit `INY`, so a frame must not cross a bank. None does.

- 3,143 distinct frames run from $8D:AA57 to the end of each bank's data. $8D holds 603, $8E 672, $8F 644, $90 671 and $91 553.
- Frames sit in the order in which the lists first name them, with no gap: each frame starts where the one before it ends. 171 frames are named by more than one list word.
- Every frame start is the target of a list word, so each one gets a label (`data_0DAA57` and so on) from the typed lists. Frames stay `db`. They are not assets, because a list word points at each one and an asset may not hold a label inside it.

### Bank-end gaps

Each of banks $0D-$10 ends with a run of $FF. The next frame in order did not fit in what was left, so it starts the next bank:

| Bank | Last frame | Free bytes ($FF) | Next frame | Its size |
| --- | --- | --- | --- | --- |
| $0D | $8D:FF89 | 54 ($0D:FFCA-$0D:FFFF) | $8E:8000 | 65 |
| $0E | $8E:FF73 | 32 ($0E:FFE0-$0E:FFFF) | $8F:8000 | 133 |
| $0F | $8F:FFD3 | 28 ($0F:FFE4-$0F:FFFF) | $90:8000 | 29 |
| $10 | $90:FFC6 | 29 ($10:FFE3-$10:FFFF) | $91:8000 | 69 |
| $11 | $91:EF18 | 4,263 ($11:EF59-$11:FFFF) | none | |

## Animation table

`sprite_anim_table` ($2F:A000): 176 entries of 3 bytes, all in bank $AF. The hint is `{table: "$2F:A000", count: 176}` under `long_data_tables`. The reads `LDA $AFA000,X` ($04:8F1C) and `LDA $AFA002,X` ($04:8F24) are emitted as `sprite_anim_table` and `sprite_anim_table+2`. The bank byte read at $04:8F24 is pushed and pulled as the data bank, so the structures are read with DB $AF. `object_anim_advance` ($04:8EEA) sets DB $AF with `LDA #$AF` / `PHA` / `PLB`.

The 176 entries point at 157 distinct structures. Seven structures are shared: $AF:A210 and $AF:CF96 and $AF:D153 by 5 entries each, $AF:B115 by 4, $AF:D20B by 3, and $AF:C2CE and $AF:E342 by 2.

### Structure format

A structure starts with a table of 16-bit offsets from the structure's own start, one per animation. `object_anim_start` takes the animation number in A, doubles it, and reads `LDA ($14),Y` / `ADC $14` to find the first step.

A step is 3 bytes:

| Byte | Use |
| --- | --- |
| +0 | frame time, stored to $13 |
| +1 | stored to $0F; bit 7 set means a jump word follows this step |
| +2 | frame number, stored to +$17 with bit 7 set |

`object_anim_advance` counts $13 down. At 0 it moves $14 on by 3. If bit 7 of the old step's +1 byte was set, $14 now points at a 16-bit word, and `ADC ($14)` adds it to its own address. All the words found point back inside their own structure, so every animation loops.

### Walking the structures

For each structure, the walk reads offsets until it reaches the lowest target. From each target it follows steps until one has bit 7 in its +1 byte, then counts 2 more bytes for the jump word. A structure ends at the furthest byte reached.

- 156 of the 157 referenced structures end exactly where the next one starts.
- `$AF:AE30` ends at $AF:AEE2, and the next referenced structure starts at $AF:AF74. The 145 bytes between are one more structure at `$AF:AEE3`: 65 offsets ($0082 × 16, $0087 × 16, $008C × 16, $0082 × 16, $0087) and three one-step loops at $AF65, $AF6A and $AF6F. No table entry points at it.
- The last structure, `$AF:E96E`, ends at $AF:E990. That byte is $FF, the high byte of its last jump word $FFFD. So the padding after the structures is $2F:E991-$2F:FFFF (5,743 bytes), not $2F:E990.

So the structures tile $2F:A210-$2F:E990 with no gap. Each of the 158 is an `offset_tables` entry named `sprite_anim_XXXX` (XXXX is the start in hex). `shift_build` refuses an insert after a structure's start and up to its end. An insert at a structure start is allowed. The hints are not pointer hints, so they do not change any count.

## Other references into $0D-$11 and $2F:A000-$2F:FFFF

The 8-bit immediates `#$8C`-`#$91` and `#$AB`-`#$AF` in traced code are listed in [graphics_banks.md](graphics_banks.md) ("Other references into $2B-$2F"). Only two set a data bank: `LDA #$8D` / `PHA` at $00:D57E (the sprite builder) and `LDA #$AF` / `PHA` at $04:8EF2 (the animation advance). `LDA #$8D` / `STA $16` at $07:9906 stores sprite number $8D. It is not a bank.

- **Long operands:** only $00:D6E2, $00:D6E8, $04:8F1C and $04:8F24.
- **`[dp]` pointers:** `[$1C]` and `[$18]` in the sprite builder take their bank bytes from `metasprite_table` and the lists. No other `[dp]` base gets a bank byte of $8D-$91 or $0D-$11.
- **Data bank $8D:** under DB $8D the builder makes only long reads into ROM. Its absolute reads (`$1E50`, `$1E4D`) land in the WRAM mirror.
- **Untyped 3-byte values:** see [graphics_banks.md](graphics_banks.md).

## Shift verdicts

The method is in [shift_blockers.md](shift_blockers.md).

| Bank | Insert | Result |
| --- | --- | --- |
| $0D | `$0D:8000`, `$0D:8210`, `$0D:AA57` | built. The 176 table words and the list words into the moved part grow by one. The two operands at $00:D6E2/$00:D6E8 grow for the $8000 insert. The last $FF at $0D:FFFF goes. sha1 154d4500 ($8000), f148b533 ($8210), 39d1154a ($AA57) |
| $0E | `$0E:8000` | built. Only list words in $0D grow. sha1 76a69a74 |
| $0F | `$0F:8000` | built. sha1 e37ac94d |
| $10 | `$10:8000` | built. sha1 f10e6f62 |
| $11 | `$11:8000` | built. sha1 2a0a7b45 |
| $2F | `$2F:A000`, `$2F:A210` | built. The 176 table words, the two operands at $04:8F1C/$04:8F24 and the DMA record word for $AF:E000 grow. sha1 df32ee57 ($A000), 2e1bbcce ($A210). An insert below $2F:A000 moves the sprite tiles at $2F:8400-$2F:9FFF, which the untyped bank $05 sprite set entries name, so it is wrong ([graphics_banks.md](graphics_banks.md)) |

Each build is checked two ways:

- Every byte that differs from the ROM shifted by one is a header checksum byte or one of the typed pointers. Each such pointer grew by one if, and only if, its target moved.
- Read through the shifted tables, every metasprite frame, every animation structure and every DMA record source gives the same bytes as in the ROM.

`test_real_rom_shift_each_graphics_bank` proves $0D and $2F in every run, and the other sprite and tile banks when `MMX_SHIFT_ALL=1` is set, with the strict classifier. Exact counts of words that grew: $0D 2 operands and 840 long data table words, $0E 763, $0F 733, $10 703, $11 574, $2F 2 operands, 176 long data table words and 1 long record word; 0 bad, 0 unexplained, 0 missed. `test_real_rom_sprite_bank_frames_keep_their_bank` checks that no list word changes its bank byte in the $0D build.

`shift_build` refuses an insert inside a metasprite frame in $0D-$11 (`inside metasprite frame at <frame start>`). It accepts a frame start, a list start (a table start in $0D) and the end padding after the last frame of the bank. An insert at `$0D:AA58`, for example, would split a frame.

Bank $2F below $2F:A000 and bank $2D hold tiles named by the bank $05 sprite set entries. Those entries are typed, so both shift; bank $2E has no free byte ([graphics_banks.md](graphics_banks.md), "Shift verdicts for $2B-$2F").

Bank $2B is not in `GRAPHICS_BANKS`. Its free bytes are the $FF run at the start of the bank ($2B:8000-$2B:AADF), so an insert there moves data backward ([graphics_banks.md](graphics_banks.md), "Shift verdicts for $2B-$2F").

The all-bank ROM, which has an insert at $0D:8000 to $11:8000 and $2F:8000, plays the test movies the same as the original ([rom_facts.md](rom_facts.md), "Playing a shifted ROM").
