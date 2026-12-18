# Camera and BG2 scroll

Two objects outside the slot lists move the screen. Both use the object layout of `objects.md` (+$01 state, +$05 X, +$08 Y, +$22/+$24 position last frame), and `objects_update_all` runs them every frame unless `wram_obj_skip_player` is set. The code is in `engine/camera.asm` ($DDDB-$E2BB).

| Object | Base | Update | Scroll it feeds |
| --- | --- | --- | --- |
| Camera | $1E48 | `camera_update` ($DDDB) | BG1 (`wram_camera_x`, `wram_camera_y`, $B4/$B6) |
| BG2 scroll | $1E88 | `bg2_scroll_update` ($DEDB) | BG2 (`wram_bg2_hscroll`, `wram_bg2_vscroll`, $B8/$BA) |

The camera's position is `wram_obj_camera_x` ($1E4D) and `wram_obj_camera_y` ($1E50); its position last frame is `wram_camera_prev_x` ($1E6A) and `wram_camera_prev_y` ($1E6C). The BG2 object's position is `wram_bg2_camera_x` ($1E8D) and `wram_bg2_camera_y` ($1E90), its state `wram_bg2_camera_state` ($1E89).

The stage select, the password screens and the final scene also point D at $1E48 and use it for their own state, so these names only hold while a stage runs.

## Camera

`camera_update` points D at $1E48 and:

1. Runs the state from the table at $DE13. State 0 ($DE19) saves the position, sets limits from the object's own fields and goes to state 2. State 2 ($DE40) follows the player: it moves toward `wram_player_x_pos`/`_y_pos` outside a dead zone (+$28-+$2E), at most +$0C pixels a frame, then clamps to the area limits ($E0DE).
2. If bit 0 of +$30 is set, `camera_shake_x` ($E153); if bit 1, `camera_shake_y` ($E184). Each counts +$31 (or +$32) down to the end of the shake, flips a sign bit every +$36 (+$37) frames and adds +$3A (+$3B) to the position on alternate halves. At the end it clears its bit of +$30.
3. Runs $E1B5 (area bounds, not studied).
4. If +$00 is set, `bg1_draw_scroll_edges` (`bg_draw.md`).
5. Copies X and Y to the BG1 scroll shadows.

## BG2 scroll

`bg2_scroll_update` points D at $1E88, saves the position to +$22/+$24 unless +$12 is set, runs the state from the 9-entry table at $DF08, draws new edges with `bg2_draw_scroll_edges` if +$00 is set, and copies X and Y to the BG2 scroll shadows.

| State | Routine | What it does |
| --- | --- | --- |
| 0 | $DF1A | Goes to state 2. |
| 2 | $DF23 | Parallax: `bg2_parallax_y` and `bg2_parallax_x` (half the camera position plus +$0A / +$0C), then the edge check at $DF29. |
| 4 | $DFB4 | Camera position plus +$0A / +$0C. |
| 6 | $DFDA | Slide in: saves Y in +$1C, adds $100, then moves up 16 pixels a frame until it is back; then returns to the state saved in +$03 and clears `wram_bg2_slide_active` ($1F27). |
| 8 | $E036 | Redraws the layer one row a frame (`bg2_draw_row_at`) while running the saved state, for 16 rows. |
| $A | $E077 | Redraws the layer one column a frame (`bg2_draw_column_at`), $200 pixels wide, with +$00 cleared. |
| $C | $DF22 | Nothing. |
| $E | $DFC7 | Parallax X, camera Y plus +$0C. |
| $10 | $DFCC | Camera X plus +$0A, parallax Y. |

Entry points used by other banks:

- `bg2_scroll_slide_in_long` ($E018) / `bg2_scroll_slide_in` ($E01C): saves the current state in +$03 (unless it is already 6), sets state 6 and sub-state 0, and sets `wram_bg2_slide_active` to 6.
- `bg2_scroll_stop_long` ($E008): state $C, +$12 = $0C, and clears +$00, so BG2 stops moving and stops drawing edges.
- `bg2_parallax_x` ($E0CA), `bg2_parallax_y` ($E0D4): the parallax helpers above.

`bg2_scroll_sync_object` ($D547) runs between the two updates. If `wram_bg2_anchor_object` ($1F2E) holds an object address, it sets the BG2 position so that the layer keeps the offset at the object's +$12/+$14 from the object, then clears $1F2E. Some object handler stores its own address there to drag BG2 along.

`boss_intro_scroll_y` (`game_modes.md`) moves both objects' Y directly during a boss intro.
