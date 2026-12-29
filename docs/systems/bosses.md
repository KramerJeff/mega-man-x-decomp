# Bosses

A boss is an enemy handler that calls `boss_defeat_step` or sets `wram_sigma_progress` ($1F7B). There are twelve: eight Mavericks and the four last bosses of the Sigma stages. Their code is in `asm/bosses/`, `asm/bank_01.asm` and `asm/bank_02.asm`; the C port is in `port/src/boss_*.c` ([c_port.md](c_port.md)). Lists, slots and the enemy helpers are in [objects.md](objects.md); ordinary enemies are in [enemies.md](enemies.md).

## Names

- The eight Mavericks get the Maverick's name, from the level they run in and the weapon that level awards ([stage_banks.md](stage_banks.md), "Which stage each level is").
- The four last bosses of the Sigma stages are named from what the code does, since nothing the ROM reads names them: `boss_bospider` (type $63, level 9) follows a rail down, opens its core on landing and keeps four small spiders alive; `boss_rangda_bangda` (type $5D, level 10) has no body and runs its eyes ($5E), nose ($5F) and closing walls ($60); `boss_d_rex` (type $61, level 11) is the upper half and enemy type $62 the lower half; `boss_sigma` (type $65, level 12) spawns Velguarder (`enemy_velguarder`), fights in his first form, then as Wolf Sigma with two hands (enemy type $6B). The rematch levels (9, 10, 11) match Sigma stages 1 to 3.
- Helpers that one boss uses carry its prefix (`storm_eagle_pick_next_action`, `sigma_shake_timer`).

## Boss list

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
| $63 | `boss_bospider` | 9 | none; sets `wram_sigma_progress` to 1 | `asm/bank_02.asm` |
| $5D | `boss_rangda_bangda` | 10 | none; sets it to 2 | `asm/bosses/rangda_bangda.asm` |
| $61 | `boss_d_rex` | 11 (spawned by enemy type $62) | none; sets it to 3 | `asm/bosses/d_rex.asm` |
| $65 | `boss_sigma` | 12 | none; sets it to 4, which leads to the ending | `asm/bosses/sigma.asm` |

A Maverick in a Sigma stage (levels 9-11) is a rematch: `boss_exit_if_beaten` only acts below level 9, and `boss_defeat_award_weapon` awards nothing from level 9 up. When a bank $03, $07 or $08 Maverick dies there it plays a song and sends sound command $F5: song $1A for `boss_boomer_kuwanger` (level 9), $1B for `boss_storm_eagle` (level 10) and $1C for the others (level 11).

## How a Maverick fight runs

The five Mavericks in banks $07 and $08 and `boss_armored_armadillo` share this shape: four states, the health fill and the songs below. The two in bank $01 were not checked step by step.

| State | Name | What happens |
| --- | --- | --- |
| 0 | wait | On the first frame, `boss_exit_if_beaten` deletes the boss (keeping its stage record) when the level's weapon is already owned, so a beaten Maverick's room is empty. Otherwise it holds the player (`player_set_sub_state_1e`) and, when `$1F26` is set, plays song $2E. After $3C frames it calls `enemy_init_common`. |
| 2 | entrance | A few sub-states move it into the room. Then the health bar fills: sound $0C and one more health point at a time, up to $20. Then it plays song $1E (when `$1F26` is set), frees the player (`player_clear_sub_state`) and goes to state 4. `boss_storm_eagle` also sets the camera limits `$1E5E`/`$1E60` to the 512 pixels around the room here. |
| 4 | fight | A sub-state table picks the attacks; most start with `object_face_player`. `enemy_test_player_shots` takes the hits: bit 7 of the health byte +$27 is the hit flag, sound $13 plays, the palette bits of +$11 blink for a while, and some shot types get a reaction of their own (below). `enemy_contact_damage` hurts the player on touch. |
| 6 | defeat | When the health reaches 0 it sets `wram_player_invulnerable` and `$1F0C`, then runs `boss_defeat_step` every frame. That routine holds the lists, freezes the player, flashes, spawns explosions and, in `boss_defeat_award_weapon`, gives the weapon of the level and starts the stage exit. When it returns negative the boss deletes itself. |

### Weapon reactions

The hit code tests `$1F1D`, the type of the player shot that hit ([weapons.md](weapons.md): a weapon's plain shot is type slot + 6, its charged shot slot + $0F):

| Boss | Shot types | Weapon | Reaction |
| --- | --- | --- | --- |
| `boss_launch_octopus` | $0D, $16 | slot 7 | runs a routine that spawns a $1928 type 7 object (`effect_launch_octopus_piece`, bank $08) |
| `boss_sting_chameleon` | $0D, $16 | slot 7 | fight sub-state $0C |
| `boss_armored_armadillo` | $0C, $15 | slot 6 | a $B4-frame timer (and reactions to the charged buster types 1-3) |
| `boss_flame_mammoth` | $0D, $16 | slot 7 | counts +$36 down by one while it is not 0 |
| `boss_storm_eagle` | none | | |
| `boss_spark_mandrill` | $0E, $17 | slot 8 | fight sub-state $0A (spawns a $1928 type 6 object, sound $4C); the charged buster types 1-3 during sub-state 4 step 2 send it to sub-state 8 |
| `boss_boomer_kuwanger` | 7, $10 | slot 1 | a longer stun ($18 frames instead of $10) and animation 4 instead of 3 |
| `boss_chill_penguin` | $0A, $13 | slot 4 | sub-state $0A step 2 and sound $4A instead of $13 |

## The Mavericks

### Launch Octopus (`boss_launch_octopus`, type $07)

Level 1, rematch in level 11. In `asm/bank_01.asm` ($01:C433-$01:CB05).

- Spawns enemy shot $1D (`enemy_shot_octopus_whirlpool`, bank $07), enemy shot $1E (`enemy_shot_octopus_missile`, bank $07), enemy type 8 and $1928 type 7 (`effect_launch_octopus_piece`, bank $08, from the slot 7 reaction).
- Holds and releases the player with `player_set_sub_state_16` and `player_set_sub_state_8`, and calls `player_take_damage`.
- `launch_octopus_anim_start` starts an animation from $06:C61B (+5 when +$36 is set).
- `launch_octopus_spawn_torpedoes` spawns enemy shot type $1E.
- `launch_octopus_tick_phase_timer` counts down +$0C, starts animation 4 and spawns `obj_1928` type $07.

States and steps: `launch_octopus_state_init` ($01:C440), `launch_octopus_state_intro` ($01:C498), `launch_octopus_intro_init` ($01:C4A9), `launch_octopus_intro_descend` ($01:C4C8), `launch_octopus_intro_fill_bar` ($01:C4F5), `launch_octopus_intro_finish` ($01:C51A), `launch_octopus_state_active` ($01:C53A), `launch_octopus_sub_action_1` ($01:C5ED), `launch_octopus_action_1_init` ($01:C5FC), `launch_octopus_action_1_fire_1` ($01:C629), `launch_octopus_action_1_fall` ($01:C643), `launch_octopus_action_1_land` ($01:C66E), `launch_octopus_action_1_wait` ($01:C68E), `launch_octopus_sub_action_2` ($01:C69E), `launch_octopus_action_2_init` ($01:C6AF), `launch_octopus_action_2_rise` ($01:C6F3), `launch_octopus_action_2_pull` ($01:C750), `launch_octopus_action_2_drain` ($01:C7BB), `launch_octopus_action_2_ascend` ($01:C87B), `launch_octopus_action_2_fall` ($01:C8AC), `launch_octopus_sub_action_3` ($01:C8C6), `launch_octopus_action_3_init` ($01:C8D1), `launch_octopus_action_3_spawn` ($01:C8DC), `launch_octopus_action_3_wait` ($01:C932), `launch_octopus_sub_action_4` ($01:C93E), `launch_octopus_action_4_init` ($01:C949), `launch_octopus_action_4_fire` ($01:C957), `launch_octopus_action_4_wait` ($01:C97A), `launch_octopus_intro_restore_anim` ($01:C986), `launch_octopus_intro_drop` ($01:C9A7), `launch_octopus_state_defeat` ($01:C9D4), `launch_octopus_spawn_torpedoes` ($01:CA55), `launch_octopus_tick_phase_timer` ($01:CAB7).

### Sting Chameleon (`boss_sting_chameleon`, type $0A)

Level 2, rematch in level 11. In `asm/bosses/sting_chameleon.asm`. State table: wait, entrance, fight, defeat. It calls `bg2_scroll_slide_in_long`. The fight has seven sub-states.

- `sting_chameleon_fade_palette` moves each colour of the 16 at `wram_palette_buffer` + $1A0 one step per channel up toward the colour at + $180. Several sub-states call it.
- `sting_chameleon_build_hdma_table` writes eight HDMA entries of $20 lines each into `wram_hdma_table_next`, all pointing at $C7AF + 2 × a phase in +$36 that runs 0-$1F.
- `sting_chameleon_player_zone` swaps four hitboxes ($C79F, $C7A3, $C7A7, $C7AB) in turn and returns 1-4 for the first that overlaps the player (0 for none).
- `sting_chameleon_test_player_near` tests hitbox $C77B.
- It fires enemy shot $11 (`enemy_shot_chameleon_spike`, bank $07): one from fight sub-state 6, and three at a time from code that a fight state jumps to, which aims them with `angle_between_points` from 48 pixels below it (sound $79).
- Fight sub-state $0A uses the zone tests and contact damage (sound $7C).

States and steps: `sting_chameleon_state_init`, `sting_chameleon_state_intro_dispatch`, `sting_chameleon_intro_wait`, `sting_chameleon_intro_descend`, `sting_chameleon_intro_uncloak`, `sting_chameleon_intro_fall`, `sting_chameleon_intro_land`, `sting_chameleon_intro_pose`, `sting_chameleon_intro_fill_bar`, `sting_chameleon_intro_start_fight`, `sting_chameleon_state_active`, `sting_chameleon_sub_jump_dispatch`, `sting_chameleon_jump_init`, `sting_chameleon_jump_air`, `sting_chameleon_jump_land`, `sting_chameleon_jump_wall_cling`, `sting_chameleon_jump_drop`, `sting_chameleon_jump_end`, `sting_chameleon_sub_cloak_dispatch`, `sting_chameleon_cloak_init`, `sting_chameleon_cloak_wait`, `sting_chameleon_cloak_fade`, `sting_chameleon_cloak_end`, `sting_chameleon_sub_stealth_dispatch`, `sting_chameleon_stealth_init`, `sting_chameleon_stealth_move`, `sting_chameleon_stealth_fade_step`, `sting_chameleon_stealth_uncloak_1`, `sting_chameleon_stealth_wait`, `sting_chameleon_stealth_stalk`, `sting_chameleon_stealth_uncloak_2`, `sting_chameleon_stealth_end`, `sting_chameleon_sub_hang_dispatch`, `sting_chameleon_hang_init`, `sting_chameleon_hang_aim`, `sting_chameleon_hang_shake`, `sting_chameleon_hang_end`, `sting_chameleon_sub_sting_dispatch`, `sting_chameleon_sting_init`, `sting_chameleon_sting_windup`, `sting_chameleon_sting_fire`, `sting_chameleon_sub_tongue_dispatch`, `sting_chameleon_tongue_init`, `sting_chameleon_tongue_extend`, `sting_chameleon_tongue_retract`, `sting_chameleon_sub_hop_dispatch`, `sting_chameleon_hop_init`, `sting_chameleon_hop_air`, `sting_chameleon_hop_land`, `sting_chameleon_state_defeat`, `sting_chameleon_advance_hdma_wave`, `sting_chameleon_fade_palette_in`.

### Armored Armadillo (`boss_armored_armadillo`, type $14)

Level 3, rematch in level 11. In `asm/bosses/armored_armadillo.asm` ($03:B144-$03:BBD1), with `enemy_shot_armored_armadillo`.

- First state: deletes itself when `boss_exit_if_beaten` says the level's boss is beaten, holds the player (`player_set_sub_state_1e`), shakes the camera and waits $3C frames, loads palette set $1F0, throws four block debris bursts around itself (`armored_armadillo_spawn_block_debris`, four $1928 type $2B pieces from $06:C9D8 and one type $22) and applies tile patch 0.
- The fight state has five sub-states. It reacts to the type of the shot that hit (`$1F1D` 1-3, $0C, $15) and starts a $B4-frame timer for shot types $0C and $15.
- `armored_armadillo_detect_player_shot` sees incoming player shots within $50 × $24 pixels (75% chance to react).
- `armored_armadillo_step_back` steps back 2 pixels a frame.
- `armored_armadillo_anim_start` picks its animation from $06:C95D.
- At 0 health it sets `wram_player_invulnerable` and `$1F0C`, then runs `boss_defeat_step`; from level 9 up it also plays song $1C.
- It fires enemy shot 4 (`enemy_shot_armored_armadillo`: flies straight with animation 2 or 3, contact damage).

States and steps: `armored_armadillo_state_init` ($03:B151), `armored_armadillo_state_intro` ($03:B1FC), `armored_armadillo_intro_fall` ($03:B20F), `armored_armadillo_intro_bounce` ($03:B23D), `armored_armadillo_intro_pose` ($03:B277), `armored_armadillo_intro_fill_health` ($03:B294), `armored_armadillo_intro_wait` ($03:B2C6), `armored_armadillo_state_active` ($03:B2E8), `armored_armadillo_sub_roll_dispatch` ($03:B3E4), `armored_armadillo_roll_init` ($03:B3F9), `armored_armadillo_roll_curl` ($03:B416), `armored_armadillo_roll_drop` ($03:B441), `armored_armadillo_roll_bounce` ($03:B468), `armored_armadillo_roll_charge` ($03:B493), `armored_armadillo_roll_ricochet` ($03:B4FE), `armored_armadillo_roll_uncurl_fall` ($03:B5A9), `armored_armadillo_roll_land` ($03:B5E2), `armored_armadillo_sub_idle_dispatch` ($03:B5F5), `armored_armadillo_idle_init` ($03:B600), `armored_armadillo_idle_wait` ($03:B60E), `armored_armadillo_idle_guard` ($03:B682), `armored_armadillo_sub_fire_dispatch` ($03:B69D), `armored_armadillo_fire_init` ($03:B6A8), `armored_armadillo_fire_step` ($03:B6BE), `armored_armadillo_fire_guard` ($03:B75C), `armored_armadillo_sub_release_dispatch` ($03:B784), `armored_armadillo_release_init` ($03:B78F), `armored_armadillo_release_fire` ($03:B7A5), `armored_armadillo_release_wait` ($03:B816), `armored_armadillo_sub_shock_dispatch` ($03:B826), `armored_armadillo_shock_init_short` ($03:B839), `armored_armadillo_shock_init_strip` ($03:B848), `armored_armadillo_shock_fall` ($03:B878), `armored_armadillo_shock_recover` ($03:B897), `armored_armadillo_shock_strip_armor` ($03:B8C0), `armored_armadillo_shock_anim` ($03:B8E3), `armored_armadillo_state_defeat` ($03:B908), `armored_armadillo_spawn_armor_pieces` ($03:BACA).

### Flame Mammoth (`boss_flame_mammoth`, type $0C)

Level 4, rematch in level 11. In `asm/bosses/flame_mammoth.asm`. States: wait, entrance, fight, and defeat (two entries of its state table point at the defeat code). The fight has four sub-states:

- A jump that lands with sound $4D and a vertical camera shake.
- One that fires enemy shot $21 (`enemy_shot_mammoth_oil`, bank $07).
- One that fires enemy shot $20 (`enemy_shot_mammoth_fireball`, bank $07).
- One with sound $A1 that applies a tile patch.

It also spawns enemy type $0E and in one place puts the player into sub-state $36 (`player_set_sub_state_36`).

States and steps: `flame_mammoth_state_init` ($07:91BA), `flame_mammoth_state_intro` ($07:9229), `flame_mammoth_intro_setup` ($07:923C), `flame_mammoth_intro_wait_player` ($07:9270), `flame_mammoth_intro_pose` ($07:929B), `flame_mammoth_intro_fill_health` ($07:92A8), `flame_mammoth_intro_wait` ($07:92DC), `flame_mammoth_state_active` ($07:9303), `flame_mammoth_sub_jump_dispatch` ($07:939C), `flame_mammoth_jump_init` ($07:93AD), `flame_mammoth_jump_crouch` ($07:93D7), `flame_mammoth_jump_rise` ($07:93F0), `flame_mammoth_jump_fall` ($07:940F), `flame_mammoth_jump_land` ($07:9442), `flame_mammoth_jump_wait` ($07:9461), `flame_mammoth_sub_oil_dispatch` ($07:9475), `flame_mammoth_oil_init` ($07:9480), `flame_mammoth_oil_spit` ($07:9497), `flame_mammoth_oil_wait` ($07:94EF), `flame_mammoth_sub_fire_dispatch` ($07:9503), `flame_mammoth_fire_init` ($07:950E), `flame_mammoth_fire_spit` ($07:953C), `flame_mammoth_fire_wait` ($07:95A0), `flame_mammoth_sub_conveyor_dispatch` ($07:95B4), `flame_mammoth_conveyor_init` ($07:95C1), `flame_mammoth_conveyor_windup` ($07:95D8), `flame_mammoth_conveyor_flip` ($07:95F3), `flame_mammoth_conveyor_wait` ($07:9618), `flame_mammoth_state_defeat` ($07:9639), `flame_mammoth_check_quake_stun` ($07:971B), `flame_mammoth_push_oil_pools` ($07:973C).

### Storm Eagle (`boss_storm_eagle`, type $52)

Level 5, rematch in level 10. In `asm/bosses/storm_eagle.asm`. Not in a stage list: enemy type $48 and $1D08 type $20 spawn it. Its hitbox is $D407 and its sprite set `data_05B32E`.

- Entrance: placed at the top edge of the screen, camera X + $D0, with Y speed $FF00 and sound $58. It lands before the health bar fills.
- The fight has four sub-states, each picking the next at random with `storm_eagle_pick_next_action` (weights from $06:D41B, a row per sub-state).
- Flying moves play sound $0E.
- One sub-state fires enemy shot $24 (`enemy_shot_storm_eagle_gust`, bank $07).
- One spawns enemy type $55, which spawns enemy type $56 (`enemy_storm_eagle_egg`, `enemy_storm_eagle_chick`).
- It spawns $1928 type $29 objects (`effect_storm_eagle_debris`, bank $03).

States and steps: `storm_eagle_state_init` ($07:D869), `storm_eagle_state_intro` ($07:D8BE), `storm_eagle_intro_setup` ($07:D8D1), `storm_eagle_intro_descend` ($07:D902), `storm_eagle_intro_pose` ($07:D93D), `storm_eagle_intro_fill_health` ($07:D94A), `storm_eagle_intro_wait` ($07:D992), `storm_eagle_state_active` ($07:D9A1), `storm_eagle_sub_gust_dispatch` ($07:DA2A), `storm_eagle_gust_init` ($07:DA37), `storm_eagle_gust_land` ($07:DA98), `storm_eagle_gust_blow` ($07:DABD), `storm_eagle_gust_recover` ($07:DB27), `storm_eagle_sub_dive_dispatch` ($07:DB33), `storm_eagle_dive_init` ($07:DB44), `storm_eagle_dive_ascend` ($07:DB7D), `storm_eagle_dive_swoop` ($07:DBEC), `storm_eagle_dive_wait_reenter` ($07:DC10), `storm_eagle_dive_reenter` ($07:DC46), `storm_eagle_dive_recover` ($07:DC6C), `storm_eagle_sub_tornado_dispatch` ($07:DC7C), `storm_eagle_tornado_init` ($07:DC89), `storm_eagle_tornado_land` ($07:DCCD), `storm_eagle_tornado_fire` ($07:DCE4), `storm_eagle_tornado_recover` ($07:DD25), `storm_eagle_sub_egg_dispatch` ($07:DD31), `storm_eagle_egg_init` ($07:DD3E), `storm_eagle_egg_rise` ($07:DD71), `storm_eagle_egg_drop` ($07:DD82), `storm_eagle_egg_recover` ($07:DDD0), `storm_eagle_state_defeat` ($07:DDE0), `storm_eagle_play_flap_sound` ($07:DE3F), `storm_eagle_spawn_feather_effect` ($07:DE63).

### Spark Mandrill (`boss_spark_mandrill`, type $31)

Level 6, rematch in level 11. In `asm/bosses/spark_mandrill.asm`. The fight has six sub-states:

| Sub-state | What it does |
| --- | --- |
| 0 | Shakes the camera and fires two enemy shots $28 (`enemy_shot_mandrill_spark`, bank $08, sound $44). |
| 2, 6 | Land with sound $4D and a vertical shake. |
| 4 | Probes the tiles ahead three times and moves along X with a horizontal shake, with contact damage and `player_set_sub_state_36`. |
| 8 | Falls back with the accel helpers after a charged buster hit. |
| $0A | The Shotgun Ice reaction ("Weapon reactions"); also lands with sound $4D and a vertical shake. |

States and steps: `spark_mandrill_state_init`, `spark_mandrill_state_intro_dispatch`, `spark_mandrill_intro_flash_on`, `spark_mandrill_intro_flash_off`, `spark_mandrill_intro_fall`, `spark_mandrill_intro_land`, `spark_mandrill_intro_pose`, `spark_mandrill_intro_fill_bar`, `spark_mandrill_intro_start_fight`, `spark_mandrill_state_active`, `spark_mandrill_sub_spark_dispatch`, `spark_mandrill_spark_init`, `spark_mandrill_spark_fire`, `spark_mandrill_spark_recover`, `spark_mandrill_spark_end`, `spark_mandrill_sub_climb_dispatch`, `spark_mandrill_climb_init`, `spark_mandrill_climb_jump`, `spark_mandrill_climb_grab`, `spark_mandrill_climb_move`, `spark_mandrill_climb_drop`, `spark_mandrill_climb_land`, `spark_mandrill_climb_end`, `spark_mandrill_sub_punch_dispatch`, `spark_mandrill_punch_init`, `spark_mandrill_punch_dash`, `spark_mandrill_punch_impact`, `spark_mandrill_punch_recover`, `spark_mandrill_punch_end`, `spark_mandrill_sub_leap_dispatch`, `spark_mandrill_leap_init`, `spark_mandrill_leap_windup`, `spark_mandrill_leap_air`, `spark_mandrill_leap_land`, `spark_mandrill_leap_end`, `spark_mandrill_sub_pick_attack`, `spark_mandrill_sub_frozen_dispatch`, `spark_mandrill_frozen_init`, `spark_mandrill_frozen_fall`, `spark_mandrill_frozen_hold`, `spark_mandrill_frozen_shatter`, `spark_mandrill_frozen_end`, `spark_mandrill_state_defeat`.

### Boomer Kuwanger (`boss_boomer_kuwanger`, type $05)

Level 7, rematch in level 9. In `asm/bosses/boomer_kuwanger.asm`. It uses the struct variant `boomer_kuwanger` ("Variant"). Its entrance moves it in steps of 16 pixels across and then down. The fight has five sub-states:

| Sub-state | What it does |
| --- | --- |
| 0 | Faces the player, sound $53, spawns a $1928 type $34 object (`effect_kuwanger_afterimage`, bank $07), and moves along X until it touches a wall or a timer runs out. `BOOMER_KUWANGER_DASH_FRAMES` counts those frames; when it is 9 or more the next move comes from $06:C5B3 instead of $06:C5A3. |
| 2 | Throws enemy shot $1B (`enemy_shot_kuwanger_boomerang`, bank $03, the shot that keeps turning toward the player). |
| 4 | Moves along X with the terrain, with sound $50. It repeats while `BOOMER_KUWANGER_REPEAT_COUNT` is not 0, counting it down. |
| 6 | Holds the player (`player_set_sub_state_16`, sound $52). The handler also calls `player_take_damage` and `player_set_sub_state_8`. |
| 8 | The knock-back after a hit, then a random next sub-state. Sets `BOOMER_KUWANGER_REPEAT_COUNT` to 6-13 on a 6-in-16 chance when the health is below $11. |

`boomer_kuwanger_anim_start` starts the animation from $06:C597 (+7 while +$35 is set).

States and steps: `boomer_kuwanger_state_init` ($07:8A8B), `boomer_kuwanger_state_intro` ($07:8AD2), `boomer_kuwanger_intro_setup` ($07:8AE7), `boomer_kuwanger_intro_dash_x_1` ($07:8B1A), `boomer_kuwanger_intro_dash_y` ($07:8B59), `boomer_kuwanger_intro_dash_x_2` ($07:8B94), `boomer_kuwanger_intro_pose` ($07:8BCB), `boomer_kuwanger_intro_wait` ($07:8BF8), `boomer_kuwanger_state_active` ($07:8C1A), `boomer_kuwanger_sub_dash_dispatch` ($07:8CFC), `boomer_kuwanger_dash_init` ($07:8D09), `boomer_kuwanger_dash_windup` ($07:8D6D), `boomer_kuwanger_dash_move` ($07:8D94), `boomer_kuwanger_dash_recover` ($07:8DBA), `boomer_kuwanger_sub_throw_dispatch` ($07:8DE6), `boomer_kuwanger_throw_init` ($07:8DF1), `boomer_kuwanger_throw_release` ($07:8DFF), `boomer_kuwanger_throw_wait` ($07:8E4D), `boomer_kuwanger_sub_teleport_dispatch` ($07:8E5A), `boomer_kuwanger_teleport_init` ($07:8E69), `boomer_kuwanger_teleport_vanish` ($07:8E8F), `boomer_kuwanger_teleport_move` ($07:8EB1), `boomer_kuwanger_teleport_appear` ($07:8EEC), `boomer_kuwanger_teleport_recover` ($07:8F05), `boomer_kuwanger_sub_grab_dispatch` ($07:8F46), `boomer_kuwanger_grab_init` ($07:8F55), `boomer_kuwanger_grab_check` ($07:8F63), `boomer_kuwanger_grab_lift` ($07:8FA2), `boomer_kuwanger_grab_throw` ($07:8FD0), `boomer_kuwanger_grab_recover` ($07:8FE7), `boomer_kuwanger_sub_hurt_recoil` ($07:8FF4), `boomer_kuwanger_hurt_reset` ($07:9050), `boomer_kuwanger_hurt_to_throw` ($07:9059), `boomer_kuwanger_hurt_to_teleport` ($07:906A), `boomer_kuwanger_hurt_check_grab` ($07:9077), `boomer_kuwanger_state_defeat` ($07:907E), `boomer_kuwanger_pick_teleport_x` ($07:90C1), `boomer_kuwanger_teleport_x_near` ($07:90D6), `boomer_kuwanger_teleport_x_mid` ($07:90DB), `boomer_kuwanger_teleport_x_far` ($07:90E0), `boomer_kuwanger_teleport_x_edge` ($07:90FE), `boomer_kuwanger_try_start_grab` ($07:9113), `boomer_kuwanger_test_grab_range_28` ($07:9129), `boomer_kuwanger_test_grab_range` ($07:9131), `boomer_kuwanger_check_thrown_ceiling` ($07:9170).

### Chill Penguin (`boss_chill_penguin`, type $02)

Level 8, rematch in level 10. In `asm/bank_01.asm` ($01:B516 on).

- Fires enemy shot $1A (`chill_penguin_fire_on_frame` and `chill_penguin_spawn_shot`) and enemy shot 6.
- Spawns item type $12 (`item_blizzard_machine`, bank $07) and $1928 type 8 debris (`object_spawn_debris_burst`).
- Picks its moves with `chill_penguin_pick_next_action` (table $06:C45B).

States and steps: `chill_penguin_state_init` ($01:B523), `chill_penguin_state_intro` ($01:B581), `chill_penguin_intro_fall` ($01:B594), `chill_penguin_intro_land` ($01:B5AD), `chill_penguin_intro_spawn_item` ($01:B5CA), `chill_penguin_intro_fill_health` ($01:B5EF), `chill_penguin_intro_finish` ($01:B61E), `chill_penguin_state_active` ($01:B629), `chill_penguin_sub_idle` ($01:B6FF), `chill_penguin_idle_init` ($01:B70A), `chill_penguin_idle_step` ($01:B721), `chill_penguin_idle_wait` ($01:B786), `chill_penguin_sub_action_1` ($01:B796), `chill_penguin_action_1_init` ($01:B7A7), `chill_penguin_action_1_rise` ($01:B7EB), `chill_penguin_action_1_wait_jump` ($01:B826), `chill_penguin_action_1_fall` ($01:B84C), `chill_penguin_action_1_land` ($01:B86B), `chill_penguin_action_1_wait` ($01:B882), `chill_penguin_sub_action_2` ($01:B88E), `chill_penguin_action_2_init` ($01:B89B), `chill_penguin_action_2_anim` ($01:B8CC), `chill_penguin_action_2_slide` ($01:B8E1), `chill_penguin_action_2_wait` ($01:B92F), `chill_penguin_sub_action_3` ($01:B93B), `chill_penguin_action_3_jump_init` ($01:B94C), `chill_penguin_action_3_anim` ($01:B97A), `chill_penguin_action_3_jump_rise` ($01:B989), `chill_penguin_action_3_fall` ($01:B9A8), `chill_penguin_action_3_land` ($01:B9D9), `chill_penguin_action_3_wait` ($01:B9F0), `chill_penguin_sub_action_4` ($01:B9FC), `chill_penguin_action_4_init` ($01:BA0B), `chill_penguin_action_4_start_breath` ($01:BA4E), `chill_penguin_action_4_breath_1` ($01:BA6B), `chill_penguin_action_4_breath_2` ($01:BA95), `chill_penguin_action_4_wait` ($01:BAB3), `chill_penguin_sub_action_5` ($01:BABF), `chill_penguin_action_5_init` ($01:BAD0), `chill_penguin_action_5_hop_init` ($01:BADC), `chill_penguin_action_5_hop_fall` ($01:BB0A), `chill_penguin_action_5_slide` ($01:BB34), `chill_penguin_state_defeat` ($01:BB57).

Handlers embedded in its code: `enemy_shot_chill_penguin_ice_fall_bounce` ($01:BC60), `enemy_shot_chill_penguin_ice_move_x` ($01:BC7C) for enemy shot 6, and `effect_ice_fall_and_delete` ($01:BF05) for $1928 type 8.

## The Sigma stage bosses

### `boss_bospider` (type $63)

Level 9 (one), in `asm/bank_02.asm` ($02:DB7D-$02:E291).

- Calls `boss_exit_if_beaten` (which does nothing from level 9 up), holds the player during its entrance and fills its health with sound $0C.
- Plays songs $23 and $24, fires enemy shot $2B and spawns $1928 type $3C.
- While it dies it freezes the player and spawns random explosions with a vertical shake (sound $21). At the end it stores 4 in `$1F10` and 1 in `wram_sigma_progress`.

| Helper | What it does |
| --- | --- |
| `bospider_follow_rail` | Probes the tile 16 pixels up and 8 pixels to the side (-8 for a positive X speed, +8 for a negative one, 0 when still). On tile class $14 or $16 (not the class it saw last, kept in +$3D) it turns from climbing (sub-state 4) to moving in X (sub-state 6, X speed from $06:D6A2 + +$3E, negated for class $16), and from any other sub-state back to climbing (Y speed the negated table value). |
| `bospider_test_attack` | Counts the boss's enemy shots $2B with `enemy_shot_table_collect_same_type` (it sets its own type to $2B for the count). With fewer than four alive, Y below $017A and the player within $20 in Y, it saves the sub-state in +$03 and goes to sub-state $0A with +$35 = $20. |
| `bospider_spawn_effect_bospider_door` | Places a $1928 type $3C at the point from $06:D68C and $06:D692 picked by +$3A and +$3B, with the boss's animation, attributes and tile base. |
| `bospider_table_7fd000_clear` | On death, clears $7F:D000-$7F:D0DF. |
| `bospider_spread_from_middle`, `bospider_spread_from_middle_by_8` | Move the two halves of that table apart by one and eight bytes, filling the middle with +$0C ORed with $E0. The same fade as `enemy_vile_spread_from_middle`. |
| `enemy_shot_table_collect_same_type` ($02:E184) | The enemy-shot member of the bank $04 `*_collect_same_type` family: writes the slot addresses of enemy shots whose type equals this object's type from $0000 and returns twice the count in Y. |

States and steps: `bospider_state_init` ($02:DB8A), `bospider_state_intro` ($02:DBEF), `bospider_intro_setup` ($02:DBFB), `bospider_intro_fill_health` ($02:DC0A), `bospider_intro_wait` ($02:DC48), `bospider_state_active` ($02:DC6A), `bospider_sub_choose_phase` ($02:DCF1), `bospider_sub_aim_attack` ($02:DD38), `bospider_sub_wait_timer` ($02:DDB1), `bospider_sub_descend` ($02:DDBF), `bospider_sub_move_rail` ($02:DE05), `bospider_sub_lower_to_y100` ($02:DE24), `bospider_sub_attack_hold` ($02:DE94), `bospider_sub_rise_to_y0e0` ($02:DF39), `bospider_sub_open_core` ($02:DF56), `bospider_state_defeat` ($02:DF86), `bospider_defeat_hold` ($02:DF97), `bospider_defeat_shake` ($02:DFCB), `bospider_defeat_fade_setup` ($02:E003), `bospider_defeat_fade_white` ($02:E03F), `bospider_defeat_fade_out` ($02:E085), `bospider_defeat_finish` ($02:E0A1).

### `boss_rangda_bangda` (type $5D)

Level 10 (one). In `asm/bosses/rangda_bangda.asm`. It is the controller of a fight against three parts.

- State 0 loads palette set $112, sets `wram_stage_gfx_variant` to 8, holds the player and plays song $23. Once the player is past X $1400 it locks the camera there and spawns the parts, enemy types $5E, $5F and $60 (`enemy_rangda_bangda_eyes` fires enemy shot $26 with `enemy_rangda_bangda_eyes_spawn_rangda_bangda_shot`; `enemy_rangda_bangda_walls` applies tile patches). Then it steps through palette sets $B8-$BE, fills its health with sound $0C, frees the player and plays song $24.
- State 2 waits until `$1F3F`, `$1F40` and `$1F41` (one byte per part, written by the parts) ANDed together are $80, then applies tile patch 2.
- State 4 freezes the player, shakes the camera with random explosions (`object_spawn_effect_random`), and works the 224-byte table at $7F:D000 with `table_7fd000_clear`, `table_7fd000_spread_from_middle` and `table_7fd000_spread_8_from_middle`. The two spread routines move the bytes outward from the middle with block moves and write +$3D ORed with $E0 into the one or eight middle bytes. Then it counts `wram_coldata_red`, `_green` and `_blue` down every second frame, and at 0 sets `wram_stage_exit` and `wram_sigma_progress` = 2.

States and steps: `rangda_bangda_state_intro_dispatch`, `rangda_bangda_intro_setup`, `rangda_bangda_intro_wait_player`, `rangda_bangda_intro_spawn_parts`, `rangda_bangda_intro_palette_step`, `rangda_bangda_intro_wait_start`, `rangda_bangda_intro_finish`, `rangda_bangda_state_active`, `rangda_bangda_sub_freeze_start`, `rangda_bangda_sub_attack_dispatch`, `rangda_bangda_attack_pick`, `rangda_bangda_attack_spawn_wave`, `rangda_bangda_attack_end`, `rangda_bangda_sub_phase_dispatch`, `rangda_bangda_phase_reset`, `rangda_bangda_phase_step_1`, `rangda_bangda_phase_step_2`, `rangda_bangda_phase_finish`, `rangda_bangda_state_defeat_dispatch`, `rangda_bangda_defeat_init`, `rangda_bangda_defeat_shake`, `rangda_bangda_defeat_clear_table`, `rangda_bangda_defeat_explode`, `rangda_bangda_defeat_fade_exit`, `rangda_bangda_defeat_done`, `rangda_bangda_spawn_part_a`, `rangda_bangda_spawn_part_b`, `rangda_bangda_update_part_coords`.

### `boss_d_rex` (type $61)

Level 11. In `asm/bosses/d_rex.asm`, with `enemy_shot_d_rex_energy_ball`, which it fires.

- Enemy type $62 (one in level 11) spawns it. That enemy slides BG2 in (`enemy_d_rex_lower_half_anchor_bg2` makes itself the BG2 anchor object) and watches the sub-state of the slot in its +$35 (`enemy_d_rex_lower_half_test_link_sub_state_0c`, `enemy_d_rex_lower_half_test_link_sub_state_0e`, `enemy_d_rex_lower_half_test_link_sub_state_10`).
- `d_rex_hit_flash_step` runs the hit flash on +$3C: step 2 sets +$28 to 5, plays sound $13 and starts a $3C-frame timer; step 4 blinks until the timer or the player's health runs out and restores the palette with `d_rex_load_palette` (palette set $19C while the player has health).
- `d_rex_test_near_link` is Z clear when the slot in +$37 is within 2 pixels in X.
- Its defeat is the same table fill and colour fade as `boss_rangda_bangda`'s, ending with `wram_stage_exit` and `wram_sigma_progress` = 3.

States and steps: `d_rex_state_init`, `d_rex_state_active`, `d_rex_sub_intro_freeze`, `d_rex_sub_intro_roar`, `d_rex_sub_nop`, `d_rex_sub_idle`, `d_rex_sub_decide`, `d_rex_sub_attack_a_dispatch`, `d_rex_attack_a_init`, `d_rex_attack_a_step`, `d_rex_attack_a_end`, `d_rex_sub_attack_b_dispatch`, `d_rex_attack_b_init`, `d_rex_attack_b_anim`, `d_rex_attack_b_move`, `d_rex_sub_recover`, `d_rex_sub_reposition`, `d_rex_sub_attack_c_dispatch`, `d_rex_attack_c_init`, `d_rex_attack_c_move`, `d_rex_attack_c_end`, `d_rex_sub_dash_dispatch`, `d_rex_dash_init`, `d_rex_dash_move`, `d_rex_dash_slam`, `d_rex_dash_anim`, `d_rex_dash_end`, `d_rex_sub_barrage_dispatch`, `d_rex_barrage_init`, `d_rex_barrage_aim`, `d_rex_barrage_wait`, `d_rex_barrage_prep`, `d_rex_barrage_fire_1`, `d_rex_barrage_fire_2`, `d_rex_barrage_cooldown`, `d_rex_barrage_end`, `d_rex_state_defeat_dispatch`, `d_rex_defeat_init`, `d_rex_defeat_shake`, `d_rex_defeat_clear_table`, `d_rex_defeat_explode`, `d_rex_defeat_fade_exit`, `d_rex_defeat_done`, `d_rex_aim_at_player`.

Enemy shot $2A: `enemy_shot_d_rex_energy_ball_state_init`, `enemy_shot_d_rex_energy_ball_state_active`, `enemy_shot_d_rex_energy_ball_sub_0`, `enemy_shot_d_rex_energy_ball_sub_1`, `enemy_shot_d_rex_energy_ball_sub_2`, `enemy_shot_d_rex_energy_ball_sub_3`, `enemy_shot_d_rex_energy_ball_sub_4`, `enemy_shot_d_rex_energy_ball_sub_5`, `enemy_shot_d_rex_energy_ball_sub_aim_y`, `enemy_shot_d_rex_energy_ball_sub_finish`, `enemy_shot_d_rex_energy_ball_state_delete`.

### `boss_sigma` (type $65)

Level 12 (one). In `asm/bosses/sigma.asm`, with `effect_wolf_sigma_part`. Ten states:

- It freezes the player and sends a sound command, runs an intro, puts the player into sub-state $3A, and fights in state $0A.
- When that health runs out it runs `boss_defeat_step`, loads new graphics (`stage_gfx_load_task_start_long`), spawns $1928 type $43 and two enemy type $6B objects, and fights again in states $0E-$12. The player can stand on the type $6B objects: `enemy_wolf_sigma_hand` calls `object_platform_collide_player` and fires enemy shot $30.
- Over the fight it fires enemy shots $2C, $2D, $31 and $32, spawns enemy type $26 and $1928 type $3E, starts the screen effect of `effect_dialogue_window_spawn_long`, and uses player sub-states $1E, $34 and $3A.
- `sigma_shake_timer` counts +$39 down and starts a horizontal camera shake every $F0 frames.
- `sigma_spawn_effect_random` spawns an explosion at a random point in a 64 × 64 box around it.
- At the end it stores 4 in `wram_sigma_progress`.

States and steps: `sigma_state_wait_trigger`, `sigma_state_door_dispatch`, `sigma_door_wait_camera`, `sigma_door_patch_1`, `sigma_door_patch_2`, `sigma_door_spawn_effect`, `sigma_state_velguarder_dispatch`, `sigma_velguarder_spawn`, `sigma_velguarder_wait`, `sigma_velguarder_ascend_init`, `sigma_velguarder_ascend`, `sigma_state_phase1_prep`, `sigma_state_phase1_intro_dispatch`, `sigma_phase1_load_gfx`, `sigma_phase1_wait_gfx`, `sigma_phase1_appear`, `sigma_phase1_cloak_init`, `sigma_phase1_cloak_anim`, `sigma_phase1_fill_bar`, `sigma_phase1_start_fight`, `sigma_state_phase1_active`, `sigma_p1_sub_slash_dispatch`, `sigma_p1_slash_init`, `sigma_p1_slash_windup`, `sigma_p1_slash_dash`, `sigma_p1_sub_jump_dispatch`, `sigma_p1_jump_init`, `sigma_p1_jump_windup`, `sigma_p1_jump_air`, `sigma_p1_sub_guard`, `sigma_p1_sub_recover`, `sigma_p1_sub_turn_idle`, `sigma_p1_sub_wall_jump_dispatch`, `sigma_p1_wall_jump_init`, `sigma_p1_wall_jump_windup`, `sigma_p1_wall_jump_air`, `sigma_p1_sub_dive_dispatch`, `sigma_p1_dive_init`, `sigma_p1_dive_windup`, `sigma_p1_dive_air`, `sigma_p1_sub_beam_fire`, `sigma_state_phase1_defeat`, `sigma_state_phase2_intro_dispatch`, `sigma_p2_intro_music`, `sigma_p2_intro_spawn_1`, `sigma_p2_intro_spawn_2`, `sigma_p2_intro_wait`, `sigma_p2_intro_fill_bar`, `sigma_p2_intro_start`, `sigma_state_phase2_active`, `sigma_p2_sub_pick_attack`, `sigma_p2_sub_idle`, `sigma_p2_sub_fire_left`, `sigma_p2_sub_fire_right`, `sigma_state_phase2_defeat_dispatch`, `sigma_p2_defeat_freeze`, `sigma_p2_defeat_unfreeze`, `sigma_p2_defeat_wait`, `sigma_p2_defeat_fall_1`, `sigma_p2_defeat_fall_2`, `sigma_p2_defeat_explode`, `sigma_p2_defeat_spawn_flash`, `sigma_p2_defeat_set_progress`, `sigma_p2_defeat_fade_out`.

## Variant

`boss_boomer_kuwanger` reuses the sprite set word (+$31, +$32) and never calls `object_queue_sprite_tiles`. So it gets the variant `boomer_kuwanger` (`config/structs.yaml`), which drops `OBJ_SPRITE_SET`, with a `direct_pages` hint at $07:8A7E:

| Field | Offset | Use |
| --- | --- | --- |
| `BOOMER_KUWANGER_DASH_FRAMES` | +$31 | Cleared when a dash starts and counted up every frame of it; read to pick the next move. |
| `BOOMER_KUWANGER_REPEAT_COUNT` | +$32 | Cleared at the start, set to 6-13 in sub-state 8 when the health is low, and counted down by one at a time in sub-state 4, which repeats until it is 0. |

The other bosses keep their own bytes above +$32 (no `obj` field there) or use `obj` fields with their normal meaning. The exceptions are `boss_sigma` and `effect_wolf_sigma_part`, which keep another slot in +$0C (`OBJ_SPAWN_FLAG_ADDR`) and read it as `(+$0C),y`. They get no variant, by the same rule as the other code-spawned objects that do this ([enemies.md](enemies.md), "Variants").
