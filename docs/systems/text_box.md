# Text box

`text_box_task` ($E6B1, task slot 3) prints a message from the script table at $84:C890 into the BG3 tilemap (VRAM $0800) one character at a time ([game_modes.md](game_modes.md), "Tasks used by these states"). The code is in `engine/text_box.asm` ($00:E6B1-$00:EA06).

When a message waits for the player, the task loops: it yields until `player_pad_action_held` ([input.md](input.md)) reports a button, and every 16 frames (bit 4 of `wram_frame_counter_effective`) alternates between `text_box_prompt_show` ($E98D) and `text_box_prompt_hide` ($E987). Both queue one tilemap word one row below the print position ($6A + $6C + $20, wrapped into the $0800 map): tile $25 with attribute $20 to show the prompt, tile 0 to hide it. After the button it hides the prompt and goes on.

`vram_dma_load_wait` ($E9C2), called at the start of `text_box_task`, waits (yielding) while `wram_vram_dma_load` ($1F25) is $40 or more, so the task does not overfill the VRAM queues. `wram_vram_dma_load` is cleared every NMI after the queues are sent ([boot_and_interrupts.md](boot_and_interrupts.md)) and counts the VRAM DMA work queued this frame.

## Control-code handlers

| Routine | What it does |
| --- | --- |
| `text_box_op_newline` ($E7E1) | Advances `$6A` by `$20` (next BG3 row) and resets column `$6C`. |
| `text_box_op_wait_button` ($E7FE) | Blinks the prompt (`text_box_prompt_show`/`_hide`) until `player_pad_action_held` is nonzero. |
| `text_box_op_end` ($E826) | Clears `$0060` and `$1F3C`, sets `$1F3D = 1` and exits the task. |
| `text_box_op_skip_cols` ($E834) | Adds the next script byte to column `$6C`. |
| `text_box_op_draw_tile_49` ($E845) / `text_box_op_draw_tile_47` ($E84B) | Queues a 1x2 tile glyph (`$49` or `$47`) into the inline VRAM queue at `$6A + $6C`. |
| `text_box_op_scroll_bg3` ($E89F) | Scrolls BG3 vertically (`$BE`) by `$1F34` per step until aligned. |
| `text_box_op_sleep` ($E92C) | Reads a frame count and sleeps unless an action button is held. |
| `text_box_op_set_attr` ($E94E) | Sets tile attribute byte `$6F` from the next script byte. |
| `text_box_op_set_pos` ($E956) | Reads a 16-bit VRAM offset relative to the current BG3 scroll `$BE` into `$6A` and clears `$6C`. |
| `text_box_op_step_scene` ($E975) | Increments `$1F3C` (scene synchronization counter) and yields. |
