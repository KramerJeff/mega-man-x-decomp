# RAM map

Every named RAM and SRAM range in `symbols/ram.txt`, by address, with the doc that explains it. The names are used by the generated `asm/` and exported for Mesen2 by `python -m tools.symbols export`. Rename one only with `python -m tools.rename_symbols`.

## Names

Sizes are in bytes. "none" in the Note column means no doc explains the range yet. Player fields at $0BA8 and up also have `PLAYER_*` struct names ([player.md](player.md)).

| Range | Name | Size | Note |
| --- | --- | --- | --- |
| $70:0505 | `sram_copy_check_player_damage` | 0x1 | [objects.md](objects.md), "Copy check" |
| $70:0800 | `sram_copy_check_player_update` | 0x1 | [objects.md](objects.md), "Copy check" |
| $70:0804 | `sram_copy_check_player_state` | 0x1 | [objects.md](objects.md), "Copy check" |
| $70:1000 | `sram_copy_check_spawn_1928` | 0x1 | [objects.md](objects.md), "Copy check" |
| $7E:0000-$7E:000F | `wram_scratch` | 0x10 | [bg_draw.md](bg_draw.md) |
| $7E:0030 | `wram_task_state` | 0x1 | [task_scheduler.md](task_scheduler.md) |
| $7E:0031 | `wram_task_timer` | 0x1 | [task_scheduler.md](task_scheduler.md) |
| $7E:0032-$7E:0033 | `wram_task_start_addr` | 0x2 | [task_scheduler.md](task_scheduler.md) |
| $7E:0034-$7E:0035 | `wram_task_saved_sp` | 0x2 | [task_scheduler.md](task_scheduler.md) |
| $7E:0036-$7E:0037 | `wram_task_stack_top` | 0x2 | [task_scheduler.md](task_scheduler.md) |
| $7E:0038 | `wram_game_mode` | 0x1 | [task_scheduler.md](task_scheduler.md) |
| $7E:0039 | `wram_game_submode` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:003A | `wram_game_mode_step` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:003B | `wram_title_intro_timer` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:003C | `wram_title_menu_selection` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:0098 | `wram_decompress_set` | 0x1 | [gfx_load.md](gfx_load.md) |
| $7E:00A0 | `wram_current_task` | 0x1 | [task_scheduler.md](task_scheduler.md) |
| $7E:00A1 | `wram_palette_upload_flag` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00A2 | `wram_vram_clear_mask` | 0x1 | [screen.md](screen.md) |
| $7E:00A3 | `wram_vram_queue_size` | 0x1 | [dma.md](dma.md) |
| $7E:00A4 | `wram_vram_inline_queue_size` | 0x1 | [dma.md](dma.md) |
| $7E:00A5-$7E:00A6 | `wram_vram_wram_queue_size` | 0x2 | [dma.md](dma.md) |
| $7E:00A7-$7E:00A8 | `wram_pad1_held` | 0x2 | [input.md](input.md) |
| $7E:00A8 | `wram_pad1_held_hi` | 0x1 | [input.md](input.md) |
| $7E:00A9-$7E:00AA | `wram_pad1_prev` | 0x2 | none |
| $7E:00AA | `wram_pad1_prev_hi` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00AB-$7E:00AC | `wram_pad1_pressed` | 0x2 | none |
| $7E:00AC | `wram_pad1_pressed_hi` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00AD-$7E:00AE | `wram_pad2_held` | 0x2 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00AF-$7E:00B0 | `wram_pad2_prev` | 0x2 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00B1-$7E:00B2 | `wram_pad2_pressed` | 0x2 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00B3 | `wram_screen_brightness` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00B4-$7E:00B5 | `wram_camera_x` | 0x2 | [camera.md](camera.md) |
| $7E:00B6-$7E:00B7 | `wram_camera_y` | 0x2 | [camera.md](camera.md) |
| $7E:00B8-$7E:00B9 | `wram_bg2_hscroll` | 0x2 | [screen.md](screen.md) |
| $7E:00BA-$7E:00BB | `wram_bg2_vscroll` | 0x2 | [screen.md](screen.md) |
| $7E:00BC-$7E:00BD | `wram_bg3_hscroll` | 0x2 | [screen.md](screen.md) |
| $7E:00BE-$7E:00BF | `wram_bg3_vscroll` | 0x2 | [screen.md](screen.md) |
| $7E:00C0 | `wram_main_screen_layers` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00C1 | `wram_sub_screen_layers` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00C2 | `wram_nmitimen_shadow` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00C3 | `wram_hdma_enable` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00C4-$7E:00C5 | `wram_split_bg2_vscroll` | 0x2 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:00C6 | `wram_w12sel_shadow` | 0x1 | [screen.md](screen.md) |
| $7E:00C7 | `wram_w34sel_shadow` | 0x1 | [screen.md](screen.md) |
| $7E:00C9 | `wram_cgwsel_shadow` | 0x1 | [screen.md](screen.md) |
| $7E:00CA | `wram_cgadsub_shadow` | 0x1 | [screen.md](screen.md) |
| $7E:00CB | `wram_coldata_red` | 0x1 | [screen.md](screen.md) |
| $7E:00CC | `wram_coldata_green` | 0x1 | [screen.md](screen.md) |
| $7E:00CD | `wram_coldata_blue` | 0x1 | [screen.md](screen.md) |
| $7E:00CE | `wram_tmw_shadow` | 0x1 | [screen.md](screen.md) |
| $7E:00CF | `wram_tsw_shadow` | 0x1 | [screen.md](screen.md) |
| $7E:00D0 | `wram_bgmode_shadow` | 0x1 | [screen.md](screen.md) |
| $7E:00D1 | `wram_play_state` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:00D2 | `wram_play_substate` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:00D3 | `wram_play_step` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:00D4 | `wram_play_substep` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:00D7 | `wram_state_timer` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:00E3 | `wram_oam_used_prev` | 0x1 | [oam.md](oam.md) |
| $7E:00E4 | `wram_oam_next` | 0x1 | [oam.md](oam.md) |
| $7E:00E5 | `wram_oam_hi_index` | 0x1 | [oam.md](oam.md) |
| $7E:00E6 | `wram_oam_hi_bits` | 0x1 | [oam.md](oam.md) |
| $7E:00E7-$7E:00EC | `wram_sprite_list_counts` | 0x6 | [oam.md](oam.md) |
| $7E:00F4 | `wram_decompress_busy` | 0x1 | [task_scheduler.md](task_scheduler.md) |
| $7E:00F8-$7E:00F9 | `wram_decompress_dest` | 0x2 | [gfx_load.md](gfx_load.md) |
| $7E:0300-$7E:04FF | `wram_palette_buffer` | 0x200 | [pause_menu.md](pause_menu.md) |
| $7E:0500-$7E:05FF | `wram_vram_queue` | 0x100 | [dma.md](dma.md) |
| $7E:0600-$7E:06FF | `wram_vram_inline_queue` | 0x100 | [dma.md](dma.md) |
| $7E:0700-$7E:091F | `wram_oam_buffer` | 0x220 | [screen.md](screen.md) |
| $7E:0920-$7E:0A9F | `wram_sprite_lists` | 0x180 | [oam.md](oam.md) |
| $7E:0AA1-$7E:0AD1 | `wram_hdma_channel_table` | 0x31 | [screen.md](screen.md) |
| $7E:0AD2-$7E:0B21 | `wram_hdma_table` | 0x50 | [screen.md](screen.md) |
| $7E:0B22-$7E:0B71 | `wram_hdma_table_next` | 0x50 | [screen.md](screen.md) |
| $7E:0B72-$7E:0B91 | `wram_apu_queue` | 0x20 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:0B92-$7E:0B94 | `wram_stage_collision_ptr` | 0x3 | [bg_draw.md](bg_draw.md) |
| $7E:0B95-$7E:0B97 | `wram_stage_layer1_blocks_ptr` | 0x3 | [bg_draw.md](bg_draw.md) |
| $7E:0B98-$7E:0B9A | `wram_stage_layer2_blocks_ptr` | 0x3 | [bg_draw.md](bg_draw.md) |
| $7E:0B9B | `wram_frame_counter_loading` | 0x1 | [task_scheduler.md](task_scheduler.md) |
| $7E:0B9C | `wram_frame_counter_effective` | 0x1 | [text_box.md](text_box.md) |
| $7E:0B9D | `wram_game_run_flag` | 0x1 | [task_scheduler.md](task_scheduler.md) |
| $7E:0B9E | `wram_frame_counter_true` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:0BA0 | `wram_irq_pending` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:0BA1 | `wram_nmi_frame_mode` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:0BA2 | `wram_irq_mode` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:0BA3 | `wram_apu_queue_write` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:0BA4 | `wram_apu_queue_read` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:0BA5 | `wram_menu_split_layers` | 0x1 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:0BA6-$7E:0BA7 | `wram_prng` | 0x2 | [boot_and_interrupts.md](boot_and_interrupts.md) |
| $7E:0BAA | `wram_player_sub_state` | 0x1 | [objects.md](objects.md), "Shared helpers (bank $04)" |
| $7E:0BAB | `wram_player_step` | 0x1 | [player.md](player.md) |
| $7E:0BAC | `wram_player_x_sub` | 0x1 | none |
| $7E:0BAD-$7E:0BAE | `wram_player_x_pos` | 0x2 | [sound.md](sound.md) |
| $7E:0BAF | `wram_player_y_sub` | 0x1 | none |
| $7E:0BB0-$7E:0BB1 | `wram_player_y_pos` | 0x2 | [bank_06.md](bank_06.md) |
| $7E:0BBB | `wram_player_anim_timer` | 0x1 | [player.md](player.md) |
| $7E:0BBF | `wram_player_frame` | 0x1 | [player.md](player.md) (`PLAYER_FRAME`) |
| $7E:0BC2-$7E:0BC3 | `wram_player_x_speed` | 0x2 | [player.md](player.md) (`PLAYER_X_SPEED`) |
| $7E:0BC4-$7E:0BC5 | `wram_player_y_speed` | 0x2 | [player.md](player.md) (`PLAYER_Y_SPEED`) |
| $7E:0BC6 | `wram_player_gravity` | 0x1 | [player.md](player.md) (`PLAYER_GRAVITY`) |
| $7E:0BCE | `wram_player_hit_damage` | 0x1 | [objects.md](objects.md), `player_take_damage` |
| $7E:0BCF | `wram_player_health` | 0x1 | [player.md](player.md) |
| $7E:0BD3 | `wram_player_terrain_flags` | 0x1 | [collision.md](collision.md) |
| $7E:0BD4 | `wram_player_contact_flags` | 0x1 | [collision.md](collision.md) |
| $7E:0BD8 | `wram_player_invulnerable` | 0x1 | [player.md](player.md) |
| $7E:0BDB | `wram_player_weapon` | 0x1 | [player.md](player.md) |
| $7E:0BDD | `wram_player_shot_count` | 0x1 | [player.md](player.md), [weapons.md](weapons.md) |
| $7E:0BDE-$7E:0BE3 | `wram_player_pad_data` | 0x6 | [player.md](player.md) |
| $7E:0BF8 | `wram_player_shoot_pose_timer` | 0x1 | [player.md](player.md), [weapons.md](weapons.md) |
| $7E:0BFA | `wram_dash_timer` | 0x1 | [player.md](player.md) |
| $7E:0BFF | `wram_charge_timer` | 0x1 | [weapons.md](weapons.md) |
| $7E:0C00 | `wram_player_charge_state` | 0x1 | [weapons.md](weapons.md) |
| $7E:0C03 | `wram_charge_level` | 0x1 | [weapons.md](weapons.md) |
| $7E:0C06 | `wram_player_solid_flags` | 0x1 | [player.md](player.md) |
| $7E:0C07-$7E:0C08 | `wram_player_max_fall_speed` | 0x2 | [player.md](player.md) |
| $7E:0C0B | `wram_player_dash_shot_count` | 0x1 | [weapons.md](weapons.md) |
| $7E:0C0F | `wram_player_shot_limit` | 0x1 | [weapons.md](weapons.md) |
| $7E:0C11 | `wram_player_facing` | 0x1 | [player.md](player.md) |
| $7E:0C12 | `wram_player_saved_sub_state` | 0x1 | [objects.md](objects.md), `player_freeze` |
| $7E:0C13 | `wram_player_hit_recovery_timer` | 0x1 | [player.md](player.md) |
| $7E:0C16 | `wram_player_script_hold` | 0x1 | [player.md](player.md) |
| $7E:0C18 | `wram_player_underwater` | 0x1 | [player.md](player.md) |
| $7E:0C25 | `wram_player_charge_shot_count` | 0x1 | [weapons.md](weapons.md) |
| $7E:0C2D | `wram_player_knockdown_timer` | 0x1 | [player.md](player.md) |
| $7E:0C30 | `wram_player_contact_immune` | 0x1 | [player.md](player.md) (`PLAYER_CONTACT_IMMUNE`) |
| $7E:0C31 | `wram_player_shot_invulnerable` | 0x1 | [player.md](player.md) (`PLAYER_SHOT_INVULNERABLE`) |
| $7E:0C32 | `wram_player_hit_immune` | 0x1 | [player.md](player.md) (`PLAYER_HIT_IMMUNE`) |
| $7E:0C35 | `wram_player_hadouken_count` | 0x1 | [player.md](player.md) (`PLAYER_HADOUKEN_COUNT`) |
| $7E:0C38-$7E:0C97 | `wram_obj_list_0c38` | 0x60 | [objects.md](objects.md) |
| $7E:0C98-$7E:0E17 | `wram_obj_list_0c98` | 0x180 | [objects.md](objects.md) |
| $7E:0E18 | `wram_ride_armor_exists` | 0x1 | [enemies.md](enemies.md), "Ride armor" |
| $7E:0E1A | `wram_ride_armor_state` | 0x1 | none |
| $7E:0E1C | `wram_ride_armor_x_sub` | 0x1 | none |
| $7E:0E1D-$7E:0E1E | `wram_ride_armor_x_pos` | 0x2 | none |
| $7E:0E1F | `wram_ride_armor_y_sub` | 0x1 | none |
| $7E:0E20-$7E:0E21 | `wram_ride_armor_y_pos` | 0x2 | none |
| $7E:0E32-$7E:0E33 | `wram_ride_armor_x_vel` | 0x2 | none |
| $7E:0E34-$7E:0E35 | `wram_ride_armor_y_vel` | 0x2 | none |
| $7E:0E36 | `wram_ride_armor_y_accel` | 0x1 | none |
| $7E:0E4B | `wram_ride_armor_heading` | 0x1 | [enemies.md](enemies.md) (`ARMOR_FACING`) |
| $7E:0E4E-$7E:0E53 | `wram_ride_armor_pad_data` | 0x6 | [enemies.md](enemies.md) (`RIDE_ARMOR_PAD_HELD`, `RIDE_ARMOR_PAD_PRESSED`) |
| $7E:0E68-$7E:1227 | `wram_enemy_table` | 0x3c0 | [objects.md](objects.md) |
| $7E:1228-$7E:1427 | `wram_player_shot_table` | 0x200 | [objects.md](objects.md) |
| $7E:1428-$7E:1627 | `wram_enemy_shot_table` | 0x200 | [objects.md](objects.md) |
| $7E:1628-$7E:1927 | `wram_item_table` | 0x300 | [objects.md](objects.md) |
| $7E:1928-$7E:1D07 | `wram_obj_list_1928` | 0x3e0 | [objects.md](objects.md) |
| $7E:1D08-$7E:1E07 | `wram_obj_list_1d08` | 0x100 | [objects.md](objects.md) |
| $7E:1E4D-$7E:1E4E | `wram_obj_camera_x` | 0x2 | [objects.md](objects.md) |
| $7E:1E50-$7E:1E51 | `wram_obj_camera_y` | 0x2 | [camera.md](camera.md) |
| $7E:1E5E-$7E:1E5F | `wram_camera_target_min_x` | 0x2 | [camera.md](camera.md) |
| $7E:1E60-$7E:1E61 | `wram_camera_target_max_x` | 0x2 | [camera.md](camera.md) |
| $7E:1E68-$7E:1E69 | `wram_camera_target_min_y` | 0x2 | [camera.md](camera.md) |
| $7E:1E6A-$7E:1E6B | `wram_camera_prev_x` | 0x2 | [stage_objects.md](stage_objects.md) |
| $7E:1E6C-$7E:1E6D | `wram_camera_prev_y` | 0x2 | [camera.md](camera.md) |
| $7E:1E6E-$7E:1E6F | `wram_camera_target_max_y` | 0x2 | [camera.md](camera.md) |
| $7E:1E78 | `wram_camera_shake_flags` | 0x1 | [camera.md](camera.md) |
| $7E:1E79 | `wram_camera_shake_x_time` | 0x1 | [camera.md](camera.md) |
| $7E:1E7A | `wram_camera_shake_y_time` | 0x1 | [camera.md](camera.md) |
| $7E:1E7E | `wram_camera_shake_x_period` | 0x1 | [camera.md](camera.md) |
| $7E:1E7F | `wram_camera_shake_y_period` | 0x1 | [camera.md](camera.md) |
| $7E:1E80 | `wram_camera_shake_x_count` | 0x1 | [camera.md](camera.md) |
| $7E:1E81 | `wram_camera_shake_y_count` | 0x1 | [camera.md](camera.md) |
| $7E:1E82 | `wram_camera_shake_x_amount` | 0x1 | [camera.md](camera.md) |
| $7E:1E83 | `wram_camera_shake_y_amount` | 0x1 | [camera.md](camera.md) |
| $7E:1E84 | `wram_camera_shake_x_sign` | 0x1 | [camera.md](camera.md) |
| $7E:1E85 | `wram_camera_shake_y_sign` | 0x1 | [camera.md](camera.md) |
| $7E:1E89 | `wram_bg2_camera_state` | 0x1 | [camera.md](camera.md) |
| $7E:1E8D-$7E:1E8E | `wram_bg2_camera_x` | 0x2 | [camera.md](camera.md) |
| $7E:1E90-$7E:1E91 | `wram_bg2_camera_y` | 0x2 | [camera.md](camera.md) |
| $7E:1ED2 | `wram_pause_menu_selection` | 0x1 | none |
| $7E:1F08 | `wram_stage_gfx_variant` | 0x1 | [checkpoint.md](checkpoint.md) |
| $7E:1F09 | `wram_stage_vram_variant` | 0x1 | [checkpoint.md](checkpoint.md) |
| $7E:1F0A | `wram_stage_palette_variant` | 0x1 | [gfx_load.md](gfx_load.md) |
| $7E:1F0D | `wram_shot_fired_type` | 0x1 | [weapons.md](weapons.md) |
| $7E:1F13 | `wram_obj_hold_player_shots` | 0x1 | none |
| $7E:1F14 | `wram_obj_hold_enemy_shots` | 0x1 | none |
| $7E:1F15 | `wram_obj_hold_enemies` | 0x1 | none |
| $7E:1F16 | `wram_obj_hold_items` | 0x1 | none |
| $7E:1F17 | `wram_obj_hold_1928` | 0x1 | none |
| $7E:1F18 | `wram_obj_hold_1d08` | 0x1 | none |
| $7E:1F19 | `wram_obj_skip_player` | 0x1 | [objects.md](objects.md) |
| $7E:1F23 | `wram_stage_exit` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:1F24 | `wram_pause_request` | 0x1 | [pause_menu.md](pause_menu.md) |
| $7E:1F25 | `wram_vram_dma_load` | 0x1 | [text_box.md](text_box.md) |
| $7E:1F27 | `wram_bg2_slide_active` | 0x1 | [camera.md](camera.md) |
| $7E:1F2C | `wram_window_flags` | 0x1 | which of the two window effects are in use, bits 6 and 7 |
| $7E:1F2E-$7E:1F2F | `wram_bg2_anchor_object` | 0x2 | [camera.md](camera.md) |
| $7E:1F3F-$7E:1F47 | `wram_object_shared_flags` | 0x9 | bytes the objects of one stage use to signal each other; the meaning differs by stage |
| $7E:1F48 | `wram_pad1_ignored` | 0x1 | not 0: `nmi_handler` leaves pad 1 as it was |
| $7E:1F7A | `wram_level_id` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:1F7B | `wram_sigma_progress` | 0x1 | [stage_select.md](stage_select.md) |
| $7E:1F7E | `wram_capsule_visit_count` | 0x1 | none |
| $7E:1F7F | `wram_ending_flag` | 0x1 | [player.md](player.md) |
| $7E:1F80 | `wram_lives` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:1F81 | `wram_checkpoint` | 0x1 | [checkpoint.md](checkpoint.md) |
| $7E:1F83-$7E:1F86 | `wram_sub_tanks` | 0x4 | [pause_menu.md](pause_menu.md) |
| $7E:1F87-$7E:1F96 | `wram_weapon_energy` | 0x10 | [pause_menu.md](pause_menu.md); see "Indexed names" |
| $7E:1F99 | `wram_upgrade_flags` | 0x1 | [pause_menu.md](pause_menu.md) |
| $7E:1F9A | `wram_max_health` | 0x1 | [player.md](player.md) |
| $7E:1F9B | `wram_intro_stage_done` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:1F9C | `wram_heart_tank_flags` | 0x1 | none |
| $7E:1F9D | `wram_copy_check_spawn_count` | 0x1 | [objects.md](objects.md), "Copy check" |
| $7E:1F9E | `wram_copy_check_state_count` | 0x1 | [objects.md](objects.md), "Copy check" |
| $7E:1F9F | `wram_copy_check_damage_count` | 0x1 | [objects.md](objects.md), "Copy check" |
| $7E:1FA0 | `wram_boss_intro_skipped` | 0x1 | [game_modes.md](game_modes.md) |
| $7E:1FA1-$7E:1FA2 | `wram_bg_draw_vram_base` | 0x2 | [bg_draw.md](bg_draw.md) |
| $7E:1FA3-$7E:1FA4 | `wram_bg_draw_x` | 0x2 | [bg_draw.md](bg_draw.md) |
| $7E:1FA5-$7E:1FA6 | `wram_bg_draw_y` | 0x2 | [bg_draw.md](bg_draw.md) |
| $7E:1FA7-$7E:1FA8 | `wram_bg_draw_prev_x` | 0x2 | [bg_draw.md](bg_draw.md) |
| $7E:1FA9-$7E:1FAA | `wram_bg_draw_prev_y` | 0x2 | [bg_draw.md](bg_draw.md) |
| $7E:1FAB-$7E:1FAC | `wram_bg_draw_block_map` | 0x2 | [bg_draw.md](bg_draw.md) |
| $7E:1FAD-$7E:1FAF | `wram_bg_draw_block_data` | 0x3 | [bg_draw.md](bg_draw.md) |
| $7E:1FB0-$7E:1FB1 | `wram_bg_draw_screen_map` | 0x2 | [bg_draw.md](bg_draw.md) |
| $7E:2000-$7E:A5FF | `wram_layer1_block_map` | 0x8600 | [bg_draw.md](bg_draw.md) |
| $7E:A600-$7E:E7FF | `wram_layer2_block_map` | 0x4200 | [bg_draw.md](bg_draw.md) |
| $7E:E800-$7E:EBFF | `wram_layer1_screen_map` | 0x400 | [bg_draw.md](bg_draw.md) |
| $7E:EC00-$7E:EFFF | `wram_layer2_screen_map` | 0x400 | [bg_draw.md](bg_draw.md) |
| $7E:F000-$7E:F7FF | `wram_vram_wram_queue` | 0x800 | [dma.md](dma.md) |
| $7E:F800-$7E:FA01 | `wram_stage_object_index` | 0x202 | [stage_objects.md](stage_objects.md) |
| $7E:FA02-$7E:FE01 | `wram_stage_object_records` | 0x400 | [stage_objects.md](stage_objects.md) |
| $7E:FFC0-$7E:FFC5 | `wram_button_config` | 0x6 | [input.md](input.md) |
| $7E:FFC7 | `wram_demo_index` | 0x1 | [option_and_password.md](option_and_password.md) |
| $7E:FFC8 | `wram_music_test` | 0x1 | [option_and_password.md](option_and_password.md) |
| $7E:FFC9 | `wram_sound_test` | 0x1 | [option_and_password.md](option_and_password.md) |
| $7E:FFFD | `wram_apu_loaded_song` | 0x1 | [sound.md](sound.md) |
| $7E:FFFE | `wram_apu_handshake` | 0x1 | [sound.md](sound.md) |
| $7E:FFFF | `wram_sound_driver_loaded` | 0x1 | [sound.md](sound.md) |
| $7F:8000-$7F:81FF | `wram_gfx_set_dest` | 0x200 | [gfx_load.md](gfx_load.md) |
| $7F:8200-$7F:82FF | `wram_gfx_set_vram` | 0x100 | [gfx_load.md](gfx_load.md) |
| $7F:8300-$7F:83FF | `wram_gfx_set_attr` | 0x100 | [gfx_load.md](gfx_load.md) |
| $7F:8400 | `wram_demo_state` | 0x1 | [input.md](input.md) |
| $7F:B400-$7F:B589 | `wram_sprite_state_save` | 0x18a | [oam.md](oam.md) |

## SRAM names

`symbols/ram.txt` also takes names at $70:0000-$7D:7FFF. Long operands in that range, and absolute operands below $8000 under a data bank of $70-$7D, are named like RAM and counted in `ram operands named`. The four names are the copy check probes ([objects.md](objects.md), "Copy check"). `python -m tools.symbols export` writes them to the Mesen label file as `SnesSaveRam` offsets: (bank - $70) × $8000 + address.

## Indexed names

An indexed operand is named by its base address. Code that reads `wram_weapon_energy` ($1F87) with X or Y = weapon × 2 or level × 2 often uses a base of $1F85 or $1F86. Without a hint it prints as `wram_sub_tanks+2,x` or `wram_sub_tanks+3,x`, although it reaches the weapon energy words, not the sub tanks.

The hint key `indexed_bases` (`at`, `symbol`) names one such instruction relative to a RAM symbol: `lda.w wram_weapon_energy-2,x` for base $1F85, `lda.w wram_weapon_energy-1,x` for base $1F86. It changes only the name; the bytes are the same. All 20 sites have the hint.

Weapon 0 is the buster and has no energy word; the words start at weapon 1. `wram_player_weapon` ($0BDB, `PLAYER_WEAPON`) is always even. Its writers:

- `sta` of 2 × the menu cursor at $00:CE3A.
- `sta` of 2 × the level at $00:AFF0.
- `stz` at $07:CCF2 and $08:D6CE.
- The weapon switch at $01:9A01-$01:9A29, which steps it by 2, stores $10 or stores 0.

The 18 writes to direct byte $33 in $00:A7C6-$00:AFC5 are the scene's own byte under D = $0E68, not the weapon.

### Sites where the index is never 0

At these 13 sites the index is at least 2 for base $1F85, or at least 1 for base $1F86, so the read always lands in the table.

| Site | Base | Index and why it is large enough |
| --- | --- | --- |
| $00:AFF6 | $1F86 | X = 2 × `wram_level_id`. This runs in the weapon get scene, which `stage_clear` starts only when `wram_boss_intro_skipped` ($1FA0) is 0. `stage_intro_check` ($00:95A6) sets it for stage 0, for stages 9 and up and for beaten stages, so the level is 1-8. |
| $00:C947 | $1F86 | X = 2 × level. `BEQ` on level 0 at $00:C93F and a `BCS` on 9 and up before the `ASL`, so the level is 1-8. |
| $00:D918, $00:D91D | $1F86 | Y = `wram_player_weapon`, taken after `BNE` at $00:D90F skips weapon 0. |
| $01:94E0, $01:94F7, $01:9507, $01:9519 | $1F85 | X = `PLAYER_WEAPON` read after the `BEQ` at $01:94DA skips weapon 0. It is even, so at least 2. |
| $01:9A07, $01:9A2D | $1F86 | X = `PLAYER_WEAPON` after the weapon switch. Left: weapon 0 is replaced by $10 and a value of 2 goes to 0 first, so it steps down only from 4 or more to 2 or more. Right: it steps up by 2 from a value other than $10, so it is at least 2. |
| $01:E062 | $1F86 | Y = `wram_player_weapon`, reached only by the `BNE` at $01:E058. |
| $01:E12B, $01:E154 | $1F85 | X starts at 2 at $01:E129 and the loop only adds 2. |

### Sites where the index can be 0

Seven sites read the same table with the same index, but the index can be 0. They have the hint because the table is what the code means to read. With index 0 the read lands on the bytes just before the table, which are the last two sub tanks.

| Site | When the index can be 0 |
| --- | --- |
| $01:E0A9, $01:E0CE | Y = `wram_player_weapon` in the next state of the same object. The check for weapon 0 is in an earlier state. |
| $00:D94E, $00:D95E, $00:D9A4, $00:D9AB | The weapon is read again on later frames than the check at $00:D90F, and the switch at $01:9A14 can set it to 0 (both shoulder buttons). |
| $04:AAE6 | X = 2 × `wram_level_id` with only a check for 9 and up, so the intro stage gives 0. |

The `stz.w wram_sub_tanks+2` and `+3` operands that are not indexed are the sub tanks themselves and stay as they are.
