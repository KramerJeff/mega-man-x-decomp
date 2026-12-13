# Objects

Everything that moves on screen besides the background is an object: the player, the ride armor, shots, enemies, items and effects. Objects live in fixed slot lists in RAM. Once a frame, `objects_update_all` ($00:D1ED) walks every list and calls a handler picked by each object's type.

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

The names for enemies, shots and items were already in `symbols/ram.txt`. The other lists are named by address until their contents are known. `wram_armor_parts_data` used to cover $0C30-$0C8F, over the $0C38 list. It is now 8 bytes: bank $04 and others use $0C30-$0C37 as single bytes, the player object is reached at $0BA8 (`PEA $0BA8`), and the $0C38 loop runs from $0C38 to below $0C98. The list is `wram_obj_list_0c38`.

## Slot fields

Fields the dispatcher and the shared helpers use:

| Offset | Use |
| --- | --- |
| +$00 | Active. 0 is a free slot. Bit 7 set means the object keeps running while its list is held. |
| +$01 | State. Handlers jump on it through a table, so it goes up in steps of 2. |
| +$02 | Sub-state, used the same way. |
| +$04, +$05 | X position: sub-pixel byte, then a 16-bit pixel position. |
| +$07, +$08 | Y position, the same layout. |
| +$0A | Type. The dispatcher doubles it and indexes the list's type table. |
| +$0B | Parameter set by whoever spawned the object. |
| +$0C | 16-bit address of a byte in bank $7E that records the spawn. `object_delete` clears that byte. |
| +$0E | Bit 7: on screen and drawn this frame. The dispatcher clears it before the handler runs (every list except $0C38 and $1D08); `object_update_visibility` sets it again. |
| +$11 | Attributes. Bit 6 is tested by many handlers (probably horizontal flip). |
| +$12 | Sprite list selector for `object_update_visibility`. |
| +$22, +$24 | X and Y from the last frame. Saved before the handler runs in the enemy, shot and item lists. |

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
3. `player_update` ($01:812E).
4. Player shots, then the $0C98 list, enemy shots, items, enemies.
5. With $1F1C set to $80, and only if $1F19 is 0, the second player step at $01:9D67.
6. If $1F19 is 0, in this order: the object at $1E48 ($00:DDDB), the routine at $00:D547, the object at $1E88 ($00:DEDB). So $1F19 skips the player position copy, $01:9D67 and these three; its name stays narrow until what sets it is known.
7. The $1928 list, the $1D08 list, then the $0C38 list.

It is called by `demo_play`, `demo_finish`, `stage_play_frame`, `stage_player_dead`, `stage_clear_wait` and `stage_clear`. A scene routine at $00:AF49 (reached from `weapon_get_scene`) runs a shorter set: player shots, $1928 list, $00:DDDB, $00:DEDB, $0C38 list, $0C98 list.

## Shared helpers (bank $02)

| Routine | Address | What it does |
| --- | --- | --- |
| `object_test_out_of_range` | $02:806E | Carry set if the object is more than $40 pixels outside the screen. Handlers use it to delete themselves. |
| `object_update_visibility_wide` | $02:808F | As below with wider margins. Used for held enemies. |
| `object_update_visibility` | $02:80B4 | Compares the position with `wram_obj_camera_x`/`_y` ($1E4D/$1E50). Off screen: clears +$0E. On screen: sets +$0E to $81 and queues the sprite through the table at $02:80EA, picked by +$12. |
| `obj_list_1928_find_free` | $02:82D3 | Finds a free slot in the $1928 list. |
| `obj_list_0c98_find_free` | $02:82ED | Same for the $0C98 list. |
| `obj_list_1d08_find_free` | $02:8307 | Same for the $1D08 list. |
| `enemy_table_find_free` | $02:8321 | Same for the enemy list. |
| `player_shot_table_find_free` | $02:833E | Same for the player shot list. |
| `enemy_shot_table_find_free` | $02:8358 | Same for the enemy shot list. |
| `object_find_free_found` | $02:833B | Shared exit of the finders. |
| `object_delete_mark_record` | $02:8372 | Writes $87 to the spawn record at +$0C instead of clearing it, then joins `object_delete`. No caller traced yet (entry hint). |
| `object_delete` | $02:8387 | Clears the spawn record at +$0C, then +$00-$03 and +$0E. |
| `object_delete_clear_2c` | $02:83A3 | Clears +$00-$03, +$0E and +$2C. |

The finders return with 8-bit A and 16-bit X. On success Z is set and X is the free slot's address; on failure A is 1. The caller then sets +$00, +$0A, +$0B and the position through `$0000,X` style addresses.

## Routines in bank $00

| Routine | Address |
| --- | --- |
| `objects_update_all` | $D1ED |
| `ride_armor_update`, `ride_armor_update_held` | $D29D, $D2AB |
| `obj_list_0c38_update` | $D2BD |
| `item_table_update`, `_held` | $D2DE, $D300 |
| `item_dispatch_save_pos`, `item_dispatch` | $D32E, $D338 |
| `obj_list_1928_update`, `_held` | $D345, $D36A |
| `obj_list_1d08_update`, `_held` | $D39B, $D3BC |
| `player_shot_table_update`, `_held` | $D3DD, $D3FA |
| `player_shot_dispatch_save_pos`, `player_shot_dispatch` | $D423, $D42D |
| `obj_list_0c98_update`, `_held` | $D43A, $D457 |
| `obj_list_0c98_dispatch` | $D480 |
| `enemy_shot_table_update`, `_held` | $D48D, $D4AA |
| `enemy_shot_dispatch_save_pos`, `enemy_shot_dispatch` | $D4D3, $D4DD |
| `enemy_table_update`, `_held` | $D4EA, $D507 |
| `enemy_dispatch_save_pos`, `enemy_dispatch` | $D530, $D53A |

Also named: `player_update` ($01:812E) and `ride_armor_main` ($03:8000).

## Object types found

All ten dispatch sites now have hints, and every type handler is traced from its first instruction.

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

Some handlers are shared: one $1D08 handler ($03:FD7B) serves six types, one player shot handler ($03:9550) serves three.

## Width fixes found on the way

The bigger trace showed routines whose exit widths differ from their entry, which made the code after their callers decode wrongly. Each now has a `returns` hint:

- `$00:8A87` always ends with 8-bit A and X.
- `$04:9B43` always ends with 8-bit A and X. Without the hint, an index load at $02:B7B2 was read with the wrong length.
- `$04:9C0E` (a hitbox overlap test) never changes X. Its carry-set exit ($04:9D06) does `SEP #$20`; its carry-clear exits ($04:9C15, $04:9C1D) keep the caller's widths. The hint says 8-bit A and 16-bit X, which is right for 29 of its 33 callers. The four 8-bit-X callers are in the handler for item type 9 ($02:E727, item table entry 9) at $02:E7ED-$02:E999, and decode the same either way. The hint fixes $04:9A02, which now reads as `TSB`/`TRB` on $0BD4 instead of nonsense.
- `$02:80B4` (`object_update_visibility`) ends with 8-bit A and X on every path, including the six sprite routines of its table at $02:80EA.
- `$02:EA5C` has one exit, `SEP #$30` / `RTS` at $02:EAC3.
- `$04:B483` ends with 16-bit A and X; the code at $04:B51E after its only caller is 16-bit.

### Latent crash in item type 9

The block at $02:E96B does `REP #$20` at $02:E96F, then calls `object_update_visibility` ($02:80B4) and $02:EA5C, which both leave A 8-bit, then `JSL $04:9C0E` at $02:E999. Its three sister blocks ($02:E7F6, $02:E883, $02:E903) encode an 8-bit `AND #$04` then `STA $2C`. The block at $02:E9A2 encodes a 16-bit `AND #$0004`, probably a slip in the original source, whose assembler still thought A was 16-bit after the `REP`. The CPU reads it as 8-bit `AND #$04` followed by a `BRK` at $02:E9A4. Reaching it needs $04:9C0E to return carry set (a hit). The trace shows the CPU's reading. Treat it as a latent crash path in the C port. To check in Mesen2: break at $02:E99F while item type 9 is on screen.

## Still unreached

210 indirect stops (plus the expected `PLP` at $00:80F4). 196 of them are the handlers' own state jumps described above: `LDX $01` or `LDX $02`, then `JSR (table,X)` or `JMP (table,X)`, often with the table close behind. They are the next step and will open most of the remaining object code.

The others:

- $00:80E6: the scheduler's `JMP ($32,X)`. Leave it.
- $00:A715, $00:ACC2, $00:E060: the scene and $DF08 tables listed in `game_modes.md`.
- $01:8007: the state table of the scene object at $0E68 (opening and weapon get scenes).
- $03:80E3: the ride armor's sub-state table (on +$02).
- $00:A96F: a sub-state table inside a $1928-list handler that lives in bank $00 ($00:A94B).
- $04:932C, $04:9490, $04:9600, $04:9E50: byte-indexed tables in bank $04.
- $07:B5CD, $07:F224, $07:F8A9: tables indexed by +$03 or other values inside bank $07 handlers.

Not yet looked at: what each type is, the objects at $1E48 and $1E88, `player_update` and the sprite queue behind `object_update_visibility`.
