# Original Game Bugs

Original Mega Man X (USA) Rev 1 bugs preserved in the behavioural C port because the disassembly shows them:

- **`player_shot_16_state_active` (`$03:A2B9`, `asm/weapons/shots_bank_03.asm`)**: When a child Charged Boomerang Cutter (`OBJ_PARAM != 0`) scans the player-shot table (`$1228`..`$1427`) to check whether the primary (`OBJ_PARAM == 0`) boomerang is still active so it can take over tile-queueing ownership, the inner loop checks `lda.b OBJ_PARAM` (its own direct-page `OBJ_PARAM`, which is guaranteed non-zero) instead of `lda.w OBJ_PARAM,x`. As a result, the loop never breaks early and every child boomerang clears its own `OBJ_PARAM` to `0` on its first active frame, causing all four boomerangs to queue sprite tiles.
- **`enemy_27_drop_fall` (`$02:D29C`, `asm/enemies/type_27.asm`)**: The fall speed limit loads the constant `lda.w #$001C` instead of the Y speed at direct page `$1C` (`OBJ_Y_SPEED`) before comparing with `$FB00`. The comparison always gives the same result, so the limit is never applied and the Spiky Crawler keeps accelerating as it falls. The C port has no limit there for the same reason.
