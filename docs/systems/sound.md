# Sound

Research wave 6 (2026-12-13). The game talks to the sound CPU (SPC700) through the four APU ports $2140-$2143. All uploads go through one routine, `apu_upload` ($00:86C6), which reads a numbered upload from `spc_upload_table` ($09:8000). The block list is in `config/spc.yaml`.

## Upload table

`spc_upload_table` holds 3-byte entries: a 16-bit address and a bank offset. The routine masks bit 15 off the address, uses it as an offset from $8000, and adds $89 to the bank offset, so entry 0's stream starts at $09:80DB. The first word of the table ($00DB) is also entry 0's address, which gives the table size: 73 entries ($00-$48). The bank byte is read through the label `spc_upload_table_bank` ($09:8002). In the generated asm each entry whose upload is not zero is an expression: `dw spc_upload_NN&$7FFF` and `db ((spc_upload_NN|$800000)>>16)-!SPC_UPLOAD_BANK_BIAS`, where `spc_upload_NN` is a label on the upload's first header and `!SPC_UPLOAD_BANK_BIAS` ($89) is defined once in `main.asm` and also used by the `adc` in `apu_upload`. Only the 13 zero entries stay numeric (60 typed). `apu_upload`'s `adc #$89` must be found or the emitter refuses to type the table.

Entries $03-$0F are all zero and are never used. The streams sit back to back from $09:80DB to $0C:8B4C, with a single spare byte after some of them.

Three payloads cross a ROM bank boundary: `spc_common_samples` ($09:B652), `spc_music_1a` ($0A:FF09) and `spc_sample_set_45_brr` ($0B:FB88). `apu_upload` reads a chain as one byte stream and carries Y into the bank byte at $8000, so a crossing can sit anywhere; `shift_build` uses this to shift bank $0A by moving the last byte of `spc_music_1a` into $0B (`shift_blockers.md`, "Bank $0A cascade"). `python -m tools.extract_assets --from-spc` rewrites `config/assets.yaml` from `config/spc.yaml`: one asset per non-driver payload without a layout, named after the block, and a bank-crossing payload is split into `<name>_a` and `<name>_b` at the bank boundary. Every payload now has a layout (see "Payload layouts"), so the assets are the layout's pieces: 38 assets, 48,058 bytes; the tracks and sound effects are `db` lines. The emitter refuses an asset that overlaps a payload without lining up with it (start at the payload's first byte or the bank start, end at the payload's end or the bank end). Headers and drivers are not assets; headers are typed `dw` lines between the incbins, and `spc_block_NAME` / `spc_block_NAME_end` sit just before and after each payload's incbin(s).

## Stream format

Each upload is a chain of blocks. Every block starts with a 4-byte header: length (16-bit) then sound-RAM address (16-bit), followed by `length` bytes of payload. A header with length 0 ends the chain; its address word is the entry point. The reader crosses banks on its own: when the offset reaches $8000 it wraps to 0 and moves to the next bank ($00:871B-$00:877F). `config/spc.yaml` records each payload (its `rom` is the first payload byte, so the header is the 4 bytes before it). The generated asm writes each header as `dw spc_block_NAME_end-spc_block_NAME, $AAAA` and each end header as `dw 0, $AAAA`; labels `spc_block_NAME` and `spc_block_NAME_end` mark the payload edges. For a payload that crosses a bank the length expression subtracts $8000 per bank crossed, because a label difference across banks counts $10000 per bank but the ROM only holds $8000.

## Protocol on the CPU side

`apu_upload` takes the upload number in A and a command byte in Y.

1. For any upload except $00 it clears the sound queue, waits until port 2 equals `wram_apu_handshake` ($7E:FFFE), then writes the command byte to port 0 until ports 0-1 read $BBAA ($00:86EE-$00:8719). For upload $00 it skips that and just waits for $BBAA, which the boot ROM of the sound CPU gives after reset.
2. For each block it writes the address to ports 2-3, writes 1 to port 1 (0 for the final header), and writes the counter to port 0: $CC for the first block, then the last counter plus 4 (the `adc #$03` runs with carry set; 0 is skipped) for each new block ($00:874B-$00:8795).
3. For each payload byte it writes the byte and the counter as one 16-bit store to ports 0-1, waits for the echo on port 0 and steps the counter. The first byte of a block uses counter 0 ($00:871B-$00:8744).
4. After the final header it sets `wram_apu_handshake` to 1 ($00:879D).

This is the standard boot ROM protocol. Upload $00 goes to the boot ROM, which jumps to the entry point. Later uploads go to a copy of the same receive loop inside the driver ($06EF-$0749 in sound RAM): the driver answers $BBAA itself, takes the blocks, ignores the entry address, sets port 2 to 1 and returns to its main loop.

## When uploads happen

On a cold boot (`wram_sound_driver_loaded`, $7E:FFFF, is 0) the boot task ($00:859A-$00:85BD) sends upload $00 (driver), sets the flag, sends uploads $01 and $02 with command $F9, and sets `wram_apu_loaded_song` ($7E:FFFD) and $7E:FFFC to $FF.

Music goes through `apu_play_song` ($00:87B0; `apu_play_song_long` at $00:87A2 is the JSL entry used from other banks). It takes a song number, $10-$2F:

1. `song_record_offsets` ($06:806B), indexed by song number, gives an offset into `song_records` ($06:807B). Only song numbers $10 and up land on real offsets, so the useful part of this table starts at $06:807B, where it overlaps the start of `song_records`.
2. A record is the music upload number, then a list of sample-set upload numbers, ended by $FF. `song_record_samples` ($06:807C) is only a base for indexed reads (record offset + 1), not the start of separate data. In every record the music upload number equals the song number.
3. `apu_upload_song_samples` ($00:87D6) uploads each sample set with command $F9.
4. The music upload is sent with command $FA and its number stored in `wram_apu_loaded_song`.

If a record's music number were 0, the routine would compare X with `wram_apu_loaded_song` and, if equal, queue command $FB (restart the song already in sound RAM) instead of uploading. No record has 0, so this path looks unused.

## Block list

79 blocks, 100,411 payload bytes.

| Upload | Blocks | Sound RAM | Kind |
| --- | --- | --- | --- |
| $00 | volume and echo presets (20 bytes) and the driver (2,757 bytes) | $0D90, $02C0-$0D84 | data, driver (entry $02C0) |
| $01 | sound effect count, volume byte, pointer table and sequences (10,884 bytes) | $1C00-$4683 | data |
| $02 | sample directory, instrument table and common BRR samples (31,534 bytes) | $4700-$C22D | samples |
| $10-$2F | one music block per song (214-3,294 bytes) | $0DB0 | music |
| $30 | one music block (1,592 bytes), not named by any song record | $0DB0 | music |
| $31-$3F | one 24-byte music block each, not named by any song record | $0DB0 | music |
| $40-$48 | sample sets: two or one sample directory entries, as many instrument records, and BRR data (54-4,653 bytes) | $4778-$478F, $4860-$4883, $C300-$E7FE | data, data, samples |

The sample directory is at $4700 (the driver writes $47 to DSP register DIR at boot, from its table at $0464). Sample sets overwrite directory entries from $1E up and put their BRR data above the common samples, so only one set of stage instruments is loaded at a time on top of the common ones.

## The driver

The C version is in `port/src/sound_driver.c` and `port/src/sound_voices.c`; see `c_port.md`, "Sound driver".

Entry $02C0. It clears $00-$E7, $0100-$01CF (the `setp` loop at $02CC-$02D1) and $0200-$02BF, sets DSP registers through its own write routine ($0D64: register in Y to $F2, value in A to $F3), sets timer 0 to $40 and enables it ($02E0-$02E7), sets port 2 to 1, then loops: it reads port 0 ($046A, read twice until stable), runs the command, echoes a running count on port 2 and the command on port 3, and steps music and effects on each timer 0 tick ($02FC).

Tracing from the entry alone reaches 1,589 bytes. Adding the 16 command handlers (jump table at $0546), the music opcode handlers (32 entries at $08E9, called by pushing a return address and the handler address and then `ret`, $08BB-$08D3) and the push-return target $079C gives 2,518 of the 2,757 bytes as code. The first data in the block is at $0464 (the 420 bytes before it are straight code). The other 239 bytes are eight small tables: $0464 (DSP boot values), $0546 (command jump table), $0896 (note lengths and octaves, see "Track bytes"), $08E9 (music opcode table), $0B03 (the DSP registers EVOL left, EVOL right and EON, cleared by $0AED), $0B1D (four sets of eight echo FIR coefficients; $0B06 writes set A to registers $0F, $1F, ..., $7F), $0C51 and $0D6B (pitch table, the last 26 bytes).

## Commands

Game code queues 2-byte commands with `apu_queue_command`; NMI sends them with `apu_send_queued_command`. See [Sound queue](boot_and_interrupts.md#sound-queue). A command below $F0 goes to port 0 with its parameter on port 1. A command of $F0 or more also clears port 2 and puts the parameter on port 3 ($FE and $FF put 2 there instead).

In the driver ($048A):

- Below $F0: a sound number. The driver wraps it by the count byte at $1C00, looks up a big-endian pointer at $1C02, and starts that sequence on the channels it names if its priority (first byte) is at least the channel's current one. Port 1 is the pan (stored plus $80). A priority byte of 0 starts it as music instead.
- $F0: stop everything (`apu_queue_stop_all`, $00:8879). $F1: stop sound effects only. $F2: stop music only. $F3/$F4: pause and resume music.
- $F7/$F8: pick one of the volume and echo presets from $0D90.
- $F9: receive an upload. $FA: receive an upload and start the music at $0DB0. $FB: restart the music already loaded.
- $F5/$F6: fade the music in or out ("Fades" below). $FE/$FF: raise or lower the overall music level to a target.
- $FC: change the music tempo. The signed byte P on port 1 becomes 3.41 × P ($05EA: P × 3 + P × $69 / 256) in $CE, which $03C0 adds to the song's own tempo in $CC on every music step.
- $FD: change the music pitch. P × 16 goes to $D2 ($060F), and $0CC6 adds it to every music note. The high byte of a note is its semitone, so P = 16 is one semitone up. Starting a song sets both offsets back to 0. No traced game code sends $FC or $FD.

### Fades

The driver wakes on timer 0 every 8 ms and does music on one wake and sound effects on the next (bit 7 of $B0), so a music step is 16 ms.

| Command | What it does |
| --- | --- |
| $F5 | Fade in. $D7 counts from 0 to $FFFF and scales the music volume. |
| $F6 | Fade out. The same counter, with $FFFF - $D7 as the scale; it stays silent at the end until $F5 or a new song. |
| $FE | Raise the overall music level $DD to the target byte on port 1. |
| $FF | Lower $DD to the target byte on port 1. |

Ports 2-3 hold the amount added on each step. The game sends 0 on port 2 and its parameter on port 3, so parameter N adds N × 256: a full $F5 or $F6 fade takes 256 / N steps, which is about 2.0 s for 2, 1.4 s for 3 and 1.0 s for 4. $FE and $FF always send 2. An amount of 0 means full volume at once, for all four commands. $F5 sent during a $F6 fade, or the other way round, turns the counter over ($0683: $FFFF - $D7), so the volume goes on from where it is. Sound effects are not scaled by either.

### Volume and pan tables ($0C51)

Two tables, both read with a straight line drawn between entries:

- $0C51-$0C61: 17 levels from 0 to $FF. `spc_0C30`/`spc_0C32` use it for a volume byte (0-$7F, 8 per entry) and `spc_0C2A` for a level byte (0-$FF, 16 per entry). It is close to a straight line up to $99 and twice as steep above.
- $0C62-$0C76: 21 pan levels from 0 to $7F, plus one more $7F as the end of the last line. $0BF9 multiplies the pan by $14 / 256, reads the right volume there and the left volume at $14 minus it.

### Queue entry points

All in bank $00 (`engine/sound.asm`). Each takes the parameter in Y.

| Routine | Address | Queues |
| --- | --- | --- |
| `apu_queue_command_ff` | $8867 | command $FF |
| `apu_queue_command_fe` | $886D | command $FE |
| `apu_queue_command_f6` | $8873 | command $F6 |
| `apu_queue_stop_all` | $8879 | command $F0 |
| `apu_queue_command_long` | $887F | command A, `JSL` entry that keeps X, Y and P |
| `apu_queue_sound_at_object_long` | $88A2 | sound A with a pan from the object D points at: (object X - `wram_player_x_pos`) / 2, clamped to -127 ... 127 |

`stage_check_pause` queues $FF with parameter $80 as the pause menu opens and `pause_menu_close` queues $FE with parameter $FF (`pause_menu.md`). `apu_queue_sound_at_object_long` has 195 callers in the object banks, so most sound effects from objects pan with their distance from the player.

## Requests from the game

Wave 20 (2026-12-19) audited every APU port ($2140-$2143) and sound queue (`wram_apu_*`) write in banks $00-$04. All CPU-side sound code lives in `asm/engine/sound.asm` (plus cold-boot initialization in `boot_task`).

| Entry point | Address | Arguments | RAM / ports written | Callers by system |
| --- | --- | --- | --- | --- |
| `apu_upload` | $00:86C6 | A = upload number ($00-$48), Y = command ($F9/$FA) | `wram_apu_queue`, `wram_apu_queue_write`, `wram_apu_queue_read`, `wram_apu_handshake`, `APUIO0`-`APUIO3` | 5 (`boot_task` × 3, `apu_play_song`, `apu_upload_song_samples`) |
| `apu_play_song` | $00:87B0 | A = song number ($10-$2F) | `wram_apu_loaded_song`, via `apu_upload` / `apu_queue_sound` | 7 (`boot_task`, `apu_play_song_long`, `title_screen_setup`, game modes × 3, `weapon_get_scene_setup`) |
| `apu_play_song_long` | $00:87A2 | A = song number ($10-$2F), JSL | same as `apu_play_song` | 54 (bank $00 scenes/menus 7, bank $01 7, bank $02 3, bank $03 5, bank $07 9, bank $08 23) |
| `apu_upload_song_samples` | $00:87D6 | Y = offset in `song_records` | via `apu_upload` ($F9) | 1 (`apu_play_song`) |
| `apu_send_queued_command` | $00:8822 | none (called from NMI) | `wram_apu_handshake`, `wram_apu_queue_read`, `APUIO0`-`APUIO3` | 1 (`nmi_handler`) |
| `apu_queue_command_ff` | $00:8867 | Y = fade parameter | `wram_apu_queue`, `wram_apu_queue_write` | 1 (`stage_check_pause`) |
| `apu_queue_command_fe` | $00:886D | Y = fade parameter | `wram_apu_queue`, `wram_apu_queue_write` | 1 (`boot_task`) |
| `apu_queue_command_f6` | $00:8873 | Y = fade speed | `wram_apu_queue`, `wram_apu_queue_write` | 9 (game modes, `stage_player_dead`, `stage_clear_fade_music`, `stage_clear_scene_play`, stage select, option mode, `password_entry_close`, `password_display_close`) |
| `apu_queue_stop_all` | $00:8879 | Y = parameter | `wram_apu_queue`, `wram_apu_queue_write` | 5 (`boot_task`, `boot_check_skip`, `title_screen_wait_for_demo`, option mode × 2) |
| `apu_queue_command_long` | $00:887F | A = command, Y = parameter, JSL | `wram_apu_queue`, `wram_apu_queue_write` | 39 (bank $00 7, bank $01 3, bank $02 1, bank $03 4, bank $04 `boss_defeat_state_hold` 1, bank $07 4, bank $08 19) |
| `apu_queue_sound` | $00:888B | A = sound number (pan 0) | `wram_apu_queue`, `wram_apu_queue_write` | 16 (bank $00: boot, `apu_play_song`, attract, title, boss intro, death, pause × 2, opening, text box, option mode × 4) |
| `apu_queue_command` | $00:888F | A = command, Y = parameter | `wram_apu_queue`, `wram_apu_queue_write` | 1 (`apu_queue_command_long`, plus branches from `apu_queue_command_*` and fall-through from `apu_queue_sound`) |
| `apu_queue_sound_at_object_long` | $00:88A2 | A = sound number, D = object slot, JSL | `wram_apu_queue`, `wram_apu_queue_write` | 195 (bank $01 20, bank $02 25, bank $03 41, bank $04 9, bank $07 47, bank $08 53) |
| `apu_queue_sound_long` | $00:88CD | A = sound number (pan 0), JSL | `wram_apu_queue`, `wram_apu_queue_write` | 127 (bank $00 32, bank $01 48, bank $02 12, bank $03 11, bank $04 2, bank $07 8, bank $08 14) |

## Unknown

- What uploads $30-$3F are for. $30 looks like a full song; $31-$3F are 24 bytes each: eight track pointers to eight bytes of $17, the empty-track byte, so they play nothing. Nothing in `song_records` names them, and the only other caller of `apu_upload` is the boot code.
- $7E:FFFC is set to $FF at boot and never read by traced code.
- The unreached bytes at $00:87E8-$00:8821 are a JSL routine like `apu_play_song_long`: it uploads the song's sample sets, then queues command $F5 with the caller's Y as parameter instead of uploading the music. No JSL in the ROM targets it.

## Payload layouts

A non-driver block in `config/spc.yaml` may carry a `layout`: an ordered list of items, each with an `at` sound-RAM address and a `kind`. Every non-driver block except `spc_driver_volume_presets` has one (Phase 2i Task 6); see "Typed layouts" below. The items must cover the block exactly with no gaps or overlaps, and each must lie inside the block.

- `pointers` (`count`, `order` le or be): sound-RAM words. A word is 0 (stays numeric) or the start of an item in the same upload chain.
- `directory` (`count`): pairs of a start word and a loop word, little-endian. A start must begin a BRR sample. A loop must lie inside that same sample.
- `records` (`stride`, `count`, optional `name`): raw bytes, one `db` line per record under the label `<block>_<name>`.
- `brr`: runs to the next item or the block end. It is cut into one asset per sample, walking 9-byte blocks from each directory start to the block whose header has bit 0 set. The samples must tile the item exactly. Assets are named `<block>_brr_NN`, with NN the first directory index that uses the sample.
- `split`: runs to the next item or the block end. It is cut at every pointer target. The piece at the item start is `<block>_part_AAAA` unless a pointer names it, and every other piece is `<block>_track_AAAA`.
- `tracks`: runs to the next item or the block end and holds music tracks. The tool walks every track from the pointers that name it, with the argument lengths in "Track bytes" (`tools/spc_track.py`). It writes the bytes as `db` lines, not assets, and every address in an opcode as a label, high byte first. A pointer target is `<block>_track_AAAA`; a target only a track opcode names is `<block>_loop_AAAA`. Where the block crosses a ROM bank, the bytes around the edge between two address opcodes stay an asset pair (`_a`, `_b`), so the bank $0A cascade can still move a byte. An address that itself crosses the edge is an error, and so is a track that overlaps another one out of step.
- `sequences`: the same for sound effects. A pointer target is a 17-byte header, `<block>_sequence_AAAA`: a priority byte and eight big-endian channel pointers, each naming a track.

Asset file names use lowercase hex (`spc_m_track_0dc0`) because asset names must be lower snake_case. The asm labels use uppercase hex (`spc_m_track_0DC0`). A piece that crosses a ROM bank is split into `_a` and `_b`. The emitter refuses a layout block that is not in a typed upload chain, and an asset that overlaps a layout block must equal one of the planned pieces.

Chains are found from the ROM: a block belongs to the chain of the blocks that follow it with a matching 4-byte header. Pointers, directory words and loop words are written as expressions over ROM labels, so the bytes stay the same wherever the bank moves:

`$AAAA+target-spc_block_NAME`, plus `-$8000*((target>>16)-(spc_block_NAME>>16))` when the two labels sit in different banks. `$AAAA` and `spc_block_NAME` belong to the block that holds the target. A loop word inside a sample adds `+$NN` to the sample label. A ref into the `_b` part of a crossing piece is written from the `_a` label plus the offset from the start of the whole piece, with no bank term, because label arithmetic from `_a` still counts the stream distance. Big-endian words are written as `db (expr)>>8&$FF,(expr)&$FF`.

`check_build` prints `spc pointer words: N`, the number of non-zero words written as expressions.

The bank $0A cascade moves the last byte of a crossing `_a` part into `_b`. Refs written from the `_a` label stay correct, and labels after the crossing piece move with the block label. The crossing detection skips the label lines the emitter puts before the `_b` incbin.

## Typed layouts

Phase 2i Task 6 (research wave 13). Each structure below is proved from the driver code; the routine and instruction are named.

### Sample directory

The driver writes $47 to DSP register DIR at boot: `spc_0451` ($0451-$045E) loops Y from 3 to 1 and writes the register at $0463+Y ($2D, $3D, $5D) with the value at $0466+Y ($00, $00, $47), so PMON = 0, NON = 0 and DIR = $47. The directory is at $4700. Each entry is a start word and a loop word, little-endian, as the DSP reads them.

`spc_common_samples` has 43 entries ($00-$2A, $4700-$47AB). They name 23 distinct samples that tile $48AE-$C22D exactly (each walk of 9-byte blocks from a start ends at the block with bit 0 set, right before the next start). Every loop word lies inside its own sample. Entries $1B-$24 (ten, not nine) all point at $AB5D, which works as a placeholder; entries $01/$02, $09/$0A, $0D/$0E, $0F/$10, $11/$12, $13/$14 and $00/$25, $03/$26/$27, $04/$28, $0B/$29 share a sample.

Each sample set ($40-$48) has a directory block of one or two entries, written over the common directory from entry $1E up: sets $40, $41 and $48 at $4778 (entries $1E-$1F), $42 and $43 at $4780 ($20-$21), $44 and $45 at $4788 ($22), $46 and $47 at $478C ($23). Their 14 entries name 10 samples that tile each set's BRR block exactly; sets $40, $42, $43 and $48 use one sample for both entries.

Layout: `directory` (43 in the common block, 1 or 2 in each set directory block) and `brr` (from $48AE in the common block, the whole BRR block of each set). The BRR assets are `spc_common_samples_brr_NN` and `spc_sample_set_NN_brr_brr_MM`, where the index is the first entry of that directory item that names the sample (so in the sets it counts from 0, not from $1E).

### Instrument table

The track opcode $08 handler `spc_0969` reads instrument N at `spc_0974`: `mov y,#$06` / `mul ya` / `adc $A0,#$AC` / `adc $A1,#$47`, so the table is at $47AC with 6-byte records. The loop at $0993 writes record bytes 0-3 to voice registers SRCN, ADSR1, ADSR2 and GAIN ((voice << 4) | 4 to | 7). The record address is kept at $0238+X/$0240+X; the pitch routine at $0D19-$0D58 reads bytes 4 and 5 and multiplies the note pitch by them as a big-endian 16-bit factor with 8 fraction bits (byte 4 is the high byte).

The common block holds 43 records ($47AC-$48AD), one per directory entry; record N's SRCN is N in all but five (37, 38, 39, 40, 41 use samples $00, $03, $03, $04, $0B). The table sample sets write at $4860 is instrument records $1E-$1F; the set instrument blocks at $4860, $486C, $4878 and $487E are records $1E-$1F, $20-$21, $22 and $23, matching their directory entries.

Layout: `records` stride 6, count 43, name `instruments` in the common block (label `spc_common_samples_instruments`); `records` stride 6 with count 1 or 2 in each set instrument block (label `spc_sample_set_NN_instruments_records_AAAA`).

### Sound effect table

`spc_048A` takes a sound number below $F0: `cmp a,$1C00` / `sbc a,$1C00` ($0491-$049A) wraps it by the count byte at $1C00 (177). `mov $A2,#$02` / `mov $A3,#$1C` / `asl a` sets the table base $1C02, and $04A7-$04AE reads the high byte first, so the pointers are big-endian. A zero pointer is ignored (`or a,$A1` / `beq`). The byte at $1C01 ($38) is a volume factor: the opcode $07 handler `spc_0954` multiplies by it (`mov y,$1C01` / `mul ya`) when music, not a sound effect, sets a volume. The driver runs the music voices with bit 7 of $B0 clear ($03B7) and the sound effect voices, X = $50-$57, with it set ($0412).

All 177 entries are inside the block: 12 are $0000 and 165 name 165 distinct sequences at $1D64-$4642, in ascending order. A sequence is a priority byte, then eight big-endian channel pointers read by the loop at $04C5-$0516 (one per voice, voice 7 first); a channel whose first byte is $17 is left alone. All 1,320 channel pointers of the 165 sequences point inside $1D64-$4683.

Layout: `records` stride 2 count 1 `header` ($1C00-$1C01), `pointers` count 177 big-endian ($1C02-$1D63), `sequences` from $1D64. All 165 effect pointers, their 1,320 channel pointers and every address inside the tracks are labels.

### Music track pointers

`spc_05A3` sets $A0/$A1 to $0DAF and `spc_05BD` loops X from 7 to 0: `incw $A0`, read the high byte, `incw $A0`, read the low byte, so the music block starts with eight big-endian track pointers at $0DB0-$0DBF, voice 7's pointer first in memory order. A track whose first byte is $17 is skipped (`cmp a,#$17` at $05CB). In all 48 music blocks the 384 pointers are distinct within a block and point inside it; every first pointer is $0DC0, right after the table.

Layout: `pointers` count 8 big-endian ($0DB0-$0DBF), `tracks` from $0DC0.

### Timing

Cutting the payloads into one asset per track cost about 2.7 s per `check_build`, because asar had to open 880 more files. Writing the tracks as `db` lines needs no files: `assets.yaml` drops from 457 to 409 entries and the build time does not change.

### Track bytes

`spc_08BB` reads the next track byte. A byte of $20 or more is a note: it goes to the push-return target $079C, where bits 7-5 (1-7) index a length in one of three 7-byte rows at $0896, $089D and $08A4 (picked by voice flag bits $20 and $10), and bits 4-0 are the pitch (0 is a rest) plus an octave offset from the 16-byte table at $08AB. That accounts for all 37 bytes of the $0896 table.

A byte below $20 is an opcode. The dispatcher pushes $08BB as the return address and the handler from $08E9; for opcodes $04 and up it falls into `spc_08D8`, so the first argument byte is already in A when the handler runs. Argument bytes after the opcode:

| Opcode | Handler | Bytes | Meaning (what the code does) |
| --- | --- | --- | --- |
| $00-$03 | $0929-$0937 | 0 | flags: $00 turns triplet lengths on or off, $01 turns slur on or off (the next note is not struck again), $02 makes the next note dotted, $03 moves the voice two octaves up or back |
| $04 | $0A18 | 1 | set the triplet, slur and octave flags together |
| $05 | $093E | 2 | tempo: for the whole song, or for this voice of a sound effect |
| $06 | $0951 | 1 | how much of each note's length is played (out of 256) before release |
| $07 | $0954 | 1 | volume to $0228+X (music scaled by $1C01) |
| $08 | $0969 | 1 | instrument |
| $09 | $09A3 | 1 | octave |
| $0A | $09AE | 1 | transpose all music voices, in semitones |
| $0B | $09B4 | 1 | transpose this voice, in semitones |
| $0C | $09B8 | 1 | fine tuning, signed, in 256ths of a semitone |
| $0D | $09BC | 1 | slide speed from one note to the next; 0 is no slide |
| $0E-$11 | $09C0-$09CC | 3 | loop: count, then a big-endian sound-RAM address. Counter slot $30/$38/$40/$48+X; jump while the count runs, skip the address on the last pass |
| $12-$15 | $09C0-$09CC | 3 | loop exit: flag byte, then a big-endian sound-RAM address. On the last pass of the matching loop clear its counter, set the flags and jump; otherwise skip the address |
| $16 | $0A02 | 2 | jump to a big-endian sound-RAM address |
| $17 | $0A23 | 1 | end of track (drops the dispatcher frames; the byte after it is read but unused) |
| $18 | $0A5E | 1 | pan (stored plus $80) |
| $19 | $0A65 | 1 | song volume |
| $1A | $0A6F | 2 | vibrato and tremolo: first byte 0 is vibrato depth, 1 tremolo depth, 2 their speed, 3 whether both start again on every note |
| $1B | $0A95 | 2 | echo preset: the second byte times 10 indexes $0D90 |
| $1C | $0B3D | 1 | echo on or off for this voice |
| $1D | $0B57 | 1 | release rate: the GAIN value used once the note is let go |
| $1E-$1F | $08E8 | 1 | no effect |

No opcode calls and returns. The opcodes that hold a sound-RAM address are $0E-$15 (bytes 2-3 of the arguments) and $16 (bytes 1-2), all big-endian, all inside the track and sequence data of the same upload. The walk decodes every byte of all 49 music and effect blocks with no overlap; the only bytes no track reaches are the `$17` end bytes after a jump. All 1,014 addresses are typed.
