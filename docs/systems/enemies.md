# Enemies and other objects in banks $03, $07 and $08

Phase 3c wave 17 (2026-12-18) named the object code in bank $03: the ride armor, 15 enemy handlers, 10 enemy shot handlers, 5 item handlers, 8 $1928 handlers and 3 $1D08 handlers, with their helpers. The player shots in bank $03 are in `weapons.md`. Lists, slots and the shared fields are in `objects.md`.

## Names

Handlers are named by list and type (`enemy_type_2f`, `enemy_shot_type_17`, `item_type_0d`, `obj_1928_type_2a`, `obj_1d08_type_15`), the same way as in banks $01 and $02. Helpers that one type uses carry its prefix (`enemy_34_spawn_pieces`). No handler got an enemy's real name: that needs the stage, the graphics set and the behaviour to point at one enemy. Wave 18 tied each level to its stage (`stage_banks.md`, "Which stage each level is"), so the levels below now name stages, but no graphics set was matched to an enemy. The one bank $03 boss, type $14, was renamed `boss_armored_armadillo` then and is described in `bosses.md`. "Spawns in" gives the levels whose stage object list holds the type.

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

Other handlers reuse obj bytes too but got no variant, because what the bytes hold was not traced through all of their code: `boss_armored_armadillo` (+$31-+$33 counters), `obj_1928_type_2a` and `obj_1928_type_44` (window edges kept in the X speed and attribute bytes), and `obj_1928_type_2f` (a 24-bit buffer address kept in the X position bytes, and the animation byte as a write index).

The word at +$0C (`OBJ_SPAWN_FLAG_ADDR`, the spawn record of stage-placed objects) is reused by many objects that are spawned by code rather than from a stage list, and these handlers still print the `obj` name for it. As the slot of a parent or target object: `enemy_type_38` (13 uses, among them `enemy_38_follow_parent`, which reads the parent's fields through it with `(+$0C),y`), several handlers in `asm/enemies/enemy_shots.asm` (8 uses), the player shots in `asm/weapons/shots_bank_03.asm` (8 uses) and the spark of `obj_1928_type_2c` (set by `armor_spawn_obj_1928_2c`). As a tile patch number: `obj_1d08_type_1b` passes its low byte to `tile_patch_apply` and `tile_patch_apply_at` (set by `obj_1d08_type_1b_spawn_long`). As a floor Y: `obj_1928_type_2b`, when it is not 0 and the piece falls past it, puts the piece on that Y, clears the word and turns the Y speed round (one bounce). Such children are deleted with `object_delete_keep_record`, so the reused word is never treated as a record address. None got a variant here, because each list handler's use of +$0C was not checked against every handler that would share the variant. The four handlers `objects.md` lists in banks $01 and $02 got variants in wave 18 ("Banks $07 and $08", "Variants" below).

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

Not in any stage list; spawned by `enemy_type_1a` (the intro stage). `asm/enemies/type_32.asm`. A larger armored enemy: health $7F, and every time a shot takes it to 0 the health is refilled to $30, so shots alone never beat it. It walks, punches, jumps and fires enemy shot $16, and it spawns enemy types $33 (`enemy_32_spawn_enemy_33`) and $3C, $1928 type 9 smoke (`enemy_32_spawn_effect`, every 8 frames at +$11/-$0B) and $1928 type $2A (`obj_1928_type_2a_spawn_long`). `enemy_32_player_distance_class` returns X = 0, 2 or 4 for a player closer than $20, closer than $A0, or farther, which picks its next move. A hit by player shot type $1C (`$1F1D`, the shot that enemy type $0D in bank $08 spawns) sets bit 6 of +$10, puts it into sub-state $1C, adds one to `$1F3B` and puts the player into sub-state $2E. It also uses `player_set_sub_state_30`, `player_clear_sub_state` and songs.

### Type $67 (`enemy_type_67`)

Spawns in level 9 (one). `asm/enemies/type_67.asm`. The same body as type $32 with damage 6 for its punches: health $7F, refilled to $30 whenever a shot takes it to 0; spawns enemy $66 at the start (`enemy_67_spawn_enemy_66`, parameter 8), holds the player with `player_set_sub_state_1e` during its intro, reads `wram_checkpoint`, and also uses player sub-states $30 and $3C. `enemy_67_player_distance_class` is the same test as type $32's. Fires enemy shot $16 and spawns two enemy $3C (`enemy_67_spawn_enemy_3c`, parameters from $06:D800).

## Other enemies

| Type | Handler | Spawns in | File | What it does |
| --- | --- | --- | --- | --- |
| $01 | `enemy_type_01` | levels 2, 4, 5, 7, 9, 10; also spawned by `enemy_43_spawn_enemy_01` | `enemies/type_01.asm` | Faces the player (`ENEMY_01_FACING`), moves with X speed ±$150 and the terrain, and after a hitbox overlap test switches to sub-state 4 (`enemy_01_set_sub_state_4`). Spawns enemy shot 1 and item 3; on death drops an item and an effect. Variant `enemy_01`. |
| $14 | `boss_armored_armadillo` | levels 3 and 11 | `bosses/armored_armadillo.asm` | The Maverick of level 3; see `bosses.md`. |
| $18 | `enemy_type_18` | level 2; also spawned by `item_type_0d` | `enemies/type_18.asm` | Parameter 0, a falling block: only between X $05E0 and $0C20, it moves up into the ceiling, falls with a shake and sound $20, bounces, and on its last landing writes block $0227 where it lies. Touching the player from above takes 1 health (`player_take_damage`), except when the player is below it with bit 0 of `wram_upgrade_flags` set; a shot breaks it into debris (`enemy_18_spawn_block_debris`). Any other parameter makes one block breaker (duplicates delete themselves): for each live player shot it tests a 3 × 3 block square around the shot's hitbox point with `enemy_18_test_break_block`, which, inside X $05B0-$0C50 and Y $0250-$02F0, turns a collision $34 block that the shot overlaps into block $0226, redraws it, spawns debris and puts the shot into state 6. |
| $2C | `enemy_type_2c` | level 3 | `enemies/type_2c.asm` | Waits until the player is within $20 pixels vertically, then walks at $0140 and falls off edges. On the frames its animation marks, it breaks blocks in a grid of 16-pixel cells around an offset from $06:CE93: `enemy_2c_mark_cell` marks each cell visited and, for solid cells ($34 and up), marks it and its neighbours and spawns $1928 type $23 pieces; `enemy_2c_mark_cell_solid` marks a cell done. A solid cell shakes the screen. A second hitbox from $CE83 + 4 × the animation flags takes hits; at 0 health sound $21 and the death timer. Variant `enemy_2c`. |
| $2E | `enemy_type_2e` | levels 3, 4, 5, 9 | `enemies/type_2e.asm` | Faces the player and waits until `enemy_2e_test_player_ahead` sees the player within $30 pixels vertically with no wall in front, then walks, and fires enemy shot $10 aimed with `object_angle_to_player`. Drops an item. |
| $30 | `enemy_type_30` | levels 3, 4, 10, 11 | `enemies/type_30.asm` | Stands and fires enemy shot $14 (a lobbed shot) from $14 pixels in front and $0C up, with speeds worked out toward the player. On death it calls `enemy_drop_item` with A = 1. |
| $34 | `enemy_type_34` | level 2 | `enemies/type_34.asm` | Falls to the floor (`enemy_34_fall_to_floor`), lands with sound $20 and breaks into pieces (`enemy_34_spawn_pieces`, `enemy_34_spawn_debris`, $1928 type $2B with speeds from $06:D038-$06:D0AE), then faces the player and fires enemy shot $17. |
| $35 | `enemy_type_35` | level 3 | `enemies/type_35.asm` | Counts its own type at the start, flies across at X speed $0480, changes sub-state at random and dives (`object_apply_accel_down_left`/`_right`), probes the terrain and leaves type 9 effects. |
| $36 | `enemy_type_36` | levels 0, 2, 7, 8, 9 | `enemies/type_36.asm` | Flies toward the player: the direction comes from `object_angle_to_player` and the speed is 1.5 times the sine table entry (`enemy_36_set_speed_from_angle`); it curves with the four accel helpers and bobs with Y speed $0300. Drops an item. |
| $38 | `enemy_type_38` | none; spawned by `item_type_0f` and by itself | `enemies/type_38.asm` | A chain: the head faces the player and spawns further type $38 objects; each follows its parent in +$0C (`enemy_38_follow_parent`: X is the parent's X ± (+$3C + 8), Y a word from the parent's +$33 table by the parameter, minus 3). Drops an item. |
| $39 | `enemy_type_39` | level 4 | `enemies/type_39.asm` | A solid crusher: two solid boxes push the player (`enemy_39_push_player`, hitboxes $D160 and $D156), it moves with Y speeds $FE00 (down) and $0180 (up) and falls with gravity, lands with a shake and sound $3D, and carries the player (`object_carry_player`). Contact damage while it falls. |
| $3A | `enemy_type_3a` | level 8 | `enemies/type_3a.asm` | Starts moving up (Y speed $0180), swims in arcs with the four accel helpers, turns to the player (`enemy_3a_aim_at_player`, angle in +$36/+$38) and moves at half the sine table speed (`enemy_3a_set_speed_from_angle`), with a timer of $20 + ((slot / 32) + frame) AND 7 (`enemy_3a_set_timer`). Spawns $1928 types $30 (`enemy_3a_spawn_obj_1928_30`) and $31. Drops an item. |

## Enemy shots

In `asm/enemies/enemy_shots.asm` ($03:A605-$03:AE80), except type 4 (in `bosses/armored_armadillo.asm`).

| Type | Handler | Spawned by | What it does |
| --- | --- | --- | --- |
| 4 | `enemy_shot_type_04` | `boss_armored_armadillo` | Flies straight with animation 2 or 3; contact damage. |
| $10 | `enemy_shot_type_10` | `enemy_type_2e` | Flies straight; deleted when its animation ends. |
| $13 | `enemy_shot_type_13` | `enemy_type_17`, `enemy_type_2a`, `enemy_type_3f`, `enemy_type_50`, `enemy_type_58` | Flies in X; a player shot destroys it with an effect. |
| $14 | `enemy_shot_type_14` | `enemy_type_30` | Falls with gravity; deleted off screen. |
| $17 | `enemy_shot_type_17` | `enemy_type_34` | Aims at the player, falls, and on hitting bursts into $1928 type $2B debris with random speeds (`enemy_shot_17_spawn_debris`). |
| $19 | `enemy_shot_type_19` | enemy type 3 (bank $04) | Ten sub-states of hops and falls, using `object_set_sub_state`; `enemy_shot_19_cap_fall_speed` keeps the Y speed at -$0300 or above. A player shot can destroy it. |
| $1B | `enemy_shot_type_1b` | `boss_boomer_kuwanger` | Sound $51; aims at the player and then keeps turning toward it with `angle_between_points`. |
| $1C | `enemy_shot_type_1c` | `enemy_type_44` | Flies, probes the terrain, and plays an end animation. |
| $25 | `enemy_shot_type_25` | `enemy_type_5b` | Bounces (Y speed $0606, then $FE80) with gravity and the terrain; a player shot can destroy it. |
| $27 | `enemy_shot_type_27` | `enemy_type_17` (`enemy_17_init_shot_27`), `enemy_type_58` | Flies straight; contact damage; deleted off screen. |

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
| $28 | `obj_1928_type_28` | Falls with gravity while animating; deleted off screen. Spawned by `enemy_2a_spawn_pieces`. |
| $29 | `obj_1928_type_29` | Flies out left or right at random (X speed ±$0400) and rises. Spawned by `boss_storm_eagle`. |
| $2A | `obj_1928_type_2a` | A screen effect: builds window HDMA tables each frame (`obj_1928_2a_build_window_hdma`), sets color math and window registers, starts a text box, loads palettes, and reads `wram_level_id` and `wram_sigma_progress`. Started by `obj_1928_type_2a_spawn_long`, which also sets `$1F3B` and bit 7 of `$1F2C` and takes the position from `wram_scratch` (called by enemies $1A, $32, $33, $5C, $65, $66, $67 and others). |
| $44 | `obj_1928_type_44` | A window HDMA effect like type $2A (`obj_1928_44_build_window_hdma`); starts a text box. Spawned by `player_spawn_ending_object`. |
| $2B | `obj_1928_type_2b` | A debris piece: falls with gravity and X acceleration; deleted off screen. The debris of many enemies and of broken blocks. |
| $2C | `obj_1928_type_2c` | A short spark; deleted when its animation ends. Spawned by `armor_spawn_obj_1928_2c`. |
| $2D | `obj_1928_type_2d` | Rises at Y speed $FF80 through a few animation steps. Spawned by `enemy_1a_spawn_obj_1928_2d`. |
| $2F | `obj_1928_type_2f` | In level 5 (three). A wave effect on BG2: `obj_1928_2f_write_scroll_table` writes 32 scroll words to $7F:D000 or $7F:D042 (the half picked by bit 6 of +$0E), each the BG2 camera X plus a running phase from $7F:D084, and returns with DB $86. `obj_1928_2f_set_x_speed` sets X speed $0100. It also shakes the camera. |

`hdma_table_split_long_run` is shared by types $2A and $44: a window run longer than $7F lines is written as a $7F-line entry first (value byte from `wram_scratch`), and the rest is returned in A.

## $1D08 objects

In `asm/objects/obj_1d08_bank_03.asm` ($03:FD7B-$03:FE9F); `obj_1d08_type_1c` stays in `asm/bank_03.asm` because no label follows it before the padding at the end of the bank.

| Type | Handler | What it does |
| --- | --- | --- |
| $15-$1A | `obj_1d08_type_15` | Stage graphics switches, in every level. `obj_1d08_15_compare_player_byte` compares the player's word at an offset from $06:E4DC (by type - $15) with the object's own word there, the same test as `obj_1d08_04_compare_player_byte`. When the player crosses it one way, the high nibble of the parameter (`obj_1d08_15_param_high`) goes to `wram_stage_gfx_variant` (types $15, $18), `wram_stage_vram_variant` ($16, $19) or `wram_stage_palette_variant` ($17, $1A) and the matching load starts; crossing back loads the low nibble. |
| $1B | `obj_1d08_type_1b` | Applies tile patches (`tile_patch_apply`, `tile_patch_apply_at`) and deletes itself. Started by `obj_1d08_type_1b_spawn_long` (parameter and +$0C from `wram_scratch`, position from $2C/$2E), which enemy type $22 and item type 8 call. |
| $1C | `obj_1d08_type_1c` | In level 4 (nine). Starts an enemy type $2A near the player at random times (`enemy_table_collect_same_type`, `prng_next`). |

## Banks $07 and $08

Phase 3c wave 18 (2026-12-18) named the object code in banks $07 and $08: 52 enemy handlers, 8 bosses (`bosses.md`), 21 enemy shot handlers, 3 item handlers, 15 $1928 handlers, 8 $1D08 handlers and 2 $0C98 handlers, with their helpers, and the password screen code at the start of bank $07 (`option_and_password.md`). Names follow the bank $03 rules above. "Spawns in" gives the levels of the stage lists that hold the type; the stage of each level is in `stage_banks.md` ("Which stage each level is": 1 Launch Octopus, 2 Sting Chameleon, 3 Armored Armadillo, 4 Flame Mammoth, 5 Storm Eagle, 6 Spark Mandrill, 7 Boomer Kuwanger, 8 Chill Penguin, 0 the intro stage, 9-12 the Sigma stages). No enemy got a real name: the level tells the stage, but nothing in the ROM that the code reads names an ordinary enemy, and the graphics sets were not matched to enemies.

### Variants

| Variant | Parent | Dropped | Own fields | Used by |
| --- | --- | --- | --- | --- |
| `enemy_37` | `obj` | `OBJ_Y_SPEED`, `OBJ_GRAVITY`, `OBJ_X_ACCEL`, `OBJ_TERRAIN_FLAGS`, `OBJ_WALL_TILE` | `ENEMY_37_REFUSED` (+$1C), `ENEMY_37_WINDOW_X_OFFSET` (+$1E), `ENEMY_37_WINDOW_INSET` (+$1F), `ENEMY_37_BUFFER` (+$2B, 2), `ENEMY_37_WINDOW_BIT` (+$2D) | `enemy_type_37` (hint at $07:A45F) |
| `boomer_kuwanger` | `obj` | `OBJ_SPRITE_SET` | `BOOMER_KUWANGER_DASH_FRAMES` (+$31), `BOOMER_KUWANGER_REPEAT_COUNT` (+$32) | `boss_boomer_kuwanger` (hint at $07:8A7E; `bosses.md`) |
| `obj_1d08_05` | `obj` | `OBJ_SCREEN_FLAGS`, `OBJ_ANIM_FLAGS` | `OBJ_1D08_05_SPAWN_TIMER` (+$0E, 2) | `obj_1d08_type_05` (hint at $01:FC57) |
| `obj_1d08_1e` | `obj` | `OBJ_ANIM_FLAGS` | `OBJ_1D08_1E_SPAWNED` (+$0F) | `obj_1d08_type_1e` (hint at $02:FE7B) |
| `obj_1928_27` | `obj` | `OBJ_SPAWN_FLAG_ADDR`, `OBJ_ANIM_FLAGS`, `OBJ_ANIM_STEP` | `OBJ_1928_27_WAVE_PHASE` (+$0C, 2), `OBJ_1928_27_BUFFER` (+$0F, 2), `OBJ_1928_27_WAVE_TIMER` (+$14, 2) | `obj_1928_type_27` (hint at $02:F7C8) |
| `obj_1928_18` | `obj` | `OBJ_X_ACCEL` | `OBJ_1928_18_LAST_PLAYER_SUB_STATE` (+$1F) | `obj_1928_type_18` (hint at $02:EF14) |

The last four are the bank $01 and $02 handlers that `objects.md` listed as reusing obj bytes ("Slot fields").

- `enemy_37` keeps a window effect in the bytes that a moving enemy would use for its speed and terrain: it never moves in Y or tests terrain. `ENEMY_37_REFUSED` is cleared at init and set to 1 only there, right after `object_delete`, when 4 or more type $37 enemies are already alive (`enemy_table_collect_same_type`) or `$1F2C` is $C0 (both window bits taken); the handler then skips the rest of the frame. `ENEMY_37_WINDOW_BIT` is the window bit it takes from `$1F2C`: $40, or $80 when `$1F2C` is already $40; it ORs the bit into `$1F2C` and picks its HDMA buffers by it. `ENEMY_37_WINDOW_X_OFFSET` is the window's X offset from the enemy ($18 or $E8 by facing). `ENEMY_37_WINDOW_INSET` is a running total: `enemy_37_shrink_window` adds $18 per step until it is $F0, when the window is released (`enemy_37_release_window`) and the enemy deleted; the window code adds it to one edge and subtracts it from the other. `ENEMY_37_BUFFER` (a word, cleared with 16-bit A and read with 16-bit A, toggled in its low byte) picks which of two window tables `enemy_37_build_window_table` writes.
- `OBJ_1D08_05_SPAWN_TIMER` starts at 1 and counts down by one each frame, but only while `obj_1d08_05_test_player_near` returns 0 (the player within $80 pixels in both X and Y). When it reaches 0 the object spawns an enemy type $10 at camera X + $90 and reloads $1A4, also when no enemy slot was free.
- `OBJ_1D08_1E_SPAWNED` is set once the object has spawned its $1928 type $38; before that the sub-state byte counts the two enemy type $3F it spawns.
- `OBJ_1928_27_WAVE_PHASE`, `OBJ_1928_27_WAVE_TIMER`, `OBJ_1928_27_BUFFER`: the phase and timer of a water wave, and which of the two HDMA tables at $7F:DA1A and $7F:DA3C is written this frame (`obj_1928_27_write_wave_table`, values from $06:DFA1; `obj_1928_27_build_hdma_table`). The object is placed by the stage list, but its handler never reads +$0C as a record.
- `OBJ_1928_18_LAST_PLAYER_SUB_STATE` holds the player's sub-state from the last frame; the object follows the player's feet while they stand on tile class $0E and spawns $1928 type $0C splashes (`obj_1928_18_spawn_splash`) when it changes.

Handlers that reuse obj bytes but got no variant: `enemy_type_42` and `enemy_type_40` (speed and gravity bytes reused in only some states, not traced through all of them), `enemy_type_16`, `enemy_type_4f`, `enemy_type_1a` and `enemy_type_62` (only init stores, or uses not traced), and `boss_65` and `obj_1928_type_43`, which keep another slot in +$0C (the +$0C rule above).

### Enemies

| Type | Handler | Spawns in | File | What it does |
| --- | --- | --- | --- | --- |
| $0D | `enemy_type_0d` | levels 6, 11 | `enemies/type_0d.asm` | Moves along sloped floors (`object_floor_slope_index`, `object_floor_slope_class`) and probes the floor ahead (`enemy_0d_probe_floor_ahead`), with the accel helpers. Spawns player shot type $1C (`weapons.md`). Drops an item. |
| $16 | `enemy_type_16` | levels 7, 10 | `enemies/type_16.asm` | A platform the player can stand on (`object_platform_collide_player`); moves in X with the terrain and spawns enemy type $17. |
| $17 | `enemy_type_17` | levels 6, 7, 9, 10, 11; also spawned by `enemy_type_16` | `enemies/type_17.asm` | Fires enemy shots $13 and $27 in pairs (`enemy_17_init_shot_13`, `enemy_17_init_shot_27`), each with a $1928 type 9 effect (`enemy_17_init_effect`). Drops an item. |
| $1A | `enemy_type_1a` | none; spawned by the $1D08 type $0E handler in bank $02 (level 0) | `enemies/type_1a.asm` | A controller in the intro stage: holds the player, slides BG2 in (`bg2_scroll_slide_in_long`), loads graphics and a palette, plays song $23, starts the `obj_1928_type_2a` screen effect, and spawns enemy types $11, $32 and $3C and $1928 type $2D (`enemy_1a_spawn_obj_1928_2d`). |
| $2A | `enemy_type_2a` | none; spawned by `obj_1d08_type_1c` (level 4) | `enemies/type_2a.asm` | A solid crusher: pushes and carries the player, collides with the terrain (`enemy_2a_collide_terrain`), tests whether it crushes (`enemy_2a_test_crusher_hit`), spawns a row of $1928 type $31 objects 12 pixels apart (`enemy_2a_spawn_obj_1928_31`), breaks into $1928 type $28 pieces (`enemy_2a_spawn_pieces`), fires enemy shot $13, sound $55. `object_face_player_bank_07` is a bank $07 copy of `object_face_player`. |
| $2B | `enemy_type_2b` | level 3 | `enemies/type_2b.asm` | Slides on slopes with the accel helpers and bounces off walls (`enemy_2b_collide_wall`); pushes the player; `enemy_2b_record_y` records its Y and spawns effects. It writes blocks into the map (`block_map_write_long`, `bg1_draw_block_long`), shakes the camera, and spawns player shot type $1B. |
| $2D | `enemy_type_2d` | levels 3, 8, 10, 11 | `enemies/type_2d.asm` | Walks toward the player (`object_angle_to_player`), probing tiles, with step sounds 2 and 8 (`enemy_2d_play_step_sound`) and $1928 type $10 dust (`enemy_2d_spawn_obj_1928_10`); `enemy_2d_set_timer` sets its wait. `object_test_near_point_long` is a shared distance test. Drops an item. |
| $33 | `enemy_type_33` | level 9; also spawned by `enemy_type_32` | `enemies/type_33.asm` | A scripted scene: holds the player (`player_set_sub_state_1e`, `player_set_sub_state_32`), plays songs $25 and $26 and sounds, starts the `obj_1928_type_2a` effect, spawns enemy type $3C and player shot type $1C; `enemy_33_set_sub_state` steps it. |
| $37 | `enemy_type_37` | level 6 | `enemies/type_37.asm` | A window effect: `enemy_37_build_window_table` and `enemy_37_update_window` keep a window around it, `enemy_37_shrink_window` closes it, and `enemy_37_release_window` frees it; `enemy_37_spawn_obj_1928_30` spawns $1928 type $30. Sound $33. Variant `enemy_37`. Drops an item. |
| $3B | `enemy_type_3b` | level 7 | `enemies/type_3b.asm` | Moves up and down, turning round at tiles (`enemy_3b_bounce_vertical`); contact damage. |
| $3C | `enemy_type_3c` | none; spawned by `enemy_type_1a`, `enemy_type_33`, `enemy_type_32` (code it jumps to from its states), `enemy_67_spawn_enemy_3c` and `enemy_spawn_enemy_3c_long` | `enemies/type_3c.asm` | Has no hit or contact code: queues its sprite tiles and deletes itself in one of nine places. `enemy_spawn_enemy_3c_long` starts one at the position in `wram_scratch` (called by `enemy_type_66` and `enemy_type_69`). |
| $3D | `enemy_type_3d` | level 7 | `enemies/type_3d.asm` | Carries the player while it moves in Y (sounds $5D-$5F), shakes the camera and applies a tile patch. |
| $3E | `enemy_type_3e` | none; no spawner found | `enemies/type_3e.asm` | Counts its own type, spawns enemy type $3A and $1928 types $2B and $38. |
| $3F | `enemy_type_3f` | none; spawned by `obj_1d08_type_1e` (level 7) | `enemies/type_3f.asm` | Solid (`enemy_3f_push_player`, `object_solid_push_player`) and carries the player; moves in X, probes tiles, fires enemy shot $13. |
| $40 | `enemy_type_40` | level 9 | `enemies/type_40.asm` | Waits until the player overlaps it, then plays sound $70 and jumps (Y speed $0800, gravity $40). |
| $41 | `enemy_type_41` | level 5 | `enemies/type_41.asm` | Saves and restores its position (`enemy_41_save_position`, `enemy_41_restore_position`), applies tile patches, shakes the camera, sound $1B, spawns enemy type $29 and $1928 type $10 (`enemy_41_spawn_obj_1928_10`). |
| $42 | `enemy_type_42` | levels 7, 9, 11 | `enemies/type_42.asm` | A spawner: starts enemy type $43. |
| $43 | `enemy_type_43` | none; spawned by `enemy_type_42` | `enemies/type_43.asm` | Counts its own type, tests the player against it (`enemy_43_test_player_touch`) and spawns enemy type 1 $30 pixels ahead and $40 up (`enemy_43_spawn_enemy_01`). |
| $44 | `enemy_type_44` | levels 7, 9, 11 | `enemies/type_44.asm` | Solid; fires enemy shot $1C aimed with `object_angle_to_player`, sound $55. |
| $45 | `enemy_type_45` | none; spawned by `obj_1d08_type_1f` (level 6) | `enemies/type_45.asm` | Flies straight at speed $0300 in the direction its parameter picks, with contact damage; deleted once it has hurt the player or gone $140 pixels from its start. |
| $46 | `enemy_type_46` | level 5 | `enemies/type_46.asm` | Takes shots; applies a tile patch, shakes the camera and spawns a $1928 type 2 effect (`obj_1928_type_02_spawn_at`), sound $23. |
| $47 | `enemy_type_47` | level 4 | `enemies/type_47.asm` | Solid; rises (`object_apply_accel_up`), applies a tile patch, shakes the camera, sound $3F, spawns $1928 types $2B, $35 and $36. |
| $48 | `enemy_type_48` | level 5 | `enemies/type_48.asm` | The scene before `boss_storm_eagle`: solid and carries the player, puts the player into sub-state $46, clears the enemy shots (`enemy_shot_table_clear`) and the player's shots (`player_shots_cancel`), shakes the camera, loads graphics, applies a tile patch, and spawns enemy type $52 (the boss) and $1928 types $10 and $2B (`enemy_48_place_child_random`). |
| $49 | `enemy_type_49` | levels 4, 5; also spawned by enemy type $28 (bank $02) | `enemies/type_49.asm` | Moves and animates (`enemy_49_move_and_animate`), counts its own type, spawns $1928 type $2B (`enemy_49_place_child`). |
| $4A | `enemy_type_4a` | none; spawned by the enemy drop code in bank $04 | `enemies/type_4a.asm` | A short effect: sound $23, contact damage on the frames its animation marks, deleted when the animation ends. |
| $4B | `enemy_type_4b` | none; spawned by enemy type $28 (bank $02) | `enemies/type_4b.asm` | Moves in Y, dives (`object_apply_accel_down_left`), sound $2E, spawns $1928 types $0C and $10. |
| $4C | `enemy_type_4c` | level 4 | `enemies/type_4c.asm` | Fires enemy shot $1F. |
| $4D | `enemy_type_4d` | levels 3, 4, 5, 8; also spawned by `obj_1d08_type_1d` | `enemies/type_4d.asm` | A large solid enemy with several hitboxes (`enemy_4d_next_hitbox`): holds the player, loads palettes, spawns enemy types $4E (`enemy_4d_spawn_enemy_4e`) and $5C and $1928 types $10, $2B, $31 and $37 (`enemy_4d_spawn_obj_1928_37`, `enemy_4d_place_child`); `enemy_4d_slow_period` slows it for a while. Sounds $20, $2A, $4B. |
| $4E | `enemy_type_4e` | none; spawned by `enemy_type_4d` | `enemies/type_4e.asm` | Queues its sprite tiles, sound $44, deletes itself. |
| $4F | `enemy_type_4f` | level 4 | `enemies/type_4f.asm` | Moves in X and turns at a set range (`enemy_4f_turn_at_range`). |
| $50 | `enemy_type_50` | level 5 | `enemies/type_50.asm` | Faces the player and fires enemy shot $13 aimed with `object_angle_to_player`; spawns $1928 types 9, $2B and $38. |
| $51 | `enemy_type_51` | level 8 | `enemies/type_51.asm` | Jumps toward the player (`enemy_51_jump_toward_player`) and fires enemy shot $22. Drops an item. |
| $53 | `enemy_type_53` | level 8 | `enemies/type_53.asm` | Faces the player and fires enemy shot $23 aimed with `object_angle_to_player`. Drops an item. |
| $54 | `enemy_type_54` | level 8 | `enemies/type_54.asm` | Falls and dives with the terrain, sound $57, spawns $1928 types $10 and $2B. |
| $55 | `enemy_type_55` | none; spawned by `boss_storm_eagle` | `enemies/type_55.asm` | Falls at X speed ±$0200; when it lands it spawns four enemy type $56. |
| $56 | `enemy_type_56` | none; spawned by `enemy_type_55` | `enemies/type_56.asm` | Flies at the player (`object_angle_to_player`). |
| $57 | `enemy_type_57` | level 8 | `enemies/type_57.asm` | Counts its own type, spawns enemy type $3A and $1928 type $2B, applies a tile patch and shakes the camera. |
| $58 | `enemy_type_58` | none; spawned by `enemy_59_spawn_enemy_58` | `enemies/type_58.asm` | Fires enemy shots $13 and $27 with a $1928 type 9 effect. |
| $59 | `enemy_type_59` | level 5 | `enemies/type_59.asm` | A large solid platform that carries the player and falls; it spawns enemy types $58 (`enemy_59_spawn_enemy_58`) and $5A (`enemy_59_spawn_enemy_5a`), and `enemy_59_enter_state_8` starts its state 8. |
| $5A | `enemy_type_5a` | none; spawned by `enemy_59_spawn_enemy_5a` and by itself | `enemies/type_5a.asm` | Solid and carries the player; spawns another type $5A. |
| $5B | `enemy_type_5b` | levels 1, 6, 7, 9, 11 | `enemies/type_5b.asm` | Fires enemy shot $25 when the player is behind it (`enemy_5b_test_facing_away`), sound $1E, spawns $1928 type $10. Drops an item. |
| $5C | `enemy_type_5c` | none; spawned by `enemy_type_4d` (code it jumps to from its states) and by itself | `enemies/type_5c.asm` | Sends sound commands, starts the `obj_1928_type_2a` effect, frees the player; sound $AE. |
| $5E-$60 | `enemy_type_5e`, `enemy_type_5f`, `enemy_type_60` | none; spawned by `boss_5d` | `enemies/type_5e.asm`, `enemies/type_5f.asm`, `enemies/type_60.asm` | The parts of `boss_5d` (`bosses.md`). `enemy_type_5e` (`type_5e.asm`) fires enemy shot $26 (`enemy_5e_spawn_shot_26`, aimed by `enemy_5e_angle_to_player`, placed by `enemy_5e_place_from_param`); `enemy_type_5f` (`type_5f.asm`) spawns $1928 types $2B and $3B; `enemy_type_60` (`type_60.asm`) applies tile patches. The `armor` variant drops +$0C, so `enemy_type_32` prints it numerically (`$0C`). |
| $62 | `enemy_type_62` | level 11 | `enemies/type_62.asm` | Spawns `boss_61` (`bosses.md`). |
| $64 | `enemy_type_64` | level 9 | `enemies/type_64.asm` | Applies tile patches, sound $1B, spawns $1928 types $10 and $2B. |
| $66 | `enemy_type_66` | level 9; also spawned by `enemy_type_67` and `obj_1928_type_41` | `enemies/type_66.asm` | A scene in level 9: holds the player, plays songs $1A, $23, $25 and $26, starts the `obj_1928_type_2a` effect, spawns enemy types $3C and $69 (`enemy_66_spawn_enemy_69`) and $1928 type $42, and does the `$7F:D000` table fade of `boss_5d`. |
| $68 | `enemy_type_68` | level 12 | `enemies/type_68.asm` | Every $64 frames spawns an enemy type $6A while there are fewer than three. |
| $69 | `enemy_type_69` | none; spawned by `enemy_type_66` | `enemies/type_69.asm` | A boss-like fight in level 9: health fill (sound $0C), song $24, fires enemy shots $2E (`enemy_69_spawn_shot_2e`) and $2F, spawns $1928 type $31 (`enemy_69_spawn_obj_1928_31`), puts the player into sub-state $3E, and on death does the `$7F:D000` table fade (`enemy_69_spread_from_middle`, `enemy_69_table_7fd000_clear`). It does not call `boss_defeat_step`. |
| $6A | `enemy_type_6a` | none; spawned by `enemy_type_68` | `enemies/type_6a.asm` | Moves with the terrain and dives. Drops an item. |
| $6B | `enemy_type_6b` | none; spawned by `boss_65` | `enemies/type_6b.asm` | A platform the player can stand on, moving on a circle (`enemy_6b_circle_point`); fires enemy shot $30 (`enemy_6b_spawn_shot_30`). |

### Enemy shots

In `asm/enemies/enemy_shots_bank_07.asm`, `enemy_shots_bank_08.asm`, `enemy_shots_31_32.asm` and `enemy_shot_30.asm`, except $2A (in `bosses/boss_61.asm`).

| Type | Handler | Spawned by | What it does |
| --- | --- | --- | --- |
| $11 | `enemy_shot_type_11` | `boss_sting_chameleon` | Flies, falls, shakes the camera on landing, sound 2. |
| $1D | `enemy_shot_type_1d` | `boss_launch_octopus` | Sound $31. |
| $1E | `enemy_shot_type_1e` | `boss_launch_octopus` | Curves with the four accel helpers; a player shot can destroy it. |
| $1F | `enemy_shot_type_1f` | `enemy_type_4c` | Falls, probes tiles, sound $56. |
| $20 | `enemy_shot_type_20` | `boss_flame_mammoth` | Falls with the terrain, sound $5B. |
| $21 | `enemy_shot_type_21` | `boss_flame_mammoth` | Falls and runs along the floor until a wall (`enemy_shot_21_test_wall`), sounds $56 and $5C. |
| $22 | `enemy_shot_type_22` | `enemy_type_51` | Flies in X, sound $33; a player shot can destroy it. |
| $23 | `enemy_shot_type_23` | `enemy_type_53` | Flies straight, sound $34. |
| $24 | `enemy_shot_type_24` | `boss_storm_eagle` | Flies in X, queues its own sprite tiles, sound $5A. |
| $26 | `enemy_shot_type_26` | `enemy_5e_spawn_shot_26` | Flies straight. |
| $28 | `enemy_shot_type_28` | `boss_spark_mandrill` | Moves in X and Y, probing tiles, with the terrain. |
| $29 | `enemy_shot_type_29` | enemy type $26 (bank $02) | Moves with the up and down accel helpers. |
| $2A | `enemy_shot_type_2a` | `boss_61` | In `bosses/boss_61.asm`. |
| $2B | `enemy_shot_type_2b` | `boss_63` | Faces the player, falls, moves in X with the terrain; a player shot can destroy it. |
| $2C | `enemy_shot_type_2c` | `boss_65` | Contact damage only. |
| $2D | `enemy_shot_type_2d` | `boss_65` | Flies straight, sound $33. |
| $2E | `enemy_shot_type_2e` | `enemy_69_spawn_shot_2e` and itself | Flies and probes tiles, then splits into another type $2E. |
| $2F | `enemy_shot_type_2f` | `enemy_type_69` | Flies; when it overlaps the player it holds the player and spawns $1928 type $3F. |
| $30 | `enemy_shot_type_30` | `enemy_6b_spawn_shot_30` | Sound $44, contact damage. |
| $31, $32 | `enemy_shot_type_31`, `enemy_shot_type_32` | `boss_65` | Fly straight; $31 plays sound $33. |

### Items in bank $07

In `asm/objects/items_bank_07.asm`.

| Type | Handler | What it does |
| --- | --- | --- |
| $10 | `item_type_10` | In level 5 (three). A platform that falls (`object_platform_collide_player`, `object_apply_accel_down`). |
| $11 | `item_type_11` | Spawned by `obj_1d08_type_1d`. Falls, and on landing shakes the camera, plays sound $1A and applies a tile patch. |
| $12 | `item_type_12` | Spawned by `boss_chill_penguin`. Queues VRAM DMA, sound $73. |

### $1928 objects

In `asm/objects/obj_1928_bank_07.asm`, `obj_1928_bank_08.asm`, `obj_1928_type_42.asm`, `obj_1928_type_43.asm` and `obj_1928_3f_41.asm`.

| Type | Handler | What it does |
| --- | --- | --- |
| 6 | `obj_1928_type_06` | Spawned by `boss_spark_mandrill`. Falls; deleted when done. |
| 7 | `obj_1928_type_07` | Spawned by `boss_launch_octopus`. Falls; deleted when done. |
| $2E | `obj_1928_type_2e` | In level 5 (two). Counts its own type, spawns another type $2E, and clears a window (`obj_1928_2e_clear_window`). |
| $30 | `obj_1928_type_30` | Spawned by `enemy_37_spawn_obj_1928_30` and `enemy_3a_spawn_obj_1928_30`. Falls. |
| $34 | `obj_1928_type_34` | Spawned by `boss_boomer_kuwanger`. Plays an animation and deletes itself. |
| $36 | `obj_1928_type_36` | Spawned by `enemy_type_47`. Plays an animation and deletes itself. |
| $38 | `obj_1928_type_38` | Spawned by `enemy_type_3e`, `enemy_type_50` and `obj_1d08_type_1e`. Spawns $1928 type $39. |
| $39 | `obj_1928_type_39` | Spawned by `obj_1928_type_38`. Moves. |
| $3A | `obj_1928_type_3a` | Spawned by `obj_1d08_type_21`. Calls no helpers. |
| $3E | `obj_1928_type_3e` | Spawned by `boss_65`. Moves. |
| $3F | `obj_1928_type_3f` | Spawned by `enemy_shot_type_2f`. Frees the player (`player_clear_sub_state`) and deletes itself. |
| $41 | `obj_1928_type_41` | In level 9 (one). Holds the player and spawns enemy type $66. |
| $42 | `obj_1928_type_42` | Spawned by `enemy_type_66` (code it jumps to from its states). Counts enemies of one type and deletes itself. |
| $43 | `obj_1928_type_43` | Spawned by `boss_65`. Moves in Y, loads palettes, sound $46. |
| $45 | `obj_1928_type_45` | In level 0 (twelve). Loads a palette at its slot (`palette_load_set_at`). |

### $1D08 objects

In `asm/objects/obj_1d08_bank_07.asm` and `obj_1d08_bank_08.asm`; `obj_1d08_type_21` stays in `asm/bank_07.asm` and `obj_1d08_type_0d` in `asm/bank_08.asm`, because no label follows either before the padding at the end of its bank.

| Type | Handler | What it does |
| --- | --- | --- |
| 2 | `obj_1d08_type_02` | Levels 9, 10, 11. Writes blocks into the map and redraws them (`block_map_write_long`, `bg1_draw_block_long`) with effects. |
| 8 | `obj_1d08_type_08` | No stage list entry found. Tests its range and deletes itself. |
| $0C | `obj_1d08_type_0c` | Level 9. Starts a graphics load and deletes itself. |
| $0D | `obj_1d08_type_0d` | Level 6. |
| $1D | `obj_1d08_type_1d` | Level 2. Holds the player, loads graphics, applies a tile patch, and spawns enemy types 9 and $4D, item type $11 and $1928 type $2B. |
| $1F | `obj_1d08_type_1f` | Level 6 (nine). Spawns enemy type $45. |
| $20 | `obj_1d08_type_20` | Levels 5 and 10. Holds the player and spawns enemy type $52 (`boss_storm_eagle`). |
| $21 | `obj_1d08_type_21` | Level 6 (two). Spawns $1928 type $3A. |

### $0C98 objects

In `asm/objects/obj_0c98_bank_07.asm`. Both are spawned by player shot code in bank $03 (`weapons.md`): type 2 by `player_shot_type_0e` and `player_shot_type_17`, type 3 by `player_shot_type_16`.

| Type | Handler | What it does |
| --- | --- | --- |
| 2 | `obj_0c98_type_02` | Falls; deleted when done. |
| 3 | `obj_0c98_type_03` | Deleted when done. |
