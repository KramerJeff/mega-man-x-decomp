# Graphics set loading

Graphics in ROM are compressed sets ([graphics_banks.md](graphics_banks.md)). Loading one means decompressing it into $7F:0000 with `decompress_task`, then queueing DMAs from there to VRAM. The code is in `engine/gfx_load.asm` ($B071-$B4DC) and `engine/palette.asm` ($B4DD-$B56D).

## Per-set tables

Every set number has a slot in three tables in bank $7F, so objects can find where their graphics went:

| Name | Address | Per set | Written by |
| --- | --- | --- | --- |
| `wram_gfx_set_dest` | $7F:8000 | word: offset of the decompressed set in $7F:0000 | `decompress_task` |
| `wram_gfx_set_vram` | $7F:8200 | byte: VRAM word address / 16, the first tile number | `gfx_set_queue_vram` |
| `wram_gfx_set_attr` | $7F:8300 | byte: sprite attribute bits (palette, with bit 5 set) | `stage_gfx_load_task` |

`gfx_set_tables_clear` ($B117) zeroes all three ($7F:8000-$7F:83FF). Objects in banks $01, $02, $03, $07 and $08 read `wram_gfx_set_vram` and `wram_gfx_set_attr` to build their tile and attribute bytes; the scene objects in [scenes.md](scenes.md) do the same for sets $9B and $9C.

`wram_decompress_set` ($98) is the set being loaded and `wram_decompress_dest` ($F8) the offset in $7F:0000 for the next one.

## Routines

| Routine | Address | What it does |
| --- | --- | --- |
| `gfx_set_queue_vram` | $B15B | For set `wram_decompress_set`, walks its entry list in `graphics_set_offsets` ($86:F1B7, [bank_06.md](bank_06.md)) and queues one VRAM DMA per entry from the decompressed data. It waits (yields) while `wram_vram_dma_load` is $20 or more, and an entry starting with $FF forces a wait. At the end it stores the VRAM tile number in `wram_gfx_set_vram`. |
| `gfx_list_load_inline` | $B2EB | Loads graphics list Y (through `gfx_list_table`) in the calling task instead of a new task: for each set id it starts `decompress_task`, yields until it finishes, then queues the DMAs from the list's own size and VRAM words. An id of $FF ends the list. 48 callers in bank $00, mostly scene and screen setups. |
| `stage_palettes_load` | $B4E7 | Loads the stage's palette record picked by `wram_level_id` and `wram_stage_palette_variant` through `weapon_palette_offsets` ([bank_05.md](bank_05.md)). |
| `stage_palettes_load_long` | $B4DD | `JSL` entry of `stage_palettes_load`, used twice by bank $03. |

The task versions (`stage_gfx_load_task`, `gfx_list_load_task`, `stage_vram_upload_task`) are in [game_modes.md](game_modes.md).
