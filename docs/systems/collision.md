# Collision

Two kinds of collision run on objects: terrain tests against the layer 1 block map, and hitbox overlap tests between two objects. Phase 3b wave 15 (2026-12-18) named the routines in bank $04. The code is in `asm/objects/terrain.asm` ($04:90A0-$04:9A01) and `asm/objects/collision.asm` ($04:9B03-$04:9F18).

## The hitbox record

+$20 (`OBJ_HITBOX`) holds a 16-bit pointer into bank $06 (`objects.md`, "Field pointers and speeds"). The record has two parts:

| Bytes | Used by | Meaning |
| --- | --- | --- |
| 0-3 | `object_test_hitbox_overlap` | X offset, Y offset, half width, half height of the box that touches other objects |
| 5-9 | the terrain code | the terrain box: byte 5 X offset (negated when attribute bit 6 is set), byte 6 Y offset, byte 7 half width, byte 8 half height, byte 9 an inset used for the upper and lower wall probes |

## Terrain

`object_collide_terrain` ($04:91BE) is the driver. It is entered with D = the object slot. If +$20 is 0 it does nothing. Otherwise it copies D into X (`TDC` / `TAX`), sets D = 0, clears scratch $14 and the low byte of +$2B, and runs `terrain_test_walls` then `terrain_test_vertical`. From there on the engine reads the slot through X (`LDA $2B,X` style) with D = 0.

| Routine | Address | What it does |
| --- | --- | --- |
| `object_probe_tile_long` / `object_probe_tile` | $04:90A0 / $04:90A4 | Entered with D = the slot. Copies D to X, sets D = 0 and falls into `terrain_probe_tile`. Callers set the probe offset in +$29/+$2A first. |
| `terrain_probe_tile` | $04:90B3 | With D = 0 and X = the slot, adds the signed probe offsets +$29 (`OBJ_PROBE_X`) and +$2A (`OBJ_PROBE_Y`) to the position in scratch $00/$02, finds the block with `block_map_offset_at`, and returns the tile byte of that block from the collision table at [`wram_stage_collision_ptr`]. |
| `block_map_write_long` / `block_map_write` | $04:9111 / $04:9115 | Writes the word in scratch $08 into `wram_layer1_block_map` at the point in $00/$02. Used by enemy shot 9 (`enemy_shot_09_redraw_block`) to change a block. |
| `block_map_offset_at_long` / `block_map_offset_at` | $04:9156 / $04:916A | Turns the point in scratch $00/$02 into an offset into `wram_layer1_block_map`. |
| `terrain_test_walls` | $04:92AC | If the object moved horizontally, probes three points on the leading side of the terrain box (middle, upper, lower) through `terrain_wall_probe`, stopping at the first hit. |
| `terrain_apply_push` | $04:9308 | If scratch $14 is set, writes the corrected position in $10/$12 back to +$05/+$08. |
| `terrain_wall_probe` | $04:9315 | Reads the tile, stores it in +$2D (`OBJ_WALL_TILE`), and calls the handler for the tile type through `jtbl_04935D`. On a hit it sets bit 0 (probe to the right) or bit 1 (left) of +$2B and pushes the object out; otherwise it clears that bit. |
| `terrain_test_vertical` | $04:91ED | Picks the ceiling test when the object moved up (or Y speed is positive with no movement) and the floor test otherwise. Each probes three points across the box (middle, left, right). |
| `terrain_ceiling_probe` | $04:9473 | Tile into +$2E (`OBJ_VERTICAL_TILE`), handler through `jtbl_0494A9`; sets or clears bit 3 of +$2B. |
| `terrain_floor_probe` | $04:95C4 | Tile into +$2E, handler through `jtbl_04961C` (floors and slopes); sets or clears bit 2 of +$2B. Scratch $08 holds a snap distance (4, 6 when $1F1C is set, 0 when +$2F is set) with bit 7 set for the middle probe. |
| `terrain_tile_empty` | $04:977A | `LDA #$00` / `RTS`: most entries of the three tile tables point here. |

Tile types are the low 6 bits of the collision byte. $34-$3F are solid walls in `jtbl_04935D`; the other two tables pick ceilings, floors and the slope shapes.

+$2B (`OBJ_TERRAIN_FLAGS`) after a call: bit 0 wall on the right, bit 1 wall on the left, bit 2 floor, bit 3 ceiling. The player's copy is `wram_player_terrain_flags` ($0BD3).

### Player helpers

| Routine | Address | What it does |
| --- | --- | --- |
| `player_test_ceiling` | $04:9958 | Tests for a solid tile above the player's head. Tile $3C passes when bit 0 of `wram_upgrade_flags` is set. |
| `player_test_wall_near` | $04:9A24 | Looks for a wall within 8 pixels on each side: right gives Y = 0, left gives Y = $40. |
| `object_floor_slope_class` | $04:9AAB | Turns the floor tile in +$2E into a slope class. |
| `object_floor_slope_index` | $04:9ACD | The same class, mirrored by the X speed sign or the facing through the table at $06:BB9A. |

## Hitbox overlap

`object_test_hitbox_overlap` ($04:9C0E) compares box bytes 0-3 of the object at D with those of the object at X and returns carry set on overlap.

| Routine | Address | What it does |
| --- | --- | --- |
| `enemy_contact_damage` | $04:9B03 | If the enemy has health (+$27), is on screen and $1F0C is 0, tests it against the player ($0BA8), or against the ride armor ($0E18) when the player rides one. A player hit goes to $04:9D07: the damage copy check (`objects.md`), then health minus the enemy's +$26 and sub-state $0E (hurt) or $0C (dead). A ride armor hit goes to $04:9D83. |
| `enemy_test_player_shots` | $04:9B43 | Loops over the player shot list $1228-$1427 and calls `enemy_take_shot_hit` on the first active shot that overlaps. |
| `enemy_take_shot_hit` | $04:9E15 | Entered with X = the shot slot. Saves X in $1F1E, looks up the damage the shot type does to this enemy in `damage_table_offsets` ($06:EF37, `bank_06.md`) and applies it. |
| `object_mark_player_contact` | $04:AB56 | If bit 7 of `wram_player_contact_flags` ($0BD4) is clear and the object overlaps the player, sets bit 7 and bit 6 by side. |
| `object_mark_player_contact_always` | $04:9A02 | The same without the bit 7 test. |
| `enemy_28_mark_player_contact` | $02:D87C | The same with hitbox $CD96 swapped in for the test. |
| `object_solid_push_player` | $02:D7D7 | A solid object: on overlap pushes the player out (at most 7 pixels a frame), sets bits in $0BD4, and kills a player crushed against a wall (writes $7F to `wram_player_hit_damage` and calls `player_take_damage`). |
| `object_carry_player` | $02:C715 | Adds the object's movement this frame (position minus +$22/+$24) to the player's position. |
| `object_platform_collide_player` | $04:AB81 | A moving platform: carry plus push. |

## Hints

The terrain engine runs with D = 0 and X = the slot, and it saves X in scratch $2C (`STX $2C` / `LDX $2C`) around each tile handler call. The tracker cannot prove either: the entries are reached from many callers, and `LDX $2C` reloads X from memory.

The reason the after-`JSR` D = 0 hints and the return X hints are needed at all is a width mismatch. `terrain_probe_tile` ($04:90B3) shares its `PLP` / `PLX` / `PLD` tail with `object_probe_tile`, which its callers enter with 8-bit X. The flags in `cm.flags` are path-insensitive, so the `PLX` at $04:910E is decoded as 8-bit while the `PHX` at $04:90B4 was 16-bit. The stack model then misaligns, and every routine above it is summarised as not keeping D or X. `config/hints.yaml` has:

- `direct_pages` value 0 at the seven engine entries ($04:90B3, $04:91ED, $04:92AC, $04:9308, $04:9315, $04:9473, $04:95C4) and after every `JSR` inside $04:91BE-$04:9958 (the callees there never change D: they are the engine routines themselves and the tile handlers, none of which writes D). The only ways into these entries are `object_collide_terrain`, `object_probe_tile` and the player tests in $04:9958-$04:9AAB, each of which sets D = 0 first.
- `index_registers` x `obj` at the same entries (at $04:90BA and $04:92AE, the instruction after the entry `REP #$10`, for the two that start with one), after each of the 18 `LDX $2C` in $04:9315-$04:9958 (X was stored there from the slot just before), at $04:933B (after the `PLP` that wipes the tracked X) and after each `JSR` to an engine routine or a tile handler (they end with X = the slot, through `LDX $2C` or by not touching X).
- `index_registers` x `obj` at $04:9B58 (the shot loop head, X from `LDX #$1228` plus $40 steps) and at $04:9E15 (both callers pass a player shot slot: the loop above and the routine after `object_test_hitbox_overlap` in `collision.asm` that an enemy handler in bank $02 calls to hit itself: it takes X from `player_shot_table_find_free`, copies its own position, hitbox and attributes into that shot, and runs `enemy_take_shot_hit`).

$04:9C0E keeps no hint for X: four callers in item type 9 ($02:E7ED-$02:E999) reach it with 8-bit X.

Bytes +$2C, +$2F and +$30 of the object are touched here but not named: +$2C is also the player's contact flag byte, and +$2F and +$30 have no clear meaning yet.
