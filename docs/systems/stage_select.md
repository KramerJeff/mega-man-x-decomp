# Stage select

The menu where the player picks a Maverick or the Sigma stages. `stage_select_frame` ($BCBB) runs once a frame from `play_stage_select` ([game_modes.md](game_modes.md)). It points D at $1E48 (the camera object's RAM, free during the menu) and jumps on +$01 through the table at $BCD9. The code is in `engine/stage_select.asm` ($BCBB-$C41A). Offsets below are from $1E48.

| State | Routine | What it does |
| --- | --- | --- |
| 0 | `stage_select_init` ($BCE1) | Clears the menu bytes, sets the cursor (+$1D) from `wram_level_id` (1 if it is 0; 9 when +$1E says the Sigma entry is open), loads palettes, draws the panels with `vram_tilemap_rect_queue_long`, and builds the HDMA tables. |
| 2 | `stage_select_state_open` ($BE00) | Rebuilds the HDMA table each frame; every 3 frames counts +$0F down and moves the panels with `stage_select_hdma_scroll_set`. At 0 it shows BG1-BG3 and objects ($17), frees the four HDMA channel records it took and goes to state 4. |
| 4 | `stage_select_state_input` ($BE34) | Cursor input (`stage_select_move_cursor`, $BF36; the routine at $C0B3 has not been studied). B or Y (bits 7 and 6 of `wram_pad1_pressed_hi`) runs `stage_select_confirm`. |
| 6 | `stage_select_state_chosen` ($BE52) | The chosen stage: 11 sub-states (`stage_select_chosen_init` $BE71 plays sound $2D and queues $F6, `stage_select_chosen_flash_white` $BE85 and `stage_select_chosen_restore_palette` $BEBC flash the palette white, `stage_select_chosen_start_close` $BEEA and `stage_select_chosen_close_step` $BF09 close the panels via HDMA). |

The cursor is +$1D: 1-8 for the eight Mavericks, 9 for the Sigma stages. `data_069B79` and `data_069B82` give the cursor's screen position for each value.

## Choosing a stage

`stage_select_confirm` ($BFD2) jumps through the table at $BFDE by the cursor grid position (+$07 × 4 + +$04) and lands on one of 16 entries (index = (+$07 × 4 + +$04), words in grid order). Eight are two-instruction level entries that load a level number and branch to `stage_select_set_level` ($C043):

| Entry | Level |
| --- | --- |
| `stage_select_pick_level_1` $C023 | 1 |
| `stage_select_pick_level_8` $C027 | 8 |
| `stage_select_pick_level_3` $C02B | 3 |
| `stage_select_pick_level_4` $C02F | 4 |
| `stage_select_pick_level_5` $C033 | 5 |
| `stage_select_pick_level_7` $C037 | 7 |
| `stage_select_pick_level_6` $C03B | 6 |
| `stage_select_pick_level_2` $C03F | 2 |

The other eight are not level entries. Entry 0 (`stage_select_cell_0`, $BFFE), entry 3 (`stage_select_cell_3`, $C04F) and entry 12 (`stage_select_cell_12`, $C08A) are the non-level cells: each redraws the cursor, queues a tilemap rectangle and the cursor sound ($27), and does nothing when +$03 already equals 0, 2 or 4 respectively. Entries 5, 6, 9 and 10 all go to `stage_select_cell_center` ($C075): with +$03 at 0 it takes the Sigma path if +$1D is 9 and `stage_select_set_level` otherwise, and with any other +$03 it returns. Entry 15 is `stage_select_pick_sigma_level`.

`stage_select_set_level` stores A in `wram_level_id`, moves to the next state and sets +$15. `stage_select_pick_sigma_level` ($C0A5) stores 9 + `wram_sigma_progress` ($1F7B) instead, if +$1E is set. [stage_banks.md](stage_banks.md) lists the level numbers.

## Panels and HDMA

| Routine | Address | What it does |
| --- | --- | --- |
| `stage_select_init_beaten_hdma` | $C126 | Builds the beaten-boss bitmask in +$0D from `wram_weapon_energy+1` bit 6 via `data_069B8B`, configures the window-mask HDMA channel, and increments +$1E when all 8 bosses are beaten ($FF). |
| `stage_select_init_windows` | $C1E9 | Configures main/sub screen layers, `W12SEL`/`W34SEL`/`WOBJSEL`, color math shadows, and `wram_coldata_*` to $08. |
| `stage_select_update_center_mask` | $C21B | Sets +$0E to $10 when +$03 is 0, the cursor is not 9, and the cursor's boss bit in +$0D is set; clears +$0E otherwise. |
| `stage_select_redraw_cursor` | $C234 | Redraws two panels with `vram_tilemap_rect_queue_long`: number 2 × (+$03 + 1) and number 2 × A, and keeps A as the new +$03. |
| `stage_select_hdma_table_build` | $C177 | Writes an indirect HDMA table into `wram_hdma_table_next`: line counts $10, $30, $30, $30, $30, $10, 0 with pointers into bank $06 ($9BA3, then $9BA7 or $9BB7 plus offsets picked by 2-bit fields of +$0D and by +$0E). |
| `stage_select_hdma_scroll_set` | $C2E9 | Fills the two indirect tables at $7F:D000 and $7F:D100 with `A × 32 + $9EA2` and `A × 16 + $9FA2` ([bank_06.md](bank_06.md)). |
| `stage_select_hdma_channels_add` | $C35F | Takes four free HDMA channel records and copies their setup from bank $06 with `MVN`, then fills the line count bytes of the $7F:D000/$7F:D100 tables with $90. |

## Cursor and marker objects (bank $01)

Both are in `menus/stage_select.asm`.

`stage_select_cursor_update` ($01:8000) runs the cursor object at $0E68 with D = $0E68; `stage_select_state_chosen` and the input state call it every frame. Its first state, `stage_select_cursor_init` ($01:8021), sets the attributes and starts animation 0. After that, in `stage_select_cursor_move` ($01:803D), whenever $1E4C or $1E4F differs from the camera's last position, it puts the object at the X from `data_06A6B6` + $1E4C and the Y from `data_06A6BA` + $1E4F, snaps it to ($80, $70) with animation 1 when it is within $20 of that point, and otherwise starts animation 0. It then advances the animation and updates visibility.

`stage_select_marker_update` ($01:808F) runs the marker object at $1428 (animation $40 script 2): when `$1E4B == 2` and `data_06A6BE[row*4+col]` is non-negative, it places the marker at `(data_06A6CE[idx], data_06A6D6[idx])`, updates visibility, and advances its animation.
