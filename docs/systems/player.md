# Player object

The player is the object at $0BA8 (`objects.md`, "Slot lists"). It has the common slot layout, so `config/structs.yaml` gives it a `player` struct with base $0BA8: a direct page operand is printed as `PLAYER_<field>` wherever the tracker knows D = $0BA8 (mostly bank $01, where `player_update` runs). Absolute addresses such as $0BCF keep their `wram_player_*` RAM names.

## Fields

The common fields (+$00 active, +$01 state, +$02 sub-state, +$04/+$05 X, +$07/+$08 Y, +$0E screen flags, +$11 attributes, +$12 sprite list, +$16 animation, +$17 frame, +$1A/+$1C speeds, +$1E gravity, +$20 hitbox, +$22/+$24 last position) mean what `objects.md` says: the player is moved by the same speed helpers, drawn by `oam_draw_player` (`oam.md`) only when +$0E is set, and its +$22/+$24 are read by the camera.

Fields only the player has:

| Field | Offset | Address | Use |
| --- | --- | --- | --- |
| `PLAYER_HEALTH` | +$27 | $0BCF | Health. Bits 0-6 are the value: `stage_play_frame` goes to `stage_player_dead` when it is 0, `stage_check_pause` will not pause at 0, and `pause_draw_health_bar` draws it against `wram_max_health`. Also `wram_player_health`. |
| `PLAYER_WEAPON` | +$33 | $0BDB | Selected weapon × 2. The pause menu cursor starts at this value / 2 (`pause_menu.md`). Also `wram_selected_weapon`. |
| `PLAYER_PAD` | +$36 | $0BDE | Three words: held, held last frame, newly pressed, built by `player_pad_update` through the button configuration (`input.md`). Also `wram_player_pad_data`. |

Wave 15 (Phase 3b) gave the player struct the animation, tile base and terrain fields that `objects.md` lists for `obj`, plus `PLAYER_CONTACT_FLAGS` (+$2C, $0BD4, set by objects the player touches, `collision.md`). The sub-state byte is `wram_player_sub_state` ($0BAA); `player_take_damage` subtracts `wram_player_hit_damage` ($0BCE) from the health.

Other player bytes already in `symbols/ram.txt` (`wram_player_blink_timer`, `wram_dash_timer` and others) stay RAM names; they are not struct fields until a note explains them.

## Where the names appear

After Phase 3a the `PLAYER_*` names appear 288 times in bank $01, 11 in bank $04 and 2 in bank $00 (in `checkpoint_place_object_long`, which bank $01, `stage_start` and `stage_clear_scene_scroll_in` call with D = $0BA8).

The title screen reuses $0BA8 and $0E68 as its two sliding layers (`game_modes.md`, `title_layer_update`), but it reaches them with D set at run time, so no `PLAYER_*` name is printed there.
