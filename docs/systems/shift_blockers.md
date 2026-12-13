# Shift blockers in banks $00 and $02-$08

Research wave 7 (2026-12-13). Wave 5 showed that bank $01 can move by one byte (see `data_tables.md`), and the user booted that build. This page does the same check for bank $00 and banks $02-$08: what still holds an address in the bank as a plain number, so that a one-byte insertion at the bank's first instruction would break it.

## Method

For each bank:

1. Code addresses. A 16-bit value can only become a code address through an indirect jump, a push followed by `RTS`/`RTL`, or a stored task address. The traced code has no `JMP (abs)`, no `JML [abs]`, no `PER`, no stack writes with `n,S` (the one `ADC $01,S` at $00:BA42 only reads), and no straight-line block that pushes more than it pulls before an `RTS`/`RTL`. All 673 indirect jumps are `JMP`/`JSR (abs,X)`; 672 read typed tables in ROM in their own bank, and the last is the scheduler's `JMP ($32,X)` at $00:80E6, which only starts bank $00 tasks. There is no jump or call into RAM. So code addresses outside typed tables can only matter in bank $00 (task addresses), and the 16-bit immediates in banks $02-$08 that happen to equal an instruction start are not code pointers. They are object field values (hitbox pointers to +$20, speeds to +$1A/+$1C, animation pointers to +$31), compare constants and `MVN`/`MVP` addresses.
2. Data reads into the bank. Every data bank value the tracer sees is one of $86, $85, $84, $80, $00, $7E, $7F, $8D or $AF, plus the stage bank $92-$99 loaded from $1FAF. No instruction ever runs with the data bank set to $02, $03, $07 or $08 (or their $80 mirrors). No long read, no `[dp]` pointer bank and no `MVN`/`MVP` source names those banks. DMA source banks written by code are $7E, $7F, $85, $86 and $89, or come from RAM and bank $06 tables.
3. Pointer tables in `db`. Because of point 1, a table of code addresses outside the typed tables cannot be executed, so only data pointer tables matter, and only in banks whose data is read: bank $04 (and the data banks $05, $06). A byte scan for runs of words equal to instruction starts finds thousands of hits, almost all in graphics and in bank $06 number tables; it cannot tell tables from chance, so the reader analysis above is what decides.
4. Tamper checks. Seven checks compare code bytes: $01:9438, $01:960C, $01:995A (bank $01, and $00:9E5F), $04:8FCD, $04:9F9C, $04:A3C4 (bank $04) and the mirror checks $01:8247, $04:9FC0, $04:A418 (bank $00 against bank $40). All operands are labels, and every compared byte is an opcode or a RAM address, not a ROM address. Re-reading them in each shifted build gives the same result as the original for every bank.
5. `tools.shift_build` at each bank's first placed instruction, and a diff of the result against the ROM. A byte that changed must be an operand or table word that grew by exactly one and points at the moved part of the bank. Bank $00 is refused by the tool, so a scratch copy of its steps trimmed one $FF byte from the padding before the vector stubs instead.

## Free space

| Bank | First instruction | Trailing padding | Notes |
| --- | --- | --- | --- |
| $00 | $00:8000 | none at the bank end | 983 bytes of $FF at $00:FBCD-$00:FFA3, before the vector stubs at $00:FFA4 and the header at $00:FFB0 |
| $02 | $02:8000 | 86 | |
| $03 | $03:8000 | 145 | |
| $04 | $04:8000 | 3,772 | |
| $05 | none | 96 | no code |
| $06 | $06:E3A0 | 1,468 | 74 bytes of code, the rest data |
| $07 | $07:8000 | 299 | |
| $08 | $08:8000 | 4,953 | |

## Diff of the shifted builds

Every changed byte in every build is an operand or table word that grew by one and points into the moved part of the bank, apart from the four header checksum bytes (and, for bank $00, the reset vector, which is a label). No build changed a byte that should have stayed. So the blockers below are bytes that should change but do not.

## Bank $00

Blockers:

- `fade_in_task_start` ($00:89BD) and `fade_out_task_start` ($00:89CF) build the task address in two 8-bit halves: `LDA #$89`, `XBA`, `LDA #$C9` (or `#$DB`), then jump to `task_create`. The halves at $00:89C1/$00:89C4 and $00:89D3/$00:89D6 stay numeric, so after a shift the tasks would start one byte early. Fix: a tool change, a hint for an 8-bit immediate pair that holds a code address, emitted as `lda.b #(label>>8)&$FF` and `lda.b #label&$FF`.
- `tools.shift_build` refuses bank $00 because it removes padding from the bank end, where the header and vectors are. Fix: for bank $00, remove one byte from the $FF run that ends just before `nmi_vector_stub` ($00:FFA4).

Already safe: the other six task addresses (`code_pointers` hints at $00:807F, $00:B081, $00:B248, $00:B380, $00:B426, $00:E9FC), the vectors (`dw` labels), the object type tables and their stubs, and the mirror checks (`reset|$400000`, `code_00804E|$400000`). Untraced fragments ($00:87E8-$00:8821, $00:8B19-$00:8B8F, $00:CF28-$00:D1EC, $00:E2CB-$00:E3A7 and 13 shorter ones) hold raw addresses but nothing reaches them.

Verdict: shiftable after the two tool changes.

## Banks $02, $03, $07 and $08

These banks hold only code, their own jump tables, short unreached fragments and $FF padding. Nothing reads them as data, and all references to them are labels.

The immediates that equal an instruction start (159 in $02, 142 in $03, 134 in $07, 81 in $08) are object field values, compare constants and block-move addresses, read with data bank $86 or $85 if at all. The unreached fragments ($02:B867, $02:C64F, $02:E206, $02:EC93-$02:ECD3 with its own jump table, $02:ED83, $02:FCED, $02:FD92, and five of 1-4 bytes; $03:883D, $03:9D8E, $03:D12D, $03:E998; $07:A789, $07:B1AD, $07:BF06, $07:EA9F, and two of 4 bytes; $08:DDFD) contain raw `JSR`/`JMP` targets, but nothing names their start: the few equal words in the same bank are parts of other instructions or sit inside another fragment, and no table end runs into them.

Verdict: shiftable now.

## Bank $04

Bank $04 is code from $04:8000 to $04:B8AB, with an untraced block at $04:833D-$04:8EE9 (2,989 bytes) and data from $04:B8AC to $04:F143.

- $04:833D-$04:8EE9 is code, not data. It sets up the object at $1E08 from the camera position, sets the BG mode, waits for the frame flag $0B9D and jumps through its own table at $04:83C5, but no `JSL`, `JML` or table in the ROM reaches it. Its raw addresses are harmless while it stays unreached. The seven shorter untraced fragments ($04:9144, $04:915A, $04:91AD, $04:A10D, $04:A659, $04:AAF6, $04:ADDD) are the same.
- Blocker: `tile_patch_apply` ($04:8000) and `tile_patch_apply_at` ($04:8011), called by object handlers in banks $01-$04, pick a record with `tile_patch_stage_offsets` ($04:B8AC, 13 offsets, one per stage in $1F7A) and a pointer table that follows it at $04:B8B9 (96 words, read as `tile_patch_stage_offsets+offset` with data bank $84). The pointers lead into $04:B979-$04:C88F. They are `db`, so after a shift they point one byte early. Offsets inside a record are relative to the record, so only this table needs typing. The records seem to describe blocks of tiles written into the level map at $7E:2000 and queued for VRAM.
- Blocker: `text_box_task` loads its message from `text_message_pointers` ($04:C890, 35 words, index $1F32) and reads it with `text_box_read_byte` ($00:E97E, data bank $84). The pointers lead into $04:C8D6 onwards and are `db`. The reader only moves forward from the pointer, so the table is the only thing to type.
- Tamper checks at $04:8FCD, $04:9F9C and $04:A3C4 compare opcode bytes through labels and still pass.

Fix for both tables: a tool change, a typed data pointer table (`dw label` per entry, a label at each target inside the data). No current hint key can express it; `code_tables` would decode the targets as code.

Verdict: shiftable after the two tables are typed.

## Bank $05

No code. Data in it is reached through raw immediates: animation set pointers stored to +$31 by many handlers and read at $04:8FCA with data bank $85, and the DMA sources `#$8000`/`#$8010` with bank `#$85` at $00:CB2F and $00:CB59. Verdict: not shiftable (no instruction to shift at; moving its data needs these pointers typed first).

## Bank $06

Bank $06 is data with one object handler at $06:E3A0-$06:E3E9. A shift at $06:E3A0 moves all data after it. Blockers found:

- The raw data refs in the graphics tasks read tables after $06:E3A0: $00:B171 (and the base `ADC #$F1B7` at $00:B175) read $06:F1B7, $00:B275, $00:B284 and $00:B289 read the decompression headers at $06:F6F7, and $00:B395 reads a 60-word pointer table at $06:F56F whose entries point into $06:F5E7 onwards. Their data bank is unknown (it is whatever bank the scheduler had when the task started), so they cannot get labels without a proof of the bank.
- The 767 yield-dependent refs all point into bank $06 (under the rule that a task yield keeps the data bank). They are labels, so they follow the data, but they are only right if the bank really survives the yield.
- Object fields (+$20 hitbox, +$27 table), `MVN` sources such as `LDX #$889F` at $00:8F18, and the bank's own pointer tables hold bank $06 addresses as numbers. These were not all listed.

Verdict: not shiftable. It needs the Mesen trace of the data bank at `task_scheduler_resume_task` ($00:80E9) and at task start ($00:80DA), then typed tables and data pointer hints.

## Which banks the raw data refs could hit

All 22 raw data refs run with an unknown data bank: 20 in the graphics tasks ($00:B0AE-$00:B4C8) and 2 at $02:8021/$02:8026, inside a routine whose other 86 callers all run with bank $86. Read in banks $00, $02, $03, $07 or $08, each of them would land on code or on a jump table. Read in bank $04, the ones at $F1B7-$F6FB would land on $FF padding and the others on code. Only banks $05 and $06 hold plausible data at those addresses, and bank $06 is where the matching tables are. So none of them can point into $00 or $02-$04, $07 or $08.

## Which banks the yield-dependent refs make risky

With the keep rule, all 767 point into bank $06. If a task resumed with another bank, they would read that bank instead. The bank at a yield can only be one of the values in "Method" point 2. Every yield site with a known bank has $86; the 14 unknown ones are inside tasks that start with the scheduler's bank, and one, $00:B58C, yields with the stage bank ($92-$99). So the banks at risk are bank $06 and, after $00:B58C, banks $12-$19. Banks $00, $04 and $05 would only be at risk if some task yielded with bank $80, $84 or $85 set, and no traced yield does.
