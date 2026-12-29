# Player object

The player is the object at $0BA8 ([objects.md](objects.md), "Slot lists"). Its code is in bank $01: the update loop, the handlers of the 36 sub-states (35 handlers: $1E and $46 share one) and their helpers. Shooting, charging and weapon switching are in [weapons.md](weapons.md).

| Piece | Range | Holds |
| --- | --- | --- |
| `asm/player/update.asm` | $01:812E-$01:82ED | `player_update`, `player_init`, `player_main` |
| `asm/player/states.asm` | $01:82EE-$01:93B1 | the sub-state handlers and their steps |
| `asm/player/enter.asm` | $01:95D6-$01:971B | the `player_enter_*` routines |
| `asm/player/dash.asm` | $01:971C-$01:97D1 | the dash starters |
| `asm/player/effects.asm` | $01:9A93-$01:9CDC | the effect spawners |

The C port is in `port/src/player.c`, `port/src/player_states.c` and `port/src/player_control.c` ([c_port.md](c_port.md)).

## Fields

The player has the common slot layout, so `config/structs.yaml` gives it a `player` struct with base $0BA8. A direct page operand is printed as `PLAYER_<field>` wherever the tracker knows D = $0BA8 (mostly bank $01, where `player_update` runs). Absolute addresses such as $0BCF keep their `wram_player_*` RAM names.

The common fields (+$00 active, +$01 state, +$02 sub-state, +$04/+$05 X, +$07/+$08 Y, +$0E screen flags, +$11 attributes, +$12 sprite list, +$16 animation, +$17 frame, +$1A/+$1C speeds, +$1E gravity, +$20 hitbox, +$22/+$24 last position, +$31 sprite set) mean what [objects.md](objects.md) says, and the struct also has the animation, tile base and terrain fields that [objects.md](objects.md) lists for `obj`. Notes on the common fields:

- The player is moved by the same speed helpers as other objects and drawn by `oam_draw_player` ([oam.md](oam.md)) only when +$0E is set. The camera reads its +$22/+$24.
- `player_update` calls `object_queue_sprite_tiles` every frame, which reads the sprite set at +$31 (`PLAYER_SPRITE_SET`). The states store `sprite_set_player` there, or `data_05A886` for the stun pose.
- The sub-state byte is `wram_player_sub_state` ($0BAA).
- +$13 ($0BBB) is the animation timer (`PLAYER_ANIM_TIMER`, `wram_player_anim_timer`). The blink timer is +$6B.
- `PLAYER_FRAME` is `wram_player_frame`, `PLAYER_GRAVITY` is `wram_player_gravity`, and the speeds are `wram_player_x_speed` and `wram_player_y_speed`.
- `PLAYER_CONTACT_FLAGS` (+$2C, $0BD4) is set by objects the player touches ([collision.md](collision.md)).
- `player_take_damage` subtracts `wram_player_hit_damage` ($0BCE) from the health.

Fields only the player has:

| Field | Offset | Address | Use |
| --- | --- | --- | --- |
| `PLAYER_STEP` | +$03 | $0BAB | The step inside the current sub-state. Every sub-state handler jumps on it (`LDX $03`, `JMP (table,X)`), and every way into a sub-state clears it (`wram_player_step`). |
| `PLAYER_HEALTH` | +$27 | $0BCF | Health. Bits 0-6 are the value: `stage_play_frame` goes to `stage_player_dead` when it is 0, `stage_check_pause` will not pause at 0, and `pause_draw_health_bar` draws it against `wram_max_health`. Bit 7 is set after every change. Also `wram_player_health`. |
| `PLAYER_FLOOR_SNAP_OFF` | +$2F | $0BD7 | Non-zero turns off the floor snap in `terrain_floor_probe` ([collision.md](collision.md)). The player sets it to 8 when it leaves the ground (jump, fall, hurt) and clears it when it lands. |
| `PLAYER_INVULNERABLE` | +$30 | $0BD8 | Non-zero means contact damage cannot hit. The hit path in `enemy_contact_damage` and step 0 of `player_state_hurt` set it; `player_main` clears it when the blink timer +$6B runs out. Also `wram_player_invulnerable`. |
| `PLAYER_WEAPON` | +$33 | $0BDB | Selected weapon × 2 ([weapons.md](weapons.md)). Also `wram_player_weapon`. |
| `PLAYER_SHOT_COUNT` | +$35 | $0BDD | Player shots alive. The fire routines add one; every shot handler subtracts one when it deletes itself. Also `wram_player_shot_count`. |
| `PLAYER_PAD` | +$36 | $0BDE | Three words: held, held last frame, newly pressed, built by `player_pad_update` through the button configuration ([input.md](input.md)). Also `wram_player_pad_data`. |
| `PLAYER_SHOOT_POSE_TIMER` | +$50 | $0BF8 | Frames left in the shooting pose; set to $10 when a shot is fired ([weapons.md](weapons.md)). Also `wram_player_shoot_pose_timer`. |
| `PLAYER_DASH_TIMER` | +$52 | $0BFA | Frames left in a dash, set to $20 by `player_state_dash`. Also `wram_dash_timer`. |
| `PLAYER_DASH_MOMENTUM` | +$55 | $0BFD | Set to $10 by a dash or a dash wall kick, cleared by landing, walking, standing and wall contact. While it is set a jump uses the dash speed, and a plain buster shot becomes type 6 ([weapons.md](weapons.md)). |
| `PLAYER_DASH_KICK_TIMER` | +$56 | $0BFE | Set to $0A when the dash action is pressed against a wall in the air; counted down by `player_main`. A wall kick that starts while it runs uses the dash speed. |
| `PLAYER_CHARGE_TIMER`, `PLAYER_CHARGE_STATE`, `PLAYER_SHOT_LEVEL`, `PLAYER_CHARGE_FLASH_TIMER`, `PLAYER_CHARGE_LEVEL` | +$57-+$5B | $0BFF-$0C03 | The buster charge ([weapons.md](weapons.md)). |
| `PLAYER_RUN_SPEED` | +$5C | $0C04 | The X speed used for steering (`player_steer_x`): $0178 for walking and jumping, $0375 after a dash. |
| `PLAYER_SOLID_FLAGS` | +$5E | $0C06 | `PLAYER_TERRAIN_FLAGS` ORed with `PLAYER_CONTACT_FLAGS`, built at the start of `player_update`: bit 0 wall on the right, bit 1 wall on the left, bit 2 floor, bit 3 ceiling, from either the terrain or a solid object. Also `wram_player_solid_flags`. |
| `PLAYER_MAX_FALL_SPEED` | +$5F | $0C07 | The most negative Y speed a fall reaches: $FA80, or $FD40 under water (set by the terrain tile handlers when $1F1C is set). Also `wram_player_max_fall_speed`. |
| `PLAYER_DASH_SHOT_COUNT` | +$63 | $0C0B | Type 6 shots alive ([weapons.md](weapons.md)). Also `wram_player_dash_shot_count`. |
| `PLAYER_TERRAIN_OFF` | +$64 | $0C0C | Non-zero skips `object_collide_terrain` in `player_collide_terrain`. Set on a ladder, while dead, while beaming out and while riding the ride armor. |
| `PLAYER_SHOT_LIMIT` | +$67 | $0C0F | Most player shots alive at once ([weapons.md](weapons.md)). Also `wram_player_shot_limit`. |
| `PLAYER_FACING` | +$69 | $0C11 | $40 facing right, 0 facing left. `player_update` copies it into bit 6 of the attributes at the end of every frame. Also `wram_player_facing`. |
| `PLAYER_HIT_RECOVERY_TIMER` | +$6B | $0C13 | Set to $3C after a hit. While it runs the player blinks (+$0E follows bit 0 of the frame counter); at 0 `PLAYER_INVULNERABLE` is cleared. Also `wram_player_hit_recovery_timer`. |
| `PLAYER_SCRIPT_HOLD` | +$6E | $0C16 | Written with a sub-state number by the bank $04 routines that take control of the player (`player_freeze`, `player_set_sub_state_1e` and others in [objects.md](objects.md)) and cleared when they give it back. The player code reads it only to stop charging. Also `wram_player_script_hold`. |
| `PLAYER_SHOOT_ANIM_OFFSET` | +$6F | $0C17 | Added to the animation number of each moving state: $22 normally, 0 while the shooting pose shows (the shooting animations are $22 below the plain ones). |
| `PLAYER_UNDERWATER` | +$70 | $0C18 | Bit 0 set under water, by the terrain tile handlers when the stage has water ($1F1C). Turns off dash dust and wall slide dust and starts the breath bubbles. Also `wram_player_underwater`. |
| `PLAYER_LOW_HEALTH_ANIM` | +$73 | $0C1B | $1D when health is at most a quarter of `wram_max_health`, else 0; added to the standing animation (`player_low_health_check`). |
| `PLAYER_PUSH_X_SPEED` | +$79 | $0C21 | A signed 16-bit X speed added on top of the player's own by `player_apply_push_x` in the walk, jump and fall states. Cleared on wall kicks, ladders and hits. |
| `PLAYER_CHARGE_SHOT_COUNT` | +$7D | $0C25 | Charged shots alive ([weapons.md](weapons.md)). Also `wram_player_charge_shot_count`. |
| `PLAYER_HADOUKEN_STEP`, `PLAYER_HADOUKEN_TIMER` | +$7F, +$80 | $0C27, $0C28 | The input reader for the secret move (`player_hadouken_input`, "Hadouken"). |
| `PLAYER_COPY_CHECK_COUNT` | +$83 | $0C2B | The counter of the copy check in `player_update` ([objects.md](objects.md), "Copy check"). |
| `PLAYER_KNOCKDOWN_TIMER` | +$85 | $0C2D | Frames the player stays down in `player_state_knockdown`; `player_set_sub_state_36` stores its A here. Also `wram_player_knockdown_timer`. |
| `PLAYER_CONTACT_IMMUNE` | +$88 | $0C30 | Non-zero makes `enemy_contact_damage` skip the player. `player_shot_fire_wave_charged` sets it to $FF when it starts and clears it when it ends; `player_init` and `player_shots_cancel` clear it. Also `wram_player_contact_immune`. |
| `PLAYER_SHOT_INVULNERABLE` | +$89 | $0C31 | Set while a `player_shot_chameleon_sting_charged` shot is alive (it stores 2 at its start and clears it when it goes); `player_update` ORs it into `PLAYER_HIT_IMMUNE` every frame. Also `wram_player_shot_invulnerable`. |
| `PLAYER_HIT_IMMUNE` | +$8A | $0C32 | Rebuilt at the start of every `player_update` as `$1F0C` OR `PLAYER_INVULNERABLE` OR `PLAYER_SHOT_INVULNERABLE`, and raised by one on a hit ([collision.md](collision.md)). Non-zero means nothing hurts the player: `enemy_contact_damage` skips it, the damaging-tile branches of the wall states take the wall kick instead of `player_enter_hurt` or `player_kill`, and enemies in banks $01, $02, $03, $07 and $08 test it before their own damage. Also `wram_player_hit_immune`. |
| `PLAYER_FORCED_PAD` | +$8C | $0C34 | ORed into the held high byte of the pad every frame, so a script can hold buttons: `player_state_scripted_charge` and `player_state_ending` hold the shot action ($40), and `player_state_stage_clear` holds bit 0 (right) in one of its branches. |
| `PLAYER_HADOUKEN_COUNT` | +$8D | $0C35 | `player_shot_hadouken` (the hadouken) adds one when it starts and subtracts one when it goes; `player_shots_cancel` clears it. `player_test_hadouken_allowed` blocks a new hadouken while it is not 0. Also `wram_player_hadouken_count`. |

The armor parts are the $0C38-list overlays, not bytes of the player slot.

### Unnamed bytes

These stay unnamed because they are used for more than one thing or their readers are not traced:

| Offset | Use |
| --- | --- |
| +$4E, +$4F | A countdown in most states, but also the next sub-state in the ladder grab and the wall side in the wall slide. |
| +$51, +$53, +$54 | The double tap reader. |
| +$61, +$62 | The wall slide's saved Y speed. |
| +$65, +$66 | The floor slope class this frame and last frame. |
| +$72, +$74 | Water surface flags and splash timer. |
| +$78 | The auto-fire timer ([weapons.md](weapons.md)). |
| +$7B, +$7C | Set by the ride armor. |
| +$7E | A bit field: bit 6 dash started by the button, bit 4 skip tile probes, bit 2 a block was broken overhead, bit 1 debris side. |
| +$86 | The ladder's X offset. |
| +$87 | Bit 7 knocked down, bit 6 charge sound on. |
| +$8B | A timer for the death, victory and scripted states. |
| +$6C, +$75, +$77, +$81, +$82, +$84 | Unknown. |

## Frame

`objects_update_all` calls `player_update` ($01:812E) once a frame with D = $0BA8. It:

1. Stores the floor slope class in +$65 and builds `PLAYER_SOLID_FLAGS` and the hit-immune byte +$8A.
2. Runs `player_water_surface_check`, `player_spawn_splash_bubbles` and `player_weapon_autofire`.
3. Clears the held high byte of the pad in sub-state $40, then ORs in `PLAYER_FORCED_PAD`.
4. Jumps on `PLAYER_STATE` through `jtbl_01819F`: state 0 is `player_init`, state 2 is `player_main`.
5. Clears `PLAYER_CONTACT_FLAGS`, runs the copy check, `player_weapon_switch` and `player_spawn_breath_bubbles`, queues the sprite tiles and copies `PLAYER_FACING` into the attributes.

`player_init` runs once:

- Sets state 2 and sub-state $22 (`player_state_warp_in`), or $44 (`player_state_ending`) when `wram_ending_flag` ($1F7F) is set.
- Places the player at the checkpoint (`checkpoint_place_object_long`).
- Sets the hitbox to $A552, the fall limit to $FA80, the shot limit to 3 and the sprite set.
- Starts animation $47 and spawns the armor part overlays (`player_spawn_armor_parts`).
- Holds a copy check: a random byte of `reset` is compared with its bank $40 mirror, and `wram_upgrade_flags` is cleared if they differ.

`player_main` (state 2):

- Goes to `player_enter_stage_clear` when `wram_stage_exit` is positive, the player is alive and not already in sub-state $1A.
- Makes the player blink while `PLAYER_HIT_RECOVERY_TIMER` runs and counts down `PLAYER_DASH_KICK_TIMER`.
- Runs `player_hadouken_input`, `player_charge_update`, `player_double_tap_dash`, `player_dash_button` and `player_low_health_check`.
- Jumps on `PLAYER_SUB_STATE` through `jtbl_0182A6`.

`player_collide_terrain` ($01:9D67) is the second player step that `objects_update_all` runs when $1F1C is $80. It calls `object_collide_terrain` with D = $0BA8 unless `PLAYER_TERRAIN_OFF` is set.

## Sub-states

The sub-state goes up in steps of 2. Each handler starts with a step 0 that sets the step to 2, picks the start speeds (`player_set_state_speed`, from a 6-byte record per sub-state at $06:B9B1: X speed, Y speed, gravity) and starts an animation.

| Value | Handler | What it is | Entered by |
| --- | --- | --- | --- |
| $00 | `player_state_stand` | Standing; shows the low health pose when `PLAYER_LOW_HEALTH_ANIM` is set. | `player_enter_stand` |
| $02 | `player_state_walk_start` | The first 5 frames of a walk. | the stand state |
| $04 | `player_state_walk` | Walking at $0178. | `player_enter_walk` |
| $06 | `player_state_jump` | Rising. `player_jump_step` is its main step. | `player_enter_jump` |
| $08 | `player_state_fall` | Falling, with the speed capped at `PLAYER_MAX_FALL_SPEED`. `player_fall_init` is its step 0 (it holds a copy check). | `player_enter_fall` |
| $0A | `player_state_land` | 4 frames of landing. | `player_enter_land` |
| $0C | `player_state_dead` | Holds every object list, blinks, then spawns rings of eight $1928 type $0E objects (`player_spawn_death_orbs`, parameters 0-7 plus scratch $00, at the player's position) and flashes the palette to white (`palette_brighten_step`); at the end it adds one to $1F0B. | `player_kill`, the damage code |
| $0E | `player_state_hurt` | Knocked back (less with the body upgrade, bit 2 of `wram_upgrade_flags`), then 60 frames of blinking. | `player_enter_hurt`, the damage code |
| $10 | `player_state_wall_kick` | 4 frames pushing off, then the kick. | `player_enter_wall_kick` |
| $12 | `player_state_wall_slide` | Sliding down a wall; 8 frames before it starts to slide. | `player_enter_wall_slide` |
| $14 | `player_state_dash` | A dash at $0375 for $20 frames with hitbox $BB38. | `player_enter_dash` |
| $16 | `player_state_caught` | Plays animation $45. Enemy shot type 7 sets it when it touches the player, and lets go with `player_set_sub_state_8`. | `player_set_sub_state_16` |
| $18 | `player_state_frozen` | Does nothing at all. | `player_freeze`, `player_enter_frozen` |
| $1A | `player_state_stage_clear` | Walks to the middle of the screen, plays song $21 in some cases ($1F26 set, not level 0, and a Sigma level or a boss intro shown), shows the victory pose, then beams up until it leaves the screen and sets `wram_stage_exit` to $FF. | `player_enter_stage_clear` |
| $1C | `player_state_hold` | Stands; advances the animation only on the ground. | `player_set_sub_state_1c` |
| $1E, $46 | `player_state_wait` | Falls to the floor and stands without control. $46 does not start falling again when the floor goes. | `player_set_sub_state_1e`, `player_set_sub_state_46` |
| $20 | `player_state_dash_end` | 8 frames after a dash, with the normal hitbox back. | `player_enter_dash_end` |
| $22 | `player_state_warp_in` | Falls at $F800 with animation $47, lands with $48, then stands. | `player_init` |
| $24 | `player_state_ladder_grab` | Snaps X to the ladder and goes to the sub-state in +$4E. | `player_enter_ladder_grab` |
| $26 | `player_state_ladder_top_exit` | Climbs off the top of a ladder. | `player_enter_ladder_top_exit` |
| $28 | `player_state_ladder_top_enter` | Climbs down onto a ladder from its top, then `player_enter_ladder`. | `player_enter_ladder_top_enter` |
| $2A | `player_state_ladder` | On a ladder: up and down move at $0178. | `player_enter_ladder` |
| $2C | `player_state_ride_armor` | Plays the animation in +$7B. | `ride_armor_main` |
| $2E | `player_state_stun_fall` | Falls with animation $44 (the hurt animation); on landing switches to the stun sprite set `data_05A886` (`player_set_stun_anims`). | `player_set_sub_state_2e` |
| $30 | `player_state_pose_2` | Starts animation 2 and stays. | `player_set_sub_state_30` |
| $32 | `player_state_scene_steps` | Starts animations 1, 1, 3 and 4 as the scene counter $1F3C reaches 1, 2, 3 and 5. | `player_set_sub_state_32` |
| $34 | `player_state_teleport_out` | Animation $49, then beams up as in $1A. | `player_set_sub_state_34` |
| $36 | `player_state_knockdown` | Thrown back with the hurt sound, bounces, and lies down for `PLAYER_KNOCKDOWN_TIMER` frames. | `player_set_sub_state_36` |
| $38 | `player_state_victory_pose` | The victory pose (sound $2D, `player_spawn_victory_effect`), then stands. | `player_set_sub_state_38` |
| $3A | `player_state_scripted_walk` | Lands, walks to 48 pixels from the left of the screen, faces right and stays. | `player_set_sub_state_3a` |
| $3C | `player_state_stun_pose` | The stun sprite set at once. | `player_set_sub_state_3c` |
| $3E | `player_state_health_refill` | Clears the enemy shots, spawns 8 $1928 type $40 objects (`player_spawn_ring_effect`), then adds 1 health every 2 frames up to `wram_max_health`. | `player_set_sub_state_3e` |
| $40 | `player_state_scripted_charge` | Holds the shot action for 200 frames through `PLAYER_FORCED_PAD`, then lets go. `player_update` clears the real pad in this sub-state. | `player_set_sub_state_40` |
| $42 | `player_state_hadouken` | Two animations; with the buster selected it plays sound $AF and spawns player shot type 4 (`player_spawn_hadouken_shot`). | `player_hadouken_input` |
| $44 | `player_state_ending` | Ignores the pad, walks left, opens text box $DF, then dashes left holding the shot action and fades the screen to white; then spawns $1928 type $44 (`player_spawn_ending_object`). | `player_init` with `wram_ending_flag` set |

The "entered by" names in bank $04 are in [objects.md](objects.md), "Shared helpers (bank $04)". Three of them:

- `player_set_sub_state_1c` ($04:9FCE) saves the sub-state to $0C15 and `PLAYER_SCRIPT_HOLD` and sets $1C (unless it is already $1C).
- `player_restore_sub_state_1c` ($04:9FE1) puts the saved sub-state back and clears `PLAYER_SCRIPT_HOLD`.
- `player_set_sub_state_46` ($04:9FF7) sets $46.

### Step routines

The steps each handler jumps to on `PLAYER_STEP`, in address order:

| Sub-state | Steps |
| --- | --- |
| stand | `player_stand_init` ($01:82F7), `player_stand_step` ($01:8320) |
| walk start | `player_walk_start_init` ($01:83A6), `player_walk_start_step` ($01:83BA) |
| walk | `player_walk_init` ($01:8411), `player_walk_step` ($01:842A) |
| jump | `player_jump_init` ($01:8491), `player_jump_delay_step` ($01:8519), `player_jump_step` |
| fall | `player_fall_init`, `player_fall_step` ($01:855C) |
| land | `player_land_init` ($01:8609), `player_land_step` ($01:8629) |
| hurt | `player_hurt_init` ($01:8664), `player_hurt_step` ($01:86A3) |
| wall kick | `player_wall_kick_init` ($01:8725), `player_wall_kick_hold` ($01:874F), `player_wall_kick_rise` ($01:879A), `player_wall_kick_delay_step` ($01:882E) |
| wall slide | `player_wall_slide_init` ($01:8847), `player_wall_slide_step` ($01:8874) |
| dash | `player_dash_init` ($01:8917), `player_dash_step` ($01:894D) |
| warp in | `player_warp_in_start` ($01:8A05), `player_warp_in_fall` ($01:8A25), `player_warp_in_land` ($01:8A43) |
| dead | `player_dead_init` ($01:8A5C), `player_dead_flash_wait` ($01:8A92), `player_dead_fade_and_orbs` ($01:8B0C), `player_dead_step_done` ($01:8B3A) |
| wait | `player_wait_init` ($01:8B62), `player_wait_fall` ($01:8B86), `player_wait_stand` ($01:8B9E) |
| stage clear | `player_stage_clear_init` ($01:8BC6), `player_stage_clear_land_wait` ($01:8C2F), `player_stage_clear_center_x` ($01:8C3F), `player_stage_clear_play_fanfare` ($01:8C95), `player_stage_clear_fanfare_wait` ($01:8CB4), `player_stage_clear_pose_end` ($01:8CDB), `player_stage_clear_beam_start` ($01:8CFB), `player_stage_clear_beam_up` ($01:8D21) |
| stun fall | `player_stun_fall_init` ($01:8E9B), `player_stun_fall_land` ($01:8EC9), `player_stun_fall_done` ($01:8F32) |
| health refill | `player_health_refill_init` ($01:8F65), `player_health_refill_wait` ($01:8F82), `player_health_refill_tick` ($01:8F97), `player_health_refill_done` ($01:8FBD) |
| scripted charge | `player_scripted_charge_init` ($01:8FC9), `player_scripted_charge_wait` ($01:8FE8), `player_scripted_charge_end` ($01:8FFC) |
| hadouken | `player_hadouken_start` ($01:9022), `player_hadouken_fire` ($01:902F), `player_hadouken_finish` ($01:904F) |
| ending | `player_ending_init` ($01:906C), `player_ending_start_dash` ($01:909D), `player_ending_dash_to_center` ($01:90E8), `player_ending_fade_white` ($01:9135), `player_ending_white_flash` ($01:9155), `player_ending_done` ($01:9185) |
| scene steps | `player_scene_wait_step` ($01:9195), `player_scene_wait_step_2` ($01:91A5), `player_scene_wait_step_3` ($01:91BB), `player_scene_wait_step_5` ($01:91D1), `player_scene_anim_step` ($01:91E2) |
| teleport out | `player_teleport_out_start` ($01:91F2), `player_teleport_out_launch` ($01:91FD), `player_teleport_out_rise` ($01:9237) |
| knockdown | `player_knockdown_init` ($01:9258), `player_knockdown_fall` ($01:927B), `player_knockdown_bounce` ($01:92A7), `player_knockdown_recover` ($01:92C8), `player_knockdown_wait_anim` ($01:92D8) |
| scripted walk | `player_scripted_walk_init` ($01:9327), `player_scripted_walk_land_wait` ($01:9343), `player_scripted_walk_start_move` ($01:9353), `player_scripted_walk_step` ($01:9381), `player_scripted_walk_done` ($01:93B1) |

Input reader steps outside the handlers: `player_double_tap_wait_first` ($01:9731) and `player_double_tap_check_second` ($01:9742) for `player_double_tap_dash`; `player_hadouken_wait_down` ($01:A06F), `player_hadouken_wait_diag` ($01:A080), `player_hadouken_wait_forward` ($01:A0A3) and `player_hadouken_wait_fire` ($01:A0C6) for `player_hadouken_input`.

### Ways in

Each `player_enter_*` routine sets 8-bit A and X, writes the sub-state and clears `PLAYER_STEP`. Several also clear `PLAYER_DASH_MOMENTUM` and `PLAYER_FLOOR_SNAP_OFF`. They live in `asm/player/enter.asm`.

| Routine | Sub-state | Also |
| --- | --- | --- |
| `player_enter_stand` | $00 | |
| `player_enter_walk` | $04 | |
| `player_enter_jump` | $06 | Sets `PLAYER_FLOOR_SNAP_OFF`. From a walk the jump speed depends on the slope speed (X speed $01C8 gives Y speed $0621, $0198 gives $05C9); with `PLAYER_DASH_MOMENTUM` set the run speed becomes $0375. |
| `player_enter_fall` | $08 | Sets `PLAYER_FLOOR_SNAP_OFF`. |
| `player_enter_land` | $0A | Clears `wram_checkpoint` when the copy check counter is negative. |
| `player_enter_hurt` | $0E | |
| `player_enter_wall_kick` | $10 | Y = the wall side ($40 right); the kick goes the other way. |
| `player_enter_wall_slide` | $12 | Takes one health away when the copy check counter is negative. |
| `player_enter_dash` | $14 | |
| `player_enter_frozen` | $18 | |
| `player_kill` | $0C | Sets the health to 0 (with bit 7). |
| `player_enter_stage_clear` | $1A | |
| `player_enter_ladder_grab` | $24 | |
| `player_enter_ladder_top_exit` | $26 | |
| `player_enter_ladder_top_enter` | $28 | |
| `player_enter_ladder` | $2A | |
| `player_enter_dash_end` | $20 | |

### Diagram

The moves the pad can make (the scripted states are entered and left by other objects):

```mermaid
stateDiagram-v2
    warp_in --> stand
    stand --> walk_start: left/right
    walk_start --> walk: 5 frames
    walk_start --> jump: jump
    walk_start --> fall: no floor
    walk_start --> stand: release
    stand --> walk: left/right (direct)
    land --> jump: jump
    land --> walk: left/right
    fall --> jump: jump
    stand --> jump: jump
    walk --> jump: jump
    walk --> stand: release
    stand --> fall: no floor
    walk --> fall: no floor
    jump --> fall: release or top
    fall --> land: floor
    land --> stand: 4 frames
    fall --> wall_slide: toward wall
    wall_slide --> wall_kick: jump
    fall --> wall_kick: jump at wall
    wall_kick --> jump: jump held
    wall_kick --> fall
    wall_slide --> fall: release
    wall_slide --> stand: floor
    stand --> dash: dash
    walk --> dash: dash
    dash --> dash_end: release or wall or timer
    dash --> jump: jump
    dash_end --> stand
    stand --> ladder_grab: up at ladder
    jump --> ladder_grab: up at ladder
    ladder_grab --> ladder
    stand --> ladder_top_enter: down on ladder top
    ladder_top_enter --> ladder
    ladder --> ladder_top_exit: up at top
    ladder_top_exit --> stand
    ladder --> fall: jump or off ladder
    stand --> hadouken: secret input
    hadouken --> stand
    hurt --> stand
    hurt --> fall
    hurt --> wall_slide
    dash --> fall: no floor
    dash_end --> jump: jump
    dash_end --> walk: left/right
    ladder --> stand: floor
```

Any state can go to `hurt` or `dead` through the damage code. A wall of tile $3E or $3F touched during a jump, fall, wall kick or wall slide goes to `hurt` (tile $3E, without changing the health) or `dead` (tile $3F) unless the player is hit-immune (+$8A).

## Walls, ladders and blocks

- `player_test_wall_near` (bank $04) finds a wall within 8 pixels for a wall kick; a solid object (bit 7 of `PLAYER_CONTACT_FLAGS`) counts too. `player_probe_slide_wall` probes the side of the hitbox for the wall slide.
- `player_find_ladder` probes three points at the player for ladder tile $12 and keeps the X offset of the hit in +$86. Tile $13 under the feet is the top of a ladder; tile $3B under a climbing player is the bottom.
- `player_head_break_blocks`: with the helmet (bit 0 of `wram_upgrade_flags`) a ceiling hit breaks tile $3C blocks 8 pixels to each side above the head (`player_break_ceiling_block`: block map write, redraw, sound $23, `player_spawn_block_debris_above`), and the jump bumps with a vertical camera shake.
- `player_break_wall_block`: with bit 3 of `wram_upgrade_flags` set, a wall kick off a tile $3C wall (from the wall slide) or off a wall that `player_test_wall_near` returns with V set (from a jump or fall) breaks the block at the probe point and spawns `player_spawn_block_debris_side`. Both debris routines spawn five $1928 type $2B objects.

## Dash

- `player_dash_button`: with the leg upgrade (bit 3 of `wram_upgrade_flags`) and no stage exit, pressing the dash action starts a dash (`player_enter_dash`) when `player_test_dash_allowed` says the player stands, walks or lands with no wall in front. In sub-states $02, $08, $10 and $12 next to a wall it starts `PLAYER_DASH_KICK_TIMER` instead.
- `player_double_tap_dash`: a double tap of left or right within $0C frames, with the leg upgrade and no stage exit. In sub-states $02 and $08 next to a wall (a solid object, or `player_test_wall_near`) it starts `PLAYER_DASH_KICK_TIMER`; otherwise it starts a dash when `player_test_dash_allowed` allows it. Unlike `player_dash_button` it does not start the kick timer in $10 or $12.
- `player_test_dash_held` tells the dash state whether to keep going: for a double tap dash, the direction is still held; for a button dash, the dash action is held and the opposite direction is not.

## Hadouken

`player_hadouken_input` reads down, down-forward, forward (each within $14 frames of the last), then a press or a release of the shot action. `player_test_hadouken_allowed` then needs all of:

- `PLAYER_HADOUKEN_COUNT` and `PLAYER_CHARGE_SHOT_COUNT` at 0.
- The buster selected.
- The health at exactly $20.
- Bit 7 of `wram_capsule_visit_count`.
- The player standing, walking or landing.

Then the sub-state becomes $42.

## Helpers

| Routine | What it does |
| --- | --- |
| `player_face_dpad` | Left held: facing 0; right held: facing $40. Returns non-zero if either is held. |
| `player_flip_facing` | Turns `PLAYER_FACING` round. |
| `player_steer_x` | If left or right is held, faces that way and sets the X speed to ± `PLAYER_RUN_SPEED`. |
| `player_set_state_speed` | X speed, Y speed and gravity for the current sub-state from $06:B9B1 (the X speed takes the facing's sign). Also a code-byte copy check. |
| `player_set_slope_speed` | The walking X speed for the floor slope class from $06:BA65. |
| `player_apply_push_x` | Adds `PLAYER_PUSH_X_SPEED` to the X position. |
| `player_probe_tile` | `object_probe_tile_long` unless bit 4 of +$7E is set (then 0). |
| `player_set_normal_anims` | Animation set 0, or $18 with the helmet; resets the three armor part overlays to animation $5D. |
| `player_set_stun_anims` | The same with $66 / $A4 and $A5, for the stun sprite set. |
| `player_set_normal_hitbox` | Hitbox $A552. |
| `player_anim_step` | Counts the shooting pose down; when it ends, starts the plain animation in A. Otherwise advances the animation. |
| `player_anim_step_keep_frame` | The same, but switching to the plain animation keeps the current frame and timer. |
| `player_low_health_check` | Sets `PLAYER_LOW_HEALTH_ANIM`. |
| `player_spawn_armor_parts` | Starts a $0C38-list overlay for each of the arm, body and leg upgrades (bits 1-3 of `wram_upgrade_flags`); the helmet is part of animation set $18. The overlay is `armor_part_overlay_update`, which copies the player's position, frame and attributes each frame. |

## Effects

These are in `asm/player/effects.asm`:

| Routine | What it spawns |
| --- | --- |
| `player_spawn_victory_effect` | VRAM list $16 and a $1928 type $10 object with parameter $2D. |
| `player_water_surface_check` | When the tile 8 pixels below is $0E (the water surface) and the player just reached it, a $1928 type $0C splash and sound $2E; going down it also starts +$74 for `player_spawn_splash_bubbles`. |
| `player_spawn_splash_bubbles` | Three $1928 type $0C bubbles every 4 frames while +$74 runs. |
| `player_spawn_breath_bubbles` | Under water, one $1928 type $0C bubble at the mouth every 60 frames. |
| `player_spawn_slide_dust` | Wall slide dust, $1928 type $10 parameter $0D, every 4 frames (not under water). |
| `player_spawn_dash_dust` | Dash dust, $1928 type $31, up to 6 per dash (not under water, and not on tile $11, `player_test_tile_11_below`). |
| `player_spawn_state_overlay` | A $1928 type $0B overlay that follows the player and deletes itself when the sub-state no longer matches its parameter's entry in $06:DC64 (parameter 0 in the hurt state, 1 in the dash). |
| `palette_brighten_step` | Moves every colour of `wram_palette_buffer` one step toward white; the dead state uses it. |

Outside that file:

| Routine | What it spawns |
| --- | --- |
| `player_spawn_kick_spark` | The wall kick spark, $1928 type $10 parameter $0E. |
| `player_spawn_death_effect` | $1928 type $10 parameter $11. |
| `player_spawn_level_8_idle_effect` | In level 8, a $1928 type $31 parameter 7 object at the mouth while standing. |
| `player_spawn_ring_effect` | The 8 $1928 type $40 objects of the health refill. |

## Where the names appear

`PLAYER_*` names are printed in bank $01, in the bank $04 routines that run with D = $0BA8, and in bank $00 in `checkpoint_place_object_long`, which bank $01, `stage_start` and `stage_clear_scene_scroll_in` call with D = $0BA8.

The title screen reuses $0BA8 and $0E68 as its two sliding layers ([game_modes.md](game_modes.md), `title_layer_update`). It reaches them with D set at run time, so no `PLAYER_*` name is printed there.
