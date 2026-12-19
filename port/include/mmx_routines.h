#ifndef MMX_ROUTINES_H
#define MMX_ROUTINES_H

#include "mmx_state.h"

void prng_next(MmxState *s);

void distance_long(MmxState *s);

void object_apply_accel_down_left(MmxState *s);
void object_apply_accel_down_right(MmxState *s);
void object_apply_accel_up_left(MmxState *s);
void object_apply_accel_up_right(MmxState *s);
void object_apply_accel_down(MmxState *s);
void object_apply_accel_up(MmxState *s);
void object_apply_speed(MmxState *s);
void object_apply_speed_x(MmxState *s);
void object_apply_speed_y(MmxState *s);

void object_find_free_indexed(MmxState *s);
void item_table_find_free(MmxState *s);
void obj_list_1928_find_free(MmxState *s);
void obj_list_0c98_find_free(MmxState *s);
void obj_list_1d08_find_free(MmxState *s);
void enemy_table_find_free(MmxState *s);
void player_shot_table_find_free(MmxState *s);
void enemy_shot_table_find_free(MmxState *s);
void object_delete_mark_record(MmxState *s);
void object_delete(MmxState *s);
void object_delete_keep_record(MmxState *s);
void object_delete_clear_2c(MmxState *s);

void object_test_out_of_range(MmxState *s);
void object_update_visibility_wide(MmxState *s);
void object_update_visibility(MmxState *s);
void object_add_sprite_list_0(MmxState *s);
void object_add_sprite_list_1(MmxState *s);
void object_add_sprite_list_2(MmxState *s);
void object_add_sprite_list_3(MmxState *s);
void object_add_sprite_list_4(MmxState *s);
void object_add_sprite_list_5(MmxState *s);

void object_anim_advance(MmxState *s);
void object_anim_start(MmxState *s);

void player_set_sub_state_16(MmxState *s);
void player_apply_hit_damage(MmxState *s);
void player_take_damage(MmxState *s);
void player_set_sub_state_8(MmxState *s);
void player_freeze(MmxState *s);
void player_unfreeze(MmxState *s);
void player_set_sub_state_1c(MmxState *s);
void player_restore_sub_state_1c(MmxState *s);
void player_set_sub_state_1e(MmxState *s);
void player_set_sub_state_46(MmxState *s);
void player_clear_sub_state(MmxState *s);
void player_set_sub_state_36(MmxState *s);
void player_set_sub_state_34(MmxState *s);
void player_set_sub_state_38(MmxState *s);
void player_set_sub_state_3c(MmxState *s);
void player_set_sub_state_3e(MmxState *s);
void player_set_sub_state_40(MmxState *s);
void player_set_sub_state_3a(MmxState *s);
void player_set_sub_state_2e(MmxState *s);
void player_set_sub_state_30(MmxState *s);
void player_set_sub_state_32(MmxState *s);

void player_pad_update(MmxState *s);
void player_pad_map_buttons(MmxState *s);

void checkpoint_record_offset(MmxState *s);
void checkpoint_place_object_long(MmxState *s);
void checkpoint_place_cameras(MmxState *s);
void ram_write_list_apply_long(MmxState *s);
void ram_write_list_apply(MmxState *s);

void stage_palettes_load_long(MmxState *s);
void stage_palettes_load(MmxState *s);
void palette_cycle_start(MmxState *s);
void palette_cycle_update(MmxState *s);
void object_queue_sprite_tiles(MmxState *s);
void palette_load_set_at(MmxState *s);
void palette_load_set(MmxState *s);

void dma_read_record_split_bank(MmxState *s);
void vram_dma_list_queue(MmxState *s);
void vram_dma_list_queue_long(MmxState *s);

void player_shots_cancel(MmxState *s);
void player_weapon_switch(MmxState *s);
void player_charge_update(MmxState *s);
void player_charge_wait_hold(MmxState *s);
void player_charge_level_1(MmxState *s);
void player_charge_level_2(MmxState *s);
void player_test_shot_blocked(MmxState *s);
void player_fire_keep_frame(MmxState *s);
void player_fire(MmxState *s);
void player_shot_pick_type(MmxState *s);
void player_shot_play_sound(MmxState *s);
void player_shot_spawn_companion(MmxState *s);

void demo_pad_update(MmxState *s);
void demo_pad_state_init(MmxState *s);
void demo_pad_state_play(MmxState *s);
void demo_pad_clear(MmxState *s);
void demo_load_progress(MmxState *s);

void object_face_player(MmxState *s);

void object_test_hitbox_overlap(MmxState *s);
void enemy_test_other_enemies(MmxState *s);
void object_test_enemy_shots(MmxState *s);
void enemy_contact_damage(MmxState *s);
void enemy_contact_hit_player(MmxState *s);
void enemy_contact_hit_ride_armor(MmxState *s);
void enemy_test_player_shots(MmxState *s);
void object_take_hit_from_fired_shot(MmxState *s);
void enemy_take_shot_hit(MmxState *s);
void enemy_shot_hit_deflect(MmxState *s);
void enemy_shot_hit_absorb(MmxState *s);
void object_hitbox_overlap_center(MmxState *s);

void obj_1928_type_02_spawn_at(MmxState *s);
void object_spawn_effect_here(MmxState *s);
void object_spawn_effect_random(MmxState *s);
void shot_spawn_hit_effect(MmxState *s);

void apu_queue_command_ff(MmxState *s);
void apu_queue_command_fe(MmxState *s);
void apu_queue_command_f6(MmxState *s);
void apu_queue_stop_all(MmxState *s);
void apu_queue_command_long(MmxState *s);
void apu_queue_sound(MmxState *s);
void apu_queue_command(MmxState *s);
void apu_queue_sound_at_object_long(MmxState *s);
void apu_queue_sound_long(MmxState *s);

void block_map_offset_at(MmxState *s);
void block_map_offset_at_long(MmxState *s);
void block_map_layer2_offset_at(MmxState *s);
void object_probe_tile_long(MmxState *s);
void object_probe_tile(MmxState *s);
void terrain_probe_tile(MmxState *s);
void block_map_write_long(MmxState *s);
void block_map_write(MmxState *s);
void block_map_inc_long(MmxState *s);
void block_map_inc(MmxState *s);
void player_test_wall_ahead(MmxState *s);
void player_test_ceiling(MmxState *s);
void object_collide_terrain(MmxState *s);
void player_collide_terrain(MmxState *s);
void terrain_test_vertical(MmxState *s);
void terrain_test_walls(MmxState *s);
void terrain_apply_push(MmxState *s);
void terrain_wall_probe(MmxState *s);
void terrain_wall_solid(MmxState *s);
void terrain_wall_ladder(MmxState *s);
void terrain_wall_spike_armored(MmxState *s);
void terrain_wall_hazard_8(MmxState *s);
void terrain_wall_spike_fatal(MmxState *s);
void terrain_ceiling_probe(MmxState *s);
void terrain_ceiling_air(MmxState *s);
void terrain_ceiling_solid(MmxState *s);
void terrain_ceiling_water(MmxState *s);
void terrain_ceiling_tile_11(MmxState *s);
void terrain_ceiling_spike_armored(MmxState *s);
void terrain_ceiling_hazard_8(MmxState *s);
void terrain_ceiling_spike_fatal(MmxState *s);
void terrain_floor_probe(MmxState *s);
void terrain_floor_dispatch(MmxState *s);
void terrain_floor_air(MmxState *s);
void terrain_floor_solid(MmxState *s);
void terrain_floor_slope_up_half_lo(MmxState *s);
void terrain_floor_slope_up_half_hi(MmxState *s);
void terrain_floor_slope_down_half_hi(MmxState *s);
void terrain_floor_slope_down_half_lo(MmxState *s);
void terrain_floor_slope_up_quarter_0(MmxState *s);
void terrain_floor_slope_up_quarter_1(MmxState *s);
void terrain_floor_slope_up_quarter_2(MmxState *s);
void terrain_floor_slope_up_quarter_3(MmxState *s);
void terrain_floor_slope_down_quarter_3(MmxState *s);
void terrain_floor_slope_down_quarter_2(MmxState *s);
void terrain_floor_slope_down_quarter_1(MmxState *s);
void terrain_floor_slope_down_quarter_0(MmxState *s);
void terrain_floor_reprobe_above(MmxState *s);
void terrain_floor_water(MmxState *s);
void terrain_floor_spike_armored(MmxState *s);
void terrain_floor_hazard_8(MmxState *s);
void terrain_floor_spike_fatal(MmxState *s);
void terrain_floor_conveyor_right(MmxState *s);
void terrain_floor_conveyor_left(MmxState *s);
void terrain_floor_tile_11(MmxState *s);
void terrain_floor_clear_player_flags(MmxState *s);
void terrain_tile_empty(MmxState *s);

void player_set_state_speed(MmxState *s);
void player_face_dpad(MmxState *s);
void player_enter_stand(MmxState *s);
void player_enter_walk(MmxState *s);
void player_enter_jump(MmxState *s);
void player_enter_fall(MmxState *s);
void player_enter_land(MmxState *s);
void player_enter_hurt(MmxState *s);
void player_enter_wall_kick(MmxState *s);
void player_enter_wall_slide(MmxState *s);
void player_enter_dash(MmxState *s);
void player_enter_frozen(MmxState *s);
void player_kill(MmxState *s);
void player_enter_stage_clear(MmxState *s);
void player_enter_ladder_grab(MmxState *s);
void player_enter_ladder_top_exit(MmxState *s);
void player_enter_ladder_top_enter(MmxState *s);
void player_enter_ladder(MmxState *s);
void player_enter_dash_end(MmxState *s);
void player_double_tap_dash(MmxState *s);
void player_double_tap_wait_first(MmxState *s);
void player_double_tap_check_second(MmxState *s);
void player_test_dash_allowed(MmxState *s);
void player_dash_button(MmxState *s);
void player_probe_tile(MmxState *s);
void player_load_weapon_palette(MmxState *s);
void player_spawn_charge_effect(MmxState *s);
void player_spawn_victory_effect(MmxState *s);
void player_water_surface_check(MmxState *s);
void player_spawn_splash_bubbles(MmxState *s);
void player_spawn_breath_bubbles(MmxState *s);
void player_spawn_slide_dust(MmxState *s);
void player_spawn_dash_dust(MmxState *s);
void player_test_tile_11_below(MmxState *s);
void player_spawn_state_overlay(MmxState *s);
void palette_brighten_step(MmxState *s);

void object_mark_player_contact_always(MmxState *s);
void player_test_wall_near(MmxState *s);
void player_test_wall_right(MmxState *s);
void player_test_wall_left(MmxState *s);
void object_floor_slope_class(MmxState *s);
void object_floor_slope_index(MmxState *s);

void object_angle_to_player(MmxState *s);
void angle_between_points(MmxState *s);

void enemy_table_clear(MmxState *s);
void enemy_table_clear_except_48(MmxState *s);
void enemy_table_collect_same_type(MmxState *s);
void obj_list_1d08_collect_same_type(MmxState *s);
void obj_list_1928_collect_same_type(MmxState *s);
void item_table_clear(MmxState *s);
void enemy_shot_table_clear(MmxState *s);

void camera_shake_x_start(MmxState *s);
void camera_shake_x_start_at(MmxState *s);
void camera_shake_y_start(MmxState *s);
void camera_shake_y_start_at(MmxState *s);
void camera_state_init(MmxState *s);
void camera_state_frozen(MmxState *s);
void camera_state_follow(MmxState *s);
void camera_limit_step_y(MmxState *s);
void camera_limit_step_x(MmxState *s);
void camera_follow_player_x(MmxState *s);
void camera_follow_player_y(MmxState *s);
void camera_clamp_to_area(MmxState *s);
void camera_shake_x(MmxState *s);
void camera_shake_y(MmxState *s);
void camera_approach_target_bounds(MmxState *s);
void bg2_scroll_state_init(MmxState *s);
void bg2_scroll_state_frozen(MmxState *s);
void bg2_scroll_state_parallax(MmxState *s);
void bg2_scroll_limit_step(MmxState *s);
void bg2_scroll_state_offset(MmxState *s);
void bg2_scroll_state_parallax_x(MmxState *s);
void bg2_scroll_state_parallax_y(MmxState *s);
void bg2_scroll_state_slide_in(MmxState *s);
void bg2_scroll_slide_in_init(MmxState *s);
void bg2_scroll_slide_in_step(MmxState *s);
void bg2_scroll_stop_long(MmxState *s);
void bg2_scroll_slide_in_long(MmxState *s);
void bg2_scroll_slide_in(MmxState *s);
void bg2_scroll_redraw_rows_init(MmxState *s);
void bg2_scroll_redraw_columns_track(MmxState *s);
void bg2_parallax_x(MmxState *s);
void bg2_parallax_y(MmxState *s);

void oam_build(MmxState *s);
void oam_draw_lists_front(MmxState *s);
void oam_draw_lists_back(MmxState *s);
void oam_draw_obj_list_0c38(MmxState *s);
void oam_draw_player(MmxState *s);
void oam_draw_object(MmxState *s);
void oam_piece_position(MmxState *s);
void hud_health_bar_update(MmxState *s);
void hud_health_bar_init(MmxState *s);
void hud_health_bar_draw(MmxState *s);
void hud_health_bar_hide(MmxState *s);
void hud_health_bar_hidden(MmxState *s);
void hud_weapon_bar_update(MmxState *s);
void hud_weapon_bar_init(MmxState *s);
void hud_weapon_bar_draw(MmxState *s);
void hud_weapon_bar_hide(MmxState *s);
void hud_weapon_bar_hidden(MmxState *s);
void hud_boss_bar_update(MmxState *s);
void hud_boss_bar_init(MmxState *s);
void hud_boss_bar_draw(MmxState *s);
void hud_boss_bar_clear(MmxState *s);
void hud_boss_bar_hide(MmxState *s);
void hud_boss_bar_hidden(MmxState *s);

void object_ram_clear(MmxState *s);
void stage_object_records_clear(MmxState *s);
void stage_object_lists_load(MmxState *s);
void stage_objects_spawn_scroll(MmxState *s);
void stage_objects_spawn_column(MmxState *s);
void stage_layout_load(MmxState *s);
void stage_layer_unpack(MmxState *s);
void stage_layout_unpack(MmxState *s);
void stage_screen_maps_clear(MmxState *s);
void stage_layout_apply_boss_changes(MmxState *s);

void object_mark_player_contact(MmxState *s);
void object_platform_collide_player(MmxState *s);
void prng_step_signed_count(MmxState *s);
void item_table_collect_pickups(MmxState *s);
void object_solve_arc_speed(MmxState *s);
void arc_solver_test_x_reach(MmxState *s);
void arc_solver_flight_time(MmxState *s);
void arc_solver_lookup_velocity(MmxState *s);

#endif
