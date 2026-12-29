# Scripted scenes

The opening, the weapon get screen, the scene after the last Sigma stage and the ending. Each runs its own loop with its own state table. The code is in `engine/scenes.asm` ($00:A028-$00:B070). [game_modes.md](game_modes.md) says where each is entered.

The opening and the weapon get screen are built the same way: an object at $0E68, a 3-state table, and identical second and third states. They are probably one shared scripted-scene engine.

## The opening (`opening_scene_run`, $A638)

D is the object at $0E68. States, table $A652:

| State | Routine | What it does |
| --- | --- | --- |
| 0 | `opening_scene_setup` ($A658) | BG mode 1, $1F11/$1F12 = 4, palettes $174 and $12, graphics lists $20 and $58 (`gfx_list_load_inline`), level $23 (the scene room) and `stage_layout_load`, then more set-up. |
| 2 | `opening_scene_state_play` $A703 | Saves the camera position as last frame's, runs the scene's sub-state (14 sub-states, table $A72F). Any button held skips to state 4 and queues sound command $F6. |
| 4 | `opening_scene_finish` ($A905) | Sets the object's +$35 (which ends the loop), fades out, sets `wram_game_submode` to 4 (the title screen) and kills task 3 (the text box). |

`opening_scene_yield` ($A930) is the loop's yield: it sets D to 0 around `task_yield`, because the scheduler's slot code reads the task slots in direct page.

`effect_opening_window` ($A94B) is the handler of $1928-list type $3D (stub `effect_opening_window_stub`, $F566). It takes its tile and palette numbers from `wram_gfx_set_vram`+$9C and `wram_gfx_set_attr`+$9C (graphics set $9C, [gfx_load.md](gfx_load.md)), then waits until $1F3C reaches 7 (the opening counts steps in $1F3C) before it moves to X $148, Y $2A, plays sound $88 and starts animation 0.

Sub-state and step routines ($A638-$AB99), by address: `opening_sub_start_text_8f` ($A74B), `opening_sub_wait_step_2` ($A758), `opening_sub_wait_step_3` ($A76A), `opening_sub_wait_step_4` ($A77C), `opening_sub_wait_step_5` ($A78E), `opening_sub_show_screen` ($A7A8), `opening_sub_wait_step_6` ($A7B2), `opening_sub_cycle_palettes` ($A7C9), `opening_sub_pan_camera` ($A7F2), `opening_sub_flash_screen` ($A818), `opening_sub_fade_coldata` ($A849), `opening_sub_load_room_24` ($A859), `opening_sub_start_text_90` ($A8A1), `opening_sub_wait_end` ($A8CD).

`effect_opening_window` states and sub-states: `effect_opening_window_state_init` ($A956), `effect_opening_window_state_run` ($A96D), `effect_opening_window_sub_0_wait` ($A984), `effect_opening_window_sub_1` ($A9AA), `effect_opening_window_sub_1_open` ($A9B5), `effect_opening_window_sub_1_hold` ($A9D7), `effect_opening_window_sub_1_close` ($A9ED), `effect_opening_window_sub_2` ($AA16), `effect_opening_window_sub_2_open` ($AA21), `effect_opening_window_sub_2_hold` ($AA43), `effect_opening_window_sub_2_close` ($AA59), `effect_opening_window_sub_3` ($AA82), `effect_opening_window_sub_3_open` ($AA8D), `effect_opening_window_sub_3_hold` ($AAAF), `effect_opening_window_sub_3_close` ($AAC5), `effect_opening_window_sub_4` ($AAEE), `effect_opening_window_sub_4_open` ($AAF9), `effect_opening_window_sub_4_hold` ($AB1B), `effect_opening_window_sub_4_end` ($AB31), `effect_opening_window_state_delete` ($AB3E).

`effect_weapon_get_particle` states (the object is described under the weapon get screen): `effect_weapon_get_particle_state_init` ($AB4D), `effect_weapon_get_particle_state_move` ($AB82), `effect_weapon_get_particle_state_delete` ($AB96).

## The weapon get screen (`weapon_get_scene`, $AB9A)

D is the object at $0E68. States, table $ABB4:

| State | Routine | What it does |
| --- | --- | --- |
| 0 | `weapon_get_scene_setup` ($ABBA) | BG mode 1, main screen BG1, BG2 and objects ($13), $1F11/$1F12 = 4, song $27, palette $170, then more set-up. |
| 2 | `weapon_get_scene_state_play` $ACA4 | Saves the camera and BG2 positions, runs the sub-state (16 sub-states, table $ACDC), skips to state 4 on a held button (also queuing sound command $F6), then ends with `weapon_get_scene_objects_update`. |
| 4 | `weapon_get_scene_finish` ($AF05) | Sets +$35, fades out and kills task 3. |

`weapon_get_scene_objects_update` ($AF49) runs the player shots, the $1928 list, `camera_update`, `bg2_scroll_update`, the $0C38 and $0C98 lists, then `oam_build` with D = 0, and clears $1F0D.

`weapon_get_scene_yield` ($AF3F) is the same D = 0 yield as `opening_scene_yield`; the two routines are byte-for-byte copies.

`effect_weapon_get_particle` ($AB42), the handler of $1928-list type $40 (stub `effect_weapon_get_particle_stub`, $F575), takes its tiles and palette from graphics set $9B the same way, starts animation $0E, and sets its X and Y speeds from `data_06EEB7`/`data_06EEB9` (the sine table area, [bank_06.md](bank_06.md)) picked through `data_068D14` by its parameter. Its next state moves it each frame and goes to state 4 when it leaves the screen; state 4 jumps to $02:8398. Which scene spawns it was not checked.

Sub-state and step routines ($AB9A-$B070), by address: `weapon_get_sub_init_scroll` ($ACFC), `weapon_get_sub_scroll_in` ($AD15), `weapon_get_sub_fade_white` ($AD40), `weapon_get_sub_slide_bg2` ($AD57), `weapon_get_sub_wait_slide` ($AD72), `weapon_get_sub_fade_in_text` ($AD99), `weapon_get_sub_weapon_name` ($ADBA), `weapon_get_sub_flash_start` ($ADD2), `weapon_get_sub_load_palette` ($ADF2), `weapon_get_sub_pause_demo` ($AE22), `weapon_get_sub_dim_screen` ($AE31), `weapon_get_sub_scroll_bg2_left` ($AE4F), `weapon_get_sub_drop_player` ($AE6F), `weapon_get_sub_demo_player` ($AE96), `weapon_get_sub_teleport_out` ($AED3), `weapon_get_sub_finish_wait` ($AEFA), `weapon_get_scroll_layers` ($AF16), `weapon_get_setup_player` ($AFC0).

## After the last Sigma stage (`final_stage_clear_scene`, $A028)

`stage_clear` runs this when `wram_sigma_progress` is 4 ([stage_banks.md](stage_banks.md)). It points D at the camera object $1E48 and each frame runs its state from the table at $A075, then five object steps ($A1B4, $A242, $A2B7, $A35B, $A42B), builds OAM and yields, until $1E48 becomes 0. Then it fades out, forces blank and clears everything (`object_ram_clear`, `hdma_channels_clear`, `screen_clear_and_yield`, `screen_registers_reset`).

`final_stage_clear_scene_setup` ($A083), state 0, clears the object RAM and the HDMA channels, resets the screen registers, sets $1F11/$1F12 to 4, loads graphics lists $6A, $6C, $6E and $70, palettes $1F6, $1F2 (at $40) and 0, and starts `fade_in_task`. A later state (`final_stage_clear_flash_palette`, $A0EB) calls `hdma_channel_add_coldata` ([screen.md](screen.md)).

State and step routines ($A028-$A509), by address: `final_stage_clear_flash_palette` ($A0EB), `final_stage_clear_hdma_step` ($A124), `final_stage_clear_fade_coldata` ($A14F), `final_stage_clear_play_music` ($A177), `final_stage_clear_start_text` ($A18A), `final_stage_clear_wait_text` ($A1A1), `final_stage_clear_player_update` ($A1B4), `final_stage_clear_player_init` ($A1C7), `final_stage_clear_player_fall` ($A201), `final_stage_clear_player_wait` ($A219), `final_stage_clear_player_pan` ($A226), `final_stage_clear_player_done` ($A241), `final_stage_clear_fortress_update` ($A242), `final_stage_clear_fortress_init` ($A253), `final_stage_clear_fortress_sink` ($A28D), `final_stage_clear_fortress_hold` ($A2A9), `final_stage_clear_fortress_done` ($A2B6), `final_stage_clear_effects_update` ($A2B7), `final_stage_clear_effect_step` ($A2D6), `final_stage_clear_spawn_explosion` ($A300), `final_stage_clear_bg_obj_update` ($A35B), `final_stage_clear_bg_obj_init` ($A37E), `final_stage_clear_bg_obj_wait` ($A3A5), `final_stage_clear_bg_obj_step_1` ($A3B2), `final_stage_clear_bg_obj_step_2` ($A3CD), `final_stage_clear_bg_obj_step_3` ($A3E8), `final_stage_clear_bg_obj_step_4` ($A403), `final_stage_clear_bg_obj_anim` ($A41A), `final_stage_clear_bg_obj_done` ($A42A), `final_stage_clear_cliff_update` ($A42B), `final_stage_clear_queue_armor_tiles` ($A45C), `final_stage_clear_set_hdma_table` ($A4F9).

## The ending (`ending_loop`, $A50A)

`ending_setup` ($A538) is state 0 of the 8-state table at $A528: brightness 0, graphics lists $72, $74, $76 and $20, DMA list $6A (`vram_dma_list_queue`), palettes $12 and $1F4, then more set-up.

Other state routines ($A50A-$A637), by address: `ending_state_wait_text` ($A5AF), `ending_state_start_music` ($A5C5), `ending_state_palette_2a` ($A5E3), `ending_state_palette_28` ($A5F6), `ending_state_palette_24` ($A609), `ending_state_fade_coldata` ($A61C), `ending_state_done` ($A637).
