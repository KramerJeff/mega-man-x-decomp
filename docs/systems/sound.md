# Sound

Research wave 6 (2026-12-13). The game talks to the sound CPU (SPC700) through the four APU ports $2140-$2143. All uploads go through one routine, `apu_upload` ($00:86C6), which reads a numbered upload from `spc_upload_table` ($09:8000). The block list is in `config/spc.yaml`.

## Upload table

`spc_upload_table` holds 3-byte entries: a 16-bit address and a bank offset. The routine masks bit 15 off the address, uses it as an offset from $8000, and adds $89 to the bank offset, so entry 0's stream starts at $09:80DB. The first word of the table ($00DB) is also entry 0's address, which gives the table size: 73 entries ($00-$48). The bank byte is read through the label `spc_upload_table_bank` ($09:8002). In the generated asm each entry whose upload is not zero is an expression: `dw spc_upload_NN&$7FFF` and `db ((spc_upload_NN|$800000)>>16)-!SPC_UPLOAD_BANK_BIAS`, where `spc_upload_NN` is a label on the upload's first header and `!SPC_UPLOAD_BANK_BIAS` ($89) is defined once in `main.asm` and also used by the `adc` in `apu_upload`. Only the 13 zero entries stay numeric (60 typed). `apu_upload`'s `adc #$89` must be found or the emitter refuses to type the table.

Entries $03-$0F are all zero and are never used. The streams sit back to back from $09:80DB to $0C:8B4C, with a single spare byte after some of them.

Three payloads cross a ROM bank boundary: `spc_common_samples` ($09:B652), `spc_music_1a` ($0A:FF09) and `spc_sample_set_45_brr` ($0B:FB88). `apu_upload` reads a chain as one byte stream and carries Y into the bank byte at $8000, so a crossing can sit anywhere; `shift_build` uses this to shift bank $0A by moving the last byte of `spc_music_1a` into $0B (`shift_blockers.md`, "Bank $0A cascade"). `python -m tools.extract_assets --from-spc` rewrites `config/assets.yaml` from `config/spc.yaml`: one asset per non-driver payload (81 assets, 97,654 bytes), named after the block, and the three bank-crossing payloads are split into `<name>_a` and `<name>_b` at the bank boundary. The emitter refuses an asset that overlaps a payload without lining up with it (start at the payload's first byte or the bank start, end at the payload's end or the bank end). Headers and drivers are not assets; headers are typed `dw` lines between the incbins, and `spc_block_NAME` / `spc_block_NAME_end` sit just before and after each payload's incbin(s).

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
| $01 | sound effect table and sequences (10,884 bytes) | $1C00-$4683 | data |
| $02 | sample directory, other tables and common BRR samples (31,534 bytes) | $4700-$C22D | samples |
| $10-$2F | one music block per song (214-3,294 bytes) | $0DB0 | music |
| $30 | one music block (1,592 bytes), not named by any song record | $0DB0 | music |
| $31-$3F | one 24-byte music block each, not named by any song record | $0DB0 | music |
| $40-$48 | sample sets: two or one sample directory entries, a small table, and BRR data (54-4,653 bytes) | $4778-$478F, $4860-$4883, $C300-$E7FE | data, data, samples |

The sample directory is at $4700 (the driver writes $47 to DSP register DIR at boot, from its table at $0464). Sample sets overwrite directory entries from $1E up and put their BRR data above the common samples, so only one set of stage instruments is loaded at a time on top of the common ones.

## The driver

Entry $02C0. It clears $00-$E7, $0100-$01CF (the `setp` loop at $02CC-$02D1) and $0200-$02BF, sets DSP registers through its own write routine ($0D64: register in Y to $F2, value in A to $F3), sets timer 0 to $40 and enables it ($02E0-$02E7), sets port 2 to 1, then loops: it reads port 0 ($046A, read twice until stable), runs the command, echoes a running count on port 2 and the command on port 3, and steps music and effects on each timer 0 tick ($02FC).

Tracing from the entry alone reaches 1,589 bytes. Adding the 16 command handlers (jump table at $0546), the music opcode handlers (32 entries at $08E9, called by pushing a return address and the handler address and then `ret`, $08BB-$08D3) and the push-return target $079C gives 2,518 of the 2,757 bytes as code. The first data in the block is at $0464 (the 420 bytes before it are straight code). The other 239 bytes are eight small tables: $0464 (DSP boot values), $0546 (command jump table), $0896, $08E9 (music opcode table), $0B03, $0B1D, $0C51 and $0D6B (pitch table, the last 26 bytes).

## Commands

Game code queues 2-byte commands with `apu_queue_command`; NMI sends them with `apu_send_queued_command`. See [Sound queue](boot_and_interrupts.md#sound-queue). A command below $F0 goes to port 0 with its parameter on port 1. A command of $F0 or more also clears port 2 and puts the parameter on port 3 ($FE and $FF put 2 there instead).

In the driver ($048A):

- Below $F0: a sound number. The driver wraps it by the count byte at $1C00, looks up a big-endian pointer at $1C02, and starts that sequence on the channels it names if its priority (first byte) is at least the channel's current one. Port 1 is the pan (stored plus $80). A priority byte of 0 starts it as music instead.
- $F0: stop everything (`apu_queue_stop_all`, $00:8879). $F1: stop sound effects only. $F2: stop music only. $F3/$F4: pause and resume music.
- $F7/$F8: pick one of the volume and echo presets from $0D90.
- $F9: receive an upload. $FA: receive an upload and start the music at $0DB0. $FB: restart the music already loaded.
- $FC and $FD: set two signed 16-bit offsets from port 1 (probably tempo and pitch).
- $F5/$F6 and $FE/$FF: start fades in one direction or the other, with the time taken from ports 2-3.

## Unknown

- What uploads $30-$3F are for. $30 looks like a full song; $31-$3F are 24 bytes each. Nothing in `song_records` names them, and the only other caller of `apu_upload` is the boot code.
- The exact meaning of the small tables in the driver, of commands $F5, $F6, $FC-$FF, and of the table sample sets write at $4860.
- $7E:FFFC is set to $FF at boot and never read by traced code.
- The unreached bytes at $00:87E8-$00:8821 are a JSL routine like `apu_play_song_long`: it uploads the song's sample sets, then queues command $F5 with the caller's Y as parameter instead of uploading the music. No JSL in the ROM targets it.

## Payload layouts

A non-driver block in `config/spc.yaml` may carry a `layout`: an ordered list of items, each with an `at` sound-RAM address and a `kind`. No block has one yet. The items must cover the block exactly with no gaps or overlaps, and each must lie inside the block.

- `pointers` (`count`, `order` le or be): sound-RAM words. A word is 0 (stays numeric) or the start of an item in the same upload chain.
- `directory` (`count`): pairs of a start word and a loop word, little-endian. A start must begin a BRR sample. A loop must lie inside that same sample.
- `records` (`stride`, `count`, optional `name`): raw bytes, one `db` line per record under the label `<block>_<name>`.
- `brr`: runs to the next item or the block end. It is cut into one asset per sample, walking 9-byte blocks from each directory start to the block whose header has bit 0 set. The samples must tile the item exactly. Assets are named `<block>_brr_NN`, with NN the first directory index that uses the sample.
- `split`: runs to the next item or the block end. It is cut at every pointer target. The piece at the item start is `<block>_part_AAAA` unless a pointer names it, and every other piece is `<block>_track_AAAA`.

Asset file names use lowercase hex (`spc_m_track_0dc0`) because asset names must be lower snake_case. The asm labels use uppercase hex (`spc_m_track_0DC0`). A piece that crosses a ROM bank is split into `_a` and `_b`. The emitter refuses a layout block that is not in a typed upload chain, and an asset that overlaps a layout block must equal one of the planned pieces.

Chains are found from the ROM: a block belongs to the chain of the blocks that follow it with a matching 4-byte header. Pointers, directory words and loop words are written as expressions over ROM labels, so the bytes stay the same wherever the bank moves:

`$AAAA+target-spc_block_NAME`, plus `-$8000*((target>>16)-(spc_block_NAME>>16))` when the two labels sit in different banks. `$AAAA` and `spc_block_NAME` belong to the block that holds the target. A loop word inside a sample adds `+$NN` to the sample label. A ref into the `_b` part of a crossing piece is written from the `_a` label plus the offset from the start of the whole piece, with no bank term, because label arithmetic from `_a` still counts the stream distance. Big-endian words are written as `db (expr)>>8&$FF,(expr)&$FF`.

`check_build` prints `spc pointer words: N`, the number of non-zero words written as expressions.

The bank $0A cascade moves the last byte of a crossing `_a` part into `_b`. Refs written from the `_a` label stay correct, and labels after the crossing piece move with the block label. The crossing detection skips the label lines the emitter puts before the `_b` incbin.
