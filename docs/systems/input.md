# Player input

How the joypad state becomes the player's action bits, and how a demo replaces it. NMI reads the joypads into `wram_pad1_*` and `wram_pad2_*` ([boot_and_interrupts.md](boot_and_interrupts.md)). Game logic does not read those directly while a stage runs; it reads the player's own pad copy at +$36 of the player object (`PLAYER_PAD`, `wram_player_pad_data` $0BDE), built through the button configuration. The code is in `engine/input.asm` ($00:E543-$00:E5F6) and `engine/demo_input.asm` ($00:E2BC-$00:E542).

## Player pad

`PLAYER_PAD` is three 16-bit words: held (+$36), held last frame (+$38) and newly pressed (+$3A).

`player_pad_update` ($E543) copies held to last frame, builds the new held word and sets pressed = held AND NOT last frame. The low four bits of the high byte are the d-pad (low four bits of `wram_pad1_held_hi`). The six game actions, made by `player_pad_map_buttons` ($E580), sit in bits 4, 5 and 7 of the low byte and bits 4, 6 and 7 of the high byte.

`player_pad_map_buttons` works on a byte that `player_pad_update` builds in $02 from `wram_pad1_held` and `wram_pad1_held_hi`: the eight buttons that are not the d-pad, B, Y, A, X, L, R, Select and Start in bits 7 to 0; then for each of the six entries of `wram_button_config` ($7E:FFC0-$7E:FFC5) sets one action bit if all the buttons in that entry's mask are held. An entry of 0 never matches. Entries 2, 3 and 4 become bits 7, 5 and 4 of the low byte; entries 1, 0 and 5 become bits 7, 6 and 4 of the high byte (the `ROR`/`LSR`/`ROR` order leaves bit 6 of the low byte and bit 5 of the high byte clear). `stage_check_pause` tests bit 4 of the pressed high byte, so entry 5 is the pause action. The option mode screen edits the entries ([option_and_password.md](option_and_password.md)).

`player_pad_action_held` ($E9CF) returns non-zero if any action bit of either byte is held (bits 4-7 of the two bytes ORed). `text_box_task` uses it to wait for a button.

`stage_play_frame` and `stage_clear_scene_play` call `player_pad_update`.

## Demo input

`demo_pad_update` ($E2BC) is the demo's version: it keeps the same held / last frame / pressed layout but takes the held word from the recorded demo data that `title_screen_wait_for_demo` copied to $7F:8406 and on, instead of the pad. `demo_play` calls it. Its two states `demo_pad_state_init` ($E3C1) and `demo_pad_state_play` ($E438) start and step the playback; `demo_pad_state_init` copies the demo's start state, including the level, the checkpoint and the frame counter, from $7F:840A-$7F:840C, and calls `demo_load_progress` ($E4FF), which copies the sub tanks, maximum health, upgrades, heart tanks and weapon energies the demo was recorded with from $7F:8410 onward.

`wram_demo_state` ($7F:8400) is the playback state; `demo_play` ends the demo when it reads 4 ([game_modes.md](game_modes.md)). `demo_pad_clear` ($E4AF) zeroes `wram_player_pad_data` (held, last frame and pressed).

## RAM

| Name | Address | Use |
| --- | --- | --- |
| `wram_button_config` | $7E:FFC0 | Six button masks, one per action |
| `wram_demo_state` | $7F:8400 | Demo playback state |
| `wram_player_pad_data` | $0BDE | `PLAYER_PAD` (see [player.md](player.md)) |
