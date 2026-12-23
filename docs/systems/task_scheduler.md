# Task scheduler

The game runs its logic as up to seven cooperative tasks, each with its own small stack. A task runs until it calls a yield routine, which saves its stack pointer and hands control back to the scheduler. All routines are in bank $00 (`task_scheduler`, $00:8099, to `task_kill_mask`, $00:814E). The C port's version is described in [c_port.md](c_port.md).

## Task slots

Seven slots of 16 bytes sit in direct page at $30, $40, ... $90. Code reaches a slot with X = slot number times $10 and addresses like `$30,x`.

| Offset | Name (slot 0) | Meaning |
| --- | --- | --- |
| +0 | `wram_task_state` $30 | 0 free, 1 created, 2 sleeping, 3 running |
| +1 | `wram_task_timer` $31 | Frames left to sleep |
| +2 | `wram_task_start_addr` $32 | Address the task starts at |
| +4 | `wram_task_saved_sp` $34 | Stack pointer saved when the task yielded |
| +6 | `wram_task_stack_top` $36 | Stack pointer the task starts with |
| +8..+F | | Free for the task's own use (slot 0 keeps `wram_game_mode` $38, `wram_game_submode` $39, `wram_game_mode_step` $3A here) |

`reset_init` loads the stack tops from a table at $06:8067: $013F, $017F, $01BF, $01FF, $023F, $027F, $02BF. Each task gets 64 bytes. The scheduler itself uses the stack at $02FF.

`wram_current_task` ($A0) holds the X offset of the task that is running.

## The scheduler loop

`task_scheduler` ($8099):

1. Resets the stack to $02FF and sets 8-bit A and X.
2. Waits until `wram_game_run_flag` ($0B9D) is non-zero. NMI sets it to $FF, so this waits for the next frame.
3. Adds one to `wram_frame_counter_loading` ($0B9B).
4. Walks slots 0 to 5:
   - state 1: start the task (`task_scheduler_start_task`, $80DA). Mark it running, load its stack top into S and `JMP ($32,x)`. The task starts with 8-bit A and X.
   - state 2: count the timer down. When it reaches 0, resume the task (`task_scheduler_resume_task`, $80E9). Mark it running, load the saved stack pointer, pull P, Y and X and `RTS` back into the task just after its yield call.
   - anything else: skip.
5. After slot 5, clears `wram_game_run_flag`. This tells NMI that the frame's logic is done and it may upload graphics and sound.
6. Slot 6 is special: if it is created it starts; if it is in any later state it resumes at once, ignoring the timer. If slot 6 is free, the scheduler goes back to step 1.

When a task yields, control comes back into step 4 at the next slot.

So slots 0-5 run once per frame, in order. Slot 6 runs in the time left over before the next NMI.

## Routines

| Routine | Address | What it does |
| --- | --- | --- |
| `task_create` | $813B | X = slot offset, A (16-bit) = start address. Stores the address and sets state 1, timer 1. |
| `task_yield` | $8100 | Pushes X, Y, P, sets state 2 with timer 1, saves S, moves to the next slot. The task resumes next frame. |
| `task_sleep` | $810C | Same, but the timer is the low byte of A: the task sleeps that many frames. |
| `task_yield_if_frame_over` | $8121 | If NMI has already set `wram_game_run_flag`, yields one frame and restarts the scheduler at slot 0. Otherwise returns at once. Used by long jobs in slot 6. |
| `task_exit` | $80F8 | Frees the running slot and moves to the next one. Tasks end with `JMP task_exit`. |
| `task_kill` | $8147 | X = slot offset. Clears state and timer. |
| `task_kill_mask` | $814E | A = bit mask, bit 0 for slot 0 up to bit 6. Clears every slot whose bit is set. |

The saved P, Y and X are pushed with the task's own register widths, and `task_scheduler_resume_task` pulls them after restoring P, so they always match.

## Known tasks

| Slot | Start | Created by | Notes |
| --- | --- | --- | --- |
| 0 | `boot_task` $852C | `reset_init` | Start-up screens and setup, then jumps to `main_task_loop` |
| 1 | `stage_gfx_load_task` $B091 | `stage_gfx_load_task_start` $B075 (JSL wrapper $B071) | Loads a stage's graphics sets. See [game_modes.md](game_modes.md) |
| 1 | `gfx_list_load_task` $B38D | `gfx_list_load_task_start` $B374 (JSL wrapper $B370) | Loads a list of graphics sets |
| 2 | `stage_vram_upload_task` $B436 | `stage_vram_upload_task_start` $B41A (JSL wrapper $B416) | DMAs stage data to VRAM, $400 bytes a frame |
| 3 | `text_box_task` $E6B1 | `text_box_task_start` $E9D8 (JSL) | Prints a message to BG3 |
| 4 | `fade_in_task` $89C9 | `fade_in_task_start` $89BD | Runs `fade_in` then exits |
| 4 | `fade_out_task` $89DB | `fade_out_task_start` $89CF | Runs `fade_out` then exits |
| 6 | `decompress_task` $B25B | `decompress_task_start` $B23C | Decompresses data into $7F:0000 in the background |

`main_task_loop` ($8C4E) clears $38-$3C, then each frame calls the routine for `wram_game_mode` from the table at $8C60 and yields. The modes, and the second loop `play_loop` that runs a game, are in [game_modes.md](game_modes.md).

`fade_in` ($8973) and `fade_out` ($8995) step `wram_screen_brightness` by one every two frames using `task_sleep`.

`decompress_task` reads a 6-byte header from a table at $00:F6F7 picked by $98. The data is groups of a control byte, a fill byte and up to eight literal bytes; each control bit chooses a literal or the fill byte. It calls `task_yield_if_frame_over` every 32 groups, clears `wram_decompress_busy` ($F4) and exits when done. `decompress_task_start` sets that flag.

## Creating and switching

- Create: put the slot offset in X and the start address in A, call `task_create`. The task starts on the scheduler's next pass.
- Switch: the task calls `task_yield` or `task_sleep`. Its registers go on its own stack, S goes into the slot, and the scheduler moves on. Later the scheduler puts S back, pulls the registers and returns into the task.
- Finish: `JMP task_exit`, or another task calls `task_kill` or `task_kill_mask`.

## Data bank across a switch

The yield routines save X, Y and P, and the scheduler never sets the data bank, so a task resumes with the bank of the task that yielded before it. `task_scheduler_resume_tail` ($80F5) is the `PLY`/`PLX`/`RTS` tail right after the `PLP` in `task_scheduler_resume_task` ($80E9). `$00:B58C` yields with the stage bank ($92-$99, from $1FAF), so the tracer alone treats the bank after any yield as unknown (`CodeMap.yield_db` is `None`). The bank logged from the real game settles it: `tools/mesen/db_trace.lua` and `tools.import_db_trace` record the bank at each resume, and `tools.rom_facts` logs it at every read. Details and counts are in [data_tables.md](data_tables.md), "Data bank after a yield", and [rom_facts.md](rom_facts.md).
