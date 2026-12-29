# Original Game Bugs

Bugs of the original Mega Man X (USA) Rev 1 that the disassembly shows. The C port (`port/src/`, [c_port.md](c_port.md)) keeps every one: it does the same as the ROM unless the "C port" column says otherwise.

## Player shots

| Routine | Where | What goes wrong | C port |
| --- | --- | --- | --- |
| `player_shot_boomerang_cutter_charged_state_active` | `$03:A2B9`, `asm/weapons/shots_bank_03.asm` | A child Charged Boomerang Cutter (`OBJ_PARAM != 0`) scans the player shot table (`$1228`..`$1427`) to see whether the primary boomerang (`OBJ_PARAM == 0`) is still alive, so that it can take over the tile queueing. The inner loop tests `lda.b OBJ_PARAM` (its own, never 0) instead of `lda.w OBJ_PARAM,x`. The loop never ends early, every child clears its own `OBJ_PARAM` to `0` on its first active frame, and all four boomerangs queue sprite tiles. | same |
| `player_shot_chameleon_sting_sub_muzzle` | `$03:9222`, `asm/weapons/shots_bank_03.asm` | On the frame that fires the three spread pieces, `player_shot_chameleon_sting_spawn_spread` overwrites A, but the next test (`bit #$40`, then `sta $30`) still expects the animation flags in it. A holds the low byte of the last piece's Y position. When bit 6 of that is set, `$30` becomes non-zero and the muzzle flash stops hurting enemies. | same |

## Enemies

| Routine | Where | What goes wrong | C port |
| --- | --- | --- | --- |
| `enemy_ball_de_voux_drop_fall` | `$02:D29C`, `asm/enemies/ball_de_voux.asm` | The fall speed limit loads the constant `lda.w #$001C` instead of the Y speed at direct page `$1C` (`OBJ_Y_SPEED`) before comparing with `$FB00`. The comparison always gives the same result, so the limit is never applied and the Spiky Crawler keeps accelerating as it falls. | has no limit there |
| `enemy_armor_soldier` state init | `$03:C61D`, `asm/enemies/armor_soldier.asm` | When the player is to the right, `cpx` leaves carry set and the following `adc` adds it, so the ride armor appears 31 pixels to the left instead of 32. | same |
| `enemy_dig_labour_spawn_pickaxe` | `asm/enemies/dig_labour.asm` | When all eight enemy shot slots are full, the routine skips the shot but still runs `tdc / sta.w $000C,x`. `X` is then `$1628`, one past the shot table, so the enemy's own slot address is written into `+$0C` of the first item slot (`$1634`). | same |
| `enemy_factory_press_state_shake` | `asm/enemies/factory_press.asm` | The shake moves the X position with 8-bit maths and drops the carry, so at a 256-pixel boundary the enemy jumps by a whole screen. | same |
| `enemy_breakable_window_spawn_effect_dust` | `asm/enemies/breakable_window.asm` | The window number is kept in `wram_scratch`, but `enemy_breakable_window_save_position` overwrites it before the X position is picked, so the right window's X is nearly always used. | same |
| `enemy_ray_bit_state_jump` | `asm/enemies/ray_bit.asm` | Hitting a wall in mid-jump clears only the low byte of the X speed, so the enemy keeps pushing at the wall. | same |
| `enemy_storm_eagle_chick_state_init` | `asm/enemies/storm_eagle_chick.asm` | The facing direction is taken from bit 7 of the low byte of the X speed, not from the sign of the 16-bit speed. | same |
| `enemy_lift_cannon_platform` | `asm/enemies/lift_cannon_platform.asm` | The platform deletes itself when `object_update_visibility_wide` returns with carry set. That means off screen, but carry is also set when sprite list bucket 3 already holds 32 objects, so a crowded screen removes the platform. | same |

## Bosses

| Routine | Where | What goes wrong | C port |
| --- | --- | --- | --- |
| `chill_penguin_action_2_wait` | `asm/bank_01.asm` | After the slide, the timer test is the wrong way round (`bne` where the other waits use `beq`), so Chill Penguin picks his next action on the first frame and never waits. | same |
| `launch_octopus_action_2_init` | `asm/bank_01.asm` | The divide is started with a 16-bit store to `WRDIVB` (`$4206`), so its high byte also sets `HTIMEL` (`$4207`, the raster interrupt's horizontal position) to 0. The next NMI sets it again. | same |
| `launch_octopus_action_2_rise` | `asm/bank_01.asm` | The whirlpool shot (`enemy_shot_octopus_whirlpool`) gets an X position but no Y position. | leaves it unset too |
| `launch_octopus_action_2_drain` | `asm/bank_01.asm` | Pressing buttons takes `$10` off the hold timer. When exactly `$10` is left the timer becomes 0, and the normal countdown then wraps it to `$FFFF`, so the hold lasts until more presses or the player's death. | same |

## Engine and menus

| Routine | Where | What goes wrong | C port |
| --- | --- | --- | --- |
| `enemy_shot_table_update_held` | `$00:D4AA`, `asm/engine/objects.asm` | The held loop for enemy shots starts at `$1228`, the player shot table, instead of `$1428`. Player shots with bit 7 of `+$00` set are run through the enemy shot type table. | same |
| `stage_vram_upload_task` | `$00:B471`, `asm/engine/gfx_load.asm` | The queue position is read with a 16-bit `ldy.b $A3`, so `wram_vram_inline_queue_size` (`$A4`) becomes its high byte. If text is already queued when slot 2 runs, the upload entry is written `$100` times that size too far on and is lost, while the queue size still grows by 8. Whether normal play ever reaches this was not checked. | same: it writes the entry only where the address is still in the first 8 KB of work RAM |
| `pause_menu_handle_input` | `$00:C67F`, `asm/engine/pause_menu.asm` | When a sub tank is used, `sbc #$0A` runs on the player's health, which is still in A, instead of on the cursor row. The refill amount (1 or 2 a step, `+$11`) is therefore picked from the byte at `wram_sub_tanks + (health - 10)`, not from the chosen tank. With health under 10 the address is past the first 8 KB of work RAM, where nothing answers and the ROM reads `$1F`, so the amount is 2. | same |
| `stage_select_init_beaten_hdma` | `$00:C126`, `asm/engine/stage_select.asm` | The search for a free HDMA channel adds 7 to A but never copies it to X, so it would loop for ever if channel 0 were busy. The channel is then switched on with `inc wram_hdma_channel_table`, without `,x`, so only channel 0 can work. The caller clears all channels first, so neither shows. | uses channel 0 directly |
