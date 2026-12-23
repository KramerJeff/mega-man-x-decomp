# What the real game does (logged facts)

The built-in emulator can play the original ROM from a test movie and log what it does. `tools/rom_facts.py` collects those logs, `tools/bank_facts.py` reads and writes `config/db_facts.yaml`, and `tools/play_shifted.py` plays a shifted ROM in step with the original. The facts settle what the tracer cannot prove alone: the data bank after a task yield, and whether a piece of data is ever used.

## Logging

`mmx.exe ROM --movie FILE --original --facts LOG` plays the original ROM and logs:

- for every instruction that runs: its address, the data bank, the direct page and the range of X and Y;
- every ROM byte that is read and who read it first;
- every DMA source and length (HDMA sources are not logged);
- the stack of every task that starts or resumes.

| Command | What it does |
| --- | --- |
| `python -m tools.rom_facts` | Logs every test movie (attract mode, title menu, passwords, options, all eight stage clears, the ending and random play from every checkpoint) and saves `build/facts/all.pickle`. Over an hour. |
| `python -m tools.rom_facts --add --only NAME` | Adds more movies to a saved log. |
| `python -m tools.rom_facts --save` | Writes `config/db_facts.yaml`. |

The saved log has 107 movies: 49,162 of the 85,211 traced instructions ran, 966,881 ROM bytes were read, and no instruction ran that the tracer had not found.

## Data bank facts

`config/db_facts.yaml` holds the data bank of the 3,759 instructions that read an absolute address of $8000 or more and whose bank the tracer cannot prove alone:

- `seen`: the instruction ran, always with this bank.
- `follows`: it did not run, but every logged instruction that leads to it had this bank, with no bank change in between. When two banks can lead to it, it is left out.

The file only counts for the ROM named by its `sha1`. The tracer uses a fact only where it has no answer of its own. No fact contradicts a bank the tracer had already worked out.

Three reads have a `data_banks` hint instead, because nothing that ran leads to them: $00:B395 (`gfx_list_load_task`, which reads `gfx_list_table` the way $00:B2EF does; all seven logged task starts had bank $86) and $01:F599/$01:F59E (an object handler; every logged object handler runs with bank $86).

With these, raw data refs went from 22 to 0 and unverified yield-dependent refs from 732 to 0. [data_tables.md](data_tables.md) explains the yield rule, and [bank_06.md](bank_06.md) lists the 22 reads.

## Playing a shifted ROM

`mmx.exe ROM --movie FILE --original --against OTHER_ROM` plays both ROMs with the same buttons and compares video memory, colours, sprites and sound RAM after every frame. Work RAM is not compared, because it holds pointers that move.

`python -m tools.play_shifted OTHER_ROM [--only NAME] [--frames N] [--seeds N]` does this for the test movies (about 15 minutes) and prints how many match. `python -m tools.shift_build --all --out build/shifted_all.sfc` makes one ROM with an extra byte in every bank that has room for one, so a single run checks them all ([shift_blockers.md](shift_blockers.md) lists the inserts). That ROM plays 57 movies the same as the original.

## Settled with the log

| Question | Answer |
| --- | --- |
| Animation structure at $AF:AEE3 | Never read. No table entry names it: unused data. |
| `$86:98C5` list 16 ($86:99C9) | Never read, and $AF:E000 was never a DMA source: unused. |
| $2C:DC20-$2C:DC9F | Never read: unused. |
| Tails at $19:E3E0, $19:FF38, $18:FE80, $15:F414, $15:FBC5 | Never read. No chunk names them: unused. |
| Graphics streams $4F, $88 and $90 | Neither their headers nor their data were read; 146 other streams were. No code names them: unused. |
| Entries $00:B157 and $00:B238 | Never ran, and no `JSL` in banks $00-$08 names them: unused. |
| 176 entries in `metasprite_table` and `sprite_anim_table` | The highest used were $AE and $AD. |
| 117 text ids in `$86:910B` | The highest used was $41. |
| Real task stacks and `decode_frames` | 13,433 logged stacks decode, and every return address is a traced instruction. |

"Unused" rests on two things together: no traced code can reach it, and no movie read it.

## Sprite frames loaded from ROM

`object_queue_sprite_tiles` adds `$7F:8000,X` to the source word of every frame entry, also when the entry names a ROM bank. Every DMA source logged in banks $0C, $2D, $2E and $2F is exactly the word of a sprite set entry or of a typed DMA record, so the added value is 0 for those objects. The 311 entries with a ROM bank are typed ([bank_05.md](bank_05.md), "Sprite sets"). Two entries of the unreferenced set at $05:A929 hold $AF:0000 and $AF:0140, which are not ROM addresses; they stay bytes.
