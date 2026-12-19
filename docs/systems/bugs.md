# Original Game Bugs

Original Mega Man X (USA) Rev 1 bugs preserved in the behavioural C port because the disassembly shows them:

- **`player_shot_16_state_active` (`$03:A2B9`, `asm/weapons/shots_bank_03.asm`)**: When a child Charged Boomerang Cutter (`OBJ_PARAM != 0`) scans the player-shot table (`$1228`..`$1427`) to check whether the primary (`OBJ_PARAM == 0`) boomerang is still active so it can take over tile-queueing ownership, the inner loop checks `lda.b OBJ_PARAM` (its own direct-page `OBJ_PARAM`, which is guaranteed non-zero) instead of `lda.w OBJ_PARAM,x`. As a result, the loop never breaks early and every child boomerang clears its own `OBJ_PARAM` to `0` on its first active frame, causing all four boomerangs to queue sprite tiles.
