# Stage background: maps and tilemap drawing

A stage's BG1 and BG2 come from the layout, screen, chunk and block structures in [stage_banks.md](stage_banks.md). At stage start the game unpacks them into big maps in WRAM. While the camera moves it draws the newly visible rows and columns of 16 × 16 blocks into the WRAM VRAM queue. The code is in `engine/stage_layout.asm` ($BAC1-$BCBA) and `engine/bg_draw.asm` ($B56E-$BAC0).

## Loading the maps

`stage_layout_load` ($BAC1) uses `wram_level_id` × 3 to pick the stage's entry in the nine long pointer tables ([stage_banks.md](stage_banks.md)). For layer 1 it sets the layout, screen and chunk pointers in $10, $18 and $20, copies the block pointer to `wram_stage_layer1_blocks_ptr` ($0B95) and the collision pointer to `wram_stage_collision_ptr` ($0B92), and calls `stage_layer_unpack`. It then does layer 2 the same way (block pointer to `wram_stage_layer2_blocks_ptr`, $0B98). $D7 is the layer index (0 or 2) for the offset tables.

`stage_layer_unpack` ($BB54):

1. `stage_layout_unpack` ($BBFF) expands the run-length layout into $7E:F000 (the format is in [stage_banks.md](stage_banks.md)).
2. Copies width × height screen numbers into rows of 32 bytes: `wram_layer1_screen_map` ($7E:E800) or `wram_layer2_screen_map` ($7E:EC00), offset from `data_068D1C`.
3. For each screen, writes its 8 × 8 chunks as 2 × 2 block numbers (words) into `wram_layer1_block_map` ($7E:2000) or `wram_layer2_block_map` ($7E:A600, the offset $8600 from `data_068D20`).

`stage_layer1_block_map_clear` ($9434) zeroes $7E:2000-$7E:A5FF and `stage_layer1_screen_map_clear` ($9448) zeroes $7E:E800-$7E:EBFF. Both leave the data bank at $86. The size of the layer 2 block map is not proved; $4200 bytes is the room up to the screen maps.

## Drawing context

The drawing routines work on one layer at a time. `bg_draw_select_layer1` ($BA53) and `bg_draw_select_layer2` ($BA8A) fill the context:

| Name | Address | Layer 1 | Layer 2 |
| --- | --- | --- | --- |
| `wram_bg_draw_vram_base` | $1FA1 | $5000 | $5800 |
| `wram_bg_draw_x`, `wram_bg_draw_y` | $1FA3, $1FA5 | camera X, Y ($1E4D, $1E50) | BG2 camera X, Y ($1E8D, $1E90) |
| `wram_bg_draw_prev_x`, `wram_bg_draw_prev_y` | $1FA7, $1FA9 | camera +$22/+$24 | BG2 camera +$22/+$24 |
| `wram_bg_draw_screen_map` | $1FB0 | $E800 | $EC00 |
| `wram_bg_draw_block_map` | $1FAB | $2000 | $A600 |
| `wram_bg_draw_block_data` | $1FAD-$1FAF | `wram_stage_layer1_blocks_ptr` | `wram_stage_layer2_blocks_ptr` |

`bg_draw_locate` ($B9B5) turns a pixel position ($00, $02) into the VRAM tilemap address of its block (in $10; bit 8 of X picks the second 32 × 32 screen) and the screen map entry that holds it (in $14).

A block number read from the block map is multiplied by 8 and added to `wram_bg_draw_block_data`; with the data bank set from its third byte, the four words there are the block's 2 × 2 tilemap entries.

## Drawing

All drawing goes into `wram_vram_wram_queue` and is sent by `nmi_process_wram_vram_queue` ($B9F3), which sits in the same file.

| Routine | Address | What it does |
| --- | --- | --- |
| `bg_draw_row` | $B668 | 16-bit wrapper of `bg_draw_row_queue` ($B787): queues two records (the two tile rows of a block row) of 18 blocks across from X = `wram_scratch`, Y = `wram_scratch`+2, wrapping at the 32-tile screen edge. |
| `bg_draw_column` | $B660 | 16-bit wrapper of `bg_draw_column_queue` ($B670): the same for a column of 16 blocks, with VMAIN $81 (step 32 words), moving to the next screen down when it runs off the bottom. Adds $88 to the queue size. |
| `bg_draw_edge_column` | $B620 | Draws the column at the left edge (`wram_bg_draw_x`) or, when the caller's N flag is set, the right edge (+$100). |
| `bg_draw_edge_row` | $B640 | Draws the row at the top edge (`wram_bg_draw_y`) or, with N set, the bottom (+$E8). |
| `bg_draw_row_at_offset` | $B595 | Draws the row A pixels below `wram_bg_draw_y` and returns A - 16. |
| `bg1_draw_screen` | $B56E | Selects layer 1 and draws the whole screen, rows $F0 up to 0, two rows per frame (it calls `task_yield` between pairs). |
| `bg2_draw_screen` | $B577 | The same for layer 2. |
| `bg1_draw_block` | $B8C5 | Draws the single block at (`wram_scratch`, `wram_scratch`+2) on layer 1, only if it is within 16 pixels of the screen: two 4-byte records, one per tile row. |
| `bg1_draw_block_long` | $B8C1 | `JSL` entry of `bg1_draw_block`. Objects in other banks use it after they change a block in the map. |

## Scrolling

| Routine | Address | What it does |
| --- | --- | --- |
| `bg_draw_x_moved` | $B5FE | Compares `wram_bg_draw_x` and `wram_bg_draw_prev_x`, both rounded down to 8 pixels. Z clear means the layer moved across a tile column; N set means it moved right. |
| `bg_draw_y_moved` | $B60F | The same for Y. |
| `bg1_draw_scroll_edges` | $B5D0 | Selects layer 1, then draws the new edge column and the new edge row if the layer moved. `camera_update` calls it when the camera object's +$00 is non-zero. |
| `bg2_draw_scroll_edges` | $B5DE | The same for layer 2, from `bg2_scroll_update`. |
| `bg2_draw_row_at` | $B5AA | Selects layer 2 and draws one row at `wram_scratch`. |
| `bg2_draw_column_at` | $B5BD | Selects layer 2 and draws one column at `wram_scratch`. |

`bg2_draw_row_at` and `bg2_draw_column_at` are used by the BG2 scroll states that redraw the whole layer ([camera.md](camera.md)).

## Callers

`stage_load_at_checkpoint` ([game_modes.md](game_modes.md)) calls `stage_layout_load`, then `bg1_draw_screen` and `bg2_draw_screen`.
