# Shift blockers in banks $00 to $19

## Status after Phase 2i Task 4

| Bank | Status | Build |
| --- | --- | --- |
| $00 | shiftable (two blockers fixed) | `build/shifted_00.sfc` |
| $01 | shiftable (booted by the user) | `build/shifted.sfc` |
| $02 | shiftable | `build/shifted_02.sfc` |
| $03 | shiftable | `build/shifted_03.sfc` |
| $04 | shiftable (blockers fixed) | `build/shifted_04.sfc` |
| $05 | shiftable outside its relative structures: every reference typed (Phase 2f Task 5, see `bank_05.md`), passes the strict check with a `$00` data byte at $05:8000; `shift_build` refuses an insert inside a sprite set or the palette cycle records | `build/shifted_05.sfc` |
| $06 | blocked: an insert at $06:E3A0 is proved among known references (157 operands and 238 data table words follow it, 0 bad, 0 unexplained, 0 missed), but 6 references wait for the Mesen trace ($00:B171, $00:B175, $00:B275, $00:B284, $00:B289, $00:B395) and the hitbox immediates and pointer tables are untyped; 767 yield-dependent refs | refused without `--force`; no ROM built, because it would be wrong at those 6 places |
| $07 | shiftable | `build/shifted_07.sfc` |
| $08 | shiftable | `build/shifted_08.sfc` |
| $09 | shiftable (chains 00 and 01 and the table, see "Bank $09") | `build/shifted_09.sfc` |
| $0A | shiftable by cascade into $0B (a `$00` byte before chain 10 at $0A:B185; see "Bank $0A cascade") | `build/shifted_0A.sfc` |
| $0B | shiftable (a `$00` byte before chain 1b at $0B:8467) | `build/shifted_0B.sfc` |
| $0C | shiftable (a `$00` byte before chain 46 at $0C:8229) | `build/shifted_0C.sfc` |
| $0D-$11 | shiftable: a `$00` byte at $xx:8000, the last $FF of the bank goes; the metasprite table and lists are typed (Phase 2i Task 4, `sprite_banks.md`); proved by `test_real_rom_shift_each_graphics_bank` (Task 8); an insert inside a frame is refused | `build/shifted_0D.sfc` to `build/shifted_11.sfc` |
| $12 | shiftable before the screens: a `$00` byte at $12:8000 moves the layouts, the last $FF of the gap at $12:8FFF goes (Phase 2h Task 5, `stage_banks.md`) | `build/shifted_12.sfc` |
| $13, $14 | not shiftable: no free byte, and a cascade would push a screen table across a bank, which `[$18],Y` cannot read | refused |
| $15-$19 | shiftable: a `$00` byte at $BB:8000, the last byte of the end $FF run goes (Phase 2h Task 5, `stage_banks.md`) | `build/shifted_15.sfc` to `build/shifted_19.sfc` |
| $1A-$29 | the tool shifts them by a cascade chain (Phase 2i Task 7): each bank ends with the `_a` part of a compressed graphics stream that crosses into the next bank, so one byte moves per bank down to the padding in $2A; proved by `test_real_rom_shift_each_graphics_bank` and `test_real_rom_bank_1a_cascade_moves_one_byte_into_every_bank_to_2a` (Task 8; `graphics_banks.md`) | `build/shifted_1A.sfc` to `build/shifted_29.sfc` |
| $2A | shiftable: a `$00` byte at $2A:82BC (the first stream start), the last $FF at $2A:FFFF goes, the 14 headers gfx_9b-gfx_a8 grow (Phase 2i Task 3, `graphics_banks.md`); an insert at $2A:8000, the start of `gfx_9a_b`, is refused (`inside bank-crossing asset gfx_9a`); proved by `test_real_rom_shift_each_graphics_bank` (Task 8) | `build/shifted_2A.sfc` |
| $2B | not shiftable by `shift_build`: every reference is typed, but the $FF run is at the start ($2B:8000-$2B:AADF) and the data runs to $2B:FFFF, so an insert at $2B:AAE0 is refused (`test_real_rom_bank_2b_has_no_usable_free_byte`) and one at $2B:8000 moves nothing (Phase 2i Task 4, `graphics_banks.md`); not in `GRAPHICS_BANKS` | refused |
| $2C | shiftable: a `$00` byte at $2C:8000, the last $FF at $2C:FFFF goes, 29 DMA record words grow | `build/shifted_2C.sfc` |
| $2D, $2E | blocked: the bank $05 sprite set frame entries name tiles here as a word plus a run-time buffer offset that is not proved to be 0; $2E also has no free byte. The whole bank is refused without `--force` (Task 8) | refused (before Task 8 they built, but wrong) |
| $2F | shiftable from $2F:A000 up, at an animation structure start; `$2F:8000`-`$2F:9FFF` is refused without `--force` because of the sprite set entries into $2F:8400-$2F:9FFF; proved at $2F:A000 (Task 8) | `build/shifted_2F.sfc` |

The test `test_real_rom_shift_each_bank` builds each shiftable bank with a `nop` at its first instruction, or a `$00` data byte where the site is data, and checks that every changed byte is an operand, table word, data table word, vector or `code_pointer_halves` immediate whose value grew by exactly one (for a halves pair the combined address), or a header checksum byte. Words that grew: $00 2,071 (1,480 operands, 588 table words, 1 vector, 2 halves), $01 1,136, $02 3,295, $03 1,297, $04 3,992 (including all 131 data table words), $07 1,103, $08 1,025. Nothing else differs from the ROM shifted by one byte.

Phase 2f Task 6 added $05, $0B and $0C to the same test, with the strict classifier and a data byte instead of a `nop`. Bank $05 moved 36 operands, 600 data table words and 2 data pointer pairs, plus the 6 sprite set half pairs typed in Phase 2h Task 5d. Bank $0B moved 42 upload table offsets and bank $0C 2 (see "Banks $0A, $0B and $0C"). Bank $06 is proved only among known references at $06:E3A0 (`test_real_rom_forced_shift_bank_six`, see `bank_06.md`); it still waits for the trace (6 references) and more typing. Banks $12-$19 are covered by the stage bank proof (see "Stage banks $12-$19"). Banks $0D-$11, $1A-$2A, $2C and $2F are proved by `test_real_rom_shift_each_graphics_bank` (Phase 2i Task 8; the suite builds $0D, $1A, $2A and $2F, and `MMX_SHIFT_ALL=1` builds all 24); $2B, $2D and $2E are refused (see "Sprite and tile banks").

What changed in the tools: `shift_build` trims the $FF run before a labelled tail (bank $00), `code_pointer_halves` types the two split task addresses, `data_tables` types the two bank $04 pointer tables, and `shift_build` refuses bank $06 (and any bank with yield-dependent refs) unless `--force`.

Research wave 7 (2026-12-13). Wave 5 showed that bank $01 can move by one byte (see `data_tables.md`), and the user booted that build. This page does the same check for bank $00 and banks $02-$08: what still holds an address in the bank as a plain number, so that a one-byte insertion at the bank's first instruction would break it.

## Method

For each bank:

1. Code addresses. A 16-bit value can only become a code address through an indirect jump, a push followed by `RTS`/`RTL`, or a stored task address. The traced code has no `JMP (abs)`, no `JML [abs]`, no `PER`, no stack writes with `n,S` (the one `ADC $01,S` at $00:BA42 only reads), and no straight-line block that pushes more than it pulls before an `RTS`/`RTL`. All 673 indirect jumps are `JMP`/`JSR (abs,X)`; 672 read typed tables in ROM in their own bank, and the last is the scheduler's `JMP ($32,X)` at $00:80E6, which only starts bank $00 tasks. There is no jump or call into RAM. So code addresses outside typed tables can only matter in bank $00 (task addresses), and the 16-bit immediates in banks $02-$08 that happen to equal an instruction start are not code pointers. They are object field values (hitbox pointers to +$20, speeds to +$1A/+$1C, animation pointers to +$31), compare constants and `MVN`/`MVP` addresses.
2. Data reads into the bank. Every data bank value the tracer sees is one of $86, $85, $84, $80, $00, $7E, $7F, $8D or $AF, plus the stage bank $92-$99 loaded from $1FAF. No instruction ever runs with the data bank set to $02, $03, $07 or $08 (or their $80 mirrors). No long read, no `[dp]` pointer bank and no `MVN`/`MVP` source names those banks. DMA source banks written by code are $7E, $7F, $85, $86 and $89, or come from RAM and bank $06 tables.
3. Pointer tables in `db`. Because of point 1, a table of code addresses outside the typed tables cannot be executed, so only data pointer tables matter, and only in banks whose data is read: bank $04 (and the data banks $05, $06). A byte scan for runs of words equal to instruction starts finds thousands of hits, almost all in graphics and in bank $06 number tables; it cannot tell tables from chance, so the reader analysis above is what decides.
4. Tamper checks. Seven checks compare code bytes: $01:9438, $01:960C, $01:995A (bank $01, and $00:9E5F), $04:8FCD, $04:9F9C, $04:A3C4 (bank $04) and the mirror checks $01:8247, $04:9FC0, $04:A418 (bank $00 against bank $40). All operands are labels, and every compared byte is an opcode or a RAM address, not a ROM address. Re-reading them in each shifted build gives the same result as the original for every bank.
5. `tools.shift_build` at each bank's first placed instruction, and a diff of the result against the ROM. A byte that changed must be an operand or table word that grew by exactly one and points at the moved part of the bank. The research run used a scratch copy of the steps for bank $00; the tool now does this itself.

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
| $08 | $08:8000 (`enemy_shot_type_26`) | 4,953 | |

## Diff of the shifted builds

Every changed byte in every build is an operand or table word that grew by one and points into the moved part of the bank, apart from the four header checksum bytes (and, for bank $00, the reset vector, which is a label). No build changed a byte that should have stayed. So the blockers below are bytes that should change but do not.

## Bank $00

Blockers (both fixed in Task 6):

- `fade_in_task_start` ($00:89BD) and `fade_out_task_start` ($00:89CF) build the task address in two 8-bit halves: `LDA #$89`, `XBA`, `LDA #$C9` (or `#$DB`), then jump to `task_create`. The halves at $00:89C1/$00:89C4 and $00:89D3/$00:89D6 stay numeric, so after a shift the tasks would start one byte early. Fixed: the `code_pointer_halves` hint (hi site, lo site, bank, m8, x8) seeds the target as an entry and emits `lda.b #(label>>8)&$FF` and `lda.b #label&$FF`. It replaces the `entries` hints for $00:89C9 and $00:89DB.
- `tools.shift_build` refuses bank $00 because it removes padding from the bank end, where the header and vectors are. Fixed: `shift_build` removes one byte from the $FF run that ends just before the first label of the bank tail (`nmi_vector_stub`, $00:FFA4), and refuses with a free space reason if that run is shorter than 16 bytes or not all $FF.

Already safe: the other six task addresses (`code_pointers` hints at $00:807F, $00:B081, $00:B248, $00:B380, $00:B426, $00:E9FC), the vectors (`dw` labels), the object type tables and their stubs, and the mirror checks (`reset|$400000`, `code_00804E|$400000`). Untraced fragments ($00:87E8-$00:8821, $00:8B19-$00:8B8F, $00:CF28-$00:D1EC, $00:E2CB-$00:E3A7 and 13 shorter ones) hold raw addresses but nothing reaches them.

Verdict: shiftable. `build/shifted_00.sfc`: the reset vector, the task address halves and every other reference move by one; $00:FFA4 onward does not move.

## Banks $02, $03, $07 and $08

These banks hold only code, their own jump tables, short unreached fragments and $FF padding. Nothing reads them as data, and all references to them are labels.

The immediates that equal an instruction start (159 in $02, 142 in $03, 134 in $07, 81 in $08) are object field values, compare constants and block-move addresses, read with data bank $86 or $85 if at all. The unreached fragments ($02:B867, $02:C64F, $02:E206, $02:EC93-$02:ECD3 with its own jump table, $02:ED83, $02:FCED, $02:FD92, and five of 1-4 bytes; $03:883D, $03:9D8E, $03:D12D, $03:E998; $07:A789, $07:B1AD, $07:BF06, $07:EA9F, and two of 4 bytes; $08:DDFD) contain raw `JSR`/`JMP` targets, but nothing names their start: the few equal words in the same bank are parts of other instructions or sit inside another fragment, and no table end runs into them.

Verdict: shiftable. `build/shifted_02.sfc`, `shifted_03.sfc`, `shifted_07.sfc` and `shifted_08.sfc`.

## Bank $04

Bank $04 is code from $04:8000 to $04:B8AB, with an untraced block at $04:833D-$04:8EE9 (2,989 bytes) and data from $04:B8AC to $04:F143.

- $04:833D-$04:8EE9 is code, not data. It sets up the object at $1E08 from the camera position, sets the BG mode, waits for the frame flag $0B9D and jumps through its own table at $04:83C5, but no `JSL`, `JML` or table in the ROM reaches it. Its raw addresses are harmless while it stays unreached. The seven shorter untraced fragments ($04:9144, $04:915A, $04:91AD, $04:A10D, $04:A659, $04:AAF6, $04:ADDD) are the same.
- Blocker: `tile_patch_apply` ($04:8000) and `tile_patch_apply_at` ($04:8011), called by object handlers in banks $01-$04, pick a record with `tile_patch_stage_offsets` ($04:B8AC, 13 offsets, one per stage in $1F7A) and a pointer table that follows it at $04:B8B9 (96 words, read as `tile_patch_stage_offsets+offset` with data bank $84). The pointers lead into $04:B979-$04:C88F. They are `db`, so after a shift they point one byte early. Offsets inside a record are relative to the record, so only this table needs typing. The records seem to describe blocks of tiles written into the level map at $7E:2000 and queued for VRAM.
- Blocker: `text_box_task` loads its message from `text_message_pointers` ($04:C890, 35 words, index $1F32) and reads it with `text_box_read_byte` ($00:E97E, data bank $84). The pointers lead into $04:C8D6 onwards and are `db`. The reader only moves forward from the pointer, so the table is the only thing to type.
- Tamper checks at $04:8FCD, $04:9F9C and $04:A3C4 compare opcode bytes through labels and still pass.

Fixed in Task 6 with the `data_tables` hint (table, count, bank): a typed data pointer table (`dw label` per entry, one shared label per target, a label at the table start). The 96 words at $04:B8B9 and the 35 at $04:C890 are counted by `data table words: 131` in `check_build`; targets that are placed code, outside the bank or inside another table make the emitter skip the table.

Verdict: shiftable. `build/shifted_04.sfc` moves all 131 table words.

## Bank $05

No code. Research wave 8 (Phase 2f Task 5, 2026-12-14) found every reference into it; `bank_05.md` has the list and the data layout.

- DMA sources `#$8000`/`#$8010` with bank `#$85` at $00:CB2F/$00:CB1E and $00:CB59/$00:CB48: 2 `data_pointer_pairs`.
- Sprite set addresses stored to +$31 (29 sites) and to the player's $0BD9 (2 sites), read by `object_queue_sprite_tiles` ($04:8FCA) with DB $85: 31 `data_pointers`.
- `palette_cycle_table` ($05:8022, 30 words), `stage_object_list_table` ($05:82C2, 16 words) and `sprite_sets_by_param` ($86:D3C5, 4 sprite set addresses loaded into +$31 at $07:D05F): 3 `data_tables`.
- Pointers inside mixed records: 104 in the palette cycle records (bank $05), 274 in the palette set records at $86:8333 and 172 in the weapon palette records at $86:A2EA (bank $06). Each is a word of a `record_pointers` run in `hints.yaml`.
- The three long reads ($01:DA9C, $01:DACE, $01:F5FD) and the two absolute reads with DB $85 ($00:DB87, $04:8F89) were already labels. Offsets inside sprite sets, cycle records and the weapon palette tables are relative and need nothing.

`shift_build --at '$05:8000' --force` (a `$00` byte at $05:8000, the last $FF at $05:FFFF removed), judged with the strict classifier: 36 operands, 600 data table words and 2 pairs grew by exactly one; 0 bad, 0 unexplained bytes, and 0 missed among the references the classifier knows. It only judges typed or labelled references and cannot see an untyped one, so the list in `bank_05.md` rests on the research, not on the classifier. Open blockers: none known.

Verdict: $05 shiftable outside its relative structures. The sprite sets ($05:A597-$05:B381) hold frame offsets relative to each set's start, and the end entry of each palette cycle record ($05:805E-$05:81F5) holds an offset relative to its own address; an insert inside one of them would break those offsets. They are 33 `offset_tables` entries (32 for the sprite sets, one for the cycle records), so `shift_build` refuses such an insert unless `--force` is given (final fix wave, see `bank_05.md`, "Relative structures"). Phase 2f Task 6 removed $05 from `UNTYPED_POINTER_BANKS` after `test_real_rom_shift_each_bank` passed for it, and built `build/shifted_05.sfc` (insert at $05:8000, last $FF of the bank removed) without `--force`. Phase 2h Task 5d found six sprite set pointers stored as pairs of 8-bit immediates, typed with `data_pointer_halves`; before that fix the shifted ROM left them stale, and the rebuilt `build/shifted_05.sfc` differs in 8 bytes (6 low bytes and the checksum). Built, not played.

The classifier cannot see an untyped reference, so `test_real_rom_no_untyped_word_equals_a_bank_five_sprite_set_start` scans every untyped 16-bit word in banks $00-$0F (bytes in untyped `db` runs at any offset, and 16-bit immediates and `PEA` operands of traced instructions that carry no hint) for a value equal to a sprite set start. It found 35 and all 35 are in its allow-list, each with a reason in `bank_05.md`, "Untyped word scan". The scan covers sprite set starts only: a scan against every bank $05 label (640) found 13,382 coincidences and against the 39 structure starts 300, and those cannot be listed one by one.

## Bank $06

Bank $06 is data with one object handler at $06:E3A0-$06:E3E9. A shift at $06:E3A0 moves the handler and all data after it ($06:E3A0-$06:FA43). Phase 2g Task 4 typed what it could; `bank_06.md` has the full list.

Typed (Task 4): the 13 second-level camera region lists ($06:E4FC, 165 words) and `gfx_list_table` ($06:F56F, 60 words) as `data_tables`; the base `ADC #$E41A` at $07:F7E1 and the 35 `MVN` sources with bank $86 as `data_pointers`. With these, the strict classifier finds 0 bad, 0 unexplained and 0 missed bytes for forced inserts at both $06:E3A0 and $06:8000. It only judges typed and labelled references.

Typed (Task 5b): `data_pointer_halves` types the HDMA source `$86:89B0` built at $00:A4E6/$00:A4EB; `$86:910B` (117 words) and `$86:A03F` (14 words) are `data_tables`; the indirect-HDMA bases `ADC #$9EA2` ($00:C2F9) and `ADC #$9FA2` ($00:C32E) are `data_pointers`. A read inside a typed data table entry is now emitted as `table+offset`, so $00:89E1's `lda $910C,y` is `data_06910B+1`. The forced inserts again give 0 bad, 0 unexplained and 0 missed bytes: at $06:E3A0, 157 operands and 238 data table words grew; at $06:8000, 817 operands, 369 data table words and 1 `data_pointer_halves` pair grew.

Blockers the Mesen trace clears (data bank unknown, so no label yet):

- In the $06:E3A0 moved part: $00:B171 and the base `ADC #$F1B7` at $00:B175 (graphics set offsets at $06:F1B7), $00:B275, $00:B284 and $00:B289 (decompression headers at $06:F6F7), and $00:B395 (`gfx_list_table`). They run in the graphics tasks with whatever bank the scheduler had at task start.
- Below $06:E3A0: the other 14 raw data refs ($00:B0AE-$00:B0E4 into $86:ACEE, $00:B44D-$00:B4C8 into $86:A1D5, $02:8021/$02:8026 into $86:8133).
- The 767 yield-dependent refs. They are labels, so they follow the data, but they are only right if the bank survives the yield.

Blockers that need more typing:

- In the $06:E3A0 moved part: none left. `camera_region_table` ($06:E4E2, 13 words) is typed since a data table word may point at the exact start of another data table.
- Below $06:E3A0 (only a whole-bank insert): 378 hitbox immediates (+$20 and the player's $0BC8), about 25 other field and table-base immediates, at least 5 pointer tables ($86:8988, $86:98C5, $86:9AB4, $86:A116, $86:A6DE; $98C5 needs record-level work), the table at $86:8133, DMA sources in bank $86 other than the typed `$86:89B0` halves, and the relative offsets in `weapon_palette_offsets` ($86:A260-$86:A551), the graphics sets ($86:F1B7-$86:F52D), the stage graphics table ($86:ACEE-$86:B9B0), the VRAM upload table ($86:A1D5-$86:A25F) and the damage table ($86:EF37-$86:F1B6). These are listed under `offset_tables` in `config/hints.yaml`, and `shift_build` refuses an insert after a base and up to its end unless `--force` is given (Task 5c, `bank_06.md`). No key rewrites them yet. The trace gives the 16 raw refs into $ACEE and $A1D5 a bank, but these structures still break on an insert inside them. Neither insert point is inside any of the five. Also below $06:E3A0: 29 hitbox pointers stored as 8-bit halves (`LDA #lo`/`STA $20`, `LDA #hi`/`STA $21`), which no hint key types yet (`bank_06.md`, "Hitbox pointers stored as halves", a bullet in the Task 5 notes).

Verdict: still blocked. `shift_build` keeps refusing bank $06 without `--force`. The $06:E3A0 insert needs the trace (6 refs); a whole-bank insert needs the rest as well.

## Which banks the raw data refs could hit

All 22 raw data refs run with an unknown data bank: 20 in the graphics tasks ($00:B0AE-$00:B4C8) and 2 at $02:8021/$02:8026, inside a routine whose other 86 callers all run with bank $86. Read in banks $00, $02, $03, $07 or $08, each of them would land on code or on a jump table. Read in bank $04, the ones at $F1B7-$F6FB would land on $FF padding and the others on code. Only banks $05 and $06 hold plausible data at those addresses, and bank $06 is where the matching tables are. So none of them can point into $00 or $02-$04, $07 or $08.

## Which banks the yield-dependent refs make risky

With the keep rule, all 767 point into bank $06. If a task resumed with another bank, they would read that bank instead. The bank at a yield can only be one of the values in "Method" point 2. Every yield site with a known bank has $86; the 14 unknown ones are inside tasks that start with the scheduler's bank, and one, $00:B58C, yields with the stage bank ($92-$99). So the banks at risk are bank $06 and, after $00:B58C, banks $12-$19. Banks $00, $04 and $05 would only be at risk if some task yielded with bank $80, $84 or $85 set, and no traced yield does.

## Bank $09 (Phase 2f Task 2)

`shift_build` now accepts a data address. `build/shifted_09.sfc` puts a `$00` byte at $09:8000, the start of `spc_upload_table`, so the table and upload chains 00 and 01 move one byte later.

Bank $09 has no padding: the first part of the common samples fills it to $09:FFFF, and banks $0A and $0B have none either. The only free byte is the `$FF` between the end header of an upload chain and the header of the next one. The tool removes the last such byte in the bank, at $09:B64D (before chain 02 at $09:B64E), so chain 02 and everything after it stay where they were. The bytes between the two removed/inserted positions ($09:8000-$09:B64C) move by one.

Proved by `test_real_rom_shift_each_bank` for $09 (strict classifier): 4 words grew by exactly one (the 2 `apu_upload` long operands that read the table, and the offset words of upload table entries 0 and 1), 0 bad, 0 unexplained bytes, 0 missed words. Entry 2 and the bank bytes of all entries are unchanged. Header length words would be counted if they grew, but none does, because both ends of each block move together.

Moved: the table, chain 00 (volume presets, SPC driver, end header) and chain 01 (sound effects, end header). Not moved: chain 02 and the samples in banks $09/$0A/$0B, because bank $0A has no padding to absorb a shift. A shift of those needs a cascade through the sound banks. Since Phase 2h Task 3 the tool cascades a $0A insert into $0B (see "Bank $0A cascade"); a $09 insert still stops at chain 02.

Assumption: the byte after a length-0 header is never read (`apu_upload` returns after the four header bytes). The two `$FF` fillers are not referenced by the table.

Status: shiftable (chains 00-01 and the table); built, not played.

## Banks $0A, $0B and $0C (Phase 2f Task 6)

These banks hold sound data only: BRR samples, music streams and sample sets, each in an upload chain (`sound.md`). The insert goes before the first chain head in the bank, the address an `spc_upload_table` entry points at, so the table entry and everything after the head move. The tool rule is unchanged: the byte comes out of the last `$FF` filler between a chain end header and the next head, so chains after that filler stay put.

All three banks start in the middle of a chain from the bank before. Chain 02 (common samples) runs from $09:B64E to $0A:B180, chain 1a (music) from $0A:FF05 into $0B, and chain 45 (sample set 45) from $0B:FB72 into $0C. That data sits before the insert point, so it does not move, and no header length changes.

| Bank | Insert | Removed filler | Result |
| --- | --- | --- | --- |
| $0A | $0A:B185, head of chain 10 | before chain 45 at $0B:FB72, by cascade | shiftable, `build/shifted_0A.sfc` |
| $0B | $0B:8467, head of chain 1b | before chain 45 at $0B:FB72 | shiftable, `build/shifted_0B.sfc` |
| $0C | $0C:8229, head of chain 46 | before chain 48 at $0C:86C4 | shiftable, `build/shifted_0C.sfc` |

Bank $0A's only `$FF` filler is the byte at $0A:B184, directly before the first head at $0A:B185, so there is no slack after the insert point, and its last chain (1a) crosses into bank $0B, so no byte can be taken from the end of the bank either. Phase 2h Task 3 shifts it by a cascade into $0B (see "Bank $0A cascade").

### Bank $0A cascade (Phase 2h Task 3)

`apu_upload` reads every header and payload byte with `lda [$10],y` / `iny` / `bpl`, and when Y overflows it does `ldy #0` / `inc $12` ($00:871B-$00:877F). A chain is a byte stream that crosses a bank anywhere, headers included. So a sound bank whose last bytes are a payload that already crosses into the next bank can push one more byte across.

The rule in `shift_build`: when `shift_lines` finds no free byte for a data insert, `crossing_asset` checks that the bank's last line is `incbin "../assets/<X>_a.bin"`, the next bank's first line after `org` (and its labels) is `incbin "../assets/<X>_b.bin"`, and `<X>` is a piece of a non-driver block in `config/spc.yaml` or both parts are assets of kind `gfx_compressed`. Then `cascade_chain` adds the `$00` byte to the first bank with no trim and walks on: each next bank takes the last byte of the `_a` part before it, and the first one with end padding, else a last chain filler, gives up that byte. A bank with no free byte whose own last bytes are another crossing asset passes the byte on to the bank after it. Nothing past the trimmed bank changes. Every bank in the chain is written to the temporary build, unchanged ones too, so their incbins read the overridden parts. The assets are overridden only in that copy: each `<X>_a` loses its last byte and each `<X>_b` gains it in front. `assets/` is never written.

Refusals (Phase 2i Task 7 replaced the one-hop messages):

- `bank $BB has no free byte and its last bytes are not a bank-crossing asset that crosses into bank $CC` (with the old detail in brackets), for the first bank;
- `cascade from bank $BB stops at bank $CC: its last bytes are not a bank-crossing asset`, for a later bank with no free byte that ends in anything else;
- `cascade from bank $BB found no free byte by bank $CC`, when bank $CC is the last bank of the ROM;
- `cascade from bank $BB would leave <X>_a empty`;
- unless `--force`, any bank in the chain that `shift_build` refuses, or whose start is inside an offset table (the Phase 2h rules, checked at every hop).

`mark_checker` also refuses an insert at the first byte of an `<X>_b` part when `<X>_a` exists (`inside bank-crossing asset <X>`): the byte there is the middle of a stream that began in the bank before. Before Task 7 `--at '$2A:8000'` built a wrong ROM.

For $0A the insert is $0A:B185. Every byte from $0A:B185 to $0A:FFFE moves one later, the last byte of `spc_music_1a_a` becomes $0B:8000, and $0B removes its filler at $0B:FB71, so chains 1b-44 move one later and chain 45 stays put. The crossing block's length is `end-start-$8000*(bank difference)`, and both labels move by one, so it keeps its value. No head crosses a bank, so no bank byte changes.

Strict classifier result for `build/shifted_0A.sfc`: 53 upload table offsets grew by one (chains 10 to 44, all in $09:8030-$09:80CC), and nothing else; 0 bad, 0 unexplained bytes, 0 missed. The only other changed bytes are the 4 header checksum bytes. `_classify` now judges "inside the moved range" by file offset, so a range over two banks works.

The same move is unsound for the stage banks. Their structures are read with `[dp],y` and data-bank-relative addressing inside one bank, and $13:FFFF+1 is $14:0000, which is not ROM. So the cascade only accepts an asset that already crosses and whose reader follows it into the next bank: an upload payload piece, or a compressed graphics stream (the decompressor also moves to the next bank on a wrap of Y).

Strict classifier results: bank $0A 53 upload table offsets (above), bank $0B 42 upload table offsets grew by one (chains 1b to 44 in the table), bank $0C 2 (chains 46 and 47); 0 bad, 0 unexplained bytes, 0 missed. Nothing in code points into these banks except through `spc_upload_table`, and that is typed, so no operand, table word or pair grew. Both builds are untested.

## Stage banks $12-$19 (Phase 2h Task 5)

The nine long pointer tables at $06:8D24-$06:910A (333 words) are the only references into banks $12-$19, and they are typed with `long_data_tables`; each structure is an asset. `stage_banks.md` has the proof, the bank map and the check of every other kind of reference.

`shift_build --at '$BB:8000'` builds $12 and $15-$19 and refuses $13 and $14. In each build the bank's bytes from the insert to the removed byte move one later, every table entry into that range grows by exactly one (74, 78, 61, 13, 38 and 31 entries), and nothing else changes besides the header checksum. Bank $12 removes the last $FF before its screens at $12:9000, so the screens stay; $15-$19 remove the last byte of their end runs, which `stage_banks.md` proves are padding.

$13 and $14 are full of screens. The cascade used for bank $0A does not apply: screen tables are read with `LDA [$18],Y`, and a table pushed past $FFFF would continue at $xx:0000 of the next bank, which is not ROM.

Phase 2h Task 6 proves each of these with `test_real_rom_shift_each_stage_bank`, the strict classifier and a `$00` byte at $BB:8000. Grown `long_data_table` words: $12 74, $15 78, $16 61, $17 13, $18 38, $19 31; 0 bad, 0 unexplained, 0 missed. For $12 the removed byte is the last $FF before the first screens asset ($12:8FFF). `test_real_rom_bank_12_end_zeros_are_not_padding` pins that the 49 `$00` bytes at $12:FFCF-$12:FFFF, the end of `stage_1b_layer2_screens`, do not change. `test_real_rom_stage_bank_without_free_space_is_refused` pins the refusal of $13 and $14 (the reason names free space and no file is written). sha1s: $12 e75d681ffb3f246660d6f3bfebc53486a89ef0bf, $15 2dbf733b03e025d2382cc98981578ac58a176c26, $16 3a10f5c6e0a274e1339a18872349c5114f26a295, $17 35aa6921646953b1a55c2dcd060e631644c9d73a, $18 b49e7f9c1f45a3ff0fc28797e902e32764a7e43f, $19 1bfaf863ff16f1cc4cd85d41df1ae3b64d002a2d. The six builds are untested.

## Compressed graphics banks $1A-$2A (Phase 2i Task 3)

The 169 long pointers in the header table at $86:F6F7 are the only references into banks $1A-$2A, and they are typed with one `record_pointers` run (`long: true`); each stream, or each half of a stream that crosses a bank, is an asset. `graphics_banks.md` has the proof, the bank map and the check of every other kind of reference.

`shift_build --at <first stream start>` builds $2A at $2A:82BC. Before Task 7 it refused $1A-$29 (no free byte, and the last bytes are not an upload payload). In the $2A build the bytes $2A:82BC-$2A:F908 move one later, the last $FF at $2A:FFFF goes, the 14 headers gfx_9b-gfx_a8 grow by one, nothing else changes besides the header checksum, and all 169 streams decompress to the same bytes (sha1 eee4c2951de48eaa675a6d1ab23322ddd3ddf4ba, scratchpad only, not booted). `--at '$2A:8000'` was accepted because it is the start of the asset `gfx_9a_b`, but the `$00` landed inside stream $9A and the ROM was wrong; Task 7 refuses it.

$1A-$29 each end with a stream that crosses into the next bank. The decompressor moves to the next bank on any wrap of Y, so a stream may cross at any byte, and a cascade like the one for bank $0A can push one byte per bank down to the 1,783 bytes of $FF padding at the end of $2A. Task 7 added the chain. A scratch build of `--at '$1A:8000'` (sha1 2bedf42a72f26a382227babd831cbf67f3a56a8c, scratchpad only, not booted) moves one byte into the start of every bank from $1B to $2A and drops the last $FF at $2A:FFFF; besides the 4 checksum bytes the only changed bytes are the 169 header pointers, and all 169 streams decompress to the same bytes. The classifier proof is Task 8.

## Sprite and tile banks $0D-$11 and $2B-$2F (Phase 2i Task 4)

The metasprite table at $8D:8000, its 176 lists and the animation table at $AF:A000 are `long_data_tables`; the frames stay `db` with a label each. The DMA records that name $2B-$2F (`$86:98C5` lists, `$86:9AB4`, `stage_vram_upload_offsets`) are 27 `record_pointers` runs with `long: true`. `sprite_banks.md` and `graphics_banks.md` have the proofs.

- $0D-$11 build at $xx:8000 with only typed words changed; every frame reads the same through the shifted tables.
- $2C builds at $2C:8000 with only the 29 DMA record words changed.
- $2F builds at $2F:A000 and at any animation structure start; an insert inside a structure is refused through 158 `offset_tables` entries.
- $2B has its free bytes at the start, which `shift_build` cannot use.
- $2D, $2E and $2F below $A000 are blocked by the bank $05 sprite set entries. Their source word gets `$7F:8000` + 2 × (+$10) added at run time, and that offset is not proved to be 0 (`graphics_banks.md`, "Bank $05 sprite set frames").
- `shift_build` treated the 18 trailing `$00` bytes of $2E as padding and removed one, but they are tile data. Phase 2i Task 8: the trim refuses a byte inside an asset, a DMA record range or a refused range, and $2D, $2E and $2F below $A000 are refused without `--force`.

sha1s (scratchpad, not booted): $0D 154d450045c3265df38ba333c5c96223400e9030, $0E 76a69a74c0b1d2c48a4e59bbedbe5a88cb979b0a, $0F e37ac94d69ceb7bbcbca21291d61646920ff75cf, $10 f10e6f62a267d1d4dee53204d19857b22f7ca647, $11 2a0a7b4567c69c80e333f2da52e4b0d993b7bdf7, $2C be0e6a612164210c3c100d60b925c7d70318ca68, $2F at $A000 df32ee57361a98ffaa406a29b72918b5dd4caaf9.

## Phase 2i Task 8: refusals and proofs

- Refused without `--force`: all of $2D and $2E, and $2F:8000-$2F:9FFF (`REFUSED_RANGES`, reason `untyped bank $05 sprite set entries`), checked before tracing.
- Refused by the mark check: an insert inside a metasprite frame in $0D-$11. A frame start, a list start and the padding after the last frame are accepted.
- Refused by the cascade: a chain whose last bank has an offset table over the trimmed byte (`tail_table_refusal`; with an unknown trimmed byte, any offset table in that bank).
- The `_b` refusal (`inside bank-crossing asset`) applies only at a bank start, so a `_b` part in the middle of a bank takes an insert.
- Proofs: `test_real_rom_shift_each_graphics_bank` (24 banks, 4 in each run), `test_real_rom_bank_1a_cascade_moves_one_byte_into_every_bank_to_2a`, `test_real_rom_sprite_bank_frames_keep_their_bank`. Counts are in `graphics_banks.md`, "Shift proofs".
