# Weapons

How the player picks a weapon, charges, fires and pays energy, and the player shot objects. The code is in bank $01: `asm/weapons/fire.asm` ($01:93B2-$01:953F), `asm/weapons/charge.asm` ($01:97D2-$01:98FB), `asm/weapons/switch.asm` ($01:99D3-$01:9A6F) and `asm/weapons/shots.asm` ($01:A228-$01:A7A2). The bank $03 shot handlers are in `asm/weapons/shots_bank_03.asm` ($03:898E-$03:A604). The player fields are in [player.md](player.md), the shot list in [objects.md](objects.md).

## Slots and energy

`PLAYER_WEAPON` (+$33, `wram_player_weapon`) holds the slot × 2. Slot 0 is the buster; slots 1-8 are the eight Maverick weapons, one per level (slot = level; `boss_exit_if_beaten` and `weapons_all_owned` read the word of the level's slot). The weapon of each slot is in the level table in [stage_banks.md](stage_banks.md) and in [bosses.md](bosses.md). Each of slots 1-8 has a word in `wram_weapon_energy` ($1F87 + 2 × (slot - 1)):

| Bits | Meaning |
| --- | --- |
| 0-13 | Energy in 1/256 units. Full is $1C00 (28 units). |
| 14 | Owned. The pause menu and `player_weapon_switch` skip a slot without it. |
| 15 | Set again on every write (the code ORs in $C000). |

Weapon energy items add whole units: `item_weapon_energy` ([objects.md](objects.md)) adds 8 units for parameter 0 and 2 otherwise to the selected weapon, one unit every 4 frames with the game held. With the buster selected or the selected weapon full, `weapon_energy_refill_owned` pours the units into the owned weapons in slot order instead.

## Selection (`player_weapon_switch`)

Called by `player_update` every frame. It does nothing during a stage exit, while any player shot is alive (`PLAYER_SHOT_COUNT`), while $1F31 is set, or in sub-states $18 and $42. Then:

- both weapon actions held (bits 5 and 4 of the held low byte, [input.md](input.md)): the buster, with $1F12 = 4;
- the left weapon action pressed: the previous owned slot (slot 1 goes to the buster, the buster wraps to slot 8);
- the right weapon action pressed: the next owned slot (slot 8 wraps to the buster).

For a new Maverick weapon it sets the attribute palette bits, clears $1F12 and queues VRAM list $3E + `PLAYER_WEAPON` (the weapon's tiles). For any change it sets `PLAYER_SHOT_LIMIT` from the byte table at $06:BAB8 (slots 0-8: 3, 2, 1, 1, 6, 1, 3, 3, 1) and loads palette set $40 + `PLAYER_WEAPON` at $30 and $100 + `PLAYER_WEAPON` (`player_load_weapon_palette` loads only the second).

## Charge (`player_charge_update`)

Called by `player_main`. Fields:

| Field | Offset | RAM name |
| --- | --- | --- |
| `PLAYER_CHARGE_TIMER` | +$57 | `wram_charge_timer` |
| `PLAYER_CHARGE_STATE` | +$58 | `wram_player_charge_state` ($0C00) |
| `PLAYER_SHOT_LEVEL` | +$59 | |
| `PLAYER_CHARGE_FLASH_TIMER` | +$5A | |
| `PLAYER_CHARGE_LEVEL` | +$5B | `wram_charge_level` |

It does nothing while `PLAYER_CHARGE_SHOT_COUNT` is non-zero or the health is 0. It drops any charge when a Maverick weapon is selected without the arm upgrade (bit 1 of `wram_upgrade_flags`), when +$7C is set, or during a stage exit. While a level is set it flashes the palette every 2 frames (palette set $136 or $138 from $06:BAD2, or the weapon's own). It does not step while `PLAYER_SCRIPT_HOLD` is set.

| State | What happens |
| --- | --- |
| 0 | Shot action held: state 2, timer $B4. |
| 2 | Released: back to 0. Held: the timer counts down; at $96 (30 frames) state 4, level 3, charge sound 3 (bit 6 of +$87 marks it as playing), and `player_spawn_charge_effect` starts the $0C98-list type 1 object (`charge_effect_update`). |
| 4 | Held: the timer counts on to 0; at $50 (100 frames held) level 2; with the arm upgrade, at 1 (179 frames) level 1. Released: sound $17 stops the charge sound, and unless `player_test_shot_blocked` says the sub-state is $0E, $16, $18, $22, $2E, $36 or $42, `PLAYER_SHOT_LEVEL` = the byte at $06:BA71 + level. Then back to 0. The release code also picks level 4 when `PLAYER_CHARGE_SHOT_COUNT` is non-zero, but the routine has already returned at its start in that case, so level 4 is never used. |

Steps inside the routine: `player_charge_wait_hold` ($01:984A), `player_charge_level_1` ($01:9859), `player_charge_level_2` ($01:988A).

| Level | `PLAYER_SHOT_LEVEL` | Buster shot type |
| --- | --- | --- |
| none | 0 | 0 |
| 3 (30 frames) | 2 | 1 |
| 2 (100 frames) | 8 | 3 |
| 1 (179 frames, arm) | 4 | 2, plus type $1D |
| 4 (not reached) | 1 | 0 |

`charge_effect_update` follows the player while `wram_player_charge_state` is non-zero, and switches to animation $70 when the charge timer is $50 and to $71 at 1 with the arm upgrade.

`player_weapon_autofire`: with slot 4 selected, the shot action held, no charged shot alive and the charge level not 1, it sets the shot press bit every 2 frames (timer +$78), so that weapon fires while the action is held.

## Firing

The moving states call `player_fire` (restarts the shooting animation) or `player_fire_keep_frame` (switches to it at the current frame and timer) when `PLAYER_SHOT_LEVEL` is non-zero or the shot action was just pressed. Both:

1. Stop when `PLAYER_SHOT_COUNT` has reached `PLAYER_SHOT_LIMIT`, when a shot was already fired this frame (`wram_shot_fired_type`, $1F0D, which `objects_update_all` clears every frame), or with slot 4 while a charged shot is alive.
2. Take a free player shot slot and call `player_shot_pick_type`. Z set on return means no shot. The normal path ends with `TYX`, which sets Z from the slot address (never 0), so every type fires, type 0 (the plain buster shot) included; the two no-shot paths are a charged shot already alive (`LDA #$00`) and a weapon with less than one unit left (the `BIT #$3F00` test of bits 8-13).
3. Store type + 1 in `wram_shot_fired_type` (some enemies read it to react to a shot), play the sound (`player_shot_play_sound`) and stop the charge sound.
4. Clear `PLAYER_SHOT_LEVEL`. If +$3D is non-zero they stop here.
5. Add one to `PLAYER_SHOT_COUNT`, start the slot, and run `player_shot_spawn_companion`.
6. If the byte at $06:BB1F + type is non-zero, show the shooting pose: `PLAYER_SHOOT_POSE_TIMER` = $10, `PLAYER_SHOOT_ANIM_OFFSET` = 0, and the shot's +$3C = 2 × the animation number, which `player_shot_place_at_muzzle` uses to pick the muzzle offset from $06:BE39.

`player_fire` also holds a code-byte copy check that sets bit 7 of `wram_copy_check_state_count`.

### Shot type and energy (`player_shot_pick_type`)

- With `PLAYER_SHOT_LEVEL` other than 0 or 1 while a charged shot is alive: no shot (Z set by `LDA #$00`).
- The buster type is the byte at $06:BA76 + `PLAYER_SHOT_LEVEL` / 2. Type 0 becomes type 6 when `PLAYER_DASH_MOMENTUM` is set and no type 6 shot is alive (`PLAYER_DASH_SHOT_COUNT`).
- With a Maverick weapon: if bits 8-13 of its energy word are 0 (less than one unit), it returns with Z set from that `BIT`, so no shot is fired. Otherwise it subtracts the word at $06:BA92 + `PLAYER_WEAPON` (stopping at 0); with `PLAYER_SHOT_LEVEL` 4 it also subtracts the word at $06:BAA4 + `PLAYER_WEAPON` and adds 9 to the type. The plain type is slot + 6 (7-$0E) and the charged type slot + $0F ($10-$17), so slot 1 fires types 7 and $10, slot 8 types $0E and $17. Slot 1 also clears the shot's +$0B.

Costs in 1/256 units:

| Slot | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Per shot | $0080 | $0080 | $0100 | $0010 | $0100 | $0100 | $0100 | $0100 |
| Extra for a charged shot | $0280 | $0380 | $0100 | $02F0 | $0100 | $0100 | $0100 | $0080 |

`player_shot_play_sound`: with the buster, level value 2 plays sound 4 and 8 plays sound 2; otherwise the sound is the byte at $06:BB0E + `PLAYER_WEAPON` (+1 for a charged shot), none if negative.

`player_shot_spawn_companion`: with the buster and a type 2 shot, it starts a second player shot of type $1D.

## Player shot objects

The player shot list is at $1228 ([objects.md](objects.md)). The handlers in bank $01 (`asm/weapons/shots.asm`) and bank $02:

| Type | Handler | What it does |
| --- | --- | --- |
| 0 | `player_shot_buster` | The plain buster shot: X speed ±$400, growing by $40 a frame to ±$600 (`player_shot_buster_move`), hitbox $BE1D. |
| 1 | `player_shot_charge_1` | The first charge level: ±$600, sprite set `data_05AAF3`, a hitbox that grows with the animation from $BE21. Counted in `PLAYER_CHARGE_SHOT_COUNT` ($0C25). |
| 5 | `player_shot_unused_spiral` | ±$600 plus a circle from the sine table at $06:EEB7 (angle +$37 moves by 4 a frame). The table at $06:BA76 has type 5 only in an entry no level value reaches; no spawner was found. |
| 6 | `player_shot_dash` | The dash shot: ±$600, no acceleration. Counted in `PLAYER_DASH_SHOT_COUNT` ($0C0B). |
| $0D | `player_shot_boomerang_cutter` ($02:83B0) | Slot 7 (BOOMERANG CUTTER), plain. See below. |
| $19, $1A | `player_shot_ride_armor_punch` | The ride armor's attack box: takes the ride armor's position, attributes and a hitbox picked by bits 4-5 of $0E27, and deletes itself when the ride armor has no health. |
| $1B | `player_shot_block_debris` | Follows its parent (+$0C) while the parent is a $1928 type $2B object (the block debris of [player.md](player.md)). |
| $1C | `player_shot_zero_buster` | Like type 1 at ±$500 with hitbox $C03A. On a hit it clears every enemy shot and sets bit 7 of +$3B in its parent. Spawned by enemy type $33 (`enemy_zero_rescue_spawn_buster_shot`, bank $08). |

The other types are in bank $03 (next section): 2 (the arm level), 3 (the full charge), 4 (the hadouken, spawned by `player_spawn_hadouken_shot`), 7-$0E and $10-$17 (the Maverick weapons), and $1D (the companion of type 2).

Shared by the bank $01 handlers:

- `player_shot_init`: state 2, attributes from the player's bits 4-6 with palette 4 (6 for type 1), then `player_shot_place_at_muzzle`.
- The common state layout: state 2 flies, state 4 bounces the shot off (X speed reversed, Y speed $300, and +$30 set so it stops hitting), states 6 and 8 end with `shot_spawn_hit_effect`, and leaving the screen deletes the shot.
- Each delete subtracts one from `PLAYER_SHOT_COUNT` (and from the type's own counter).

Type $0D helpers:

- `player_shot_boomerang_cutter_speed_from_angle` ($02:84F2) turns the angle in A into X and Y speeds in `wram_scratch` and `wram_scratch+2`, 2.25 times the speed pair at $06:EE37 for that angle (a signed shift keeps the sign).
- `player_shot_boomerang_cutter_grab_item` ($02:8538) lists the items of types 1, 2, 4, 5 and $0B (`item_table_collect_pickups`, $04:AC6D, which writes their slot addresses from $0000 and returns twice the count in Y). When one that is not already held overlaps the shot, it keeps the item's slot in +$0C, marks the item's +$28 and sets sprite list 2. After that it moves the item to the shot's position each frame.

## Player shots in bank $03

The table names the slot and the weapon of each type.

| Type | Handler | What it does |
| --- | --- | --- |
| 2 | `player_shot_charge_2` | The arm-level charged shot (sprite set `data_05AAF3`). It spawns a second type 2 shot and ends with `shot_spawn_hit_effect`. |
| 3 | `player_shot_full_charge` | The full charge. Starts at the muzzle and flies in X. |
| 4 | `player_shot_hadouken` | The hadouken. Counted in `PLAYER_HADOUKEN_COUNT` ([player.md](player.md)). |
| 7, $10 | `player_shot_homing_torpedo`, `player_shot_homing_torpedo_charged` | Slot 1 (HOMING TORPEDO), plain and charged: homing shots. `player_shot_homing_torpedo_find_target` picks the nearest enemy slot that is on screen, has health, +$28 set and +$30 clear (slot in +$0C, distance through `distance_long` in +$39). `player_shot_homing_torpedo_steer` turns the angle +$37 one step of 32 toward it per frame (`angle_between_points`) and picks the animation from $06:BEB0; with no target left it clears +$0D. `player_shot_homing_torpedo_circle_offset` gives three times the sine table entry for +$37, `player_shot_homing_torpedo_spawn_trail` leaves $1928 type 9 effects behind (parameter 5), and `player_shot_homing_torpedo_pick_tile_base` gives each live type 7 or $10 shot its own tile base from the bits at $06:BED4. |
| 8 | `player_shot_chameleon_sting` | Slot 2 (CHAMELEON STING), plain. Sound $67; spawns further type 8 shots. |
| 9 | `player_shot_rolling_shield` | Slot 3 (ROLLING SHIELD), plain. Falls (`object_apply_accel_down_left`) and collides with the terrain; `object_turn_around` reverses its X speed and facing. |
| $0A | `player_shot_fire_wave` | Slot 4 (FIRE WAVE), plain (the weapon `player_weapon_autofire` repeats). Sound $61; reads `wram_player_underwater`. |
| $0B, $0F, $18 | `player_shot_storm_tornado` | One handler for three types: slot 5's plain shot, and two types no weapon fires ($0F and $18 are not slot + 6 or slot + $0F for slots 1-8). Uses `object_update_visibility_wide` and the player's position. |
| $0C | `player_shot_electric_spark` | Slot 6 (ELECTRIC SPARK), plain. Probes the terrain and spawns further type $0C shots. |
| $0E | `player_shot_shotgun_ice` | Slot 8 (SHOTGUN ICE), plain. Flies and collides with the terrain; in two of its states `player_shot_shotgun_ice_spawn_burst` starts five type $0E pieces with parameters from $06:BF7A (each added to `PLAYER_SHOT_COUNT`), with sound $78. Also spawns a $0C98 type 2 object. |
| $11 | `player_shot_chameleon_sting_charged` | Slot 2 (CHAMELEON STING), charged. No projectile: for $1E0 frames (+$37) it sets `PLAYER_SHOT_INVULNERABLE` and `PLAYER_HIT_IMMUNE`, makes the player blink, cycles palette sets from $1A0, and raises `PLAYER_SHOT_LIMIT` and `PLAYER_CHARGE_SHOT_COUNT` by one until it ends. |
| $12 | `player_shot_rolling_shield_charged` | Slot 3 (ROLLING SHIELD), charged. Sound $64; palette changes; reads the player's sub-state, `wram_sigma_progress` and `wram_stage_exit`. |
| $13 | `player_shot_fire_wave_charged` | Slot 4 (FIRE WAVE), charged. Sets `PLAYER_CONTACT_IMMUNE` to $FF while it runs. `player_shot_fire_wave_charged_test_tile` reads the tile under it: class $0D or $0E, or a wall ($34 and up) while the player is under water, sends it to sub-state 4 and spawns a $1928 type $31 object. Sound $61. |
| $14 | `player_shot_storm_tornado_charged` | Slot 5 (STORM TORNADO), charged. Spawns further type $14 shots. |
| $15 | `player_shot_electric_spark_charged` | Slot 6 (ELECTRIC SPARK), charged. Spawns further type $15 shots. |
| $16 | `player_shot_boomerang_cutter_charged` | Slot 7 (BOOMERANG CUTTER), charged. Spawns further type $16 shots and a $0C98 type 3 object. |
| $17 | `player_shot_shotgun_ice_charged` | Slot 8 (SHOTGUN ICE), charged. `player_shot_shotgun_ice_charged_fall` accelerates it the way it faces (X speed at most $400 either way, Y speed down to -$600) and moves it to state 4 when it touches a wall; the player can stand on it (`object_platform_collide_player`). Sound $4C; spawns a $0C98 type 2 object. |
| $1D | `player_shot_charge_2_companion` | The companion of type 2; follows the player's position. |

`player_shot_place_at_muzzle_long` is the bank $03 copy of `player_shot_place_at_muzzle`: it puts the shot at the player's position plus the offset from $06:BE39 picked by +$3C, mirrored by the attribute bit 6 of the word at +$10, and returns with `RTL`. Types 3, 8, 9, $0A, $0C, $13 and $15 use it.

## Shot state routines

The states, sub-states and small helpers of each shot handler, in address order.

| Type | Bank | Routines |
| --- | --- | --- |
| $00 | $01 | `player_shot_buster_state_init` ($01:A238), `player_shot_buster_deflect` ($01:A29E), `player_shot_buster_hit_delete` ($01:A2C4) |
| $01 | $01 | `player_shot_charge_1_init_step` ($01:A2E6), `player_shot_charge_1_state_init` ($01:A32A), `player_shot_charge_1_state_active` ($01:A32E), `player_shot_charge_1_sub_muzzle` ($01:A34A), `player_shot_charge_1_sub_fly` ($01:A377), `player_shot_charge_1_state_move` ($01:A395), `player_shot_charge_1_move_spark_init` ($01:A3A3), `player_shot_charge_1_move_spark_wait` ($01:A3BC), `player_shot_charge_1_state_hit` ($01:A3CE), `player_shot_charge_1_hit_spark_init` ($01:A3D9), `player_shot_charge_1_hit_anim` ($01:A3F6), `player_shot_charge_1_hit_delete` ($01:A407) |
| $02 | $03 | `player_shot_charge_2_state_init` ($03:89A6), `player_shot_charge_2_state_hit_active` ($03:8A0D), `player_shot_charge_2_state_active` ($03:8A15), `player_shot_charge_2_sub_charge_start` ($03:8A32), `player_shot_charge_2_sub_fly_dispatch` ($03:8A57), `player_shot_charge_2_fly_init` ($03:8A62), `player_shot_charge_2_fly_wait` ($03:8A78), `player_shot_charge_2_fly_spiral` ($03:8AB5), `player_shot_charge_2_state_impact` ($03:8AF4), `player_shot_charge_2_impact_init` ($03:8B02), `player_shot_charge_2_impact_anim` ($03:8B1A), `player_shot_charge_2_state_end_dispatch` ($03:8B2E), `player_shot_charge_2_end_hit_effect` ($03:8B39), `player_shot_charge_2_end_mark_trail` ($03:8B42), `player_shot_charge_2_end_fade` ($03:8B54), `player_shot_charge_2_load_spiral_offset` ($03:8B6A), `player_shot_charge_2_spawn_split_shots` ($03:8B99), `player_shot_charge_2_spawn_0c98_sparks` ($03:8BCE), `player_shot_charge_2_record_trail_point` ($03:8BF8), `player_shot_charge_2_clear_trail_buffer` ($03:8C25) |
| $03 | $03 | `player_shot_full_charge_state_init` ($03:8C4E), `player_shot_full_charge_state_resume` ($03:8C79), `player_shot_full_charge_state_active` ($03:8C7F), `player_shot_full_charge_sub_muzzle` ($03:8CA1), `player_shot_full_charge_sub_fly` ($03:8CC0), `player_shot_full_charge_state_hit_dispatch` ($03:8CE8), `player_shot_full_charge_hit_init` ($03:8CF3), `player_shot_full_charge_hit_anim` ($03:8D14), `player_shot_full_charge_hit_delete` ($03:8D29), `player_shot_full_charge_state_deflect` ($03:8D34), `player_shot_full_charge_deflect_init` ($03:8D46), `player_shot_full_charge_deflect_anim` ($03:8D5F) |
| $04 | $03 | `player_shot_hadouken_state_init` ($03:8DBF), `player_shot_hadouken_state_resume` ($03:8E05), `player_shot_hadouken_state_active` ($03:8E0B), `player_shot_hadouken_sub_fly` ($03:8E29), `player_shot_hadouken_state_hit_dispatch` ($03:8E51), `player_shot_hadouken_hit_init` ($03:8E5C), `player_shot_hadouken_hit_anim` ($03:8E7D), `player_shot_hadouken_hit_delete` ($03:8E92) |
| $05 | $01 | `player_shot_unused_spiral_state_init` ($01:A422), `player_shot_unused_spiral_state_active` ($01:A446), `player_shot_unused_spiral_state_deflect` ($01:A4A2), `player_shot_unused_spiral_state_init_anim` ($01:A4B9), `player_shot_unused_spiral_state_delete` ($01:A4C2) |
| $06 | $01 | `player_shot_dash_state_init` ($01:A4DC), `player_shot_dash_state_move` ($01:A514), `player_shot_dash_state_deflect` ($01:A525), `player_shot_dash_hit_delete` ($01:A545) |
| $07 | $03 | `player_shot_homing_torpedo_state_init` ($03:8EAC), `player_shot_homing_torpedo_state_homing` ($03:8F65), `player_shot_homing_torpedo_state_hit` ($03:903C), `player_shot_homing_torpedo_state_delete` ($03:9040) |
| $08 | $03 | `player_shot_chameleon_sting_state_init` ($03:91E4), `player_shot_chameleon_sting_state_active` ($03:920C), `player_shot_chameleon_sting_sub_muzzle` ($03:9222), `player_shot_chameleon_sting_sub_fly` ($03:9261), `player_shot_chameleon_sting_state_hit` ($03:9296), `player_shot_chameleon_sting_state_delete` ($03:929A), `player_shot_chameleon_sting_spawn_spread` ($03:92A4) |
| $09 | $03 | `player_shot_rolling_shield_state_init` ($03:92FF), `player_shot_rolling_shield_state_active` ($03:9347), `player_shot_rolling_shield_sub_muzzle` ($03:9387), `player_shot_rolling_shield_sub_roll_dispatch` ($03:93A3), `player_shot_rolling_shield_roll_init` ($03:93AE), `player_shot_rolling_shield_roll_fall` ($03:93BB), `player_shot_rolling_shield_roll_floor` ($03:93F0), `player_shot_rolling_shield_state_hit` ($03:941C), `player_shot_rolling_shield_state_delete` ($03:9420) |
| $0A | $03 | `player_shot_fire_wave_state_init` ($03:944D), `player_shot_fire_wave_state_resume` ($03:94A4), `player_shot_fire_wave_state_active` ($03:94B2), `player_shot_fire_wave_sub_start` ($03:94D2), `player_shot_fire_wave_sub_burn` ($03:94F8) |
| $0B | $03 | `player_shot_storm_tornado_state_init` ($03:9563), `player_shot_storm_tornado_state_resume` ($03:95B2), `player_shot_storm_tornado_state_active` ($03:95C0), `player_shot_storm_tornado_sub_muzzle` ($03:95ED), `player_shot_storm_tornado_sub_fly` ($03:960A), `player_shot_storm_tornado_sub_delete` ($03:961F), `player_shot_storm_tornado_test_out_of_range` ($03:963A) |
| $0C | $03 | `player_shot_electric_spark_state_init` ($03:966D), `player_shot_electric_spark_state_hit_split` ($03:96A0), `player_shot_electric_spark_state_active` ($03:96B8), `player_shot_electric_spark_sub_fly` ($03:96D0), `player_shot_electric_spark_sub_split_anim` ($03:9710), `player_shot_electric_spark_sub_child_fly` ($03:9730), `player_shot_electric_spark_state_fade` ($03:9748), `player_shot_electric_spark_state_delete` ($03:9767), `player_shot_electric_spark_set_split_speed` ($03:97A8) |
| $0D | $02 | `player_shot_boomerang_cutter_state_init` ($02:83BF), `player_shot_boomerang_cutter_state_return_init` ($02:8421), `player_shot_boomerang_cutter_state_active` ($02:8429), `player_shot_boomerang_cutter_sub_fly_out` ($02:8456), `player_shot_boomerang_cutter_sub_homing_return` ($02:8479), `player_shot_boomerang_cutter_state_delete` ($02:84E0) |
| $0E | $03 | `player_shot_shotgun_ice_state_init` ($03:9816), `player_shot_shotgun_ice_state_fly` ($03:98BA), `player_shot_shotgun_ice_state_hit` ($03:98DF), `player_shot_shotgun_ice_state_burst_delete` ($03:98E3), `player_shot_shotgun_ice_spawn_trail` ($03:98F7) |
| $10 | $03 | `player_shot_homing_torpedo_charged_state_init` ($03:996C), `player_shot_homing_torpedo_charged_state_homing` ($03:9A62), `player_shot_homing_torpedo_charged_state_hit` ($03:9B3F), `player_shot_homing_torpedo_charged_state_delete` ($03:9B4F), `player_shot_homing_torpedo_charged_spawn_salvo` ($03:9B56) |
| $11 | $03 | `player_shot_chameleon_sting_charged_state_init` ($03:9B88), `player_shot_chameleon_sting_charged_state_active` ($03:9BAF), `player_shot_chameleon_sting_charged_state_end` ($03:9BB9), `player_shot_chameleon_sting_charged_tick_duration` ($03:9BDE), `player_shot_chameleon_sting_charged_flash_player` ($03:9C02), `player_shot_chameleon_sting_charged_cycle_palette` ($03:9C22) |
| $12 | $03 | `player_shot_rolling_shield_charged_state_init` ($03:9C66), `player_shot_rolling_shield_charged_state_resume` ($03:9C9A), `player_shot_rolling_shield_charged_state_active` ($03:9CA8), `player_shot_rolling_shield_charged_sub_open` ($03:9D00), `player_shot_rolling_shield_charged_sub_shield` ($03:9D20), `player_shot_rolling_shield_charged_state_close` ($03:9D4A), `player_shot_rolling_shield_charged_close_init` ($03:9D5E), `player_shot_rolling_shield_charged_close_anim` ($03:9D75) |
| $13 | $03 | `player_shot_fire_wave_charged_state_init` ($03:9DE4), `player_shot_fire_wave_charged_state_resume` ($03:9E2A), `player_shot_fire_wave_charged_state_active` ($03:9E38), `player_shot_fire_wave_charged_sub_arc` ($03:9E6A), `player_shot_fire_wave_charged_sub_burn` ($03:9EBA), `player_shot_fire_wave_charged_sub_delete` ($03:9EE0), `player_shot_fire_wave_charged_sub_spread` ($03:9EED), `player_shot_fire_wave_charged_spawn_flame` ($03:9F3B) |
| $14 | $03 | `player_shot_storm_tornado_charged_state_init` ($03:9FC2), `player_shot_storm_tornado_charged_state_resume` ($03:A00F), `player_shot_storm_tornado_charged_state_active` ($03:A01D), `player_shot_storm_tornado_charged_sub_open` ($03:A043), `player_shot_storm_tornado_charged_sub_hold` ($03:A066), `player_shot_storm_tornado_charged_sub_close` ($03:A085), `player_shot_storm_tornado_charged_sub_delete` ($03:A0A4) |
| $15 | $03 | `player_shot_electric_spark_charged_state_init` ($03:A0EC), `player_shot_electric_spark_charged_state_resume` ($03:A11B), `player_shot_electric_spark_charged_state_active` ($03:A129), `player_shot_electric_spark_charged_sub_muzzle` ($03:A149), `player_shot_electric_spark_charged_sub_fly` ($03:A169), `player_shot_electric_spark_charged_state_delete` ($03:A191) |
| $16 | $03 | `player_shot_boomerang_cutter_charged_state_init` ($03:A1EA), `player_shot_boomerang_cutter_charged_state_resume` ($03:A2BB), `player_shot_boomerang_cutter_charged_state_active` ($03:A2C1), `player_shot_boomerang_cutter_charged_sub_fly_out` ($03:A34D), `player_shot_boomerang_cutter_charged_sub_straight` ($03:A359), `player_shot_boomerang_cutter_charged_sub_orbit` ($03:A35E), `player_shot_boomerang_cutter_charged_state_delete` ($03:A387) |
| $17 | $03 | `player_shot_shotgun_ice_charged_state_init` ($03:A3A9), `player_shot_shotgun_ice_charged_state_resume` ($03:A423), `player_shot_shotgun_ice_charged_state_active` ($03:A429), `player_shot_shotgun_ice_charged_sub_form` ($03:A450), `player_shot_shotgun_ice_charged_sub_drop` ($03:A463), `player_shot_shotgun_ice_charged_sub_wait_slide` ($03:A490), `player_shot_shotgun_ice_charged_sub_slide` ($03:A4A7), `player_shot_shotgun_ice_charged_sub_air_fall` ($03:A4CD), `player_shot_shotgun_ice_charged_state_hit` ($03:A4F1), `player_shot_shotgun_ice_charged_state_shatter` ($03:A4F5), `player_shot_shotgun_ice_charged_spawn_shards` ($03:A55B) |
| $19 | $01 | `player_shot_ride_armor_punch_state_init` ($01:A719), `player_shot_ride_armor_punch_state_active` ($01:A724) |
| $1B | $01 | `player_shot_block_debris_state_init` ($01:A76A), `player_shot_block_debris_follow_parent` ($01:A778) |
| $1C | $01 | `player_shot_zero_buster_init_step` ($01:A5CA), `player_shot_zero_buster_state_init` ($01:A614), `player_shot_zero_buster_state_active` ($01:A618), `player_shot_zero_buster_sub_muzzle` ($01:A632), `player_shot_zero_buster_sub_fly` ($01:A658), `player_shot_zero_buster_state_move` ($01:A676), `player_shot_zero_buster_move_spark_init` ($01:A684), `player_shot_zero_buster_move_spark_wait` ($01:A69D), `player_shot_zero_buster_state_hit` ($01:A6AF), `player_shot_zero_buster_hit_spark_init` ($01:A6BC), `player_shot_zero_buster_hit_notify_parent` ($01:A6DD), `player_shot_zero_buster_hit_anim` ($01:A6F4), `player_shot_zero_buster_hit_delete` ($01:A705) |
| $1D | $03 | `player_shot_charge_2_companion_state_init` ($03:A5AA), `player_shot_charge_2_companion_state_resume` ($03:A5D6), `player_shot_charge_2_companion_state_active` ($03:A5D8) |
