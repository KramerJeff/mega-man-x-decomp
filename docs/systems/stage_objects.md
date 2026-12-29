# Stage object spawning

Enemies and other placed objects are not all created at stage start. Each stage has an object list in bank $05 ([bank_05.md](bank_05.md), "Stage object lists"). `stage_object_lists_load` ($DB71) copies the stage's list into a RAM index and records, and the spawner creates an object when its position scrolls into view. The code is in bank $00, `engine/stage_objects.asm` ($DB3F-$DDDA). This note also lists the stage layout routines and the bank $04 tile patch engine.

## RAM

| Name | Address | Use |
| --- | --- | --- |
| `wram_stage_object_index` | $7E:F800 | One word per 32-pixel column of the stage: the address of the column's first record. Entry n+1 marks the end of column n. |
| `wram_stage_object_records` | $7E:FA02 | 5-byte records: a spawned flag, a 16-bit Y position, and the 16-bit address of the object's entry in bank $05. |

$1F20 and $1FFE are not named: $1FFE is a threshold against the entry's first byte, set from $1F20, whose writers were not checked.

## Routines

| Routine | Address | What it does |
| --- | --- | --- |
| `object_ram_clear` | $DB3F | Zeroes $0BA8-$1F49 with DB 0: the player, every object list, the camera and BG2 objects and the stage state bytes up to $1F49. Scene setups and stage loads call it first. |
| `stage_object_records_clear` | $DB5A | Zeroes `wram_stage_object_records`. |
| `stage_object_lists_load` | $DB71 | Copies the stage's bank $05 list into the index and the records. |
| `stage_objects_spawn_scroll` | $DC36 | Compares the camera with its position last frame (`wram_camera_prev_x`/`_y`). When the camera crosses a 32-pixel column boundary, spawns the column entering on the left or right (from 32 pixels above the screen, $120 pixels tall). When it moves vertically, spawns the 32-pixel strip entering at the top or bottom across ten columns. It first sets $1FFE to $1F20 × 16. |
| `stage_objects_spawn_column` | $DCDB | For the column at X = `wram_scratch`, walks the column's records and, for each one not yet spawned whose Y lies in `wram_scratch`+2 ... +4, reads the bank $05 entry (DB $85). If the entry's first byte (with the low three bits masked off) is not above $1FFE, it asks `object_find_free_indexed` ($02:82AC) for a slot in the list named by the low nibble, marks the record spawned, and fills the object: Y, type, parameter, X and +$0C (the record address, so `object_delete` can clear the flag). |

An object comes back after it is deleted and its column scrolls into view again, because `object_delete` clears the spawned flag ([objects.md](objects.md)).

The handlers of the types the lists place are in [enemies.md](enemies.md) (one section per object kind, split by bank). `trigger_checkpoint`, placed in levels 0-10, is the checkpoint marker ([checkpoint.md](checkpoint.md), "Checkpoint markers").

## Stage layout

| Routine | Address | What it does |
| --- | --- | --- |
| `stage_screen_maps_clear` | $00:BC45 | Zeroes `wram_layer1_screen_map` and `wram_layer2_screen_map`. |
| `stage_layout_apply_boss_changes` | $00:BC5C | Swaps screens in `wram_layer1_screen_map` for stages 2, 4 and 6 when the corresponding boss is beaten (`wram_weapon_energy` bit 6). |

## Tile patches (bank $04)

`tile_patch_apply` ($04:8000) and `tile_patch_apply_at` ($04:8010) are the entries of the tile patch engine. They call:

| Routine | Address |
| --- | --- |
| `tile_patch_track_visible` | $04:80ED |
| `tile_patch_block_on_screen` | $04:8107 |
| `tile_patch_flush_run` | $04:8158 |
| `tile_patch_split_row` | $04:8182 |
| `tile_patch_split_column` | $04:81E7 |
| `tile_patch_emit_dma` | $04:8241 |
| `tile_patch_copy_block_row` | $04:82C9 |
| `tile_patch_copy_block_column` | $04:82F2 |
| `tile_patch_vram_addr` | $04:8317 |
