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

The music test number runs 0-$20 and plays song number + $10; the sound test runs 0-$A2. Both live next to the button configuration, so they keep their values across the attract loop. `wram_demo_index` ($7E:FFC7, which demo plays next, `game_modes.md`) is in the same block.

## Password entry (`password_entry_screen`, $EE85)

| Routine | Address | What it does |
| --- | --- | --- |
| `password_entry_setup` | $EEC6 | State 0: clears object RAM, plays song $28, loads graphics lists $48, $4A, $4C and $56 and palettes $F8 and $EC, prints text $35, and copies the last password from $7E:FFCB-$7E:FFD6 to +$18 ... +$23 (12 digits). |
| `password_entry_close` | $EFA4 | Queues command $F6 with parameter 4 (a sound fade), fades out, asks NMI to clear the three BG tilemaps and clears object RAM. |
| `password_unpack_digit` | $F2CA | One step of unpacking: finds the next used bit position in `data_06BD24` (12 bytes per digit row, picked by Y and $32) and, if the top bit of $30 is set, ORs it into digit Y at +$24. |
| `password_parity_check` | $F30E | Counts the set bits of $30 and returns (count XOR $31) AND 1, so 0 when the parity bit in $31 matches. |

The password is 12 digits. Each digit holds 3 bits, and `data_06BD24` says which bit positions they take; the decoder checks a parity bit per byte and a checksum nibble before it accepts the password.

## Password display (`password_display_screen`, $EFBE)

| Routine | Address | What it does |
| --- | --- | --- |
| `password_display_setup` | $EFF8 | State 0: clears object RAM, sets the cursor bytes +$04/+$07 to 3, calls $F090 (not studied; it probably builds the password from the current progress). |
| `password_display_close` | $F071 | The same close as `password_entry_close`, then clears +$00 and +$01 to end the loop. |

`play_game_over` and `stage_clear` show it.
