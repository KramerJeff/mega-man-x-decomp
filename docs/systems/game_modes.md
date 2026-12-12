# Game modes

The whole game runs in task 0 (see `task_scheduler.md`). After `boot_task` finishes the start-up screens it jumps to `main_task_loop`. That loop handles everything before the player starts a game: the opening, the title screen, the demo and the title menu. Choosing GAME START or PASSWORD jumps to a second loop, `play_loop`, which handles everything in a game and never returns to the first one, except after the ending.

All routines are in bank $00. Every state value is a table index, so it goes up in steps of 2.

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

`opening_scene_run` runs its own loop until the object at $0E68 sets its byte $35. It loads scene $23 into `wram_level_id` and moves objects through a 3-state table at $A652. It times its steps from $1F3C, which a control code in `text_box_task`'s messages adds one to. Holding any button skips to the last state. When it ends, `attract_title_screen` runs.

`opening_scene_run` and `weapon_get_scene` are built the same way: an object at $0E68, a 3-state table, and identical second and third states. They are probably one shared scripted-scene engine.

`attract_title_screen` steps:

| Step | Routine | What it does |
| --- | --- | --- |
| 0 | `title_screen_setup` $8CE1 | Loads graphics and palettes, sets layers and colour math, starts a $05A0-frame timer in $D7, fades in. |
| 2 | $8D95 | Two layers (objects at $0BA8 and $0E68) slide in. Each runs a 6-state table at $8DED. |
| 4-6 | $8EEF, $8F3F | Load HDMA tables, then grow $0BAC and $0BAF by 2 and 4 a frame up to $01C0. |
| 8-A | $8F7A, $8F91 | Reset them and shrink $0BAC by 8 a frame; at the end play sound $2D. |
| C-10 | $8FAC, $8FC4, $8FE8 | Fade the fixed colour to white and back (the flash). Prints text 1. |
| 12, 14 | $9003 | Do nothing (not used). |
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
| 2 | `play_stage_intro` $9579 | Boss intro, 12 steps on `wram_play_step` ($D3), table $958E. |
| 4 | `play_stage` $9976 | Playing a stage, 7 steps on $D3, table $997B. |
| 6, 8 | $9D52, $9D53 | `RTS` only. Not used. |
| A | `play_game_over` $9D54 | Fades out, shows `password_display_screen` ($EFBE), sets lives to 2 and goes back to sub 0. |

`play_stage_intro` steps: step 0, `stage_intro_check` ($95A6), skips to step $16 if the stage is the intro stage, a Sigma stage (9 or more), or a Maverick already beaten. It then sets $1FA0. Otherwise steps 2-$14 show the boss intro. Step $16, `stage_load` ($991B), loads the stage's graphics and goes to sub 4.

`play_stage` steps:

| Step | Routine | What it does |
| --- | --- | --- |
| 0 | `stage_start` $9989 | Sets up the stage at the current checkpoint and scrolls the screen in. |
| 2 | `stage_ready` $9A30 | Fades in and shows READY until it finishes. |
| 4 | `stage_play_frame` $9A6A | One frame of play: input, objects, camera, sprites. Health 0 goes to step 6; $1F23 set goes to step 8; $1F7F bit 7 goes to step $C; $1F24 runs the pause menu (`pause_menu_frame`, $C424). |
| 6 | `stage_player_dead` $9B23 | Waits for the death to finish ($1F0B). With lives left, takes one and restarts sub 4; otherwise goes to game over (sub $A). |
| 8 | `stage_clear_wait` $9B70 | Keeps running until $1F23 bit 7 is set, then goes to step $A. On a PAL console it restarts the game through `reset_init` instead. |
| A | `stage_clear` $9B8D | 5 sub-steps on `wram_play_substep` ($D4), table $9B92. Shows `weapon_get_scene` ($AB9A) after a Maverick's first defeat and `password_display_screen` ($EFBE). Then goes back to stage select unless all eight Mavericks are beaten. The first time they are, it loads stage 9 and runs it as a scene in sub-steps 4 and 6 ($9CC2, $9D00), then sets stage 8 and goes back to stage select. When $1F7B is 4 it runs a scene ($A028), sets $1F7F to 1 and loads stage 0 (step $16 of sub 2). |
| C | `stage_go_to_ending` $9D36 | Fades out and jumps to `ending_loop` ($A50A), which runs an 8-state table at $A528. |

`stage_clear` sub-step 8 ($9CB7) waits, fades out and jumps back to `main_task_loop`. The code that enters it ($9C8B) is not reached yet.

## Tasks used by these states

| Slot | Task | Start routine | What it does |
| --- | --- | --- | --- |
| 1 | `stage_gfx_load_task` $B091 | `stage_gfx_load_task_start` $B075 (`_long` $B071) | For the stage in `wram_level_id` and the part in $1F08, decompresses each graphics set in a list (table $ACEE) with `decompress_task` and queues it for VRAM. $40 is non-zero while it runs. |
| 1 | `gfx_list_load_task` $B38D | `gfx_list_load_task_start` $B374 (`_long` $B370) | Same, for a list picked by $F1 (table $F56F). |
| 2 | `stage_vram_upload_task` $B436 | `stage_vram_upload_task_start` $B41A (`_long` $B416) | For the stage and the part in $1F09, DMAs ROM data to VRAM at most $400 bytes per frame (table $A1D5), then loads a palette. |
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
| | $D7 | Timer used by many states |
| | $1F23 | Stage-exit flag; bit 7 means the stage is over |
| | $1F24 | Pause request; bit 7 and bit 0 force a stage exit |
| | $1F7F | Set to 1 after the Sigma stages; bit 7 starts the ending |
| | $1F9B | Non-zero once the intro stage is done |
| | $1FA0 | Non-zero when no boss intro was shown, so no weapon get scene |
| | $7F:8400 | Demo playback state; 4 means the demo data ended |

## Still unreached

The trace stops at these indirect jumps (see `COVERAGE.md`):

- $00:80E6: the scheduler's `JMP ($32,X)`. Leave it.
- $00:A715: `opening_scene_run` state 2's 14-entry table at $A72F.
- $00:ACC2: a table inside `weapon_get_scene`.
- $00:E060: a second use of the 9-entry table at $DF08.
- $00:D2CD, $D342, $D359, $D380, $D3AB, $D3CC, $D437, $D48A, $D4E7, $D544: object-type dispatch for the object lists at $1928 and up. Each table entry points at a 5-byte `JSL` + `RTS` stub into banks $81-$83. They will open most of the object code.
- $01:8007, $03:80E3: object state tables in banks $01 and $03.
- $04:932C, $04:9490, $04:9600: large byte-indexed tables with 16-bit X in bank $04. Many entries point at one default handler, $977A.

Not yet looked at: the boss intro steps 2-$14 ($9721-$9905), the stage select states, the pause menu, the password screens and the ending.
