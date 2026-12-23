# Pause menu

The weapon menu that opens when the player presses the pause action during a stage. The code is in `engine/pause_menu.asm` ($00:C41B-$00:CE99). The sub tank refill bug is in [bugs.md](bugs.md).

## Opening

`stage_check_pause` ($9E68) runs from `demo_play` and `stage_play_frame`. If $1F3B is 0, the player's health (`wram_player_health` AND $7F) is not 0 and bit 4 of the pressed byte at `wram_player_pad_data`+5 is set, it:

1. queues sound command $F1 (stop sound effects), sets `wram_pause_request` ($1F24) to 1;
2. saves the sprite state (`sprite_state_save`, [oam.md](oam.md)) and builds OAM once more;
3. queues $F1 again, fades out with `fade_out_steps` (X = 1, Y = 2), kills tasks 1 and 6 (`task_kill_mask` with $42);
4. keeps `wram_nmi_frame_mode` in `wram_state_timer` ($D7) and clears it, queues command $FF with parameter $80 (`apu_queue_command_ff`);
5. jumps to `pause_menu_state_reset` ($C41B, at the start of `engine/pause_menu.asm`), which clears $1EC9 and $1ECA, the menu's state and sub-state (D = $1EC8 below).

`stage_play_frame` then runs `pause_menu_frame` while $1F24 is set ([game_modes.md](game_modes.md)).

## States

`pause_menu_frame` ($C424) points D at $1EC8 and jumps on +$01 through the table at $C436, then builds OAM.

| State | Routine | What it does |
| --- | --- | --- |
| 0 | `pause_menu_state_setup` ($C43E) | Saves $0300-$03FF (the first half of `wram_palette_buffer`) to $7F:C000, clears +$21 and the BG1 scroll shadows, saves HDMA/PPU state and calls `pause_menu_load_screen`. |
| 2 | `pause_menu_state_fade_in` ($C4C6) | Fades in with `fade_in_steps` (X = 1, Y = 2), then state 4. Calls `pause_armor_parts_show`. |
| 4 | `pause_menu_state_active` ($C4DB) | Calls `pause_armor_parts_show` each frame, then dispatches `jtbl_00C4E3`: sub-state 0 is `pause_menu_sub_select` ($C4E7 -> `pause_menu_handle_input`, $C67F), sub-state 2 is `pause_menu_sub_use_sub_tank` ($C723, drains the selected sub-tank into `wram_player_health` and redraws both bars). |
| 6 | `pause_menu_close` ($C4ED) | Queues command $FE with parameter $FF (`apu_queue_command_long`), fades out (plain `fade_out` when +$21 is set, otherwise the fast fade), restores the camera position from +$05/+$08 and continues the close. |

## Weapon cursor

+$0A is the cursor, 0-13; it starts as `wram_player_weapon` / 2 ([bank_06.md](bank_06.md)). Weapon slots are in two columns of five (0-4 and 5-9); a weapon can be chosen only if bit 6 of the high byte of its `wram_weapon_energy` word is set (owned). The three cursor routines skip slots that are not owned:

| Routine | Address | Moves |
| --- | --- | --- |
| `pause_cursor_prev` | $C7F6 | to the previous owned slot in the column |
| `pause_cursor_next` | $C856 | to the next owned slot in the column |
| `pause_cursor_other_column` | $C787 | across to the other column (+5 or -5) |

The fixed values $0B, $0C and $0D are the menu's other entries. `pause_weapon_hdma_set` ($C770) points HDMA channel record 0 at `data_06A03F` + 2 × +$0A, the highlight for the cursor.

## Status display

| Routine | Address | What it does |
| --- | --- | --- |
| `pause_draw_health_bar` | $CC40 | Queues an inline record at VRAM $5B0B: a top cap ($0882), one full segment ($0887) per 4 health, a partial segment ($0883 plus the remainder) and empty segments ($0883) up to `wram_max_health` / 4, and a bottom cap ($4882, or $0899+ when bit 1 of the maximum is set). |
| `pause_draw_sub_tanks` | $CD16 | For each of the four bytes of `wram_sub_tanks` ($1F83) with bit 7 set, `pause_draw_sub_tank`; stops at the first without it. |
| `pause_draw_sub_tank` | $CD27 | Draws one tank's fill (low four bits, at most $0E) as two tile pairs at the VRAM address from `data_06A105`, with `vram_inline_queue_tile_pair` ([dma.md](dma.md)). |
| `pause_armor_parts_show` | $C8C5 | Runs `pause_armor_part_update` for the four $1928-list slots $1928, $1948, $1968 and $1988, with parameter 4, 3, 2 when `wram_upgrade_flags` bits 3, 2, 1 are set, and with bit 0 of the flags for the last slot. |
| `pause_armor_part_update` | $C910 | Object step with D = the slot: on the first call places it at X $80, Y $A0, sets +$16 from `data_06A03A` by the parameter, attributes $33, and starts animation $22 ($04:8F07); then refreshes its visibility each frame. |

The four bytes at $1F83 are taken to be the sub tanks because the menu draws them as four tanks whose fill is the low four bits, shown only once bit 7 is set.

## Screen setup, restore and helpers

| Routine | Address | What it does |
| --- | --- | --- |
| `pause_menu_load_screen` | $C57A | Blanks screen, backs up VRAM $5800 via `pause_menu_backup_vram_5800`, loads pause graphics/palettes and decompresses stage icon tiles. |
| `pause_menu_restore_stage` | $C601 | Blanks screen, restores VRAM $5800 via `pause_menu_restore_vram_5800`, redraws BG1 and reloads stage tiles and palettes. |
| `pause_menu_can_escape_stage` | $C93C | Returns with carry/flags set for stages 1-8 when the stage's boss is already beaten. |
| `pause_menu_save_hdma` / `pause_menu_restore_hdma` | $C958 / $C985 | Copies the `$0AA1` HDMA channel table to/from `$7F:B600`; `save` clears HDMA channels and `HDMAEN`. |
| `pause_menu_save_ppu_state` / `pause_menu_restore_ppu_state` | $C998 / $CA1B | Saves/restores screen layers, color math, `BGMODE`, `NMI` frame mode and player/`$0C38` attributes around the menu. |
| `pause_menu_draw_weapon_bars` | $CA80 | Writes weapon energy bar tiles directly to VRAM using `data_06A0F3`. |
| `pause_menu_draw_lives` | $CC0B | Writes the two-tile lives digit to VRAM `$5AD9`/`$5AF9`. |
| `pause_menu_compact_sub_tanks` | $CDA1 | Shifts non-empty sub-tanks left in `wram_sub_tanks` after an earlier tank is drained. |
| `pause_menu_backup_vram_5800` / `pause_menu_restore_vram_5800` | $CDC5 / $CDF8 | DMAs `$1000` bytes between VRAM `$5800` and `$7F:A400`. |
| `pause_menu_apply_weapon` | $CE28 | When the selected weapon changes, calls `pause_menu_release_held_pickups` ($CE81, clears +$28 on active pickups), updates `wram_player_weapon`, queues weapon VRAM/palette, cancels active shots and updates `wram_player_shot_limit`. |
