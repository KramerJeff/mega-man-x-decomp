# Sprite builder (OAM)

Once a frame `oam_build` ($D56F) turns every visible object into hardware sprites in `wram_oam_buffer` ($0700, 512 bytes of 4-byte entries plus the 32-byte high table at $0900). NMI copies the buffer to OAM. The code is in bank $00, `engine/oam.asm` ($D56F-$DB3E).

## RAM

| Name | Address | Use |
| --- | --- | --- |
| `wram_oam_used_prev` | $E3 | OAM entries used last frame |
| `wram_oam_next` | $E4 | next free OAM entry |
| `wram_oam_hi_index` | $E5 | next high-table byte |
| `wram_oam_hi_bits` | $E6 | high-table bits gathered for the current byte |
| `wram_sprite_list_counts` | $E7 | six list counts |
| `wram_oam_buffer` | $0700 | the OAM copy: 512 bytes of entries, then the high table at $0900 |
| `wram_sprite_lists` | $0920 | six lists of 32 object addresses ($180 bytes) |
| `wram_sprite_state_save` | $7F:B400 | copy of $E3-$EC and the lists |

## Sprite lists

`object_update_visibility` ($02:80B4) puts every object that is on screen into one of six sprite lists, picked by the object's +$12 (`OBJ_SPRITE_LIST`): values 0, 2, 4, 6 and 8 go to lists 1-5, and any value with bit 7 set goes to list 0. Each list holds up to 32 object addresses.

| List | Address | Count |
| --- | --- | --- |
| 0 | $0920 | `wram_sprite_list_counts`+0 ($E7) |
| 1 | $0960 | $E8 |
| 2 | $09A0 | $E9 |
| 3 | $09E0 | $EA |
| 4 | $0A20 | $EB |
| 5 | $0A60 | $EC |

## `oam_build` ($D56F)

1. Runs the three HUD bar builders (table below).
2. Sets the data bank to $8D (the metasprite lists, [sprite_banks.md](sprite_banks.md)).
3. `oam_draw_lists_front` ($D5DF) draws lists 0, 1 and 2.
4. `oam_draw_obj_list_0c38` ($D66B) draws the three $0C38-list objects that are active and on screen, then `oam_draw_player` ($D69C) draws the player at $0BA8 if its +$0E is set.
5. `oam_draw_lists_back` ($D625) draws lists 3, 4 and 5.
6. Flushes the last partial high-table byte, then hides (Y = $E0) every entry that was used last frame but not this frame: `wram_oam_used_prev` ($E3) against `wram_oam_next` ($E4).
7. Stores the new count in $E3 and, with 16-bit stores, clears $E4, `wram_oam_hi_index` ($E5), `wram_oam_hi_bits` ($E6) and the six list counts.

Lower OAM entries are drawn in front, so list 0 is the frontmost and list 5 the backmost; the player sits between lists 2 and 3.

HUD bar builders:

| Routine | State byte | States |
| --- | --- | --- |
| `hud_health_bar_update` ($D7CE) | $1F11 | `hud_health_bar_init` $D7E0, `hud_health_bar_draw` $D82C, `hud_health_bar_hide` $D8D9, `hud_health_bar_hidden` $D8EC |
| `hud_weapon_bar_update` ($D8F5) | $1F12 | `hud_weapon_bar_init` $D907, `hud_weapon_bar_draw` $D94A, `hud_weapon_bar_hide` $D9FA, `hud_weapon_bar_hidden` $D9F9 |
| `hud_boss_bar_update` ($DA0E) | $1F10, when $1F0E is nonzero | `hud_boss_bar_init` $DA2F, `hud_boss_bar_draw` $DA74, `hud_boss_bar_clear` $DB13, `hud_boss_bar_hide` $DB2B, `hud_boss_bar_hidden` $DA0D |

## `oam_draw_object` ($D6A7)

Entered with X = the object address. It reads:

| Field | Use |
| --- | --- |
| +$11 | Bit 6 flips horizontally; the low six bits are palette and priority bits merged into each piece. |
| +$16 | Index into `metasprite_table`. |
| +$17 | Frame (bit 7 ignored). |
| +$18 | Added to every piece's tile number. |
| +$19 | A signed Y offset, sign-extended and added to Y. |
| position | Compared against `wram_obj_camera_x`/`_y`. |

For each piece of the frame it calls `oam_piece_position` ($D76A), which works out the screen X and Y (mirrored when flipped, 8 or 16 pixels wide by bit 5 of the piece's attribute byte) and returns carry set when the piece is off screen. On screen pieces get a tile, attributes and two high-table bits. Every fourth piece flushes a byte to the high table, indexed by `wram_oam_hi_index` ($E5). When the high table is full the build stops.

## Saving the sprite state

`sprite_state_save` ($9EAD) copies the 10 bytes $E3-$EC and the six lists to `wram_sprite_state_save` ($7F:B400). `sprite_state_restore` ($9ECC) copies them back. `stage_check_pause` saves before the pause menu takes over the screen ([pause_menu.md](pause_menu.md)).
