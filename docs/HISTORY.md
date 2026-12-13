# History

## 2026-12-12: First trace

Command: `python -m tools.trace`, with empty `config/hints.yaml`. Entries: the NMI ($00:FFEA), IRQ ($00:FFEE), RESET ($00:FFFC), COP ($00:FFE4) and BRK ($00:FFE6) vectors, bank $00, 8-bit M and X.

```
instructions: 228
code bytes: 477
labels: 29
stops indirect: 2
conflicts: 0
```

Notes:
- No vector was skipped. NMI, IRQ, COP and BRK point at $FFA4, $FFA8 and $FFAC, which are `JML` stubs into bank $80 ($80:8168, $80:84A1, $80:8097). Nothing points into WRAM.
- Both stops are `JMP (abs,X)` jump tables, at $83E8 and $84B8. They need entries in `config/hints.yaml` before the trace goes deeper.

2026-12-12: automatic inline jump tables found $00:83E8 (3 entries) and $00:84B8 (4 entries); code bytes 477 to 1318, indirect stops 2 to 0, conflicts 0 to 2 (at $00:BA0A and $00:BA51).
2026-12-12: Task 5 research wave 1 (boot, NMI, IRQ, task scheduler): 1 returns, 3 jump_tables, 7 entries, 6 code_pointers, 44 routine names, 46 RAM names; code bytes 1318 to 18842, stops 0 to 30 (all indirect game-logic dispatches), conflicts 2 to 38 (all benign: the differing widths meet at instructions that do not depend on them).
2026-12-12: Task 6 research wave 2 (game modes, first scheduler tasks): 16 jump_tables and 7 returns added, 54 routine names, 4 RAM names; code bytes 18842 to 38050, stops 30 to 19 (all indirect), conflicts 38 to 82 (all join instructions of the same length; no instruction changes size). See docs/systems/game_modes.md.
2026-12-13: Task 5 research wave 3 (object engine): 10 jump_tables (all object-type dispatch tables at $00:D2CD-$00:D544), 6 returns and 1 entries added, 42 routine names, 13 RAM names; code bytes 38050 to 96650, indirect stops 19 to 210 (plus the plp_unknown at $00:80F4; 196 are handler state jumps), conflicts 82 to 271 (one, $01:CAE2, joins a JSL whose callee has a returns hint; no other instruction changes size), raw jumps 0 and raw table words 0. See docs/systems/objects.md.
