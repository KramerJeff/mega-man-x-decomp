# VRAM queue helpers

Game code never writes VRAM during a frame. It adds records to the queues that NMI empties ([boot_and_interrupts.md](boot_and_interrupts.md), "Upload routines"): the DMA queue `wram_vram_queue` ($0500, length `wram_vram_queue_size` $A3), the inline queue `wram_vram_inline_queue` ($0600, length `wram_vram_inline_queue_size` $A4) and the WRAM queue `wram_vram_wram_queue` ($7E:F000, length `wram_vram_wram_queue_size` $A5). These helpers fill them. Most live in `engine/dma.asm` ($89E1-$8C4D).

## Records

A DMA queue record is 8 bytes: VMAIN ($80), VRAM word address, byte count, source address and source bank. An inline record is VMAIN, VRAM address, byte count, then the bytes.

## Routines

| Routine | Address | What it does |
| --- | --- | --- |
| `text_print` | $89E1 | Prints string A (bit 7 masked off) from the list at `$86:910B` into the inline queue. A string is a run of pieces: a tile count, an attribute byte, a VRAM address, then the tile bytes; a count of 0 ends it. Each tile becomes a word with the attribute as high byte. With bit 7 of A set it writes zero words instead, which erases the string. The ids are in [bank_06.md](bank_06.md). |
| `vram_dma_list_queue` | $8A87 | Queues a list of 7-byte DMA records (size, VRAM address, source address, bank) from the word table `$86:98C5`, Y = 2 × list number. Calls `dma_read_record_split_bank` ($8AEA) to read each record and split one that runs past the end of its source bank into a second half from $8000 of the next bank. A size with bit 0 set ends the list. |
| `vram_dma_list_queue_long` | $8A7B | `JSL` entry: sets D = 0 and calls `vram_dma_list_queue`. |
| `vram_tilemap_rect_queue_long` | $8BE4 | `JSL` routine with D = 0: one record from the word table `$86:9AB4` (Y = 2 × number) gives a row length, a row count, a VRAM address, a source and a bank. Queues one DMA per row and adds $20 words to the VRAM address per row, so it copies a rectangle of tilemap. The stage select uses it for its panels. |
| `vram_write_solid_tiles` | $8B90 | Writes VRAM directly (forced blank only): 16 4bpp tiles, tile n filled with colour n, at the VRAM word address whose high byte is `data_06812F`+X. `stage_load_at_checkpoint` calls it with X = 0. |
| `vram_inline_queue_tile_pair` | $CD78 | Adds an inline record of two words: the word in `wram_scratch`+4 and the same word with bit 14 set (vertical flip), at the VRAM address in `wram_scratch`+6. Used by `pause_draw_sub_tank`. |

## Related

The clears that go through `wram_vram_clear_mask` are in [screen.md](screen.md). The tilemap drawing that fills the WRAM queue is in [bg_draw.md](bg_draw.md). The graphics set loads that fill the DMA queue are in [gfx_load.md](gfx_load.md).

## Open questions

`vram_dma_load_wait` ($E9C2, in [text_box.md](text_box.md)) keeps printing `lda.w $1F25` because its only caller is `text_box_task`, and the loop yields through `task_yield`: a task resumes with the bank of whichever task yielded before it, the Mesen trace has no resume inside the loop (it only waits once the load reaches $40), and no data_banks hint can be proved for every task that might run just before it.
