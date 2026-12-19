# Behavioural C Port

Phase 4 reimplements every routine in `symbols/rom.txt` in portable C11 under `port/`, verified against the real Mega Man X (USA) Rev 1 ROM executed inside the LakeSnes (MIT) SNES core.

## Layout

- `port/CMakeLists.txt`: CMake build fetching LakeSnes at commit `9db90b86e46a377609305e298dd92d71cd1d4c8a` (or using `build/lakesnes_src` when already cached), compiling its headless `snes/` core as `lakesnes`, our C port as `mmx_port`, and `routine_harness` for verification.
- `port/include/mmx_state.h`: `MmxState` (128 KB WRAM, ROM pointer, 65816 registers and flags) and inline LoROM/WRAM/direct-page accessors.
- `port/include/mmx_routines.h`: declarations of all ported C routines.
- `port/src/`: portable C11 implementations grouped by system (no inline assembly, no code comments).
- `port/test/routine_harness.c`: loads the ROM into LakeSnes, sets up an input `MmxState`, runs the target 65816 routine in LakeSnes until it returns to a sentinel address (`$00:FFF1` for `rtl`, `k:$FFF1` for `rts`), runs the C implementation on a copy of the same input state, and compares all 128 KB of WRAM (excluding the 32-byte call stack scratch window) plus registers and flags.
- `tools/build_port.py`: locates CMake, Ninja, and Visual Studio 2022 BuildTools (`vcvars64.bat`) when not on PATH, builds `port/` into `build/port`, and runs `routine_harness`.

## Ported Routines

- `prng_next` (`$04:9086`, `port/src/prng.c`): advances `wram_prng` (`$7E:0BA6`) via `v * 3`, updates high/low bytes, and leaves `(lo << 8) | next_lo` in `A` while preserving processor flags.
