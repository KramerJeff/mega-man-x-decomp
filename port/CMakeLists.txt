cmake_minimum_required(VERSION 3.20)
project(mmx_port C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
  lakesnes
  GIT_REPOSITORY https://github.com/elzo-d/LakeSnes.git
  GIT_TAG 9db90b86e46a377609305e298dd92d71cd1d4c8a
)
FetchContent_MakeAvailable(lakesnes)

set(LAKESNES_FILES
  ${lakesnes_SOURCE_DIR}/snes/apu.c
  ${lakesnes_SOURCE_DIR}/snes/cart.c
  ${lakesnes_SOURCE_DIR}/snes/cpu.c
  ${lakesnes_SOURCE_DIR}/snes/dma.c
  ${lakesnes_SOURCE_DIR}/snes/dsp.c
  ${lakesnes_SOURCE_DIR}/snes/input.c
  ${lakesnes_SOURCE_DIR}/snes/ppu.c
  ${lakesnes_SOURCE_DIR}/snes/snes.c
  ${lakesnes_SOURCE_DIR}/snes/snes_other.c
  ${lakesnes_SOURCE_DIR}/snes/spc.c
  ${lakesnes_SOURCE_DIR}/snes/statehandler.c
)
add_library(lakesnes STATIC ${LAKESNES_FILES})
target_include_directories(lakesnes PUBLIC ${lakesnes_SOURCE_DIR}/snes)

add_library(mmx_port STATIC
  src/prng.c
  src/math.c
  src/movement.c
  src/slots.c
  src/visibility.c
  src/animation.c
  src/player_control.c
  src/input.c
  src/checkpoint.c
  src/palette.c
  src/collision.c
  src/sound.c
  src/terrain.c
  src/walls_and_slopes.c
  src/camera.c
  src/effects.c
  src/dma.c
  src/weapons.c
  src/player.c
  src/oam.c
  src/stage.c
  src/platform_and_arc.c
  src/boss_defeat.c
  src/bg_draw.c
  src/player_states.c
  src/weapon_shots.c
  src/items.c
  src/ride_armor.c
  src/weapon_shots_bank_03.c
  src/password_and_effects.c
  src/items_bank_02.c
  src/items_bank_01.c
  src/obj_1928_bank_07.c
  src/obj_1d08_bank_02.c
  src/obj_1d08_banks_03_07_08.c
  src/obj_1d08_bank_01.c
  src/obj_1928_bank_01.c
  src/obj_1928_bank_03.c
  src/obj_1928_bank_02.c
  src/enemy_shots_bank_08.c
  src/enemy_shots_bank_07.c
  src/enemy_shots_bank_03.c
  src/enemy_shots_bank_01.c
  src/enemy_shots_bank_02.c
  src/boss_flame_mammoth.c
  src/boss_storm_eagle.c
  src/boss_boomer_kuwanger.c
  src/boss_spark_mandrill.c
  src/boss_sting_chameleon.c
  src/boss_armored_armadillo.c
  src/boss_rangda_bangda.c
  src/boss_d_rex.c
  src/boss_sigma.c
  src/enemy_thunder_slimer.c
  src/enemy_anglerge.c
  src/enemy_velguarder.c
  src/enemy_armor.c
  src/enemy_vile_armor_highway.c
  src/enemy_vile_armor_hideout.c
  src/enemy_vile.c
  src/enemy_type_66.c
  src/enemy_road_attacker.c
  src/enemy_utuboros.c
  src/enemy_armor_soldier.c
  src/enemy_type_4d.c
  src/enemy_hotarion.c
  src/enemy_cruiziler.c
  src/enemy_type_0d.c
  src/enemy_gulpfer.c
  src/enemy_bee_blader.c
  src/enemy_type_62.c
  src/enemy_type_33.c
  src/enemy_type_5e.c
  src/enemy_rt_55j.c
  src/enemy_type_2b.c
  src/enemy_death_rogumer.c
  src/enemy_mole_borer.c
  src/enemy_tombot.c
  src/enemy_sky_claw.c
  src/enemy_type_6b.c
  src/enemy_spiky.c
  src/enemy_type_24.c
  src/enemy_batton_bone.c
  src/enemy_ball_de_voux.c
  src/enemy_scrap_robo.c
  src/enemy_amenhopper.c
  src/enemy_hoganmer.c
  src/enemy_flammingle.c
  src/enemy_planty.c
  src/enemy_type_08.c
  src/enemy_axe_max.c
  src/enemy_type_0e.c
  src/enemy_crusher.c
  src/enemy_sine_faller.c
  src/enemy_type_12.c
  src/enemy_dodge_blaster.c
  src/enemy_type_16.c
  src/enemy_turn_cannon.c
  src/enemy_type_18.c
  src/enemy_bomb_been.c
  src/enemy_type_1b.c
  src/enemy_sea_attacker.c
  src/enemy_mad_pecker.c
  src/enemy_creeper.c
  src/enemy_type_25.c
  src/enemy_gun_volt.c
  src/enemy_metall_c15.c
  src/enemy_dig_labour.c
  src/enemy_crag_man.c
  src/enemy_metal_wing.c
  src/enemy_jamminger.c
  src/enemy_type_38.c
  src/enemy_type_39.c
  src/enemy_ladder_yadder.c
  src/enemy_type_3c.c
  src/enemy_type_3d.c
  src/enemy_type_3e.c
  src/enemy_type_3f.c
  src/enemy_type_40.c
  src/enemy_type_41.c
  src/enemy_type_42.c
  src/enemy_type_43.c
  src/enemy_type_44.c
  src/enemy_type_45.c
  src/enemy_type_46.c
  src/enemy_type_47.c
  src/enemy_type_48.c
  src/enemy_type_4a.c
  src/enemy_type_4b.c
  src/enemy_type_4c.c
  src/enemy_type_4e.c
  src/enemy_type_4f.c
  src/enemy_type_50.c
  src/enemy_ray_bit.c
  src/enemy_snow_shooter.c
  src/enemy_type_54.c
  src/enemy_type_55.c
  src/enemy_type_56.c
  src/enemy_type_57.c
  src/enemy_lift_cannon.c
  src/enemy_type_59.c
  src/enemy_type_5a.c
  src/enemy_mega_tortoise.c
  src/enemy_type_5c.c
  src/enemy_type_5f.c
  src/enemy_type_60.c
  src/enemy_type_64.c
  src/enemy_type_68.c
  src/enemy_type_6a.c
  src/boss_chill_penguin.c
  src/boss_launch_octopus.c
  src/boss_bospider.c
  src/player_overlays.c
  src/obj_1928_bank_06.c
  src/obj_1d08_leftovers.c
  src/obj_1928_bank_00.c
  src/object_types.c
  src/objects.c
  src/password.c
  src/stage_select.c
  src/task_scheduler.c
  src/screen.c
  src/gfx_load.c
  src/text_box.c
  src/interrupts.c
  src/reset.c
  src/title_modes.c
  src/stage_play.c
  src/boot.c
  src/final_stage_scene.c
  src/ending.c
  src/opening_scene.c
  src/weapon_get_scene.c
  src/pause_menu.c
  src/option_mode.c
  src/password_screens.c
  src/sound_driver.c
  src/sound_voices.c
)
target_include_directories(mmx_port PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(routine_harness
  test/routine_harness.c
  host/command_log.c
  host/sound_check.c
  host/sound_host.c
)
target_include_directories(routine_harness PRIVATE host)
target_link_libraries(routine_harness PRIVATE mmx_port lakesnes)

enable_testing()
add_test(NAME routine_harness COMMAND routine_harness)

if(WIN32)
  add_library(lakesnes_host STATIC ${LAKESNES_FILES} host/draw_lines.c)
  target_include_directories(lakesnes_host PUBLIC ${lakesnes_SOURCE_DIR}/snes)
  set_source_files_properties(${lakesnes_SOURCE_DIR}/snes/snes.c PROPERTIES COMPILE_OPTIONS "$<$<STREQUAL:$<TARGET_PROPERTY:NAME>,lakesnes_host>:-Dppu_runLine=draw_line>;$<$<STREQUAL:$<TARGET_PROPERTY:NAME>,lakesnes_host>:-Dapu_runCycles=run_sound_cycles>")
  add_executable(mmx
    host/main.c
    host/command_log.c
    host/facts.c
    host/game_host.c
    host/movie.c
    host/sound_check.c
    host/sound_host.c
    host/verify.c
    host/window.c
  )
  target_compile_definitions(mmx PRIVATE _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(mmx PRIVATE mmx_port lakesnes_host winmm gdi32 user32)
endif()
