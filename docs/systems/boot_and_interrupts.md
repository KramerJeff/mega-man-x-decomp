# Boot and interrupts

The reset path, the NMI and IRQ handlers and the sound command queue. All are in bank $00; addresses are canonical, but the CPU runs these routines from the FastROM mirror in bank $80.

## Vectors

| Vector | Points at | Goes to |
| --- | --- | --- |
| RESET | `reset` $00:8000 | |
| NMI | `nmi_vector_stub` $00:FFA4 | `nmi_handler` $80:8168 |
| IRQ | `irq_vector_stub` $00:FFA8 | `irq_handler` $80:84A1 |
| COP, BRK | `brk_cop_vector_stub` $00:FFAC | $80:8097, a `BRA` to itself (hang) |

The vector table at $00:FFE4-$00:FFFF is written as `dw` labels; the two unused slots ($FFF0 and $FFF2, both $FFFF) stay `db`. The internal header at $00:FFC0 sits under `rom_header:`.

$8097 is not the idle loop. It is the crash trap for BRK and COP. Normal code jumps over it.

## Reset

`reset` ($8000) turns off interrupts, switches to native mode and does a long jump to `reset_init` in bank $80 so the rest runs at FastROM speed.

`reset_init` ($8007):

1. Turns off NMI, IRQ, DMA and HDMA. Clears $7E:FFFF. Turns on FastROM (MEMSEL).
2. Sets the data bank to $86 and walks a register init list at $06:8000. Each record is a count byte (low bit set means two bytes per register), a register address, then the values.
3. Clears WRAM $0001-$1FA0 with 16-bit stores stepping down from $1F9F. $0000 is not cleared.
4. Sets the stack to $02FF (the scheduler's own stack, see [task_scheduler.md](task_scheduler.md)).
5. Copies seven task stack tops from $06:8067 into the task slots.
6. Seeds `wram_prng` with $0D37.
7. Creates task 0 at `boot_task` ($852C) with `task_create`.
8. Calls `init_bg_registers` ($88EC): zeroes the BG scroll shadows and sets BG mode 1 and the tilemap and tile base registers. It returns with 8-bit A and X.
9. Sets `wram_screen_brightness` to $80 (forced blank), sets `wram_nmitimen_shadow` to $B1 and writes it to NMITIMEN (NMI, H and V IRQ, auto joypad read), enables IRQs and jumps to `task_scheduler`.

## NMI

`nmi_handler` ($8168) saves all registers, sets DP to 0 and the data bank to the code bank, then:

1. Clears $1E08, counts the NMI in `wram_frame_counter_true` ($0B9E), acknowledges the NMI and forces blank.
2. Calls `nmi_run_frame_mode` ($83D9). This picks a handler from a 3-entry table. If `wram_menu_split_layers` ($0BA5) is non-zero it uses entry 2; otherwise it writes `wram_nmitimen_shadow` to NMITIMEN and uses `wram_nmi_frame_mode` ($0BA1).
   - `nmi_mode_normal` ($83F1): IRQ mode 0, IRQ at H=$60, V=$60.
   - `nmi_mode_raster_split` ($8428): IRQ mode 2, IRQ line taken from $1F28 minus $1E50, capped at $E0.
   - `nmi_mode_menu_split` ($8458): uploads, brightness $0F, only BG3 on the main screen, zero scroll, IRQ mode $80 at line $47.
   The first two share the upload step: if the game logic finished the frame (`wram_game_run_flag` and `wram_irq_pending` both clear) it calls `nmi_upload_oam_palette_and_registers` and `nmi_process_vram_queues`, turns on HDMA from `wram_hdma_enable` and, only if that is non-zero, copies the 80-byte HDMA table at $0B22 to $0AD2. Then it writes brightness and the main and sub screen layers.
3. If the game logic finished the frame, sends one queued sound command with `apu_send_queued_command` ($8822).
4. Sets `wram_game_run_flag` ($0B9D) and `wram_irq_pending` ($0BA0) to $FF. This tells the scheduler a new frame has started.
5. Waits for the auto joypad read, then reads both pads as 16-bit words: held, previous and newly pressed. Pad 1 lives at $A7/$A9/$AB, pad 2 at $AD/$AF/$B1. A pad with any of its low four bits set is not a standard controller and reads as 0. If $1F48 is non-zero, pad 1 is not read (its values are left for something else to fill).
6. Restores registers and returns.

### Upload routines

- `nmi_upload_oam_palette_and_registers` ($81E3): DMA $0220 bytes from `wram_oam_buffer` ($0700) to OAM. If `wram_palette_upload_flag` ($A1) is set, DMA 512 bytes from `wram_palette_buffer` ($0300) to CGRAM and clear the flag. Write BG1-BG3 scroll from $B4-$BF and color math from $C9-$CD. Then build HDMA channels 1-7 from `wram_hdma_channel_table` ($0AA1, 7 records of 7 bytes, first byte 0 means unused) and put the enable mask in `wram_hdma_enable` ($C3).
- `nmi_process_vram_queues` ($82C8): three kinds of VRAM work.
  - `wram_vram_clear_mask` ($A2) bits 0-3 fill VRAM $5000, $5800, $0800 and $6000 with the word at $00:FFB0.
  - `wram_vram_queue` ($0500): 8-byte records (VMAIN, VRAM address, size, source address and bank), `wram_vram_queue_size` ($A3) bytes long.
  - `wram_vram_inline_queue` ($0600): records with a 4-byte header followed by the data itself, `wram_vram_inline_queue_size` ($A4) bytes long.
  - It finishes by jumping to `nmi_process_wram_vram_queue` ($B9F3), the same idea with a queue at $7E:F000 whose length is `wram_vram_wram_queue_size` ($A5, 16-bit).
  Each queue hangs the game in a tight loop if it overflows.

## IRQ

`irq_handler` ($84A1) saves registers, acknowledges the IRQ and dispatches on `wram_irq_mode` ($0BA2):

| Mode | Routine | What it does |
| --- | --- | --- |
| bit 7 set | `irq_menu_layers` ($8517) | Main screen layers = `wram_menu_split_layers` AND $17. Clears `wram_irq_pending`. |
| 0 | `irq_mode_clear` ($84C3) | Clears the IRQ mode and `wram_irq_pending`. |
| 2 | `irq_mode_split_upper` ($84CB) | BG1 vertical scroll (`BG1VOFS`) from `wram_split_bg2_vscroll` ($C4), next IRQ line from $1F2A minus $1E50 ($E8 when that is $E0 or more), mode 4, clears `wram_irq_pending`. |
| 4 | `irq_mode_split_lower` ($84FF) | BG1 vertical scroll (`BG1VOFS`) from $1E50, mode back to 2. |
| 6 | `irq_mode_none` ($8515) | Nothing. |

`wram_irq_pending` is set by every NMI and cleared by the first useful IRQ of the frame. NMI only uploads when it is clear.

## Sound queue

Game code adds 2-byte commands (command, parameter) to `wram_apu_queue` ($0B72, 16 entries) with `apu_queue_command` ($888F). `apu_queue_sound` ($888B) and `apu_queue_sound_long` ($88CD, JSL entry) do the same with a parameter of 0. `wram_apu_queue_write` ($0BA3) and `wram_apu_queue_read` ($0BA4) are the ring indexes. Each NMI, `apu_send_queued_command` sends one command if the sound CPU has answered the last one (port 2 matches `wram_apu_handshake`, $7E:FFFE). The commands are in [sound.md](sound.md).

## RAM

| Name | Address | Use |
| --- | --- | --- |
| `wram_game_run_flag` | $0B9D | $FF from NMI; cleared when the scheduler finishes a frame |
| `wram_irq_pending` | $0BA0 | $FF from NMI; cleared by the IRQ |
| `wram_nmi_frame_mode` | $0BA1 | NMI handler index (0 or 2) |
| `wram_irq_mode` | $0BA2 | IRQ handler index, bit 7 for the menu split |
| `wram_menu_split_layers` | $0BA5 | Non-zero selects the menu split; low bits are the lower screen's layers |
| `wram_frame_counter_true` | $0B9E | Counts every NMI |
| `wram_nmitimen_shadow` | $C2 | Value written to NMITIMEN each NMI |
| `wram_screen_brightness` | $B3 | INIDISP value |
| `wram_main_screen_layers`, `wram_sub_screen_layers` | $C0, $C1 | TM and TS |

$A8, $AA and $AC are the high bytes of pad 1's 16-bit words (`wram_pad1_held_hi`, `wram_pad1_prev_hi` and `wram_pad1_pressed_hi`), not pad 2 as the TASVideos list says. Pad 2 is `wram_pad2_held`, `wram_pad2_prev` and `wram_pad2_pressed` at $AD, $AF and $B1.

## Unreached

$83C8-$83D8 writes $0100 to M7A and M7B and returns. Nothing traced calls it.

## Data bank

Reset sets DB to $86 with `LDA #$86`, `PHA`, `PLB` at $00:801B. NMI and IRQ set DB to $80 with `PHK`, `PLB` and restore the old value on exit. The scheduler never changes DB, so task code runs with DB $86.

The tracer records DB per instruction with bit 7 kept, so $86 means ROM bank $06. Consumers must mask it with `& 0x7F`. How the tracer follows the bank is in [data_tables.md](data_tables.md).
