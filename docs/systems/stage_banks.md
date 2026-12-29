# Stage banks $12-$19

Banks $12-$19 hold the level structures: layouts, screens, chunks, blocks and collision. They have no code and no addresses, only indices. The only references into them are the 333 long words of nine tables in bank $06, read by the level loader `stage_layout_load` ($00:BAC1, [bg_draw.md](bg_draw.md)). The tables are typed with `long_data_tables`, and every structure is a named asset.

## Pointer tables

`stage_layout_load` multiplies `wram_level_id` by 3 and reads one entry from each table with `LDA table,X` and `LDA table+2,X`.

| Table | Address | Copied to | Read by |
| --- | --- | --- | --- |
| `stage_layer1_layout_ptrs` | $06:8D24 | $10-$12 | `[$10]` at $00:BBFF |
| `stage_layer1_screen_ptrs` | $06:8D93 | $18-$1A | `[$18]` at $00:BBBB |
| `stage_layer1_chunk_ptrs` | $06:8E02 | $20-$22 | `[$20]` at $00:BBBB |
| `stage_layer1_block_ptrs` | $06:8E71 | $0B95-$0B97 | see "Blocks" |
| `stage_collision_ptrs` | $06:8EE0 | $0B92-$0B94 | see "Collision" |
| `stage_layer2_layout_ptrs` | $06:8F4F | $10-$12 | `[$10]` at $00:BBFF |
| `stage_layer2_screen_ptrs` | $06:8FBE | $18-$1A | `[$18]` at $00:BBBB |
| `stage_layer2_chunk_ptrs` | $06:902D | $20-$22 | `[$20]` at $00:BBBB |
| `stage_layer2_block_ptrs` | $06:909C | $0B98-$0B9A | see "Blocks" |

The count is 37 for each. The nine operands are $6F (111 = 37 × 3) bytes apart, and nine tables of 111 bytes fill $06:8D24-$06:910A exactly, up to the typed data table at $06:910B. All 333 entries have bank byte $92-$99, so each is emitted `dl label|$800000`.

Entries per target bank: $12 94, $13 8, $14 10, $15 78, $16 61, $17 13, $18 38, $19 31.

### Which entries are used

`stage_layout_load` has five callers. The entry is `wram_level_id` plus a fixed amount:

| Caller | Entry | When |
| --- | --- | --- |
| $00:9DEA | the level, 0-12 | every stage start |
| $00:9627 | level + $0D, so 14-21 | the boss intro, after `stage_intro_check` |
| $00:AC11 | level + $1A, so 27-34 | `weapon_get_scene` |
| $00:A693 | $23 (35) | `opening_scene_run`, state 0 |
| $00:A884 | $24 (36) | `opening_scene_run`, state 1 step 6 |

The levels are 0 to 12. A new game clears the level ($00:94EA); the stage select stores 1-8 ($00:C023-$00:C043) or 9 + $1F7B for the Sigma stages ($00:C0A5). $1F7B is set to 1, 2, 3 and 4 by the last boss of each Sigma stage: `boss_bospider` ($02:E0B2), `boss_rangda_bangda` ($08:ACD4), `boss_d_rex` ($08:BCCE) and `boss_sigma` ($08:CE74) ([bosses.md](bosses.md)), and when it is 4 the stage clear goes to the ending ($00:9BFD), so a Sigma stage is 9-12. Other writes store 9 ($00:9C0E), 8 ($00:9D28) or the demo's level, which is 3 (byte $8C:E005, copied to $7F:840B; only demo 0 is used because $00:903E loads index 0). The title screen's button check at $00:86BB stores a button mask, which $00:86A6 clears before any stage. The demo recorder at $00:E3D9 restores a level it saved.

`stage_intro_check` ($00:95A6) runs the boss intro only when the level is not 0 ($00:95AC), `data_0688C0` is not 0 for it, and it is below 9 (`CPX #$09` at $00:95BB). `data_0688C0` is 1 for levels 1-8. So the intro uses entries 14-21. It clears $1FA0 first and sets it to $16 on every other path; $00:9AFA sets it to $0A. The stage clear calls `weapon_get_scene` only when $1FA0 is 0 ($00:9BD5), so the weapon get uses entries 27-34.

Never reached: entry 13 (level 0 + $0D) and entries 22-26 (levels 9-12 + $0D, and level 0 + $1A). Their values are copies of reached ones, so typing them adds no target:

- Entry 13 holds level 4's layer 1 pointers and collision and level 2's layer 2 pointers.
- Entries 22-26 hold the same values as 14-21.

The used values:

- Entries 14-26 share one set for both layers (the boss intro room).
- Entries 27-34 share one set (the weapon get room).
- Entries 35 and 36 have their own layer 1 layout, screens and chunks; entry 36 also has its own layer 1 blocks ($95:B230). Their layer 2 is the weapon get set.
- Collision is one table, $95:F41B, for every entry from 14 to 36.

## Which stage each level is

Three facts in the ROM tie each level number to a stage:

1. The stage select names each Maverick level. `data_069B93` gives the level of each of the 16 cursor cells (cells 1, 2, 4, 7, 8, 11, 13, 14 hold levels 1, 8, 3, 4, 5, 7, 6, 2; cell 15 holds 9, the Sigma entry; the rest $80), the same levels the confirm entries store (`stage_select_pick_level_1` and the rest, [stage_select.md](stage_select.md)). When the cursor stops on a cell, `stage_select_show_boss_info` stores that level minus one in +$17, and `stage_select_type_boss_text` types the ASCII text at entry +$17 of the eight-word table `data_069C17` (bytes $FE end a line, $FF the text). Each text is the Maverick's name, its height and weight, a "-Attacks-" header, then the weapon name (over two lines, except FIRE WAVE on one) and the other attacks (one, or two for level 4).
2. The weapon of a level is slot = level. `boss_defeat_award_weapon` (a state of `boss_defeat_step`) sets bit 6 of the high byte of the weapon energy word at 2 × (level - 1) when the level is below 9, and `boss_exit_if_beaten` and `weapons_all_owned` read the same word ([weapons.md](weapons.md)).
3. The player shot code of each slot behaves like the weapon the text names ([weapons.md](weapons.md), "Player shots in bank $03"): slot 1 homes on the nearest enemy, slot 2 charged makes the player invulnerable, slot 3 rolls along the floor, slot 4 repeats while held and does not work under water, slot 6 splits along walls, slot 8 bursts into five pieces and, charged, is a block the player can stand on.

| Level | Text at `data_069C17` | Weapon (slot = level) | Boss handler |
| --- | --- | --- | --- |
| 0 | none (the intro stage) | none | none |
| 1 | LAUNCH OCTOPUS | HOMING TORPEDO (spelled "HORMING" in the ROM) | `boss_launch_octopus` |
| 2 | STING CHAMELEON | CHAMELEON STING | `boss_sting_chameleon` |
| 3 | ARMORED ARMADILLO | ROLLING SHIELD | `boss_armored_armadillo` |
| 4 | FLAME MAMMOTH | FIRE WAVE | `boss_flame_mammoth` |
| 5 | STORM EAGLE | STORM TORNADO | `boss_storm_eagle` |
| 6 | SPARK MANDRILL | ELECTRIC SPARK | `boss_spark_mandrill` |
| 7 | BOOMER KUWANGER | BOOMERANG CUTTER | `boss_boomer_kuwanger` |
| 8 | CHILL PENGUIN | SHOTGUN ICE | `boss_chill_penguin` |
| 9-12 | none (the Sigma stages) | none | `boss_bospider`, `boss_rangda_bangda`, `boss_d_rex`, `boss_sigma` ([bosses.md](bosses.md)) |

Each Maverick level has exactly one handler that calls `boss_exit_if_beaten` and `boss_defeat_step` and spawns there (from the stage object lists, or for level 5 from enemy type $48 and $1D08 type $20), so the boss handler column follows from the level. Seven of the eight bosses also test the shot type in `$1F1D` for one other level's weapon and react to it on their own ([bosses.md](bosses.md), "Weapon reactions"). The stage names in other notes ("Launch Octopus's stage") mean these levels.

## Formats

### Layout (bank $12)

`stage_layout_unpack` ($00:BBFF) unpacks the layout into $7E:F000. It copies three header bytes (width, height, screen count), then reads pairs of a control byte and a value until a control byte of $FF. The low 7 bits of the control byte are a count. With bit 7 set, the value is written count times; with bit 7 clear, the value, value + 1, and so on. `stage_layer_unpack` ($00:BB54) then copies width × height screen numbers into rows of 32 bytes at $7E:E800 (layer 1) or $7E:EC00 (layer 2), the offsets at `data_068D1C`.

Length: 3 + 2 × pairs + 1. Every one of the 32 layouts unpacks to exactly width × height bytes, and its largest screen number is the screen count minus one.

### Screens (banks $12-$15)

$00:BBB0 reads screen count × 64 words with `LDA [$18],Y`, screen by screen from screen 0. A screen is 128 bytes: 8 × 8 words, each a chunk number. Length: screen count × 128.

### Chunks (banks $16-$17)

For each chunk number, $00:BBBB reads four words at chunk × 8 with `LDA [$20],Y` and writes them to $7E:2000, $2002, $2020 and $2022 plus the screen offset (layer 2 starts at $7E:2000 + $8600, the offset at `data_068D20`). A chunk is 2 × 2 block numbers. Length: (largest chunk number + 1) × 8.

### Blocks (banks $15, $18-$19)

`bg_draw_select_layer1` ($00:BA53) and `bg_draw_select_layer2` ($00:BA8A) copy $0B95-$0B97 or $0B98-$0B9A to $1FAD-$1FAF. $00:B6F7 multiplies a block number from $7E:2000 by 8, adds $1FAD, sets the data bank from $1FAF and reads four tile words with `LDA ($1C)`. $04:8288 does the same with the bank from $0B97 or $0B9A. A block is 8 bytes. Length: (largest block number in any chunk table that uses this block table + 1) × 8, but never past the next structure.

### Collision (bank $15)

`effect_splash_tile_above` ($01:F1AA), `effect_water_bubble_tile_above` ($02:EEE0), `enemy_falling_rock_test_break_block` ($03:BE4B) and $04:90D5 load the word at $7E:2000,X (a layer 1 block number) into Y, set `$10-$12` from $0B92-$0B94, and read `LDA [$10],Y` / `AND #$00FF`. One byte per block. Length: the largest block number in any chunk table that draws from the entry's layer 1 block table, plus one, but never past the next structure.

### Rule for lengths

A structure ends at its largest index or at the next structure start, whichever comes first. Every screen and chunk table ends exactly at the next structure start, or at a gap. The bytes after the largest index and before the next start are left as `db` (see the map).

## Level 2, layer 1: chunk words with high bits

`stage_02_layer1_chunks` ($96:8000, 643 chunks) has 42 words of $8D26-$9FB6 in 24 chunks from 3 to 27, used by screens 2, 3 and 5, and 50 words of $03EE-$07DE in chunks 558-565, 585-600 and 642, used by screens 45, 50, 51 and 60. All of these screens are in the layout (screens 2, 3 and 5 in the top row; 45, 50, 51 and 60 in column 19).

They are not block numbers of this level. Level 2's block table ($98:8000) has 855 blocks up to `stage_blocks_989ab8`, and the largest other word in its chunks is $0356 (854), which ends it exactly there. Its collision table ($95:D800) is also 855 bytes, up to the next one.

What the loader does with them:

- Graphics ($00:B6F7): `ASL` three times on 16 bits drops the top three bits, then $8000 is added with the carry lost. 12 of the 42 high words ($8D26-$8DF6) land at $98:E930-$98:EFB7, inside the level 4 block table; the other 30 land at $98:0EB0-$98:7DB7, which is not ROM. $03EE-$07DE land at $98:9F70-$98:BEF7, inside the level 3 and level 8 block tables.
- Collision: Y is the whole word. $03EE-$07DE read $95:DBEE-$95:DFDE, inside the level 3 and 4 collision tables. $8D26-$9FB6 read $96:6526-$96:77B6, which is not ROM.

They do not change any length: the lengths come from the next structure starts, which match the largest in-range number. An insert at the start of bank $15 or $18 moves the reads that land in ROM with their base. The reads that land outside ROM ($98:0EB0-$98:7DB7 and $96:6526-$96:77B6) do not move with it: a shifted base moves where they land by one byte, into the WRAM mirror, the I/O area or unmapped space.

That does not matter, because these chunks are never on screen. The odd chunks sit in the top half of row 0 (Y $00-$7F, columns 19, 27 and 30) and in the first 32 pixels of column 19 in rows 2 to 5 (X $1300-$131F, Y $200 and up). The camera limits come from the checkpoint records and the regions of `camera_region_table`:

- The camera top is never above Y $100 in this level, so the most it draws of row 0 is the line of blocks just above the screen (Y $F0).
- Column 19 comes into reach only after the player passes X $1240 with Y between $80 and $160. That region sets the lowest camera top to $110, so the screen ends at Y $1F0, above row 2.

## Map

The last column lists the table entries (decimal) that point at each structure. Entries 13 and 22-26 are never reached (see "Which entries are used"). Asset names carry the first entry that uses them, in hex (`stage_0e_...` is entry 14, `stage_1b_...` entry 27, `stage_23_...` and `stage_24_...` entries 35 and 36). Block and collision assets are named by address, because both layers and several entries share them. Rows without a name stay `db`.

| Start | Length | What | Entries |
| --- | --- | --- | --- |
| $12:8000 | 56 | `stage_02_layer1_layout` | 2 |
| $12:8038 | 34 | `stage_02_layer2_layout` | 2, 13 |
| $12:805A | 100 | `stage_03_layer1_layout` | 3 |
| $12:80BE | 76 | `stage_03_layer2_layout` | 3 |
| $12:810A | 34 | `stage_04_layer1_layout` | 4, 13 |
| $12:812C | 20 | `stage_04_layer2_layout` | 4 |
| $12:8140 | 18 | `stage_00_layer1_layout` | 0 |
| $12:8152 | 40 | `stage_00_layer2_layout` | 0 |
| $12:817A | 50 | `stage_01_layer1_layout` | 1 |
| $12:81AC | 28 | `stage_01_layer2_layout` | 1 |
| $12:81C8 | 8 | `stage_0e_layer1_layout` | 14-26 |
| $12:81D0 | 8 | `stage_0e_layer2_layout` | 14-26 |
| $12:81D8 | 58 | `stage_05_layer1_layout` | 5 |
| $12:8212 | 8 | `stage_05_layer2_layout` | 5 |
| $12:821A | 30 | `stage_06_layer1_layout` | 6 |
| $12:8238 | 18 | `stage_06_layer2_layout` | 6 |
| $12:824A | 42 | `stage_08_layer1_layout` | 8 |
| $12:8274 | 32 | `stage_08_layer2_layout` | 8 |
| $12:8294 | 106 | `stage_07_layer1_layout` | 7 |
| $12:82FE | 110 | `stage_07_layer2_layout` | 7 |
| $12:836C | 8 | `stage_1b_layer1_layout` | 27-34 |
| $12:8374 | 8 | `stage_1b_layer2_layout` | 27-36 |
| $12:837C | 60 | `stage_09_layer1_layout` | 9 |
| $12:83B8 | 50 | `stage_09_layer2_layout` | 9 |
| $12:83EA | 34 | `stage_0a_layer1_layout` | 10 |
| $12:840C | 32 | `stage_0a_layer2_layout` | 10 |
| $12:842C | 26 | `stage_0b_layer1_layout` | 11 |
| $12:8446 | 20 | `stage_0b_layer2_layout` | 11 |
| $12:845A | 10 | `stage_0c_layer1_layout` | 12 |
| $12:8464 | 8 | `stage_0c_layer2_layout` | 12 |
| $12:846C | 6 | `stage_23_layer1_layout` | 35 |
| $12:8472 | 6 | `stage_24_layer1_layout` | 36 |
| $12:8478 | 2952 | $FF, free | |
| $12:9000 | 7808 | `stage_02_layer1_screens` | 2 |
| $12:AE80 | 1664 | `stage_02_layer2_screens` | 2, 13 |
| $12:B500 | 7296 | `stage_03_layer1_screens` | 3 |
| $12:D180 | 4096 | `stage_03_layer2_screens` | 3 |
| $12:E180 | 4608 | `stage_00_layer1_screens` | 0 |
| $12:F380 | 1920 | `stage_01_layer2_screens` | 1 |
| $12:FB00 | 384 | `stage_0c_layer1_screens` | 12 |
| $12:FC80 | 256 | `stage_0c_layer2_screens` | 12 |
| $12:FD80 | 256 | `stage_23_layer1_screens` | 35 |
| $12:FE80 | 384 | `stage_1b_layer2_screens` | 27-36 |
| $13:8000 | 2688 | `stage_00_layer2_screens` | 0 |
| $13:8A80 | 6528 | `stage_04_layer1_screens` | 4, 13 |
| $13:A400 | 2560 | `stage_04_layer2_screens` | 4 |
| $13:AE00 | 6784 | `stage_01_layer1_screens` | 1 |
| $13:C880 | 7424 | `stage_05_layer1_screens` | 5 |
| $13:E580 | 6144 | `stage_06_layer1_screens` | 6 |
| $13:FD80 | 640 | `stage_0b_layer2_screens` | 11 |
| $14:8000 | 2816 | `stage_06_layer2_screens` | 6 |
| $14:8B00 | 7040 | `stage_08_layer1_screens` | 8 |
| $14:A680 | 2432 | `stage_08_layer2_screens` | 8 |
| $14:B000 | 5376 | `stage_07_layer1_screens` | 7 |
| $14:C500 | 2176 | `stage_07_layer2_screens` | 7 |
| $14:CD80 | 4608 | `stage_09_layer1_screens` | 9 |
| $14:DF80 | 1920 | `stage_09_layer2_screens` | 9 |
| $14:E700 | 3840 | `stage_0a_layer1_screens` | 10 |
| $14:F600 | 2048 | `stage_0a_layer2_screens` | 10 |
| $14:FE00 | 512 | `stage_05_layer2_screens` | 5 |
| $15:8000 | 3072 | `stage_0b_layer1_screens` | 11 |
| $15:8C00 | 384 | `stage_1b_layer1_screens` | 27-34 |
| $15:8D80 | 256 | `stage_0e_layer1_screens` | 14-26 |
| $15:8E80 | 256 | `stage_0e_layer2_screens` | 14-26 |
| $15:8F80 | 128 | $FF, free | |
| $15:9000 | 4944 | `stage_blocks_959000` | 10 |
| $15:A350 | 3808 | `stage_blocks_95a350` | 11 |
| $15:B230 | 1344 | `stage_blocks_95b230` | 36 |
| $15:B770 | 2192 | $FF, free | |
| $15:C000 | 1792 | `stage_24_layer1_screens` | 36 |
| $15:C700 | 4352 | $FF, free | |
| $15:D800 | 855 | `stage_collision_95d800` | 2 |
| $15:DB57 | 869 | `stage_collision_95db57` | 3 |
| $15:DEBC | 805 | `stage_collision_95debc` | 4, 13 |
| $15:E1E1 | 904 | `stage_collision_95e1e1` | 0 |
| $15:E569 | 727 | `stage_collision_95e569` | 1 |
| $15:E840 | 725 | `stage_collision_95e840` | 5 |
| $15:EB15 | 686 | `stage_collision_95eb15` | 6 |
| $15:EDC3 | 738 | `stage_collision_95edc3` | 8 |
| $15:F0A5 | 879 | `stage_collision_95f0a5` | 7 |
| $15:F414 | 7 | seven $3B bytes after level 7's largest used block number (878); the level 7 block area also has 7 more blocks at $19:E3E0. No chunk uses them | |
| $15:F41B | 111 | `stage_collision_95f41b` | 14-36 |
| $15:F48A | 495 | `stage_collision_95f48a` | 9 |
| $15:F679 | 618 | `stage_collision_95f679` | 10 |
| $15:F8E3 | 476 | `stage_collision_95f8e3` | 11 |
| $15:FABF | 262 | `stage_collision_95fabf` | 12 |
| $15:FBC5 | 1 | one $00 byte after level 12's largest used block number (261); the level 12 block area also has one more block at $19:FF38. No chunk uses it | |
| $15:FBC6 | 1082 | $FF, padding | |
| $16:8000 | 5144 | `stage_02_layer1_chunks` | 2 |
| $16:9418 | 736 | `stage_02_layer2_chunks` | 2, 13 |
| $16:96F8 | 4392 | `stage_03_layer1_chunks` | 3 |
| $16:A820 | 1936 | `stage_03_layer2_chunks` | 3 |
| $16:AFB0 | 4264 | `stage_04_layer1_chunks` | 4, 13 |
| $16:C058 | 976 | `stage_04_layer2_chunks` | 4 |
| $16:C428 | 2896 | `stage_00_layer1_chunks` | 0 |
| $16:CF78 | 1104 | `stage_00_layer2_chunks` | 0 |
| $16:D3C8 | 3072 | `stage_01_layer1_chunks` | 1 |
| $16:DFC8 | 112 | `stage_0e_layer1_chunks` | 14-26 |
| $16:E038 | 112 | `stage_0e_layer2_chunks` | 14-26 |
| $16:E0A8 | 472 | `stage_1b_layer1_chunks` | 27-34 |
| $16:E280 | 144 | `stage_1b_layer2_chunks` | 27-36 |
| $16:E310 | 624 | `stage_0c_layer1_chunks` | 12 |
| $16:E580 | 544 | `stage_0c_layer2_chunks` | 12 |
| $16:E7A0 | 200 | `stage_23_layer1_chunks` | 35 |
| $16:E868 | 5000 | `stage_0a_layer1_chunks` | 10 |
| $16:FBF0 | 184 | `stage_0a_layer2_chunks` | 10 |
| $16:FCA8 | 784 | `stage_24_layer1_chunks` | 36 |
| $16:FFB8 | 72 | $FF, padding | |
| $17:8000 | 1040 | `stage_01_layer2_chunks` | 1 |
| $17:8410 | 3856 | `stage_05_layer1_chunks` | 5 |
| $17:9320 | 528 | `stage_05_layer2_chunks` | 5 |
| $17:9530 | 3456 | `stage_06_layer1_chunks` | 6 |
| $17:A2B0 | 872 | `stage_06_layer2_chunks` | 6 |
| $17:A618 | 4512 | `stage_08_layer1_chunks` | 8 |
| $17:B7B8 | 848 | `stage_08_layer2_chunks` | 8 |
| $17:BB08 | 4056 | `stage_07_layer1_chunks` | 7 |
| $17:CAE0 | 712 | `stage_07_layer2_chunks` | 7 |
| $17:CDA8 | 4576 | `stage_0b_layer1_chunks` | 11 |
| $17:DF88 | 416 | `stage_0b_layer2_chunks` | 11 |
| $17:E128 | 4920 | `stage_09_layer1_chunks` | 9 |
| $17:F460 | 544 | `stage_09_layer2_chunks` | 9 |
| $17:F680 | 2432 | $FF, padding | |
| $18:8000 | 6840 | `stage_blocks_988000` | 2, 13 |
| $18:9AB8 | 6952 | `stage_blocks_989ab8` | 3 |
| $18:B5E0 | 5904 | `stage_blocks_98b5e0` | 8 |
| $18:CCF0 | 5800 | `stage_blocks_98ccf0` | 5 |
| $18:E398 | 6440 | `stage_blocks_98e398` | 4, 13 |
| $18:FCC0 | 448 | `stage_blocks_98fcc0` | 14-26 |
| $18:FE80 | 8 | one block ($040C four times) after `stage_blocks_98fcc0`, which no chunk uses | |
| $18:FE88 | 376 | $FF, padding | |
| $19:8000 | 7232 | `stage_blocks_998000` | 0 |
| $19:9C40 | 5816 | `stage_blocks_999c40` | 1 |
| $19:B2F8 | 5488 | `stage_blocks_99b2f8` | 6 |
| $19:C868 | 7032 | `stage_blocks_99c868` | 7 |
| $19:E3E0 | 56 | seven blocks' worth after level 7's largest used block, up to the next block table. No chunk uses them | |
| $19:E418 | 888 | `stage_blocks_99e418` | 27-36 |
| $19:E790 | 3960 | `stage_blocks_99e790` | 9 |
| $19:F708 | 2096 | `stage_blocks_99f708` | 12 |
| $19:FF38 | 8 | one all-zero block after `stage_blocks_99f708`, which no chunk uses | |
| $19:FF40 | 192 | $FF, padding | |

## Free space

| Bank | Free bytes | Where |
| --- | --- | --- |
| $12 | 2,952 | $12:8478-$12:8FFF, all $FF, between the last layout and the first screen table |
| $13 | 0 | screens fill the bank |
| $14 | 0 | screens fill the bank |
| $15 | 6,672 inside, 1,082 at the end | $15:8F80-$15:8FFF (128), $15:B770-$15:BFFF (2,192), $15:C700-$15:D7FF (4,352), $15:FBC6-$15:FFFF (1,082); all $FF |
| $16 | 72 | $16:FFB8-$16:FFFF |
| $17 | 2,432 | $17:F680-$17:FFFF |
| $18 | 376 | $18:FE88-$18:FFFF |
| $19 | 192 | $19:FF40-$19:FFFF |

Why these are padding: each run lies after a structure whose length is fixed by the walk, and before the next structure start or the bank end. Nothing reads them:

- The only references into the banks are the 333 table words (see "Other references"), and each points at a structure start.
- Every read from a structure is its start plus an index, and every index stays inside the lengths above. The exceptions are the level 2 words above: they read $98:9F70-$98:BEF7, $98:E930-$98:EFB7 and $95:DBEE-$95:DFDE, inside other tables and not in any run.

The 6,672 unreached bytes of $15 are the three inner runs: after the boss intro screens ($15:8F80), after `stage_blocks_95b230` ($15:B770) and after `stage_24_layer1_screens` ($15:C700). The next structures start on round addresses ($15:9000, $15:C000, $15:D800).

The 8 bytes before the end run of $18 ($040C four times) and of $19 (eight $00) have the size of one block each, right after the last block table of the bank. No chunk uses them, so they are not part of an asset, and the runs after them are padding.

## Other references

Each possible way to name an address in $12-$19 was checked. None is used besides the nine tables.

- Long operands: no traced instruction in banks $00-$0F has a long operand into $12-$19 or $92-$99.
- `[dp]` pointers: there are 67 `[dp]` instructions. Their bank bytes come from `spc_upload_table` (banks $09-$0C), the decompression headers at $86:F6F7 (banks $9A-$AA), `data_0D8000` and its lists (banks $8D-$91; every run of long pointers from each list start was walked), `#$7E`, `#$7F`, `#$85`, $0B94 (`stage_collision_ptrs`) and the loader's own $12/$1A/$22.
- Data bank: the tracer sees $86, $85, $84, $80, $00, $7E, $7F, $8D, $AF, and $92-$99 only from $1FAF or $0B97/$0B9A, which come from the block tables.
- `MVN`/`MVP`: source banks $00, $7F, $86 and $8C.
- DMA and HDMA source banks: immediates $7E, $7F, $85, $86, $00; and bank bytes from records at $86:98C5 ($AB-$AF, $7F, $09), $86:9AB4 ($AC, $03), $86:A1D5 ($AB, $AC) and the sprite frames in bank $05 ($AD, $AE, $AF, $8C, $7F).
- The 11 traced 8-bit immediates `#$92`-`#$97` in banks $00-$08 are constants:

| Site | Instruction | What it is |
| --- | --- | --- |
| $00:A352 | `ADC #$93` | sound number ($93 + 0-3) for `apu_queue_sound_long` |
| $04:A4E2 | `ADC #$93` | sound number ($93 + 0-3) for `apu_queue_sound_at_object_long` ($00:88A2) |
| $01:8EB5 | `LDA #$97` | low byte of sprite set $A597 (`sprite_set_player`), stored to +$31 with `#$A5` to +$32 |
| $01:986D | `CMP #$96` | compares the counter at +$57 |
| $03:F84C | `LDA #$96` | message number for `text_box_task_start` |
| $01:E507, $03:998A, $03:A206, $03:A3C0, $07:82E8 | `LDA #$96`, `#$93`, `#$97`, `#$95`, `#$97` | stored to +$16, the animation number that `object_anim_start` ($04:8F07) looks up in the 176-entry table at $AF:A000 |
| $08:A7A2 | `LDA #$92` | stored to +$10, next to +$11 (attributes) and +$12; for it to be a bank byte, a long pointer would have to start at +$0E, which is the on-screen flag |

- Five 16-bit immediates in $0092-$0099 are constants, not pointers: $02:EC30 and $08:BF8B `#$0098` stored to camera $1E90, $08:BF7B `#$0098` stored to object +$14, $04:8134 `ADC #$0098`, and $04:B70A `LDX #$0092`.

- Wider scan: the bank bytes $12-$19 and their $5x/$Dx mirrors were scanned for as well and found six chance matches: $00:8B29, $00:CF8F and $02:C674 (untraced fragments) and $06:E871, $06:EC12 and $06:EC1C (camera region records). None is a reference.
- Untyped 3-byte values: a scan of every untyped `db` byte in banks $00-$0F (all offsets) finds 628 windows of the form $92xxxx-$99xxxx with a middle byte of $80 or more, outside the nine tables (bank $00 4, $01 1, $04 12, $05 125, $06 145, $0C 25, $0D 182, $0E 36, $0F 98). They are constants, because no reader above can take a bank byte from them. Ten of them equal a structure start, each by chance inside a structure with another layout: $05:853F, $05:8980, $05:90DF and $05:9482 (stage object list entries, 7 bytes each), $06:A746 (records of a $1Exx RAM address and a value, in the $86:A6DE records) and $06:E154-$06:E174 (five windows over 4-byte records of two bytes and a word, $948B being the word).

## Shift verdicts

The method is in [shift_blockers.md](shift_blockers.md). Each bank is built with `python -m tools.shift_build --at '$BB:8000'` and compared with the ROM: the bank's bytes from the insert to the removed byte move one later, every table entry into that range grows by exactly one, and the only other changed bytes are the header checksum ($00:FFDC-$00:FFDF).

| Bank | Result | Removed byte | Table entries grown | Verdict |
| --- | --- | --- | --- | --- |
| $12 | built | $12:8FFF, the last $FF of the gap before the screens | 74 (every layout) | shiftable before $12:9000; the screens stay |
| $13 | refused: no free byte, and the last bytes are not an upload payload | | | not shiftable |
| $14 | refused, same reason | | | not shiftable |
| $15 | built | $15:FFFF | 78 | shiftable |
| $16 | built | $16:FFFF | 61 | shiftable |
| $17 | built | $17:FFFF | 13 | shiftable |
| $18 | built | $18:FFFF | 38 | shiftable |
| $19 | built | $19:FFFF | 31 | shiftable |

0 bad and 0 missed entries in every build. Banks $13 and $14 have no free byte. A cascade would push the last byte of a screen table into the next bank, but the screens are read with `LDA [$18],Y` and a 16-bit Y: past $FFFF the read goes to $xx:0000 of the next bank, which is not ROM. So the cascade that works for the sound banks is unsound here.

`test_real_rom_shift_each_stage_bank` in `tests/test_shift_build.py` proves each shift with the strict classifier. The six ROMs are kept as `build/shifted_BB.sfc`. The all-bank ROM, with an insert in every stage bank that has room, plays the test movies the same as the original ([rom_facts.md](rom_facts.md), "Playing a shifted ROM").
