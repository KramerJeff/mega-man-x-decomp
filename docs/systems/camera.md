# Camera and BG2 scroll

The camera object scrolls BG1 and a second object scrolls BG2. Both sit outside the slot lists. Both use the object layout of [objects.md](objects.md) (+$01 state, +$05 X, +$08 Y, +$22/+$24 position last frame), and `objects_update_all` runs them every frame unless `wram_obj_skip_player` is set. The code is in `engine/camera.asm` ($00:DDDB-$00:E2BB).

| Object | Base | Update | Scroll it feeds |
| --- | --- | --- | --- |
| Camera | $1E48 | `camera_update` ($DDDB) | BG1 (`wram_camera_x`, `wram_camera_y`, $B4/$B6) |
| BG2 scroll | $1E88 | `bg2_scroll_update` ($DEDB) | BG2 (`wram_bg2_hscroll`, `wram_bg2_vscroll`, $B8/$BA) |

The camera's position is `wram_obj_camera_x` ($1E4D) and `wram_obj_camera_y` ($1E50); its position last frame is `wram_camera_prev_x` ($1E6A) and `wram_camera_prev_y` ($1E6C). The BG2 object's position is `wram_bg2_camera_x` ($1E8D) and `wram_bg2_camera_y` ($1E90), its state `wram_bg2_camera_state` ($1E89).

The stage select, the password screens and the final scene also point D at $1E48 and use it for their own state, so these names only hold while a stage runs.

## Camera

`camera_update` points D at $1E48 and:

1. Runs the state from the table at $DE13 (state 4 is `camera_state_frozen`, $DE3F, a lone `RTS`).
   - `camera_state_init` ($DE19), state 0: saves the position in +$22/+$24, copies the area limits +$0E, +$10, +$12, +$14 to +$16, +$18, +$20, +$26, sets +$0A to 2 and the step limit +$0C to 8, and goes to state 2.
   - `camera_state_follow` ($DE40), state 2: saves the position, then `camera_follow_player_y` ($DEBC) and `camera_follow_player_x` ($DE9D) move the camera so the player stays inside a dead zone (+$28-+$2A below the camera top, +$2C-+$2E right of its left edge). `camera_limit_step_x` ($DE7E) and `camera_limit_step_y` ($DE5F) cap the move at +$0C pixels a frame either way, and `camera_clamp_to_area` ($E0DE) ends the state.
   - `camera_clamp_to_area` keeps X between +$0E and +$10 and Y between +$12 and +$14. At the left or right limit it also pushes the player back inside the screen (8 pixels from the edge). When the camera sits at the bottom limit and the player, still alive, is more than $100 pixels below the camera top, it writes $7F to $0BCE and calls `player_take_damage` ($04:9F2F, [objects.md](objects.md)), which kills the player.
2. If bit 0 of +$30 is set, `camera_shake_x` ($E153); if bit 1, `camera_shake_y` ($E184). Each counts +$31 (or +$32) down to the end of the shake, flips a sign bit every +$36 (+$37) frames and adds +$3A (+$3B) to the position on alternate halves. At the end it clears its bit of +$30.
3. Runs `camera_approach_target_bounds` ($E1B5), stepping active area limits +$0E/+$10/+$12/+$14 toward target bounds +$16/+$18/+$20/+$26 by +$0A pixels a frame while keeping the player inside the dead zone.
4. If +$00 is set, `bg1_draw_scroll_edges` ([bg_draw.md](bg_draw.md)).
5. Copies X and Y to the BG1 scroll shadows.

## BG2 scroll

`bg2_scroll_update` points D at $1E88, saves the position to +$22/+$24 unless +$12 is set, runs the state from the 9-entry table at $DF08, draws new edges with `bg2_draw_scroll_edges` if +$00 is set, and copies X and Y to the BG2 scroll shadows.

| State | Routine | What it does |
| --- | --- | --- |
| 0 | `bg2_scroll_state_init` $DF1A | Goes to state 2. |
| 2 | `bg2_scroll_state_parallax` $DF23 | Parallax: `bg2_parallax_y` and `bg2_parallax_x` (half the camera position plus +$0A / +$0C), then `bg2_scroll_limit_step`. |
| 4 | `bg2_scroll_state_offset` $DFB4 | Camera position plus +$0A / +$0C, then `bg2_scroll_limit_step`. |
| 6 | `bg2_scroll_state_slide_in` $DFDA | Slide in: `bg2_scroll_slide_in_init` ($DFE3) saves Y in +$1C and adds $100, then `bg2_scroll_slide_in_step` ($DFF2) moves up 16 pixels a frame until it is back, returns to the state saved in +$03 and clears `wram_bg2_slide_active` ($1F27). |
| 8 | `bg2_scroll_state_redraw_rows` $E036 | `bg2_scroll_redraw_rows_init` ($E03F) snapshots the position; `bg2_scroll_redraw_rows_step` ($E04E) redraws the layer one row a frame (`bg2_draw_row_at`) while running the state saved in +$03, for 16 rows ($100 pixels), then returns to that state. |
| $A | `bg2_scroll_state_redraw_columns` $E077 | `bg2_scroll_redraw_columns_init` ($E082) clears +$00, then `bg2_scroll_redraw_columns_step` ($E095) redraws one column a frame (`bg2_draw_column_at`) across $200 pixels; `bg2_scroll_redraw_columns_track` ($E0B6) sets X to (camera X AND $1FF) + +$0A and Y to camera Y + +$0C. |
| $C | `bg2_scroll_state_frozen` $DF22 | Nothing. |
| $E | `bg2_scroll_state_parallax_x` $DFC7 | Parallax X, camera Y plus +$0C, then `bg2_scroll_limit_step`. |
| $10 | `bg2_scroll_state_parallax_y` $DFCC | Camera X plus +$0A, parallax Y, then `bg2_scroll_limit_step`. |

`bg2_scroll_limit_step` ($DF29) compares the new X and Y with the position last frame (+$22/+$24). A change below 16 pixels is kept. A change of 16 to $107 pixels is cut to 16. A change of $108 or more is taken as a wrap and $100 is taken off it (added for a negative change).

Entry points used by other banks:

- `bg2_scroll_slide_in_long` ($E018) / `bg2_scroll_slide_in` ($E01C): saves the current state in +$03 (unless it is already 6), sets state 6 and sub-state 0, and sets `wram_bg2_slide_active` to 6.
- `bg2_scroll_stop_long` ($E008): state $C, +$12 = $0C, and clears +$00, so BG2 stops moving and stops drawing edges.
- `bg2_parallax_x` ($E0CA), `bg2_parallax_y` ($E0D4): the parallax helpers above.

`bg2_scroll_sync_object` ($D547) runs between the two updates. If `wram_bg2_anchor_object` ($1F2E) holds an object address, it sets the BG2 position so that the layer keeps the offset at the object's +$12/+$14 from the object, then clears $1F2E. Some object handler stores its own address there to drag BG2 along.

`boss_intro_scroll_y` ([game_modes.md](game_modes.md)) moves both objects' Y directly during a boss intro.
