# Shift blockers

`python -m tools.shift_build --at '$BB:AAAA'` builds a ROM with one extra byte (a `nop` before an instruction, a `$00` before data) and one free byte removed, so everything between the two sits one byte later. This page says which banks can take that byte, how each is proved, and the rules the tool follows. The code is `tools/shift_build.py`, the insert check is `mark_checker` in `tools/emit.py`, and the proofs are in `tests/test_shift_build.py`.

A bank is blocked when something holds an address inside it as a plain number. Nothing blocks any bank now; the banks that cannot shift have no free byte.

## Status per bank

| Bank | Status | Insert the proof uses | What grows by one |
| --- | --- | --- | --- |
| $00 | shiftable | `nop` at $00:8000 | operands, table words, the reset vector, 2 `code_pointer_halves` pairs |
| $01 | shiftable | `nop` at $01:8000 | operands and table words ([data_tables.md](data_tables.md)) |
| $02, $03, $07, $08 | shiftable | `nop` at $BB:8000 | operands and table words |
| $04 | shiftable | `nop` at $04:8000 | operands, table words, 131 data table words |
| $05 | shiftable outside its sprite sets and palette cycle records | `$00` at $05:8000 | 36 operands, 600 data table words, 2 `data_pointer_pairs`, 6 `data_pointer_halves` pairs ([bank_05.md](bank_05.md)) |
| $06 | shiftable | `nop` at $06:E3A0 | 163 operands, 238 data table words ([bank_06.md](bank_06.md)) |
| $06 | shiftable | `$00` at $06:8000 | 1,240 operands, 792 data table words, 30 `data_pointer_halves` pairs |
| $09 | shiftable: the table and chains 00 and 01 | `$00` at $09:8000 (`spc_upload_table`) | 2 upload table offsets, the 2 `apu_upload` long operands |
| $0A | shiftable by cascade into $0B | `$00` at $0A:B185 (head of chain 10) | 53 upload table offsets |
| $0B | shiftable | `$00` at $0B:8467 (head of chain 1b) | 42 upload table offsets |
| $0C | shiftable | `$00` at $0C:8229 (head of chain 46) | 2 upload table offsets |
| $0D-$11 | shiftable; an insert inside a metasprite frame is refused | `$00` at $BB:8000 | long data table words: $0D 840 and 2 operands, $0E 763, $0F 733, $10 703, $11 574 ([sprite_banks.md](sprite_banks.md)) |
| $12 | shiftable before the screens | `$00` at $12:8000 | 74 long data table words ([stage_banks.md](stage_banks.md)) |
| $13, $14 | not shiftable: no free byte | | |
| $15-$19 | shiftable | `$00` at $BB:8000 | long data table words: $15 78, $16 61, $17 13, $18 38, $19 31 |
| $1A-$29 | shiftable by a cascade chain down to $2A | `$00` at $1A:8000, or at the first stream start of the bank | long record pointers: $1A 169 down to $29 23 ([graphics_banks.md](graphics_banks.md), "Shift proofs") |
| $2A | shiftable | `$00` at $2A:82BC (the first stream start) | the 14 headers gfx_9b-gfx_a8 |
| $2B | an insert after the first data moves the data before it one byte earlier; an insert at the first data ($2B:AAE0) is refused | | |
| $2C | shiftable | `$00` at $2C:8000 | 29 long record pointers |
| $2D | shiftable | `$00` at $2D:8000 | sprite set frame entries and DMA record words |
| $2E | not shiftable: no free byte | | |
| $2F | shiftable at $2F:8000 and at any animation structure start | `$00` at $2F:A000 | 176 long data table words, 2 operands, 1 long record pointer |

`shift_build --all` puts one byte in every bank that has room, in one ROM. Its 27 inserts are $BB:8000 for $00-$09, $0D-$12, $15-$1A, $2C, $2D and $2F, plus $0A:B185 and $0C:8229. The $0A insert covers $0B and the $1A insert covers $1B-$2A through their cascades. That ROM plays the test movies the same as the original ([rom_facts.md](rom_facts.md), "Playing a shifted ROM").

## Method

For each bank:

1. Code addresses. A 16-bit value can only become a code address through an indirect jump, a push followed by `RTS`/`RTL`, or a stored task address. The traced code has no `JMP (abs)`, no `JML [abs]`, no `PER`, no stack writes with `n,S` (the one `ADC $01,S` at $00:BA42 only reads), and no straight-line block that pushes more than it pulls before an `RTS`/`RTL`. All 673 indirect jumps are `JMP`/`JSR (abs,X)`; 672 read typed tables in ROM in their own bank, and the last is the scheduler's `JMP ($32,X)` at $00:80E6, which only starts bank $00 tasks. There is no jump or call into RAM. So code addresses outside typed tables can only matter in bank $00 (task addresses), and the 16-bit immediates in banks $02-$08 that equal an instruction start are not code pointers. They are object field values (hitbox pointers to +$20, speeds to +$1A/+$1C, animation pointers to +$31), compare constants and `MVN`/`MVP` addresses.
2. Data reads into the bank. Every data bank value the tracer sees is one of $86, $85, $84, $80, $00, $7E, $7F, $8D or $AF, plus the stage bank $92-$99 loaded from $1FAF. No instruction runs with the data bank set to $02, $03, $07 or $08 (or their $80 mirrors). No long read, no `[dp]` pointer bank and no `MVN`/`MVP` source names those banks. DMA source banks written by code are $7E, $7F, $85, $86 and $89, or come from RAM and bank $06 tables.
3. Pointer tables in `db`. Because of point 1, a table of code addresses outside the typed tables cannot be executed, so only data pointer tables matter, and only in banks whose data is read: $04, $05 and $06. A byte scan for runs of words equal to instruction starts finds thousands of hits, almost all in graphics and in bank $06 number tables; it cannot tell tables from chance, so the reader analysis decides.
4. Tamper checks. Seven checks compare code bytes: $01:9438, $01:960C, $01:995A (bank $01, and $00:9E5F), $04:8FCD, $04:9F9C, $04:A3C4 (bank $04) and the mirror checks $01:8247, $04:9FC0, $04:A418 (bank $00 against bank $40). All operands are labels, and every compared byte is an opcode or a RAM address, not a ROM address. They give the same result in every shifted build.
5. Build with `tools.shift_build` and compare with the ROM. A byte that changed must be an operand or table word that grew by exactly one and points at the moved part of the bank, or a header checksum byte.

### The strict classifier

`_classify` in `tests/test_shift_build.py` does step 5. It sorts every changed byte into a typed or labelled reference (operand, table word, data table word, long data table word, long record pointer, upload table offset, vector, `code_pointer_halves` or `data_pointer_halves` pair, `data_pointer_pairs` pair) and reports:

- grown: references that point into the moved range and grew by exactly one (for a halves pair, the combined address);
- bad: references that changed in any other way;
- unexplained: changed bytes that belong to no reference;
- missed: references into the moved range that did not grow.

"Inside the moved range" is judged by file offset, so a range over two banks works. The classifier only judges typed or labelled references. It cannot see a pointer nobody typed, so banks $05 and $06 also have an untyped word scan ([bank_05.md](bank_05.md), [bank_06.md](bank_06.md)), and the logged play of the all-bank ROM covers the rest.

### Proofs

| Test | Banks | Pins |
| --- | --- | --- |
| `test_real_rom_shift_each_bank` | $00-$05, $07-$09, $0B, $0C | 0 bad, 0 unexplained, 0 missed; $00: 2 halves; $04: 131 data table words; $05: the counts above; $09: 2 upload offsets |
| `test_real_rom_shift_bank_six`, `test_real_rom_shift_bank_six_at_its_start` | $06 | the counts above |
| `test_real_rom_shift_bank_0a_cascades_into_0b` | $0A | 53 upload offsets, the byte at $0B:8000 |
| `test_real_rom_shift_each_stage_bank` | $12, $15-$19 | the long data table word counts |
| `test_real_rom_bank_12_end_zeros_are_not_padding` | $12 | the 49 `$00` bytes at $12:FFCF-$12:FFFF, the end of `stage_1b_layer2_screens`, do not change |
| `test_real_rom_stage_bank_without_free_space_is_refused` | $13, $14 | no free byte |
| `test_real_rom_shift_each_graphics_bank` | $0D-$11, $1A-$2A, $2C, $2F | the counts per bank; a normal run builds $0D, $29, $2A and $2F, and `MMX_SHIFT_ALL=1` builds all 24 |
| `test_real_rom_bank_1a_cascade_moves_one_byte_into_every_bank_to_2a`, `test_real_rom_bank_29_cascade_moves_one_byte_into_bank_2a` | $1A-$2A | one byte enters each bank start, the last $FF at $2A:FFFF goes, $2B onward is unchanged |
| `test_real_rom_sprite_bank_frames_keep_their_bank` | $0D | every list word keeps its bank byte |
| `test_real_rom_bank_2b_insert_moves_the_tiles_before_it`, `test_real_rom_bank_2b_has_no_usable_free_byte` | $2B | the leading-run rule |
| `test_real_rom_bank_2e_has_no_free_byte` | $2E | the refusal |

Word counts measured when the code banks were first proved (not pinned by a test): $00 2,071 (1,480 operands, 588 table words, 1 vector, 2 halves), $01 1,136, $02 3,295, $03 1,297, $04 3,992, $07 1,103, $08 1,025.

## Tool rules

### Where the insert may go

`mark_checker` refuses an insert inside an instruction, a table or table entry, an asset, an SPC upload chain or the SPC driver, and a metasprite frame in $0D-$11 (a frame start, a list start and the padding after the last frame are accepted). It refuses the first byte of an `<X>_b` asset part at a bank start when `<X>_a` exists (`inside bank-crossing asset <X>`): that byte is the middle of a stream that began in the bank before. A `_b` part in the middle of a bank takes an insert.

`shift_build` refuses an insert after the base of an `offset_tables` entry and up to its end, unless the table has a `form` and the insert is at a record start that the walk in `tools/offset_words.py` marks safe. An insert at the base or after the end is allowed. The check runs on the insert point and on the trimmed byte, in every bank of a cascade (`tail_table_refusal`). `--force` skips these refusals.

### Which byte is removed

`shift_lines` tries, in order:

1. End padding: the last byte of a run of 16 or more equal $FF or $00 bytes at the end of the bank.
2. Tail padding (bank $00): one byte of the $FF run that ends just before the first label of the bank tail (`nmi_vector_stub`, $00:FFA4). The run must be 16 bytes or more, all $FF, and after the insert; the tail must hold no such run of its own.
3. Chain filler (data inserts in sound banks): the last `$FF` between a chain end header and the next chain head. Chains after that filler stay put.
4. Start padding: one byte of a run of 16 or more $FF bytes at the start of the bank, when some data sits between the run and the insert. That data moves one byte earlier, not later.

The trim refuses a byte inside an asset, a DMA record range (`dma_record_ranges`, which covers the source of every typed DMA record) or a `REFUSED_RANGES` entry. That is why bank $2E, whose last 18 `$00` bytes are tile data, has no free byte.

If no byte is found for a `nop`, the build fails. For a data insert the tool tries a cascade.

### Refused banks

`refused_banks` refuses a bank, without `--force`, when:

- a yield-dependent reference into it is unverified or contradicted ([data_tables.md](data_tables.md), "Data bank trace");
- it is B = db & $7F for a traced value db at a resume pc that yield-dependent references read after, and B is not $06;
- it is listed in `UNTYPED_POINTER_BANKS` or the insert is in a `REFUSED_RANGES` entry. Both are empty now.

All 765 yield-dependent references point into bank $06 and all are verified, so no bank is refused.

### Bank $0A cascade

`apu_upload` reads every header and payload byte with `lda [$10],y` / `iny` / `bpl`, and when Y overflows it does `ldy #0` / `inc $12` ($00:871B-$00:877F). A chain is a byte stream that crosses a bank anywhere, headers included. So a sound bank whose last bytes are a payload that already crosses into the next bank can push one more byte across. The graphics decompressor also moves to the next bank on any wrap of Y, so a compressed stream may cross at any byte too.

The rule: when `shift_lines` finds no free byte for a data insert, `crossing_asset` checks that the bank's last line is `incbin "../assets/<X>_a.bin"`, the next bank's first line after `org` (and its labels) is `incbin "../assets/<X>_b.bin"`, and `<X>` is a piece of a non-driver block in `config/spc.yaml` or both parts are assets of kind `gfx_compressed`. Then `cascade_chain` adds the `$00` byte to the first bank with no trim and walks on. Each next bank takes the last byte of the `_a` part before it, and the first one with a free byte (end padding, else a chain filler) gives up that byte. A bank with no free byte whose own last bytes are another crossing asset passes the byte on. Nothing past the trimmed bank changes. Every bank in the chain is written to the temporary build, so their incbins read the overridden parts. The assets are overridden only in that copy: each `<X>_a` loses its last byte and each `<X>_b` gains it in front. `assets/` is never written.

Refusals:

- `bank $BB has no free byte and its last bytes are not a bank-crossing asset that crosses into bank $CC`, for the first bank;
- `cascade from bank $BB stops at bank $CC: its last bytes are not a bank-crossing asset`, for a later bank with no free byte that ends in anything else;
- `cascade from bank $BB found no free byte by bank $CC`, when bank $CC is the last bank of the ROM;
- `cascade from bank $BB would leave <X>_a empty`;
- unless `--force`, any bank in the chain that `shift_build` refuses, whose start is inside an offset table, or whose trimmed byte is under an offset table.

For $0A the insert is $0A:B185. Bank $0A's only `$FF` filler is the byte at $0A:B184, directly before that head, and its last chain (1a) crosses into bank $0B. Every byte from $0A:B185 to $0A:FFFE moves one later, the last byte of the crossing piece (`spc_music_1a_loop_0e27_a`, $0A:FF80-$0A:FFFF) becomes $0B:8000, and $0B removes its filler at $0B:FB71, so chains 1b-44 move one later and chain 45 stays put. The crossing block's length is `end-start-$8000*(bank difference)`, and both labels move by one, so it keeps its value. No head crosses a bank, so no bank byte changes. The 53 upload table offsets that grow are chains 10 to 44, all in $09:8030-$09:80CC.

The same move is unsound for the stage banks. Their structures are read with `[dp],y` and data-bank-relative addressing inside one bank, and $13:FFFF+1 is $14:0000, which is not ROM. So the cascade only accepts an asset that already crosses and whose reader follows it into the next bank.

## Free space

| Bank | First instruction | Trailing padding | Notes |
| --- | --- | --- | --- |
| $00 | $00:8000 | none at the bank end | 983 bytes of $FF at $00:FBCD-$00:FFA3, before the vector stubs at $00:FFA4 and the header at $00:FFB0 |
| $02 | $02:8000 | 86 | |
| $03 | $03:8000 | 145 | |
| $04 | $04:8000 | 3,772 | |
| $05 | none | 96 | no code |
| $06 | $06:E3A0 | 1,468 | 74 bytes of code, the rest data |
| $07 | $07:8000 (`password_digits_update_all`) | 299 | |
| $08 | $08:8000 (`enemy_shot_rangda_bangda`) | 4,953 | |

## Notes per bank

### Bank $00

- `fade_in_task_start` ($00:89BD) and `fade_out_task_start` ($00:89CF) build the task address in two 8-bit halves: `LDA #$89`, `XBA`, `LDA #$C9` (or `#$DB`), then jump to `task_create`. The halves at $00:89C1/$00:89C4 and $00:89D3/$00:89D6 are typed with `code_pointer_halves` (hi site, lo site, bank, m8, x8), which seeds the target as an entry and emits `lda.b #(label>>8)&$FF` and `lda.b #label&$FF`.
- The other six task addresses are `code_pointers` hints at $00:807F, $00:B081, $00:B248, $00:B380, $00:B426 and $00:E9FC.
- The vectors are `dw` labels, the object type tables and their stubs are labels, and the mirror checks are `reset|$400000` and `code_00804E|$400000`.
- Untraced fragments ($00:87E8-$00:8821, $00:8B19-$00:8B8F, $00:CF28-$00:D1EC, $00:E2CB-$00:E3A7 and 13 shorter ones) hold raw addresses, but nothing reaches them.
- The header, the vector stubs and everything from $00:FFA4 on do not move.

### Banks $02, $03, $07 and $08

These banks hold only code, their own jump tables, short unreached fragments and $FF padding. Nothing reads them as data, and all references to them are labels.

The immediates that equal an instruction start (159 in $02, 142 in $03, 134 in $07, 81 in $08) are object field values, compare constants and block-move addresses, read with data bank $86 or $85 if at all. The unreached fragments ($02:B867, $02:C64F, $02:E206, $02:EC93-$02:ECD3 with its own jump table, $02:ED83, $02:FCED, $02:FD92, and five of 1-4 bytes; $03:883D, $03:9D8E, $03:D12D, $03:E998; $07:A789, $07:B1AD, $07:BF06, $07:EA9F, and two of 4 bytes; $08:DDFD) contain raw `JSR`/`JMP` targets, but nothing names their start: the few equal words in the same bank are parts of other instructions or sit inside another fragment, and no table end runs into them.

### Bank $04

Code runs from $04:8000 to $04:B8AB and data from $04:B8AC to $04:F143.

- $04:833D-$04:8EE9 (2,989 bytes) is unreached code. It sets up the object at $1E08 from the camera position, sets the BG mode, waits for the frame flag $0B9D and jumps through its own table at $04:83C5, but no `JSL`, `JML` or table in the ROM reaches it. Its raw addresses are harmless while it stays unreached. The seven shorter untraced fragments ($04:9144, $04:915A, $04:91AD, $04:A10D, $04:A659, $04:AAF6, $04:ADDD) are the same.
- `tile_patch_apply` ($04:8000) and `tile_patch_apply_at` ($04:8011), called by object handlers in banks $01-$04, pick a record with `tile_patch_stage_offsets` ($04:B8AC, 13 offsets, one per stage in $1F7A) and the pointer table that follows it at $04:B8B9 (96 words, read as `tile_patch_stage_offsets+offset` with data bank $84). The pointers lead into $04:B979-$04:C88F. Offsets inside a record are relative to the record. The records seem to describe blocks of tiles written into the level map at $7E:2000 and queued for VRAM.
- `text_box_task` loads its message from `text_message_pointers` ($04:C890, 35 words, index $1F32) and reads it with `text_box_read_byte` ($00:E97E, data bank $84). The pointers lead into $04:C8D6 onwards. The reader only moves forward from the pointer.
- Both tables are `data_tables` hints ([data_tables.md](data_tables.md), "Typed tables"): 96 + 35 = 131 words.

### Banks $05 and $06

[bank_05.md](bank_05.md) and [bank_06.md](bank_06.md) list every reference into these banks, the hints that type them, and the untyped word scans. Both have structures that hold offsets, not addresses (`offset_tables`): the sprite sets and palette cycle records in $05, and five structures in $06, `weapon_palette_offsets` among them.

What points into $05: the DMA sources in `tilemap_patch_upload`, the sprite set addresses that `object_queue_sprite_tiles` reads from +$31 (immediates, halves and `sprite_sets_by_param`), `palette_cycle_table`, `stage_object_list_table`, and the pointers inside the palette records. What points into the part of $06 from $06:E3A0 up: `camera_region_table` and its lists, `gfx_list_table`, and operands.

Bank $06 is where the game's data bank $86 points, so its proof also needs the data bank of every read. The tracer cannot prove the bank after a task yield or in the graphics tasks; the logged facts do ([rom_facts.md](rom_facts.md)). The one resume with another bank is $00:B58F, after the yield at $00:B58C with the stage bank ($95, $98 and $99 were logged), and no yield-dependent reference reads after it.

### Sound banks $09-$0C

These banks hold sound data only: the upload table, the driver, BRR samples, music streams and sample sets, each in an upload chain ([sound.md](sound.md)). Nothing in code points into them except through `spc_upload_table`, which is typed.

- Bank $09 has no padding: the first part of the common samples fills it to $09:FFFF. The free byte is the `$FF` at $09:B64D, between the end header of chain 01 and the head of chain 02 at $09:B64E. An insert at $09:8000 moves the table, chain 00 (volume presets, SPC driver, end header) and chain 01 (sound effects, end header), that is $09:8000-$09:B64C. Chain 02 and the samples after it stay. Entry 2 of the table and the bank bytes of all entries are unchanged. No header length word grows, because both ends of each block move together.
- All of $0A, $0B and $0C start in the middle of a chain from the bank before: chain 02 (common samples) runs from $09:B64E to $0A:B180, chain 1a (music) from $0A:FF05 into $0B, and chain 45 (sample set 45) from $0B:FB72 into $0C. That data sits before the insert point, so it does not move.
- The insert goes before the first chain head in the bank, the address an `spc_upload_table` entry points at.

| Bank | Insert | Removed filler | Chains that move |
| --- | --- | --- | --- |
| $0A | $0A:B185, head of chain 10 | $0B:FB71, before chain 45, by cascade | 10 to 44 |
| $0B | $0B:8467, head of chain 1b | $0B:FB71, before chain 45 | 1b to 44 |
| $0C | $0C:8229, head of chain 46 | before chain 48 at $0C:86C4 | 46 and 47 |

Assumption: the byte after a length-0 header is never read (`apu_upload` returns after the four header bytes). The `$FF` fillers are not referenced by the table.

### Stage banks $12-$19

The nine long pointer tables at $06:8D24-$06:910A (333 words) are the only references into banks $12-$19. They are typed with `long_data_tables`, and each structure is an asset. [stage_banks.md](stage_banks.md) has the proof, the bank map and the check of every other kind of reference.

- $12: the removed byte is the last $FF before the first screens asset, at $12:8FFF, so the layouts move and the screens from $12:9000 stay.
- $15-$19: the removed byte is the last byte of the end $FF run, which [stage_banks.md](stage_banks.md) proves is padding.
- $13 and $14 are full of screens. The cascade does not apply: screen tables are read with `LDA [$18],Y`, and a table pushed past $FFFF would continue at $xx:0000 of the next bank, which is not ROM.

### Compressed graphics banks $1A-$2A

The 169 long pointers in the header table at $86:F6F7 are the only references into banks $1A-$2A. They are one `record_pointers` run with `long: true`, and each stream, or each half of a stream that crosses a bank, is an asset ([graphics_banks.md](graphics_banks.md)).

- $1A-$29 each end with the `_a` part of a stream that crosses into the next bank, so one byte moves per bank down to the 1,783 bytes of $FF padding at the end of $2A. An insert at $1A:8000 moves one byte into the start of every bank from $1B to $2A and drops the last $FF at $2A:FFFF; all 169 header pointers grow.
- $2A: an insert at $2A:82BC moves $2A:82BC-$2A:F908 and drops the last $FF at $2A:FFFF. An insert at $2A:8000, the start of `gfx_9a_b`, is refused (`inside bank-crossing asset gfx_9a`).
- All 169 streams decompress to the same bytes in the shifted builds.

### Sprite and tile banks $0D-$11 and $2B-$2F

The metasprite table at $8D:8000, its 176 lists and the animation table at $AF:A000 are `long_data_tables`; the frames stay `db` with a label each. The DMA records that name $2B-$2F (`$86:98C5` lists, `$86:9AB4`, `stage_vram_upload_offsets`) are 27 `record_pointers` runs with `long: true`, and the bank $05 sprite set frame entries with a ROM bank are typed the same way. [sprite_banks.md](sprite_banks.md) and [graphics_banks.md](graphics_banks.md) have the proofs.

- $0D-$11: only typed words change; every frame reads the same through the shifted tables.
- $2B: the free bytes are the $FF run at the start ($2B:8000-$2B:AADF) and the data runs to $2B:FFFF. An insert after the first data drops one $FF of that run, and the data between $2B:AAE0 and the insert moves one byte earlier. An insert at $2B:AAE0 would move nothing and is refused.
- $2C: the last $FF at $2C:FFFF goes, and only the 29 DMA record words change.
- $2D and $2F below $2F:A000: the sprite set frame entries name tiles here (in $2F, $2F:8400-$2F:9FFF). Their source word gets `$7F:8000` + 2 × (+$10) added at run time; the log shows the added value is 0 for every entry the game loads ([rom_facts.md](rom_facts.md), "Sprite frames loaded from ROM"), so the entries are typed and the banks shift.
- $2E: full. Its 18 trailing `$00` bytes are tile data, not padding.
- $2F from $2F:A000: an insert inside an animation structure is refused through 158 `offset_tables` entries, except at a record start.
