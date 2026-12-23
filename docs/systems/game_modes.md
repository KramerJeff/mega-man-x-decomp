# Game modes

The game's top-level state machines: the attract and title loop, and the play loop. All routines are in bank $00.

The whole game runs in task 0 (see [task_scheduler.md](task_scheduler.md)). After `boot_task` finishes the start-up screens it jumps to `main_task_loop`. That loop handles everything before the player starts a game: the opening, the title screen, the demo and the title menu. Choosing GAME START or PASSWORD jumps to a second loop, `play_loop`, which handles everything in a game and never returns to the first one, except after the ending.

Every state value is a table index, so it goes up in steps of 2.

## Start-up (`boot_task`, $852C)

Runs once before the mode loop:

1. If the console reports PAL (bit 4 of $213F), shows a two-part warning screen.
2. On a cold boot ($7E:FFFF is 0) shows a screen for two seconds, uploads the sound program and sets $7E:FFFF.
3. Compares the ROM header with a copy at $7E:FFA0. If they differ (first power-on), it copies default settings from $86:EE20 to $7E:FFC0.
4. Shows the Capcom logo with a colour flash, then goes to `main_task_loop`.

## Level 1: `main_task_loop` ($8C4E)

Each frame calls the handler for `wram_game_mode` ($38) from the table at $8C60 and yields.

| Mode | Handler | What it is |
| --- | --- | --- |
| 0 | `game_mode_attract` $8C64 | Opening, title screen and demo |
| 2 | `game_mode_title_menu` $91AA | GAME START / PASSWORD / OPTION MODE menu |

In mode 0, pressing Start in any sub-mode except 0 plays sound $F1 and switches to mode 2.

### Mode 0: attract, by `wram_game_submode` ($39), table $8C85

| Sub | Routine | What it does |
| --- | --- | --- |
| 0 | `attract_init` $8C8D | Clears VRAM, OAM and HDMA. Goes to sub-mode 2. |
| 2 | `attract_opening_scene` $8CAE | Jumps to `opening_scene_run` ($A638). |
| 4 | `attract_title_screen` $8CB1 | The title screen, 12 steps on `wram_game_mode_step` ($3A), table $8CC9. |
| 6 | `attract_demo` $9074 | A recorded demo of play. |

`opening_scene_run` is described in [scenes.md](scenes.md). It times its steps from $1F3C, which a control code in `text_box_task`'s messages adds one to ([text_box.md](text_box.md)). When it ends, `attract_title_screen` runs.

`attract_title_screen` steps:

| Step | Routine | What it does |
| --- | --- | --- |
| 0 | `title_screen_setup` $8CE1 | Loads graphics and palettes, sets layers and colour math, starts a $05A0-frame timer in $D7, fades in. |
| 2 | `title_screen_slide_in` $8D95 | Two layers (objects at $0BA8 and $0E68) slide in. `title_layer_update` ($8DE8) runs each one's 6-state table at $8DED. |
| 4-6 | `title_screen_hdma_setup` $8EEF, `title_screen_grow` $8F3F | Load HDMA tables, then grow $0BAC and $0BAF by 2 and 4 a frame up to $01C0. |
| 8-A | `title_screen_shrink_setup` $8F7A, `title_screen_shrink` $8F91 | Reset them and shrink $0BAC by 8 a frame; at the end play sound $2D. |
| C-10 | `title_flash_setup` $8FAC, `title_flash_brighten` $8FC4, `title_flash_darken` $8FE8 | Fade the fixed colour to white and back (the flash). Prints text 1. |
| 12, 14 | `title_screen_step_none` $9003 | Do nothing (not used). |
| 16 | `title_screen_wait_for_demo` $9004 | Counts $D7 down, then picks one of two demos (index at $7E:FFC7, flipped each time), copies its data to $7F:8406 and goes to sub-mode 6. |

`attract_demo` steps on $3B, table $90AC:

| Step | Routine | What it does |
| --- | --- | --- |
| 0 | `demo_start` $90B2 | Sets up the stage and scrolls the screen in, then fades in. |
| 2 | `demo_play` $9102 | One frame of normal play, fed from the demo data. Goes to step 4 when the data ends ($7F:8400 = 4) or X dies. If $1F23 bit 7 (stage exit) is set, goes straight to `demo_exit`. |
| 4 | `demo_finish` $917C | Keeps the stage running without input until it ends. |

`demo_exit` ($9195) clears $39-$3C, kills tasks 3 and 4 and fades out. The next frame starts mode 0 again at sub-mode 0.

### Mode 2: title menu, by `wram_game_submode` ($39), table $91AF

| Sub | Routine | What it does |
| --- | --- | --- |
| 0 | `title_menu_init` $91B5 | Kills tasks 1-4, fades out, draws the menu (texts 4 and $10), puts the X cursor sprite on screen, fades in. |
| 2 | `title_menu_input` $9271 | Up, Down and Select move `wram_title_menu_selection` ($3C, 0-2). Start goes to sub-mode 4. With no input for a while ($3B counts down from $FF, or from $F0 after a move), goes back to mode 0. |
| 4 | `title_menu_confirm` $92D4 | Waits a moment, fades out, then runs the choice from the table at $9319. |

| Choice | Routine | Goes to |
| --- | --- | --- |
| 0 GAME START | `title_menu_game_start` $931F | `play_loop_start`, a new game |
| 1 PASSWORD | `title_menu_password` $932B | `password_entry_screen` ($EE85), then `play_loop` at state 2 |
| 2 OPTION MODE | `title_menu_option_mode` $934F | `option_mode_screen` ($EA07), then mode 0 |

`wram_title_intro_timer` ($3B) is reused: it is the idle timer in the menu and the step number in the demo.

## Level 2: `play_loop` ($94D9)

`play_loop_start` ($94D1) clears $D1-$D4. `play_loop` then calls the handler for `wram_play_state` ($D1) from the table at $94E3 each frame and yields. It never returns.

| State | Routine | What it does |
| --- | --- | --- |
| 0 | `play_new_game_init` $94E7 | Clears progress ($1F7A-$1F7F, $1F82-$1F86, $1F99, $1F9B, $1F9C), sets lives to 2 and max health to $10, goes to state 2. |
| 2 | `play_in_game` $953F | Dispatches on `wram_play_substate` ($D2), table $9544. |

### `wram_play_substate` ($D2)

| Sub | Routine | What it does |
| --- | --- | --- |
| 0 | `play_stage_select` $9550 | If the intro stage is not done yet ($1F9B is 0), picks stage 0 and goes to sub 2. Otherwise runs `stage_select_frame` ($BCBB) each frame. |
| 2 | `play_stage_intro` $9579 | Boss intro, 12 steps on `wram_play_step` ($D3), table $958E (`jtbl_00958E`). |
| 4 | `play_stage` $9976 | Playing a stage, 7 steps on $D3, table $997B. |
| 6, 8 | `play_substate_unused_6` $9D52, `play_substate_unused_8` $9D53 | `RTS` only. Not used. |
| A | `play_game_over` $9D54 | Fades out, shows `password_display_screen` ($EFBE), sets lives to 2 and goes back to sub 0. |

`play_stage_intro` steps: step 0, `stage_intro_check` ($95A6), skips to step $16 if the stage is the intro stage, a Sigma stage (9 or more), or a Maverick already beaten. It then sets $1FA0. Otherwise steps 2-$14 show the boss intro. Step $16, `stage_load` ($991B), loads the stage's graphics and goes to sub 4.

| Step | Routine |
| --- | --- |
| 2 | `boss_intro_step_2_wait_flash` $9721 |
| 4 | `boss_intro_step_4_fade_white` $974D |
| 6 | `boss_intro_step_6_show_boss` $976D |
| 8 | `boss_intro_step_8_fade_back` $97A7 |
| A | `boss_intro_step_a_scroll_accel` $97D6 |
| C | `boss_intro_step_c_scroll_decel` $9808 |
| E | `boss_intro_step_e_show_name` $9828 |
| 10 | `boss_intro_step_10_clear_bar` $9899 |
| 12 | `boss_intro_wait_exit` $98F2 |
| 14 | `boss_intro_wait_end` $9905 |

`play_stage` steps:

| Step | Routine | What it does |
| --- | --- | --- |
| 0 | `stage_start` $9989 | Sets up the stage at the current checkpoint and scrolls the screen in. |
| 2 | `stage_ready` $9A30 | Fades in and shows READY until it finishes. |
| 4 | `stage_play_frame` $9A6A | One frame of play: input, objects, camera, sprites. Health 0 goes to step 6; $1F23 set goes to step 8; $1F7F bit 7 goes to step $C; $1F24 runs the pause menu (`pause_menu_frame`, $C424). |
| 6 | `stage_player_dead` $9B23 | Waits for the death to finish ($1F0B). With lives left, takes one and restarts sub 4; otherwise goes to game over (sub $A). |
| 8 | `stage_clear_wait` $9B70 | Keeps running until $1F23 bit 7 is set, then goes to step $A. On a PAL console it restarts the game through `reset_init` instead. |
| A | `stage_clear` $9B8D | 5 sub-steps on `wram_play_substep` ($D4), table $9B92. Shows `weapon_get_scene` ($AB9A) after a Maverick's first defeat and `password_display_screen` ($EFBE). Then goes back to stage select unless all eight Mavericks are beaten. The first time they are, it loads stage 9 and runs it as a scene in sub-steps 4 and 6 (`stage_clear_scene_scroll_in` $9CC2, `stage_clear_scene_play` $9D00), then sets stage 8 and goes back to stage select. When `wram_sigma_progress` ($1F7B) is 4 it runs `final_stage_clear_scene` ($A028, [scenes.md](scenes.md)), sets $1F7F to 1 and loads stage 0 (step $16 of sub 2). |
| C | `stage_go_to_ending` $9D36 | Fades out and jumps to `ending_loop` ($A50A), which runs an 8-state table at $A528. |

`stage_clear` sub-steps (`jtbl_009B92`): 0 is `stage_clear_fade_music` ($9B9C), 2 is `stage_clear_show_scenes` ($9BAD), 4 and 6 are the stage 9 scene above, and 8 is `stage_clear_return_to_title` ($9CB7), which waits, fades out and jumps back to `main_task_loop`. The code that enters sub-step 8 ($9C8B) is not reached yet.

## Helpers

| Routine | Address | What it does |
| --- | --- | --- |
| `boot_check_skip` | $86AC | During the start-up screens: if `wram_level_id` is 0 and any of the top four buttons of either pad byte is held, stores them in `wram_level_id` (used here as a skip flag), stops all sound and returns 1. The PAL warning and Capcom logo loops call it to end early. |
| `title_gfx_load` | $935D | Palettes $12 and $2E, graphics lists $26 and $28 and DMA list $12, with a yield after each. `title_screen_setup` and `demo_start` call it. |
| `palette_darken` | $93B8 | Darkens 32 colours of `wram_palette_buffer` from X by the amount in $E1: subtracts it from each of the red, green and blue fields, clamped at 0. |
| `title_layer_palette_load` | $9416 | Loads palette $C4 to colour 0 or $20 (by the title layer's +$0F) and darkens it by the layer's +$03. |
| `title_screen_wait_logo` / `title_screen_anim_idle` | $8E3D / $8ED6 | Title screen animation states in `jtbl_008DED` (countdown to state 4; idle `RTS`), alongside `title_screen_anim_init` ($8DF9), `title_screen_anim_move` ($8E4C), `title_screen_anim_fade_in` ($8EB9) and `title_screen_anim_fade_out` ($8ED7). |
| `player_slot_clear` | $9381 | Zeroes the player slot `$0BA8-$0C37`. |
| `title_screen_tilemap_shift_palette` | $9390 | Adds `$0800` to the palette bits of nonzero words in `$7F:0000-$7F:07FF` (`title_screen_setup`). |
| `title_screen_build_hdma_vscroll` | $945C | Fills `$7F:D000` HDMA vertical scroll table from `wram_player_x_sub`/`wram_player_y_sub` (`title_screen_hdma_setup`). |
| `boss_intro_wait_exit` | $98F2 | Counts down `$D7` and advances `wram_play_step` to `$14` (`jtbl_00958E`). |
| `stage_clear_fade_music` | $9B9C | State 0 of `stage_clear` (`jtbl_009B92`): clears `$1F82`, queues `apu_queue_command_f6` (2), sets `$D7 = $3C`. |
| `weapon_energy_clear_all` | $9EEB | Zeroes all nine `wram_weapon_energy` words (`play_new_game_init`). |
| `weapon_energy_refill_all_owned` | $9EF9 | Refills every owned weapon (bit 6 set) in `wram_weapon_energy` to `$DC00`. |
| `boss_intro_palette_backup` / `boss_intro_palette_restore` | $A003 / $A014 | Copies sprite palette 5 (`wram_palette_buffer+416`) to/from palette 6 (`+448`) around the boss intro. |
| `boss_intro_wait_end` | $9905 | Last boss intro step ($14): counts `wram_state_timer` down or ends on a button, then goes to step $16 and fades out. |
| `boss_intro_objects_update` | $9F68 | The boss intro's object step: the $1928 list, `camera_update` and `bg2_scroll_update`. |
| `boss_intro_scroll_y` | $9F76 | Moves the camera and BG2 objects vertically during the boss intro. |
| `stage_load_at_checkpoint` | $9D9E | Clears the graphics set tables, loads the stage's palettes, layout (`stage_layout_load`) and solid tiles, places the cameras at the checkpoint ([checkpoint.md](checkpoint.md)) and draws both layers ([bg_draw.md](bg_draw.md)). `stage_start` and `demo_start` use it. |
| `stage_check_pause` | $9E68 | Opens the pause menu ([pause_menu.md](pause_menu.md)). |
| `shots_push_off_screen` | $9F0F | Walks all 32 entries of sprite lists 1 and 2 (`wram_sprite_lists`+64 and +128, numbered as in [oam.md](oam.md)); for every object there that is a player shot ($1228-$1427) or in the $0C98 list, sets its X to camera X + $180, off the right of the screen. `stage_play_frame` and `demo_play` run it when the pause menu closes with bit 6 of `wram_pause_request` set (they also set the player's +$0E to 1 then). |
| `weapons_all_owned` | $9FEB | Builds a byte with one bit per Maverick weapon owned (bit 6 of the high byte of each `wram_weapon_energy` word, slots 7 down to 0) and compares it with $FF, so Z is set when all eight are owned. `stage_intro_check` ANDs the byte with `data_0688CD` by level to skip the intro of a beaten Maverick; `stage_clear` uses Z. |

## Tasks used by these states

| Slot | Task | Start routine | What it does |
| --- | --- | --- | --- |
| 1 | `stage_gfx_load_task` $B091 | `stage_gfx_load_task_start` $B075 (`_long` $B071) | For the stage in `wram_level_id` and the part in $1F08, decompresses each graphics set in a list (table $ACEE) with `decompress_task` and queues it for VRAM. $40 is non-zero while it runs. |
| 1 | `gfx_list_load_task` $B38D | `gfx_list_load_task_start` $B374 (`gfx_list_load_task_start_long` $B370) | Same, for a list picked by $F1 (table $F56F). |
| 2 | `stage_vram_upload_task` $B436 | `stage_vram_upload_task_start` $B41A (`stage_vram_upload_task_start_long` $B416) | For the stage and the part in $1F09, DMAs ROM data to VRAM at most $400 bytes per frame (table $A1D5), then loads a palette. |
| 3 | `text_box_task` $E6B1 | `text_box_task_start` $E9D8 (JSL) | Prints message A (script table at $84:C890) to BG3 one character at a time. |

## RAM

| Name | Address | Use |
| --- | --- | --- |
| `wram_game_mode` | $38 | Level 1 mode (0 or 2) |
| `wram_game_submode` | $39 | Level 1 sub-mode |
| `wram_game_mode_step` | $3A | Step inside a sub-mode |
| `wram_title_intro_timer` | $3B | Menu idle timer; demo step |
| `wram_title_menu_selection` | $3C | Menu cursor 0-2 |
| `wram_play_state` | $D1 | Level 2 state (0 or 2) |
| `wram_play_substate` | $D2 | Stage select, boss intro, stage, game over |
| `wram_play_step` | $D3 | Step inside a sub-state |
| `wram_play_substep` | $D4 | Step inside a step |
| `wram_level_id` | $1F7A | Stage: 0 intro, 1-8 Mavericks, 9 and up Sigma |
| `wram_lives` | $1F80 | Lives left |
| `wram_state_timer` | $D7 | Timer used by many states |
| `wram_stage_exit` | $1F23 | Stage-exit flag; bit 7 means the stage is over |
| `wram_pause_request` | $1F24 | Pause request; bit 7 and bit 0 force a stage exit ([pause_menu.md](pause_menu.md)) |
| | $1F7F | Set to 1 after the Sigma stages; bit 7 starts the ending |
| `wram_intro_stage_done` | $1F9B | Non-zero once the intro stage is done |
| `wram_boss_intro_skipped` | $1FA0 | Non-zero when no boss intro was shown, so no weapon get scene |
| `wram_demo_state` | $7F:8400 | Demo playback state; 4 means the demo data ended |

## Still unreached

- $00:80E6: the scheduler's `JMP ($32,X)`. Its index is set at run time, so the trace cannot resolve it (see `docs/COVERAGE.md`). Leave it.
- $00:9C8B: the code that enters `stage_clear` sub-step 8.

These indirect jumps have jump table hints: $00:A715 (`opening_scene_run` state 2, 14 entries at $A72F), $00:ACC2 (`weapon_get_scene`, 16 entries at $ACDC), $00:E060 (the 9-entry table at $DF08 again, indexed by $03), $01:8007 (2 entries at $801D), $03:80E3 (13 entries at $810F), and the bank $04 tile tables $04:932C, $04:9490, $04:9600 (64 entries each, index masked with `AND #$3F`).

## Related

Stage select: [stage_select.md](stage_select.md). Pause menu: [pause_menu.md](pause_menu.md). Option mode and password screens: [option_and_password.md](option_and_password.md). Opening, weapon get, final stage clear and ending: [scenes.md](scenes.md).
