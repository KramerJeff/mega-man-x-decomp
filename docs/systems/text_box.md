# Text box

`text_box_task` ($E6B1, task slot 3) prints a message from the script table at $84:C890 into the BG3 tilemap (VRAM $0800) one character at a time (`game_modes.md`, "Tasks used by these states"). The code is in `engine/text_box.asm` ($E6B1-$EA06).

When a message waits for the player, the task loops: it yields until `player_pad_action_held` (`input.md`) reports a button, and every 16 frames (bit 4 of `wram_frame_counter_effective`) alternates between `text_box_prompt_show` ($E98D) and `text_box_prompt_hide` ($E987). Both queue one tilemap word one row below the print position ($6A + $6C + $20, wrapped into the $0800 map): tile $25 with attribute $20 to show the prompt, tile 0 to hide it. After the button it hides the prompt and goes on.

`vram_dma_load_wait` ($E9C2), called at the start of `text_box_task`, waits (yielding) while `wram_vram_dma_load` ($1F25) is $40 or more, so the task does not overfill the VRAM queues. `wram_vram_dma_load` is cleared every NMI after the queues are sent (`boot_and_interrupts.md`) and counts the VRAM DMA work queued this frame.
