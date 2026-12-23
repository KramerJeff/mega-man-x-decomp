# Animation

Two routines run the sprite animation scripts of every object. They are in bank $04, `asm/objects/animation.asm` ($04:8EEA-$04:8F51). The script format is in [sprite_banks.md](sprite_banks.md); this note covers the slot fields and the routines.

## Slot fields

| Field | Offset | Use |
| --- | --- | --- |
| `OBJ_ANIM_FLAGS` | +$0F | The +1 byte of the current step. Bit 7 set means a 16-bit jump offset follows the step. |
| `OBJ_ANIM_TIMER` | +$13 | Frames left on the current step. |
| `OBJ_ANIM_STEP` | +$14 | 16-bit pointer to the current step in bank $AF. |
| `OBJ_ANIM` | +$16 | Animation number, the index into `sprite_anim_table` ($2F:A000). |
| `OBJ_FRAME` | +$17 | Frame number with bit 7 set; `object_queue_sprite_tiles` and the OAM code draw it. |

The `player` struct has the same fields as `PLAYER_ANIM_FLAGS`, `PLAYER_ANIM_TIMER` and `PLAYER_ANIM_STEP`.

## Routines

| Routine | Address | What it does |
| --- | --- | --- |
| `object_anim_advance` | $04:8EEA | Counts +$13 down. At 0 it sets DB to the fixed bank $AF and moves +$14 on by 3 bytes; if bit 7 of +$0F was set it then adds the signed word at the new +$14 (a jump back to loop). Then it loads the step. |
| `object_anim_start` | $04:8F07 | A holds a script number within the animation. Looks up +$16 in `sprite_anim_table`, sets DB to the table entry's bank (always $AF), finds the script through the structure's offset table, and loads the first step. |

Loading a step (shared tail at $04:8F38): byte 0 to +$13, byte 1 to +$0F, byte 2 to +$17 with bit 7 set.

## Hints

Both routines run with D = the object slot, and `config/hints.yaml` forces D = `obj` at both entries. 1,014 and 792 call sites reach them. Most come from type handlers that already have D = `obj`; the rest pass the player ($0BA8) or a numeric slot start ($0E18, $0E68 and others). Every caller is object code that points D at a slot of the common layout, so the fields mean the same. See [objects.md](objects.md), "Helper hints".
