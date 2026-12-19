# Checkpoints

A stage starts, and restarts after a death, at the checkpoint in `wram_checkpoint` ($1F81). Each checkpoint has a record in bank $06 reached through `data_06A780`. The code is in `engine/checkpoint.asm` ($E5F7-$E6B0).

## Records

`checkpoint_record_offset` ($E68E) returns X = the record offset: it reads the word at `data_06A780` + 2 × `wram_level_id`, adds 2 × `wram_checkpoint`, and reads the word there. The record, relative to `data_06A780`:

| Offset | Size | Use |
| --- | --- | --- |
| +0 | 1 | `wram_stage_gfx_variant` ($1F08): the part of the stage graphics list `stage_gfx_load_task` loads |
| +1 | 1 | `wram_stage_vram_variant` ($1F09): the part `stage_vram_upload_task` uploads |
| +2 | 1 | `wram_stage_palette_variant` ($1F0A): the record `stage_palettes_load` uses |
| +3, +5 | 2, 2 | player X and Y |
| +7, +9 | 2, 2 | camera X and Y |
| +$B, +$D | 2, 2 | BG2 X and Y |
| +$F-+$15 | 2 each | four words for the camera object at $1E56-$1E5C and $1E5E/$1E60/$1E68/$1E6E (area limits, not studied) |
| +$17, +$19 | 2, 2 | two words for the BG2 object at $1E92 and $1E94 |
| +$1B | 1 | a number passed in Y to `ram_write_list_apply_long` ($01:80E3) |
| +$1C | 1 | a byte for the player's +$64 |

## Routines

| Routine | Address | What it does |
| --- | --- | --- |
| `checkpoint_record_offset` | $E68E | Above. |
| `checkpoint_place_cameras` | $E5F7 | Sets the BG2 object to state 2, then copies the record's camera, BG2 and limit words into both objects, the scroll shadows and the last-frame positions, and calls `ram_write_list_apply_long` ($01:80E3) with the +$1B byte. `stage_load_at_checkpoint` calls it. |
| `checkpoint_place_object_long` | $E673 | `JSL` routine for the object D points at (the player, from `stage_start`, `stage_clear_scene_scroll_in` and bank $01): sets its +$05/+$08 to the record's player position and +$64 to the +$1C byte. |

`stage_load_at_checkpoint` (`game_modes.md`) copies +0, +1 and +2 into $1F08-$1F0A.

`ram_write_list_apply_long` / `ram_write_list_apply` ($01:80E3 / $01:80E7, named in Phase 3b wave 16) take Y as an offset into the word table at $06:A6DE and walk the list it points to (bank $06). The list is a run of groups, ended by a 0 byte. Each group starts with a count of runs and a byte length; each run is a 16-bit RAM address followed by that many bytes, which are copied to the address and up.
