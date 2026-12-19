# Enemies and other objects in bank $03

Phase 3c wave 17 (2026-12-18) named the object code in bank $03: the ride armor, 15 enemy handlers, 10 enemy shot handlers, 5 item handlers, 8 $1928 handlers and 3 $1D08 handlers, with their helpers. The player shots in bank $03 are in `weapons.md`. Lists, slots and the shared fields are in `objects.md`.

## Names

Handlers are named by list and type (`enemy_type_2f`, `enemy_shot_type_17`, `item_type_0d`, `obj_1928_type_2a`, `obj_1d08_type_15`), the same way as in banks $01 and $02. Helpers that one type uses carry its prefix (`enemy_34_spawn_pieces`). No handler got an enemy's real name: that needs the stage, the graphics set and the behaviour to point at one enemy, and the level numbers below have no stage names in any note yet. "Spawns in" gives the levels whose stage object list holds the type.

## Stage placement

`stage_objects_spawn_column` reads 7-byte entries from the stage object lists in bank $05 (`stage_objects.md`, `bank_05.md`): byte 0 picks the list in its low nibble (0 items, 1 the $1928 list, 2 the $1D08 list, 3 enemies, through `object_find_free_indexed`), bytes 1-2 are Y, byte 3 the type, byte 4 the parameter, bytes 5-6 X (bit 7 of byte 6 ends a column group). Reading the 13 lists (levels 0-12) gives the levels below. The heart tank (`item_type_0b`) is in exactly one list each of levels 1-8, one bit per level, which fits levels 1-8 being the eight Maverick stages and level 0 the intro stage (`game_modes.md`).

## Variants

Seven handlers reuse obj bytes in a way that holds through all of their own code, so they get a variant of `obj` (`config/structs.yaml`) and a `direct_pages` hint at their entry (`config/hints.yaml`). Shared helpers that also run for other objects still meet at `obj` and keep `OBJ_*` names.

| Variant | Parent | Dropped | Own fields | Used by |
| --- | --- | --- | --- | --- |
| `armor` | `obj` | `OBJ_SPRITE_SET`, `OBJ_SPAWN_FLAG_ADDR` | `ARMOR_HEALTH` (+$27), `ARMOR_EFFECT_COUNT` (+$31), `ARMOR_FACING` (+$33) | `enemy_type_2f`, `enemy_type_32`, `enemy_type_67` (hints at $03:C5AB, $03:CF70, $03:E7E1), and as parent of `ride_armor` |
| `ride_armor` | `armor` | `OBJ_TYPE` | `RIDE_ARMOR_FLAGS` (+$0A), `RIDE_ARMOR_TAP_TIMER` (+$0C), `RIDE_ARMOR_TAP_DIR` (+$0D), `RIDE_ARMOR_PAD_HELD` (+$36, 2), `RIDE_ARMOR_PAD_PRESSED` (+$3A, 2), `RIDE_ARMOR_DESTROY_STEP` (+$3E), `RIDE_ARMOR_KNOCKBACK_STEP` (+$40) | `ride_armor_main` (hint at $03:8000) |
| `enemy_01` | `obj` | `OBJ_SPRITE_SET` | `ENEMY_01_FACING` (+$33) | `enemy_type_01` (hint at $03:AE81) |
| `enemy_2c` | `obj` | `OBJ_SPRITE_SET` | `ENEMY_2C_CELL_X` (+$31), `ENEMY_2C_CELL_Y` (+$32), `ENEMY_2C_DEATH_TIMER` (+$33) | `enemy_type_2c` (hint at $03:BF44) |
| `item_13` | `obj` | `OBJ_GRAVITY`, `OBJ_X_ACCEL` | `ITEM_13_BASE_X` (+$1E, 2) | `item_type_13` (hint at $03:F27D) |

What the fields mean, and why they hold everywhere the variant is used:

- `armor` drops `OBJ_SPAWN_FLAG_ADDR` (+$0C) because the byte does not mean one thing in its handlers: `enemy_type_32` keeps the slot of another object there and reads that object's fields through it, `enemy_type_2f` and `enemy_type_67` come from stage lists and keep the spawn record there, and the ride armor uses it for the double tap timer. No `armor` field is given to +$0C.
- `ARMOR_HEALTH`: bits 0-6 are the health and bit 7 the "hit this frame" flag that the shot hit code sets (`collision.md`). All four handlers read it with `AND #$7F`; the ride armor starts at $10, `enemy_type_2f` at 3 (or $10 once it has boarded), `enemy_type_32` and `enemy_type_67` at $7F, refilled to $30. `ride_armor_main` clears bit 7 at the end of every frame.
- `ARMOR_EFFECT_COUNT`: `armor_spawn_effect_trail` spawns a $1928 type 9 effect every 4 frames while it is below 4 and adds one; every other write in the four handlers clears it before a slide or a landing.
- `ARMOR_FACING`: $40 facing right, 0 facing left, ORed into the attributes every frame. `armor_face_player` sets it from the player's X, the ride armor from the d-pad (`ride_armor_face_from_pad`), and the hit code from `$1F1B` (which the shot hit code sets to $40 or 0 from the shot's direction). A 16-bit `BIT $32` tests its bit 6. The RAM name `wram_ride_armor_heading` ($0E4B) is the same byte of the ride armor slot.
- `RIDE_ARMOR_FLAGS`: a bit field in place of the type byte. Bit 6 means the player is riding (the eject and blink code test it), bit 7 starts the destroy sequence, bit 3 marks a dash started by the action button, bit 2 is set once destroyed, bit 1 during the knockback.
- `RIDE_ARMOR_TAP_TIMER`, `RIDE_ARMOR_TAP_DIR`: the double tap reader in the ride armor's frame code: a first left or right press stores its direction bit and starts a 12-frame timer; the same direction again before it runs out starts sub-state $0E (a dash: X speed ±$0400 for up to $40 frames, sound $3B) with bit 3 of the flags clear; pressing the action of bit 7 of the pressed low byte starts it with bit 3 set.
- `RIDE_ARMOR_PAD_HELD`, `RIDE_ARMOR_PAD_PRESSED`: `ride_armor_main` copies the player's held and newly pressed pad words (`input.md`) here every frame (`wram_ride_armor_pad_data` is the same 6 bytes; the middle word is not written).
- `RIDE_ARMOR_DESTROY_STEP`: the step of `ride_armor_destroy_step`; `RIDE_ARMOR_KNOCKBACK_STEP`: the step of `ride_armor_knockback_step`.
- `ENEMY_01_FACING`: $40 when the player is to the right, else 0; ORed into the attributes at the end of every frame and tested as bit 6 when it picks its X speed.
- `ENEMY_2C_CELL_X`, `ENEMY_2C_CELL_Y`: the column and row of the 16-pixel cell being probed in its block-breaking grid (cell index = row × 8 + column in the byte map at $7F:F200). `ENEMY_2C_DEATH_TIMER`: set to $B4 when its health runs out, counted down with random explosions until it is deleted.
- `ITEM_13_BASE_X`: the platform's home X, set by `item_13_init` from $06:DB66. The run state compares the X position with it and turns the platform round $40 pixels either side. The handler never calls a helper that applies gravity.

Other handlers reuse obj bytes too but got no variant, because what the bytes hold was not traced through all of their code: `enemy_type_14` (+$31-+$33 counters), `obj_1928_type_2a` and `obj_1928_type_44` (window edges kept in the X speed and attribute bytes), and `obj_1928_type_2f` (a 24-bit buffer address kept in the X position bytes, and the animation byte as a write index).

The word at +$0C (`OBJ_SPAWN_FLAG_ADDR`, the spawn record of stage-placed objects) is reused by many objects that are spawned by code rather than from a stage list, and these handlers still print the `obj` name for it. As the slot of a parent or target object: `enemy_type_38` (13 uses, among them `enemy_38_follow_parent`, which reads the parent's fields through it with `(+$0C),y`), `enemy_type_32`, several handlers in `asm/enemies/enemy_shots.asm` (8 uses), the player shots in `asm/weapons/shots_bank_03.asm` (8 uses) and the spark of `obj_1928_type_2c` (set by `armor_spawn_obj_1928_2c`). As a tile patch number: `obj_1d08_type_1b` passes its low byte to `tile_patch_apply` and `tile_patch_apply_at` (set by `obj_1d08_type_1b_spawn_long`). As a floor Y: `obj_1928_type_2b`, when it is not 0 and the piece falls past it, puts the piece on that Y, clears the word and turns the Y speed round (one bounce). Such children are deleted with `object_delete_keep_record`, so the reused word is never treated as a record address. None got a variant here, because each list handler's use of +$0C was not checked against every handler that would share the variant. The four handlers `objects.md` lists in banks $01 and $02 are outside this wave.

## Ride armor

The ride armor lives in the one-slot list at $0E18 (`wram_ride_armor_exists`); `objects_update_all` runs `ride_armor_main` with D = $0E18. The code is in `asm/objects/ride_armor.asm` ($03:8000-$03:898D). Variant `ride_armor`.

`ride_armor_main` copies the pad words and the last position, jumps on the state (0 init, 2 run, 4 gone), clears the hit flag and puts the facing into the attributes. The init sets health $10, animation $4A, hitbox $BB4C and gravity $40. The run state deletes the armor (keeping its record) when it is far off screen, then:

- A hit (health bit 7): spawns a $1928 type $2C spark (`armor_spawn_obj_1928_2c`), sound 9, and starts the knockback; with the health at 0 it also sets the destroy flag and puts itself into sub-state 2 (on the floor) or $18 (in the air).
- Each frame it runs the double tap reader, the dash button test, the sub-state table (13 sub-states, $00-$18), `ride_armor_knockback_step`, the terrain, and, while ridden, copies its position and facing to the player. Then the destroy countdown, the visibility and `ride_armor_destroy_step`, and finally keeps itself inside the camera limits.

Helpers:

| Routine | What it does |
| --- | --- |
| `object_set_sub_state` | Stores A in +$02 and clears +$03. Shared with the armor enemies, several other enemies and enemy shot $19. |
| `ride_armor_test_exit_input` | Non-zero when up is held and the action of bit 7 of the pressed high byte is pressed. The sub-states that call it then go to sub-state $16, `ride_armor_exit`. |
| `ride_armor_exit` | Sub-state $16: lets the player out through `ride_armor_eject_player`. |
| `ride_armor_eject_player` | Puts the player into sub-state 6 with Y speed $0553 (upward), the normal hitbox ($A552), `sprite_set_player`, `PLAYER_RUN_SPEED` $0178 or $0375, gravity $40, and the $0C38 armor part overlays restarted; clears the riding bit. |
| `ride_armor_set_player_anim` | Stores A in the player's +$7B (the animation `player_state_ride_armor` plays) and clears `PLAYER_STEP`. |
| `ride_armor_set_walk_speed` | X speed $0178 or -$0178 by `ARMOR_FACING`. |
| `ride_armor_face_from_pad` | Left held faces left, right held faces right. |
| `ride_armor_walk_from_pad` | Calls `ride_armor_face_from_pad`; with left or right held sets the X speed to ±the word at +$34. Z clear when it moved. |
| `ride_armor_test_sub_state_2_4_a` | Z set when the sub-state is 2, 4 or $0A, the ones a dash can start from. |
| `ride_armor_test_move_held` | Non-zero while the d-pad holds the way it faces (or, for a dash started by the button, while it does not hold the other way and the action of bit 7 of the held low byte is held). |
| `ride_armor_spawn_player_shot` | Starts a player shot of type A (`player_shot_type_19` is the attack box, `weapons.md`). |
| `ride_armor_knockback_step` | Step 2 saves the speeds and gravity in +$41-+$46 and slides at the speed in +$3F; step 4 slows the slide with the accel helpers until the speed is below $40, then restores the saved X speed and gravity; on the floor it leaves effects with `armor_spawn_effect_trail`. |
| `ride_armor_destroy_step` | Step 2 ejects a rider, makes the wreck (`armor_spawn_wreck_debris` and the routine after it) and starts a $1E-frame countdown in +$2C; step 4 spawns random explosions until it runs out, then `object_spawn_effect_here` and state 4. |

## Armor enemies (types $2F, $32, $67)

Three enemies share the ride armor's knockback, spark, dust and wreck code, so they are the same kind of armored body. Variant `armor`. Shared helpers in `asm/enemies/armor.asm` ($03:CB05-$03:CE02):

| Routine | What it does |
| --- | --- |
| `armor_face_player` | `ARMOR_FACING` toward the player. |
| `armor_walk_toward_player` | Faces the player and sets the X speed to ±$0178. |
| `armor_test_player_within_x` | Carry clear when the player is closer in X than the word in A. |
| `armor_attack_contact` | While bit 6 of the animation flags is set, swaps in the attack hitbox ($CF45 + 4 × bits 4-5 of the animation flags), with damage 3 (6 for type $67), runs `enemy_contact_damage` (sound $3C on a hit), then restores hitbox $CF3B and damage 1. |
| `armor_knockback_step` | The enemies' knockback, on +$32: step 2 sets the slide speed from the damage taken (at most $0700, away from the hit); step 4 slides it down like `ride_armor_knockback_step`. |
| `armor_spawn_wreck_debris` | Sound $21 and ten $1928 type $2B pieces with random speeds from $06:CF51/$06:CF59. Also used by the ride armor. |
| `armor_spawn_obj_1928_2c` | Starts a $1928 type $2C spark with parameter A, facing as this object, and this slot in its +$0C. |
| `armor_spawn_obj_1928_10` | Starts a $1928 type $10 object (parameter $0B) at this object's position. |
| `armor_spawn_effect_pair` | When standing on collision class $11, two $1928 type 9 effects at the feet, 8-15 pixels to each side. |
| `armor_spawn_effect_trail` | When standing on class $11, one type 9 effect at the feet every 4 frames, at most four (`ARMOR_EFFECT_COUNT`). |
| `armor_test_tile_11_below` | Z set when the tile $22 or $10 pixels below is collision class $11. |

### Type $2F (`enemy_type_2f`)

Spawns in levels 2, 8 and 10. `asm/enemies/type_2f.asm`. A pilot that boards a ride armor and then fights in it:

- Init: unless the parameter is 1, it deletes itself when another type $2F is alive (`enemy_table_collect_same_type`). Health 3, hitbox $CF31. With a parameter of 0 or 1 (bit 7 clear) and no ride armor present it creates an empty one: it marks `wram_ride_armor_exists`, places it $20 pixels to the side away from the player and 16 pixels up, facing the player. Parameter 0 then stays as the pilot; parameter 1 deletes itself, so it only places an armor. A parameter with bit 7 set, or parameter 0 when a ride armor already exists, starts aboard (sub-state 6, health $10).
- Boarding: it jumps toward `wram_ride_armor_x_pos` (Y speed $0500). When it lands and the player is not riding the armor (bit 6 of the armor's flags, $0E22), it takes it over: health $10, hitbox $CF3B, and the ride armor slot is cleared. If the player is riding it, it goes to sub-state $14 instead.
- Fighting: walks toward the player at ±$0178 while not close (`armor_test_player_within_x`), punches with `armor_attack_contact` (sounds $38, $3B), drops at Y speed $FA80 and lands with a shake, sound $39 and two effects, and fires enemy shot $15. `enemy_2f_check_health_3` goes back to sub-state 2 unless the health is exactly 3.
- Hit: sound 9 (or $3C for shot types $19 and $1A, `$1F1D`), a spark and the knockback. At 0: state 4, the wreck debris and explosions.

### Type $32 (`enemy_type_32`)

Not in any stage list; spawned by bank $08 code. `asm/enemies/type_32.asm`. A larger armored enemy: health $7F, and every time a shot takes it to 0 the health is refilled to $30, so shots alone never beat it. It walks, punches, jumps and fires enemy shot $16, and it spawns enemy types $33 and $3C, $1928 type 9 smoke (`enemy_32_spawn_effect`, every 8 frames at +$11/-$0B) and $1928 type $2A (`obj_1928_type_2a_spawn_long`). `enemy_32_player_distance_class` returns X = 0, 2 or 4 for a player closer than $20, closer than $A0, or farther, which picks its next move. A hit by player shot type $1C (`$1F1D`, the shot that enemy type $0D in bank $08 spawns) sets bit 6 of +$10, puts it into sub-state $1C, adds one to `$1F3B` and puts the player into sub-state $2E. It also uses `player_set_sub_state_30`, `player_clear_sub_state` and songs.

### Type $67 (`enemy_type_67`)

Spawns in level 9 (one). `asm/enemies/type_67.asm`. The same body as type $32 with damage 6 for its punches: health $7F, refilled to $30 whenever a shot takes it to 0; spawns enemy $66 at the start (`enemy_67_spawn_enemy_66`, parameter 8), holds the player with `player_set_sub_state_1e` during its intro, reads `wram_checkpoint`, and also uses player sub-states $30 and $3C. `enemy_67_player_distance_class` is the same test as type $32's. Fires enemy shot $16 and spawns enemy $3C.

## Other enemies

| Type | Handler | Spawns in | File | What it does |
| --- | --- | --- | --- | --- |
| $01 | `enemy_type_01` | levels 2, 4, 5, 7, 9, 10; also spawned by bank $07 code | `enemies/type_01.asm` | Faces the player (`ENEMY_01_FACING`), moves with X speed ±$150 and the terrain, and after a hitbox overlap test switches to sub-state 4 (`enemy_01_set_sub_state_4`). Spawns enemy shot 1 and item 3; on death drops an item and an effect. Variant `enemy_01`. |
| $14 | `enemy_type_14` | levels 3 and 11 | `enemies/type_14.asm` | A boss: it deletes itself when `boss_exit_if_beaten` says the level's boss is beaten, holds the player (`player_set_sub_state_1e`), shakes the camera and waits $3C frames, loads palette set $1F0, throws four block debris bursts around itself (`enemy_14_spawn_block_debris`, four $1928 type $2B pieces from $06:C9D8 and one type $22), and applies tile patch 0. The fight state has five sub-states; it reacts to the type of the shot that hit (`$1F1D` 1-3, $0C, $15), starts a $B4-frame timer for shot types $0C and $15, sees incoming player shots within $50 × $24 pixels (`enemy_14_detect_player_shot`, 75% chance to react) and steps back 2 pixels a frame (`enemy_14_step_back`). `enemy_14_anim_start` picks its animation from $06:C95D. At 0 health it sets `wram_player_invulnerable` and `$1F0C`, then runs `boss_defeat_step`; from level 9 up it also plays song $1C. Spawns enemy shot 4 (`enemy_shot_type_04`, in the same file). |
| $18 | `enemy_type_18` | level 2; also spawned by `item_type_0d` | `enemies/type_18.asm` | Parameter 0, a falling block: only between X $05E0 and $0C20, it moves up into the ceiling, falls with a shake and sound $20, bounces, and on its last landing writes block $0227 where it lies. Touching the player from above takes 1 health (`player_take_damage`), except when the player is below it with bit 0 of `wram_upgrade_flags` set; a shot breaks it into debris (`enemy_18_spawn_block_debris`). Any other parameter makes one block breaker (duplicates delete themselves): for each live player shot it tests a 3 × 3 block square around the shot's hitbox point with `enemy_18_test_break_block`, which, inside X $05B0-$0C50 and Y $0250-$02F0, turns a collision $34 block that the shot overlaps into block $0226, redraws it, spawns debris and puts the shot into state 6. |
| $2C | `enemy_type_2c` | level 3 | `enemies/type_2c.asm` | Waits until the player is within $20 pixels vertically, then walks at $0140 and falls off edges. On the frames its animation marks, it breaks blocks in a grid of 16-pixel cells around an offset from $06:CE93: `enemy_2c_mark_cell` marks each cell visited and, for solid cells ($34 and up), marks it and its neighbours and spawns $1928 type $23 pieces; `enemy_2c_mark_cell_solid` marks a cell done. A solid cell shakes the screen. A second hitbox from $CE83 + 4 × the animation flags takes hits; at 0 health sound $21 and the death timer. Variant `enemy_2c`. |
| $2E | `enemy_type_2e` | levels 3, 4, 5, 9 | `enemies/type_2e.asm` | Faces the player and waits until `enemy_2e_test_player_ahead` sees the player within $30 pixels vertically with no wall in front, then walks, and fires enemy shot $10 aimed with `object_angle_to_player`. Drops an item. |
| $30 | `enemy_type_30` | levels 3, 4, 10, 11 | `enemies/type_30.asm` | Stands and fires enemy shot $14 (a lobbed shot) from $14 pixels in front and $0C up, with speeds worked out toward the player. On death it calls `enemy_drop_item` with A = 1. |
| $34 | `enemy_type_34` | level 2 | `enemies/type_34.asm` | Falls to the floor (`enemy_34_fall_to_floor`), lands with sound $20 and breaks into pieces (`enemy_34_spawn_pieces`, `enemy_34_spawn_debris`, $1928 type $2B with speeds from $06:D038-$06:D0AE), then faces the player and fires enemy shot $17. |
| $35 | `enemy_type_35` | level 3 | `enemies/type_35.asm` | Counts its own type at the start, flies across at X speed $0480, changes sub-state at random and dives (`object_apply_accel_down_left`/`_right`), probes the terrain and leaves type 9 effects. |
| $36 | `enemy_type_36` | levels 0, 2, 7, 8, 9 | `enemies/type_36.asm` | Flies toward the player: the direction comes from `object_angle_to_player` and the speed is 1.5 times the sine table entry (`enemy_36_set_speed_from_angle`); it curves with the four accel helpers and bobs with Y speed $0300. Drops an item. |
| $38 | `enemy_type_38` | none; spawned by `item_type_0f` and by itself | `enemies/type_38.asm` | A chain: the head faces the player and spawns further type $38 objects; each follows its parent in +$0C (`enemy_38_follow_parent`: X is the parent's X ± (+$3C + 8), Y a word from the parent's +$33 table by the parameter, minus 3). Drops an item. |
| $39 | `enemy_type_39` | level 4 | `enemies/type_39.asm` | A solid crusher: two solid boxes push the player (`enemy_39_push_player`, hitboxes $D160 and $D156), it moves with Y speeds $FE00 (down) and $0180 (up) and falls with gravity, lands with a shake and sound $3D, and carries the player (`object_carry_player`). Contact damage while it falls. |
| $3A | `enemy_type_3a` | level 8 | `enemies/type_3a.asm` | Starts moving up (Y speed $0180), swims in arcs with the four accel helpers, turns to the player (`enemy_3a_aim_at_player`, angle in +$36/+$38) and moves at half the sine table speed (`enemy_3a_set_speed_from_angle`), with a timer of $20 + ((slot / 32) + frame) AND 7 (`enemy_3a_set_timer`). Spawns $1928 types $30 and $31. Drops an item. |

## Enemy shots

In `asm/enemies/enemy_shots.asm` ($03:A605-$03:AE80), except type 4 (in `enemies/type_14.asm`).

| Type | Handler | Spawned by | What it does |
| --- | --- | --- | --- |
| 4 | `enemy_shot_type_04` | `enemy_type_14` | Flies straight with animation 2 or 3; contact damage. |
| $10 | `enemy_shot_type_10` | `enemy_type_2e` | Flies straight; deleted when its animation ends. |
| $13 | `enemy_shot_type_13` | bank $07 code | Flies in X; a player shot destroys it with an effect. |
| $14 | `enemy_shot_type_14` | `enemy_type_30` | Falls with gravity; deleted off screen. |
| $17 | `enemy_shot_type_17` | `enemy_type_34` | Aims at the player, falls, and on hitting bursts into $1928 type $2B debris with random speeds (`enemy_shot_17_spawn_debris`). |
| $19 | `enemy_shot_type_19` | enemy type 3 (bank $04) | Ten sub-states of hops and falls, using `object_set_sub_state`; `enemy_shot_19_cap_fall_speed` keeps the Y speed at -$0300 or above. A player shot can destroy it. |
| $1B | `enemy_shot_type_1b` | bank $07 code | Sound $51; aims at the player and then keeps turning toward it with `angle_between_points`. |
| $1C | `enemy_shot_type_1c` | bank $07 code | Flies, probes the terrain, and plays an end animation. |
| $25 | `enemy_shot_type_25` | bank $07 code | Bounces (Y speed $0606, then $FE80) with gravity and the terrain; a player shot can destroy it. |
| $27 | `enemy_shot_type_27` | not found | Flies straight; contact damage; deleted off screen. |

Enemy shots $15 and $16, which types $2F, $32 and $67 fire, have handlers in other banks.

## Items

In `asm/objects/items_bank_03.asm` ($03:EF35-$03:F40E). Four of them are platforms: they call `object_platform_collide_player` and `object_mark_player_contact`. Types $0E, $0F, $13 and $14 are spawned by bank $01 code next to `obj_1d08_04_compare_player_byte`.

| Type | Handler | What it does |
| --- | --- | --- |
| $0D | `item_type_0d` | In level 2 (two). A spawner: at random times it probes the terrain and starts an enemy type $18 on screen. |
| $0E | `item_type_0e` | A platform; each of its two main states jumps through four sub-states. |
| $0F | `item_type_0f` | A platform that moves up and down (Y speed ±$0100) and starts an enemy type $38 chain. |
| $13 | `item_type_13` | A platform moving in X: `item_13_init` sets animation $9C and, by parameter bits 2-4, a base X word from $06:DB66 (`ITEM_13_BASE_X`), the start X (that base plus $06:DB82) and the start Y ($06:DB74); `item_13_set_x_speed` takes the X speed from $06:DB90 by parameter bits 0-1. |
| $14 | `item_type_14` | A platform, laid out like type $0E. |

## $1928 objects

In `asm/objects/obj_1928_bank_03.asm` ($03:F40F-$03:FD7A).

| Type | Handler | What it does |
| --- | --- | --- |
| $28 | `obj_1928_type_28` | Falls with gravity while animating; deleted off screen. Spawned by bank $07 code. |
| $29 | `obj_1928_type_29` | Flies out left or right at random (X speed ±$0400) and rises. Spawned by bank $07 code. |
| $2A | `obj_1928_type_2a` | A screen effect: builds window HDMA tables each frame (`obj_1928_2a_build_window_hdma`), sets color math and window registers, starts a text box, loads palettes, and reads `wram_level_id` and `wram_sigma_progress`. Started by `obj_1928_type_2a_spawn_long`, which also sets `$1F3B` and bit 7 of `$1F2C` and takes the position from `wram_scratch` (called by enemies $1A, $32, $33, $5C, $65, $66, $67 and others). |
| $44 | `obj_1928_type_44` | A window HDMA effect like type $2A (`obj_1928_44_build_window_hdma`); starts a text box. Spawned by `player_spawn_ending_object`. |
| $2B | `obj_1928_type_2b` | A debris piece: falls with gravity and X acceleration; deleted off screen. The debris of many enemies and of broken blocks. |
| $2C | `obj_1928_type_2c` | A short spark; deleted when its animation ends. Spawned by `armor_spawn_obj_1928_2c`. |
| $2D | `obj_1928_type_2d` | Rises at Y speed $FF80 through a few animation steps. Spawned by bank $08 code. |
| $2F | `obj_1928_type_2f` | In level 5 (three). A wave effect on BG2: `obj_1928_2f_write_scroll_table` writes 32 scroll words to $7F:D000 or $7F:D042 (the half picked by bit 6 of +$0E), each the BG2 camera X plus a running phase from $7F:D084, and returns with DB $86. `obj_1928_2f_set_x_speed` sets X speed $0100. It also shakes the camera. |

`hdma_table_split_long_run` is shared by types $2A and $44: a window run longer than $7F lines is written as a $7F-line entry first (value byte from `wram_scratch`), and the rest is returned in A.

## $1D08 objects

In `asm/objects/obj_1d08_bank_03.asm` ($03:FD7B-$03:FE9F); `obj_1d08_type_1c` stays in `asm/bank_03.asm` because no label follows it before the padding at the end of the bank.

| Type | Handler | What it does |
| --- | --- | --- |
| $15-$1A | `obj_1d08_type_15` | Stage graphics switches, in every level. `obj_1d08_15_compare_player_byte` compares the player's word at an offset from $06:E4DC (by type - $15) with the object's own word there, the same test as `obj_1d08_04_compare_player_byte`. When the player crosses it one way, the high nibble of the parameter (`obj_1d08_15_param_high`) goes to `wram_stage_gfx_variant` (types $15, $18), `wram_stage_vram_variant` ($16, $19) or `wram_stage_palette_variant` ($17, $1A) and the matching load starts; crossing back loads the low nibble. |
| $1B | `obj_1d08_type_1b` | Applies tile patches (`tile_patch_apply`, `tile_patch_apply_at`) and deletes itself. Started by `obj_1d08_type_1b_spawn_long` (parameter and +$0C from `wram_scratch`, position from $2C/$2E), which enemy type $22 and item type 8 call. |
| $1C | `obj_1d08_type_1c` | In level 4 (nine). Starts an enemy type $2A near the player at random times (`enemy_table_collect_same_type`, `prng_next`). |
