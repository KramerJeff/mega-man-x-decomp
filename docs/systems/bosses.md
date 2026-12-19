# Bosses

Phase 3c wave 18 (2026-12-18) named every boss handler. A boss is an enemy handler that calls `boss_defeat_step` or sets `wram_sigma_progress` ($1F7B). The eight Maverick bosses get the Maverick's name, from the level they run in and the weapon that level awards (`stage_banks.md`, "Which stage each level is"). The four last bosses of the Sigma stages keep `boss_NN` by enemy type, because no text or table in the ROM that the code reads names them. Helpers that one boss uses carry its prefix (`storm_eagle_pick_next_action`, `boss_65_shake_timer`). Lists, slots and the enemy helpers are in `objects.md`; ordinary enemies are in `enemies.md`.

| Type | Handler | Levels (stage lists) | Weapon awarded | File |
| --- | --- | --- | --- | --- |
| $07 | `boss_launch_octopus` | 1, 11 | slot 1 (Homing Torpedo) | `asm/bank_01.asm` |
| $0A | `boss_sting_chameleon` | 2, 11 | slot 2 (Chameleon Sting) | `asm/bosses/sting_chameleon.asm` |
| $14 | `boss_armored_armadillo` | 3, 11 | slot 3 (Rolling Shield) | `asm/bosses/armored_armadillo.asm` |
| $0C | `boss_flame_mammoth` | 4, 11 | slot 4 (Fire Wave) | `asm/bosses/flame_mammoth.asm` |
| $52 | `boss_storm_eagle` | 5, 10 (spawned by enemy type $48 and $1D08 type $20) | slot 5 (Storm Tornado) | `asm/bosses/storm_eagle.asm` |
| $31 | `boss_spark_mandrill` | 6, 11 | slot 6 (Electric Spark) | `asm/bosses/spark_mandrill.asm` |
| $05 | `boss_boomer_kuwanger` | 7, 9 | slot 7 (Boomerang Cutter) | `asm/bosses/boomer_kuwanger.asm` |
| $02 | `boss_chill_penguin` | 8, 10 | slot 8 (Shotgun Ice) | `asm/bank_01.asm` |
| $63 | `boss_63` | 9 | none; sets `wram_sigma_progress` to 1 | `asm/bank_02.asm` |
| $5D | `boss_5d` | 10 | none; sets it to 2 | `asm/bosses/boss_5d.asm` |
| $61 | `boss_61` | 11 (spawned by enemy type $62) | none; sets it to 3 | `asm/bosses/boss_61.asm` |
| $65 | `boss_65` | 12 | none; sets it to 4, which leads to the ending | `asm/bosses/boss_65.asm` |

A Maverick in a Sigma stage (levels 9-11) is a rematch: `boss_exit_if_beaten` only acts below level 9, and `boss_defeat_award_weapon` awards nothing from level 9 up. When a bank $03, $07 or $08 Maverick dies there it plays a song and sends sound command $F5: song $1A for `boss_boomer_kuwanger` (level 9), $1B for `boss_storm_eagle` (level 10) and $1C for the others (level 11).

## How a Maverick fight runs

The five Mavericks in banks $07 and $08 and `boss_armored_armadillo` share this shape (each has the four states, the health fill and the songs below); the two in bank $01 were not checked step by step.

- State 0 (wait): on the first frame, `boss_exit_if_beaten` deletes the boss (keeping its stage record) when the level's weapon is already owned, so a beaten Maverick's room is empty; otherwise it holds the player (`player_set_sub_state_1e`), and when `$1F26` is set plays song $2E. After $3C frames it calls `enemy_init_common`.
- State 2 (entrance): a few sub-states move it into the room, then the health bar fills: sound $0C and one more health point at a time, up to $20. Then it plays song $1E (when `$1F26` is set), frees the player (`player_clear_sub_state`) and goes to state 4. `boss_storm_eagle` also sets the camera limits `$1E5E`/`$1E60` to the 512 pixels around the room at this point.
- State 4 (fight): a sub-state table picks the attacks; most of them start with `object_face_player`. `enemy_test_player_shots` takes the hits: bit 7 of the health byte +$27 is the hit flag, sound $13 plays, the palette bits of +$11 blink for a while, and some shot types get a reaction of their own (below). `enemy_contact_damage` hurts the player on touch.
- State 6 (defeat): when the health reaches 0 it sets `wram_player_invulnerable` and `$1F0C`, then runs `boss_defeat_step` every frame. That routine holds the lists, freezes the player, flashes, spawns explosions and, in `boss_defeat_award_weapon`, gives the weapon of the level and starts the stage exit. When it returns negative the boss deletes itself.

### Weapon reactions

The hit code tests `$1F1D`, the type of the player shot that hit (`weapons.md`: a weapon's plain shot is type slot + 6, its charged shot slot + $0F):

| Boss | Shot types | Weapon | Reaction |
| --- | --- | --- | --- |
| `boss_launch_octopus` | $0D, $16 | slot 7 | runs a routine that spawns a $1928 type 7 object (`obj_1928_type_07`, bank $08) |
| `boss_sting_chameleon` | $0D, $16 | slot 7 | fight sub-state $0C |
| `boss_armored_armadillo` | $0C, $15 | slot 6 | a $B4-frame timer (and reactions to the charged buster types 1-3) |
| `boss_flame_mammoth` | $0D, $16 | slot 7 | counts +$36 down by one while it is not 0 |
| `boss_storm_eagle` | none | | |
| `boss_spark_mandrill` | $0E, $17 | slot 8 | fight sub-state $0A (spawns a $1928 type 6 object, sound $4C); the charged buster types 1-3 during sub-state 4 step 2 send it to sub-state 8 |
| `boss_boomer_kuwanger` | 7, $10 | slot 1 | a longer stun ($18 frames instead of $10) and animation 4 instead of 3 |
| `boss_chill_penguin` | $0A, $13 | slot 4 | sub-state $0A step 2 and sound $4A instead of $13 |

## The Mavericks

### Launch Octopus (`boss_launch_octopus`, type $07)

Level 1, rematch in level 11. In `asm/bank_01.asm` ($01:C433-$01:CB05). It spawns enemy shot $1D (`enemy_shot_type_1d`, bank $07), enemy shot $1E (`enemy_shot_type_1e`, bank $07), enemy type 8 and $1928 type 7 (`obj_1928_type_07`, bank $08, from the slot 7 reaction), holds and releases the player with `player_set_sub_state_16` and `player_set_sub_state_8`, and calls `player_take_damage`. `launch_octopus_anim_start` starts an animation from $06:C61B (+5 when +$36 is set).

### Sting Chameleon (`boss_sting_chameleon`, type $0A)

Level 2, rematch in level 11. In `asm/bosses/sting_chameleon.asm`. State table: wait, entrance, fight, defeat. It calls `bg2_scroll_slide_in_long`. The fight has seven sub-states. Several of them call `sting_chameleon_fade_palette`, which moves each colour of the 16 at `wram_palette_buffer` + $1A0 one step per channel up toward the colour at + $180, and `sting_chameleon_build_hdma_table`, which writes eight HDMA entries of $20 lines each into `wram_hdma_table_next`, all pointing at $C7AF + 2 × a phase in +$36 that runs 0-$1F. `sting_chameleon_player_zone` swaps four hitboxes ($C79F, $C7A3, $C7A7, $C7AB) in turn and returns 1-4 for the first that overlaps the player (0 for none); `sting_chameleon_test_player_near` tests hitbox $C77B. It fires enemy shot $11 (`enemy_shot_type_11`, bank $07): one from fight sub-state 6, and three at a time from code that a fight state jumps to, which aims them with `angle_between_points` from 48 pixels below it (sound $79). Fight sub-state $0A uses the zone tests and contact damage (sound $7C).

### Armored Armadillo (`boss_armored_armadillo`, type $14)

Level 3, rematch in level 11. In `asm/bosses/armored_armadillo.asm` ($03:B144-$03:BBD1), with `enemy_shot_type_04`. Its first state deletes it when `boss_exit_if_beaten` says the level's boss is beaten, holds the player (`player_set_sub_state_1e`), shakes the camera and waits $3C frames, loads palette set $1F0, throws four block debris bursts around itself (`armored_armadillo_spawn_block_debris`, four $1928 type $2B pieces from $06:C9D8 and one type $22) and applies tile patch 0. The fight state has five sub-states; it reacts to the type of the shot that hit (`$1F1D` 1-3, $0C, $15), starts a $B4-frame timer for shot types $0C and $15, sees incoming player shots within $50 × $24 pixels (`armored_armadillo_detect_player_shot`, 75% chance to react) and steps back 2 pixels a frame (`armored_armadillo_step_back`). `armored_armadillo_anim_start` picks its animation from $06:C95D. At 0 health it sets `wram_player_invulnerable` and `$1F0C`, then runs `boss_defeat_step`; from level 9 up it also plays song $1C. It fires enemy shot 4 (`enemy_shot_type_04`: flies straight with animation 2 or 3, contact damage).

### Flame Mammoth (`boss_flame_mammoth`, type $0C)

Level 4, rematch in level 11. In `asm/bosses/flame_mammoth.asm`. States: wait, entrance, fight, and defeat (two entries of its state table point at the defeat code). The fight has four sub-states: a jump that lands with sound $4D and a vertical camera shake; one that fires enemy shot $21; one that fires enemy shot $20 (`enemy_shot_type_20`, `enemy_shot_type_21`, both in bank $07); and one with sound $A1 that applies a tile patch. It also spawns enemy type $0E and in one place puts the player into sub-state $36 (`player_set_sub_state_36`).

### Storm Eagle (`boss_storm_eagle`, type $52)

Level 5, rematch in level 10. In `asm/bosses/storm_eagle.asm`. Not in a stage list: enemy type $48 and $1D08 type $20 spawn it. Its entrance places it at the top edge of the screen, camera X + $D0, with Y speed $FF00 and sound $58, and it lands before the health bar fills. The fight has four sub-states, each picking the next at random with `storm_eagle_pick_next_action` (weights from $06:D41B, a row per sub-state): flying moves with sound $0E; one fires enemy shot $24 (`enemy_shot_type_24`, bank $07); one spawns enemy type $55, which spawns enemy type $56 (`enemy_type_55`, `enemy_type_56`); and it spawns $1928 type $29 objects (`obj_1928_type_29`, bank $03). Its hitbox is $D407 and its sprite set `data_05B32E`.

### Spark Mandrill (`boss_spark_mandrill`, type $31)

Level 6, rematch in level 11. In `asm/bosses/spark_mandrill.asm`. The fight has six sub-states: sub-state 0 shakes the camera and fires two enemy shots $28 (`enemy_shot_type_28`, bank $08, sound $44); sub-states 2, 6 and $0A land with sound $4D and a vertical shake; sub-state 4 probes the tiles ahead three times and moves along X with a horizontal shake, with contact damage and `player_set_sub_state_36`; sub-state 8 falls back with the accel helpers after a charged buster hit. Sub-state $0A is the Shotgun Ice reaction (above).

### Boomer Kuwanger (`boss_boomer_kuwanger`, type $05)

Level 7, rematch in level 9. In `asm/bosses/boomer_kuwanger.asm`. Variant `boomer_kuwanger` (below). Its entrance moves it in steps of 16 pixels across and then down. The fight has five sub-states:

- 0: faces the player, sound $53, spawns a $1928 type $34 object (`obj_1928_type_34`, bank $07), and moves along X until it touches a wall or a timer runs out; `BOOMER_KUWANGER_DASH_FRAMES` counts those frames, and when it is 9 or more the next move comes from $06:C5B3 instead of $06:C5A3.
- 2: throws enemy shot $1B (`enemy_shot_type_1b`, bank $03, the shot that keeps turning toward the player).
- 4: moves along X with the terrain, with sound $50; it repeats while `BOOMER_KUWANGER_REPEAT_COUNT` is not 0, counting it down. Sub-state 8 sets that count to 6-13 on a 6-in-16 chance when the health is below $11.
- 6: holds the player (`player_set_sub_state_16`, sound $52). The handler also calls `player_take_damage` and `player_set_sub_state_8`.
- 8: the knock-back after a hit, then a random next sub-state.

`boomer_kuwanger_anim_start` starts the animation from $06:C597 (+7 while +$35 is set).

### Chill Penguin (`boss_chill_penguin`, type $02)

Level 8, rematch in level 10. In `asm/bank_01.asm` ($01:B516 on). It fires enemy shot $1A (`chill_penguin_fire_on_frame` and `chill_penguin_spawn_shot`) and enemy shot 6, spawns item type $12 (`item_type_12`, bank $07) and $1928 type 8 debris (`object_spawn_debris_burst`), and picks its moves with `chill_penguin_pick_next_action` (table $06:C45B).

## The Sigma stage bosses

### `boss_63` (type $63)

Level 9 (one), in `asm/bank_02.asm` ($02:DB7D-$02:E291). It calls `boss_exit_if_beaten` (which does nothing from level 9 up), holds the player during its entrance and fills its health with sound $0C, plays songs $23 and $24, fires enemy shot $2B and spawns $1928 type $3C. While it dies it freezes the player and spawns random explosions with a vertical shake (sound $21). At the end it stores 4 in `$1F10` and 1 in `wram_sigma_progress`.

Wave 19 named its helpers. `boss_63_follow_rail` probes the tile 16 pixels up and 8 pixels to the side (-8 for a positive X speed, +8 for a negative one, 0 when still): on tile class $14 or $16 (not the class it saw last, kept in +$3D) it turns from climbing (sub-state 4) to moving in X (sub-state 6, X speed from $06:D6A2 + +$3E, negated for class $16), and from any other sub-state back to climbing (Y speed the negated table value). `boss_63_test_attack` counts the boss's enemy shots $2B with `enemy_shot_table_collect_same_type` (it sets its own type to $2B for the count) and, with fewer than four alive, Y below $017A and the player within $20 in Y, saves the sub-state in +$03 and goes to sub-state $0A with +$35 = $20. `boss_63_spawn_obj_1928_3c` places a $1928 type $3C at the point from $06:D68C and $06:D692 picked by +$3A and +$3B, with the boss's animation, attributes and tile base. On death `boss_63_table_7fd000_clear` clears $7F:D000-$7F:D0DF and `boss_63_spread_from_middle` and `boss_63_spread_from_middle_by_8` move the two halves of that table apart by one and eight bytes, filling the middle with +$0C ORed with $E0, the same fade as `enemy_69_spread_from_middle`. `enemy_shot_table_collect_same_type` ($02:E184) is the enemy-shot member of the bank $04 `*_collect_same_type` family: it writes the slot addresses of enemy shots whose type equals this object's type from $0000 and returns twice the count in Y.

### `boss_5d` (type $5D)

Level 10 (one). In `asm/bosses/boss_5d.asm`. It is the controller of a fight against three parts. State 0 loads palette set $112, sets `wram_stage_gfx_variant` to 8, holds the player and plays song $23; once the player is past X $1400 it locks the camera there, spawns the parts, enemy types $5E, $5F and $60 (`enemy_type_5e` fires enemy shot $26 with `enemy_5e_spawn_shot_26`; `enemy_type_60` applies tile patches), steps through palette sets $B8-$BE, fills its health with sound $0C, frees the player and plays song $24. State 2 waits until `$1F3F`, `$1F40` and `$1F41` (one byte per part, written by the parts) ANDed together are $80, then applies tile patch 2. State 4 freezes the player, shakes the camera with random explosions (`object_spawn_effect_random`), and works the 224-byte table at $7F:D000 with `table_7fd000_clear`, `table_7fd000_spread_from_middle` and `table_7fd000_spread_8_from_middle` (the two spread routines move the bytes outward from the middle with block moves and write +$3D ORed with $E0 into the one or eight middle bytes); then it counts `wram_coldata_red`, `_green` and `_blue` down every second frame, and at 0 sets `wram_stage_exit` and `wram_sigma_progress` = 2.

### `boss_61` (type $61)

Level 11, spawned by enemy type $62 (one in level 11), which slides BG2 in (`enemy_62_anchor_bg2` makes itself the BG2 anchor object) and watches the sub-state of the slot in its +$35 (`enemy_62_test_link_sub_state_0c`, `enemy_62_test_link_sub_state_0e`, `enemy_62_test_link_sub_state_10`). In `asm/bosses/boss_61.asm`, with `enemy_shot_type_2a`, which it fires. `boss_61_hit_flash_step` runs the hit flash on +$3C: step 2 sets +$28 to 5, plays sound $13 and starts a $3C-frame timer; step 4 blinks until the timer or the player's health runs out and restores the palette with `boss_61_load_palette` (palette set $19C while the player has health). `boss_61_test_near_link` is Z clear when the slot in +$37 is within 2 pixels in X. Its defeat is the same table fill and colour fade as `boss_5d`'s, ending with `wram_stage_exit` and `wram_sigma_progress` = 3.

### `boss_65` (type $65)

Level 12 (one). In `asm/bosses/boss_65.asm`, with `obj_1928_type_43`. Ten states: it freezes the player and sends a sound command, runs an intro, puts the player into sub-state $3A, and fights in state $0A; when that health runs out it runs `boss_defeat_step`, loads new graphics (`stage_gfx_load_task_start_long`), spawns $1928 type $43 and two enemy type $6B objects (which the player can stand on: `enemy_type_6b` calls `object_platform_collide_player` and fires enemy shot $30), and fights again in states $0E-$12. Over the fight it fires enemy shots $2C, $2D, $31 and $32, spawns enemy type $26 and $1928 type $3E, starts the screen effect of `obj_1928_type_2a_spawn_long`, and uses player sub-states $1E, $34 and $3A. `boss_65_shake_timer` counts +$39 down and starts a horizontal camera shake every $F0 frames; `boss_65_spawn_effect_random` spawns an explosion at a random point in a 64 × 64 box around it. At the end it stores 4 in `wram_sigma_progress`.

## Variant

`boss_boomer_kuwanger` reuses the sprite set word (+$31, +$32) and never calls `object_queue_sprite_tiles`, so it gets the variant `boomer_kuwanger` (`config/structs.yaml`), which drops `OBJ_SPRITE_SET`, with a `direct_pages` hint at $07:8A7E:

- `BOOMER_KUWANGER_DASH_FRAMES` (+$31): cleared when a dash starts and counted up every frame of it; read to pick the next move.
- `BOOMER_KUWANGER_REPEAT_COUNT` (+$32): cleared at the start, set to 6-13 in sub-state 8 when the health is low, and counted down by one at a time in sub-state 4, which repeats until it is 0.

The other bosses keep their own bytes above +$32 (no `obj` field there) or use `obj` fields with their normal meaning, except `boss_65` and `obj_1928_type_43`, which keep another slot in +$0C (`OBJ_SPAWN_FLAG_ADDR`) and read it as `(+$0C),y`. They get no variant, by the same rule as the other code-spawned objects that do this (`enemies.md`, "Variants").

## Bank $01 boss states and helpers named in Wave 21

- `boss_chill_penguin`: `chill_penguin_state_intro` ($01:B581), `chill_penguin_intro_finish` ($01:B61E), `chill_penguin_sub_idle` ($01:B6FF), `chill_penguin_idle_wait` ($01:B786), `chill_penguin_sub_action_1` ($01:B796), `chill_penguin_action_1_wait` ($01:B882), `chill_penguin_sub_action_2` ($01:B88E), `chill_penguin_action_2_wait` ($01:B92F), `chill_penguin_sub_action_3` ($01:B93B), `chill_penguin_action_3_anim` ($01:B97A), `chill_penguin_action_3_wait` ($01:B9F0), `chill_penguin_sub_action_4` ($01:B9FC), `chill_penguin_action_4_wait` ($01:BAB3), `chill_penguin_sub_action_5` ($01:BABF); embedded handlers `enemy_shot_06_move_x` ($01:BC7C) and `obj_1928_08_fall_and_delete` ($01:BF05).
- `boss_launch_octopus`: `launch_octopus_state_intro` ($01:C498), `launch_octopus_sub_action_1` ($01:C5ED), `launch_octopus_sub_action_2` ($01:C69E), `launch_octopus_sub_action_3` ($01:C8C6), `launch_octopus_action_3_init` ($01:C8D1), `launch_octopus_sub_action_4` ($01:C93E), `launch_octopus_action_4_init` ($01:C949), `launch_octopus_spawn_torpedoes` ($01:CA55, spawns enemy shot type $1E), `launch_octopus_tick_phase_timer` ($01:CAB7, counts down +$0C, starts anim 4 and spawns `obj_1928` type $07).

## Bank $01 boss states named in Wave 23

- `boss_chill_penguin`: `chill_penguin_intro_fall` ($01:B594), `chill_penguin_intro_land` ($01:B5AD), `chill_penguin_intro_spawn_item` ($01:B5CA), `chill_penguin_idle_init` ($01:B70A), `chill_penguin_action_1_wait_jump` ($01:B826), `chill_penguin_action_1_fall` ($01:B84C), `chill_penguin_action_1_land` ($01:B86B), `chill_penguin_action_2_anim` ($01:B8CC), `chill_penguin_action_3_jump_init` ($01:B94C), `chill_penguin_action_3_jump_rise` ($01:B989), `chill_penguin_action_3_land` ($01:B9D9), `chill_penguin_action_4_start_breath` ($01:BA4E), `chill_penguin_action_4_breath_1` ($01:BA6B), `chill_penguin_action_4_breath_2` ($01:BA95), `chill_penguin_action_5_hop_init` ($01:BADC), `chill_penguin_action_5_hop_fall` ($01:BB0A), `chill_penguin_action_5_slide` ($01:BB34), `chill_penguin_state_defeat` ($01:BB57); embedded `enemy_shot_06_fall_bounce` ($01:BC60).
- `boss_launch_octopus`: `launch_octopus_intro_init` ($01:C4A9), `launch_octopus_intro_descend` ($01:C4C8), `launch_octopus_intro_fill_bar` ($01:C4F5), `launch_octopus_intro_finish` ($01:C51A), `launch_octopus_action_1_init` ($01:C5FC), `launch_octopus_action_1_fire_1` ($01:C629), `launch_octopus_action_1_fall` ($01:C643), `launch_octopus_action_1_land` ($01:C66E), `launch_octopus_action_4_fire` ($01:C957), `launch_octopus_intro_restore_anim` ($01:C986).

## Bank $01 boss states named in Wave 24

- Chill Penguin: `chill_penguin_state_init` ($01:B523), `chill_penguin_intro_fill_health` ($01:B5EF), `chill_penguin_state_active` ($01:B629), `chill_penguin_idle_step` ($01:B721), `chill_penguin_action_1_init` ($01:B7A7), `chill_penguin_action_1_rise` ($01:B7EB), `chill_penguin_action_2_init` ($01:B89B), `chill_penguin_action_2_slide` ($01:B8E1), `chill_penguin_action_3_fall` ($01:B9A8), `chill_penguin_action_4_init` ($01:BA0B), `chill_penguin_action_5_init` ($01:BAD0).
- Launch Octopus: `launch_octopus_state_init` ($01:C440), `launch_octopus_state_active` ($01:C53A), `launch_octopus_action_1_wait` ($01:C68E), `launch_octopus_action_2_init` ($01:C6AF), `launch_octopus_action_2_rise` ($01:C6F3), `launch_octopus_action_2_pull` ($01:C750), `launch_octopus_action_2_drain` ($01:C7BB), `launch_octopus_action_2_ascend` ($01:C87B), `launch_octopus_action_2_fall` ($01:C8AC), `launch_octopus_action_3_spawn` ($01:C8DC), `launch_octopus_action_3_wait` ($01:C932), `launch_octopus_action_4_wait` ($01:C97A), `launch_octopus_intro_drop` ($01:C9A7), `launch_octopus_state_defeat` ($01:C9D4).

## Bank $02 boss states named in Wave 25

- `boss_63`: `boss_63_state_init` ($02:DB8A), `boss_63_state_intro` ($02:DBEF), `boss_63_intro_setup` ($02:DBFB), `boss_63_intro_fill_health` ($02:DC0A), `boss_63_intro_wait` ($02:DC48), `boss_63_state_active` ($02:DC6A), `boss_63_sub_choose_phase` ($02:DCF1), `boss_63_sub_aim_attack` ($02:DD38), `boss_63_sub_wait_timer` ($02:DDB1), `boss_63_sub_descend` ($02:DDBF), `boss_63_sub_move_rail` ($02:DE05), `boss_63_sub_lower_to_y100` ($02:DE24), `boss_63_sub_attack_hold` ($02:DE94), `boss_63_sub_rise_to_y0e0` ($02:DF39), `boss_63_sub_open_core` ($02:DF56), `boss_63_state_defeat` ($02:DF86), `boss_63_defeat_hold` ($02:DF97), `boss_63_defeat_shake` ($02:DFCB), `boss_63_defeat_fade_setup` ($02:E003), `boss_63_defeat_fade_white` ($02:E03F), `boss_63_defeat_fade_out` ($02:E085), `boss_63_defeat_finish` ($02:E0A1).

## Bank $03 Armored Armadillo states named in Wave 27

- `boss_armored_armadillo`: `armored_armadillo_state_init` ($03:B151), `armored_armadillo_state_intro` ($03:B1FC), `armored_armadillo_intro_fall` ($03:B20F), `armored_armadillo_intro_bounce` ($03:B23D), `armored_armadillo_intro_pose` ($03:B277), `armored_armadillo_intro_fill_health` ($03:B294), `armored_armadillo_intro_wait` ($03:B2C6), `armored_armadillo_state_active` ($03:B2E8), `armored_armadillo_sub_roll_dispatch` ($03:B3E4), `armored_armadillo_roll_init` ($03:B3F9), `armored_armadillo_roll_curl` ($03:B416), `armored_armadillo_roll_drop` ($03:B441), `armored_armadillo_roll_bounce` ($03:B468), `armored_armadillo_roll_charge` ($03:B493), `armored_armadillo_roll_ricochet` ($03:B4FE), `armored_armadillo_roll_uncurl_fall` ($03:B5A9), `armored_armadillo_roll_land` ($03:B5E2), `armored_armadillo_sub_idle_dispatch` ($03:B5F5), `armored_armadillo_idle_init` ($03:B600), `armored_armadillo_idle_wait` ($03:B60E), `armored_armadillo_idle_guard` ($03:B682), `armored_armadillo_sub_fire_dispatch` ($03:B69D), `armored_armadillo_fire_init` ($03:B6A8), `armored_armadillo_fire_step` ($03:B6BE), `armored_armadillo_fire_guard` ($03:B75C), `armored_armadillo_sub_release_dispatch` ($03:B784), `armored_armadillo_release_init` ($03:B78F), `armored_armadillo_release_fire` ($03:B7A5), `armored_armadillo_release_wait` ($03:B816), `armored_armadillo_sub_shock_dispatch` ($03:B826), `armored_armadillo_shock_init_short` ($03:B839), `armored_armadillo_shock_init_strip` ($03:B848), `armored_armadillo_shock_fall` ($03:B878), `armored_armadillo_shock_recover` ($03:B897), `armored_armadillo_shock_strip_armor` ($03:B8C0), `armored_armadillo_shock_anim` ($03:B8E3), `armored_armadillo_state_defeat` ($03:B908), `armored_armadillo_spawn_armor_pieces` ($03:BACA).
