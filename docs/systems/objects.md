# Objects

Everything that moves on screen besides the background is an object: the player, the ride armor, shots, enemies, items and effects. Objects live in fixed slot lists in RAM. Once a frame `objects_update_all` ($00:D1ED) walks every list and calls a handler picked by each object's type. The list loops and type stubs are in bank $00 (`asm/engine/object_types.asm`), the shared helpers in banks $02 and $04 (`objects/helpers_bank_04.asm`), and the type handlers in banks $00-$04 and $06-$08.

Related docs: [enemies.md](enemies.md) (enemy types, enemy shots, items, struct variants, bank $03, $07 and $08 object code), [bosses.md](bosses.md), [player.md](player.md), [weapons.md](weapons.md) (player shots), [collision.md](collision.md), [animation.md](animation.md), [oam.md](oam.md), [stage_objects.md](stage_objects.md) (spawning).

## Slot lists

Each list is a run of equal-sized slots. The update loop points the direct page at a slot (`TCD`), so handlers read their own fields with short addresses like `$01` or `$0A`.

| List | Base | Stride | Slots | Type table | Types | Hold flag | RAM name |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Player | $0BA8 | | 1 | | | | (see `wram_player_*`) |
| Ride armor | $0E18 | | 1 | | | $1F15 | `wram_ride_armor_*` |
| $0C38 list | $0C38 | $20 | 3 | $00:F593 | 1 | none | `wram_obj_list_0c38` |
| $0C98 list | $0C98 | $20 | 12 | $00:F761 | 4 | $1F13 | `wram_obj_list_0c98` |
| Enemies | $0E68 | $40 | 15 | $00:F8DD | 108 | $1F15 | `wram_enemy_table` |
| Player shots | $1228 | $40 | 8 | $00:F68F | 30 | $1F13 | `wram_player_shot_table` |
| Enemy shots | $1428 | $40 | 8 | $00:F77D | 51 | $1F14 | `wram_enemy_shot_table` |
| Items | $1628 | $30 | 16 | $00:F320 | 23 | $1F16 | `wram_item_table` |
| $1928 list | $1928 | $20 | 31 | $00:F3B9 | 70 | $1F17 | `wram_obj_list_1928` |
| $1D08 list | $1D08 | $10 | 16 | $00:F59A | 35 | $1F18 | `wram_obj_list_1d08` |

Lists whose contents are not known are named by address. The $0C38 loop runs from $0C38 to below $0C98. The bytes before it, $0C30-$0C37, are single bytes of the player object (reached at $0BA8 with `PEA $0BA8`): the player fields +$88, +$89, +$8A and +$8D ([player.md](player.md)). The old RAM name `wram_armor_parts_data` once covered $0C30-$0C8F; it no longer covers the list.

## Slot fields

Fields the dispatcher and the shared helpers use. The names are the `obj` struct in `config/structs.yaml`.

| Offset | Field | Use |
| --- | --- | --- |
| +$00 | `OBJ_ACTIVE` | Active. 0 is a free slot. Bit 7 set means the object keeps running while its list is held. |
| +$01 | `OBJ_STATE` | State. Handlers jump on it through a table, so it goes up in steps of 2. |
| +$02 | `OBJ_SUB_STATE` | Sub-state, used the same way. |
| +$04, +$05 | `OBJ_X_SUB`, `OBJ_X_POS` | X position: sub-pixel byte, then a 16-bit pixel position. |
| +$07, +$08 | `OBJ_Y_SUB`, `OBJ_Y_POS` | Y position, the same layout. |
| +$0A | `OBJ_TYPE` | Type. The dispatcher doubles it and indexes the list's type table. |
| +$0B | `OBJ_PARAM` | Parameter set by whoever spawned the object. |
| +$0C | `OBJ_SPAWN_FLAG_ADDR` | 16-bit address of a byte in bank $7E that records the spawn. `object_delete` clears that byte. |
| +$0E | `OBJ_SCREEN_FLAGS` | Bit 7: on screen and drawn this frame. The dispatcher clears it before the handler runs (every list except $0C38 and $1D08); `object_update_visibility` sets it again. |
| +$0F | `OBJ_ANIM_FLAGS` | Animation step flags ([animation.md](animation.md)). |
| +$11 | `OBJ_ATTR` | Attributes. Bit 6 is tested by many handlers (horizontal flip, [oam.md](oam.md)). |
| +$12 | `OBJ_SPRITE_LIST` | Sprite list selector for `object_update_visibility`. |
| +$13, +$14 | `OBJ_ANIM_TIMER`, `OBJ_ANIM_STEP` | Animation timer and step pointer ([animation.md](animation.md)). |
| +$16, +$17 | `OBJ_ANIM`, `OBJ_FRAME` | Animation script index and frame number. |
| +$18 | `OBJ_TILE_BASE` | Tile number base ([oam.md](oam.md)), set by `enemy_init_common`. |
| +$1A, +$1C | `OBJ_X_SPEED`, `OBJ_Y_SPEED` | Speeds (next section). |
| +$1E | `OBJ_GRAVITY` | Y speed change per frame. |
| +$1F | `OBJ_X_ACCEL` | X speed change per frame of the `object_apply_accel_*` helpers. |
| +$20 | `OBJ_HITBOX` | Hitbox pointer (next section, [collision.md](collision.md)). |
| +$22, +$24 | `OBJ_PREV_X`, `OBJ_PREV_Y` | X and Y from the last frame. Saved before the handler runs in the enemy, shot and item lists. |
| +$29, +$2A | `OBJ_PROBE_X`, `OBJ_PROBE_Y` | Terrain probe offsets ([collision.md](collision.md)). |
| +$2B | `OBJ_TERRAIN_FLAGS` | Terrain result bits. |
| +$2D, +$2E | `OBJ_WALL_TILE`, `OBJ_VERTICAL_TILE` | Tiles found by the wall and the floor or ceiling probes. |
| +$31 | `OBJ_SPRITE_SET` | Sprite set pointer (next section). |

Not named:

- +$19, +$28 and +$30: written by the helpers. `oam_draw_object` reads +$19 as a signed Y offset ([oam.md](oam.md)); nothing says what reads the other two.
- +$26: `enemy_contact_damage` subtracts an enemy's +$26 from the player's health, but item and other handlers use the byte as a countdown (`DEC` / `BNE`, set to $F0), and in the player it is `wram_player_hit_damage` ($0BCE).
- +$27: a per-handler pointer in most objects, the health byte in the player ([player.md](player.md)).

The `player` struct has the same fields except `X_ACCEL`: the player clears +$1F with `stz.b $1F` and then calls `object_apply_accel_down_left` from ten states, so only gravity changes its speed, and there is no `PLAYER_X_ACCEL`. It also names +$2C as `PLAYER_CONTACT_FLAGS` (`wram_player_contact_flags`, $0BD4).

The field names give the meaning the engine and the shared helpers use. A handler that never calls those helpers may reuse the bytes, and the emitter prints the field name there unless the handler has a struct variant ([enemies.md](enemies.md), "Variants"). Four handlers have variants that hold through all of their code, each picked by a `direct_pages` hint at its entry:

| Handler | Variant | Reuse | Helpers |
| --- | --- | --- | --- |
| `obj_1d08_type_05` | `obj_1d08_05` | +$0F is the high byte of a word timer (the word at +$0E). | `obj_1d08_05_test_player_near` |
| `obj_1d08_type_1e` | `obj_1d08_1e` | +$0F is a flag that says the object has already spawned something. | |
| `obj_1928_type_27` | `obj_1928_27` | Stores 4 in +$14 and toggles +$0F every frame. | `obj_1928_27_write_wave_table`, `obj_1928_27_build_hdma_table` |
| `obj_1928_type_18` | `obj_1928_18` | Stores $FF, then `wram_player_sub_state`, in +$1F (the first branch target of the handler, after it deletes duplicates of its own type). | `obj_1928_18_spawn_splash` |

The bank $03 handlers that reuse bytes have their own variants too ([enemies.md](enemies.md), "Variants"; "Banks $07 and $08" for the four above).

## Field pointers and speeds (+$1A, +$1C, +$20, +$27, +$31)

The game keeps the data bank at $86 everywhere ([data_tables.md](data_tables.md)), so a 16-bit pointer read with `LDA $0000,X` or `LDA ($nn)` lands in bank $06. None of these fields holds a code address, and none points into bank $01.

| Field | What it is | Read by | Bank |
| --- | --- | --- | --- |
| +$1A | X speed, signed 8.8 (sub-pixels per frame). Not a pointer. | `object_apply_speed` ($02:820A) and `object_apply_speed_x` ($02:823E) add it to +$04/+$05 and carry the sign into +$06 | none |
| +$1C | Y speed, signed 8.8, positive means up. Not a pointer. | `object_apply_speed` subtracts it from +$07/+$08. $02:81E8 and $02:81FB first change it by the byte at +$1E (gravity), then fall into `object_apply_speed` | none |
| +$20 | Hitbox pointer. Handlers store an immediate such as `#$C0D6` here when they change shape. | `object_test_hitbox_overlap` ($04:9C0E) loads +$20 of both objects into X and Y and reads the box bytes with `LDA $0002,X` style addresses, DB $86 | $06 |
| +$27 | Pointer into a per-handler table, set as an immediate plus an offset (for example $01:E84B, $01:EDCE) | `LDA ($27)` in the same handlers ($01:E850-$01:EE1B), DB $86 | $06 |
| +$31 | Sprite set pointer, set by handlers (`#$A597`, `#$AAF3`, ...). The 31 stores of an address are typed with `data_pointers` ([bank_05.md](bank_05.md)) | `object_queue_sprite_tiles` ($04:8FCA): `LDA ($31),Y` with DB $85 (set by `PEA $8685` / `PLB`) | $05 |

+$38 is also set to an immediate (`#$C8E9`, at $01:D866 and $01:D9FB) but no reader was found. Any reader would use DB $86, so it cannot point into bank $01. +$20, +$27 and +$38 have no reader with DB $85.

`object_queue_sprite_tiles` reads the frame number from +$17, finds the frame through the set at +$31 (16-bit offsets relative to the set) and adds one entry per 5-byte frame entry to the sprite tile DMA queue at $0500. Bank $05 holds 23 sets: 19 reached by the 31 immediate stores, and 4 through `sprite_sets_by_param` ($86:D3C5), which $07:D05F loads into +$31 by the spawn parameter +$0B. [bank_05.md](bank_05.md) lists them.

The animation start routine $04:8F07 picks the script from a 3-byte pointer table at $AF:A000, indexed by +$16. All 176 entries point into bank $AF.

## Dispatch

Every list has the same loop:

1. Point the direct page at the slot, set 8-bit A and X.
2. If +$00 is 0, skip the slot.
3. For the enemy, shot and item lists, copy the position into +$22/+$24.
4. Clear bit 7 of +$0E (not in the $0C38 and $1D08 lists), double +$0A and jump through the type table.
5. Add the stride and repeat until the end of the list.

Each type table entry points at a 5-byte stub in bank $00 (from $00:F34E to $00:FBCC): a `JSL` to the real handler followed by `RTS`. A few entries point at a lone `RTS` instead, which means "no handler". Handlers start with 8-bit A and X.

Almost every handler then jumps again on its own state: `LDX $01`, `JSR (table,X)`, `RTL`, often with the state table right after. Many use +$02 the same way for sub-states.

### Hold flags

Each list has a "held" variant of its loop, used when the list's hold flag is non-zero. In a held list:

- Slots with bit 7 of +$00 set still run their handler (without saving the old position).
- Other slots do not run. If their +$0E bit 7 is set they only refresh their visibility and sprite (`object_update_visibility`, or `object_update_visibility_wide` for enemies), so they stay on screen frozen.
- In the $1D08 list the other slots are skipped completely.

$1F13 holds both the player shots and the $0C98 list. The item loop reads $1F16 after every slot, so an item handler can switch the rest of the list to held, or back, part way through.

The held loop for enemy shots (`enemy_shot_table_update_held`) starts at $1228, not $1428, so it also walks the player shots with the enemy shot type table. This looks like a slip in the original code; it only matters for player shots with bit 7 set.

## Frame order (`objects_update_all`)

1. If `wram_obj_skip_player` ($1F19) is 0, copy the player's X and Y to $0BCA/$0BCC.
2. Ride armor: if $0E18 is active, run `ride_armor_main` ($03:8000) with the direct page at $0E18. When $1F15 is set it only refreshes visibility.
3. `player_update` ($01:812E, [player.md](player.md)).
4. Player shots, then the $0C98 list, enemy shots, items, enemies.
5. With $1F1C set to $80, and only if $1F19 is 0, the second player step, `player_collide_terrain` ($01:9D67, [player.md](player.md)).
6. If $1F19 is 0, in this order: the camera object at $1E48 (`camera_update`, $00:DDDB), `bg2_scroll_sync_object` ($00:D547), the BG2 scroll object at $1E88 (`bg2_scroll_update`, $00:DEDB).
7. The $1928 list, the $1D08 list, then the $0C38 list.

So $1F19 skips the player position copy, `player_collide_terrain` and the three routines of step 6. Its name stays narrow because what sets it is not known.

Callers: `demo_play`, `demo_finish`, `stage_play_frame`, `stage_player_dead`, `stage_clear_wait` and `stage_clear`. `weapon_get_scene_objects_update` ($00:AF49, [scenes.md](scenes.md)) runs a shorter set: player shots, $1928 list, `camera_update`, `bg2_scroll_update`, $0C38 list, $0C98 list.

## Routines in bank $00

| Routine | Address |
| --- | --- |
| `objects_update_all` | $D1ED |
| `ride_armor_update`, `ride_armor_update_held` | $D29D, $D2AB |
| `obj_list_0c38_update` | $D2BD |
| `item_table_update`, `item_table_update_held` | $D2DE, $D300 |
| `item_dispatch_save_pos`, `item_dispatch` | $D32E, $D338 |
| `obj_list_1928_update`, `obj_list_1928_update_held` | $D345, $D36A |
| `obj_list_1d08_update`, `obj_list_1d08_update_held` | $D39B, $D3BC |
| `player_shot_table_update`, `player_shot_table_update_held` | $D3DD, $D3FA |
| `player_shot_dispatch_save_pos`, `player_shot_dispatch` | $D423, $D42D |
| `obj_list_0c98_update`, `obj_list_0c98_update_held` | $D43A, $D457 |
| `obj_list_0c98_dispatch` | $D480 |
| `enemy_shot_table_update`, `enemy_shot_table_update_held` | $D48D, $D4AA |
| `enemy_shot_dispatch_save_pos`, `enemy_shot_dispatch` | $D4D3, $D4DD |
| `enemy_table_update`, `enemy_table_update_held` | $D4EA, $D507 |
| `enemy_dispatch_save_pos`, `enemy_dispatch` | $D530, $D53A |

`distance_long` ($00:CE9A) is a `JSL` helper used by banks $03 and $08 (four callers). It takes two points in `wram_scratch` ($00/$02 and $04/$06), shifts the larger difference down until it fits in 8 bits (the smaller one with it), squares both with the hardware multiplier, adds them and returns the square root scaled back up: the approximate distance between the points in pixels. The untraced code after it ($00:CF28-$00:D1EC) was not checked.

## Object types found

All ten dispatch sites have hints, and every type handler is traced from its first instruction.

| Table | Types | Empty | Handler banks |
| --- | --- | --- | --- |
| $F593 ($0C38 list) | 1 | none | $01 |
| $F761 ($0C98 list) | 4 | none | $01, $07 |
| $F8DD (enemies) | 108 | type 0 | $01, $02, $03, $04, $07, $08 |
| $F68F (player shots) | 30 | none | $01, $02, $03 |
| $F77D (enemy shots) | 51 | none | $01, $02, $03, $07, $08 |
| $F320 (items) | 23 | types 0, 6 | $01, $02, $03, $07 |
| $F3B9 ($1928 list) | 70 | types 0, $14, $15, $1D | $00, $01, $02, $03, $06, $07, $08 |
| $F59A ($1D08 list) | 35 | none | $01, $02, $03, $07, $08 |

Shared handlers: `obj_1d08_type_15` ($03:FD7B) serves the six $1D08 types $15-$1A, `player_shot_type_0b` ($03:9550) serves player shots $0B, $0F and $18, and `player_shot_type_19` serves $19 and $1A.

Handlers outside the usual banks:

- Bank $00: `obj_1928_type_3d` ($A94B) and `obj_1928_type_40` ($AB42); see [scenes.md](scenes.md).
- Bank $06: `obj_1928_type_35` ($06:E3A0), the only traced code routine in bank $06. On its first run it starts the animation from `OBJ_PARAM`, and it switches to animation 5 when `OBJ_PARAM` is 4 and `OBJ_Y_SPEED` is negative.

The stubs are in `asm/engine/object_types.asm`. A stub that is only `JSL handler` and `RTS` is named after its handler with `_stub` added. Where one handler serves several types, each stub is named by its own list and type. "Type stubs" at the end lists them all. The exceptions:

| Name | Address | Meaning |
| --- | --- | --- |
| `obj_type_none` | $00:F34E | The lone `RTS` that item type 0 points at: no handler. |
| `obj_1928_type_35_stub` | $00:F53E | `JSL $06:E3A0` (`obj_1928_type_35`). |
| `obj_1d08_type_0a_stub` | $00:F612 | `JSL $01:FE96` (`obj_1d08_type_0a`), the handler with the broken calls below. |
| `item_type_06_stub` | $00:F368 | Lone `RTS`: item type 6 is empty. |
| `obj_1928_type_00_stub`, `obj_1928_type_14_stub`, `obj_1928_type_15_stub`, `obj_1928_type_1d_stub` | $00:F445, $00:F4A5, $00:F4A6, $00:F4CA | Lone `RTS`: empty $1928 types 0, $14, $15 and $1D. |
| `enemy_type_00_stub` | $00:F9B5 | Lone `RTS`: enemy type 0 is empty. |

## Shared helpers (bank $02)

| Routine | Address | What it does |
| --- | --- | --- |
| `object_test_out_of_range` | $02:806E | Carry set if the object is more than $40 pixels outside the screen. Handlers use it to delete themselves. |
| `object_update_visibility_wide` | $02:808F | As below with wider margins. Used for held enemies. |
| `object_update_visibility` | $02:80B4 | Compares the position with `wram_obj_camera_x`/`_y` ($1E4D/$1E50). Off screen: clears +$0E. On screen: sets +$0E to $81 and queues the sprite through the table at $02:80EA, picked by +$12. |
| `object_add_sprite_list_0` ... `_5` | $02:80F6-$02:815F | The six routines of that table, one per sprite list ([oam.md](oam.md)): `object_add_sprite_list_0` ($02:80F6), `object_add_sprite_list_1` ($02:810B), `object_add_sprite_list_2` ($02:8120), `object_add_sprite_list_3` ($02:8135), `object_add_sprite_list_4` ($02:814A), `object_add_sprite_list_5` ($02:815F). |
| `object_apply_accel_down_left` | $02:8174 | Y speed minus +$1E and X speed minus +$1F (`OBJ_X_ACCEL`), then the shared tail of `object_apply_speed` at $02:820B. |
| `object_apply_accel_down_right` | $02:8195 | Y speed minus +$1E, X speed plus +$1F. |
| `object_apply_accel_up_left` | $02:81B2 | Y speed plus +$1E, X speed minus +$1F. |
| `object_apply_accel_up_right` | $02:81CF | Y speed plus +$1E, X speed plus +$1F. |
| `object_apply_accel_down` | $02:81E8 | Subtracts the gravity byte (+$1E) from the Y speed, then joins `object_apply_speed`. |
| `object_apply_accel_up` | $02:81FB | Adds +$1E to the Y speed, then joins `object_apply_speed`. |
| `object_apply_speed` | $02:820A | Adds the X speed (+$1A) to the X position and subtracts the Y speed (+$1C) from the Y position. |
| `object_apply_speed_x` | $02:823E | Adds the X speed only. |
| `object_apply_speed_y` | $02:825D | Subtracts the Y speed only, carrying the sign. |
| `enemy_init_common` | $02:827D | Shared enemy setup: state 2, +$28 = 3, animation and graphics set from the table at $06:A5E4 by (type - 1) × 2, +$18 (`OBJ_TILE_BASE`) from `wram_gfx_set_vram`, +$11 from `wram_gfx_set_attr`; clears +$30, the speeds and gravity. |
| `object_find_free_indexed` | $02:82AC | Jumps through a 4-entry table to the item, $1928, $1D08 and enemy finders by X. |
| `item_table_find_free` | $02:82B9 | Finds a free slot in the item list. |
| `obj_list_1928_find_free` | $02:82D3 | Same for the $1928 list. |
| `obj_list_0c98_find_free` | $02:82ED | Same for the $0C98 list. |
| `obj_list_1d08_find_free` | $02:8307 | Same for the $1D08 list. |
| `enemy_table_find_free` | $02:8321 | Same for the enemy list. |
| `object_find_free_found` | $02:833B | Shared exit of the finders. |
| `player_shot_table_find_free` | $02:833E | Same for the player shot list. |
| `enemy_shot_table_find_free` | $02:8358 | Same for the enemy shot list. |
| `object_delete_mark_record` | $02:8372 | Writes $87 to the spawn record at +$0C instead of clearing it, then joins `object_delete`. No caller traced yet (entry hint). |
| `object_delete` | $02:8387 | Clears the spawn record at +$0C, then +$00-$03 and +$0E. |
| `object_delete_keep_record` | $02:8398 | Clears +$00-$03 and +$0E but leaves the spawn record alone, so the object can spawn again. |
| `object_delete_clear_2c` | $02:83A3 | Clears +$00-$03, +$0E and +$2C. |

The finders return with 8-bit A and 16-bit X. On success Z is set and X is the free slot's address; on failure A is 1. The caller then sets +$00, +$0A, +$0B and the position through `$0000,X` style addresses.

## Shared helpers (bank $04)

Terrain and hitbox routines are in [collision.md](collision.md), animation in [animation.md](animation.md).

| Routine | Address | What it does |
| --- | --- | --- |
| `object_queue_sprite_tiles` | $04:8FCA | Queues the tiles of the current frame. |
| `prng_next` | $04:9086 | Steps `wram_prng` and returns the new value. |
| `object_take_hit_from_fired_shot` | $04:9DCD | In `objects/collision.asm`: spawns a player shot of the type just fired (`wram_shot_fired_type` - 1) at the object with its hitbox, then runs `enemy_take_shot_hit` and `shot_spawn_hit_effect` for that shot. `enemy_gulpfer` calls it. With `wram_shot_fired_type` 0 the type would be -1, and the next instruction (`bmi` to itself at $04:9DDC) then loops forever; its one caller tests the byte for 0 first, so the loop is never reached. |
| `player_take_damage` | $04:9F2F | Subtracts `wram_player_hit_damage` ($0BCE) from the player's health (halved when bit 2 of `wram_upgrade_flags` is set) and sets sub-state $0E (hurt) or $0C (dead). The camera passes $7F to kill a player who falls off the bottom. |
| `player_freeze` | $04:9F8A | Saves the player's sub-state to `wram_player_saved_sub_state` ($0C12) and $0C16 and sets sub-state $18. Used while a boss dies. |
| `player_unfreeze` | $04:9FB2 | Puts the saved sub-state back and clears $0C16. It also holds a copy check: it reads `reset,x` at a random X from `prng_next`, compares it with `reset|$400000,x` (the bank $40 mirror), and clears `wram_checkpoint` if they differ. |
| `object_angle_to_player` | $04:A081 | Direction from the object to the player, through `angle_between_points`. |
| `angle_between_points` | $04:A09C | Direction index between two points from the table at $06:BB5A. |
| `enemy_table_clear` | $04:A18C | Clears every enemy slot (active, sub-state, health and screen bytes). |
| `enemy_table_clear_except_48` | $04:A1AB | The same, but skips enemies of type $48 (`item_type_16` uses it). |
| `enemy_table_collect_same_type` | $04:A1D5 | Writes the slot address of every other active enemy with the caller's type (+$0A) to a word list at $7E:0000; Y ends as twice the count (the caller's own slot is written but then overwritten). `obj_list_1d08_collect_same_type` ($04:A20A) and `obj_list_1928_collect_same_type` ($04:A23F) do the same for their lists. |
| `item_table_clear` | $04:A274 | Clears every item slot. |
| `enemy_shot_table_clear` | $04:A290 | Clears every enemy shot slot. |
| `player_shots_cancel` | $04:A2AC | Clears the player shots except type $1B and the $0C98 list except type 1, plus related player bytes. |
| `camera_shake_x_start` / `camera_shake_y_start` | $04:A316 / $04:A338 | Start a horizontal or vertical shake with amount 3 and period 1; the `_at` forms (`camera_shake_x_start_at`, $04:A31F, and `camera_shake_y_start_at`, $04:A341) take the values from the caller. They set bit 0 or 1 of `wram_camera_shake_flags` ($1E78); the other shake bytes are named in [ram_map.md](ram_map.md) (see [camera.md](camera.md)). |
| `enemy_drop_item` | $04:A384 | Picks a weighted random drop from the table at $06:BB9F and runs it through `jtbl_04A39C` (outcomes below). |
| `enemy_drop_nothing` | $04:A3C4 | The no-drop outcome. It also holds a code-byte check that does `INC $1F9D` on a mismatch ("Copy check" below). |
| `object_spawn_enemy_explosion` | $04:A44A | Spawns enemy type $4A at the caller's X and Y. |
| `obj_1928_type_02_spawn_at` | $04:A467 | Spawns a $1928-list type 2 effect at a given point. |
| `object_spawn_effect_here` | $04:A4B5 | Plays sound $23 and spawns a type 2 effect at the object's position. |
| `object_spawn_effect_random` | $04:A4D0 | A random sound from $93-$96 and a type 2 effect at a random offset. |
| `shot_spawn_hit_effect` | $04:A524 | Spawns a $1928 type 9 effect at the shot's +$33/+$35 with the parent in +$1A. |
| `boss_defeat_step` | $04:A677 | The boss defeat sequence, a state machine on scratch $03 through `jtbl_04A67C` (states below): holds the object lists, freezes the player and flashes the palette. |
| `boss_defeat_spawn_effect` | $04:AA8F | Every 4 frames spawns a $1928 type 9 effect (parameter $80) at a random offset. |
| `boss_exit_if_beaten` | $04:AADD | If the level is below 9 and bit 6 of the high byte of that level's weapon energy word is set (the boss is beaten), increments `wram_stage_exit` and returns 1. |
| `prng_step_signed_count` | $04:AC35 | In `objects/platform_and_arc.asm`: randomly steps a signed counter (1..2 or $81..$82) and flips the sign at 3. |
| `item_table_collect_pickups` | $04:AC6D | Writes the slot address of every item of type 1, 2, 4, 5 or $0B to a word list at $7E:0000; Y ends as twice the count. `player_shot_0d_grab_item` uses it ([weapons.md](weapons.md)). |
| `object_face_player` | $04:ACA5 | Sets attribute bit 6 when the player is to the right. |
| `object_solve_arc_speed` | $04:ACBE | In `objects/platform_and_arc.asm`: binary searches `data_06BBD7` with `arc_solver_lookup_velocity` ($04:ADF5), `arc_solver_flight_time` ($04:AD75) and `arc_solver_test_x_reach` ($04:AD54) to work out the starting X and Y speed of a parabolic arc. |

Enemy item drops, the targets of `jtbl_04A39C` in `objects/helpers_bank_04.asm`:

| Routine | Address | Drop |
| --- | --- | --- |
| `enemy_drop_item_01_0` | $04:A3AC | Weapon energy (item type 1), parameter 0. |
| `enemy_drop_item_01_1` | $04:A3B0 | Weapon energy, parameter 1. |
| `enemy_drop_item_02_0` | $04:A3B5 | Item type 2, parameter 0. |
| `enemy_drop_item_02_2` | $04:A3B9 | Item type 2, parameter 2. |
| `enemy_drop_extra_life_jump` | $04:A3BE | Jumps to `enemy_drop_extra_life` ($04:A3FC): item type 4. |
| `enemy_drop_item_05_jump` | $04:A3C1 | Item type 5. |

Boss defeat states, the targets of `jtbl_04A67C` in `objects/boss_defeat.asm`: `boss_defeat_state_hold` ($04:A696), `boss_defeat_state_tint_red` ($04:A6D5), `boss_defeat_state_flash_wait` ($04:A793), `boss_defeat_state_restore_tint` ($04:A7CA), `boss_defeat_state_flash_white` ($04:A7FC), `boss_defeat_state_fade_to_white` ($04:A833), `boss_defeat_state_fade_boss_white` ($04:A921), `boss_defeat_state_restore_palette` ($04:A967), `boss_defeat_award_weapon` ($04:A9EF), `boss_defeat_state_done` ($04:AA45).

### Player sub-state setters

Each `player_set_sub_state_*` routine ($04:9F19-$04:A075) writes one value to `wram_player_sub_state` ($0BAA) and clears `wram_player_step` ($0BAB, `PLAYER_STEP`, the step inside a sub-state). The suffix is the value.

| Routine | Address | Also does |
| --- | --- | --- |
| `player_set_sub_state_16` | $04:9F19 | |
| `player_set_sub_state_8` | $04:9F7E | |
| `player_set_sub_state_1c` | $04:9FCE | Saves the sub-state to $0C15 and $0C16 first; does nothing if it is already $1C. |
| `player_restore_sub_state_1c` | $04:9FE1 | Puts the sub-state back from $0C15 and clears $0C16. |
| `player_set_sub_state_1e` | $04:9FEB | |
| `player_set_sub_state_46` | $04:9FF7 | Stores $46 to $0C16. |
| `player_clear_sub_state` | $04:A003 | Writes 0. |
| `player_set_sub_state_36` | $04:A00D | Stores A to $0C2D. |
| `player_set_sub_state_34` | $04:A019 | |
| `player_set_sub_state_38` | $04:A022 | |
| `player_set_sub_state_3c` | $04:A02B | |
| `player_set_sub_state_3e` | $04:A034 | |
| `player_set_sub_state_40` | $04:A03D | |
| `player_set_sub_state_3a` | $04:A046 | Stores the value to $0C16. |
| `player_set_sub_state_2e` | $04:A052 | Stores the value to $0C16 and $0BD8, and sets bit 0 of $0C2F. |
| `player_set_sub_state_30` | $04:A066 | Stores the value to $0C16 and $0BD8. |
| `player_set_sub_state_32` | $04:A075 | Stores the value to $0C16. |

The player bytes they write ([player.md](player.md)): $0C16 is `wram_player_script_hold` (`PLAYER_SCRIPT_HOLD`, which stops charging), $0BD8 is `wram_player_invulnerable` (`PLAYER_INVULNERABLE`) and $0C2D is `wram_player_knockdown_timer` (`PLAYER_KNOCKDOWN_TIMER`). $0C2F (+$87) is not named.

### Type-specific helpers

Routines that one handler (or one type's family) calls. The type numbers are the list's type byte +$0A.

| Routine | Address | What it does |
| --- | --- | --- |
| `enemy_death_rogumer_arm_follow_parent` | $02:A178 | Enemy type $1B: copies the X of the parent slot in +$0C and sets Y to the parent's Y - $21 + $35. |
| `enemy_anglerge_wait_timer` | $02:AFF9 | Enemy type $21: counts +$16 down and clears the state and sub-state at 0. |
| `enemy_anglerge_test_player_in_view` | $02:B523 | Enemy type $21: when $0C32 is 0, two angle tests to the player against +$38/+$39 and a camera Y test; returns 1 or 0. |
| `enemy_bee_blader_bob_vertical` | $02:BBD8 | Enemy type $22: applies the Y speed and turns it round once Y is $C or more away from +$35. |
| `enemy_bee_blader_spawn_enemy_ball_de_voux` | $02:BC29 | Enemy type $22: spawns enemy type $27 at an offset of (+$1D, +$1B). |
| `enemy_utuboros_reset_trail` | $02:C30C | Enemy type $23: fills the 5-byte entries at $7F:D200 with its own X and Y. |
| `enemy_cruiziler_set_hitbox` | $02:D978 | Enemy type $28: sets +$20 to $CDA4. |
| `item_type_09` | $02:E727 | Item type 9's handler: jumps on the state through its table. |
| `item_09_test_player_landed` | $02:E9ED | Item type 9: when the player overlaps it, stands on ground (terrain bit 2), is above it (the overlap result in `wram_scratch+2` is negative) and within $10 in X, stops it, sets X accel $30 and +$2F = $1E, and plays sound $22. |
| `item_09_spawn_obj_1928_22` | $02:EA2E | Item type 9: spawns a $1928 type $22 (parameter 2) at its position, with the attributes from $06:DA4A + Y. |
| `item_09_spawn_fragments` | $02:EA5C | Item type 9: spawns 8 objects of $1928 type $23. |
| `obj_1928_type_17_tile_above` | $02:EEE0 | $1928 type $17: reads the collision tile at (X, Y - $12). |
| `enemy_thunder_slimer` | $04:AE47 | Enemy type 3's handler (stub `enemy_thunder_slimer_stub`); jumps on its state through three entries. |
| `enemy_thunder_slimer_build_hdma_table` | $04:B483 | Enemy type 3: builds an HDMA table at $7F:D000. |
| `enemy_thunder_slimer_aim_x_speed` | $04:B5A9 | Enemy type 3: sets the X speed toward the player, at most $500. |
| `enemy_thunder_slimer_random_16` | $04:B5DA | Enemy type 3: `prng_next` AND $F. |
| `enemy_thunder_slimer_set_child_state` | $04:B5E1 | Enemy type 3: writes a value to +$10 of the child slot in +$31 and clears the child's sub-state. |
| `enemy_thunder_slimer_spawn_debris` | $04:B79B | Enemy type 3: spawns its debris objects. |
| `obj_1d08_type_1c` helpers | bank $03 | `obj_1d08_1c_state_init` ($03:FEAC), `obj_1d08_1c_state_spawn` ($03:FEB9), `obj_1d08_1c_test_player_near` ($03:FF36). |
| `obj_1d08_type_21` helpers | bank $07 | `obj_1d08_21_clear_child_00` ($07:FE3D), `obj_1d08_21_clear_child_04` ($07:FE5F), `obj_1d08_21_spawn_child_00` ($07:FE83), `obj_1d08_21_spawn_child_04` ($07:FEAC). |

## Bank $01 handlers and helpers

A handler is named by its list and type (`item_type_01`, `boss_chill_penguin`, `player_shot_type_00`, `obj_1928_type_01`). The player and its shots are in [player.md](player.md) and [weapons.md](weapons.md).

| Routine | Address | What it does |
| --- | --- | --- |
| `item_type_01` | $01:DEB7 | Weapon energy: falls (gravity $37), blinks and goes away when its +$26 timer runs out (unless parameter bit 7 is set), and on touch fills weapon energy, 8 units for parameter 0 and 2 otherwise ([weapons.md](weapons.md)). |
| `item_type_04` | $01:E33A | An extra life: adds one to `wram_lives` (at most 9) with sound $28. |
| `item_type_05` | $01:E4BB | A sub tank: deletes itself when its bit (the parameter) is already set in `wram_upgrade_flags`; on touch marks the first empty `wram_sub_tanks` entry with $80 and sets the bit. |
| `item_type_0b` | $01:E992 | A heart tank: deletes itself when its bit is set in `wram_heart_tank_flags`; on touch sets the bit and raises `wram_max_health` (at most $20) and the health one at a time with sound $0C. |
| `item_type_15` | $01:EBB8 | Item type $15; jumps on its state and draws blocks with `item_write_blocks_2x3`. What it is was not worked out. |
| `item_collide_terrain` | $01:E109 | `object_collide_terrain` unless +$28 is set, with +$30 cleared for the call. Items 1, 2, 4, 5 and $0B use it. |
| `weapon_energy_refill_owned` | $01:E11A | Adds the units in +$27 to the owned weapons in slot order, each up to $1C00, with sound $0D ([weapons.md](weapons.md)). |
| `item_write_blocks_2x3` | $01:E8DB | Writes six blocks (two columns of three, 16 pixels apart) at the X held in +$1A and Y - 16, Y and Y + 16, from the 12-byte record at $06:D913 + 12 × (parameter AND $7F), redrawing each (`block_map_write_long`, `bg1_draw_block_long`). |
| `item_write_level_blocks_2x3` | $01:E83C | The same shape with three block words from $06:D8CB + 6 × `wram_level_id`, each used for both columns. |
| `boss_chill_penguin` | $01:B516 | Enemy type 2, a boss (its first state calls `boss_exit_if_beaten`). |
| `chill_penguin_pick_next_action` | $01:C019 | Picks the next sub-state at random from $06:C45B (row = sub-state × 8, column = `prng_next` AND $F). |
| `chill_penguin_fire_on_frame` | $01:BF16 | When the frame byte has bit 7 set (it clears it) and bit 7 of the animation flags is set, spawns enemy shot type $1A (parameter 0) $1A pixels in front and 2 pixels up. |
| `chill_penguin_spawn_shot` | $01:BF5C | Spawns enemy shot type $1A (parameter 1) at the X offset in scratch $00, 16 pixels up. |
| `enemy_flammingle` | $01:C034 | Enemy type 4; jumps on its state. `enemy_flammingle_spawn_shot_03` ($01:C20A) starts enemy shot type 3 16 pixels in front and 16 up. |
| `enemy_planty_test_player_near` | $01:C411 | Swaps in hitbox $C5E7, tests it against the player and returns 1 on overlap. |
| `enemy_planty_spawn_fragments` | $01:C3CB | Spawns three $1928 type 1 objects with offsets and speeds from $06:C5EF. |
| `boss_launch_octopus` | $01:C433 | Enemy type 7, a boss (calls `boss_exit_if_beaten`); it also uses `player_set_sub_state_16` and `player_set_sub_state_8`. |
| `launch_octopus_anim_start` | $01:CA45 | Starts the animation from $06:C61B + A (+5 when +$36 is set). |
| `enemy_rt_55j_carry_player` | $01:CF84 | Puts the player at the object's position plus an offset from $06:C70F/$06:C717 picked by the animation flags (mirrored by attribute bit 6). |
| `enemy_axe_max_spawn_shot` | $01:D200 | Spawns enemy shot type 8 at scratch $00/$02 with scratch $04 in +$0C, its +$3A = this object's +$35 - $10 and +$37 cleared; returns the slot or 0. |
| `enemy_axe_max_update_shot_links` | $01:D23A | Checks the two shot links +$37 and +$39: a gone shot's link is cleared, and when +$37 is gone and +$39 is not, +$39 moves to +$37 and that shot goes to state 8. |
| `enemy_shot_08_delete` | $01:B35D | When +$3D is set, clears the link to itself in its parent's (+$37) +$37 or +$39; then `object_delete_clear_2c`. |
| `enemy_road_attacker_check_defeated` | $01:DB4A | When the health (+$27) is 0: sound $23, `enemy_road_attacker_spawn_pieces`, next state. |
| `enemy_road_attacker_spawn_pieces` | $01:DB66 | By state (2, 4 or 6), spawns six $1928 type $0F pieces with parameters from $06:C8F5, $06:C8FB or the next table, then `object_spawn_effect_here`. |
| `enemy_road_attacker_test_facing_player` | $01:DB02 | Non-zero when attribute bit 6 does not point at the player. |
| `enemy_road_attacker_accelerate` | $01:DB15 | Accelerates the way it faces, up to ±$200 (clearing the gravity at the cap). |
| `enemy_road_attacker_check_wall_ahead` | $01:DC05 | Probes ahead for tiles of $34 or above (walls) and for empty tiles; a wall or a gap ahead sends it to sub-state 6 with +$3A = $3C. |
| `enemy_road_attacker_follow_path_down` | $01:DA96 | A state: takes the parent's (+$0C) X, and its Y plus the next of 68 words at $05:81F6 minus $14 ([bank_05.md](bank_05.md)); after the last word, state $0E and animation 7. |
| `enemy_road_attacker_follow_path_across` | $01:DAC8 | A state: the same along X with the 34 words at $05:827E ([bank_05.md](bank_05.md)). |
| `enemy_shot_type_00` | $01:A7A3 | Enemy shots 0 and 1: aim from a sine table angle, fly with `object_apply_accel_by_quadrant`, and stop when the parent in +$33 has no health. `enemy_shot_00_spawn_chain` ($01:A979) spawns five $1928 type 5 links 4 pixels in front, keeps their slots in +$29-+$31 and deletes them all again when one is missing. |
| `object_apply_accel_by_quadrant` | $01:AB0D | Calls one of the four `object_apply_accel_*` helpers by +$0B (0, 2, 4, 6). |
| `object_place_at_midpoint` | $01:AAF6 | Puts the object at Y halfway (X and Y) between the object at X and the point in $10/$12. |
| `enemy_shot_type_03`, `enemy_shot_iworm` | $01:AB2E, $01:AC06 | Enemy shot types 3 and 5; jump on their state. |
| `object_spawn_debris_burst` | $01:BF99 | Spawns four $1928 type 8 pieces with parameters 4 down to 1, each ±8 pixels in X and ±4 in Y from the object. Seven callers. |
| `obj_1928_type_01`, `obj_1928_type_04`, `obj_1928_type_05`, `obj_1928_type_0d` | $01:EE2B, $01:EF1A, $01:EF7B, $01:F1EB | $1928-list handlers; each jumps on its state. Type 1 is the fragment `enemy_planty_spawn_fragments` spawns. |
| `obj_1928_0c_tile_above` | $01:F1AA | For $1928 type $0C (the splash and bubbles of [player.md](player.md)): the collision byte of the block at (X, Y - $1F2D - 3) ([stage_banks.md](stage_banks.md)). |
| `obj_1928_16_apply_tile_patches` | $01:F69B | Runs `tile_patch_apply` for four patch numbers from X up. |
| `obj_1d08_type_00` | $01:F6AB | The camera region object; `obj_1d08_00_load_region` ($01:F6B8) is its first state ([bank_06.md](bank_06.md), "Camera regions"). Each frame `obj_1d08_00_delete_if_region_off_screen` ($01:F722) deletes it when the region rectangle its +$04 points at no longer overlaps the camera view widened by $40 on each side. |
| `obj_1d08_04_compare_player_byte` | $01:F97A | Compares the player byte at the offset from $06:E45B + parameter with the object's byte at the same offset. |
| `obj_0c98_type_00` | $01:A16D | The $0C98-list type 0 handler (stub `obj_0c98_type_00_stub`, $00:F769). Its first state starts the animation from $06:BDCF + parameter and sets the bank byte +$1C to $7F. Each frame after that it reads a word through `[+$1A],Y`, where Y is the parent's (+$0C) +$3A minus the byte at $06:BDD3 + parameter: a negative word deletes it, otherwise bits 0-12 are its X and bit 14 picks sprite list 2. What it shows was not worked out. |
| `obj_1d08_type_0a` | $01:FE96 | See "Broken calls in $1D08 type $0A" below. |

## State routines

The states, sub-states and small helpers of the item, $0C98, $1928, $1D08 and ride armor handlers, by type and in address order. The bank $01 ones are in `objects/items_bank_01.asm`, `objects/obj_1928_bank_01.asm` and `objects/obj_1d08_bank_01.asm`.

### Items

| Type | Bank | Routines |
| --- | --- | --- |
| $01 | $01 | `item_01_state_init` ($01:DEC3), `item_01_state_wait_pickup` ($01:DF00), `item_01_sub_pop_init` ($01:DF21), `item_01_sub_fall` ($01:DF80), `item_01_sub_grounded` ($01:DFE0), `item_01_state_collect` ($01:E037), `item_01_collect_init` ($01:E042), `item_01_collect_refill_step` ($01:E096), `item_01_collect_unfreeze` ($01:E0E2), `item_01_state_delete` ($01:E104) |
| $02 | $02 | `item_02_state_init` ($02:E34E), `item_02_state_wait_pickup` ($02:E38B), `item_02_sub_pop_init` ($02:E3AC), `item_02_sub_fall` ($02:E407), `item_02_sub_grounded` ($02:E46E), `item_02_state_collect_dispatch` ($02:E4D5), `item_02_collect_init` ($02:E4E2), `item_02_collect_refill_step` ($02:E56D), `item_02_collect_unfreeze` ($02:E5A2), `item_02_collect_play_sound` ($02:E5C4), `item_02_state_delete` ($02:E5D1) |
| $03 | $01 | `item_03_state_init` ($01:E184), `item_03_state_follow` ($01:E1AE), `item_03_sub_hit_test_a` ($01:E1E4), `item_03_sub_sync_init` ($01:E228), `item_03_state_idle` ($01:E249), `item_03_sub_hit_test_b` ($01:E24A), `item_03_sub_start_anim` ($01:E288), `item_03_sub_sync_pos` ($01:E299), `item_03_state_active` ($01:E2AA), `item_03_sub_anim_3_or_8` ($01:E2B7), `item_03_sub_anim_wait` ($01:E2C8), `item_03_sub_check_parent_36` ($01:E2D5), `item_03_sub_anim_loop` ($01:E2EB), `item_03_state_break` ($01:E2F0) |
| $04 | $01 | `item_04_state_init` ($01:E346), `item_04_state_wait_pickup` ($01:E377), `item_04_sub_pop_init` ($01:E396), `item_04_sub_fall` ($01:E3EF), `item_04_sub_grounded` ($01:E449), `item_04_state_delete` ($01:E49A) |
| $05 | $01 | `item_05_state_init` ($01:E4C7), `item_05_state_wait_pickup` ($01:E512), `item_05_sub_fall_init` ($01:E52A), `item_05_sub_fall` ($01:E580), `item_05_sub_grounded` ($01:E5E0), `item_05_state_collected` ($01:E638), `item_05_collected_grant` ($01:E643), `item_05_collected_wait` ($01:E695), `item_05_collected_unfreeze` ($01:E69E), `item_05_collected_delete` ($01:E6BD) |
| $07 | $01 | `item_07_state_init` ($01:E6DF), `item_07_state_wait_player` ($01:E70D), `item_07_state_open` ($01:E777), `item_07_state_walk_through` ($01:E7BE), `item_07_state_close` ($01:E804) |
| $08 | $02 | `item_08_state_init` ($02:E5E1), `item_08_state_wait` ($02:E62A), `item_08_state_fall` ($02:E66B) |
| $09 | $02 | `item_09_state_init` ($02:E73E), `item_09_state_fall_trigger` ($02:E777), `item_09_state_platform_fall` ($02:E79A), `item_09_state_probe_walls` ($02:E7C2), `item_09_state_move_a` ($02:E86B), `item_09_state_move_b` ($02:E8EB) |
| $0A | $02 | `item_0a_state_init` ($02:EACF), `item_0a_state_follow` ($02:EAFE), `item_0a_state_fall` ($02:EB8A) |
| $0B | $01 | `item_0b_state_init` ($01:E99D), `item_0b_state_wait_pickup` ($01:E9E1), `item_0b_sub_fall_init` ($01:E9F8), `item_0b_sub_fall` ($01:EA4D), `item_0b_sub_grounded` ($01:EA9A), `item_0b_state_collected` ($01:EAD6), `item_0b_collected_init` ($01:EAE3), `item_0b_collected_wait` ($01:EB2D), `item_0b_collected_grow_max` ($01:EB3A), `item_0b_collected_finish` ($01:EB72), `item_0b_collected_delete` ($01:EB92) |
| $0C | $02 | `item_0c_state_init` ($02:EBD3), `item_0c_state_active` ($02:EBFB), `item_0c_sub_slide_dispatch` ($02:EC0C), `item_0c_slide_setup` ($02:EC1D), `item_0c_slide_start` ($02:EC3B), `item_0c_slide_wait_1` ($02:EC4C), `item_0c_slide_wait_2` ($02:EC67), `item_0c_slide_stop` ($02:EC7E), `item_0c_slide_reset` ($02:EC8E), `item_0c_sub_hide_a` ($02:ECD4), `item_0c_sub_nop` ($02:ECFA), `item_0c_sub_hide_b` ($02:ECFB), `item_0c_state_delete` ($02:ED22) |
| $0D | $03 | `item_0d_state_init` ($03:EF6D), `item_0d_state_cycle` ($03:EFAE) |
| $0E | $03 | `item_0e_state_init` ($03:F009), `item_0e_state_rect_dispatch` ($03:F050), `item_0e_rect_up` ($03:F05F), `item_0e_rect_right` ($03:F066), `item_0e_rect_down` ($03:F06D), `item_0e_rect_left` ($03:F074), `item_0e_state_poly_dispatch` ($03:F098), `item_0e_poly_up` ($03:F0A9), `item_0e_poly_up_right` ($03:F0BD), `item_0e_poly_right` ($03:F0D6), `item_0e_poly_down` ($03:F0EA), `item_0e_poly_left` ($03:F0FE) |
| $0F | $03 | `item_0f_state_init` ($03:F1AA), `item_0f_state_rise` ($03:F1FF), `item_0f_state_lower` ($03:F22D), `item_0f_state_pause` ($03:F25B), `item_0f_state_reset_cycle` ($03:F276) |
| $10 | $07 | `item_10_state_init` ($07:EEB1), `item_10_state_wait_trigger` ($07:EEE3), `item_10_state_fall` ($07:EF09) |
| $12 | $07 | `item_12_state_init` ($07:EFA5), `item_12_state_descend` ($07:EFE4), `item_12_state_idle` ($07:EFF6), `item_12_state_flash` ($07:F030), `item_12_state_ascend` ($07:F069), `item_12_fill_bg3_map` ($07:F083) |
| $13 | $03 | `item_13_state_move` ($03:F2C9), `item_13_state_pause` ($03:F330) |
| $14 | $03 | `item_14_state_init` ($03:F369), `item_14_state_move_dispatch` ($03:F3AC), `item_14_move_up` ($03:F3BB), `item_14_move_horiz_a` ($03:F3BF), `item_14_move_down` ($03:F3CE), `item_14_move_horiz_b` ($03:F3D2) |
| $15 | $01 | `item_15_state_init` ($01:EBCB), `item_15_wait_flag_1f3f` ($01:EBF8), `item_15_state_anim_sound` ($01:EC05), `item_15_state_wait_timer` ($01:EC27), `item_15_state_finish_anim` ($01:EC3D) |
| $16 | $01 | `item_16_state_init` ($01:EC6A), `item_16_state_wait_player` ($01:EC98), `item_16_state_open` ($01:ED19), `item_16_state_walk_through` ($01:ED54), `item_16_state_close` ($01:ED8A) |

### $0C98 list

| Type | Bank | Routines |
| --- | --- | --- |
| $02 | $07 | `obj_0c98_02_state_init` ($07:8241), `obj_0c98_02_state_timer` ($07:82A9), `obj_0c98_02_state_fall` ($07:82B8) |
| $03 | $07 | `obj_0c98_03_state_init` ($07:82DB), `obj_0c98_03_state_follow` ($07:82F3) |

### $1928 list

| Type | Bank | Routines |
| --- | --- | --- |
| $01 | $01 | `obj_1928_01_state_init` ($01:EE37), `obj_1928_01_state_active` ($01:EE58), `obj_1928_01_state_delete` ($01:EE92) |
| $04 | $01 | `obj_1928_04_state_init` ($01:EF26), `obj_1928_04_state_fall` ($01:EF5F), `obj_1928_04_state_delete` ($01:EF76) |
| $05 | $01 | `obj_1928_05_state_init` ($01:EF87), `obj_1928_05_sync_parent_attr` ($01:EF9C), `obj_1928_05_state_active` ($01:EFAC), `obj_1928_05_sub_init` ($01:EFB7), `obj_1928_05_sub_fall` ($01:EFE9), `obj_1928_05_state_delete` ($01:EFFC) |
| $08 | $01 | `obj_1928_08_state_init` ($01:BE32), `obj_1928_08_state_follow_player` ($01:BE9D) |
| $0D | $01 | `obj_1928_0d_state_init` ($01:F1FC), `obj_1928_0d_state_follow` ($01:F219), `obj_1928_0d_state_fall` ($01:F2B9) |
| $0E | $01 | `obj_1928_0e_state_init` ($01:F2EC), `obj_1928_0e_state_orbit` ($01:F331) |
| $10 | $02 | `obj_1928_10_state_wait_delete` ($02:EDE6), `obj_1928_10_state_hold_last` ($02:EE00), `obj_1928_10_state_loop` ($02:EE0C), `obj_1928_10_state_hold_wide` ($02:EE14) |
| $13 | $02 | `obj_1928_13_state_init` ($02:EE29), `obj_1928_13_state_active` ($02:EE51) |
| $16 | $01 | `obj_1928_16_sub_start_cycle` ($01:F4EB), `obj_1928_16_sub_patch_10` ($01:F53B), `obj_1928_16_sub_end_cycle` ($01:F553) |
| $17 | $02 | `obj_1928_17_state_init` ($02:EE74), `obj_1928_17_state_follow_parent` ($02:EEA9), `obj_1928_17_state_rise_water` ($02:EEC0) |
| $1B | $02 | `obj_1928_1b_state_init` ($02:F19D), `obj_1928_1b_state_active` ($02:F1D7), `obj_1928_1b_sub_arc_init` ($02:F24D), `obj_1928_1b_sub_arc_move` ($02:F279), `obj_1928_1b_sub_burst_init` ($02:F296), `obj_1928_1b_sub_burst_move` ($02:F2C4), `obj_1928_1b_state_delete` ($02:F2DF) |
| $1C | $02 | `obj_1928_1c_state_init` ($02:F365), `obj_1928_1c_state_follow` ($02:F37D), `obj_1928_1c_state_offscreen` ($02:F3BB) |
| $1E | $02 | `obj_1928_1e_state_init` ($02:F3DB), `obj_1928_1e_state_follow` ($02:F3F3), `obj_1928_1e_state_delete` ($02:F461) |
| $1F | $02 | `obj_1928_1f_state_init` ($02:F486), `obj_1928_1f_state_follow` ($02:F4A0), `obj_1928_1f_state_rise` ($02:F4D2) |
| $20 | $02 | `obj_1928_20_state_init` ($02:F4F2), `obj_1928_20_state_fall` ($02:F536), `obj_1928_20_state_delete` ($02:F550) |
| $26 | $02 | `obj_1928_26_state_init` ($02:F770), `obj_1928_26_state_follow` ($02:F788), `obj_1928_26_state_delete` ($02:F7C4) |
| $29 | $03 | `obj_1928_29_state_init` ($03:F4A6), `obj_1928_29_state_anim` ($03:F4FA) |
| $2A | $03 | `obj_1928_2a_sub_open` ($03:F5C5), `obj_1928_2a_sub_wait` ($03:F5F1), `obj_1928_2a_sub_close` ($03:F5FB), `obj_1928_2a_sub_restore_palettes` ($03:F66A) |
| $2D | $03 | `obj_1928_2d_sub_descend` ($03:FA7C), `obj_1928_2d_sub_open_anim` ($03:FA89), `obj_1928_2d_sub_wait` ($03:FA9A), `obj_1928_2d_sub_close_anim` ($03:FAA9), `obj_1928_2d_sub_ascend` ($03:FAC2) |
| $2E | $07 | `obj_1928_2e_state_init` ($07:F148), `obj_1928_2e_state_setup_layers` ($07:F1C4), `obj_1928_2e_state_active` ($07:F1DD), `obj_1928_2e_state_delete` ($07:F1FA), `obj_1928_2e_beam_tier_1` ($07:F234), `obj_1928_2e_beam_tier_2` ($07:F239), `obj_1928_2e_beam_tier_3` ($07:F23E), `obj_1928_2e_beam_close_parent` ($07:F243), `obj_1928_2e_build_window_hdma` ($07:F24F), `obj_1928_2e_find_player_band` ($07:F35A) |
| $2F | $03 | `obj_1928_2f_clear_7fd084` ($03:FB47), `obj_1928_2f_copy_wave_pos` ($03:FB5B), `obj_1928_2f_build_hdma_table` ($03:FBF3), `obj_1928_2f_advance_script` ($03:FC2F), `obj_1928_2f_wave_mode_pos` ($03:FC63), `obj_1928_2f_wave_mode_neg` ($03:FC69), `obj_1928_2f_wave_mode_flat` ($03:FC7F), `obj_1928_2f_update_bg2_scroll` ($03:FC87), `obj_1928_2f_check_quake_trigger` ($03:FCD3), `obj_1928_2f_quake_dispatch` ($03:FD01), `obj_1928_2f_quake_accel_up` ($03:FD10), `obj_1928_2f_quake_nop` ($03:FD46), `obj_1928_2f_quake_accel_down` ($03:FD47), `obj_1928_2f_check_flag_1f42` ($03:FD58), `obj_1928_2f_tick_quake_sound` ($03:FD62) |
| $32 | $02 | `obj_1928_32_state_init` ($02:F954), `obj_1928_32_state_active` ($02:F966), `obj_1928_32_sub_start_anim` ($02:F9B0), `obj_1928_32_sub_step_anim` ($02:F9BA), `obj_1928_32_state_wait_parent` ($02:F9BF) |
| $36 | $07 | `obj_1928_36_state_active` ($07:F463) |
| $37 | $02 | `obj_1928_37_state_init` ($02:FA7C), `obj_1928_37_state_active` ($02:FA98), `obj_1928_37_sub_launch` ($02:FAA5), `obj_1928_37_sub_fall` ($02:FADA), `obj_1928_37_state_delete` ($02:FAED) |
| $38 | $07 | `obj_1928_38_state_emit` ($07:F4C7), `obj_1928_38_state_follow_parent` ($07:F4F8), `obj_1928_38_spawn_spark` ($07:F519) |
| $3A | $07 | `obj_1928_3a_state_init` ($07:F61C), `obj_1928_3a_state_check_zone` ($07:F69D), `obj_1928_3a_state_fade_in` ($07:F6C9), `obj_1928_3a_state_fade_out` ($07:F702), `obj_1928_3a_state_hold` ($07:F73D), `obj_1928_3a_state_clear_tint` ($07:F785) |
| $3C | $02 | `obj_1928_3c_state_init` ($02:E2B3), `obj_1928_3c_state_open` ($02:E2C2), `obj_1928_3c_state_wait_boss` ($02:E2F7), `obj_1928_3c_state_close` ($02:E32E) |
| $3E | $08 | `obj_1928_3e_state_init` ($08:EB56), `obj_1928_3e_state_wait` ($08:EB6D), `obj_1928_3e_state_anim_step` ($08:EB7F) |
| $3F | $08 | `obj_1928_3f_state_init` ($08:E388), `obj_1928_3f_state_follow` ($08:E3A6) |
| $41 | $08 | `obj_1928_41_state_init` ($08:E411), `obj_1928_41_state_start_anim` ($08:E44A), `obj_1928_41_state_fall` ($08:E46A), `obj_1928_41_state_land` ($08:E49A), `obj_1928_41_state_wait` ($08:E4BA), `obj_1928_41_state_prep_move` ($08:E4F1), `obj_1928_41_state_anim` ($08:E51A), `obj_1928_41_state_slide_x` ($08:E539) |
| $42 | $08 | `obj_1928_42_state_init` ($08:D864), `obj_1928_42_state_anim` ($08:D886), `obj_1928_42_state_track` ($08:D896) |
| $43 | $08 | `obj_1928_43_state_init` ($08:CF66), `obj_1928_43_state_wait` ($08:CFEE), `obj_1928_43_state_move_y` ($08:CFFF), `obj_1928_43_state_anim_1` ($08:D012), `obj_1928_43_state_anim_2` ($08:D025), `obj_1928_43_state_step_1` ($08:D06F), `obj_1928_43_state_step_2` ($08:D085), `obj_1928_43_state_loop` ($08:D099) |
| $44 | $03 | `obj_1928_44_sub_open` ($03:F7E3), `obj_1928_44_sub_wait_scroll` ($03:F81D), `obj_1928_44_sub_close_to_text` ($03:F839), `obj_1928_44_sub_wait_text` ($03:F856), `obj_1928_44_sub_finish_ending` ($03:F868) |
| $45 | $08 | `obj_1928_45_state_init` ($08:EAA4), `obj_1928_45_state_update` ($08:EB29) |

### $1D08 list

| Type | Bank | Routines |
| --- | --- | --- |
| $00 | $01 | `obj_1d08_00_state_active` ($01:F6DC) |
| $02 | $07 | `obj_1d08_02_state_init` ($07:F7A4), `obj_1d08_02_state_patch_1` ($07:F7F1), `obj_1d08_02_state_patch_2` ($07:F829), `obj_1d08_02_state_patch_3` ($07:F861) |
| $03 | $01 | `obj_1d08_03_sub_dispatch` ($01:F8B1), `obj_1d08_03_sub_slide_400` ($01:F8BC), `obj_1d08_03_sub_idle` ($01:F8D4), `obj_1d08_03_sub_slide_500` ($01:F8D5), `obj_1d08_03_wait_bg2_slide` ($01:F8ED), `obj_1d08_03_set_bg2_parallax_x` ($01:F8FB) |
| $04 | $01 | `obj_1d08_04_state_init` ($01:F944), `obj_1d08_04_state_active` ($01:F951), `obj_1d08_04_sub_wait_trigger` ($01:F95A), `obj_1d08_04_trigger_param` ($01:F96B), `obj_1d08_04_param_nop` ($01:F9B6), `obj_1d08_04_param_set_camera_0100` ($01:F9B7), `obj_1d08_04_param_color_math_4b` ($01:FA76), `obj_1d08_04_param_reset_layers` ($01:FA8D), `obj_1d08_04_param_clear_item_0e` ($01:FA9E), `obj_1d08_04_param_check_item_0e` ($01:FAC5), `obj_1d08_04_param_check_item_0f` ($01:FB07), `obj_1d08_04_param_clear_item_0f` ($01:FB43), `obj_1d08_04_param_check_item_13` ($01:FB6A), `obj_1d08_04_param_clear_item_13` ($01:FBA8), `obj_1d08_04_param_check_item_14` ($01:FBCF), `obj_1d08_04_param_clear_item_14` ($01:FC0D), `obj_1d08_04_param_color_math_7f` ($01:FC34), `obj_1d08_04_param_clear_color_math` ($01:FC4B) |
| $08 | $07 | `obj_1d08_08_state_init` ($07:F8F4), `obj_1d08_08_state_active` ($07:F991), `obj_1d08_08_test_camera_range` ($07:FA9A), `obj_1d08_08_init_hdma_table` ($07:FAD6) |
| $0A | $01 | `obj_1d08_0a_state_done` ($01:FF21) |
| $0D | $08 | `obj_1d08_0d_state_init` ($08:EC28), `obj_1d08_0d_state_slide_dispatch` ($08:EC38), `obj_1d08_0d_slide_start` ($08:EC43), `obj_1d08_0d_state_nop` ($08:EC60), `obj_1d08_0d_slide_step` ($08:EC61), `obj_1d08_0d_slide_finish` ($08:EC79), `obj_1d08_0d_check_player_y` ($08:EC8C) |
| $0F | $02 | `obj_1d08_0f_state_init` ($02:FB8C), `obj_1d08_0f_state_wait_player` ($02:FBA7), `obj_1d08_0f_state_delay` ($02:FBF4), `obj_1d08_0f_state_spawn` ($02:FBFD) |
| $15 | $03 | `obj_1d08_15_state_init` ($03:FD95), `obj_1d08_15_state_active` ($03:FDA2), `obj_1d08_15_sub_wait_cross_in` ($03:FDAB), `obj_1d08_15_sub_wait_cross_out` ($03:FDC0), `obj_1d08_15_load_gfx_hi` ($03:FE05), `obj_1d08_15_load_gfx_lo` ($03:FE0C), `obj_1d08_15_load_vram_hi` ($03:FE1A), `obj_1d08_15_load_vram_lo` ($03:FE21), `obj_1d08_15_load_pal_hi` ($03:FE2F), `obj_1d08_15_load_pal_lo` ($03:FE36) |
| $1D | $07 | `obj_1d08_1d_state_wait_player` ($07:FB55), `obj_1d08_1d_state_wait_camera` ($07:FB91), `obj_1d08_1d_state_spawn_item` ($07:FBAE), `obj_1d08_1d_state_wait_item` ($07:FC08), `obj_1d08_1d_state_spawn_capsule` ($07:FC1E), `obj_1d08_1d_state_wait_upgrade` ($07:FC44), `obj_1d08_1d_state_break_wall` ($07:FC64), `obj_1d08_1d_spawn_wall_debris` ($07:FC92), `obj_1d08_1d_state_unlock_camera` ($07:FCC2) |
| $1F | $07 | `obj_1d08_1f_state_init` ($07:FCFC), `obj_1d08_1f_state_spawn` ($07:FD05) |
| $20 | $07 | `obj_1d08_20_state_init` ($07:FD5A), `obj_1d08_20_state_wait_player` ($07:FD6C), `obj_1d08_20_state_spawn_boss` ($07:FDA7) |

### Ride armor

`ride_armor_main` ($03:8000) jumps on the state, and the active state on the sub-state. All in bank $03.

`ride_armor_state_init` ($03:802E), `ride_armor_state_active` ($03:806C), `ride_armor_sub_empty` ($03:8129), `ride_armor_sub_stand` ($03:8188), `ride_armor_sub_walk` ($03:81DD), `ride_armor_sub_punch` ($03:8247), `ride_armor_sub_jump` ($03:826F), `ride_armor_sub_land` ($03:82D9), `ride_armor_sub_air_punch` ($03:8350), `ride_armor_sub_dash` ($03:83BB), `ride_armor_sub_crouch` ($03:8437), `ride_armor_sub_dash_punch` ($03:848D), `ride_armor_sub_board` ($03:84DD), `ride_armor_sub_fall` ($03:857C), `ride_armor_state_delete` ($03:8600), `ride_armor_mount_player` ($03:8605), `ride_armor_set_x_speed_from_pad` ($03:871D), `ride_armor_sync_player_pos` ($03:8747), `ride_armor_double_tap_dash` ($03:875B), `ride_armor_test_dash_button` ($03:879E), `ride_armor_flash_player` ($03:8810), `ride_armor_tick_self_destruct` ($03:8824), `ride_armor_destroy_init` ($03:8857), `ride_armor_destroy_nop` ($03:8882), `ride_armor_destroy_wait` ($03:8883), `ride_armor_knockback_init` ($03:88CF), `ride_armor_knockback_nop` ($03:88F3), `ride_armor_knockback_slide` ($03:88F4), `ride_armor_test_out_of_range` ($03:8948).

## Handler state tables

Almost every type handler picks its current step with `LDX $01` (state) or `LDX $02` / `LDX $03` (sub-states), then `JSR (table,X)` or `JMP (table,X)`. The table usually sits right after the `RTL` or `RTS` that follows the jump, and ends where its lowest target starts, or at the first word that is not a code pointer. 278 `jump_tables` hints cover these handler tables, the bank $00 scene tables and the bank $04 tile tables below. For every target, the first instructions (up to six, or to the first path end) were checked to decode with the widths of the jump.

Special cases:

- Split tables. Some handlers use one run of words as two tables on the same index: $02:F1DD uses $02:F245 and $02:F1E8 uses $02:F249; $07:B5C8 uses $07:B5D0 and $07:B5CD uses $07:B5D6; $01:F967 uses $01:F986 and $01:F976 uses $01:F99E; $03:FDBC uses $03:FDED and $03:FDCF uses $03:FDF9. Each half gets its own count.
- $07:A5E8: the table ($07:A5E0) sits before the jump.
- $02:B8A2: the table is followed by a short `STZ $01` / `RTL` that is not one of its targets.
- $00:E060 reuses the 9-entry table at $00:DF08 with the index in $03.
- $01:AA80 indexes by a quadrant number (0, 2, 4, 6) built from two compares; $08:994F by bits of $33/$34; $03:D0F2 and $03:E95D by the X a helper returns.
- $04:932C, $04:9490, $04:9600: 64-entry tables indexed by a tile byte `AND #$3F` times two, so the count is exact. Most entries point at $04:977A (`LDA #$00` / `RTS`). They are called from the routines around $04:9315 after $04:90B3, which reads the byte under an object's probe point: terrain collision by tile type ([collision.md](collision.md)).
- $04:9E50: a 2-entry table reached when a byte read from $EF37,Y has bit 7 set; the low bits pick the entry. It sits in the routine at $04:9E15, reached by the `JSL` at $04:9E01 (after a player shot finds a free slot) and by the `JMP` at $04:9B6A in the shot-hit loop. The routine compares $27 (with bit 7 as a flag) against the same byte. The $EF37 index data is not in bank $04: read with bank $04 as the data bank, those bytes are credits text. The table end, not the data, fixes the count at 2.

## Broken calls in $1D08 type $0A

The handler for $1D08-list type $0A (`obj_1d08_type_0a`, $01:FE96, stub $00:F612) has three steps:

1. `obj_1d08_0a_wait_player`: waits until the player's X reaches $0F00.
2. `obj_1d08_0a_lock_camera` ($01:FEBB): sets the camera limits to $0F00/$0400, holds five object lists and calls $01:9F8A, $01:A18C, $01:A274 and $01:A290.
3. `obj_1d08_0a_release` ($01:FEF6): waits for the camera to get there, calls $01:9FB2 and lets the lists go.

The call targets look like stale addresses (the bank $04 routines at the same offsets are `player_freeze`, `enemy_table_clear`, `item_table_clear`, `enemy_shot_table_clear` and `player_unfreeze`), so either the type is never spawned or it crashes:

- $01:A274 and $01:A290 land inside other instructions (the first on the operand of `LDA #$FA00` in `player_shot_00_move`, $01:A269). They are the two raw jumps `check_build` reports, and the trace stops at both.
- $01:9F8A lands in the middle of a 16-bit routine, where 8-bit widths would read `LDA #$0030` with the wrong length. This conflict is the only one that changes an instruction's length; the 16-bit reading is the one kept.
- $01:9F8A and $01:9FB2 are inside the shared tail of `player_spawn_block_debris_side` and `player_spawn_block_debris_above`, and $01:A18C is inside `obj_0c98_type_00` ($01:A16D). None of them is a routine entry, so they stay unnamed.

## Latent crash in item type 9

In the handler for item type 9 ($02:E727), the block at $02:E96B does `REP #$20` at $02:E96F, then calls `object_update_visibility` ($02:80B4) and $02:EA5C, which both leave A 8-bit, then `JSL $04:9C0E` at $02:E999. Its three sister blocks ($02:E7F6, $02:E883, $02:E903) encode an 8-bit `AND #$04` then `STA $2C`. The block at $02:E9A2 encodes a 16-bit `AND #$0004`, probably a slip in the original source, whose assembler still thought A was 16-bit after the `REP`. The CPU reads it as 8-bit `AND #$04` followed by a `BRK` at $02:E9A4. Reaching it needs $04:9C0E to return carry set (a hit). The trace shows the CPU's reading. Treat it as a latent crash path in the C port. To check in Mesen2: break at $02:E99F while item type 9 is on screen.

## Copy check at $04:A418

`LDA $00:804E` then `CMP $40:804E`, and if they differ `STZ $1F9B`. On a real cartridge bank $40 mirrors bank $00, so the values match. This looks like a check against copiers or wrong mappers. $1F9B is the flag [game_modes.md](game_modes.md) lists as non-zero once the intro stage is done.

Four more checks write to SRAM space. Each one reads a byte at $70:xxxx, adds one, writes it back and reads it again. If the second read equals what was written it adds one to a counter; if not, `DEC` / `BPL` / `STZ` sets any counter at $81-$FF to 0 (a counter at $01-$80 loses one, $00 becomes $FF and is then cleared). Only $1F9E and $1F9F stop at $FF on a match (`INC` / `BNE` / `DEC`); $83 and $1F9D use a bare `INC` and wrap to 0 after $FF. Each counter is read as a signed byte, so it is negative after 128 passes in a row.

Mega Man X has no SRAM on the cartridge, so a write to bank $70 should not stick and the counters should stay at 0; on hardware that does keep the byte (a copier with RAM there) they climb. This reason is inferred from the code; nothing in the game says it, and it was not run on hardware.

| Name | Where | Counter | What a negative counter does |
| --- | --- | --- | --- |
| `sram_copy_check_player_update` ($70:0800) | `player_update`, every frame, $01:816B-$01:8174 | player byte $83 ($0C2B) | $28 is set to 5 instead of 1 at $01:AC20, and a scratch mask is 3 instead of 7 at $04:B183 |
| `sram_copy_check_player_state` ($70:0804) | `player_fall_init`, $01:852B-$01:8534 | $1F9E | `PLAYER_GRAVITY` is overwritten at the start of `player_jump_step` ($01:84A7, when bit 0 is clear), `wram_checkpoint` is cleared in `player_enter_land` ($01:9671), an object's overlap branch is skipped at $03:815F, and a byte doubles at $04:AE9A |
| `sram_copy_check_player_damage` ($70:0505) | the player-hit path, $04:9D07-$04:9D10 | $1F9F | a value from `prng_next` is ORed into the pad data on frames with bit 7 of the frame counter set at $00:9A75, and `OBJ_X_SPEED` is zeroed at $01:A312 |
| `sram_copy_check_spawn_1928` ($70:1000) | the spawn routine for a $1928-list object, $04:A472-$04:A47B | $1F9D | `wram_stage_exit` is set at $01:A2B5, `wram_intro_stage_done` is cleared at $01:A4F9, bits $0C of $0BD4 are set at $08:9851, and $26 is set to 6 instead of $F0 at $02:E41D |

The `INC $1F9D` at $04:8FD7 and $04:A3CE each follow a code-byte comparison. The code-byte checks in [data_tables.md](data_tables.md) set bit 7 of $1F9E on a mismatch, and $04:9FAE does the same to $1F9F.

## Tool hints

### Direct page hint

The emitter names direct page operands with the `obj` struct ("Slot fields" above). The trace cannot follow D through the slot loops: each loop sets D with `TCD` from `TDC` plus the stride, so D is unknown at the loop head. So `config/hints.yaml` has a `direct_pages` hint that sets D to `obj` at each of the ten dispatch jumps, the `JMP (table,X)` of a loop that has just pointed D at one of its slots:

| Address | Loop |
| --- | --- |
| $00:D2CD | `obj_list_0c38_update` |
| $00:D342 | `item_dispatch` |
| $00:D359, $00:D380 | the two $1928 loops |
| $00:D3AB, $00:D3CC | the two $1D08 loops |
| $00:D437 | `player_shot_dispatch` |
| $00:D48A | `obj_list_0c98_dispatch` |
| $00:D4E7 | `enemy_shot_dispatch` |
| $00:D53A | `enemy_dispatch` |

`enemy_dispatch` is reached only from the two enemy loops, `enemy_table_update` (falling through from `enemy_dispatch_save_pos`) and `enemy_table_update_held`, and both have just pointed D at an enemy slot ($0E68 to $1228). From there D flows through the `JMP (jtbl_00F8DD,X)` into the type stubs and their handlers, so every type handler starts with D = `obj`.

Limits of the tracker:

- A routine that other callers reach with a different or unknown D gets an unknown D.
- D after a call stays known only when the callee returns with the D it was entered with.
- `tools/emit.py` names a direct operand only when D is a struct or equals a struct `base`, not a slot-start number. The helpers the ride armor shares still get `OBJ_*` names because the tracker meets $0E18 with `obj`. `ride_armor_main` ($03:8000, D = $0E18) itself is forced to the `ride_armor` variant ([enemies.md](enemies.md), "Variants").

### Helper hints

The shared helpers run with D = the object slot. The tracker gives a routine D only when every caller agrees, and some callers reach the helpers with a numeric slot start ($0E18 ride armor, $0E68, $0EA8, $0EE8, $1428, or the player at $0BA8) or an unknown D. Every such caller was checked. Each is object handler code that points D at a slot of the common layout:

- $00:A2D6, `pause_armor_part_update` and the held list loops;
- `enemy_factory_press` ($03:E1BC), `enemy_factory_press_push_player` ($03:E3E1) and `armor_test_tile_11_below` ($03:CDEA);
- `password_digit_update` ($07:801C), `password_item_update` ($07:815C) and its states;
- `enemy_sensor_beam` ($07:B91C) and `enemy_sensor_beam_test_player_touch` ($07:B982);
- the shot routine in `collision.asm` that a bank $02 enemy uses to hit itself, and the second overlap routine that follows `shot_spawn_hit_effect`.

So `config/hints.yaml` forces D = `obj` at the entries $02:806E, $02:808F, $02:80B4, $02:820A, $02:823E, $02:8174, $02:825D, $02:8387, $02:8398, $02:D7D7, $04:8EEA, $04:8F07, $04:8FCA, $04:91BE, $04:9ACD, $04:9B43 and $04:A524. Five more entries ($02:8195, $04:9AAB, $04:9C0E, $04:A4B5 and $04:A4D0) need no hint because the tracker proves them ([collision.md](collision.md), "Hints"). A player caller then sees `OBJ_*` names in the helper; the offsets mean the same.

A forced entry value does not make the tracker forget the caller's D or X after the call: `_routine_keeps` in `tools/trace.py` asks whether the routine itself changes D or X, and ignores hint values when it does.

### Width hints

These routines end with other widths than they start with, which made the code after their callers decode wrongly. Each has a `returns` hint. The check simulates each callee's exits and compares them with the widths used after the call.

| Routine | Ends with | Notes |
| --- | --- | --- |
| `$00:8A87` (`vram_dma_list_queue`) | 8-bit A and X | |
| `$02:80B4` (`object_update_visibility`) | 8-bit A and X | On every path, including the six sprite routines of its table at $02:80EA. |
| `$02:82B9` (`item_table_find_free`), `$02:8358` (`enemy_shot_table_find_free`) | 8-bit A, 16-bit X | Like the other finders. Without the second, a caller at $01:D201 decoded a `BRK` at $01:D20E. |
| `$02:BC29` | 8-bit A, 16-bit X | It calls `enemy_table_find_free` and never restores X. |
| `$02:EA5C` | 8-bit A and X | One exit, `SEP #$30` / `RTS` at $02:EAC3. |
| `enemy_jamminger_set_speed_from_angle` ($03:DF35) | 8-bit A | Ends with `SEP #$20` / `RTS`. Without the hint, $03:DE48 onwards was read as 16-bit and produced a `JSR` to $03:3485, outside ROM. |
| `$04:9B43` | 8-bit A and X | Without the hint, an index load at $02:B7B2 was read with the wrong length. |
| `$04:9C0E` (hitbox overlap test) | 8-bit A, 16-bit X | See below. |
| `$04:A1D5` | 8-bit A and X | |
| `$04:B483` | 16-bit A and X | The code at $04:B51E after its only caller is 16-bit. |

`$04:9C0E` never changes X. Its carry-set exit ($04:9D06) does `SEP #$20`; its carry-clear exits ($04:9C15, $04:9C1D) keep the caller's widths. The hint is right for 29 of its 33 callers. The four 8-bit-X callers are in the handler for item type 9 ($02:E727, item table entry 9) at $02:E7ED-$02:E999, and decode the same either way. The hint fixes $04:9A02, which now reads as `TSB`/`TRB` on $0BD4.

## Still unreached

| Address | Reason |
| --- | --- |
| $00:80E6 | The scheduler's `JMP ($32,X)`. The index is a task slot set at run time; it cannot be resolved statically. Leave it. |
| $00:80F4 | The expected `PLP` stop. |
| $01:A274, $01:A290 | Targets of the broken calls above. |

Code bytes are 192,568 of 1,572,864. Code reached only through pointers in data (for example level scripts) may still be untraced.

## Type stubs

Every stub in `asm/engine/object_types.asm` that is `JSL handler` / `RTS`, in address order (bank $00).

| Stub | Address | Calls |
| --- | --- | --- |
| `item_type_01_stub` | $F34F | `item_type_01` |
| `item_type_02_stub` | $F354 | `item_type_02` |
| `item_type_03_stub` | $F359 | `item_type_03` |
| `item_type_04_stub` | $F35E | `item_type_04` |
| `item_type_05_stub` | $F363 | `item_type_05` |
| `item_type_07_stub` | $F369 | `item_type_07` |
| `item_type_08_stub` | $F36E | `item_type_08` |
| `item_type_09_stub` | $F373 | `item_type_09` |
| `item_type_0a_stub` | $F378 | `item_type_0a` |
| `item_type_0b_stub` | $F37D | `item_type_0b` |
| `item_type_0c_stub` | $F382 | `item_type_0c` |
| `item_type_0d_stub` | $F387 | `item_type_0d` |
| `item_type_0e_stub` | $F38C | `item_type_0e` |
| `item_type_0f_stub` | $F391 | `item_type_0f` |
| `item_type_10_stub` | $F396 | `item_type_10` |
| `item_type_11_stub` | $F39B | `item_type_11` |
| `item_type_12_stub` | $F3A0 | `item_type_12` |
| `item_type_13_stub` | $F3A5 | `item_type_13` |
| `item_type_14_stub` | $F3AA | `item_type_14` |
| `item_type_15_stub` | $F3AF | `item_type_15` |
| `item_type_16_stub` | $F3B4 | `item_type_16` |
| `obj_1928_type_01_stub` | $F446 | `obj_1928_type_01` |
| `obj_1928_type_02_stub` | $F44B | `obj_1928_type_02` |
| `obj_1928_type_03_stub` | $F450 | `obj_1928_type_03` |
| `obj_1928_type_04_stub` | $F455 | `obj_1928_type_04` |
| `obj_1928_type_05_stub` | $F45A | `obj_1928_type_05` |
| `obj_1928_type_06_stub` | $F45F | `obj_1928_type_06` |
| `obj_1928_type_07_stub` | $F464 | `obj_1928_type_07` |
| `obj_1928_type_08_stub` | $F469 | `obj_1928_type_08` |
| `obj_1928_type_09_stub` | $F46E | `obj_1928_type_09` |
| `obj_1928_type_0a_stub` | $F473 | `obj_1928_type_0a` |
| `obj_1928_type_0b_stub` | $F478 | `obj_1928_type_0b` |
| `obj_1928_type_0c_stub` | $F47D | `obj_1928_type_0c` |
| `obj_1928_type_0d_stub` | $F482 | `obj_1928_type_0d` |
| `obj_1928_type_0e_stub` | $F487 | `obj_1928_type_0e` |
| `obj_1928_type_0f_stub` | $F48C | `obj_1928_type_0f` |
| `obj_1928_type_10_stub` | $F491 | `obj_1928_type_10` |
| `obj_1928_type_11_stub` | $F496 | `obj_1928_type_11` |
| `obj_1928_type_12_stub` | $F49B | `obj_1928_type_12` |
| `obj_1928_type_13_stub` | $F4A0 | `obj_1928_type_13` |
| `obj_1928_type_16_stub` | $F4A7 | `obj_1928_type_16` |
| `obj_1928_type_17_stub` | $F4AC | `obj_1928_type_17` |
| `obj_1928_type_18_stub` | $F4B1 | `obj_1928_type_18` |
| `obj_1928_type_19_stub` | $F4B6 | `obj_1928_type_19` |
| `obj_1928_type_1a_stub` | $F4BB | `obj_1928_type_1a` |
| `obj_1928_type_1b_stub` | $F4C0 | `obj_1928_type_1b` |
| `obj_1928_type_1c_stub` | $F4C5 | `obj_1928_type_1c` |
| `obj_1928_type_1e_stub` | $F4CB | `obj_1928_type_1e` |
| `obj_1928_type_1f_stub` | $F4D0 | `obj_1928_type_1f` |
| `obj_1928_type_20_stub` | $F4D5 | `obj_1928_type_20` |
| `obj_1928_type_21_stub` | $F4DA | `obj_1928_type_21` |
| `obj_1928_type_22_stub` | $F4DF | `obj_1928_type_22` |
| `obj_1928_type_23_stub` | $F4E4 | `obj_1928_type_23` |
| `obj_1928_type_24_stub` | $F4E9 | `obj_1928_type_24` |
| `obj_1928_type_25_stub` | $F4EE | `obj_1928_type_25` |
| `obj_1928_type_26_stub` | $F4F3 | `obj_1928_type_26` |
| `obj_1928_type_27_stub` | $F4F8 | `obj_1928_type_27` |
| `obj_1928_type_28_stub` | $F4FD | `obj_1928_type_28` |
| `obj_1928_type_29_stub` | $F502 | `obj_1928_type_29` |
| `obj_1928_type_2a_stub` | $F507 | `obj_1928_type_2a` |
| `obj_1928_type_2b_stub` | $F50C | `obj_1928_type_2b` |
| `obj_1928_type_2c_stub` | $F511 | `obj_1928_type_2c` |
| `obj_1928_type_2d_stub` | $F516 | `obj_1928_type_2d` |
| `obj_1928_type_2e_stub` | $F51B | `obj_1928_type_2e` |
| `obj_1928_type_2f_stub` | $F520 | `obj_1928_type_2f` |
| `obj_1928_type_30_stub` | $F525 | `obj_1928_type_30` |
| `obj_1928_type_31_stub` | $F52A | `obj_1928_type_31` |
| `obj_1928_type_32_stub` | $F52F | `obj_1928_type_32` |
| `obj_1928_type_33_stub` | $F534 | `obj_1928_type_33` |
| `obj_1928_type_34_stub` | $F539 | `obj_1928_type_34` |
| `obj_1928_type_36_stub` | $F543 | `obj_1928_type_36` |
| `obj_1928_type_37_stub` | $F548 | `obj_1928_type_37` |
| `obj_1928_type_38_stub` | $F54D | `obj_1928_type_38` |
| `obj_1928_type_39_stub` | $F552 | `obj_1928_type_39` |
| `obj_1928_type_3a_stub` | $F557 | `obj_1928_type_3a` |
| `obj_1928_type_3b_stub` | $F55C | `obj_1928_type_3b` |
| `obj_1928_type_3c_stub` | $F561 | `obj_1928_type_3c` |
| `obj_1928_type_3d_stub` | $F566 | `obj_1928_type_3d` |
| `obj_1928_type_3e_stub` | $F56B | `obj_1928_type_3e` |
| `obj_1928_type_3f_stub` | $F570 | `obj_1928_type_3f` |
| `obj_1928_type_40_stub` | $F575 | `obj_1928_type_40` |
| `obj_1928_type_41_stub` | $F57A | `obj_1928_type_41` |
| `obj_1928_type_42_stub` | $F57F | `obj_1928_type_42` |
| `obj_1928_type_43_stub` | $F584 | `obj_1928_type_43` |
| `obj_1928_type_44_stub` | $F589 | `obj_1928_type_44` |
| `obj_1928_type_45_stub` | $F58E | `obj_1928_type_45` |
| `armor_part_overlay_update_stub` | $F595 | `armor_part_overlay_update` |
| `obj_1d08_type_00_stub` | $F5E0 | `obj_1d08_type_00` |
| `obj_1d08_type_01_stub` | $F5E5 | `obj_1d08_type_01` |
| `obj_1d08_type_02_stub` | $F5EA | `obj_1d08_type_02` |
| `obj_1d08_type_03_stub` | $F5EF | `obj_1d08_type_03` |
| `obj_1d08_type_04_stub` | $F5F4 | `obj_1d08_type_04` |
| `obj_1d08_type_05_stub` | $F5F9 | `obj_1d08_type_05` |
| `obj_1d08_type_06_stub` | $F5FE | `obj_1d08_type_06` |
| `obj_1d08_type_07_stub` | $F603 | `obj_1d08_type_07` |
| `obj_1d08_type_08_stub` | $F608 | `obj_1d08_type_08` |
| `obj_1d08_type_09_stub` | $F60D | `obj_1d08_type_09` |
| `obj_1d08_type_0b_stub` | $F617 | `obj_1d08_type_0b` |
| `obj_1d08_type_0c_stub` | $F61C | `obj_1d08_type_0c` |
| `obj_1d08_type_0d_stub` | $F621 | `obj_1d08_type_0d` |
| `obj_1d08_type_0e_stub` | $F626 | `obj_1d08_type_0e` |
| `obj_1d08_type_0f_stub` | $F62B | `obj_1d08_type_0f` |
| `obj_1d08_type_10_stub` | $F630 | `obj_1d08_type_10` |
| `obj_1d08_type_11_stub` | $F635 | `obj_1d08_type_11` |
| `obj_1d08_type_12_stub` | $F63A | `obj_1d08_type_12` |
| `obj_1d08_type_13_stub` | $F63F | `obj_1d08_type_13` |
| `obj_1d08_type_14_stub` | $F644 | `obj_1d08_type_14` |
| `obj_1d08_type_15_stub` | $F649 | `obj_1d08_type_15` |
| `obj_1d08_type_16_stub` | $F64E | `obj_1d08_type_15` |
| `obj_1d08_type_17_stub` | $F653 | `obj_1d08_type_15` |
| `obj_1d08_type_18_stub` | $F658 | `obj_1d08_type_15` |
| `obj_1d08_type_19_stub` | $F65D | `obj_1d08_type_15` |
| `obj_1d08_type_1a_stub` | $F662 | `obj_1d08_type_15` |
| `obj_1d08_type_1b_stub` | $F667 | `obj_1d08_type_1b` |
| `obj_1d08_type_1c_stub` | $F66C | `obj_1d08_type_1c` |
| `obj_1d08_type_1d_stub` | $F671 | `obj_1d08_type_1d` |
| `obj_1d08_type_1e_stub` | $F676 | `obj_1d08_type_1e` |
| `obj_1d08_type_1f_stub` | $F67B | `obj_1d08_type_1f` |
| `obj_1d08_type_20_stub` | $F680 | `obj_1d08_type_20` |
| `obj_1d08_type_21_stub` | $F685 | `obj_1d08_type_21` |
| `obj_1d08_type_22_stub` | $F68A | `obj_1d08_type_22` |
| `player_shot_type_00_stub` | $F6CB | `player_shot_type_00` |
| `player_shot_type_01_stub` | $F6D0 | `player_shot_type_01` |
| `player_shot_type_02_stub` | $F6D5 | `player_shot_type_02` |
| `player_shot_type_03_stub` | $F6DA | `player_shot_type_03` |
| `player_shot_type_04_stub` | $F6DF | `player_shot_type_04` |
| `player_shot_type_05_stub` | $F6E4 | `player_shot_type_05` |
| `player_shot_type_06_stub` | $F6E9 | `player_shot_type_06` |
| `player_shot_type_07_stub` | $F6EE | `player_shot_type_07` |
| `player_shot_type_08_stub` | $F6F3 | `player_shot_type_08` |
| `player_shot_type_09_stub` | $F6F8 | `player_shot_type_09` |
| `player_shot_type_0a_stub` | $F6FD | `player_shot_type_0a` |
| `player_shot_type_0b_stub` | $F702 | `player_shot_type_0b` |
| `player_shot_type_0c_stub` | $F707 | `player_shot_type_0c` |
| `player_shot_type_0d_stub` | $F70C | `player_shot_type_0d` |
| `player_shot_type_0e_stub` | $F711 | `player_shot_type_0e` |
| `player_shot_type_0f_stub` | $F716 | `player_shot_type_0b` |
| `player_shot_type_10_stub` | $F71B | `player_shot_type_10` |
| `player_shot_type_11_stub` | $F720 | `player_shot_type_11` |
| `player_shot_type_12_stub` | $F725 | `player_shot_type_12` |
| `player_shot_type_13_stub` | $F72A | `player_shot_type_13` |
| `player_shot_type_14_stub` | $F72F | `player_shot_type_14` |
| `player_shot_type_15_stub` | $F734 | `player_shot_type_15` |
| `player_shot_type_16_stub` | $F739 | `player_shot_type_16` |
| `player_shot_type_17_stub` | $F73E | `player_shot_type_17` |
| `player_shot_type_18_stub` | $F743 | `player_shot_type_0b` |
| `player_shot_type_19_stub` | $F748 | `player_shot_type_19` |
| `player_shot_type_1a_stub` | $F74D | `player_shot_type_19` |
| `player_shot_type_1b_stub` | $F752 | `player_shot_type_1b` |
| `player_shot_type_1c_stub` | $F757 | `player_shot_type_1c` |
| `player_shot_type_1d_stub` | $F75C | `player_shot_type_1d` |
| `obj_0c98_type_00_stub` | $F769 | `obj_0c98_type_00` |
| `charge_effect_update_stub` | $F76E | `charge_effect_update` |
| `obj_0c98_type_02_stub` | $F773 | `obj_0c98_type_02` |
| `obj_0c98_type_03_stub` | $F778 | `obj_0c98_type_03` |
| `enemy_shot_type_00_stub` | $F7E3 | `enemy_shot_type_00` |
| `enemy_shot_type_02_stub` | $F7E8 | `enemy_shot_type_02` |
| `enemy_shot_type_03_stub` | $F7ED | `enemy_shot_type_03` |
| `enemy_shot_type_04_stub` | $F7F2 | `enemy_shot_type_04` |
| `enemy_shot_iworm_stub` | $F7F7 | `enemy_shot_iworm` |
| `enemy_shot_type_06_stub` | $F7FC | `enemy_shot_type_06` |
| `enemy_shot_type_07_stub` | $F801 | `enemy_shot_type_07` |
| `enemy_shot_type_08_stub` | $F806 | `enemy_shot_type_08` |
| `enemy_shot_type_09_stub` | $F80B | `enemy_shot_type_09` |
| `enemy_shot_type_0a_stub` | $F810 | `enemy_shot_type_0a` |
| `enemy_shot_type_0b_stub` | $F815 | `enemy_shot_type_0b` |
| `enemy_shot_type_0c_stub` | $F81A | `enemy_shot_type_0c` |
| `enemy_shot_type_0d_stub` | $F81F | `enemy_shot_type_0d` |
| `enemy_shot_type_0e_stub` | $F824 | `enemy_shot_type_0e` |
| `enemy_shot_type_0f_stub` | $F829 | `enemy_shot_type_0f` |
| `enemy_shot_type_10_stub` | $F82E | `enemy_shot_type_10` |
| `enemy_shot_type_11_stub` | $F833 | `enemy_shot_type_11` |
| `enemy_shot_type_12_stub` | $F838 | `enemy_shot_type_12` |
| `enemy_shot_type_13_stub` | $F83D | `enemy_shot_type_13` |
| `enemy_shot_type_14_stub` | $F842 | `enemy_shot_type_14` |
| `enemy_shot_type_15_stub` | $F847 | `enemy_shot_type_15` |
| `enemy_shot_type_16_stub` | $F84C | `enemy_shot_type_16` |
| `enemy_shot_type_17_stub` | $F851 | `enemy_shot_type_17` |
| `enemy_shot_type_18_stub` | $F856 | `enemy_shot_type_18` |
| `enemy_shot_type_19_stub` | $F85B | `enemy_shot_type_19` |
| `enemy_shot_type_1a_stub` | $F860 | `enemy_shot_type_1a` |
| `enemy_shot_type_1b_stub` | $F865 | `enemy_shot_type_1b` |
| `enemy_shot_type_1c_stub` | $F86A | `enemy_shot_type_1c` |
| `enemy_shot_type_1d_stub` | $F86F | `enemy_shot_type_1d` |
| `enemy_shot_type_1e_stub` | $F874 | `enemy_shot_type_1e` |
| `enemy_shot_type_1f_stub` | $F879 | `enemy_shot_type_1f` |
| `enemy_shot_type_20_stub` | $F87E | `enemy_shot_type_20` |
| `enemy_shot_type_21_stub` | $F883 | `enemy_shot_type_21` |
| `enemy_shot_type_22_stub` | $F888 | `enemy_shot_type_22` |
| `enemy_shot_type_23_stub` | $F88D | `enemy_shot_type_23` |
| `enemy_shot_type_24_stub` | $F892 | `enemy_shot_type_24` |
| `enemy_shot_type_25_stub` | $F897 | `enemy_shot_type_25` |
| `enemy_shot_type_26_stub` | $F89C | `enemy_shot_type_26` |
| `enemy_shot_type_27_stub` | $F8A1 | `enemy_shot_type_27` |
| `enemy_shot_type_28_stub` | $F8A6 | `enemy_shot_type_28` |
| `enemy_shot_type_29_stub` | $F8AB | `enemy_shot_type_29` |
| `enemy_shot_type_2a_stub` | $F8B0 | `enemy_shot_type_2a` |
| `enemy_shot_type_2b_stub` | $F8B5 | `enemy_shot_type_2b` |
| `enemy_shot_type_2c_stub` | $F8BA | `enemy_shot_type_2c` |
| `enemy_shot_type_2d_stub` | $F8BF | `enemy_shot_type_2d` |
| `enemy_shot_type_2e_stub` | $F8C4 | `enemy_shot_type_2e` |
| `enemy_shot_type_2f_stub` | $F8C9 | `enemy_shot_type_2f` |
| `enemy_shot_type_30_stub` | $F8CE | `enemy_shot_type_30` |
| `enemy_shot_type_31_stub` | $F8D3 | `enemy_shot_type_31` |
| `enemy_shot_type_32_stub` | $F8D8 | `enemy_shot_type_32` |
| `enemy_hoganmer_stub` | $F9B6 | `enemy_hoganmer` |
| `boss_chill_penguin_stub` | $F9BB | `boss_chill_penguin` |
| `enemy_thunder_slimer_stub` | $F9C0 | `enemy_thunder_slimer` |
| `enemy_flammingle_stub` | $F9C5 | `enemy_flammingle` |
| `boss_boomer_kuwanger_stub` | $F9CA | `boss_boomer_kuwanger` |
| `enemy_planty_stub` | $F9CF | `enemy_planty` |
| `boss_launch_octopus_stub` | $F9D4 | `boss_launch_octopus` |
| `enemy_launch_octopus_torpedo_stub` | $F9D9 | `enemy_launch_octopus_torpedo` |
| `enemy_rt_55j_stub` | $F9DE | `enemy_rt_55j` |
| `boss_sting_chameleon_stub` | $F9E3 | `boss_sting_chameleon` |
| `enemy_axe_max_stub` | $F9E8 | `enemy_axe_max` |
| `boss_flame_mammoth_stub` | $F9ED | `boss_flame_mammoth` |
| `enemy_rush_roader_stub` | $F9F2 | `enemy_rush_roader` |
| `enemy_flame_mammoth_trunk_stub` | $F9F7 | `enemy_flame_mammoth_trunk` |
| `enemy_crusher_stub` | $F9FC | `enemy_crusher` |
| `enemy_sine_faller_stub` | $FA01 | `enemy_sine_faller` |
| `enemy_road_attacker_stub` | $FA06 | `enemy_road_attacker` |
| `enemy_road_attacker_car_stub` | $FA0B | `enemy_road_attacker_car` |
| `enemy_dodge_blaster_stub` | $FA10 | `enemy_dodge_blaster` |
| `boss_armored_armadillo_stub` | $FA15 | `boss_armored_armadillo` |
| `enemy_spiky_stub` | $FA1A | `enemy_spiky` |
| `enemy_turn_cannon_platform_stub` | $FA1F | `enemy_turn_cannon_platform` |
| `enemy_turn_cannon_stub` | $FA24 | `enemy_turn_cannon` |
| `enemy_falling_rock_stub` | $FA29 | `enemy_falling_rock` |
| `enemy_bomb_been_stub` | $FA2E | `enemy_bomb_been` |
| `enemy_death_rogumer_stub` | $FA33 | `enemy_death_rogumer` |
| `enemy_death_rogumer_arm_stub` | $FA38 | `enemy_death_rogumer_arm` |
| `enemy_sea_attacker_stub` | $FA3D | `enemy_sea_attacker` |
| `enemy_gulpfer_stub` | $FA42 | `enemy_gulpfer` |
| `enemy_mad_pecker_stub` | $FA47 | `enemy_mad_pecker` |
| `enemy_creeper_stub` | $FA4C | `enemy_creeper` |
| `enemy_amenhopper_stub` | $FA51 | `enemy_amenhopper` |
| `enemy_anglerge_stub` | $FA56 | `enemy_anglerge` |
| `enemy_bee_blader_stub` | $FA5B | `enemy_bee_blader` |
| `enemy_utuboros_stub` | $FA60 | `enemy_utuboros` |
| `enemy_utuboros_body_stub` | $FA65 | `enemy_utuboros_body` |
| `enemy_utuboros_tail_stub` | $FA6A | `enemy_utuboros_tail` |
| `enemy_velguarder_stub` | $FA6F | `enemy_velguarder` |
| `enemy_ball_de_voux_stub` | $FA74 | `enemy_ball_de_voux` |
| `enemy_cruiziler_stub` | $FA79 | `enemy_cruiziler` |
| `enemy_gun_volt_stub` | $FA7E | `enemy_gun_volt` |
| `enemy_scrap_robo_stub` | $FA83 | `enemy_scrap_robo` |
| `enemy_mine_cart_stub` | $FA88 | `enemy_mine_cart` |
| `enemy_mole_borer_stub` | $FA8D | `enemy_mole_borer` |
| `enemy_batton_bone_stub` | $FA92 | `enemy_batton_bone` |
| `enemy_metall_c15_stub` | $FA97 | `enemy_metall_c15` |
| `enemy_armor_soldier_stub` | $FA9C | `enemy_armor_soldier` |
| `enemy_dig_labour_stub` | $FAA1 | `enemy_dig_labour` |
| `boss_spark_mandrill_stub` | $FAA6 | `boss_spark_mandrill` |
| `enemy_vile_armor_highway_stub` | $FAAB | `enemy_vile_armor_highway` |
| `enemy_zero_rescue_stub` | $FAB0 | `enemy_zero_rescue` |
| `enemy_crag_man_stub` | $FAB5 | `enemy_crag_man` |
| `enemy_metal_wing_stub` | $FABA | `enemy_metal_wing` |
| `enemy_jamminger_stub` | $FABF | `enemy_jamminger` |
| `enemy_hotarion_stub` | $FAC4 | `enemy_hotarion` |
| `enemy_flamer_stub` | $FAC9 | `enemy_flamer` |
| `enemy_factory_press_stub` | $FACE | `enemy_factory_press` |
| `enemy_tombot_stub` | $FAD3 | `enemy_tombot` |
| `enemy_ladder_yadder_stub` | $FAD8 | `enemy_ladder_yadder` |
| `enemy_dialogue_portrait_stub` | $FADD | `enemy_dialogue_portrait` |
| `enemy_tower_elevator_stub` | $FAE2 | `enemy_tower_elevator` |
| `enemy_tombot_hive_stub` | $FAE7 | `enemy_tombot_hive` |
| `enemy_slide_cannon_stub` | $FAEC | `enemy_slide_cannon` |
| `enemy_spring_launcher_stub` | $FAF1 | `enemy_spring_launcher` |
| `enemy_breakable_window_stub` | $FAF6 | `enemy_breakable_window` |
| `enemy_sensor_beam_emitter_stub` | $FAFB | `enemy_sensor_beam_emitter` |
| `enemy_sensor_beam_stub` | $FB00 | `enemy_sensor_beam` |
| `enemy_sensor_turret_stub` | $FB05 | `enemy_sensor_turret` |
| `enemy_travelling_spark_stub` | $FB0A | `enemy_travelling_spark` |
| `enemy_exploding_structure_stub` | $FB0F | `enemy_exploding_structure` |
| `enemy_fire_plume_stub` | $FB14 | `enemy_fire_plume` |
| `enemy_storm_eagle_platform_stub` | $FB19 | `enemy_storm_eagle_platform` |
| `enemy_sky_claw_stub` | $FB1E | `enemy_sky_claw` |
| `enemy_explosion_stub` | $FB23 | `enemy_explosion` |
| `enemy_cruiziler_mine_stub` | $FB28 | `enemy_cruiziler_mine` |
| `enemy_leaking_pipe_stub` | $FB2D | `enemy_leaking_pipe` |
| `enemy_upgrade_capsule_stub` | $FB32 | `enemy_upgrade_capsule` |
| `enemy_armor_part_stub` | $FB37 | `enemy_armor_part` |
| `enemy_rolling_gabyoall_stub` | $FB3C | `enemy_rolling_gabyoall` |
| `enemy_deck_cannon_stub` | $FB41 | `enemy_deck_cannon` |
| `enemy_ray_bit_stub` | $FB46 | `enemy_ray_bit` |
| `boss_storm_eagle_stub` | $FB4B | `boss_storm_eagle` |
| `enemy_snow_shooter_stub` | $FB50 | `enemy_snow_shooter` |
| `enemy_snowball_stub` | $FB55 | `enemy_snowball` |
| `enemy_storm_eagle_egg_stub` | $FB5A | `enemy_storm_eagle_egg` |
| `enemy_storm_eagle_chick_stub` | $FB5F | `enemy_storm_eagle_chick` |
| `enemy_tombot_dome_stub` | $FB64 | `enemy_tombot_dome` |
| `enemy_lift_cannon_stub` | $FB69 | `enemy_lift_cannon` |
| `enemy_lift_cannon_platform_stub` | $FB6E | `enemy_lift_cannon_platform` |
| `enemy_lift_cannon_pillar_stub` | $FB73 | `enemy_lift_cannon_pillar` |
| `enemy_mega_tortoise_stub` | $FB78 | `enemy_mega_tortoise` |
| `enemy_dr_light_hologram_stub` | $FB7D | `enemy_dr_light_hologram` |
| `boss_rangda_bangda_stub` | $FB82 | `boss_rangda_bangda` |
| `enemy_rangda_bangda_eyes_stub` | $FB87 | `enemy_rangda_bangda_eyes` |
| `enemy_rangda_bangda_nose_stub` | $FB8C | `enemy_rangda_bangda_nose` |
| `enemy_rangda_bangda_walls_stub` | $FB91 | `enemy_rangda_bangda_walls` |
| `boss_d_rex_stub` | $FB96 | `boss_d_rex` |
| `enemy_d_rex_lower_half_stub` | $FB9B | `enemy_d_rex_lower_half` |
| `boss_bospider_stub` | $FBA0 | `boss_bospider` |
| `enemy_vile_room_cage_stub` | $FBA5 | `enemy_vile_room_cage` |
| `boss_sigma_stub` | $FBAA | `boss_sigma` |
| `enemy_zero_hideout_stub` | $FBAF | `enemy_zero_hideout` |
| `enemy_vile_armor_hideout_stub` | $FBB4 | `enemy_vile_armor_hideout` |
| `enemy_creeper_spawner_stub` | $FBB9 | `enemy_creeper_spawner` |
| `enemy_vile_stub` | $FBBE | `enemy_vile` |
| `enemy_shaft_creeper_stub` | $FBC3 | `enemy_shaft_creeper` |
| `enemy_wolf_sigma_hand_stub` | $FBC8 | `enemy_wolf_sigma_hand` |
