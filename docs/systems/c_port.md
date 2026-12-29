# Behavioural C Port

The C port reimplements every routine in `symbols/rom.txt` in portable C11 under `port/`. Each routine is checked against the real Mega Man X (USA) Rev 1 ROM running inside the LakeSnes (MIT) SNES core. `port/host/` builds the whole game from the C routines ("Whole game").

Rules for the port (no inline assembly, no code that only makes the comparison pass, original bugs kept) are in the repo `CLAUDE.md`; the kept bugs are in [bugs.md](bugs.md).

## Layout

| Path | What it is |
| --- | --- |
| `port/CMakeLists.txt` | CMake build. Fetches LakeSnes at commit `9db90b86e46a377609305e298dd92d71cd1d4c8a` (or uses `build/lakesnes_src` when already cached), compiles its headless `snes/` core as `lakesnes`, the C port as `mmx_port`, and `routine_harness` for verification. |
| `port/include/mmx_state.h` | `MmxState` (128 KB WRAM, ROM pointer, 65816 registers and flags) and inline LoROM/WRAM/direct-page accessors. Also `MmxTaskHost`, `MmxBus` and `MmxApu`. |
| `port/include/mmx_routines.h` | Declarations of all ported C routines. |
| `port/include/mmx_hardware.h` | The hardware register names. |
| `port/include/mmx_scene.h` | Shared helpers of the story scenes. |
| `port/src/` | Portable C11 implementations grouped by system (no inline assembly, no code comments). |
| `port/test/routine_harness.c` | Loads the ROM into LakeSnes, sets up an input `MmxState`, runs the target 65816 routine in LakeSnes until it returns to a sentinel address (`$00:FFF1` for `rtl`, `k:$FFF1` for `rts`), runs the C implementation on a copy of the same input state, and compares all 128 KB of WRAM (excluding the 32-byte call stack scratch window) plus registers and flags. |
| `port/host/` | The program that runs the whole C game ("Whole game"). |
| `tools/build_port.py` | Locates CMake, Ninja and Visual Studio 2022 (any edition, `vcvars64.bat`) when not on PATH. Uses `clang-cl` from `C:\Program Files\LLVM` when it is installed (LakeSnes needs a compiler that takes `= {}`, which MSVC 14.33 does not). Builds `port/` into `build/port` and runs `routine_harness`. |

## Ported Routines

All files are in `port/src/`. "Covers" names the asm the file ports in full; pieces are under `asm/`. The number is the count of routines in the file or group.

### Engine

| C file | Covers | Routines |
| --- | --- | --- |
| `prng.c` | `prng_next` (`$04:9086`) | Advances `wram_prng` (`$7E:0BA6`) via `v * 3`, updates high/low bytes, and leaves `(lo << 8) \| next_lo` in `A` while preserving processor flags. |
| `math.c` | 3 routines | `distance_long` (`$00:CE9A`), `object_angle_to_player` (`$04:A081`), `angle_between_points` (`$04:A09C`) |
| `input.c` | 7: `engine/input.asm`, `engine/demo_input.asm` | `player_pad_update`, `player_pad_map_buttons`, `demo_pad_update`, `demo_pad_state_init`, `demo_pad_state_play`, `demo_pad_clear`, `demo_load_progress` |
| `checkpoint.c` | 5: `engine/checkpoint.asm` plus `ram_write_list_apply*` | `checkpoint_record_offset`, `checkpoint_place_object_long`, `checkpoint_place_cameras`, `ram_write_list_apply_long`, `ram_write_list_apply` |
| `palette.c` | 7: `engine/palette.asm`, `objects/palette_and_sprites.asm` (with `prng.c`), bank `$02` palette set loaders | `stage_palettes_load_long`, `stage_palettes_load`, `palette_cycle_start`, `palette_cycle_update`, `object_queue_sprite_tiles`, `palette_load_set_at`, `palette_load_set` |
| `sound.c` | 9 APU queue routines of `engine/sound.asm`, then the uploads | `apu_queue_command_ff`, `apu_queue_command_fe`, `apu_queue_command_f6`, `apu_queue_stop_all`, `apu_queue_command_long`, `apu_queue_sound`, `apu_queue_command`, `apu_queue_sound_at_object_long`, `apu_queue_sound_long`; `apu_upload`, `apu_play_song`, `apu_play_song_long`, `apu_upload_song_samples`, `apu_send_queued_command` (songs play) |
| `camera.c` | 32: `engine/camera.asm` plus 4 camera shake starters from `objects/helpers_bank_04.asm`; 7 more | `camera_shake_x_start`, `camera_shake_x_start_at`, `camera_shake_y_start`, `camera_shake_y_start_at`, `camera_state_init`, `camera_state_frozen`, `camera_state_follow`, `camera_limit_step_y`, `camera_limit_step_x`, `camera_follow_player_x`, `camera_follow_player_y`, `camera_clamp_to_area`, `camera_shake_x`, `camera_shake_y`, `camera_approach_target_bounds`, `bg2_scroll_state_init`, `bg2_scroll_state_frozen`, `bg2_scroll_state_parallax`, `bg2_scroll_limit_step`, `bg2_scroll_state_offset`, `bg2_scroll_state_parallax_x`, `bg2_scroll_state_parallax_y`, `bg2_scroll_state_slide_in`, `bg2_scroll_slide_in_init`, `bg2_scroll_slide_in_step`, `bg2_scroll_stop_long`, `bg2_scroll_slide_in_long`, `bg2_scroll_slide_in`, `bg2_scroll_redraw_rows_init`, `bg2_scroll_redraw_columns_track`, `bg2_parallax_x`, `bg2_parallax_y`; `camera_update`, `bg2_scroll_update` and the states that redraw background 2 row by row or column by column |
| `dma.c` | 3 VRAM DMA queue routines of `engine/dma.asm`, and more | `dma_read_record_split_bank`, `vram_dma_list_queue`, `vram_dma_list_queue_long` |
| `oam.c` | 23: `engine/oam.asm` | `oam_build`, `oam_draw_lists_front`, `oam_draw_lists_back`, `oam_draw_obj_list_0c38`, `oam_draw_player`, `oam_draw_object`, `oam_piece_position`, `hud_health_bar_update`, `hud_health_bar_init`, `hud_health_bar_draw`, `hud_health_bar_hide`, `hud_health_bar_hidden`, `hud_weapon_bar_update`, `hud_weapon_bar_init`, `hud_weapon_bar_draw`, `hud_weapon_bar_hide`, `hud_weapon_bar_hidden`, `hud_boss_bar_update`, `hud_boss_bar_init`, `hud_boss_bar_draw`, `hud_boss_bar_clear`, `hud_boss_bar_hide`, `hud_boss_bar_hidden` |
| `stage.c` | 10: `engine/stage_objects.asm`, `engine/stage_layout.asm` | `object_ram_clear`, `stage_object_records_clear`, `stage_object_lists_load`, `stage_objects_spawn_scroll`, `stage_objects_spawn_column`, `stage_layout_load`, `stage_layer_unpack`, `stage_layout_unpack`, `stage_screen_maps_clear`, `stage_layout_apply_boss_changes` |
| `bg_draw.c` | 29 from `engine/bg_draw.asm` and `bank_04.asm`, and more | `bg_draw_row_at_offset`, `bg2_draw_row_at`, `bg2_draw_column_at`, `bg1_draw_scroll_edges`, `bg2_draw_scroll_edges`, `bg_draw_x_moved`, `bg_draw_y_moved`, `bg_draw_edge_column`, `bg_draw_edge_row`, `bg_draw_column`, `bg_draw_row`, `bg_draw_column_queue`, `bg_draw_row_queue`, `bg1_draw_block_long`, `bg1_draw_block`, `bg_draw_locate`, `bg_draw_select_layer1`, `bg_draw_select_layer2`, and the dynamic tile-patch engine: `tile_patch_apply`, `tile_patch_apply_at`, `tile_patch_track_visible`, `tile_patch_block_on_screen`, `tile_patch_flush_run`, `tile_patch_split_row`, `tile_patch_split_column`, `tile_patch_emit_dma`, `tile_patch_copy_block_row`, `tile_patch_copy_block_column`, `tile_patch_vram_addr` |
| `objects.c` | 28 | `objects_update_all`, the slot loops of the eight object lists in their normal and held forms, the dispatch routines, the ride armor updates and `bg2_scroll_sync_object` |
| `object_types.c` | the eight type tables | The 320 one-line `_stub` routines of `asm/engine/object_types.asm` have no function of their own; each is a table row that names the handler. `trigger_unused_camera` is dead code that calls stale addresses, so its row is `obj_type_none`. |
| `task_scheduler.c` | | `task_scheduler`, `task_yield`, `task_sleep`, `task_yield_if_frame_over`, `task_exit` and the start and resume steps |
| `screen.c` | | the fades and their two tasks |
| `gfx_load.c` | | `decompress_task`, the graphics set and list loaders and `stage_vram_upload_task` |
| `text_box.c` | | `text_box_task` and its script codes |
| `interrupts.c`, `reset.c` | | `nmi_handler`, `irq_handler`, `reset_init` ("Hardware registers") |

### Object helpers

| C file | Covers | Routines |
| --- | --- | --- |
| `movement.c` | 10: `objects/movement.asm` plus `object_face_player` (`$04:ACA5`) | `object_apply_accel_down_left`, `object_apply_accel_down_right`, `object_apply_accel_up_left`, `object_apply_accel_up_right`, `object_apply_accel_down`, `object_apply_accel_up`, `object_apply_speed`, `object_apply_speed_x`, `object_apply_speed_y`, `object_face_player` |
| `slots.c` | 20: `objects/slots.asm` plus bank `$04` table clear/collect helpers | `object_find_free_indexed`, `item_table_find_free`, `obj_list_1928_find_free`, `obj_list_0c98_find_free`, `obj_list_1d08_find_free`, `enemy_table_find_free`, `player_shot_table_find_free`, `enemy_shot_table_find_free`, `object_delete_mark_record`, `object_delete`, `object_delete_keep_record`, `object_delete_clear_2c`, `enemy_table_clear`, `enemy_table_clear_except_storm_eagle_platform`, `enemy_table_collect_same_type`, `obj_list_1d08_collect_same_type`, `obj_list_1928_collect_same_type`, `item_table_clear`, `enemy_shot_table_clear`, `player_shots_cancel` |
| `visibility.c` | 9: `objects/visibility.asm` | `object_test_out_of_range`, `object_update_visibility_wide`, `object_update_visibility`, `object_add_sprite_list_0`, `object_add_sprite_list_1`, `object_add_sprite_list_2`, `object_add_sprite_list_3`, `object_add_sprite_list_4`, `object_add_sprite_list_5` |
| `animation.c` | 2: `objects/animation.asm` | `object_anim_start`, `object_anim_advance` |
| `collision.c` | 12: `objects/collision.asm` plus `object_hitbox_overlap_center`; also `object_solid_push_player` | `object_test_hitbox_overlap`, `enemy_test_other_enemies`, `object_test_enemy_shots`, `enemy_contact_damage`, `enemy_contact_hit_player`, `enemy_contact_hit_ride_armor`, `enemy_test_player_shots`, `object_take_hit_from_fired_shot`, `enemy_take_shot_hit`, `enemy_shot_hit_deflect`, `enemy_shot_hit_absorb`, `object_hitbox_overlap_center` |
| `effects.c` | 15: completes `objects/helpers_bank_04.asm`, plus `enemy_init_common` from `bank_02.asm` | `enemy_init_common`, `effect_explosion_spawn_at`, `object_spawn_effect_here`, `object_spawn_effect_random`, `shot_spawn_hit_effect`, `enemy_drop_item`, `enemy_drop_weapon_energy_large`, `enemy_drop_weapon_energy_small`, `enemy_drop_health_energy_large`, `enemy_drop_health_energy_small`, `enemy_drop_extra_life_jump`, `enemy_drop_sub_tank_jump`, `enemy_drop_nothing`, `enemy_drop_extra_life`, `object_spawn_enemy_explosion` |
| `terrain.c` | 57: `objects/terrain.asm` plus `player_collide_terrain` | `block_map_offset_at`, `block_map_offset_at_long`, `block_map_layer2_offset_at`, `object_probe_tile_long`, `object_probe_tile`, `terrain_probe_tile`, `block_map_write_long`, `block_map_write`, `block_map_inc_long`, `block_map_inc`, `player_test_wall_ahead`, `player_test_ceiling`, `object_collide_terrain`, `player_collide_terrain`, `terrain_test_vertical`, `terrain_test_walls`, `terrain_apply_push`, `terrain_wall_probe`, `terrain_wall_solid`, `terrain_wall_ladder`, `terrain_wall_spike_armored`, `terrain_wall_hazard_8`, `terrain_wall_spike_fatal`, `terrain_ceiling_probe`, `terrain_ceiling_air`, `terrain_ceiling_solid`, `terrain_ceiling_water`, `terrain_ceiling_tile_11`, `terrain_ceiling_spike_armored`, `terrain_ceiling_hazard_8`, `terrain_ceiling_spike_fatal`, `terrain_floor_probe`, `terrain_floor_dispatch`, `terrain_floor_air`, `terrain_floor_solid`, `terrain_floor_slope_up_half_lo`, `terrain_floor_slope_up_half_hi`, `terrain_floor_slope_down_half_hi`, `terrain_floor_slope_down_half_lo`, `terrain_floor_slope_up_quarter_0`, `terrain_floor_slope_up_quarter_1`, `terrain_floor_slope_up_quarter_2`, `terrain_floor_slope_up_quarter_3`, `terrain_floor_slope_down_quarter_3`, `terrain_floor_slope_down_quarter_2`, `terrain_floor_slope_down_quarter_1`, `terrain_floor_slope_down_quarter_0`, `terrain_floor_reprobe_above`, `terrain_floor_water`, `terrain_floor_spike_armored`, `terrain_floor_hazard_8`, `terrain_floor_spike_fatal`, `terrain_floor_conveyor_right`, `terrain_floor_conveyor_left`, `terrain_floor_tile_11`, `terrain_floor_clear_player_flags`, `terrain_tile_empty` |
| `walls_and_slopes.c` | 6: `objects/walls_and_slopes.asm` | `object_mark_player_contact_always`, `player_test_wall_near`, `player_test_wall_right`, `player_test_wall_left`, `object_floor_slope_class`, `object_floor_slope_index` |
| `platform_and_arc.c` | 8: completes `objects/platform_and_arc.asm` with `object_face_player` | `object_mark_player_contact`, `object_platform_collide_player`, `prng_step_signed_count`, `item_table_collect_pickups`, `object_solve_arc_speed`, `arc_solver_test_x_reach`, `arc_solver_flight_time`, `arc_solver_lookup_velocity` |
| `boss_defeat.c` | 13: `objects/boss_defeat.asm` | `boss_defeat_step`, `boss_defeat_state_hold`, `boss_defeat_state_tint_red`, `boss_defeat_state_flash_wait`, `boss_defeat_state_restore_tint`, `boss_defeat_state_flash_white`, `boss_defeat_state_fade_to_white`, `boss_defeat_state_fade_boss_white`, `boss_defeat_state_restore_palette`, `boss_defeat_award_weapon`, `boss_defeat_state_done`, `boss_defeat_spawn_effect`, `boss_exit_if_beaten` |

### Player, weapons and ride armor

| C file | Covers | Routines |
| --- | --- | --- |
| `player_control.c` | 20: `objects/player_control.asm` | `player_set_sub_state_16`, `player_apply_hit_damage`, `player_take_damage`, `player_set_sub_state_8`, `player_freeze`, `player_unfreeze`, `player_set_sub_state_1c`, `player_restore_sub_state_1c`, `player_set_sub_state_1e`, `player_set_sub_state_46`, `player_clear_sub_state`, `player_set_sub_state_36`, `player_set_sub_state_34`, `player_set_sub_state_38`, `player_set_sub_state_3c`, `player_set_sub_state_3e`, `player_set_sub_state_40`, `player_set_sub_state_3a`, `player_set_sub_state_2e`, `player_set_sub_state_30`, `player_set_sub_state_32` |
| `player.c` | 67: `player/enter.asm`, `player/dash.asm`, `player/effects.asm` and all 39 bank `$01` player helpers | `player_set_state_speed`, `player_face_dpad`, `player_enter_stand`, `player_enter_walk`, `player_enter_jump`, `player_enter_fall`, `player_enter_land`, `player_enter_hurt`, `player_enter_wall_kick`, `player_enter_wall_slide`, `player_enter_dash`, `player_enter_frozen`, `player_kill`, `player_enter_stage_clear`, `player_enter_ladder_grab`, `player_enter_ladder_top_exit`, `player_enter_ladder_top_enter`, `player_enter_ladder`, `player_enter_dash_end`, `player_double_tap_dash`, `player_double_tap_wait_first`, `player_double_tap_check_second`, `player_test_dash_allowed`, `player_dash_button`, `player_probe_tile`, `player_load_weapon_palette`, `player_spawn_charge_effect`, `player_spawn_victory_effect`, `player_water_surface_check`, `player_spawn_splash_bubbles`, `player_spawn_breath_bubbles`, `player_spawn_slide_dust`, `player_spawn_dash_dust`, `player_test_tile_11_below`, `player_spawn_state_overlay`, `palette_brighten_step`, `player_anim_step_keep_frame`, `player_anim_step`, `player_set_normal_anims`, `player_set_stun_anims`, `player_break_wall_block`, `player_set_slope_speed`, `player_steer_x`, `player_low_health_check`, `player_probe_slide_wall`, `player_apply_push_x`, `player_test_dash_held`, `player_spawn_armor_parts`, `player_spawn_kick_spark`, `player_set_normal_hitbox`, `player_spawn_death_effect`, `player_spawn_level_8_idle_effect`, `player_head_break_blocks`, `player_break_ceiling_block`, `player_spawn_block_debris_side`, `player_spawn_block_debris_above`, `player_find_ladder`, `player_weapon_autofire`, `player_spawn_ring_effect`, `player_hadouken_input`, `player_hadouken_wait_down`, `player_hadouken_wait_diag`, `player_hadouken_wait_forward`, `player_hadouken_wait_fire`, `player_test_hadouken_allowed`, `player_spawn_hadouken_shot`, `player_spawn_ending_object` |
| `player_states.c` | 118: `player/states.asm`, `player/update.asm`. With `player.c` this is the whole player engine. | `player_update`, `player_init`, `player_main`, all 35 player state machines (`stand`, `walk_start`, `walk`, `jump`, `fall`, `land`, `dead`, `hurt`, `wall_kick`, `wall_slide`, `dash`, `caught`, `frozen`, `stage_clear`, `hold`, `wait`, `dash_end`, `warp_in`, `ladder_grab`, `ladder_top_exit`, `ladder_top_enter`, `ladder`, `ride_armor`, `stun_fall`, `pose_2`, `scene_steps`, `teleport_out`, `knockdown`, `victory_pose`, `scripted_walk`, `stun_pose`, `health_refill`, `scripted_charge`, `hadouken`, `ending`) and all their step sub-routines, plus `player_flip_facing` and `player_spawn_death_orbs` |
| `player_overlays.c` | | `armor_part_overlay_update`, `shot_effect_trail`, `charge_effect_update` |
| `weapons.c` | 11: `weapons/switch.asm`, `weapons/charge.asm`, `weapons/fire.asm` plus `player_shot_play_sound`, `player_shot_spawn_companion` | `player_weapon_switch`, `player_charge_update`, `player_charge_wait_hold`, `player_charge_level_1`, `player_charge_level_2`, `player_test_shot_blocked`, `player_fire_keep_frame`, `player_fire`, `player_shot_pick_type`, `player_shot_play_sound`, `player_shot_spawn_companion` |
| `weapon_shots.c` | 60: `weapons/shots.asm` plus `player_shot_boomerang_cutter` from `bank_02.asm` | `player_shot_init`, `player_shot_place_at_muzzle`, all 7 bank `$01` player shot state machines (`player_shot_buster` X-Buster, `player_shot_charge_1` level-1 charge, `player_shot_unused_spiral` spiral shot, `player_shot_dash` dash shot, `player_shot_ride_armor_punch` ride armor punch, `player_shot_block_debris` block debris hitbox, `player_shot_zero_buster` Zero's buster), and `player_shot_boomerang_cutter` (Boomerang Cutter, 9 routines) |
| `weapon_shots_bank_03.c` | 176: `weapons/shots_bank_03.asm` | `player_shot_place_at_muzzle_long`, `player_shot_homing_torpedo_pick_tile_base`, `object_turn_around`, and all 19 bank `$03` weapon shot state machines (`02` Pink Spiral Charge, `03` Lv2 Charge, `04` Hadouken, `07` Homing Torpedo, `08` Chameleon Sting, `09` Rolling Shield, `0a` Fire Wave, `0b` Storm Tornado, `0c` Electric Spark, `0e` Shotgun Ice, `10` Charged Homing Torpedo, `11` Charged Chameleon Sting, `12` Charged Rolling Shield, `13` Charged Fire Wave, `14` Charged Storm Tornado, `15` Charged Electric Spark, `16` Charged Boomerang Cutter, `17` Charged Shotgun Ice, `1d` Helmet Block-Break Hitbox) |
| `ride_armor.c` | 51: `objects/ride_armor.asm` plus all 8 `armor_spawn_*` / `armor_test_tile_11_below` helpers from `enemies/armor.asm` | The playable Ride Armor state machine (`empty`, `board`, `stand`, `walk`, `punch`, `jump`, `fall`, `land`, `air_punch`, `dash`, `crouch`, `dash_punch`, `exit`, knockback, self-destruct, debris/dust spawners, player mount/eject) |

`weapons.c`, `weapon_shots.c` and `weapon_shots_bank_03.c` together cover all of `asm/weapons/` and every player shot in the ROM.

### Items

`items.c`, `items_bank_01.c` and `items_bank_02.c` together cover every item object in the ROM.

| C file | Covers | Routines |
| --- | --- | --- |
| `items.c` | 101: `objects/items_bank_03.asm`, `objects/items_bank_07.asm`, and parts of `items_bank_01.asm` and `items_bank_02.asm` | `item_collide_terrain`, `weapon_energy_refill_owned`, `item_weapon_energy` (weapon energy capsule, 11 routines), `item_health_energy` (health capsule + sub-tank refiller, 12 routines), `item_extra_life` (1UP extra life, 7 routines), `item_sub_tank` (Sub-Tank pickup, 11 routines), `item_heart_tank` (Heart Tank pickup, 12 routines), `item_falling_rock_spawner` (lava geyser spawner, 3 routines), `item_track_platform` (rect/poly moving platform, 13 routines), `item_flamer_platform` (elevator platform, 6 routines), `item_drop_platform` (falling bridge platform, 4 routines), `item_ceiling_rock` (bouncing tile-breaking rock, 1 routine), `item_blizzard_machine` (Storm Eagle wind fan + BG3 map builder, 7 routines), `item_side_platform` (horizontal moving platform, 5 routines), `item_square_track_platform` (square-track platform, 7 routines) |
| `items_bank_01.c` | 36: completes `objects/items_bank_01.asm` | `item_hoganmer_shield` (destructible armor/boss shield attachment, 15 routines), `item_boss_door` (right-side boss shutter door + 2x3 block writers, 8 routines), `item_scripted_door` (scripted shutter door, 6 routines), `item_storm_eagle_door` (left-side boss shutter door + block column writer, 7 routines) |
| `items_bank_02.c` | 37: completes `objects/items_bank_02.asm` | `item_falling_road` (falling platform/icicle, 6 routines), `item_collapsing_road` (crushing/falling platform, 10 routines), `item_anglerge_lure` (attached hanging platform/hook, 4 routines), `item_cruiziler_ship_background` (sliding/hidden gate/platform, 17 routines) |

### Effect objects ($1928 and $0C98 lists)

With the stage controllers below, these cover all active code in `asm/objects/`.

| C file | Covers | Routines |
| --- | --- | --- |
| `obj_1928_bank_00.c` | 25 | The opening scene objects `effect_opening_window` and `effect_weapon_get_particle` |
| `obj_1928_bank_01.c` | 40: `objects/obj_1928_bank_01.asm` | All 15 bank `$01` visual/stage effects: `effect_planty_fragment` falling debris, `02` one-shot anim, `03` intro explosion, `04` shattered pieces, `05` attached debris, `09` rising/flying sparks, `0a` Ready/stage overlay, `0b` player state overlay, `0c` water bubbles/splash, `0d` tethered chain link, `0e` orbiting energy orbs, `0f` directional shatter pieces, `11` breakable sprite, `12` scattered debris, `16` Armored Armadillo lava/water surge + palette cycle controller |
| `obj_1928_bank_02.c` | 73: `objects/obj_1928_bank_02.asm` plus `object_spawn_effect_splash_below` | `object_spawn_effect_splash_below` and all 23 bank `$02` visual/stage effects (`effect_dust`, `13`, `17`, `18`, `19`, `1a`, `1b`, `1c`, `1e`, `1f`, `20`, `21`, `22`, `23`, `24`, `25`, `26`, `27` wave HDMA, `31`, `32`, `33` palette cycle zone controller, `37`, `3b`) |
| `obj_1928_bank_03.c` | 46: `objects/obj_1928_bank_03.asm` plus `text_box_task_start` | `text_box_task_start`, `effect_scrap_robo_piece` (shatter pieces), `29` (angled sparks, 3 routines), `2a` + `effect_dialogue_window_spawn_long` (dialogue text box window HDMA, 8 routines), `44` (ending cutscene window HDMA, 7 routines), `2b` (bouncing debris), `2c` (attached anim), `2d` (ceiling drop-down hatch, 6 routines), `2f` (Storm Eagle sky/cloud wave HDMA + earthquake controller, 18 routines) |
| `obj_1928_bank_06.c` | | `effect_fire_plume_ember` |
| `obj_1928_bank_07.c` | 27: `objects/obj_1928_bank_07.asm` | `effect_light_window` (spotlight/beam window HDMA controller, 12 routines), `effect_kuwanger_afterimage` (afterimage/shadow, 1 routine), `effect_fire_plume_base` (timed effect, 2 routines), `effect_smoke_emitter` (spark emitter, 4 routines), `effect_smoke` (spark particle, 1 routine), `effect_screen_darkness` (Spark Mandrill darkness/power-outage lighting controller, 7 routines) |
| `password_and_effects.c` | 61: `objects/password.asm`, `objects/obj_0c98_bank_07.asm`, `objects/effect_bospider_door.asm`, `objects/effects_vile_hold_and_zero_scene.asm`, `objects/effect_zero_scene_prop.asm`, `objects/effect_wolf_sigma_part.asm`, `objects/obj_1928_bank_08.asm`, plus `trigger_tile_patch`, `trigger_tile_patch_spawn_long` | Password screen digits/cursor/items (12 routines), Shotgun Ice shard trail `shot_effect_ice_spark` and Charged Boomerang afterimage `shot_effect_boomerang_afterimage` (7 routines), boss door `effect_bospider_door` (5 routines), tile-patch trigger `trigger_tile_patch` + spawner (2 routines), and bank `$08` effects `effect_mandrill_ice_piece`, `07`, `30`, `3e`, `3f`, `41`, `42`, `43`, `45` (35 routines) |

### Stage controllers ($1D08 list)

These cover every active `obj_1d08` stage controller in the ROM. `trigger_unused_camera` is unreachable dead beta code with stale bank `$01` jump targets and is not ported.

| C file | Covers | Routines |
| --- | --- | --- |
| `obj_1d08_bank_01.c` | 41: all active routines in `objects/obj_1d08_bank_01.asm` | `trigger_camera_region` (camera region lock, 4 routines), `trigger_unused_window_mask` (window HDMA, 2 routines), `trigger_background_section` (BG2 section slide/parallax, 8 routines), `trigger_line_crossing` (zone-crossing camera/color-math/platform controller, 20 routines), `trigger_sine_faller_spawner` (enemy `$10` spawner, 2 routines), `trigger_launch_octopus_spawner` (enemy `$07` spawner, 2 routines), `trigger_chill_penguin_spawner` (enemy `$02` spawner, 2 routines), `trigger_debris_shower` (intro highway explosion spawner, 1 routine) |
| `obj_1d08_bank_02.c` | 15: `objects/obj_1d08_bank_02.asm` | `trigger_death_rogumer_start` (camera lock + enemy `$1A` spawner), `trigger_sea_attacker_spawner` (timed swarm spawner, 6 routines), `object_test_player_in_range_long`, `trigger_water_level` (BG3 lava/water vscroll controller), `trigger_color_fade` (camera-distance color tint controller, 2 routines), `trigger_water_drop_spawner` (bubble spawner), `trigger_beaten_stage_exit` (Storm Eagle stage exit trigger), `trigger_utuboros_start` (enemy `$23` spawner), `trigger_slide_cannon_platform` (paired enemy `$3F` + spark emitter spawner) |
| `obj_1d08_banks_03_07_08.c` | 48: `objects/obj_1d08_bank_03.asm`, `obj_1d08_bank_07.asm`, `obj_1d08_bank_08.asm` plus cooperative task starters | `task_create`, `task_kill`, `task_kill_mask`, `stage_gfx_load_task_start*`, `stage_vram_upload_task_start*`, `trigger_hideout_graphics` (Sigma gfx trigger), `trigger_stage_graphics_switch` (13 routines: zone-crossing gfx/vram/palette loader), `trigger_boss_gate_blocks` (5 routines: boss gate 3-block patcher), `trigger_empty` (5 routines: waterfall/window HDMA controller), `trigger_rt_55j_arena` (10 routines: Chill Penguin boots capsule room controller), `trigger_travelling_spark_spawner` (3 routines: enemy `$45` spawner), `trigger_storm_eagle_start` (4 routines: Storm Eagle boss intro trigger) |
| `obj_1d08_leftovers.c` | 19 | `obj_1d08` types `0b`, `0d`, `1c`, `21` and `22` |

### Enemy shots

These five files cover every enemy shot in the ROM.

| C file | Covers | Routines |
| --- | --- | --- |
| `enemy_shots_bank_01.c` | 62: `enemies/enemy_shots_bank_01.asm` | `enemy_shot_chain_ball` (chained flail/arm + `object_place_at_midpoint` + `object_apply_accel_by_quadrant`), `enemy_shot_flammingle`, `enemy_shot_iworm`, `enemy_shot_grappling_arm` (grab/slam claw + chain/effect spawners), `enemy_shot_axe_max_log` (pushable/launchable block), `enemy_shot_armor_soldier`, `enemy_shot_vile_stun` (attaching shot), `enemy_shot_thunder_slimer_lightning` |
| `enemy_shots_bank_02.c` | 80: `enemies/enemy_shots_bank_02.asm` | `enemy_shot_crusher_claw` (wrecking ball + 7-link chain + destructible floor block patcher, 29 routines), `enemy_shot_road_attacker_bullet`, `enemy_shot_bomb_been_bomb` (burning bomb), `enemy_shot_amenhopper_bomb` (water mine), `enemy_shot_bee_blader_missile` (homing missile/shot), `enemy_shot_gun_volt_missile`, `enemy_shot_anglerge_torpedo` (path-following multi-segment shot, 19 routines), `enemy_shot_unused` |
| `enemy_shots_bank_03.c` | 44: `enemies/enemy_shots.asm` | `enemy_shot_metall_bullet`, `13`, `14`, `17` (debris-spawning boulder/shot), `19` (bouncing trap bubble with 9 sub-states), `1b` (returning boomerang), `1c`, `25` (enemy `$4A` egg), `27` |
| `enemy_shots_bank_07.c` | 40: `enemies/enemy_shots_bank_07.asm` | `enemy_shot_chameleon_spike`, `1d`, `1e`, `1f`, `20`, `21` (oil + ignition + player slow), `22`, `23`, `24` |
| `enemy_shots_bank_08.c` | 37: `enemies/enemy_shots_bank_08.asm`, `enemy_shot_dodge_blaster.asm`, `enemy_shot_wolf_sigma_lightning.asm`, `enemy_shots_sigma.asm` plus `object_face_player_bank_07` | `object_face_player_bank_07`, `enemy_shot_dodge_blaster`, `26`, `28`, `29`, `2b`, `2c`, `2d`, `2e`, `2f`, `30`, `31`, `32` |

### Bosses

These files cover all of `asm/bosses/` and the three bosses in the bank files. What each boss does is in [bosses.md](bosses.md).

| C file | Covers | What is in it |
| --- | --- | --- |
| `boss_flame_mammoth.c` | 32: `bosses/flame_mammoth.asm` (the count includes `apu_play_song_long`, which is in `sound.c`) | Flame Mammoth: intro, health refill, jump + earthquake stun, oil pool spit, fireball spit, conveyor belt reversal, Boomerang Cutter trunk-cut counter, defeat sequence |
| `boss_storm_eagle.c` | 35: `bosses/storm_eagle.asm` | Storm Eagle: intro descent, wing gust + feather effects + player push, sky dive swoop, Storm Tornado spit, bird egg drop, weighted action picker, defeat sequence |
| `boss_boomer_kuwanger.c` | 47: `bosses/boomer_kuwanger.asm` | Boomer Kuwanger: intro zigzag dash, high-speed dash + afterimages, Boomerang Cutter throw, multi-position teleport, horn grab + ceiling slam, hurt recoil + Homing Torpedo stagger, defeat sequence |
| `boss_spark_mandrill.c` | 44: `bosses/spark_mandrill.asm` | Spark Mandrill: intro color-math flash + drop, Electric Spark ground shockwaves, ceiling climb + drop, Dash Punch + wall quake, leap, Shotgun Ice freeze/shatter state machine, defeat sequence |
| `boss_sting_chameleon.c` | 57: `bosses/sting_chameleon.asm` | Sting Chameleon: intro HDMA shimmer + palette fade uncloak, wall jump + ceiling drop, cloak/stealth stalk + HDMA wave, ceiling hang + falling spikes, Chameleon Sting 3-way fan, 4-zone tongue lash, recoil hop, defeat sequence |
| `boss_armored_armadillo.c` | 44: `bosses/armored_armadillo.asm` | Armored Armadillo and `enemy_shot_armored_armadillo`: intro ceiling break + bounce, roll/charge/ricochet, plasma fire + guard, shot detection + 8-way energy release, Electric Spark armor-strip sequence, defeat sequence |
| `boss_chill_penguin.c` | 62 | The boss, `enemy_shot_chill_penguin_ice`, `enemy_shot_ice_breath`, `effect_ice` and `object_spawn_debris_burst` |
| `boss_launch_octopus.c` | 35 | The boss |
| `boss_bospider.c` | 29 | The boss |
| `boss_rangda_bangda.c` | 32: `bosses/rangda_bangda.asm` plus the `table_7fd000_*` HDMA whiteout helpers | Sigma Fortress boss 1, Rangda Bangda, the controller: intro palette fade + eye/nose spawners, wave attack coordinator, closing-wall phase coordinator, combined-HP bar, HDMA color-math defeat whiteout |
| `boss_d_rex.c` | 61: `bosses/d_rex.asm` (`object_solid_push_player` is in `collision.c`) | Sigma Fortress boss 2, D-Rex top jaw, and `enemy_shot_d_rex_energy_ball` energy beam: slam attacks, reposition/link tracking, dash slam, energy barrage, palette hit-flash, HDMA color-math defeat whiteout |
| `boss_sigma.c` | 67: `bosses/sigma.asm` | Sigma, the final boss: door seal + Velguarder intro, Phase 1 Saber Sigma slash/jump/guard/wall-jump/dive/beam/weighted AI + cloak intro, Phase 2 Wolf Sigma head + hand/fire/lightning attack picker, ending whiteout defeat sequence |

### Enemies

Each `enemy_<name>.c` covers all of `asm/enemies/<name>.asm`. What each enemy does is in [enemies.md](enemies.md). The first table lists the files that have notes here; the counts of the rest follow.

| C file | Routines | What is in it |
| --- | --- | --- |
| `enemy_thunder_slimer.c` | 55 | Thunder Slimer miniboss: intro door tile patches, BG2 anchor + double-buffered HDMA squish/wave/stretch/collapse tables, hover/track/spark barrage, jump/fall/rise/wave-drop states, defeat sequence |
| `enemy_rt_55j.c` | 25 | RT-55J boxing miniboss (`enemy_rt_55j`): dual-hitbox armor/body, arc jump + landing camera shake, wall-probe + rocket punch grab/carry, low-HP damage smoke spawner |
| `enemy_rush_roader.c` | 41 with `enemy_cruiziler.c` | Crusher (`enemy_rush_roader`): slope-aware ground roll, wall/ledge probing, jump/land/turn cycles, hit recoil |
| `enemy_road_attacker.c` | 29 | Highway Road Attacker (`enemy_road_attacker`): ground/carrier spawn with paired `type_12`/`type_1b` parts, drop/charge/pause/brake loop, wall/edge probing, 3-stage destructible riding/carried states with piece spawners, hit-shake, path descent/crossing, 3-burst explosion |
| `enemy_spiky.c` | 11 | Rolling Wheel (`enemy_spiky`): slope-aware acceleration, wall-turn/jump, fall, two-stage death |
| `enemy_death_rogumer.c` | 28 | Intro Stage Dropship (`enemy_death_rogumer`): BG2 slide-in intro, Road Attacker spawner, Vile drop-in cutscene + graphics/music choreography |
| `enemy_gulpfer.c` | 39 with `enemy_bee_blader.c` | Gulper (`enemy_gulpfer`), aquatic grab-player AI: approach, suction pull + hitbox grab, player struggle/escape, patrol with water-surface probe, death |
| `enemy_amenhopper.c` | 20 | Water Skimmer (`enemy_amenhopper`): water surface snap + splash, skid/turn/wall-jump, home-range facing, random shot fire |
| `enemy_anglerge.c` | 42 | Anglerge miniboss: submerged intro rise + child objects, double-buffered HDMA window spotlight sweep + view-cone angle check, suction/push charge beam, 4-shot missile salvo, palette hit flash/save/restore, defeat tile patch/drop sequence |
| `enemy_bee_blader.c` | see `enemy_gulpfer.c` | Bee Blader (`enemy_bee_blader`), Intro Highway miniboss: camera lock, vertical hover bob, rapid fire, homing shot, bee spawner, damage-driven creep, 3-stage crash/crush/explode sequence |
| `enemy_utuboros.c` | 28 | Utuboros sea-serpent miniboss: camera bounds save/restore, 6 body segment `type_24` + tail `type_25` spawners, `$7F:D200` circular trail buffer, rise/dive/sweep/charge/path states, water splash spawners, defeat bounce/cleanup |
| `enemy_utuboros_body.c` | 13 | Utuboros body segments (`enemy_utuboros_body`): `$7F:D200` circular trail follow, curved-back player push/carry, staggered fall/item drop death |
| `enemy_velguarder.c` | 41 | Velguarder boss: intro howl + health fill, wall-jump + dash combo, flame charge + spark volley, dash rebound, 4-quadrant weighted action picker, Shotgun Ice hop recoil, defeat retreat/debris sequence |
| `enemy_ball_de_voux.c` | 11 | Spiky Crawler (`enemy_ball_de_voux`): drop/bounce/slide, wall-climb + ledge probe, crawl/turn, in-wall self-destruct |
| `enemy_cruiziler.c` | see `enemy_rush_roader.c` | Shared `object_carry_player` helper and Launch Octopus Submarine/Cruiser (`enemy_cruiziler`): deck player carrying, BG2 scroll sync, tile patching, turret/fish/missile spawners, rise/sink/destroy sequences |
| `enemy_scrap_robo.c` | 12, plus helpers | Flame Mammoth Crusher Block / Oil Drum (`enemy_scrap_robo`): solid push/carry, crusher-hit flatten, lava burn + flame spawner, shot fire, 4-piece shatter |
| `enemy_mine_cart.c` | 20 | Mine Cart (`enemy_mine_cart`): player carry, `$7F:D000` Y-history jump launch, slope accel, breakable `$3C` wall carving, bounce/impact, crash debris |
| `enemy_mole_borer.c` | 13 | Mole Borer (`enemy_mole_borer`): dual-hitbox body/drill, `$7F:F200` dig cell grid, live BG1 tile carving + rock debris, death flash |
| `enemy_batton_bone.c` | 15 | Batton Bone (`enemy_batton_bone`), including `enemy_batton_bone_start_rise` and `enemy_batton_bone_play_step_sound`: ceiling hang, emerge, aimed swoop/chase, damage retreat, ceiling re-perch |
| `enemy_armor_soldier.c` | 26 | Ride Armor Soldier: empty Ride Armor spawning, wait/approach/board transition, armored walk/jump/air-punch/dash/punch-hold/land combat loop, unarmored rifle fire fallback, guard/knockback, wreck debris death sequence |
| `enemy_armor.c`, `enemy_vile_armor_highway.c` | 70: `enemies/armor.asm`, `enemies/vile_armor_highway.asm` | Shared enemy Ride Armor helpers (facing, walk, shot-ahead test, attack contact hitbox switching, guard timer, knockback slide) and Intro Stage Vile in Ride Armor: drop-in, ship shake, 3-range decision table, walk/jump/dash/charge/punch, stun shot, scripted grab + Zero rescue cutscene, retreat boarding |
| `enemy_zero_rescue.c` | 37 | Intro Stage Zero (`enemy_zero_rescue`): Vile rescue shot, Zero Buster spawner, walk/camera lock, dialogue sync, Sigma Fortress intro/exit cutscene, stage-clear warp-out |
| `enemy_hotarion.c` | 11 | Armored Armadillo cave Spotlight Drone (`enemy_hotarion`): dual-channel HDMA window allocation/release, double-buffered `$7F:D000..D9D7` curved spotlight scanline table builder, shrink-on-death/out-of-range cleanup, exhaust spark spawner |
| `enemy_tombot.c` | 17 | Shared `object_test_near_point_long` helper and Sky Claw (`enemy_tombot`): swoop/dive/pull-up, aimed chase + turn, jet/debris spawners, exit point ascent |
| `enemy_sky_claw.c` | 25 | Grabber Crane (`enemy_sky_claw`): patrol/swoop, player grab/lift/carry/escape, `object_spawn_enemy_explosion` bomb drop, debris death |
| `enemy_upgrade_capsule.c` | 32 | Dr. Light Upgrade Capsule controller: upgrade-bit and Armored Armadillo Hadouken 5-visit/full-HP checks, dual-wall solid push, capsule descent with sparks, camera lock + open animation, beam-in/out palette cycling, Dr. Light hologram `enemy_armor_part` spawner, scripted button-config armor demo |
| `enemy_rangda_bangda_eyes.c` | 35 | Rangda Bangda Eyes (`enemy_rangda_bangda_eyes`): idle/hide, aimed swoop/return, single/triple shot patterns, param-based placement, 16-piece shatter effect |
| `enemy_d_rex_lower_half.c` | 41 | D-Rex Bottom Jaw (`enemy_d_rex_lower_half`): BG2 slide-in intro, partner `boss_d_rex` spawner & state sync, slam/bounce, speed-pick + wall-shake, sweep, center-rise, solid push/carry/crush, defeat explosions |
| `enemy_zero_hideout.c` | 49 | Zero, Sigma Fortress Stage 1 cutscene controller: entrance, dialogue animation sync, dash, sound-cue wait, energy cage, sacrifice jump + grab + charge, HDMA explosion whiteout + spawning Unarmored Vile, aftermath Zero Buster upgrade grant |
| `enemy_vile_armor_hideout.c` | 45: `enemies/vile_armor_hideout.asm` plus `enemy_zero_hideout_spawn_enemy_vile` | Sigma Fortress Vile in Ride Armor: phase-2 respawn skip, camera lock + dialogue trigger, 3-range decision tree, walk/jump/dash/charge/punch, stun shot, scripted grab/carry/drop/Zero sacrifice sequence |
| `enemy_vile.c` | 43: `enemies/vile.asm` plus `enemy_spawn_enemy_dialogue_portrait_long` | Unarmored Vile (Sigma Fortress Phase 2): intro cutscene + health fill, jump-shot volley, aimed shot, dash with afterimage trail, distance-weighted action picker, HDMA color-math defeat whiteout |
| `enemy_wolf_sigma_hand.c` | 24 | Wolf Sigma Claws (`enemy_wolf_sigma_hand`): circular orbit, aimed sweep/return, lightning shot `type_30` fire, rideable platform/contact hitboxes, defeat bounce/explosion |

Group totals where files were counted together: `enemy_d_rex_lower_half.c` + `enemy_zero_rescue.c` 78; `enemy_rangda_bangda_eyes.c` + `enemy_rt_55j.c` 60; `enemy_mine_cart.c` + `enemy_death_rogumer.c` + `enemy_mole_borer.c` 61; `enemy_tombot.c` + `enemy_sky_claw.c` + `enemy_wolf_sigma_hand.c` 67; `enemy_spiky.c` + `enemy_utuboros_body.c` + `enemy_batton_bone.c` 39; `enemy_ball_de_voux.c` + `enemy_scrap_robo.c` + `enemy_amenhopper.c` 43.

The other enemy files, with their routine counts:

- 269 routines: `enemy_hoganmer` (20), `enemy_flammingle` (12), `enemy_planty` (11), `enemy_launch_octopus_torpedo` (7), `enemy_axe_max` (14), `enemy_flame_mammoth_trunk` (9), `enemy_crusher` (16), `enemy_sine_faller` (14), `enemy_road_attacker_car` (15), `enemy_dodge_blaster` (9), `enemy_turn_cannon_platform` (6), `enemy_turn_cannon` (8), `enemy_falling_rock` (8), `enemy_bomb_been` (10), `enemy_death_rogumer_arm` (6), `enemy_sea_attacker` (12), `enemy_mad_pecker` (7), `enemy_creeper` (5), `enemy_utuboros_tail` (5), `enemy_gun_volt` (7), `enemy_metall_c15` (13), `enemy_dig_labour` (7), `enemy_crag_man` (12), `enemy_metal_wing` (14), `enemy_jamminger` (14), `enemy_flamer` (8).
- 312 routines: `enemy_factory_press` (7), `enemy_ladder_yadder` (15), `enemy_dialogue_portrait` (19), `enemy_tower_elevator` (9), `enemy_tombot_hive` (11), `enemy_slide_cannon` (8), `enemy_spring_launcher` (4), `enemy_breakable_window` (15), `enemy_sensor_beam_emitter` (6), `enemy_sensor_beam` (6), `enemy_sensor_turret` (6), `enemy_travelling_spark` (4), `enemy_exploding_structure` (5), `enemy_fire_plume` (9), `enemy_storm_eagle_platform` (20), `enemy_explosion` (1), `enemy_cruiziler_mine` (13), `enemy_leaking_pipe` (6), `enemy_armor_part` (9), `enemy_rolling_gabyoall` (12), `enemy_deck_cannon` (10), `enemy_ray_bit` (11), `enemy_snow_shooter` (5), `enemy_snowball` (6), `enemy_storm_eagle_egg` (1), `enemy_storm_eagle_chick` (4), `enemy_tombot_dome` (8), `enemy_lift_cannon` (6), `enemy_lift_cannon_platform` (14), `enemy_lift_cannon_pillar` (4), `enemy_mega_tortoise` (6), `enemy_dr_light_hologram` (8), `enemy_rangda_bangda_nose` (15), `enemy_rangda_bangda_walls` (15), `enemy_vile_room_cage` (5), `enemy_creeper_spawner` (3), `enemy_shaft_creeper` (6).

### Game modes, menus and scenes

| C file | Routines |
| --- | --- |
| `password.c` | 5: `password_encode`, `password_decode`, `password_unpack_digit`, `password_digits_to_codes`, `password_parity_check` |
| `stage_select.c` | The stage select screen with its cursor and marker sprites |
| `pause_menu.c` | The whole pause menu |
| `option_mode.c` | The option screen with its sound and music tests |
| `password_screens.c` | Typing in a password and showing one |
| `opening_scene.c`, `weapon_get_scene.c`, `final_stage_scene.c`, `ending.c` | 81: the story scenes |
| `title_modes.c`, `stage_play.c`, `boot.c` | 86: the main loop, title screen, demos and title menu; the stage loop with boss intros, death, game over and stage clear; and the boot task (`boot_task`) with the first sound upload and the logo |

On a PAL console, `game_restart` never returns in the ROM but does in the C. A program that runs the C must stop the old task itself; `port/host/game_host.c` does this.

## Routines without a C function

349 routines have no C function of the same name:

- 323 interrupt vectors and one-line type stubs. The type stubs are rows in tables.
- 21 one-line, empty or shared pieces whose work is done inside another C function: `reset`, `task_scheduler_resume_tail`, `attract_opening_scene`, the eight `stage_select_pick_level_N`, the two scene yields, and the empty steps of the title screen, stage loop, ending and last stage scene.
- 5 routines of `trigger_unused_camera`, which is dead code.

`config/port_merged.yaml` lists the merged ones, so `tools.progress` counts them as ported.

## Pausing tasks

`MmxTaskHost` in `mmx_state.h` is supplied by the program that runs the port:

| Function | What it must do |
| --- | --- |
| `start` | Give the slot a new stack and call `task_run` on it, which finds the C function for the slot's start address. Drop any old stack the slot had. Return when the task pauses. |
| `resume` | Go on with the slot's stack where it paused. Return when it pauses again. |
| `pause` | Called on the task's stack; switch back to the scheduler. |
| `wait_frame` | Called when the scheduler waits for the next frame. Do the NMI work and set `wram_game_run_flag`, or return false to leave `task_scheduler`. |

- `task_yield` and `task_sleep` set the slot's state and timer, call `pause`, and put X, Y and the flags back afterwards, as the ROM does. The data bank is left as the last task had it.
- `task_exit` frees the slot and never returns, so the host must not resume a slot whose state is 0.
- `frame_restart` in `MmxState` tells the scheduler that the task gave way through `task_yield_if_frame_over`.
- Slot state, timer and number are read through the direct page, as in the ROM. The stage select screen pauses while D is `$1E48`, so its slot is then at `$1E78` and no other task runs until it goes on.
- The start address of a new task is always read from page zero (`jmp ($0032,x)`).
- The C has no 65816 stack, so it does not write the saved stack pointer at `+4` of a slot, and A after a pause is not the stack pointer as it is in the ROM.
- A new task needs a row in the table at the top of `task_scheduler.c`, as `boot_task` has.

## Hardware registers

The C reaches the hardware registers (`$2100` to `$213F` and `$4200` to `$437F`) through `MmxBus` in `mmx_state.h`: a read function, a write function and a context pointer, supplied by the program that runs the port. `mmx_hardware.h` has the register names.

- A write to `HW_MDMAEN` must copy the data at once, taking work RAM from the `MmxState` it is given. The pause menu also copies the other way, from video memory to `$7F:A400`, so the write function must be able to change that work RAM.
- `interrupts.c` holds `nmi_handler` and `irq_handler`. The host calls the first at the start of vertical blank and the second at the raster line the C asked for. Both put every register back, so they can run between any two steps of the game code.
- `reset_init` in `reset.c` starts the game and ends in the scheduler loop. `game_restart` is the original's second entry at `$00:8016`, which keeps the loaded sound driver.
- The multiply and divide registers are plain C maths. The one place where that shows is in [bugs.md](bugs.md) (`launch_octopus_action_2_init`).
- When an upload queue runs past its end the original stops in an endless loop. The C stops reading the queue instead.

In `port/test/video_chip.h` the harness gives the C a second LakeSnes. After every routine it compares video memory, colours, sprites, the screen registers, the timers and the DMA channels with the ROM's. Both machines are held in vertical blank. `port/test/register_tests.h` also fills both with the same junk first, so that a missing write of zero is found.

## Sound chip

The C reaches the four sound ports through `MmxApu` in `mmx_state.h`: a read function, a write function and a context pointer. The program that runs the port supplies them. The upload loops wait for answers from the chip, so a read must let the chip run for a while.

In `port/test/sound_chip.h` the harness starts the real sound driver once with ROM code and restores that state before every ROM routine. Sound tests give the C a second LakeSnes sound chip and compare all sound RAM from `$02C0` up. Every other test gives the C a stand-in that answers any wait.

## Sound driver

`port/src/sound_driver.c` has the commands, uploads, fades and the two halves of a tick; `port/src/sound_voices.c` has the tracks, notes, pitch and volume. The driver's variables are the `SoundDriver` and `SoundVoice` structs in `mmx_sound_driver.h`, not sound RAM. Songs, effects, samples and the driver's own tables (note lengths, pitch, volume curve, pan, echo filters) are read from sound RAM, where the upload puts them, so no ROM bytes are in the source.

The program that runs the port supplies the sound RAM and two functions that read and write DSP registers. It calls `sound_driver_poll` often and adds to `new_ticks` every 256 samples. The upload handshake is a small state machine, so no call waits.

How it is checked:

- `sound_check.c` runs the C driver beside the original one. After every command and every tick it compares all driver and voice variables, the answers on ports 2 and 3, and the full ordered list of DSP writes. `mmx --verify` does this during every movie.
- `port/test/sound_driver_tests.h` does the same for all 48 song uploads (30 seconds each for the 33 with music), all 176 sound effects, and 3,840 random commands and effects over changing songs.
- `test_sound_host` plays five songs through both and compares loudness second by second. They are within 2%.

Known differences:

- The C driver does its work at once. The original needs time: in the tests a tick took up to 39 ms, and about 1.5% of ticks in songs started late and were caught up afterwards. So the C plays those notes slightly earlier than the original. The song's overall speed is the same.
- When the original is late it can also take a command a frame late. The checker tells the C driver when the original answered, so that the sound queue in work RAM can be compared. In normal play the C never waits.
- If command `$FD` (pitch) is sent while a new song's voice is still resting and has no instrument, the original computes a pitch from its own variables. No note is playing, so it cannot be heard. The game never sends `$FD`. The checker skips that one value.

## Whole game

`port/host/` builds `build/port/mmx.exe` (Windows only), which runs the whole C game. The game logic is all C. LakeSnes supplies the graphics, DMA and timer chips and the DSP, the chip that turns samples into sound. Its CPU and its sound processor (SPC700) never run in the C game. The sound driver is C; see "Sound driver".

- `game_host.c`: the program behind `MmxBus`, `MmxApu` and `MmxTaskHost`. Tasks are Windows fibers. `game_host_frame` runs the chips to the next vertical blank, calling `irq_handler` when the timer fires, then holds chip time while `nmi_handler` and the game logic run.
- `verify.c`: runs the ROM in a second LakeSnes with chip time held in the same way. `same_frame` then compares work RAM, video memory, colours, sprites, sound RAM from `$02C0` to `$E7FF`, the sound commands taken, D and DB. Left out: the stacks at `$0100` to `$02FF`, the saved stack pointers, `$000F` and `$7F:B70F`. `player_shot_boomerang_cutter_grab_item` copies `$0000` to `$001F` to `$7F:B700`, so `$7F:B70F` holds the same untracked byte.
- `sound_host.c`: runs the C sound driver. It steps the DSP once per sample and gives the driver a tick every 256 samples (8 ms), which is what timer 0 did.
- `sound_check.c`: watches the original driver in the ROM's LakeSnes and runs the C driver beside it.
- `movie.c`: reads and records the pad script. `--record FILE` replays FILE if it exists, then adds the new button presses to its end. It cannot be used with `--verify`; verify the finished file instead.
- The script format: One instruction per line: `wait N`, `press a+b N`, `random N SEED`, `poke ADDR VALUE`, `hold ADDR VALUE`, `release`. Addresses and values are hex, and pokes go to both games.
- Timing instructions, for movies made on a console that lags (`frame_timing.h`):
  - `lag a+b N`: N frames whose NMI comes while the game logic is still running. NMI reads the pad and counts the frame, but uploads nothing, and no new logic step starts. Use `none` for no buttons.
  - `drop a+b N`: N frames whose NMI comes in the last part of the background task. NMI uploads as usual, but the task then clears `wram_game_run_flag`, so no logic step starts.
  - `cut N`: in the next frame, the Nth `task_yield_if_frame_over` finds the frame over, so the background task goes on one frame later.
  - `expect ADDR VALUE`: stops the movie if that byte is different before the next frame.
- `window.c`: the window, keyboard and sound for playing.
- `draw_lines.c`: skips drawing when no picture is wanted.

Both sound sides get 16 cycles per port read while time is held, and one frame of cycles per frame. This also means the C game never slows down when the original would. The checker compares one step of game logic at a time, so it does not test the original's slowdown.

`python -m tools.verify_port` plays a full run of the game, the attract mode, all eight stage clears, the ending and random play from every checkpoint of all 13 stages, several movies at once. `--only NAME` picks movies by the start of their name, `--frames` sets the length of random play and `--seeds` the runs per checkpoint. Odd seeds own every weapon and upgrade. Movies and a picture of the last frame go in `build/movies/`.

Most of these movies use pokes to pick stages, refill health and end stages. `full_run` does not: it plays `port/movies/full_run.txt`, a TAS of the whole game, from power-on to the last screen with button presses only. All 136,572 frames match (2026-12-28, about 35 minutes). README, "Import a TAS", says where it comes from and which presses were added.

## Engine tests

`port/test/engine_tests.h` (`routine_harness ROM engine` runs only these) covers the sound uploads for all 32 songs, the camera, every type in every object list in normal and held form, and `objects_update_all` with a player, ride armor, enemies, an item and a moving camera. It also encodes 600 random progress states as passwords, types them back in (a third of them with a wrong digit and a third with random digits) and decodes them.

`port/test/task_tests.h` covers the pausing routines, and `port/test/register_tests.h` the interrupts, the reset and the register setup. `routine_harness ROM engine N` runs only engine test N.

- `verify_task` runs one routine in the ROM and the C together. At every pause it compares all work RAM (except the task stacks and saved stack pointers), D and DB, changes the same inputs on both sides (pads, queue sizes, load counters), and goes on.
- The scheduler test runs both schedulers for 4,000 frames with random tasks in slots 1 to 4 and 6 and compares at every task switch. It uses Windows fibers and is left out on other systems.
- `port/test/menu_tests.h` runs the pause menu, option screen, password screens and stage select this way with random buttons.
- `port/test/scene_tests.h` plays the four story scenes this way from start to end. The ending never returns, so it stops after 600 pauses.
- `port/test/game_tests.h` plays the title, demos, all stages, stage clears and boot this way with random buttons, deaths and pauses. These loops never return, so each run has a set number of pauses. The pads never hold opposite directions: on the stage select, that moves the cursor off its table and the ROM crashes.
- Text codes `$84` and `$85` appear in no message, so they are tested with a script written into a copy of the ROM.

## Enemy run test

`port/test/enemy_sweeps.h` plays an enemy instead of testing its routines one by one. Each play sets up a random position, terrain, player and object tables, then runs up to 220 frames of the C version. On each state or animation change, and on about one frame in ten otherwise, the ROM routine runs in LakeSnes from the same starting state and the two results are compared. A row can also name another object: `file` is its source file and `dp` its slot address.

- Compared: all 128 KB of work RAM plus D and DB. Left out: the 32-byte stack window and byte `$000F`.
- `$000F` gets the high byte of A as a side effect of `object_anim_start`, which stores 16 bits of A into `wram_scratch+14`. The port does not track that byte through every caller.
- `prepare_enemy_XX` and `nudge_enemy_XX` set up a parent, shorten timers or change health so that rare branches are reached.
- `routine_harness ROM XX` runs only enemy type `XX`.
