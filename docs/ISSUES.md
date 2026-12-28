# Issues

Add a new problem under "Open" as `- DATE area: what is wrong (file)`. When it is fixed, move it to "Fixed" and say in one line what fixed it.

## Open

These were found on 2026-12-23 by checking the finished phase plans against the repo.

- 2026-12-23 trace: the plan asked for zero stops and zero conflicts. `docs/COVERAGE.md` lists 4 stops ($00:80E6 indirect, $00:80F4 `plp_unknown`, $01:A274 and $01:A290 overlap) and 560 conflicts. All are explained (the scheduler, and stale calls in $1D08 type $0A; the conflicts are joins that decode the same), but none is modelled away (tools/trace.py).
- 2026-12-23 names: 49 enemy types keep `enemy_type_NN`, and enemy shots, items and the $1928, $1D08 and $0C98 objects keep type names. 46 enemies and the four Sigma-stage bosses have real names. The rest are parts, hazards or scripted objects, or matched an official name only loosely; graphics were never compared (`docs/systems/enemies.md`, "Names").
- 2026-12-23 names: 4,367 of 12,068 labels are named. The rest are branch targets and data labels with generated names. Every real routine is named (README, "Status").
- 2026-12-23 objects: the latent crash in item type 9 (a `BRK` at $02:E9A4 when the hitbox test at $02:E999 reports a hit) has not been shown reachable or unreachable in the real game (`docs/systems/objects.md`, "Latent crash in item type 9").

## Fixed

One line each: the problem, then the fix. Dates are when the problem was logged.

### shift_build

- 2026-12-14 Bank $0A had no free byte. `shift_build` cascades the last byte of `spc_music_1a` into $0B.
- 2026-12-14 Bank $06 was refused until its yield-dependent refs were verified. `config/db_facts.yaml` proves every one.
- 2026-12-14 Shifted ROMs were not booted. One ROM with a byte in every bank plays 57 movies the same as the original (`rom_facts.md`, "Playing a shifted ROM").
- 2026-12-14 The bank $06 weapon palette tables at $86:A260-$86:A551 hold relative offsets. Guarded by `offset_tables`.
- 2026-12-14 Five raw data refs and `ADC #$F1B7` in the graphics tasks pointed into moved bank $06 data. The logged bank is $86; all are typed.
- 2026-12-17 The five bank $06 relative-offset structures could only be refused. `form` on `offset_tables` writes 3,496 words as `dw target-base`; an insert at a record start builds.
- 2026-12-17 An insert at $06:E3A0 was unproved. `test_real_rom_forced_shift_bank_six` proves it among known references.
- 2026-12-17 The bank $05 sprite sets and palette cycle records hold relative offsets and were unguarded. They are 32 `offset_tables` entries.
- 2026-12-17 At $06:8000, 799 untyped 16-bit immediates were not sorted into pointers and constants. All 594 are sorted (`bank_06.md`, "How the immediates were sorted").
- 2026-12-17 The stage bank builds for $12 and $15-$19 were not booted. Played in the all-bank ROM.
- 2026-12-17 29 hitbox pointers stored as 8-bit halves were untyped. Typed with `data_pointer_halves`.
- 2026-12-17 An insert at the start of a `_b` asset part broke a compressed stream. Refused as `inside bank-crossing asset <X>`; the refusal needs a bank start.
- 2026-12-17 Bank $2B has its free bytes at the start. `shift_build` removes a free $FF byte at the bank start when there is none at the end.
- 2026-12-17 The end trim took a `$00` byte of tile data in bank $2E. The trim refuses a byte inside an asset or a DMA record range.
- 2026-12-17 Banks $2D, $2E and $2F:8000-$2F:9FFF built wrong ROMs (untyped bank $05 sprite set entries). 311 entries are typed; $2D and $2F shift, $2E is full.
- 2026-12-17 An insert inside a metasprite frame in $0D-$11 split the frame. `mark_checker` refuses it.
- 2026-12-17 A cascade chain did not look at offset tables over the trimmed byte of its last bank. `tail_table_refusal` does, and the single-bank path runs it too.
- 2026-12-17 The 24 graphics, sprite and tile ROMs were not booted. Their inserts are in the all-bank ROM that plays the same.
- 2026-12-17 `dma_record_ranges` missed the 19 `$86:9AB4` tilemap records. It covers them.

### Hints and typing

- 2026-12-14 `data_pointer_pairs` had no expected bank. Pairs need a `bank`, and `validate_hints` reports a bank byte that differs.
- 2026-12-14 The 550 generated one-word tables came from an uncommitted script. They are 325 `record_pointers` entries.
- 2026-12-14 378 hitbox immediates into bank $06 were untyped. All 379 are typed; the tracer or the log shows an object at each store (`bank_06.md`).
- 2026-12-14 About 25 other field and table-base immediates into bank $06 were untyped. 22 are typed; three groups are $7F addresses.
- 2026-12-14 Pointer tables $86:8988, $86:9AB4, $86:A116, $86:A6DE and $86:8133 were untyped. All typed; each ends where its first target starts.
- 2026-12-14 `$86:98C5` needed record-level work. Its 38 ROM records are `record_pointers` runs and its 80 words are typed.
- 2026-12-14 The indirect-HDMA bases at $00:C2F9 and $00:C32E were untyped. They are `data_pointers`.
- 2026-12-14 The HDMA source $86:89B0 is built from two 8-bit halves. Typed with the new `data_pointer_halves` key.
- 2026-12-14 Other DMA sources into bank $86 were untyped. The nine tilemap records at $06:A128 are typed; the other sources are in $7F or are a split record.
- 2026-12-17 The count 117 of `$86:910B` was not fully checked. The highest text id read in all test movies is $41.
- 2026-12-17 Six bank $05 sprite set pointers were stored as untyped 8-bit pairs. They are `data_pointer_halves` hints.
- 2026-12-17 Bank $05 sprite set frame entries with a ROM bank were untyped. The value added at run time is 0 for every one the game loaded; 311 entries are typed.
- 2026-12-17 The graphics stream header table at $06:F6F7 had no name. It is `gfx_stream_headers`.

### validate_hints and trace

- 2026-12-14 The tracer did not filter `data_pointers` by mnemonic. It uses the same list as `validate_hints`.
- 2026-12-14 A data table word that points at the start of another data table was refused. It is accepted; `camera_region_table` is typed.
- 2026-12-17 Two typed tables that share a start went unnoticed. Every byte records all its owners and `table_overlap` is reported, for every pair of table kinds.
- 2026-12-17 A data table word at a record's interior pointer word was exempt. The exemption covers only `data_tables` starts and `record_pointers` run starts.
- 2026-12-17 An unterminated `record_pointers` run crashed the tools. It is a `bad_hint` stop, reported as `bad_record_run`.
- 2026-12-17 An `offset_tables` base or end outside the ROM was not reported. It is `bad_offset_table`.
- 2026-12-18 A callee that returns to its caller's caller was not modelled. Both trackers follow it; 11 callees do it.
- 2026-12-18 A pull decoded at another width lost what was pushed. Pushes carry their register and width; 47 `direct_pages` and 16 `index_registers` workaround hints are gone.
- 2026-12-19 `code_019F8A`, `code_019FB2` and `code_01A18C` stayed in `name_queue`. The new `not_routines` hint key lists them.

### Emit and symbols

- 2026-12-17 A read inside a typed data table entry was a raw number. It is `table+offset`, for jump and code tables too.
- 2026-12-18 Indexed reads of `wram_weapon_energy` printed as `wram_sub_tanks+2,x`. All 20 sites are named through `indexed_bases` (`ram_map.md`, "Indexed names").
- 2026-12-18 Struct fields read through X were left as numbers. Fields that hold a slot and routines that return one feed the index tracker (230 to 2,049 named operands).
- 2026-12-18 SRAM operands had no names. `ram.txt` takes $70:0000-$7D:7FFF; the four copy check probes are named.
- 2026-12-18 `wram_armor_parts_data` overlapped player bytes. Split into four `wram_player_*` names with matching `PLAYER_*` fields.
- 2026-12-18 Object field names printed in handlers that reuse the bytes. Every handler that reuses +$0C has a variant (`enemies.md`, "Variants").
- 2026-12-19 RAM bytes shared by bank $01 and $02 handlers had no names. Named `wram_window_flags`, `wram_object_shared_flags` and four `wram_camera_target_...`.

### Data questions settled by the log

All answered by `rom_facts.md`, "Settled with the log", unless another note is named.

- 2026-12-17 92 words in `stage_02_layer1_chunks` are not block numbers. They are never on screen (`stage_banks.md`).
- 2026-12-17 Unused tails after the largest used block and collision index. Never read, and named by no chunk.
- 2026-12-17 Streams $4F, $88 and $90 have no traced caller. Never loaded.
- 2026-12-17 Untraced long entries at $00:B157 and $00:B238. They never ran.
- 2026-12-17 The animation structure at $AF:AEE3 is named by no table entry. Never read.
- 2026-12-17 `$86:98C5` list 16 copies $AF:E000-$AF:E7FF to VRAM. Never read.
- 2026-12-17 The count 176 of `metasprite_table` and `sprite_anim_table` rested on the table shape. The highest entries read are $AE and $AD.
- 2026-12-17 $2C:DC20-$2C:DC9F has no reference. Never read.

### Sound

- 2026-12-17 The 165 sound effect pointers and 384 music track pointers stayed bytes. Typed with the `tracks` and `sequences` layout kinds, with no extra asset.
- 2026-12-17 The 1,320 channel pointers in sound effect headers and the addresses in track opcodes were untyped. Typed, with 1,014 addresses inside tracks (`tools/spc_track.py`).
- 2026-12-17 The driver table at $0C51 and commands $F5, $F6 and $FC-$FF were not explained. Written up in `sound.md`, "Fades" and "Volume and pan tables".

### C port

- 2026-12-23 No full run of the game had been checked against the ROM. `port/movies/full_run.txt`, imported from a TAS, plays from power-on to the last screen with button presses only; all 136,572 frames match under `--verify`.
- 2026-12-28 `terrain_probe_tile` did not leave the block id in Y, so a sound parameter (`$0B8B`) came out wrong. It sets Y; harness group 14 compares it.
- 2026-12-28 `object_solid_push_player` did not leave the overlap in Y. It sets Y; harness group 15 compares it.
- 2026-12-28 `object_mark_player_contact_always` did not set Y, and tested the sign for contact flag `$40` the wrong way round. Both are fixed; harness group 15 compares them.

### Tools, tests and docs

- 2026-12-14 The Lua chain scan walked every byte. The script logs raw stack bytes and `import_db_trace.decode_frames` walks frame by frame.
- 2026-12-14 `decode_frames` was tested only on synthetic stacks. 13,433 real stacks decode, and every return address is a traced instruction.
- 2026-12-17 `decode_frames` started with bank 0. It starts with the bank of the resume pc.
- 2026-12-14 The pair-into-asset emit test was missing. It exists.
- 2026-12-14, 2026-12-17 The suite was slow (up to 110 s). pytest-xdist added: full suite about 50 s, fast loop about 20 s.
- 2026-12-14 Shifting one bank assembles the whole ROM. Closed as intended: references in other banks have to be assembled again.
- 2026-12-14 The bank $06 untyped-word scan was missing. It is `test_real_rom_no_untyped_word_equals_a_bank_six_structure_start`.
- 2026-12-17 The raw counts test pinned only raw data refs. It pins the other counts too.
- 2026-12-17 The offset table end test compared hints with a hand-written copy. It walks every structure from the ROM, all 196 tables, the 158 bank $2F animation structures included.
- 2026-12-17 The forced shift at $06:8000 was unproved. It is proved in memory among known references.
- 2026-12-17 `test_real_rom_shift_bank_0a_cascades_into_0b` read an asset file that is no longer written. Fixed.
- 2026-12-17 The 29 hitbox half pairs were not pinned. They are pinned by value.
- 2026-12-14 `data_tables.md` said the log falls back to the target sha1. The script writes `sha1 unknown`.
- 2026-12-17 CLAUDE.md gave stale suite times and left out `docs/ISSUES.md`. Updated.
- 2026-12-17 Two counts of untyped immediates did not agree. Replaced by one count with a written rule (`bank_06.md`).
- 2026-12-17 Two bank $05 "sprite set" starts did not parse. The ranges are seven sets, and all parse (`bank_05.md`).
- 2026-12-18, 2026-12-19 Some `enemies.md` rows described behaviour from helpers only. All 191 rows were checked against every state; 60 had wrong claims and were fixed.
