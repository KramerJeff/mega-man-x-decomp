# Enemies and other objects in banks $01, $02, $03, $07 and $08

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
| $19 | `enemy_shot_type_19` | `enemy_type_03` (bank $04) | Ten sub-states of hops and falls, using `object_set_sub_state`; `enemy_shot_19_cap_fall_speed` keeps the Y speed at -$0300 or above. A player shot can destroy it. |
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

## Banks $01 and $02

Phase 3d wave 19 (2026-12-19) named the rest of the object handlers in banks $01 and $02 that the type tables in `asm/engine/object_types.asm` reach: 27 enemy handlers, 16 enemy shot handlers, 7 item handlers, 34 $1928 handlers and 15 $1D08 handlers, with the helpers they call. Names follow the bank $03 rules above. "Spawns in" or "Placed in" gives the levels of the stage lists that hold the type; "spawned by" names a routine with a traced spawn of the type (a find-free call followed by a store of the type to +$0A). A handler that neither a stage list nor a traced spawn reaches says so. The jump-table states of each handler stay `code_` labels, as in wave 17 and 18.

The handlers are in pieces under `asm/enemies/` and `asm/objects/` (`config/layout.yaml`). Five stay in the bank files: enemy shots $06 and $1A and $1928 type 8 sit between the main body of `boss_chill_penguin` and its later helpers (`chill_penguin_fire_on_frame` and after), so they stay with the boss, and `obj_1d08_type_0b` and `obj_1d08_type_22` are the last code of their banks, followed only by $FF padding, so no label can end a piece after them.

Shared helpers among them: the four `palette_*` helpers (`palette_copy_row_8_to_1_while_alive`, `palette_restore_row_1_by_param`, `palette_save_row_1_by_param`, `palette_param_save_offset`) sit in `enemies/type_21.asm` and are also called by `enemy_type_28`. `palette_copy_row_8_to_1_while_alive` copies palette row 8 to row 1 except colour 1, and does nothing while the player's health is 0; `object_spawn_obj_1928_0c_below` (in `enemies/type_24.asm`) is called by enemy types $24 and $25 and by `obj_1928_type_1a`; `obj_1d08_type_10` is also run directly by `obj_1928_type_19`; `object_test_player_in_range_long` (in `objects/obj_1d08_bank_02.asm`) is called by `obj_1d08_type_0f` and `enemy_type_2d`.

### Enemies

| Type | Handler | Spawns in / spawned by | File | What it does |
| --- | --- | --- | --- | --- |
| $06 | `enemy_type_06` | level 2 (four) | `enemies/type_06.asm` | Faces the player at init (+$33, ORed into the attributes each frame); fires enemy shot 5 from 6 pixels up (`enemy_06_spawn_shot_05`); breaks into three $1928 type 1 fragments (`enemy_06_spawn_fragments`) and uses `enemy_06_test_player_near`. |
| $08 | `enemy_type_08` | none; spawned by `boss_launch_octopus` ($01:C8DC) | `enemies/type_08.asm` | Deleted (record kept) when the parent's health (+$27 of the slot in +$0C) is 0; parameter bit 0 picks animation $21 or $19 and a speed entry; six states. |
| $09 | `enemy_type_09` | none; spawned by `obj_1d08_type_1d` ($07:FBAE) | `enemies/type_09.asm` | Health $40; two hitboxes ($C70B, then $C701); a hit with the player held (+$38) lets go with `player_set_sub_state_8`; walks with `enemy_09_probe_wall_ahead` (tiles $16, $26 and $36 ahead, $34 and up is a wall), fires enemy shot 7 (`enemy_09_set_shot_mode` sets the shot's +$26 to 2, or $FF so that it grabs), carries the player (`enemy_09_carry_player`), and below $20 health smokes (`enemy_09_spawn_damage_smoke`, $1928 type 9 at random offsets, more often as health drops). |
| $0B | `enemy_type_0b` | levels 2 (three), 8 (two) | `enemies/type_0b.asm` | Health 8, home position kept in +$33/+$35; at init spawns its enemy shot 8 blocks with `enemy_0b_spawn_shot` (deletes itself when none is free) and keeps them linked (`enemy_0b_update_shot_links`); on death an effect and a jump back to the home position; `enemy_0b_delete_if_home_out_of_range` deletes it when the home position is out of range. |
| $0E | `enemy_type_0e` | none; spawned by `boss_flame_mammoth` ($07:91BA) | `enemies/type_0e.asm` | Waits $3C frames, then follows the parent in +$0C: `enemy_0e_copy_parent_state` copies its state, sub-states and attributes (state $0A when the parent's +$36 is 0), `enemy_0e_copy_parent_position` its position, and `enemy_0e_anim_start_unless_parent_bit7` starts an animation unless bit 7 of the parent's +$37 is set. |
| $0F | `enemy_type_0f` | level 0 (fifteen) | `enemies/type_0f.asm` | At most four alive; health 4; fires enemy shot 9 at init; spawns a $1928 type $10; `enemy_0f_probe_below_sides` runs `enemy_0f_scan_below` at X - 8 and X + 8, which looks up to 16 blocks down for tile class $35 or $3B (Z set) and stops at class $34 or a non-empty class below $0D. |
| $10 | `enemy_type_10` | none; spawned by `obj_1d08_type_05` | `enemies/type_10.asm` | At most three alive (`enemy_table_collect_same_type`); starts with Y speed $FE00; stops in X when hit; drops an item (A = 0) on death; deleted (record kept) once off screen. |
| $11 | `enemy_type_11` | level 0 (three); also spawned by `enemy_type_1a` ($08:9511) | `enemies/type_11.asm` | Walks toward the player and fires enemy shot $0A; follows two paths from bank $05 (`enemy_11_follow_path_down`, `enemy_11_follow_path_across`); turns at walls and gaps (`enemy_11_check_wall_ahead`); breaks into $1928 type $0F pieces (`enemy_11_spawn_pieces`, `enemy_11_check_defeated`); a hit stores the state in +$3C and runs state $0A for four frames. |
| $12 | `enemy_type_12` | none; spawned by `enemy_type_11` ($01:D5E1) | `enemies/type_12.asm` | Copies the position, attributes, active byte and sub-state from the slot in +$33 every frame and adds a vertical offset +$35 that `enemy_12_step_offset` moves one pixel at a time toward the target in +$36; a solid platform that pushes and carries the player (`enemy_12_carry_player`, which also sets the target to 2 when the player lands). |
| $13 | `enemy_type_13` | levels 7, 9, 10 | `enemies/type_13.asm` | Flies in X at ±$0800 (parameter bit 6 picks the side); `enemy_13_climb_toward_player` sets Y speed ±$80 toward the player and moves only while `enemy_13_probe_ahead` finds a wall ($34 and up) ahead; fires enemy shot 2; drops an item (A = 1). |
| $15 | `enemy_type_15` | levels 0, 3, 8, 9, 10 | `enemies/type_15.asm` | Walks at $0180 on sloped floors (`object_floor_slope_index`); `enemy_15_test_player_right` sets attribute bit 6 and returns non-zero when the player is to the right; `enemy_15_turn_or_jump` turns round in the air or, on the floor, jumps (Y speed $0600, gravity $C0); a hit that leaves health $80 counts in +$3B. |
| $19 | `enemy_type_19` | levels 0, 8 | `enemies/type_19.asm` | Walks toward the player at ±$0140, fires enemy shot $0B; deleted with an effect at 0 health. |
| $1B | `enemy_type_1b` | none; spawned by `enemy_type_11` ($01:D5E1) | `enemies/type_1b.asm` | Rides on the parent in +$0C (`enemy_1b_follow_parent`) through four animation states. |
| $1C | `enemy_type_1c` | none; spawned by `obj_1d08_type_0f` | `enemies/type_1c.asm` | Health 2; `enemy_1c_jump_toward_player` faces the player, sets X speed ±$0400 and a Y speed from $06:CB1A (parameter 0) or $06:CB20; `enemy_1c_start_drop` stops it and sets Y speed $FA00; deleted (record kept) out of range. |
| $1D | `enemy_type_1d` | levels 1 (nine), 11 (five) | `enemies/type_1d.asm` | Health $0A; keeps its start X in the +$31 word and turns round $80 pixels either side of it (`enemy_1d_turn_at_range`); spawns $1928 type $17 (`enemy_1d_spawn_obj_1928_17` at its position, parameter 0; `enemy_1d_spawn_obj_1928_17_at` at X ± the scratch word, parameter 1); `enemy_1d_move_player` moves the player by the negated speed pair from $06:EE37 for the angle in +$35 and puts the player's speeds back (Y speed at most 0); `enemy_1d_take_damage` takes 2 health and at 0 does the death (state $0A, sound $23, `player_unfreeze`, clears the player's invulnerability and $0BE5, sets $0BB6). With +$3D set it reacts to `wram_shot_fired_type` through `object_take_hit_from_fired_shot` ($04:9DCD), which spawns a player shot of the type just fired (`wram_shot_fired_type` - 1) at its position with its hitbox and runs `enemy_take_shot_hit` and `shot_spawn_hit_effect` for it. |
| $1E | `enemy_type_1e` | level 2 (three) | `enemies/type_1e.asm` | Health 6; faces the player; spawns enemy type $1F (parameter from $06:CB4A by `prng_next` AND $F, 9 pixels up) when `enemy_1e_test_spawn_allowed` returns carry clear: the player in front within $40 pixels and fewer than six type $1F alive (it sets its own type to $1F while it counts). |
| $1F | `enemy_type_1f` | none; spawned by `enemy_type_1e` ($02:A87A) | `enemies/type_1f.asm` | Health 1, contact damage 1; X speed from $06:CB64 by parameter; destroyed with an effect when its centre is in a wall ($34 and up) or its health runs out (drops an item, A = 1). |
| $20 | `enemy_type_20` | levels 1 (four), 2 (eleven) | `enemies/type_20.asm` | Health 2; keeps its start X in +$36; `enemy_20_face_home_or_player` faces home when $80 or more away, else the player; `enemy_20_tick_shot_timer` counts +$35 down from $3C and then falls into `enemy_20_maybe_fire_shot_0c` (enemy shot $0C, 11 times in 32); spawns $1928 type $0C; drops an item (A = 1). |
| $21 | `enemy_type_21` | level 1 (two) | `enemies/type_21.asm` | A large scripted enemy with three states and sub-states (`enemy_21_pick_sub_state` from $06:CBB6). Spawns its parts: $1928 type $1C (`enemy_21_spawn_obj_1928_1c`, slot kept in the X speed word), item type $0A (`enemy_21_spawn_item_0a`, slot in the Y speed word), $1928 type $1E (`enemy_21_spawn_obj_1928_1e`, slot in +$0F), and moves all three up with it (`enemy_21_raise_children`); four enemy shots $0F (`enemy_21_spawn_shots_0f`, which the handler reaches by a `JMP`: sub-state from $06:CBCD picked at random, parameters 3 down to 0, offsets from $06:CBD5, 32 pixels up, this slot in their +$0C); $1928 types $1B (`enemy_21_spawn_obj_1928_1b`) and $20 (`enemy_21_spawn_obj_1928_20`) every 4 frames. Builds a window table at $7F:D000, sets `wram_split_bg2_vscroll` (`enemy_21_set_bg2_scroll`) and frees the window at the end (`enemy_21_release_window`); saves, restores and copies palette row 1 (the palette_* helpers); `enemy_21_test_player_angle` returns 1 when the player is at angle $15-$1B from it, $FF when far to the left; `enemy_21_accel_x` and `enemy_21_accel_y` change the speeds by ±4 and ±3 within limits; `enemy_21_wait_timer`; `enemy_21_test_player_in_view` first sets the angle limits +$38 ($0F-$15) and +$39 ($11-$17) from how fast it moves left and up (`enemy_21_view_angle_from_x_speed`, `enemy_21_view_angle_from_y_speed`); `enemy_21_drop_items` drops three items at offsets from $06:CBDD. The three spawn helpers do not test that a slot was found. |
| $22 | `enemy_type_22` | level 0 (two) | `enemies/type_22.asm` | Deletes itself at once when it starts left of the player; spawns a $1928 type $1F (slot in +$39), fires enemy shot $0D (`enemy_22_spawn_shot_0d`, also from a state), spawns enemy type $27 (`enemy_22_spawn_enemy_27`), item type 8 and $1928 types $22 and $25 (`enemy_22_spawn_obj_1928_25`); bobs (`enemy_22_bob_vertical`) and creeps left one pixel every second frame while +$3E lasts (`enemy_22_creep_left`). `enemy_22_fall_step` spawns random effects (`enemy_22_spawn_effect_random`), falls with the Y speed capped at $FB00 (`enemy_22_fall_capped`), collides, carries the player and crushes a standing player under it for $1F damage (`enemy_22_crush_player`); returns the floor bit. When the player is $200 or more ahead it frees the $1F slot, writes +$3B to $1E5E and +$31 to $1E60, and deletes itself. |
| $23 | `enemy_type_23` | none; spawned by `obj_1d08_type_14` | `enemies/type_23.asm` | Health $48. At init it deletes the first $1928 type $18 it finds (it sets its own type to $18 to count with `obj_list_1928_collect_same_type`), fills its trail (`enemy_23_reset_trail`) and spawns six enemy type $24 (parameters 0-10 in steps of 2) and one type $25 (slot in +$3A) at its position (`enemy_23_spawn_enemies_24_25`, which does not test for a free slot). Moves along a path: `enemy_23_set_speed_from_path` takes half the speed pair from $06:EE37 for the direction byte at $06:CC62 + +$38 (bit 7 ends the path, returned non-zero); `enemy_23_record_trail` writes X, Y and the frame to the next 5-byte entry of the ring at $7F:D200 when it has moved; spawns $1928 type $1A copies of its frame (`enemy_23_spawn_obj_1928_1a`) and $1D08 type $12 below it (`enemy_23_spawn_obj_1d08_12`); sound $35 every 16 frames. |
| $24 | `enemy_type_24` | none; spawned by `enemy_23_spawn_enemies_24_25` | `enemies/type_24.asm` | A body part of enemy type $23: health $18; `enemy_23_part_follow_trail` puts it on the parent's (+$0C) trail ring entry that lags by $06:CCF0 + parameter, with the facing and frame stored there (animation 9 + frame, or $12 + frame for parameter $0C); solid: `enemy_24_push_player` pushes the player out sideways (`enemy_24_test_player_x_plus_10` and `enemy_24_test_player_x_minus_10` return 0 when the player's X ± $0A is within $10 of its own) and carries a player standing on it. State 2 (shared with type $25) runs four sub-states, is drawn every second frame and drops $1928 type $0C objects at random times (`object_spawn_obj_1928_0c_below`, delay from $06:CD05); `enemy_23_part_drop_items` drops six items 2 pixels apart. |
| $25 | `enemy_type_25` | none; spawned by `enemy_23_spawn_enemies_24_25` | `enemies/type_25.asm` | The last body part of enemy type $23 (its slot is the parent's +$3A): the same follow, shared state 2 and item drops as type $24, with no solid push. |
| $26 | `enemy_type_26` | none; spawned by `boss_65` ($08:C498) | `enemies/type_26.asm` | A boss-like fight: waits 16 frames, health $20 with damage 6, holds the player during its intro (`player_set_sub_state_1e`, `player_clear_sub_state`), song $1E, sounds $0C, $77 and $7E; jumps at the player (`enemy_26_jump_toward_player`: X speed ±$0280, Y speed $0480, or $0280 in sub-state $0C, gravity $40), dashes (`enemy_26_start_dash`: X speed ±$0610, gravity $30, $28 or $10 by the distance to the player), waits random times (`enemy_26_random_timer`, `enemy_26_enter_sub_state_0a`), fires enemy shot $29, and on death breaks into 16 $1928 type $2B pieces (`enemy_26_spawn_debris`, parameters from $06:CD37). |
| $27 | `enemy_type_27` | levels 0, 5, 6, 9; also spawned by `enemy_22_spawn_enemy_27` | `enemies/type_27.asm` | Health 4, gravity $30; with a non-zero parameter it starts toward the player and is deleted outright (no record kept); `enemy_27_test_in_wall` sets +$34 when its centre is in a wall, which destroys it with an effect; drops an item (A = 1). |
| $28 | `enemy_type_28` | none; spawned by `item_type_0c` ($02:EBD3) | `enemies/type_28.asm` | A large solid body (`object_solid_push_player`, `enemy_28_mark_player_contact`, `object_carry_player`); health $40; position, sprite list and animation step from $06:CDAE by parameter. Bobs up and down, switching every $41 frames (`enemy_28_bob`); every $78 frames spawns an enemy type $49 (parameter $81) $14 pixels ahead (`enemy_28_spawn_enemy_49`); spawns up to six enemy type $4B at fixed points from $06:CDDA, one per free entry of the table at $1F3F (`enemy_28_spawn_enemies_4b`); two $1928 type $26 (`enemy_28_spawn_obj_1928_26`, followed by code that throws $1928 type $2B debris); $1928 type $0C splashes every 4 frames below it (`enemy_28_spawn_obj_1928_0c`). Saves, restores and copies palette row 1 like enemy type $21 (the palette_* helpers); `enemy_28_detach_bg2` copies the BG2 camera to $1EAA/$1EAC and clears `wram_bg2_anchor_object` when +$10 is set. |
| $29 | `enemy_type_29` | levels 0, 5, 6, 9; also spawned by `enemy_type_41` ($07:B675) | `enemies/type_29.asm` | Health $10, damage 3; a parameter with bit 7 set keeps it alive off screen; fires enemy shot $0E: `enemy_29_spawn_shot_0e` (parameter 0, offset from $06:CE06/$06:CE0E by an index from $06:CDF6) and `enemy_29_spawn_shot_0e_at` (parameter 1, at X + the scratch word, 6 pixels down); drops an item (A = 1). |

### Enemy shots

| Type | Handler | Spawned by | File | What it does |
| --- | --- | --- | --- | --- |
| $02 | `enemy_shot_type_02` | `enemy_type_13` ($02:9AF4) | `enemies/enemy_shot_02.asm` | Flies in X at ±$0200 for $3C frames with contact damage. |
| $06 | `enemy_shot_type_06` | `boss_chill_penguin` ($01:B721) | `asm/bank_01.asm` | Deleted when the parent's health is 0; slides in X at ±$0400; breaks (sound $78, `object_spawn_debris_burst`) on a wall, on contact, on a shot, or when it overlaps an enemy shot $1A with a non-zero parameter. |
| $07 | `enemy_shot_type_07` | `enemy_type_09` (code at $01:CDE4, $01:CE5A) | `enemies/enemy_shots_bank_01.asm` | Takes its attributes from the parent in +$0C; nine states (Y speed etc.); grabs the player on contact (`player_set_sub_state_16`, state $0A, anim $0C) and lets go with `player_set_sub_state_8` when the parent's +$37 is set; spawns ten $1928 type $0D pieces (`enemy_shot_07_spawn_chain`, params 1-10, this slot in their +$1A) and a $1928 type 9 effect at the parent (`enemy_shot_07_spawn_effect`); camera shake x. |
| $08 | `enemy_shot_type_08` | `enemy_0b_spawn_shot` | `enemies/enemy_shots_bank_01.asm` | Inits as type $0B's graphics then back to 8, sound $7D, health 3; a solid block: `enemy_shot_08_push_player` pushes the player out of hitbox $C0CE and carries them by its X change; destroyed by shots with an effect; `enemy_shot_08_delete` unlinks it from the parent. |
| $09 | `enemy_shot_type_09` | `enemy_type_0f` ($02:969D) | `enemies/enemy_shots_bank_02.asm` | Gravity $40; in contact with blocks it writes the map: `enemy_shot_09_write_floor_blocks` probes the floor 8 pixels to each side and, on class $34 or $35, writes block $0307 (or $0304 on $35, which sets bit 3 of `ENEMY_SHOT_09_BLOCK_SHAPE`) and then the block from $06:C0EA indexed by that shape byte once the wall bits are added, and clears the byte again, redrawing them, with sound $26 and six $1928 type $12 pieces (`enemy_shot_09_spawn_obj_1928_12`); `enemy_shot_09_probe_sides` probes the four neighbours 16 pixels away, sets bit 0 (right), bit 1 (below) and bit 2 (left) of `ENEMY_SHOT_09_BLOCK_SHAPE` for walls and redraws class $0F/$10 blocks (`enemy_shot_09_redraw_block`). It spawns seven $1928 type $11 links (`enemy_shot_09_spawn_obj_1928_11`, slots in +$31-+$3D, colour by level from $06:BAC2, all deleted again if any is missing) and moves the parent's Y by its own Y speed (`enemy_shot_09_move_parent_y`). |
| $0A | `enemy_shot_type_0a` | `enemy_type_11` ($01:DC5B) | `enemies/enemy_shots_bank_02.asm` | Flies in X at ±$0400 with contact damage; deleted off screen. |
| $0B | `enemy_shot_type_0b` | `enemy_type_19` ($02:A040) | `enemies/enemy_shots_bank_02.asm` | Takes enemy type $19's graphics (it sets its type to $19 for `enemy_init_common`); X speed from $06:C11F by parameter (negated for bit 7), gravity $40; `enemy_shot_0b_explode` plays sound $23 and switches to the explosion animation $25 with hitbox $C11B. |
| $0C | `enemy_shot_type_0c` | `enemy_20_maybe_fire_shot_0c` | `enemies/enemy_shots_bank_02.asm` | Takes enemy type $20's graphics; gravity $40, a random life from $06:C13D; destroyed with an effect when it lands or touches the player; a shot destroys it with an item drop. |
| $0D | `enemy_shot_type_0d` | `enemy_type_22` ($02:B9C8, `enemy_22_spawn_shot_0d`) | `enemies/enemy_shots_bank_02.asm` | Takes enemy type $22's graphics; parameter 0 flies with 8 times the speed pair at $06:EE87; seven states; spawns a $1928 type $10. |
| $0E | `enemy_shot_type_0e` | `enemy_29_spawn_shot_0e`, `enemy_29_spawn_shot_0e_at` | `enemies/enemy_shots_bank_02.asm` | Takes enemy type $29's graphics. Parameter 0 flies with X accel $0C; parameter 1 starts in state 4 with both speeds $FC00; every fourth frame of one state leaves a $1928 type $10 (parameter 2) behind (`enemy_shot_0e_spawn_obj_1928_10`). |
| $0F | `enemy_shot_type_0f` | `enemy_type_21` ($02:B6AC, four at a time, sub-state and parameter set by the spawner) | `enemies/enemy_shots_bank_02.asm` | Health 4, damage 2; X and Y speed $FC80 at start; a hit at 0 health sends it to state 4. Its sub-states move it in steps with seven helpers that each subtract a fixed X and add or subtract a fixed Y, named by the hex amounts (`enemy_shot_0f_shift_left_13_up_12`, `enemy_shot_0f_shift_left_11_down_11`, `enemy_shot_0f_shift_left_06_down_0d`, `enemy_shot_0f_shift_left_06_up_0e`, `enemy_shot_0f_shift_left_13_up_14`, `enemy_shot_0f_shift_left_16_down_16`, `enemy_shot_0f_shift_left_0e_up_15`) and `enemy_shot_0f_set_hitbox` picks hitbox $C19A-$C1AE by +$39. |
| $12 | `enemy_shot_type_12` | none; no spawner found by the scan | `enemies/enemy_shots_bank_02.asm` | Queues its own sprite tiles (set $05:B0F5) on odd values of +$37 and draws with the wide visibility test; three animation states. |
| $15 | `enemy_shot_type_15` | `enemy_type_2f` ($03:CA02) | `enemies/enemy_shots_bank_01.asm` | Flies in X at ±$0300 (by bit 6 of +$10) for $2A frames; contact damage. |
| $16 | `enemy_shot_type_16` | `enemy_type_32` ($03:D725), `enemy_type_67` ($03:EE93) | `enemies/enemy_shots_bank_01.asm` | Aimed at the player (`object_angle_to_player`, speeds from $06:EEB7), one time in four at double speed; on contact sound 9, animation $13 and `player_set_sub_state_2e`. |
| $18 | `enemy_shot_type_18` | `enemy_type_03` ($04:B5EE) | `enemies/enemy_shots_bank_01.asm` | Sound $44; plays an animation whose flags pick the hitbox ($C2D9 + flags); with bit 6 of `wram_weapon_energy`+9 (level 5's beaten bit) set it uses animation 5 and moves $44 up; deleted when the animation ends. |
| $1A | `enemy_shot_type_1a` | `chill_penguin_fire_on_frame`, `chill_penguin_spawn_shot` | `asm/bank_01.asm` | Deleted when the parent's health is 0. Parameter 0 flies in X at ±$0200 for $28 frames; six states; breaks into $1928 type 8 pieces. |

### Items

| Type | Handler | Placed in / spawned by | File | What it does |
| --- | --- | --- | --- | --- |
| $02 | `item_type_02` | levels 0-5 and 11; also dropped by the enemy drop code in bank $04 | `objects/items_bank_02.asm` | Health energy: hitbox $D8A5 (parameter 0) or $D89B, animation by parameter. On touch with health below the maximum it holds every list, freezes the player and adds 8 units (parameter 0) or 2, one every 4 frames with sound $0C; at full health it fills the first sub tank that is not full (sound $0D, sound $2B when it fills). Falls and blinks like item type 1. |
| $03 | `item_type_03` | none; spawned by `enemy_type_01` ($03:B0CB) | `objects/items_bank_01.asm` | A part of enemy type 1: the parent's slot is kept in the +$29 word; it takes the parent's attributes, state and sub-state each frame; health 8, takes shots (animation 7 when hit); at 0 health it drops an item (A = 3), adds one to the parent's +$37 and breaks into three $1928 type 4 pieces. |
| $07 | `item_type_07` | levels 1-4 and 6-8 (two each), 9 (five), 10 (three), 11 (six) | `objects/items_bank_01.asm` | A door: when the player touches it (unless invulnerable and recovering) it freezes the player, holds the lists, clears every enemy (`enemy_table_clear`, $04:A18C), enemy shot, item (`item_table_clear`, $04:A274; it then sets its own active byte back to $FF) and player shot, loads the palette for the current weapon, opens with sound $40 and opens the passage with `item_write_blocks_2x3`; then walks the player through at X speed $0074 while the camera limit ($1E5E/$1E60) moves to its X + 8, closes (sound $41 for parameter bit 7, else $40), writes the level's blocks back (`item_write_level_blocks_2x3`) and frees everything. |
| $08 | `item_type_08` | none; spawned by `enemy_type_22` ($02:BACA) | `objects/items_bank_02.asm` | Placed from $06:DA31/$06:DA35 by parameter; after $18 frames applies tile patch 0 (moving a standing player down 2 pixels), then falls with the Y speed capped at $FB00, carrying the player; on landing shakes the camera, starts a $1D08 type $1B tile patch (`obj_1d08_type_1b_spawn_long`), plays sound $25, spawns two $1928 type $22 (`item_08_spawn_obj_1928_22`) and nine $1928 type $24 (`item_08_spawn_obj_1928_24`), and deletes itself. |
| $0A | `item_type_0a` | none; spawned by `enemy_21_spawn_item_0a` | `objects/items_bank_02.asm` | A part of enemy type $21: health 6, damage 4, hitbox $DA9F; takes shots and deals contact damage. |
| $0C | `item_type_0c` | level 1 (one) | `objects/items_bank_02.asm` | Spawns enemy type $28 (slot in the X speed word); `item_0c_pick_section` picks sub-state 2, 4 or 6 by the player's X (below $1400, below $1710, beyond); slides BG2 in and stops it (`bg2_scroll_slide_in_long`, `bg2_scroll_stop_long`); `item_0c_set_screen_layers` sets the main and sub screen layers to $17 and $13, `item_0c_hide_bg2` takes BG2 off both; it also sets and clears +$10 of the enemy. |
| $16 | `item_type_16` | level 5 (one) | `objects/items_bank_01.asm` | A door like item type 7 (same states, sound $40), except that it keeps enemies of type $48 when it clears the enemy table (`enemy_table_clear_except_48`, $04:A1AB) and that its closed state writes a column of three blocks from $06:DBB6 (`item_16_write_block_column`) instead of the level's blocks. |

### $1928 objects

| Type | Handler | Placed in / spawned by | File | What it does |
| --- | --- | --- | --- | --- |
| $02 | `obj_1928_type_02` | `obj_1928_type_02_spawn_at`, `object_spawn_effect_here`, `object_spawn_effect_random` | `objects/obj_1928_bank_01.asm` | The common effect: plays the animation picked by the parameter in the player's priority bits ($0BB9) and deletes itself when it ends or leaves the screen. |
| $03 | `obj_1928_type_03` | `obj_1d08_type_09` | `objects/obj_1928_bank_01.asm` | Falls with gravity 4 for as many frames as its parameter, drawn on every second frame (the phase comes from its slot number). |
| $08 | `obj_1928_type_08` | `enemy_shot_type_1a` ($01:BD16); `object_spawn_debris_burst` (parameters 4-1) | `asm/bank_01.asm` | Deleted (record kept) when the parent's (+$0C) health is 0. Parameter 0 holds the player (`player_set_sub_state_1e`, unless the player is scripted, immune, dead or $1F0C is set) with animation $68; other parameters are debris pieces. |
| $09 | `obj_1928_type_09` | 13 spawners, among them `shot_spawn_hit_effect`, `boss_defeat_spawn_effect` and the armor helpers | `objects/obj_1928_bank_01.asm` | A small effect (animation $17 + parameter); with parameter bit 7 set it drifts out at X speed ±$00C0 (side from +$0C) and Y speed $0200, slowing down. |
| $0A | `obj_1928_type_0a` | none found by the scan | `objects/obj_1928_bank_01.asm` | Placed at the middle of the screen (camera + $80, + $70), waits $20 frames (counted in +$0C), plays animation $19 once and deletes itself. |
| $0B | `obj_1928_type_0b` | `player_spawn_state_overlay` | `objects/obj_1928_bank_01.asm` | Keeps running while its list is held; follows the player when the parameter is 0 and is deleted when the player's sub-state is no longer the byte at $06:DC64 + parameter or its animation ends. |
| $0C | `obj_1928_type_0c` | the player's water helpers (`player_spawn_splash_bubbles`, `player_spawn_breath_bubbles`, `player_water_surface_check`), `obj_1928_18_spawn_splash`, `object_spawn_obj_1928_0c_below` and enemy types $20, $28, $4B | `objects/obj_1928_bank_01.asm` | The splash and bubbles of player.md. With parameter bit 1 set it rises (Y speed $0140, $0200, or $00C0 for bit 7) and is deleted when the tile above it (`obj_1928_0c_tile_above`) is not water (class $0D or $0E); otherwise it plays a splash, copying $1F2D into +$19. |
| $0E | `obj_1928_type_0e` | `player_spawn_death_orbs` | `objects/obj_1928_bank_01.asm` | Flies out at twice the speed pair from $06:EE37 for the direction at $06:DC66 + parameter. |
| $0F | `obj_1928_type_0f` | `enemy_11_spawn_pieces` | `objects/obj_1928_bank_01.asm` | Placed relative to the parent in +$0C with the offset, speed and animation from the 9-byte entry at $06:DC76 + 9 × parameter (mirrored by facing); falls with gravity $40. |
| $10 | `obj_1928_type_10` | 25 spawners: `armor_spawn_obj_1928_10`, `enemy_2d_spawn_obj_1928_10`, `enemy_41_spawn_obj_1928_10`, `enemy_shot_0e_spawn_obj_1928_10`, the player effects and many enemies | `objects/obj_1928_bank_02.asm` | Dust and small effects: the graphics set, animation, frame and sprite list come from the 4-byte entry at $06:DD21 + 4 × parameter; deleted when the animation ends (parameter $1D uses the wide visibility test). Three more sub-states are set by spawners. |
| $11 | `obj_1928_type_11` | `enemy_shot_09_spawn_obj_1928_11` | `objects/obj_1928_bank_01.asm` | A link of enemy shot 9's chain: plays animation 5, then animation 6 once the parent gives it a sub-state. |
| $12 | `obj_1928_type_12` | `enemy_shot_09_spawn_obj_1928_12` | `objects/obj_1928_bank_01.asm` | A piece: speeds from $06:DDE3 by (frame + parameter) AND 7, gravity $40, $78 frames (counted in +$0C), drawn every second frame. |
| $13 | `obj_1928_type_13` | none found by the scan | `objects/obj_1928_bank_02.asm` | Uses graphics set 35; animation $27 + parameter; falls with gravity $40, with the wide visibility test. |
| $16 | `obj_1928_type_16` | level 1 (one) | `objects/obj_1928_bank_01.asm` | Runs only while the player is inside X $115C-$17FF and above Y $0350. Starts palette cycle 1; when its timer runs out it starts cycle 0 and applies tile patch $0B at seven points from $06:DE13/$06:DE23, and later four more patches (`obj_1928_16_apply_tile_patches`). Bobs up and down every $21 frames (`obj_1928_16_bob`), spawns $1928 type $1B every 15 frames while the count in +$0C lasts (`obj_1928_16_spawn_obj_1928_1b`), and when the player dies (health exactly $80) puts palette row 5 back from $05:D8E0 (`obj_1928_16_restore_palette`). |
| $17 | `obj_1928_type_17` | `enemy_1d_spawn_obj_1928_17`, `enemy_1d_spawn_obj_1928_17_at`, `obj_1d08_0f_spawn_obj_1928_17` | `objects/obj_1928_bank_02.asm` | Animation $2B + parameter; parameter 0 stays (state 2), others rise at Y speed $0100 (state 4); `obj_1928_type_17_tile_above` reads the tile over it. |
| $19 | `obj_1928_type_19` | levels 0 and 1 (three each) | `objects/obj_1928_bank_02.asm` | Outside level 0: unless a $1D08 type $10 exists, fills $7F:D000 with $880 bytes of tile word $2002 and queues it to VRAM $0BC0, sets the layers ($17/$13), color math ($02/$7F) and palette colour 1, starts a $1D08 type $10 and runs its first frame at once (D = the new slot, JSL to `obj_1d08_type_10`). In level 0: unless a $1D08 type $11 exists, clears the color math, sets TM to $13 and starts a $1D08 type $11 with parameter 4. Deletes itself (record kept) either way. |
| $1A | `obj_1928_type_1a` | `enemy_23_spawn_obj_1928_1a` | `objects/obj_1928_bank_02.asm` | A falling copy of enemy type $23's frame: animation $30 at the copied frame, sinks with gravity 8 (Y speed at least $FE00); while the tile 16 pixels below is water (class $0D) it drops a $1928 type $0C every 32 frames (`object_spawn_obj_1928_0c_below`); once out of the water or $140 below the camera's top limit ($1E5C) it spawns an effect, shakes the camera ($3C) and deletes itself. |
| $1B | `obj_1928_type_1b` | `enemy_21_spawn_obj_1928_1b`, `obj_1928_16_spawn_obj_1928_1b` | `objects/obj_1928_bank_02.asm` | Animation $1A. Parameter $80 weaves sideways: X speed swings between $047D and $FB83 every 15 frames with X accel $50 (`obj_1928_1b_weave_fast`); the other mode swings between $01C0 and $FE40 every $39 frames (`obj_1928_1b_weave_slow`); `obj_1928_1b_face_by_speed` mirrors it by the sign of the X speed. |
| $1C | `obj_1928_type_1c` | `enemy_21_spawn_obj_1928_1c` | `objects/obj_1928_bank_02.asm` | A part of enemy type $21 (graphics set 49, animation $33 frame 2). |
| $1E | `obj_1928_type_1e` | `enemy_21_spawn_obj_1928_1e` | `objects/obj_1928_bank_02.asm` | A part of enemy type $21 (graphics set 49, animation $33 frame 3). |
| $1F | `obj_1928_type_1f` | `enemy_type_22` ($02:B8E6) | `objects/obj_1928_bank_02.asm` | Animation $36 with graphics set 45's attributes; while in range plays sound $1C every sixth frame. |
| $20 | `obj_1928_type_20` | `enemy_21_spawn_obj_1928_20`, `obj_1d08_type_12` | `objects/obj_1928_bank_02.asm` | A piece with random speeds from $06:DE8B/$06:DE93, gravity 4, animation $39, for $78 frames. |
| $21 | `obj_1928_type_21` | level 0 (four) | `objects/obj_1928_bank_02.asm` | Deleted at once if the player is already to its right. X speed and sprite list from $06:DEA6/$06:DE9E by parameter bits 0-2, graphics set from $06:DE9B and animation $3A + bits 4-5; flies across in X; with animation $3C it leaves a $1928 type 9 smoke puff every 8 frames (`obj_1928_21_spawn_obj_1928_09`). |
| $22 | `obj_1928_type_22` | `item_08_spawn_obj_1928_22`, `armored_armadillo_spawn_block_debris`, `enemy_type_22` ($02:BB51), `item_09_spawn_obj_1928_22` | `objects/obj_1928_bank_02.asm` | Plays animation $17 + parameter and deletes itself at the end (wide visibility test). |
| $23 | `obj_1928_type_23` | `item_09_spawn_fragments`, `enemy_type_2c` ($03:C316) | `objects/obj_1928_bank_02.asm` | A piece: animation $37 (or $49 for parameter bit 7), gravity from $06:DF06 and speeds from $06:DEC6/$06:DEE6 by parameter; drawn every second frame. |
| $24 | `obj_1928_type_24` | `item_08_spawn_obj_1928_24` | `objects/obj_1928_bank_02.asm` | A piece: offset, speed bytes, gravity and frame from tables at $06:DF16-$06:DF43 by parameter (0-8), animation $27. |
| $25 | `obj_1928_type_25` | `enemy_22_spawn_obj_1928_25` | `objects/obj_1928_bank_02.asm` | A piece like type $24 with tables at $06:DF4C-$06:DF8D, animation $36; drawn every second frame. |
| $26 | `obj_1928_type_26` | `enemy_28_spawn_obj_1928_26` | `objects/obj_1928_bank_02.asm` | Graphics set 63, animation $3F + parameter; three states. |
| $31 | `obj_1928_type_31` | `player_spawn_dash_dust`, `player_spawn_level_8_idle_effect`, `player_shot_13_test_tile`, `enemy_2a_spawn_obj_1928_31`, `enemy_69_spawn_obj_1928_31`, enemy types $3A and $4D | `objects/obj_1928_bank_02.asm` | A puff: animation $17 + parameter, rises with gravity $10 (8 for a non-zero parameter) and deletes itself when the animation ends. |
| $32 | `obj_1928_type_32` | `enemy_type_03` ($04:B41E) | `objects/obj_1928_bank_02.asm` | Graphics set 92, animation $61; three states. |
| $33 | `obj_1928_type_33` | levels 0, 2-6, 9-11 | `objects/obj_1928_bank_02.asm` | A palette cycle controller: deletes itself if another type $33 exists, keeps running while its list is held, and starts palette cycle parameter + an offset ($0A in level 4 when bit 6 of `wram_weapon_energy`+15, level 8's beaten bit, is set; $0E in level 6 when bit 6 of `wram_weapon_energy`+9, level 5's beaten bit, is set; none in play sub-state 2); then steps it each frame while the player is alive. |
| $37 | `obj_1928_type_37` | `enemy_4d_spawn_obj_1928_37` | `objects/obj_1928_bank_02.asm` | Animation $26 with graphics set 37's attributes; three states with a random wait. |
| $3B | `obj_1928_type_3b` | `enemy_type_5f` ($08:B3DA) | `objects/obj_1928_bank_02.asm` | Graphics set 143, animation $9B frame 5 + parameter; follows the slot in +$0C and deletes itself when the animation ends. |
| $3C | `obj_1928_type_3c` | `boss_63` ($02:E1B9) | `objects/obj_1928_3c.asm` | Four states of animation; deleted when the parent's (+$0C) state is 6. |

### $1D08 objects

| Type | Handler | Placed in / spawned by | File | What it does |
| --- | --- | --- | --- | --- |
| $01 | `obj_1d08_type_01` | no stage list entry and no spawner found by the scan | `objects/obj_1d08_bank_01.asm` | Takes the window flag $1F2C (deletes itself if it is already taken) and keeps running while held; works out the window's left and right edges from the camera X against $0900 and $0B60, and `obj_1d08_01_build_window_hdma` writes a three-run window table into `wram_hdma_table_next` from the camera Y against $0160 and starts an HDMA channel ($41 to $26, WH0/WH1). |
| $03 | `obj_1d08_type_03` | level 5 (two) | `objects/obj_1d08_bank_01.asm` | One at a time; keeps its parameter in +$04 and copies it to the X each frame; `obj_1d08_03_pick_section` compares the player's Y with the two words at $06:E459 and changes the sub-state when the section changes; the sub-states slide BG2 in and stop it (`bg2_scroll_slide_in_long`, `bg2_scroll_stop_long`). |
| $04 | `obj_1d08_type_04` | levels 2, 3, 5, 9, 10, 11 | `objects/obj_1d08_bank_01.asm` | Runs with 16-bit A. When the player crosses it (`obj_1d08_04_compare_player_byte`) it spawns item types $0E, $0F, $13 or $14 (the platforms of enemies.md) by its sub-states. |
| $06 | `obj_1d08_type_06` | no stage list entry and no spawner found by the scan | `objects/obj_1d08_bank_01.asm` | While `obj_1d08_06_test_player_near` returns 0 (player within $80 pixels in X and Y) it counts down and every $78 frames starts an enemy type 7 (`boss_launch_octopus`'s type) at a random X up to $7F either side of the player (on an 8-pixel grid point) at its own Y. |
| $07 | `obj_1d08_type_07` | no stage list entry and no spawner found by the scan | `objects/obj_1d08_bank_01.asm` | The same with `obj_1d08_07_test_player_near`: every $5A frames starts an enemy type 2 (`boss_chill_penguin`'s type) at the camera X or X + $100, Y + $20, with parameter $40 or 0. |
| $09 | `obj_1d08_type_09` | level 2 (one) | `objects/obj_1d08_bank_01.asm` | Deleted when `wram_checkpoint` is not 0. For 10 frames it spawns three $1928 type 3 pieces a frame (random parameter $10-$4F, random Y speed, Y around $0200 + a step that grows by 6 every second frame, X $0080 ± $1F), then plays sound $2F and deletes itself (record kept). |
| $0B | `obj_1d08_type_0b` | levels 0-10 | `asm/bank_01.asm` | A checkpoint marker: deleted when `wram_checkpoint` is already at or past its number (parameter bits 0-5); when the player passes it (X, or Y when parameter bit 6 is set, in the direction of bit 7) it writes its number to `wram_checkpoint` and deletes itself. |
| $0E | `obj_1d08_type_0e` | level 0 (one) | `objects/obj_1d08_bank_02.asm` | Once the player's X reaches $1B60 it sets the camera limits $1E5E = $1B40 and $1E60 = $1D00 and `wram_checkpoint` = 2; once the camera X reaches $1AE0 it starts enemy type $1A (the intro stage controller) and deletes itself. |
| $0F | `obj_1d08_type_0f` | level 1 (five) | `objects/obj_1d08_bank_02.asm` | Parameter 0 starts in sub-state 6, others in 4; spawns enemy type $1C and $1928 type $17 (`obj_1d08_0f_spawn_obj_1928_17`, parameter 1); `object_test_player_in_range_long` returns 0 when the player is closer in X than the word at $06:E47B + X (and in Y too when Y is not 0); it is also called by `enemy_type_2d`. |
| $10 | `obj_1d08_type_10` | level 6 (two); also started by `obj_1928_type_19`, which runs its first frame at once | `objects/obj_1d08_bank_02.asm` | Sets the BG3 vertical scroll to the camera Y - $1F2D - $B0 (between 0 and $100) every frame; the first frame takes $1F2D and a timer from $06:E47F/$06:E480. It addresses its fields as plain bytes ($01, $04, $06, $07) because the direct call from `obj_1928_type_19` does not give the tracker a slot. |
| $11 | `obj_1d08_type_11` | none in the stage lists; started by `obj_1928_type_19` in level 0 (parameter 4) | `objects/obj_1d08_bank_02.asm` | A color math fade: when its step (`OBJ_1D08_11_STEP`, +$0B, which starts as the spawner's parameter) differs from the step last shown (`OBJ_1D08_11_SHOWN_STEP`) it writes it to `wram_coldata_red` and `wram_coldata_green` and half of it to `wram_coldata_blue`. While the player is alive `obj_1d08_11_step_from_camera_x` sets the step from the camera X: 0 at or past the last of the 16 words at $06:E4BC that the camera has reached, otherwise (distance to the nearer point - $40) / 12, at most 7. After the player dies it waits $3C frames (`OBJ_1D08_11_DEATH_WAIT`) and lowers the step by one every 4 frames. `OBJ_1D08_11_PREV_POINT` and `OBJ_1D08_11_DISTANCE` hold the last point passed and the distance to the next one. |
| $12 | `obj_1d08_type_12` | `enemy_23_spawn_obj_1d08_12` | `objects/obj_1d08_bank_02.asm` | For $78 frames (counted in +$0E) spawns a $1928 type $20 every 8 frames at its Y and a random X up to $1F to the right. |
| $13 | `obj_1d08_type_13` | level 5 (one) | `objects/obj_1d08_bank_02.asm` | Deleted (record kept) unless bit 6 of `wram_weapon_energy`+9 is set (level 5's beaten bit, the byte `boss_exit_if_beaten` reads for level 5). When the player passes to its right it pins all four camera limits ($1E5E, $1E60, $1E68, $1E6E) to the current camera and adds one to `wram_stage_exit`. |
| $14 | `obj_1d08_type_14` | level 1 (two) | `objects/obj_1d08_bank_02.asm` | Its first frame clears every enemy (`enemy_table_clear`, $04:A18C); the next starts enemy type $23 with its own parameter (Y $04A0 when the parameter is not 0) without testing for a free slot, and deletes itself. |
| $22 | `obj_1d08_type_22` | level 10 (one) | `asm/bank_02.asm` | Waits until the player is left of it, then as the player moves right of it loads palette sets $A6, $A8, ... (`palette_load_set`), one more each time (player X - its X) × 2 / 256 passes the step count, up to nine steps. |
### Variants in banks $01 and $02

Nine handlers reuse obj bytes with one meaning through all of their own code, so each got its own variant of `obj` (`config/structs.yaml`) and a `direct_pages` hint at its entry (`config/hints.yaml`). Shared helpers they call (`enemy_contact_damage`, `enemy_test_player_shots`, `object_anim_*`, `object_apply_accel_*`, `object_probe_tile_long` and the like) also run for other objects, so they meet back at `obj` and keep `OBJ_*` names.

| Variant | Dropped | Own fields | Used by |
| --- | --- | --- | --- |
| `item_03` | `OBJ_PROBE_X`, `OBJ_PROBE_Y` | `ITEM_03_PARENT_SLOT` (+$29, 2) | `item_type_03` (hint at $01:E16B) |
| `enemy_1d` | `OBJ_SPRITE_SET` | `ENEMY_1D_HOME_X` (+$31, 2) | `enemy_type_1d` (hint at $02:A341) |
| `enemy_shot_09` | `OBJ_X_ACCEL`, `OBJ_SPRITE_SET` | `ENEMY_SHOT_09_BLOCK_SHAPE` (+$1F), `ENEMY_SHOT_09_LINKS` (+$31, 14) | `enemy_shot_type_09` (hint at $02:85A2) |
| `item_0c` | `OBJ_X_SPEED` | `ITEM_0C_ENEMY_SLOT` (+$1A, 2) | `item_type_0c` (hint at $02:EBC8) |
| `obj_1928_0a` | `OBJ_SPAWN_FLAG_ADDR` | `OBJ_1928_0A_TIMER` (+$0C) | `obj_1928_type_0a` (hint at $01:F091) |
| `obj_1928_0f` | `OBJ_SPAWN_FLAG_ADDR` | `OBJ_1928_0F_PARENT_SLOT` (+$0C, 2) | `obj_1928_type_0f` (hint at $01:F36E) |
| `obj_1928_12` | `OBJ_SPAWN_FLAG_ADDR` | `OBJ_1928_12_TIMER` (+$0C) | `obj_1928_type_12` (hint at $01:F437) |
| `obj_1d08_10` | `OBJ_X_SUB`, `OBJ_X_POS`, `OBJ_Y_SUB` | `OBJ_1D08_10_SCROLL` (+$04, 2), `OBJ_1D08_10_INDEX` (+$06), `OBJ_1D08_10_TIMER` (+$07) | `obj_1d08_type_10` (hint at $02:FCB0) |
| `obj_1d08_11` | `OBJ_X_SUB`, `OBJ_X_POS`, `OBJ_Y_SUB`, `OBJ_Y_POS`, `OBJ_PARAM` | `OBJ_1D08_11_SHOWN_STEP` (+$04), `OBJ_1D08_11_PREV_POINT` (+$05, 2), `OBJ_1D08_11_DISTANCE` (+$07, 2), `OBJ_1D08_11_DEATH_WAIT` (+$09), `OBJ_1D08_11_STEP` (+$0B) | `obj_1d08_type_11` (hint at $02:FD0A) |

- `ITEM_03_PARENT_SLOT`: the slot of the `enemy_type_01` that spawned the part (`enemy_type_01` writes it at $03:B0CB). Every read in the handler is `LDX` of the word, then the parent's fields through `,X`; the handler never probes tiles.
- `ENEMY_1D_HOME_X`: its X at init; `enemy_1d_turn_at_range` turns it round $80 pixels either side. The handler queues no sprite tiles through +$31.
- `ENEMY_SHOT_09_BLOCK_SHAPE`: cleared at init and at the end of each floor write; `enemy_shot_09_write_floor_blocks` sets bit 3 on tile class $35 and `enemy_shot_09_probe_sides` ORs in bits 0-2 for walls, and the result indexes the block table at $06:C0EA. It is always 0 when the handler calls `object_apply_accel_down_left`, so that helper's read of +$1F as X accel adds nothing. `ENEMY_SHOT_09_LINKS`: the seven $1928 type $11 slots that `enemy_shot_09_spawn_obj_1928_11` stores; this names 12 operands at +$33-+$3D that were plain numbers before.
- `ITEM_0C_ENEMY_SLOT`: the slot of the enemy type $28 it spawns; cleared at init with the Y speed word, which is never used. The BG2 helpers it calls do not touch +$1A.
- `OBJ_1928_0A_TIMER`, `OBJ_1928_12_TIMER`: frame counters set at init ($20 and $78) and counted down; both handlers delete themselves with `object_delete_keep_record`, so the byte is never read as a record. `OBJ_1928_0F_PARENT_SLOT`: the slot of the `enemy_type_11` that `enemy_11_spawn_pieces` stores there, read once at init.
- `obj_1d08_10`: the BG3 scroll value worked out each frame, and a table index and timer set at init (their only other use is in a stretch of `db` bytes after the `BRA` at the end, which no traced path reaches). The direct page hint also gives the tracker the slot it could not see before (the handler is reached both through its stub and by `JSL` from `obj_1928_type_19` with D = the new slot), which names 8 operands that were plain numbers before.
- `obj_1d08_11`: the fade step and the scratch words of `obj_1d08_11_step_from_camera_x` (see its row above).

`enemy_type_21` got no variant: its X and Y speed words and +$0F mean two things in its own code. They are the slots of its parts in `enemy_21_spawn_obj_1928_1c`, `enemy_21_spawn_item_0a`, `enemy_21_spawn_obj_1928_1e`, `enemy_21_raise_children` and the end of the main handler, and speeds (and, for +$0F, a screen Y limit) in `enemy_21_pick_sub_state`, `enemy_21_accel_x`, `enemy_21_accel_y`, `enemy_21_set_bg2_scroll`, `enemy_21_test_player_in_view`, `enemy_21_view_angle_from_x_speed` and `enemy_21_view_angle_from_y_speed`. `enemy_type_20` keeps its start X in +$36, which is not an `obj` field. The other bank $01/$02 handlers that keep a parent slot in +$0C follow the +$0C rule above.

### Original-code notes

- `enemy_21_spawn_obj_1928_1c`, `enemy_21_spawn_item_0a`, `enemy_21_spawn_obj_1928_1e`, `enemy_23_spawn_enemies_24_25` and `obj_1d08_type_14` store into the slot that the find-free call returns without testing that one was found. With a full list the find-free routines return with the zero flag clear and X at the first slot after the list, so the stores land in the first slot of the next list (for the enemy table, player shot slot $1228).
- `enemy_09_set_shot_mode` works out a camera X difference that it never uses.

## Bank $04: `enemy_type_03` (`enemies/type_03.asm`, Wave 20)

`enemy_type_03` ($04:AE47) is a stage mini-boss in bank $04 that anchors BG2, runs HDMA distortion and tile patches, and spawns an `obj_1928` type `$32` child plus enemy shots `$18` and `$19`.

- Top-level states (`jtbl_04AE4C`): `enemy_03_state_intro` ($04:AE52; sub-states `enemy_03_intro_patch_start` $04:AE5D, `enemy_03_intro_patch_step` $04:AE6F, `enemy_03_intro_setup` $04:AE8E), `enemy_03_state_active` ($04:AF1C), `enemy_03_state_defeat` ($04:B30B; sub-states `enemy_03_defeat_init` $04:B31C, `enemy_03_defeat_wait` $04:B330, `enemy_03_defeat_stretch` $04:B356, `enemy_03_defeat_collapse` $04:B375, `enemy_03_defeat_linger` $04:B38A, `enemy_03_defeat_finish` $04:B392).
- Active sub-states (`jtbl_04AF5F`): `enemy_03_sub_wait_player` ($04:B1F4: `enemy_03_wait_player_x` $04:B1FF, `enemy_03_wait_camera_lock` $04:B228, `enemy_03_wait_close_door` $04:B245), `enemy_03_sub_fall` ($04:B26B), `enemy_03_sub_jump` ($04:B293), `enemy_03_sub_hover_attack` ($04:B089: `enemy_03_hover_start` $04:B09E, `enemy_03_hover_center` $04:B0B5, `enemy_03_hover_pause` $04:B0CD, `enemy_03_hover_charge` $04:B0E4, `enemy_03_hover_ready` $04:B132, `enemy_03_hover_track_player` $04:B140, `enemy_03_hover_fire_repeat` $04:B19D, `enemy_03_hover_fire_once` $04:B1BE), `enemy_03_sub_rise_pause` ($04:AFFD: `enemy_03_rise_start` $04:B008, `enemy_03_rise_move` $04:B038, `enemy_03_rise_wait` $04:B05D), `enemy_03_sub_wave_drop` ($04:AF6B).
- Helpers: `enemy_03_anchor_bg2` ($04:B3FD), `enemy_03_spawn_child` ($04:B41E), `enemy_03_hdma_update` ($04:B446; `enemy_03_hdma_idle` $04:B445, `enemy_03_hdma_start` $04:B451, `enemy_03_hdma_step` $04:B466, `enemy_03_hdma_emit_span` $04:B572), `enemy_03_spawn_shot_18` ($04:B5EE), `enemy_03_spawn_obj_1928_10` ($04:B60E), `enemy_03_check_spawn_shots_19` ($04:B633), `enemy_03_spawn_shots_19` ($04:B661), `enemy_03_init_wave_hdma` ($04:B69F), `enemy_03_decay_wave_hdma` ($04:B756), `enemy_03_set_sub_state` ($04:B77C), `enemy_03_sync_x_to_wave` ($04:B781), `enemy_03_build_defeat_stretch_hdma` ($04:B835), `enemy_03_build_defeat_collapse_hdma` ($04:B889), `enemy_03_test_half_health` ($04:B8A5).

## Bank $01 enemy and shot states named in Wave 21

- Enemy shots (`enemies/enemy_shots_bank_01.asm`): `enemy_shot_00_state_active` ($01:A8F5), `object_accel_quadrant_down_left` ($01:AB1A), `object_accel_quadrant_down_right` ($01:AB1F), `object_accel_quadrant_up_left` ($01:AB24), `object_accel_quadrant_up_right` ($01:AB29), `enemy_shot_03_state_delete` ($01:AC01), `enemy_shot_05_state_delete` ($01:AE23), `enemy_shot_07_state_linger` ($01:AF69), `enemy_shot_07_state_fall` ($01:B105), `enemy_shot_08_state_push` ($01:B218).
- Enemies: `enemy_04_sub_dispatch` ($01:C17A), `enemy_04_sub_start_anim` ($01:C185), `enemy_04_sub_wait_anim` ($01:C1A1), `enemy_06_state_delete` ($01:C39A), `enemy_09_state_1` ($01:CCB9), `enemy_09_state_2` ($01:CD11), `enemy_09_state_3` ($01:CDC4), `enemy_09_state_3_init` ($01:CDD5), `enemy_09_state_3_end_anim` ($01:CEC7), `enemy_0b_state_active` ($01:D178), `enemy_10_state_active` ($01:D4B5), `enemy_10_sub_anim` ($01:D503), `enemy_11_state_active` ($01:D6F1), `enemy_11_check_floor` ($01:DA03), `enemy_12_state_idle` ($01:DD4A), `enemy_12_state_active` ($01:DD4B), `enemy_12_sub_anim_3` ($01:DD58), `enemy_12_sub_anim_4` ($01:DD82), `enemy_12_sub_anim_10` ($01:DD91), `enemy_12_state_anim_11` ($01:DDD0), `enemy_12_state_anim_step` ($01:DDDB), `enemy_12_state_done` ($01:DDDF).

## Bank $01 enemy and shot states named in Wave 23

- Enemy shots (`enemies/enemy_shots_bank_01.asm`): `enemy_shot_00_state_init` ($01:A7AF), `enemy_shot_00_sub_reverse` ($01:A8BF), `enemy_shot_00_sub_offscreen_delete` ($01:A947), `enemy_shot_00_sub_clear_chain` ($01:A95F), `enemy_shot_00_chain_quadrant_a` ($01:AA9C), `enemy_shot_00_chain_quadrant_b` ($01:AAC9), `enemy_shot_03_state_init` ($01:AB3A), `enemy_shot_03_state_move` ($01:ABEC), `enemy_shot_07_state_decide` ($01:AF76), `enemy_shot_07_state_bounce` ($01:B0C3), `enemy_shot_07_sub_floor_bounce` ($01:B0EE), `enemy_shot_08_state_rise` ($01:B21F), `enemy_shot_16_sub_move` ($01:B465), `enemy_shot_16_sub_attach_player` ($01:B488).
- Enemies: `enemy_04_state_init` ($01:C040), `enemy_04_sub_anim_2` ($01:C139), `enemy_04_sub_anim_3` ($01:C15A), `enemy_04_sub_anim_2_end` ($01:C18E), `enemy_06_sub_hide` ($01:C2DB), `enemy_06_sub_anim_4` ($01:C372), `enemy_08_accel_up_right` ($01:CBE0), `enemy_08_accel_down_right` ($01:CBE6), `enemy_08_accel_down_left` ($01:CBEC), `enemy_08_accel_up_left` ($01:CBF2), `enemy_09_state_1_anim` ($01:CCE9), `enemy_09_state_1_rise` ($01:CCFE), `enemy_09_state_2_fall` ($01:CD30), `enemy_09_state_2_land` ($01:CD59), `enemy_09_state_3_wait_flag` ($01:CEAC), `enemy_0b_sub_wait_anim_5` ($01:D161), `enemy_0b_sub_release_shot` ($01:D19C), `enemy_0b_sub_wait_timer_2` ($01:D1C4), `enemy_0b_sub_reset_cycle` ($01:D1D7), `enemy_10_sub_launch_init` ($01:D3D2), `enemy_10_sub_anim_1_init` ($01:D4C2), `enemy_10_sub_anim_1_wait` ($01:D4CC), `enemy_10_sub_rise` ($01:D4EC), `enemy_11_sub_walk` ($01:D93F), `enemy_11_state_carried` ($01:D9A2), `enemy_11_sub_fall` ($01:DA12), `enemy_11_state_shake` ($01:DC5B), `enemy_12_state_init` ($01:DD2D), `enemy_12_sub_anim_3_or_5` ($01:DD67), `enemy_12_state_anim_1` ($01:DDA0), `enemy_12_state_anim_2` ($01:DDB8).

## Bank $01 enemy and shot states named in Wave 24

- Enemy shots (`enemies/enemy_shots_bank_01.asm` and `bank_01.asm`): `enemy_shot_00_state_active_dispatch` ($01:A7DC), `enemy_shot_00_sub_aim` ($01:A816), `enemy_shot_00_sub_pause` ($01:A8AC), `enemy_shot_00_sub_return` ($01:A8E0), `enemy_shot_00_sub_fall_init` ($01:A900), `enemy_shot_03_state_active` ($01:AB68), `enemy_shot_03_sub_aim` ($01:ABC0), `enemy_shot_05_state_init` ($01:AC12), `enemy_shot_05_state_active` ($01:AC64), `enemy_shot_05_sub_rise` ($01:ACBD), `enemy_shot_05_sub_swoop_fast` ($01:AD24), `enemy_shot_05_sub_hover` ($01:AD85), `enemy_shot_05_sub_swoop_slow` ($01:ADBB), `enemy_shot_07_state_init` ($01:AE94), `enemy_shot_07_state_roll` ($01:AF19), `enemy_shot_07_state_approach` ($01:AF9A), `enemy_shot_07_state_carry_player` ($01:AFCE), `enemy_shot_07_state_shake` ($01:B008), `enemy_shot_07_state_slam_wall` ($01:B088), `enemy_shot_07_sub_bounce_init` ($01:B0DB), `enemy_shot_08_state_init` ($01:B1DB), `enemy_shot_08_state_launch` ($01:B240), `enemy_shot_08_state_drop` ($01:B290), `enemy_shot_06_state_init` ($01:BBEE), `enemy_shot_1a_state_init` ($01:BCA2), `enemy_shot_1a_state_fly` ($01:BD16), `enemy_shot_1a_state_grow` ($01:BD54), `enemy_shot_1a_state_fall` ($01:BD83), `enemy_shot_1a_state_slide` ($01:BDC5).
- Enemies: `enemy_04_state_active` ($01:C06D), `enemy_04_sub_wait_init` ($01:C0DA), `enemy_04_state_die` ($01:C1AE), `enemy_06_state_init` ($01:C25F), `enemy_06_state_active` ($01:C28D), `enemy_06_sub_idle` ($01:C2FC), `enemy_06_sub_emerge` ($01:C337), `enemy_08_state_init` ($01:CB23), `enemy_08_state_homing` ($01:CB6D), `enemy_09_state_init` ($01:CC83), `enemy_09_state_1_jump_init` ($01:CCC4), `enemy_09_state_2_fall_init` ($01:CD1C), `enemy_09_state_wait_turn` ($01:CD6C), `enemy_09_state_3_spawn_low` ($01:CDE4), `enemy_09_state_3_wait_shot` ($01:CE29), `enemy_09_state_3_spawn_high` ($01:CE5A), `enemy_09_state_die` ($01:CED6), `enemy_0b_state_init` ($01:D080), `enemy_0b_state_active_dispatch` ($01:D116), `enemy_0b_sub_wait_ready` ($01:D127), `enemy_0b_sub_windup` ($01:D18E), `enemy_0b_state_idle` ($01:D1FA), `enemy_10_state_init` ($01:D32B), `enemy_10_state_enter` ($01:D38A), `enemy_10_state_patrol` ($01:D3B0), `enemy_10_sub_swoop_arc` ($01:D3F0), `enemy_10_sub_decelerate` ($01:D438), `enemy_10_state_rise` ($01:D457), `enemy_10_state_fall` ($01:D486), `enemy_11_state_init` ($01:D5E1), `enemy_11_sub_drop` ($01:D703), `enemy_11_sub_charge` ($01:D74C), `enemy_11_sub_pause` ($01:D79F), `enemy_11_sub_brake` ($01:D7DA), `enemy_11_state_active_riding` ($01:D815), `enemy_11_riding_init` ($01:D854), `enemy_11_riding_decel` ($01:D88F), `enemy_11_riding_accel` ($01:D8E7), `enemy_11_riding_fall` ($01:D966), `enemy_11_carried_init` ($01:D9C7), `enemy_11_state_explode` ($01:DA27), `enemy_11_spawn_pieces_set_0` ($01:DB73), `enemy_11_spawn_pieces_set_1` ($01:DBA5), `enemy_11_spawn_pieces_set_2` ($01:DBD7).
