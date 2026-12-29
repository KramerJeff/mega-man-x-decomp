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
| `trigger_sine_faller_spawner` | `trigger_sine_faller_spawner` | +$0F is the high byte of a word timer (the word at +$0E). | `trigger_sine_faller_spawner_test_player_near` |
| `trigger_slide_cannon_platform` | `trigger_slide_cannon_platform` | +$0F is a flag that says the object has already spawned something. | |
| `effect_water_wave` | `effect_water_wave` | Stores 4 in +$14 and toggles +$0F every frame. | `effect_water_wave_write_wave_table`, `effect_water_wave_build_hdma_table` |
| `effect_water_surface` | `effect_water_surface` | Stores $FF, then `wram_player_sub_state`, in +$1F (the first branch target of the handler, after it deletes duplicates of its own type). | `effect_water_surface_spawn_splash` |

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

Shared handlers: `trigger_stage_graphics_switch` ($03:FD7B) serves the six $1D08 types $15-$1A, `player_shot_storm_tornado` ($03:9550) serves player shots $0B, $0F and $18, and `player_shot_ride_armor_punch` serves $19 and $1A.

Handlers outside the usual banks:

- Bank $00: `effect_opening_window` ($A94B) and `effect_weapon_get_particle` ($AB42); see [scenes.md](scenes.md).
- Bank $06: `effect_fire_plume_ember` ($06:E3A0), the only traced code routine in bank $06. On its first run it starts the animation from `OBJ_PARAM`, and it switches to animation 5 when `OBJ_PARAM` is 4 and `OBJ_Y_SPEED` is negative.

The stubs are in `asm/engine/object_types.asm`. A stub that is only `JSL handler` and `RTS` is named after its handler with `_stub` added. Where one handler serves several types, each stub is named by its own list and type. "Type stubs" at the end lists them all. The exceptions:

| Name | Address | Meaning |
| --- | --- | --- |
| `obj_type_none` | $00:F34E | The lone `RTS` that item type 0 points at: no handler. |
| `effect_fire_plume_ember_stub` | $00:F53E | `JSL $06:E3A0` (`effect_fire_plume_ember`). |
| `trigger_unused_camera_stub` | $00:F612 | `JSL $01:FE96` (`trigger_unused_camera`), the handler with the broken calls below. |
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
| `enemy_table_clear_except_storm_eagle_platform` | $04:A1AB | The same, but skips enemies of type $48 (`item_storm_eagle_door` uses it). |
| `enemy_table_collect_same_type` | $04:A1D5 | Writes the slot address of every other active enemy with the caller's type (+$0A) to a word list at $7E:0000; Y ends as twice the count (the caller's own slot is written but then overwritten). `obj_list_1d08_collect_same_type` ($04:A20A) and `obj_list_1928_collect_same_type` ($04:A23F) do the same for their lists. |
| `item_table_clear` | $04:A274 | Clears every item slot. |
| `enemy_shot_table_clear` | $04:A290 | Clears every enemy shot slot. |
| `player_shots_cancel` | $04:A2AC | Clears the player shots except type $1B and the $0C98 list except type 1, plus related player bytes. |
| `camera_shake_x_start` / `camera_shake_y_start` | $04:A316 / $04:A338 | Start a horizontal or vertical shake with amount 3 and period 1; the `_at` forms (`camera_shake_x_start_at`, $04:A31F, and `camera_shake_y_start_at`, $04:A341) take the values from the caller. They set bit 0 or 1 of `wram_camera_shake_flags` ($1E78); the other shake bytes are named in [ram_map.md](ram_map.md) (see [camera.md](camera.md)). |
| `enemy_drop_item` | $04:A384 | Picks a weighted random drop from the table at $06:BB9F and runs it through `jtbl_04A39C` (outcomes below). |
| `enemy_drop_nothing` | $04:A3C4 | The no-drop outcome. It also holds a code-byte check that does `INC $1F9D` on a mismatch ("Copy check" below). |
| `object_spawn_enemy_explosion` | $04:A44A | Spawns enemy type $4A at the caller's X and Y. |
| `effect_explosion_spawn_at` | $04:A467 | Spawns a $1928-list type 2 effect at a given point. |
| `object_spawn_effect_here` | $04:A4B5 | Plays sound $23 and spawns a type 2 effect at the object's position. |
| `object_spawn_effect_random` | $04:A4D0 | A random sound from $93-$96 and a type 2 effect at a random offset. |
| `shot_spawn_hit_effect` | $04:A524 | Spawns a $1928 type 9 effect at the shot's +$33/+$35 with the parent in +$1A. |
| `boss_defeat_step` | $04:A677 | The boss defeat sequence, a state machine on scratch $03 through `jtbl_04A67C` (states below): holds the object lists, freezes the player and flashes the palette. |
| `boss_defeat_spawn_effect` | $04:AA8F | Every 4 frames spawns a $1928 type 9 effect (parameter $80) at a random offset. |
| `boss_exit_if_beaten` | $04:AADD | If the level is below 9 and bit 6 of the high byte of that level's weapon energy word is set (the boss is beaten), increments `wram_stage_exit` and returns 1. |
| `prng_step_signed_count` | $04:AC35 | In `objects/platform_and_arc.asm`: randomly steps a signed counter (1..2 or $81..$82) and flips the sign at 3. |
| `item_table_collect_pickups` | $04:AC6D | Writes the slot address of every item of type 1, 2, 4, 5 or $0B to a word list at $7E:0000; Y ends as twice the count. `player_shot_boomerang_cutter_grab_item` uses it ([weapons.md](weapons.md)). |
| `object_face_player` | $04:ACA5 | Sets attribute bit 6 when the player is to the right. |
| `object_solve_arc_speed` | $04:ACBE | In `objects/platform_and_arc.asm`: binary searches `data_06BBD7` with `arc_solver_lookup_velocity` ($04:ADF5), `arc_solver_flight_time` ($04:AD75) and `arc_solver_test_x_reach` ($04:AD54) to work out the starting X and Y speed of a parabolic arc. |

Enemy item drops, the targets of `jtbl_04A39C` in `objects/helpers_bank_04.asm`:

| Routine | Address | Drop |
| --- | --- | --- |
| `enemy_drop_weapon_energy_large` | $04:A3AC | Weapon energy (item type 1), parameter 0. |
| `enemy_drop_weapon_energy_small` | $04:A3B0 | Weapon energy, parameter 1. |
| `enemy_drop_health_energy_large` | $04:A3B5 | Item type 2, parameter 0. |
| `enemy_drop_health_energy_small` | $04:A3B9 | Item type 2, parameter 2. |
| `enemy_drop_extra_life_jump` | $04:A3BE | Jumps to `enemy_drop_extra_life` ($04:A3FC): item type 4. |
| `enemy_drop_sub_tank_jump` | $04:A3C1 | Item type 5. |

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
| `item_collapsing_road` | $02:E727 | Item type 9's handler: jumps on the state through its table. |
| `item_collapsing_road_test_player_landed` | $02:E9ED | Item type 9: when the player overlaps it, stands on ground (terrain bit 2), is above it (the overlap result in `wram_scratch+2` is negative) and within $10 in X, stops it, sets X accel $30 and +$2F = $1E, and plays sound $22. |
| `item_collapsing_road_spawn_effect_crumble_dust` | $02:EA2E | Item type 9: spawns a $1928 type $22 (parameter 2) at its position, with the attributes from $06:DA4A + Y. |
| `item_collapsing_road_spawn_fragments` | $02:EA5C | Item type 9: spawns 8 objects of $1928 type $23. |
| `effect_water_bubble_tile_above` | $02:EEE0 | $1928 type $17: reads the collision tile at (X, Y - $12). |
| `enemy_thunder_slimer` | $04:AE47 | Enemy type 3's handler (stub `enemy_thunder_slimer_stub`); jumps on its state through three entries. |
| `enemy_thunder_slimer_build_hdma_table` | $04:B483 | Enemy type 3: builds an HDMA table at $7F:D000. |
| `enemy_thunder_slimer_aim_x_speed` | $04:B5A9 | Enemy type 3: sets the X speed toward the player, at most $500. |
| `enemy_thunder_slimer_random_16` | $04:B5DA | Enemy type 3: `prng_next` AND $F. |
| `enemy_thunder_slimer_set_child_state` | $04:B5E1 | Enemy type 3: writes a value to +$10 of the child slot in +$31 and clears the child's sub-state. |
| `enemy_thunder_slimer_spawn_debris` | $04:B79B | Enemy type 3: spawns its debris objects. |
| `trigger_scrap_robo_spawner` helpers | bank $03 | `trigger_scrap_robo_spawner_state_init` ($03:FEAC), `trigger_scrap_robo_spawner_state_spawn` ($03:FEB9), `trigger_scrap_robo_spawner_test_player_near` ($03:FF36). |
| `trigger_darkness` helpers | bank $07 | `trigger_darkness_clear_child_00` ($07:FE3D), `trigger_darkness_clear_child_04` ($07:FE5F), `trigger_darkness_spawn_child_00` ($07:FE83), `trigger_darkness_spawn_child_04` ($07:FEAC). |

## Bank $01 handlers and helpers

A handler is named by its list and what it is (`item_weapon_energy`, `boss_chill_penguin`, `player_shot_buster`, `effect_planty_fragment`). The player and its shots are in [player.md](player.md) and [weapons.md](weapons.md).

| Routine | Address | What it does |
| --- | --- | --- |
| `item_weapon_energy` | $01:DEB7 | Weapon energy: falls (gravity $37), blinks and goes away when its +$26 timer runs out (unless parameter bit 7 is set), and on touch fills weapon energy, 8 units for parameter 0 and 2 otherwise ([weapons.md](weapons.md)). |
| `item_extra_life` | $01:E33A | An extra life: adds one to `wram_lives` (at most 9) with sound $28. |
| `item_sub_tank` | $01:E4BB | A sub tank: deletes itself when its bit (the parameter) is already set in `wram_upgrade_flags`; on touch marks the first empty `wram_sub_tanks` entry with $80 and sets the bit. |
| `item_heart_tank` | $01:E992 | A heart tank: deletes itself when its bit is set in `wram_heart_tank_flags`; on touch sets the bit and raises `wram_max_health` (at most $20) and the health one at a time with sound $0C. |
| `item_scripted_door` | $01:EBB8 | Item type $15; jumps on its state and draws blocks with `item_write_blocks_2x3`. What it is was not worked out. |
| `item_collide_terrain` | $01:E109 | `object_collide_terrain` unless +$28 is set, with +$30 cleared for the call. Items 1, 2, 4, 5 and $0B use it. |
| `weapon_energy_refill_owned` | $01:E11A | Adds the units in +$27 to the owned weapons in slot order, each up to $1C00, with sound $0D ([weapons.md](weapons.md)). |
| `item_write_blocks_2x3` | $01:E8DB | Writes six blocks (two columns of three, 16 pixels apart) at the X held in +$1A and Y - 16, Y and Y + 16, from the 12-byte record at $06:D913 + 12 × (parameter AND $7F), redrawing each (`block_map_write_long`, `bg1_draw_block_long`). |
| `item_write_level_blocks_2x3` | $01:E83C | The same shape with three block words from $06:D8CB + 6 × `wram_level_id`, each used for both columns. |
| `boss_chill_penguin` | $01:B516 | Enemy type 2, a boss (its first state calls `boss_exit_if_beaten`). |
| `chill_penguin_pick_next_action` | $01:C019 | Picks the next sub-state at random from $06:C45B (row = sub-state × 8, column = `prng_next` AND $F). |
| `chill_penguin_fire_on_frame` | $01:BF16 | When the frame byte has bit 7 set (it clears it) and bit 7 of the animation flags is set, spawns enemy shot type $1A (parameter 0) $1A pixels in front and 2 pixels up. |
| `chill_penguin_spawn_shot` | $01:BF5C | Spawns enemy shot type $1A (parameter 1) at the X offset in scratch $00, 16 pixels up. |
| `enemy_flammingle` | $01:C034 | Enemy type 4; jumps on its state. `enemy_flammingle_spawn_flammingle_shot` ($01:C20A) starts enemy shot type 3 16 pixels in front and 16 up. |
| `enemy_planty_test_player_near` | $01:C411 | Swaps in hitbox $C5E7, tests it against the player and returns 1 on overlap. |
| `enemy_planty_spawn_fragments` | $01:C3CB | Spawns three $1928 type 1 objects with offsets and speeds from $06:C5EF. |
| `boss_launch_octopus` | $01:C433 | Enemy type 7, a boss (calls `boss_exit_if_beaten`); it also uses `player_set_sub_state_16` and `player_set_sub_state_8`. |
| `launch_octopus_anim_start` | $01:CA45 | Starts the animation from $06:C61B + A (+5 when +$36 is set). |
| `enemy_rt_55j_carry_player` | $01:CF84 | Puts the player at the object's position plus an offset from $06:C70F/$06:C717 picked by the animation flags (mirrored by attribute bit 6). |
| `enemy_axe_max_spawn_shot` | $01:D200 | Spawns enemy shot type 8 at scratch $00/$02 with scratch $04 in +$0C, its +$3A = this object's +$35 - $10 and +$37 cleared; returns the slot or 0. |
| `enemy_axe_max_update_shot_links` | $01:D23A | Checks the two shot links +$37 and +$39: a gone shot's link is cleared, and when +$37 is gone and +$39 is not, +$39 moves to +$37 and that shot goes to state 8. |
| `enemy_shot_axe_max_log_delete` | $01:B35D | When +$3D is set, clears the link to itself in its parent's (+$37) +$37 or +$39; then `object_delete_clear_2c`. |
| `enemy_road_attacker_check_defeated` | $01:DB4A | When the health (+$27) is 0: sound $23, `enemy_road_attacker_spawn_pieces`, next state. |
| `enemy_road_attacker_spawn_pieces` | $01:DB66 | By state (2, 4 or 6), spawns six $1928 type $0F pieces with parameters from $06:C8F5, $06:C8FB or the next table, then `object_spawn_effect_here`. |
| `enemy_road_attacker_test_facing_player` | $01:DB02 | Non-zero when attribute bit 6 does not point at the player. |
| `enemy_road_attacker_accelerate` | $01:DB15 | Accelerates the way it faces, up to ±$200 (clearing the gravity at the cap). |
| `enemy_road_attacker_check_wall_ahead` | $01:DC05 | Probes ahead for tiles of $34 or above (walls) and for empty tiles; a wall or a gap ahead sends it to sub-state 6 with +$3A = $3C. |
| `enemy_road_attacker_follow_path_down` | $01:DA96 | A state: takes the parent's (+$0C) X, and its Y plus the next of 68 words at $05:81F6 minus $14 ([bank_05.md](bank_05.md)); after the last word, state $0E and animation 7. |
| `enemy_road_attacker_follow_path_across` | $01:DAC8 | A state: the same along X with the 34 words at $05:827E ([bank_05.md](bank_05.md)). |
| `enemy_shot_chain_ball` | $01:A7A3 | Enemy shots 0 and 1: aim from a sine table angle, fly with `object_apply_accel_by_quadrant`, and stop when the parent in +$33 has no health. `enemy_shot_chain_ball_spawn_chain` ($01:A979) spawns five $1928 type 5 links 4 pixels in front, keeps their slots in +$29-+$31 and deletes them all again when one is missing. |
| `object_apply_accel_by_quadrant` | $01:AB0D | Calls one of the four `object_apply_accel_*` helpers by +$0B (0, 2, 4, 6). |
| `object_place_at_midpoint` | $01:AAF6 | Puts the object at Y halfway (X and Y) between the object at X and the point in $10/$12. |
| `enemy_shot_flammingle`, `enemy_shot_iworm` | $01:AB2E, $01:AC06 | Enemy shot types 3 and 5; jump on their state. |
| `object_spawn_debris_burst` | $01:BF99 | Spawns four $1928 type 8 pieces with parameters 4 down to 1, each ±8 pixels in X and ±4 in Y from the object. Seven callers. |
| `effect_planty_fragment`, `effect_hoganmer_shield_piece`, `effect_chain_ball_link`, `effect_grappling_arm_link` | $01:EE2B, $01:EF1A, $01:EF7B, $01:F1EB | $1928-list handlers; each jumps on its state. Type 1 is the fragment `enemy_planty_spawn_fragments` spawns. |
| `effect_splash_tile_above` | $01:F1AA | For $1928 type $0C (the splash and bubbles of [player.md](player.md)): the collision byte of the block at (X, Y - $1F2D - 3) ([stage_banks.md](stage_banks.md)). |
| `effect_cruiziler_ship_apply_tile_patches` | $01:F69B | Runs `tile_patch_apply` for four patch numbers from X up. |
| `trigger_camera_region` | $01:F6AB | The camera region object; `trigger_camera_region_load_region` ($01:F6B8) is its first state ([bank_06.md](bank_06.md), "Camera regions"). Each frame `trigger_camera_region_delete_if_region_off_screen` ($01:F722) deletes it when the region rectangle its +$04 points at no longer overlaps the camera view widened by $40 on each side. |
| `trigger_line_crossing_compare_player_byte` | $01:F97A | Compares the player byte at the offset from $06:E45B + parameter with the object's byte at the same offset. |
| `shot_effect_trail` | $01:A16D | The $0C98-list type 0 handler (stub `shot_effect_trail_stub`, $00:F769). Its first state starts the animation from $06:BDCF + parameter and sets the bank byte +$1C to $7F. Each frame after that it reads a word through `[+$1A],Y`, where Y is the parent's (+$0C) +$3A minus the byte at $06:BDD3 + parameter: a negative word deletes it, otherwise bits 0-12 are its X and bit 14 picks sprite list 2. What it shows was not worked out. |
| `trigger_unused_camera` | $01:FE96 | See "Broken calls in $1D08 type $0A" below. |

## State routines

The states, sub-states and small helpers of the item, $0C98, $1928, $1D08 and ride armor handlers, by type and in address order. The bank $01 ones are in `objects/items_bank_01.asm`, `objects/obj_1928_bank_01.asm` and `objects/obj_1d08_bank_01.asm`.

### Items

| Type | Bank | Routines |
| --- | --- | --- |
| $01 | $01 | `item_weapon_energy_state_init` ($01:DEC3), `item_weapon_energy_state_wait_pickup` ($01:DF00), `item_weapon_energy_sub_pop_init` ($01:DF21), `item_weapon_energy_sub_fall` ($01:DF80), `item_weapon_energy_sub_grounded` ($01:DFE0), `item_weapon_energy_state_collect` ($01:E037), `item_weapon_energy_collect_init` ($01:E042), `item_weapon_energy_collect_refill_step` ($01:E096), `item_weapon_energy_collect_unfreeze` ($01:E0E2), `item_weapon_energy_state_delete` ($01:E104) |
| $02 | $02 | `item_health_energy_state_init` ($02:E34E), `item_health_energy_state_wait_pickup` ($02:E38B), `item_health_energy_sub_pop_init` ($02:E3AC), `item_health_energy_sub_fall` ($02:E407), `item_health_energy_sub_grounded` ($02:E46E), `item_health_energy_state_collect_dispatch` ($02:E4D5), `item_health_energy_collect_init` ($02:E4E2), `item_health_energy_collect_refill_step` ($02:E56D), `item_health_energy_collect_unfreeze` ($02:E5A2), `item_health_energy_collect_play_sound` ($02:E5C4), `item_health_energy_state_delete` ($02:E5D1) |
| $03 | $01 | `item_hoganmer_shield_state_init` ($01:E184), `item_hoganmer_shield_state_follow` ($01:E1AE), `item_hoganmer_shield_sub_hit_test_a` ($01:E1E4), `item_hoganmer_shield_sub_sync_init` ($01:E228), `item_hoganmer_shield_state_idle` ($01:E249), `item_hoganmer_shield_sub_hit_test_b` ($01:E24A), `item_hoganmer_shield_sub_start_anim` ($01:E288), `item_hoganmer_shield_sub_sync_pos` ($01:E299), `item_hoganmer_shield_state_active` ($01:E2AA), `item_hoganmer_shield_sub_anim_3_or_8` ($01:E2B7), `item_hoganmer_shield_sub_anim_wait` ($01:E2C8), `item_hoganmer_shield_sub_check_parent_36` ($01:E2D5), `item_hoganmer_shield_sub_anim_loop` ($01:E2EB), `item_hoganmer_shield_state_break` ($01:E2F0) |
| $04 | $01 | `item_extra_life_state_init` ($01:E346), `item_extra_life_state_wait_pickup` ($01:E377), `item_extra_life_sub_pop_init` ($01:E396), `item_extra_life_sub_fall` ($01:E3EF), `item_extra_life_sub_grounded` ($01:E449), `item_extra_life_state_delete` ($01:E49A) |
| $05 | $01 | `item_sub_tank_state_init` ($01:E4C7), `item_sub_tank_state_wait_pickup` ($01:E512), `item_sub_tank_sub_fall_init` ($01:E52A), `item_sub_tank_sub_fall` ($01:E580), `item_sub_tank_sub_grounded` ($01:E5E0), `item_sub_tank_state_collected` ($01:E638), `item_sub_tank_collected_grant` ($01:E643), `item_sub_tank_collected_wait` ($01:E695), `item_sub_tank_collected_unfreeze` ($01:E69E), `item_sub_tank_collected_delete` ($01:E6BD) |
| $07 | $01 | `item_boss_door_state_init` ($01:E6DF), `item_boss_door_state_wait_player` ($01:E70D), `item_boss_door_state_open` ($01:E777), `item_boss_door_state_walk_through` ($01:E7BE), `item_boss_door_state_close` ($01:E804) |
| $08 | $02 | `item_falling_road_state_init` ($02:E5E1), `item_falling_road_state_wait` ($02:E62A), `item_falling_road_state_fall` ($02:E66B) |
| $09 | $02 | `item_collapsing_road_state_init` ($02:E73E), `item_collapsing_road_state_fall_trigger` ($02:E777), `item_collapsing_road_state_platform_fall` ($02:E79A), `item_collapsing_road_state_probe_walls` ($02:E7C2), `item_collapsing_road_state_move_a` ($02:E86B), `item_collapsing_road_state_move_b` ($02:E8EB) |
| $0A | $02 | `item_anglerge_lure_state_init` ($02:EACF), `item_anglerge_lure_state_follow` ($02:EAFE), `item_anglerge_lure_state_fall` ($02:EB8A) |
| $0B | $01 | `item_heart_tank_state_init` ($01:E99D), `item_heart_tank_state_wait_pickup` ($01:E9E1), `item_heart_tank_sub_fall_init` ($01:E9F8), `item_heart_tank_sub_fall` ($01:EA4D), `item_heart_tank_sub_grounded` ($01:EA9A), `item_heart_tank_state_collected` ($01:EAD6), `item_heart_tank_collected_init` ($01:EAE3), `item_heart_tank_collected_wait` ($01:EB2D), `item_heart_tank_collected_grow_max` ($01:EB3A), `item_heart_tank_collected_finish` ($01:EB72), `item_heart_tank_collected_delete` ($01:EB92) |
| $0C | $02 | `item_cruiziler_ship_background_state_init` ($02:EBD3), `item_cruiziler_ship_background_state_active` ($02:EBFB), `item_cruiziler_ship_background_sub_slide_dispatch` ($02:EC0C), `item_cruiziler_ship_background_slide_setup` ($02:EC1D), `item_cruiziler_ship_background_slide_start` ($02:EC3B), `item_cruiziler_ship_background_slide_wait_1` ($02:EC4C), `item_cruiziler_ship_background_slide_wait_2` ($02:EC67), `item_cruiziler_ship_background_slide_stop` ($02:EC7E), `item_cruiziler_ship_background_slide_reset` ($02:EC8E), `item_cruiziler_ship_background_sub_hide_a` ($02:ECD4), `item_cruiziler_ship_background_sub_nop` ($02:ECFA), `item_cruiziler_ship_background_sub_hide_b` ($02:ECFB), `item_cruiziler_ship_background_state_delete` ($02:ED22) |
| $0D | $03 | `item_falling_rock_spawner_state_init` ($03:EF6D), `item_falling_rock_spawner_state_cycle` ($03:EFAE) |
| $0E | $03 | `item_track_platform_state_init` ($03:F009), `item_track_platform_state_rect_dispatch` ($03:F050), `item_track_platform_rect_up` ($03:F05F), `item_track_platform_rect_right` ($03:F066), `item_track_platform_rect_down` ($03:F06D), `item_track_platform_rect_left` ($03:F074), `item_track_platform_state_poly_dispatch` ($03:F098), `item_track_platform_poly_up` ($03:F0A9), `item_track_platform_poly_up_right` ($03:F0BD), `item_track_platform_poly_right` ($03:F0D6), `item_track_platform_poly_down` ($03:F0EA), `item_track_platform_poly_left` ($03:F0FE) |
| $0F | $03 | `item_flamer_platform_state_init` ($03:F1AA), `item_flamer_platform_state_rise` ($03:F1FF), `item_flamer_platform_state_lower` ($03:F22D), `item_flamer_platform_state_pause` ($03:F25B), `item_flamer_platform_state_reset_cycle` ($03:F276) |
| $10 | $07 | `item_drop_platform_state_init` ($07:EEB1), `item_drop_platform_state_wait_trigger` ($07:EEE3), `item_drop_platform_state_fall` ($07:EF09) |
| $12 | $07 | `item_blizzard_machine_state_init` ($07:EFA5), `item_blizzard_machine_state_descend` ($07:EFE4), `item_blizzard_machine_state_idle` ($07:EFF6), `item_blizzard_machine_state_flash` ($07:F030), `item_blizzard_machine_state_ascend` ($07:F069), `item_blizzard_machine_fill_bg3_map` ($07:F083) |
| $13 | $03 | `item_side_platform_state_move` ($03:F2C9), `item_side_platform_state_pause` ($03:F330) |
| $14 | $03 | `item_square_track_platform_state_init` ($03:F369), `item_square_track_platform_state_move_dispatch` ($03:F3AC), `item_square_track_platform_move_up` ($03:F3BB), `item_square_track_platform_move_horiz_a` ($03:F3BF), `item_square_track_platform_move_down` ($03:F3CE), `item_square_track_platform_move_horiz_b` ($03:F3D2) |
| $15 | $01 | `item_scripted_door_state_init` ($01:EBCB), `item_scripted_door_wait_flag_1f3f` ($01:EBF8), `item_scripted_door_state_anim_sound` ($01:EC05), `item_scripted_door_state_wait_timer` ($01:EC27), `item_scripted_door_state_finish_anim` ($01:EC3D) |
| $16 | $01 | `item_storm_eagle_door_state_init` ($01:EC6A), `item_storm_eagle_door_state_wait_player` ($01:EC98), `item_storm_eagle_door_state_open` ($01:ED19), `item_storm_eagle_door_state_walk_through` ($01:ED54), `item_storm_eagle_door_state_close` ($01:ED8A) |

### $0C98 list

| Type | Bank | Routines |
| --- | --- | --- |
| $02 | $07 | `shot_effect_ice_spark_state_init` ($07:8241), `shot_effect_ice_spark_state_timer` ($07:82A9), `shot_effect_ice_spark_state_fall` ($07:82B8) |
| $03 | $07 | `shot_effect_boomerang_afterimage_state_init` ($07:82DB), `shot_effect_boomerang_afterimage_state_follow` ($07:82F3) |

### $1928 list

| Type | Bank | Routines |
| --- | --- | --- |
| $01 | $01 | `effect_planty_fragment_state_init` ($01:EE37), `effect_planty_fragment_state_active` ($01:EE58), `effect_planty_fragment_state_delete` ($01:EE92) |
| $04 | $01 | `effect_hoganmer_shield_piece_state_init` ($01:EF26), `effect_hoganmer_shield_piece_state_fall` ($01:EF5F), `effect_hoganmer_shield_piece_state_delete` ($01:EF76) |
| $05 | $01 | `effect_chain_ball_link_state_init` ($01:EF87), `effect_chain_ball_link_sync_parent_attr` ($01:EF9C), `effect_chain_ball_link_state_active` ($01:EFAC), `effect_chain_ball_link_sub_init` ($01:EFB7), `effect_chain_ball_link_sub_fall` ($01:EFE9), `effect_chain_ball_link_state_delete` ($01:EFFC) |
| $08 | $01 | `effect_ice_state_init` ($01:BE32), `effect_ice_state_follow_player` ($01:BE9D) |
| $0D | $01 | `effect_grappling_arm_link_state_init` ($01:F1FC), `effect_grappling_arm_link_state_follow` ($01:F219), `effect_grappling_arm_link_state_fall` ($01:F2B9) |
| $0E | $01 | `effect_death_orb_state_init` ($01:F2EC), `effect_death_orb_state_orbit` ($01:F331) |
| $10 | $02 | `effect_dust_state_wait_delete` ($02:EDE6), `effect_dust_state_hold_last` ($02:EE00), `effect_dust_state_loop` ($02:EE0C), `effect_dust_state_hold_wide` ($02:EE14) |
| $13 | $02 | `effect_unused_piece_state_init` ($02:EE29), `effect_unused_piece_state_active` ($02:EE51) |
| $16 | $01 | `effect_cruiziler_ship_sub_start_cycle` ($01:F4EB), `effect_cruiziler_ship_sub_patch_10` ($01:F53B), `effect_cruiziler_ship_sub_end_cycle` ($01:F553) |
| $17 | $02 | `effect_water_bubble_state_init` ($02:EE74), `effect_water_bubble_state_follow_parent` ($02:EEA9), `effect_water_bubble_state_rise_water` ($02:EEC0) |
| $1B | $02 | `effect_weaving_bubble_state_init` ($02:F19D), `effect_weaving_bubble_state_active` ($02:F1D7), `effect_weaving_bubble_sub_arc_init` ($02:F24D), `effect_weaving_bubble_sub_arc_move` ($02:F279), `effect_weaving_bubble_sub_burst_init` ($02:F296), `effect_weaving_bubble_sub_burst_move` ($02:F2C4), `effect_weaving_bubble_state_delete` ($02:F2DF) |
| $1C | $02 | `effect_anglerge_falling_part_state_init` ($02:F365), `effect_anglerge_falling_part_state_follow` ($02:F37D), `effect_anglerge_falling_part_state_offscreen` ($02:F3BB) |
| $1E | $02 | `effect_anglerge_lit_part_state_init` ($02:F3DB), `effect_anglerge_lit_part_state_follow` ($02:F3F3), `effect_anglerge_lit_part_state_delete` ($02:F461) |
| $1F | $02 | `effect_bee_blader_rotor_state_init` ($02:F486), `effect_bee_blader_rotor_state_follow` ($02:F4A0), `effect_bee_blader_rotor_state_rise` ($02:F4D2) |
| $20 | $02 | `effect_water_drop_state_init` ($02:F4F2), `effect_water_drop_state_fall` ($02:F536), `effect_water_drop_state_delete` ($02:F550) |
| $26 | $02 | `effect_cruiziler_core_state_init` ($02:F770), `effect_cruiziler_core_state_follow` ($02:F788), `effect_cruiziler_core_state_delete` ($02:F7C4) |
| $29 | $03 | `effect_storm_eagle_debris_state_init` ($03:F4A6), `effect_storm_eagle_debris_state_anim` ($03:F4FA) |
| $2A | $03 | `effect_dialogue_window_sub_open` ($03:F5C5), `effect_dialogue_window_sub_wait` ($03:F5F1), `effect_dialogue_window_sub_close` ($03:F5FB), `effect_dialogue_window_sub_restore_palettes` ($03:F66A) |
| $2D | $03 | `effect_death_rogumer_smoke_sub_descend` ($03:FA7C), `effect_death_rogumer_smoke_sub_open_anim` ($03:FA89), `effect_death_rogumer_smoke_sub_wait` ($03:FA9A), `effect_death_rogumer_smoke_sub_close_anim` ($03:FAA9), `effect_death_rogumer_smoke_sub_ascend` ($03:FAC2) |
| $2E | $07 | `effect_light_window_state_init` ($07:F148), `effect_light_window_state_setup_layers` ($07:F1C4), `effect_light_window_state_active` ($07:F1DD), `effect_light_window_state_delete` ($07:F1FA), `effect_light_window_beam_tier_1` ($07:F234), `effect_light_window_beam_tier_2` ($07:F239), `effect_light_window_beam_tier_3` ($07:F23E), `effect_light_window_beam_close_parent` ($07:F243), `effect_light_window_build_window_hdma` ($07:F24F), `effect_light_window_find_player_band` ($07:F35A) |
| $2F | $03 | `effect_background_wave_clear_7fd084` ($03:FB47), `effect_background_wave_copy_wave_pos` ($03:FB5B), `effect_background_wave_build_hdma_table` ($03:FBF3), `effect_background_wave_advance_script` ($03:FC2F), `effect_background_wave_wave_mode_pos` ($03:FC63), `effect_background_wave_wave_mode_neg` ($03:FC69), `effect_background_wave_wave_mode_flat` ($03:FC7F), `effect_background_wave_update_bg2_scroll` ($03:FC87), `effect_background_wave_check_quake_trigger` ($03:FCD3), `effect_background_wave_quake_dispatch` ($03:FD01), `effect_background_wave_quake_accel_up` ($03:FD10), `effect_background_wave_quake_nop` ($03:FD46), `effect_background_wave_quake_accel_down` ($03:FD47), `effect_background_wave_check_flag_1f42` ($03:FD58), `effect_background_wave_tick_quake_sound` ($03:FD62) |
| $32 | $02 | `effect_thunder_slimer_overlay_state_init` ($02:F954), `effect_thunder_slimer_overlay_state_active` ($02:F966), `effect_thunder_slimer_overlay_sub_start_anim` ($02:F9B0), `effect_thunder_slimer_overlay_sub_step_anim` ($02:F9BA), `effect_thunder_slimer_overlay_state_wait_parent` ($02:F9BF) |
| $36 | $07 | `effect_fire_plume_base_state_active` ($07:F463) |
| $37 | $02 | `effect_capsule_spark_state_init` ($02:FA7C), `effect_capsule_spark_state_active` ($02:FA98), `effect_capsule_spark_sub_launch` ($02:FAA5), `effect_capsule_spark_sub_fall` ($02:FADA), `effect_capsule_spark_state_delete` ($02:FAED) |
| $38 | $07 | `effect_smoke_emitter_state_emit` ($07:F4C7), `effect_smoke_emitter_state_follow_parent` ($07:F4F8), `effect_smoke_emitter_spawn_spark` ($07:F519) |
| $3A | $07 | `effect_screen_darkness_state_init` ($07:F61C), `effect_screen_darkness_state_check_zone` ($07:F69D), `effect_screen_darkness_state_fade_in` ($07:F6C9), `effect_screen_darkness_state_fade_out` ($07:F702), `effect_screen_darkness_state_hold` ($07:F73D), `effect_screen_darkness_state_clear_tint` ($07:F785) |
| $3C | $02 | `effect_bospider_door_state_init` ($02:E2B3), `effect_bospider_door_state_open` ($02:E2C2), `effect_bospider_door_state_wait_boss` ($02:E2F7), `effect_bospider_door_state_close` ($02:E32E) |
| $3E | $08 | `effect_sigma_cloak_state_init` ($08:EB56), `effect_sigma_cloak_state_wait` ($08:EB6D), `effect_sigma_cloak_state_anim_step` ($08:EB7F) |
| $3F | $08 | `effect_vile_hold_ring_state_init` ($08:E388), `effect_vile_hold_ring_state_follow` ($08:E3A6) |
| $41 | $08 | `effect_zero_scene_actor_state_init` ($08:E411), `effect_zero_scene_actor_state_start_anim` ($08:E44A), `effect_zero_scene_actor_state_fall` ($08:E46A), `effect_zero_scene_actor_state_land` ($08:E49A), `effect_zero_scene_actor_state_wait` ($08:E4BA), `effect_zero_scene_actor_state_prep_move` ($08:E4F1), `effect_zero_scene_actor_state_anim` ($08:E51A), `effect_zero_scene_actor_state_slide_x` ($08:E539) |
| $42 | $08 | `effect_zero_scene_prop_state_init` ($08:D864), `effect_zero_scene_prop_state_anim` ($08:D886), `effect_zero_scene_prop_state_track` ($08:D896) |
| $43 | $08 | `effect_wolf_sigma_part_state_init` ($08:CF66), `effect_wolf_sigma_part_state_wait` ($08:CFEE), `effect_wolf_sigma_part_state_move_y` ($08:CFFF), `effect_wolf_sigma_part_state_anim_1` ($08:D012), `effect_wolf_sigma_part_state_anim_2` ($08:D025), `effect_wolf_sigma_part_state_step_1` ($08:D06F), `effect_wolf_sigma_part_state_step_2` ($08:D085), `effect_wolf_sigma_part_state_loop` ($08:D099) |
| $44 | $03 | `effect_ending_window_sub_open` ($03:F7E3), `effect_ending_window_sub_wait_scroll` ($03:F81D), `effect_ending_window_sub_close_to_text` ($03:F839), `effect_ending_window_sub_wait_text` ($03:F856), `effect_ending_window_sub_finish_ending` ($03:F868) |
| $45 | $08 | `effect_credits_boss_state_init` ($08:EAA4), `effect_credits_boss_state_update` ($08:EB29) |

### $1D08 list

| Type | Bank | Routines |
| --- | --- | --- |
| $00 | $01 | `trigger_camera_region_state_active` ($01:F6DC) |
| $02 | $07 | `trigger_boss_gate_blocks_state_init` ($07:F7A4), `trigger_boss_gate_blocks_state_patch_1` ($07:F7F1), `trigger_boss_gate_blocks_state_patch_2` ($07:F829), `trigger_boss_gate_blocks_state_patch_3` ($07:F861) |
| $03 | $01 | `trigger_background_section_sub_dispatch` ($01:F8B1), `trigger_background_section_sub_slide_400` ($01:F8BC), `trigger_background_section_sub_idle` ($01:F8D4), `trigger_background_section_sub_slide_500` ($01:F8D5), `trigger_background_section_wait_bg2_slide` ($01:F8ED), `trigger_background_section_set_bg2_parallax_x` ($01:F8FB) |
| $04 | $01 | `trigger_line_crossing_state_init` ($01:F944), `trigger_line_crossing_state_active` ($01:F951), `trigger_line_crossing_sub_wait_trigger` ($01:F95A), `trigger_line_crossing_trigger_param` ($01:F96B), `trigger_line_crossing_param_nop` ($01:F9B6), `trigger_line_crossing_param_set_camera_0100` ($01:F9B7), `trigger_line_crossing_param_color_math_4b` ($01:FA76), `trigger_line_crossing_param_reset_layers` ($01:FA8D), `trigger_line_crossing_param_clear_item_track_platform` ($01:FA9E), `trigger_line_crossing_param_check_item_track_platform` ($01:FAC5), `trigger_line_crossing_param_check_item_flamer_platform` ($01:FB07), `trigger_line_crossing_param_clear_item_flamer_platform` ($01:FB43), `trigger_line_crossing_param_check_item_side_platform` ($01:FB6A), `trigger_line_crossing_param_clear_item_side_platform` ($01:FBA8), `trigger_line_crossing_param_check_item_square_track_platform` ($01:FBCF), `trigger_line_crossing_param_clear_item_square_track_platform` ($01:FC0D), `trigger_line_crossing_param_color_math_7f` ($01:FC34), `trigger_line_crossing_param_clear_color_math` ($01:FC4B) |
| $08 | $07 | `trigger_empty_state_init` ($07:F8F4), `trigger_empty_state_active` ($07:F991), `trigger_empty_test_camera_range` ($07:FA9A), `trigger_empty_init_hdma_table` ($07:FAD6) |
| $0A | $01 | `trigger_unused_camera_state_done` ($01:FF21) |
| $0D | $08 | `trigger_background_slide_state_init` ($08:EC28), `trigger_background_slide_state_slide_dispatch` ($08:EC38), `trigger_background_slide_slide_start` ($08:EC43), `trigger_background_slide_state_nop` ($08:EC60), `trigger_background_slide_slide_step` ($08:EC61), `trigger_background_slide_slide_finish` ($08:EC79), `trigger_background_slide_check_player_y` ($08:EC8C) |
| $0F | $02 | `trigger_sea_attacker_spawner_state_init` ($02:FB8C), `trigger_sea_attacker_spawner_state_wait_player` ($02:FBA7), `trigger_sea_attacker_spawner_state_delay` ($02:FBF4), `trigger_sea_attacker_spawner_state_spawn` ($02:FBFD) |
| $15 | $03 | `trigger_stage_graphics_switch_state_init` ($03:FD95), `trigger_stage_graphics_switch_state_active` ($03:FDA2), `trigger_stage_graphics_switch_sub_wait_cross_in` ($03:FDAB), `trigger_stage_graphics_switch_sub_wait_cross_out` ($03:FDC0), `trigger_stage_graphics_switch_load_gfx_hi` ($03:FE05), `trigger_stage_graphics_switch_load_gfx_lo` ($03:FE0C), `trigger_stage_graphics_switch_load_vram_hi` ($03:FE1A), `trigger_stage_graphics_switch_load_vram_lo` ($03:FE21), `trigger_stage_graphics_switch_load_pal_hi` ($03:FE2F), `trigger_stage_graphics_switch_load_pal_lo` ($03:FE36) |
| $1D | $07 | `trigger_rt_55j_arena_state_wait_player` ($07:FB55), `trigger_rt_55j_arena_state_wait_camera` ($07:FB91), `trigger_rt_55j_arena_state_spawn_item` ($07:FBAE), `trigger_rt_55j_arena_state_wait_item` ($07:FC08), `trigger_rt_55j_arena_state_spawn_capsule` ($07:FC1E), `trigger_rt_55j_arena_state_wait_upgrade` ($07:FC44), `trigger_rt_55j_arena_state_break_wall` ($07:FC64), `trigger_rt_55j_arena_spawn_wall_debris` ($07:FC92), `trigger_rt_55j_arena_state_unlock_camera` ($07:FCC2) |
| $1F | $07 | `trigger_travelling_spark_spawner_state_init` ($07:FCFC), `trigger_travelling_spark_spawner_state_spawn` ($07:FD05) |
| $20 | $07 | `trigger_storm_eagle_start_state_init` ($07:FD5A), `trigger_storm_eagle_start_state_wait_player` ($07:FD6C), `trigger_storm_eagle_start_state_spawn_boss` ($07:FDA7) |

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

The handler for $1D08-list type $0A (`trigger_unused_camera`, $01:FE96, stub $00:F612) has three steps:

1. `trigger_unused_camera_wait_player`: waits until the player's X reaches $0F00.
2. `trigger_unused_camera_lock_camera` ($01:FEBB): sets the camera limits to $0F00/$0400, holds five object lists and calls $01:9F8A, $01:A18C, $01:A274 and $01:A290.
3. `trigger_unused_camera_release` ($01:FEF6): waits for the camera to get there, calls $01:9FB2 and lets the lists go.

The call targets look like stale addresses (the bank $04 routines at the same offsets are `player_freeze`, `enemy_table_clear`, `item_table_clear`, `enemy_shot_table_clear` and `player_unfreeze`), so either the type is never spawned or it crashes:

- $01:A274 and $01:A290 land inside other instructions (the first on the operand of `LDA #$FA00` in `player_shot_buster_move`, $01:A269). They are the two raw jumps `check_build` reports, and the trace stops at both.
- $01:9F8A lands in the middle of a 16-bit routine, where 8-bit widths would read `LDA #$0030` with the wrong length. This conflict is the only one that changes an instruction's length; the 16-bit reading is the one kept.
- $01:9F8A and $01:9FB2 are inside the shared tail of `player_spawn_block_debris_side` and `player_spawn_block_debris_above`, and $01:A18C is inside `shot_effect_trail` ($01:A16D). None of them is a routine entry, so they stay unnamed.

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
| `item_weapon_energy_stub` | $F34F | `item_weapon_energy` |
| `item_health_energy_stub` | $F354 | `item_health_energy` |
| `item_hoganmer_shield_stub` | $F359 | `item_hoganmer_shield` |
| `item_extra_life_stub` | $F35E | `item_extra_life` |
| `item_sub_tank_stub` | $F363 | `item_sub_tank` |
| `item_boss_door_stub` | $F369 | `item_boss_door` |
| `item_falling_road_stub` | $F36E | `item_falling_road` |
| `item_collapsing_road_stub` | $F373 | `item_collapsing_road` |
| `item_anglerge_lure_stub` | $F378 | `item_anglerge_lure` |
| `item_heart_tank_stub` | $F37D | `item_heart_tank` |
| `item_cruiziler_ship_background_stub` | $F382 | `item_cruiziler_ship_background` |
| `item_falling_rock_spawner_stub` | $F387 | `item_falling_rock_spawner` |
| `item_track_platform_stub` | $F38C | `item_track_platform` |
| `item_flamer_platform_stub` | $F391 | `item_flamer_platform` |
| `item_drop_platform_stub` | $F396 | `item_drop_platform` |
| `item_ceiling_rock_stub` | $F39B | `item_ceiling_rock` |
| `item_blizzard_machine_stub` | $F3A0 | `item_blizzard_machine` |
| `item_side_platform_stub` | $F3A5 | `item_side_platform` |
| `item_square_track_platform_stub` | $F3AA | `item_square_track_platform` |
| `item_scripted_door_stub` | $F3AF | `item_scripted_door` |
| `item_storm_eagle_door_stub` | $F3B4 | `item_storm_eagle_door` |
| `effect_planty_fragment_stub` | $F446 | `effect_planty_fragment` |
| `effect_explosion_stub` | $F44B | `effect_explosion` |
| `effect_falling_particle_stub` | $F450 | `effect_falling_particle` |
| `effect_hoganmer_shield_piece_stub` | $F455 | `effect_hoganmer_shield_piece` |
| `effect_chain_ball_link_stub` | $F45A | `effect_chain_ball_link` |
| `effect_mandrill_ice_piece_stub` | $F45F | `effect_mandrill_ice_piece` |
| `effect_launch_octopus_piece_stub` | $F464 | `effect_launch_octopus_piece` |
| `effect_ice_stub` | $F469 | `effect_ice` |
| `effect_puff_stub` | $F46E | `effect_puff` |
| `effect_unused_screen_center_stub` | $F473 | `effect_unused_screen_center` |
| `effect_player_overlay_stub` | $F478 | `effect_player_overlay` |
| `effect_splash_stub` | $F47D | `effect_splash` |
| `effect_grappling_arm_link_stub` | $F482 | `effect_grappling_arm_link` |
| `effect_death_orb_stub` | $F487 | `effect_death_orb` |
| `effect_road_attacker_piece_stub` | $F48C | `effect_road_attacker_piece` |
| `effect_dust_stub` | $F491 | `effect_dust` |
| `effect_crusher_claw_link_stub` | $F496 | `effect_crusher_claw_link` |
| `effect_crusher_debris_stub` | $F49B | `effect_crusher_debris` |
| `effect_unused_piece_stub` | $F4A0 | `effect_unused_piece` |
| `effect_cruiziler_ship_stub` | $F4A7 | `effect_cruiziler_ship` |
| `effect_water_bubble_stub` | $F4AC | `effect_water_bubble` |
| `effect_water_surface_stub` | $F4B1 | `effect_water_surface` |
| `effect_stage_layer_setup_stub` | $F4B6 | `effect_stage_layer_setup` |
| `effect_utuboros_wreck_stub` | $F4BB | `effect_utuboros_wreck` |
| `effect_weaving_bubble_stub` | $F4C0 | `effect_weaving_bubble` |
| `effect_anglerge_falling_part_stub` | $F4C5 | `effect_anglerge_falling_part` |
| `effect_anglerge_lit_part_stub` | $F4CB | `effect_anglerge_lit_part` |
| `effect_bee_blader_rotor_stub` | $F4D0 | `effect_bee_blader_rotor` |
| `effect_water_drop_stub` | $F4D5 | `effect_water_drop` |
| `effect_highway_traffic_stub` | $F4DA | `effect_highway_traffic` |
| `effect_crumble_dust_stub` | $F4DF | `effect_crumble_dust` |
| `effect_road_fragment_stub` | $F4E4 | `effect_road_fragment` |
| `effect_falling_road_piece_stub` | $F4E9 | `effect_falling_road_piece` |
| `effect_bee_blader_piece_stub` | $F4EE | `effect_bee_blader_piece` |
| `effect_cruiziler_core_stub` | $F4F3 | `effect_cruiziler_core` |
| `effect_water_wave_stub` | $F4F8 | `effect_water_wave` |
| `effect_scrap_robo_piece_stub` | $F4FD | `effect_scrap_robo_piece` |
| `effect_storm_eagle_debris_stub` | $F502 | `effect_storm_eagle_debris` |
| `effect_dialogue_window_stub` | $F507 | `effect_dialogue_window` |
| `effect_debris_stub` | $F50C | `effect_debris` |
| `effect_armor_spark_stub` | $F511 | `effect_armor_spark` |
| `effect_death_rogumer_smoke_stub` | $F516 | `effect_death_rogumer_smoke` |
| `effect_light_window_stub` | $F51B | `effect_light_window` |
| `effect_background_wave_stub` | $F520 | `effect_background_wave` |
| `effect_small_enemy_piece_stub` | $F525 | `effect_small_enemy_piece` |
| `effect_rising_puff_stub` | $F52A | `effect_rising_puff` |
| `effect_thunder_slimer_overlay_stub` | $F52F | `effect_thunder_slimer_overlay` |
| `effect_palette_cycle_stub` | $F534 | `effect_palette_cycle` |
| `effect_kuwanger_afterimage_stub` | $F539 | `effect_kuwanger_afterimage` |
| `effect_fire_plume_base_stub` | $F543 | `effect_fire_plume_base` |
| `effect_capsule_spark_stub` | $F548 | `effect_capsule_spark` |
| `effect_smoke_emitter_stub` | $F54D | `effect_smoke_emitter` |
| `effect_smoke_stub` | $F552 | `effect_smoke` |
| `effect_screen_darkness_stub` | $F557 | `effect_screen_darkness` |
| `effect_rangda_bangda_nose_overlay_stub` | $F55C | `effect_rangda_bangda_nose_overlay` |
| `effect_bospider_door_stub` | $F561 | `effect_bospider_door` |
| `effect_opening_window_stub` | $F566 | `effect_opening_window` |
| `effect_sigma_cloak_stub` | $F56B | `effect_sigma_cloak` |
| `effect_vile_hold_ring_stub` | $F570 | `effect_vile_hold_ring` |
| `effect_weapon_get_particle_stub` | $F575 | `effect_weapon_get_particle` |
| `effect_zero_scene_actor_stub` | $F57A | `effect_zero_scene_actor` |
| `effect_zero_scene_prop_stub` | $F57F | `effect_zero_scene_prop` |
| `effect_wolf_sigma_part_stub` | $F584 | `effect_wolf_sigma_part` |
| `effect_ending_window_stub` | $F589 | `effect_ending_window` |
| `effect_credits_boss_stub` | $F58E | `effect_credits_boss` |
| `armor_part_overlay_update_stub` | $F595 | `armor_part_overlay_update` |
| `trigger_camera_region_stub` | $F5E0 | `trigger_camera_region` |
| `trigger_unused_window_mask_stub` | $F5E5 | `trigger_unused_window_mask` |
| `trigger_boss_gate_blocks_stub` | $F5EA | `trigger_boss_gate_blocks` |
| `trigger_background_section_stub` | $F5EF | `trigger_background_section` |
| `trigger_line_crossing_stub` | $F5F4 | `trigger_line_crossing` |
| `trigger_sine_faller_spawner_stub` | $F5F9 | `trigger_sine_faller_spawner` |
| `trigger_launch_octopus_spawner_stub` | $F5FE | `trigger_launch_octopus_spawner` |
| `trigger_chill_penguin_spawner_stub` | $F603 | `trigger_chill_penguin_spawner` |
| `trigger_empty_stub` | $F608 | `trigger_empty` |
| `trigger_debris_shower_stub` | $F60D | `trigger_debris_shower` |
| `trigger_checkpoint_stub` | $F617 | `trigger_checkpoint` |
| `trigger_hideout_graphics_stub` | $F61C | `trigger_hideout_graphics` |
| `trigger_background_slide_stub` | $F621 | `trigger_background_slide` |
| `trigger_death_rogumer_start_stub` | $F626 | `trigger_death_rogumer_start` |
| `trigger_sea_attacker_spawner_stub` | $F62B | `trigger_sea_attacker_spawner` |
| `trigger_water_level_stub` | $F630 | `trigger_water_level` |
| `trigger_color_fade_stub` | $F635 | `trigger_color_fade` |
| `trigger_water_drop_spawner_stub` | $F63A | `trigger_water_drop_spawner` |
| `trigger_beaten_stage_exit_stub` | $F63F | `trigger_beaten_stage_exit` |
| `trigger_utuboros_start_stub` | $F644 | `trigger_utuboros_start` |
| `trigger_stage_graphics_switch_stub` | $F649 | `trigger_stage_graphics_switch` |
| `trigger_stage_graphics_switch_16_stub` | $F64E | `trigger_stage_graphics_switch` |
| `trigger_stage_graphics_switch_17_stub` | $F653 | `trigger_stage_graphics_switch` |
| `trigger_stage_graphics_switch_18_stub` | $F658 | `trigger_stage_graphics_switch` |
| `trigger_stage_graphics_switch_19_stub` | $F65D | `trigger_stage_graphics_switch` |
| `trigger_stage_graphics_switch_1a_stub` | $F662 | `trigger_stage_graphics_switch` |
| `trigger_tile_patch_stub` | $F667 | `trigger_tile_patch` |
| `trigger_scrap_robo_spawner_stub` | $F66C | `trigger_scrap_robo_spawner` |
| `trigger_rt_55j_arena_stub` | $F671 | `trigger_rt_55j_arena` |
| `trigger_slide_cannon_platform_stub` | $F676 | `trigger_slide_cannon_platform` |
| `trigger_travelling_spark_spawner_stub` | $F67B | `trigger_travelling_spark_spawner` |
| `trigger_storm_eagle_start_stub` | $F680 | `trigger_storm_eagle_start` |
| `trigger_darkness_stub` | $F685 | `trigger_darkness` |
| `trigger_palette_steps_stub` | $F68A | `trigger_palette_steps` |
| `player_shot_buster_stub` | $F6CB | `player_shot_buster` |
| `player_shot_charge_1_stub` | $F6D0 | `player_shot_charge_1` |
| `player_shot_charge_2_stub` | $F6D5 | `player_shot_charge_2` |
| `player_shot_full_charge_stub` | $F6DA | `player_shot_full_charge` |
| `player_shot_hadouken_stub` | $F6DF | `player_shot_hadouken` |
| `player_shot_unused_spiral_stub` | $F6E4 | `player_shot_unused_spiral` |
| `player_shot_dash_stub` | $F6E9 | `player_shot_dash` |
| `player_shot_homing_torpedo_stub` | $F6EE | `player_shot_homing_torpedo` |
| `player_shot_chameleon_sting_stub` | $F6F3 | `player_shot_chameleon_sting` |
| `player_shot_rolling_shield_stub` | $F6F8 | `player_shot_rolling_shield` |
| `player_shot_fire_wave_stub` | $F6FD | `player_shot_fire_wave` |
| `player_shot_storm_tornado_stub` | $F702 | `player_shot_storm_tornado` |
| `player_shot_electric_spark_stub` | $F707 | `player_shot_electric_spark` |
| `player_shot_boomerang_cutter_stub` | $F70C | `player_shot_boomerang_cutter` |
| `player_shot_shotgun_ice_stub` | $F711 | `player_shot_shotgun_ice` |
| `player_shot_storm_tornado_0f_stub` | $F716 | `player_shot_storm_tornado` |
| `player_shot_homing_torpedo_charged_stub` | $F71B | `player_shot_homing_torpedo_charged` |
| `player_shot_chameleon_sting_charged_stub` | $F720 | `player_shot_chameleon_sting_charged` |
| `player_shot_rolling_shield_charged_stub` | $F725 | `player_shot_rolling_shield_charged` |
| `player_shot_fire_wave_charged_stub` | $F72A | `player_shot_fire_wave_charged` |
| `player_shot_storm_tornado_charged_stub` | $F72F | `player_shot_storm_tornado_charged` |
| `player_shot_electric_spark_charged_stub` | $F734 | `player_shot_electric_spark_charged` |
| `player_shot_boomerang_cutter_charged_stub` | $F739 | `player_shot_boomerang_cutter_charged` |
| `player_shot_shotgun_ice_charged_stub` | $F73E | `player_shot_shotgun_ice_charged` |
| `player_shot_storm_tornado_18_stub` | $F743 | `player_shot_storm_tornado` |
| `player_shot_ride_armor_punch_stub` | $F748 | `player_shot_ride_armor_punch` |
| `player_shot_ride_armor_punch_1a_stub` | $F74D | `player_shot_ride_armor_punch` |
| `player_shot_block_debris_stub` | $F752 | `player_shot_block_debris` |
| `player_shot_zero_buster_stub` | $F757 | `player_shot_zero_buster` |
| `player_shot_charge_2_companion_stub` | $F75C | `player_shot_charge_2_companion` |
| `shot_effect_trail_stub` | $F769 | `shot_effect_trail` |
| `charge_effect_update_stub` | $F76E | `charge_effect_update` |
| `shot_effect_ice_spark_stub` | $F773 | `shot_effect_ice_spark` |
| `shot_effect_boomerang_afterimage_stub` | $F778 | `shot_effect_boomerang_afterimage` |
| `enemy_shot_chain_ball_stub` | $F7E3 | `enemy_shot_chain_ball` |
| `enemy_shot_dodge_blaster_stub` | $F7E8 | `enemy_shot_dodge_blaster` |
| `enemy_shot_flammingle_stub` | $F7ED | `enemy_shot_flammingle` |
| `enemy_shot_armored_armadillo_stub` | $F7F2 | `enemy_shot_armored_armadillo` |
| `enemy_shot_iworm_stub` | $F7F7 | `enemy_shot_iworm` |
| `enemy_shot_chill_penguin_ice_stub` | $F7FC | `enemy_shot_chill_penguin_ice` |
| `enemy_shot_grappling_arm_stub` | $F801 | `enemy_shot_grappling_arm` |
| `enemy_shot_axe_max_log_stub` | $F806 | `enemy_shot_axe_max_log` |
| `enemy_shot_crusher_claw_stub` | $F80B | `enemy_shot_crusher_claw` |
| `enemy_shot_road_attacker_bullet_stub` | $F810 | `enemy_shot_road_attacker_bullet` |
| `enemy_shot_bomb_been_bomb_stub` | $F815 | `enemy_shot_bomb_been_bomb` |
| `enemy_shot_amenhopper_bomb_stub` | $F81A | `enemy_shot_amenhopper_bomb` |
| `enemy_shot_bee_blader_missile_stub` | $F81F | `enemy_shot_bee_blader_missile` |
| `enemy_shot_gun_volt_missile_stub` | $F824 | `enemy_shot_gun_volt_missile` |
| `enemy_shot_anglerge_torpedo_stub` | $F829 | `enemy_shot_anglerge_torpedo` |
| `enemy_shot_metall_bullet_stub` | $F82E | `enemy_shot_metall_bullet` |
| `enemy_shot_chameleon_spike_stub` | $F833 | `enemy_shot_chameleon_spike` |
| `enemy_shot_unused_stub` | $F838 | `enemy_shot_unused` |
| `enemy_shot_cannon_bullet_stub` | $F83D | `enemy_shot_cannon_bullet` |
| `enemy_shot_pickaxe_stub` | $F842 | `enemy_shot_pickaxe` |
| `enemy_shot_armor_soldier_stub` | $F847 | `enemy_shot_armor_soldier` |
| `enemy_shot_vile_stun_stub` | $F84C | `enemy_shot_vile_stun` |
| `enemy_shot_crag_man_rock_stub` | $F851 | `enemy_shot_crag_man_rock` |
| `enemy_shot_thunder_slimer_lightning_stub` | $F856 | `enemy_shot_thunder_slimer_lightning` |
| `enemy_shot_thunder_slimer_slime_stub` | $F85B | `enemy_shot_thunder_slimer_slime` |
| `enemy_shot_ice_breath_stub` | $F860 | `enemy_shot_ice_breath` |
| `enemy_shot_kuwanger_boomerang_stub` | $F865 | `enemy_shot_kuwanger_boomerang` |
| `enemy_shot_sensor_turret_stub` | $F86A | `enemy_shot_sensor_turret` |
| `enemy_shot_octopus_whirlpool_stub` | $F86F | `enemy_shot_octopus_whirlpool` |
| `enemy_shot_octopus_missile_stub` | $F874 | `enemy_shot_octopus_missile` |
| `enemy_shot_leaking_pipe_drop_stub` | $F879 | `enemy_shot_leaking_pipe_drop` |
| `enemy_shot_mammoth_fireball_stub` | $F87E | `enemy_shot_mammoth_fireball` |
| `enemy_shot_mammoth_oil_stub` | $F883 | `enemy_shot_mammoth_oil` |
| `enemy_shot_ray_bit_stub` | $F888 | `enemy_shot_ray_bit` |
| `enemy_shot_snow_shooter_stub` | $F88D | `enemy_shot_snow_shooter` |
| `enemy_shot_storm_eagle_gust_stub` | $F892 | `enemy_shot_storm_eagle_gust` |
| `enemy_shot_mega_tortoise_bomb_stub` | $F897 | `enemy_shot_mega_tortoise_bomb` |
| `enemy_shot_rangda_bangda_stub` | $F89C | `enemy_shot_rangda_bangda` |
| `enemy_shot_cannon_angled_bullet_stub` | $F8A1 | `enemy_shot_cannon_angled_bullet` |
| `enemy_shot_mandrill_spark_stub` | $F8A6 | `enemy_shot_mandrill_spark` |
| `enemy_shot_velguarder_stub` | $F8AB | `enemy_shot_velguarder` |
| `enemy_shot_d_rex_energy_ball_stub` | $F8B0 | `enemy_shot_d_rex_energy_ball` |
| `enemy_shot_bospider_spiderling_stub` | $F8B5 | `enemy_shot_bospider_spiderling` |
| `enemy_shot_sigma_slash_stub` | $F8BA | `enemy_shot_sigma_slash` |
| `enemy_shot_sigma_aimed_stub` | $F8BF | `enemy_shot_sigma_aimed` |
| `enemy_shot_vile_splitting_stub` | $F8C4 | `enemy_shot_vile_splitting` |
| `enemy_shot_vile_hold_stub` | $F8C9 | `enemy_shot_vile_hold` |
| `enemy_shot_wolf_sigma_lightning_stub` | $F8CE | `enemy_shot_wolf_sigma_lightning` |
| `enemy_shot_sigma_charged_stub` | $F8D3 | `enemy_shot_sigma_charged` |
| `enemy_shot_sigma_falling_stub` | $F8D8 | `enemy_shot_sigma_falling` |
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
