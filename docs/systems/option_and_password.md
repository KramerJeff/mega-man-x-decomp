# Option mode and password screens

Both run from the title menu (`game_modes.md`). Each has its own loop that points D at $1E48 and jumps on +$01; +$00 non-zero keeps the loop going. The code is in `engine/option_mode.asm` ($EA07-$EE84) and `engine/password.asm` ($EE85-$F31F).

## Option mode (`option_mode_screen`, $EA07)

The screen shows the six button assignments, a music test and a sound test. All drawing goes through the inline VRAM queue into the BG3 tilemap ($0800).

| Routine | Address | What it does |
| --- | --- | --- |
| `option_draw_button_config` | $ECE5 | Draws all six entries of `wram_button_config` on rows $0953, $0973 ... $09F3. |
| `option_draw_button_label` | $ED46 | Draws one entry: finds the highest set bit of the mask and writes that button's six-tile label from `data_06BCE5` (six bytes per button, attribute $20). |
| `option_draw_music_test` | $EDAF | Draws `wram_music_test` ($7E:FFC8) as two hex digits (tiles from `data_06EE10`) at $0AD3. |
| `option_draw_sound_test` | $EDF1 | Draws `wram_sound_test` ($7E:FFC9) the same way at $0AF3. |
| `option_mode_repeat_up_down` / `option_mode_repeat_idle` | $EE33 / $EE3F | Two-state auto-repeat helper in `$7E:FF84`/`$7E:FF85` for holding up or down to step `$7E:FF80`. |

The music test number runs 0-$20 and plays song number + $10; the sound test runs 0-$A2. Both live next to the button configuration, so they keep their values across the attract loop. `wram_demo_index` ($7E:FFC7, which demo plays next, `game_modes.md`) is in the same block.

## Password entry (`password_entry_screen`, $EE85)

| Routine | Address | What it does |
| --- | --- | --- |
| `password_entry_setup` | $EEC6 | State 0: clears object RAM, plays song $28, loads graphics lists $48, $4A, $4C and $56 and palettes $F8 and $EC, prints text $35, and copies the last password from $7E:FFCB-$7E:FFD6 to +$18 ... +$23 (12 digits). |
| `password_entry_fade_in` | $EF26 | State 2: calls `fade_in` and advances to state 4. |
| `password_entry_close` | $EFA4 | Queues command $F6 with parameter 4 (a sound fade), fades out, asks NMI to clear the three BG tilemaps and clears object RAM. |
| `password_encode` | $F090 | Packs `wram_upgrade_flags`, `wram_heart_tank_flags`, beaten bosses from `wram_weapon_energy+1`, `wram_capsule_visit_count` bit 7, `wram_intro_stage_done`, 3 parity bits and a 4-bit XOR checksum, masks bytes 0-2, and encodes 12 digits into +$0C..+$17 and `$7E:FFCB-$7E:FFD6`. |
| `password_decode` | $F18C | Unpacks the 12 digits via `password_unpack_digit`, unmasks, verifies intro flag, 4-bit XOR checksum and 3 parity bits via `password_parity_check`, and on success writes progress RAM (on failure plays sound $74). |
| `password_digits_to_codes` | $F2E9 | Maps the 12 displayed digits in +$18..+$23 back through `data_06BD6F` to 3-bit codes 0-7 in +$0C..+$17. |
| `password_unpack_digit` | $F2CA | One step of unpacking: finds the next used bit position in `data_06BD24` (12 bytes per digit row, picked by Y and $32) and, if the top bit of $30 is set, ORs it into digit Y at +$24. |
| `password_parity_check` | $F30E | Counts the set bits of $30 and returns (count XOR $31) AND 1, so 0 when the parity bit in $31 matches. |

The password is 12 digits. Each digit holds 3 bits, and `data_06BD24` says which bit positions they take; the decoder checks a parity bit per byte and a checksum nibble before it accepts the password.

## Password display (`password_display_screen`, $EFBE)

| Routine | Address | What it does |
| --- | --- | --- |
| `password_display_setup` | $EFF8 | State 0: clears object RAM, sets the cursor bytes +$04/+$07 to 3, calls `password_encode` ($F090) to build the 12 digits from current progress, plays song $28 and loads graphics/palettes. |
| `password_display_fade_in` | $F04D | State 2: fades in and advances to state 4. |
| `password_display_wait_button` | $F05E | State 4: waits for Start/A/B/X/Y press to advance to state 6. |
| `password_display_close` | $F071 | The same close as `password_entry_close`, then clears +$00 and +$01 to end the loop. |

`play_game_over` and `stage_clear` show it.

## Password screen objects (bank $07)

Both screens draw their digits and cursor as objects, with code at the start of bank $07 (`asm/objects/password.asm`, named in wave 18). The entry and display loops call these each frame.

| Routine | Address | What it does |
| --- | --- | --- |
| `password_digits_update_all` | $07:8000 | Runs `password_digit_update` with D at each 32-byte slot from $1928 up to $1AA8 (12 digits). |
| `password_digit_update` | $07:801C | First call: sets the slot up, its digit number in +$0B (slot - $1928) / 32, and its X and Y from `data_06BD60` (by digit AND 3) and `data_06BD64` (by digit / 4). Every call: looks up the digit's value in `$1E54` + digit, picks an animation from `data_06BD6F` and attributes from `data_06BD67`, and draws it. |
| `password_cursor_update` | $07:807E | With D = $0E68: the cursor object. Reads the row in `$1E4F` and the column in `$1E4C`; rows 0-2 use animation 9 and the digit grid positions, row 3 and up animation 8 and a lower position. |
| `password_cursor_move` | $07:8118 | Moves the cursor bytes +$07 (up and down) and +$04 (left and right) by one from the newly pressed d-pad bits of `wram_pad1_pressed_hi`. Called only by the entry screen. |
| `password_items_update_all` | $07:813B | Runs `password_item_update` for the 12 48-byte slots from $1628 (Y = 11 down to 0). |
| `password_item_update` | $07:815C | An animated object at each digit position: state 0 places it and gives it a random flip; state 2 waits until the cursor is on it (or a rare random moment) and starts animation 1; the later states play animations 2 and 3 while the cursor stays and animation 0 when it leaves. |
| `password_item_test_cursor` | $07:822B | Z set when the cursor cell (`$1E4F` × 4 + `$1E4C`) is this object's number in +$0B. |
