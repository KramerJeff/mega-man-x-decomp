# Behavioural C Port

Phase 4 reimplements every routine in `symbols/rom.txt` in portable C11 under `port/`, verified against the real Mega Man X (USA) Rev 1 ROM executed inside the LakeSnes (MIT) SNES core.

## Layout

- `port/CMakeLists.txt`: CMake build fetching LakeSnes at commit `9db90b86e46a377609305e298dd92d71cd1d4c8a` (or using `build/lakesnes_src` when already cached), compiling its headless `snes/` core as `lakesnes`, our C port as `mmx_port`, and `routine_harness` for verification.
- `port/include/mmx_state.h`: `MmxState` (128 KB WRAM, ROM pointer, 65816 registers and flags) and inline LoROM/WRAM/direct-page accessors.
- `port/include/mmx_routines.h`: declarations of all ported C routines.
- `port/src/`: portable C11 implementations grouped by system (no inline assembly, no code comments).
- `port/test/routine_harness.c`: loads the ROM into LakeSnes, sets up an input `MmxState`, runs the target 65816 routine in LakeSnes until it returns to a sentinel address (`$00:FFF1` for `rtl`, `k:$FFF1` for `rts`), runs the C implementation on a copy of the same input state, and compares all 128 KB of WRAM (excluding the 32-byte call stack scratch window) plus registers and flags.
- `tools/build_port.py`: locates CMake, Ninja, and Visual Studio 2022 BuildTools (`vcvars64.bat`) when not on PATH, builds `port/` into `build/port`, and runs `routine_harness`.

## Ported Routines

- `prng_next` (`$04:9086`, `port/src/prng.c`): advances `wram_prng` (`$7E:0BA6`) via `v * 3`, updates high/low bytes, and leaves `(lo << 8) | next_lo` in `A` while preserving processor flags.
- `port/src/math.c` (3 routines): `distance_long` (`$00:CE9A`), `object_angle_to_player` (`$04:A081`), `angle_between_points` (`$04:A09C`).
- `port/src/movement.c` (10 routines, 100% of `asm/objects/movement.asm` plus `object_face_player`): `object_apply_accel_down_left`, `object_apply_accel_down_right`, `object_apply_accel_up_left`, `object_apply_accel_up_right`, `object_apply_accel_down`, `object_apply_accel_up`, `object_apply_speed`, `object_apply_speed_x`, `object_apply_speed_y`, `object_face_player`.
- `port/src/slots.c` (20 routines, 100% of `asm/objects/slots.asm` plus bank `$04` table clear/collect helpers): `object_find_free_indexed`, `item_table_find_free`, `obj_list_1928_find_free`, `obj_list_0c98_find_free`, `obj_list_1d08_find_free`, `enemy_table_find_free`, `player_shot_table_find_free`, `enemy_shot_table_find_free`, `object_delete_mark_record`, `object_delete`, `object_delete_keep_record`, `object_delete_clear_2c`, `enemy_table_clear`, `enemy_table_clear_except_48`, `enemy_table_collect_same_type`, `obj_list_1d08_collect_same_type`, `obj_list_1928_collect_same_type`, `item_table_clear`, `enemy_shot_table_clear`, `player_shots_cancel`.
- `port/src/visibility.c` (9 routines, 100% of `asm/objects/visibility.asm`): `object_test_out_of_range`, `object_update_visibility_wide`, `object_update_visibility`, `object_add_sprite_list_0`, `object_add_sprite_list_1`, `object_add_sprite_list_2`, `object_add_sprite_list_3`, `object_add_sprite_list_4`, `object_add_sprite_list_5`.
- `port/src/animation.c` (2 routines, 100% of `asm/objects/animation.asm`): `object_anim_start`, `object_anim_advance`.
- `port/src/player_control.c` (20 routines, 100% of `asm/objects/player_control.asm`): `player_set_sub_state_16`, `player_apply_hit_damage`, `player_take_damage`, `player_set_sub_state_8`, `player_freeze`, `player_unfreeze`, `player_set_sub_state_1c`, `player_restore_sub_state_1c`, `player_set_sub_state_1e`, `player_set_sub_state_46`, `player_clear_sub_state`, `player_set_sub_state_36`, `player_set_sub_state_34`, `player_set_sub_state_38`, `player_set_sub_state_3c`, `player_set_sub_state_3e`, `player_set_sub_state_40`, `player_set_sub_state_3a`, `player_set_sub_state_2e`, `player_set_sub_state_30`, `player_set_sub_state_32`.
- `port/src/input.c` (2 routines, 100% of `asm/engine/input.asm`): `player_pad_update`, `player_pad_map_buttons`.
- `port/src/checkpoint.c` (5 routines, 100% of `asm/engine/checkpoint.asm` plus `ram_write_list_apply*`): `checkpoint_record_offset`, `checkpoint_place_object_long`, `checkpoint_place_cameras`, `ram_write_list_apply_long`, `ram_write_list_apply`.
- `port/src/palette.c` (7 routines, 100% of `asm/engine/palette.asm`, `asm/objects/palette_and_sprites.asm` with `prng.c`, and bank `$02` palette set loaders): `stage_palettes_load_long`, `stage_palettes_load`, `palette_cycle_start`, `palette_cycle_update`, `object_queue_sprite_tiles`, `palette_load_set_at`, `palette_load_set`.
- `port/src/movement.c`: also `object_face_player` (`$04:ACA5`).
- `port/src/collision.c` (12 routines, 100% of `asm/objects/collision.asm` plus `object_hitbox_overlap_center`): `object_test_hitbox_overlap`, `enemy_test_other_enemies`, `object_test_enemy_shots`, `enemy_contact_damage`, `enemy_contact_hit_player`, `enemy_contact_hit_ride_armor`, `enemy_test_player_shots`, `object_take_hit_from_fired_shot`, `enemy_take_shot_hit`, `enemy_shot_hit_deflect`, `enemy_shot_hit_absorb`, `object_hitbox_overlap_center`.
- `port/src/effects.c` (4 routines from `asm/objects/helpers_bank_04.asm`): `obj_1928_type_02_spawn_at`, `object_spawn_effect_here`, `object_spawn_effect_random`, `shot_spawn_hit_effect`.
- `port/src/sound.c` (9 APU queue routines from `asm/engine/sound.asm`): `apu_queue_command_ff`, `apu_queue_command_fe`, `apu_queue_command_f6`, `apu_queue_stop_all`, `apu_queue_command_long`, `apu_queue_sound`, `apu_queue_command`, `apu_queue_sound_at_object_long`, `apu_queue_sound_long`.
- `port/src/terrain.c` (10 terrain probe and block-map routines from `asm/objects/terrain.asm`): `block_map_offset_at`, `block_map_offset_at_long`, `block_map_layer2_offset_at`, `object_probe_tile_long`, `object_probe_tile`, `terrain_probe_tile`, `block_map_write_long`, `block_map_write`, `block_map_inc_long`, `block_map_inc`.
- `port/src/walls_and_slopes.c` (6 routines, 100% of `asm/objects/walls_and_slopes.asm`): `object_mark_player_contact_always`, `player_test_wall_near`, `player_test_wall_right`, `player_test_wall_left`, `object_floor_slope_class`, `object_floor_slope_index`.
- `port/src/camera.c` (4 camera shake routines from `asm/objects/helpers_bank_04.asm`): `camera_shake_x_start`, `camera_shake_x_start_at`, `camera_shake_y_start`, `camera_shake_y_start_at`.
- `port/src/dma.c` (3 VRAM DMA queue routines from `asm/engine/dma.asm`): `dma_read_record_split_bank`, `vram_dma_list_queue`, `vram_dma_list_queue_long`.
- `port/src/weapons.c` (1 routine, 100% of `asm/weapons/switch.asm`): `player_weapon_switch`.
