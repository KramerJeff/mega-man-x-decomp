# Screen registers, fades and clears

Bank $00 helpers that set the PPU state between scenes. They live in `engine/screen.asm` ($00:88EC-$00:89E0) and, for the clears, `engine/dma.asm`. All run with D = 0.

## Registers

- `init_bg_registers` ($88EC): see [boot_and_interrupts.md](boot_and_interrupts.md).
- `screen_registers_reset` ($891B): BG mode 1 with BG3 priority (writes $09 to BGMODE and to `wram_bgmode_shadow` $D0), mosaic off, all six BG scroll shadows ($B4-$BF: `wram_camera_x`, `wram_camera_y`, `wram_bg2_hscroll`, `wram_bg2_vscroll`, `wram_bg3_hscroll`, `wram_bg3_vscroll`) zero, windows off (W12SEL, W34SEL, TMW, TSW and their copies `wram_w12sel_shadow` $C6, `wram_w34sel_shadow` $C7, `wram_tmw_shadow` $CE, `wram_tsw_shadow` $CF), colour math off (`wram_cgwsel_shadow`, `wram_cgadsub_shadow`), fixed colour black ($E0 to COLDATA and `wram_coldata_red`, `wram_coldata_green`, `wram_coldata_blue`), main screen BG1-BG3 and objects ($17), sub screen empty. Every scene end (`final_stage_clear_scene`, `final_stage_clear_scene_setup`) calls it.

The window and mode copies are written next to the register each time, so they are named as shadows. Only `wram_bgmode_shadow` was seen read back (by bank $08 at $08:C466).

## Fades

`wram_screen_brightness` ($B3) is the INIDISP value NMI writes.

- `fade_in` ($8973) sets X = 2 and Y = 1 and falls into `fade_in_steps` ($8979): add Y to the brightness (capped at $0F), sleep X frames with `task_sleep`, repeat until $0F.
- `fade_out` ($8995) does the same and falls into `fade_out_steps` ($899B): subtract Y each step until the low four bits are 0, then write $80 (forced blank) and yield once.
- The pause menu calls `fade_in_steps` and `fade_out_steps` with X = 1, Y = 2, so its fades take half as long.

`fade_in_task` and `fade_out_task` run these in task slot 4 ([task_scheduler.md](task_scheduler.md)).

## Clearing the screen

`wram_vram_clear_mask` ($A2) bits ask NMI to fill a VRAM range with the word at $00:FFB0 ([boot_and_interrupts.md](boot_and_interrupts.md)). The ranges are the BG1 tilemap ($5000, bit 0), the BG2 tilemap ($5800, bit 1), the BG3 tilemap ($0800, bit 2) and $6000 (bit 3). The BG tilemap bases come from [bg_draw.md](bg_draw.md) ($5000 and $5800) and [text_box.md](text_box.md) ($0800).

- `screen_clear_and_yield` ($8A45): `oam_clear`, then sets bits 0-2 and yields, so the next NMI clears all three tilemaps.
- `oam_clear` ($8A4F): moves all 128 sprites to Y = $E0 (off screen), clears the 32-byte high table at `wram_oam_buffer`+$200, and zeroes `wram_oam_next` and `wram_oam_hi_index` ([oam.md](oam.md)).
- `bg2_tilemap_clear_request` ($8A71): sets bit 1 only.

## HDMA channels

`wram_hdma_channel_table` ($0AA1) holds seven 7-byte channel records that NMI turns into HDMA channels 1-7 ([boot_and_interrupts.md](boot_and_interrupts.md)). A record whose first byte is 0 is free.

- `hdma_channels_clear` ($8BCB) frees all seven records and writes 0 to HDMAEN.
- `hdma_channel_add_coldata` ($A4C9) takes the first free record and fills it: mode $00, register $32 (COLDATA), source `$86:89B0`. Its only caller is a state of `final_stage_clear_scene` ([scenes.md](scenes.md)).
- `stage_select_hdma_channels_add` ([stage_select.md](stage_select.md)) and `pause_weapon_hdma_set` ([pause_menu.md](pause_menu.md)) fill records the same way.

`wram_hdma_table_next` ($0B22, 80 bytes) is the HDMA table the game builds; NMI copies it to `wram_hdma_table` ($0AD2) when `wram_hdma_enable` is non-zero.
