# Phase 2i: Graphics Banks and Music Data Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Type every reference into banks $0D-$11 and $1A-$2F and split their clear formats into named assets. Type the sound driver's data inside the upload payloads and split the BRR samples one asset per sample. Prove a shift for every graphics bank that becomes shiftable.

**Architecture:** The survey found three formats.
- Banks $1A-$2A hold 169 compressed graphics streams back to back. They are named by 5-byte headers in bank $06 that hold a 24-bit pointer. The format is simple and its Python decompressor is cheap (Task 1), so the stream ends can be proved.
- Banks $0D-$11 hold the metasprite tables. These are two levels of 24-bit pointer tables and then frames. Each bank ends in `$FF` padding.
- Banks $2B-$2F hold uncompressed tiles read by DMA records. Bank $2F also holds an animation table at $2F:A000.

The headers need a 24-bit pointer inside a record, so `record_pointers` gets a `long` flag (Task 2). Two research waves type the graphics banks (Tasks 3 and 4). For the sound data:
- `config/spc.yaml` gets a `layout` per payload (Task 5). It types big-endian and little-endian sound-RAM pointers as expressions over ROM labels, so they stay right when a bank moves.
- A research wave fills in the layouts (Task 6).

Every boundary from $1A to $2A is crossed by a stream, and the decompressor carries Y into the bank byte the way `apu_upload` does. So the 2h cascade can grow from one hop to a chain that ends in $2A's padding (Task 7). Task 8 proves the shifts.

**Tech Stack:** Python 3.12 + pytest, asar 1.91.

**Spec:** `docs/superpowers/plans/2026-12-12-mega-man-x-decomp.md`, Phase 2 milestone 2 ("Data is typed": graphics, tilemaps, palettes and SPC700 audio go out as files under `assets/`; a shift anywhere still boots).

## Global Constraints

- Target ROM sha1 `c65216760ba99178100a10d98457cf11496c2097`. Every commit keeps `python tools/check_build.py` printing `MATCH c65216760ba99178100a10d98457cf11496c2097`.
- The ROM, `asm/`, `build/`, `assets/`, `*.cdl` and Mesen logs are never committed.
- Never work on `main`. The branch is `feature/phase2i-graphics-and-music`, stacked on `feature/phase2h-cascade-stage-banks` (218f299). Git work is done by a Sonnet agent.
- Test-driven for every tool change, with new tests run red first. Research tasks are gated by `check_build` MATCH and the report numbers. They run on Opus and do not commit; a Sonnet agent commits after review.
- No code comments or docstrings. Explanations go in `docs/`.
- No new dependency without the user's approval in chat. pytest-xdist is not added.
- check_build counts must not get worse:
  - raw jumps 0, raw table words 0, raw indirect 0
  - raw data refs at most 22, spc raw branches 0
  - data table words at least 1,100, long data table words at least 333, data pointer immediates at least 87
  - 65816 code bytes at least 192,568, spc code bytes at least 2,518
  - The research tasks raise the floors; each pins its new numbers in `tests/test_check_build.py`.
- The 18 shifted ROMs keep their sha1s unless a task explains a change that is still a valid shift:
  - `build/shifted.sfc` 0ac61378
  - `_00` afdcece7, `_02` bf269192, `_03` 39258143, `_04` 1c5ae755, `_05` d67d9831
  - `_07` fe879dd8, `_08` aaade9c0, `_09` 30bb9ac0, `_0A` 5c1e2189, `_0B` ba23060a, `_0C` ed706cc8
  - `_12` e75d681f, `_15` 2dbf733b, `_16` 3a10f5c6, `_17` 35aa6921, `_18` b49e7f9c, `_19` 1bfaf863
  - Typing data or sound-RAM pointers changes asm, not bytes. A changed sha1 in Tasks 2-6 is a bug; stop and report it.
- Suite time: 72-79 s now, against a 70 s target. That miss is logged and accepted until the user approves pytest-xdist. No task may add more than about 3 s in total. New real shift builds go in the existing threaded `build_shifted` fixture. Report `--durations=15` and the suite time at the end of every tool task.
- Recomp code (PolyForm Noncommercial) may be read for comparison, never copied. Data Crystal and TASVideos text is never copied.
- Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **Stream ends that disagree with the game.** An asset boundary must be the exact byte after a stream. The decompressor at $00:B28F-$00:B2DD:
   - writes whole groups of 8 bytes, so a length that is not a multiple of 8 still reads its last full group;
   - takes literals high bit first;
   - crosses a bank at $FFFF.
   Test in Task 1.
2. **Long pointers lose the mirror bit.** Headers name banks $9A-$AA, the metasprite tables $8D-$91 and the animation table $AF. `dl` entries keep bit 7. Test in Task 2.
3. **Sound pointers with the wrong byte order or a wrong bank crossing.** The music track and sound-effect pointers are big-endian; the sample directory is little-endian. A pointer expression across a bank subtracts $8000 per bank crossed. Test in Task 5.
4. **A cascade through a bank that cannot cross.** Only two readers carry Y into the bank byte at $FFFF: `apu_upload` and the graphics decompressor. So only the `_a` part of an upload payload part or of a `gfx_compressed` stream may move into the next bank. A chain that meets code, untyped `db`, frames or a stage structure is refused, with a reason naming the bank. Test in Task 7.
5. **An insert at the start of a `_b` part.** That byte is the middle of one stream. It is refused even though it starts an asset. Test in Task 7.
6. **Asset count and time.** The phase adds about 800 small assets (185 graphics parts, 35 BRR parts, and the music tracks and sound effect sequences if Task 6 splits them). Every `check_build` writes them all, and every shift build reads them all. Task 6 reports the cost and falls back if it is more than 1 s.
7. **A bank that builds silently with untyped references.** Banks $2B-$2F may stay blocked, because the sprite tile entries in bank $05 add a run-time offset to their source word. A blocked bank must be refused without `--force`, not built wrong. Test in Task 8.

---

### Task 1: Graphics decompressor

Research (2026-12-17, scratch scripts on the real ROM):
- Five callers put a header number in $98 and call $00:B23C: $00:A6F3, $00:B0C4, $00:B309, $00:B3AF and $00:C5C5. $00:B23C starts the task at $00:B25B.
- The task reads three fields of the 5-byte header at $86:F6F7 + 5 × index:
  - the decompressed length (`LDA $F6F7,Y`, then `ADC #7` and `LSR` × 3, giving the group count);
  - the 16-bit address (`LDX $F6F9,Y`);
  - the bank (`LDA $F6FB,Y`).
- It writes the output to $7F:0000 + X, and stores the start offset in `$7F:8000` + 2 × index.
- Each group is a control byte and a fill byte. Then, for each of the 8 control bits, high bit first, a set bit takes the next literal byte and a clear bit writes the fill byte. After each read, `INY` / `BNE` / `LDY #$8000` / `INC $F7` moves to the next bank.
- So a stream's compressed size is 2 + popcount(control) per group, and its end can be found without decompressing.

**Files:**
- Create: `tools/gfx_decompress.py`, `tests/test_gfx_decompress.py`
- Modify: `CLAUDE.md` (Layout tools list, after the user approves; see Task 2 Step 5)

**Interfaces:**
- Produces: `GfxHeader(index: int, length: int, start: int)`, frozen. `start` is canonical (mirror bit cleared).
- Produces: `read_headers(rom, table, count) -> list[GfxHeader]`.
- Produces: `decompress(rom, start, length) -> tuple[bytes, int]`. It returns every byte the game writes, which is whole groups, and the canonical address after the last byte read. After $BB:FFFF the next byte read is $BB+1:8000.
- Produces: `stream_end(rom, start, length) -> int`. Same end as `decompress`, but by popcount only. The real-ROM test uses only this, so it stays well under 0.1 s.

- [ ] **Step 1: Write the failing tests.**

```python
def test_clear_control_bits_repeat_the_fill_byte():
    assert decompress(_rom(b"\x00\xAA"), 0x008000, 8) == (b"\xAA" * 8, 0x008002)

def test_set_control_bits_take_literals_high_bit_first():
    assert decompress(_rom(b"\xA0\x00\x11\x22"), 0x008000, 8)[0] == bytes([0x11, 0, 0x22, 0, 0, 0, 0, 0])

def test_length_rounds_up_to_whole_groups():
    assert decompress(_rom(b"\x00\x01\x00\x02"), 0x008000, 9) == (b"\x01" * 8 + b"\x02" * 8, 0x008004)

def test_stream_reads_across_a_bank_at_ffff():
    assert decompress(_two_banks_with_stream_at(0x00FFFF), 0x00FFFF, 8)[1] == 0x018001

def test_stream_end_matches_decompress():
    assert stream_end(rom, start, n) == decompress(rom, start, n)[1]

def test_read_headers_clears_the_mirror_bit():
    assert read_headers(_rom(b"\x40\x0D\x00\x80\x9A"), 0x008000, 1) == [GfxHeader(0, 0x0D40, 0x1A8000)]

def test_real_rom_streams_tile_banks_1a_to_2a(rom):
    assert spans[0][0] == 0x1A8000 and all(a[1] == b[0] for a, b in zip(spans, spans[1:]))
    assert spans[-1][1] == 0x2AF909 and len(spans) == 169 and len(crossing) == 16
    assert rom[snes_to_pc(0x2AF909):snes_to_pc(0x2AFFFF) + 1] == b"\xFF" * 1783
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Full suite (report time and `--durations=15`), check_build MATCH.**
- [ ] **Step 5: Commit, including this plan file.**

### Task 2: Long record pointers

The 169 headers are records: a length word, then a 24-bit pointer at offset 2. The DMA records in bank $06 are 7 bytes: size, VRAM address, then a 24-bit source at offset 4. `long_data_tables` has stride 3 only, and `record_pointers` is 16-bit with a fixed bank. So `record_pointers` gets `long: true`.

**Files:**
- Modify: `tools/hints.py`, `tools/trace.py`, `tools/validate_hints.py`, `tools/emit_data.py`, `tools/emit.py`, `CLAUDE.md` (Hint keys), `docs/systems/data_tables.md`
- Test: `tests/test_hints.py`, `tests/test_validate_hints.py`, `tests/test_emit.py`, `tests/test_shift_build.py`, `tests/test_check_build.py`

**Interfaces:**
- Produces: `RecordPointers(..., long: bool = False)`. With `long: true` the hint takes no `bank`. The pointer is 3 bytes at `offset`, and `count`, `end` or `end_byte` work as before.
- Produces: the emitter writes the pointer as `dl label` or `dl label|$800000`, and the other record bytes as `db`. A target that is the exact start of an asset gets the asset's label.
- Produces: `validate_hints` reports, for long records:
  - `bad_target` below $8000 or outside the ROM
  - `target_in_code`
  - `target_in_table`, with the same exemptions as `long_data_tables`
  - `table_overlap`, through the Phase 2h owners, with kind `record`
- Produces: long record words are counted in `long data table words`.
- Produces: the shift classifier adds a 3-byte `long_record_pointer` item per record, judged by file offset, so a target moved from $BB:FFFF to $BB+1:8000 counts as grown by one.

- [ ] **Step 1: Write the failing tests.**

```python
def test_long_record_pointers_parse():
    assert hints.record_pointers == [RecordPointers(0x068000, 5, 2, None, count=2, long=True)]

def test_long_record_pointers_refuse_a_bank_key():
    with pytest.raises(ValueError, match="long record_pointers take no bank"): ...

def test_long_record_pointer_emits_dl_and_keeps_the_mirror_bit(tmp_path):
    assert "dl data_028000|$800000" in text and assemble(out / "main.asm") == rom

def test_long_record_pointer_into_code_is_reported():
    assert [p.kind for p in problems] == ["target_in_code"]

def test_long_record_pointer_below_8000_is_a_bad_target():
    assert [p.kind for p in problems] == ["bad_target"]

def test_long_record_words_count_as_long_data_table_words(tmp_path):
    assert emitted.long_data_table_words == 2

def test_classifier_explains_a_long_record_word_that_crossed_a_bank():
    assert grown == {"long_record_pointer": 1} and not bad
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.** The committed hints do not change in this task.
- [ ] **Step 4: Full suite (time), check_build MATCH with `long data table words: 333`, validate_hints clean, the 18 sha1s unchanged.**
- [ ] **Step 5: Commit. The `CLAUDE.md` Hint keys line gets `long` in the `record_pointers` entry, and the Layout tools list gets `gfx_decompress`. These only document the new key and tool, as in every earlier phase. Tell the user at the end of the phase.**

### Task 3: Research wave 11 — compressed graphics banks $1A-$2A

This is a research task on Opus with no commits by the researcher. A Sonnet agent commits after review.

Survey (2026-12-17):
- The headers are $86:F6F7-$86:FA43: 169 records of 5 bytes. The banks are $9A-$AA, and all 169 starts are distinct.
- The streams tile $1A:8000-$2A:F908 with no gap: 555,273 bytes, which decompress to 719,808 bytes.
- 16 streams cross a bank, one at each boundary from $1A/$1B to $29/$2A. No stream spans three banks.
- Bank $1B holds a single stream start, at $1B:B952.
- The first stream start in each bank (the insert site Task 8 uses) is:
  - $1A:8000, $1B:B952, $1C:9BB6, $1D:D8AD, $1E:840F, $1F:81EE
  - $20:96B5, $21:8A86, $22:870A, $23:9916, $24:816D, $25:ADF6
  - $26:81E5, $27:812A, $28:8BB3, $29:93C9, $2A:82BC
- $2A:F909-$2A:FFFF is 1,783 bytes of `$FF`.
- The raw operands $00:B275, $00:B284 and $00:B289 stay raw. Their data bank waits for the Mesen trace, and typing the table does not change them.

**Files:**
- Modify: `config/hints.yaml`, `config/assets.yaml`, `symbols/rom.txt`, `tests/test_check_build.py`, `docs/systems/bank_06.md`, `docs/systems/shift_blockers.md`, `docs/HISTORY.md`
- Create: `docs/systems/graphics_banks.md`

- [ ] **Step 1:** Prove the header count of 169:
  - the largest index any caller stores to $98, from the stage graphics records at $86:ACEE, the graphics lists and the direct stores;
  - the next structure after $86:FA43.

  Add `{start: "$06:F6F7", stride: 5, offset: 2, count: 169, long: true}` and the name `gfx_stream_headers`. Run validate_hints.
- [ ] **Step 2:** Prove with `stream_end` that every stream ends where the next starts. Then add the assets:
  - one asset per stream, `gfx_NN` with NN the header index in hex, of kind `gfx_compressed`;
  - the 16 crossing streams split into `gfx_NN_a` and `gfx_NN_b` at the bank boundary (185 parts);
  - each stream start label named `gfx_NN` in `symbols/rom.txt`.
  
  The `$FF` run in $2A stays `db`.
- [ ] **Step 3:** List every other possible reference into $1A-$2A:
  - long operands and `[dp]` bank bytes;
  - the `#$9A`-`#$AA` immediates in banks $00-$08 (31 sites; most are high bytes of 16-bit values);
  - DMA source banks and `MVN`/`MVP` sources;
  - untyped 3-byte values with a bank of $9A-$AA in the `db` runs of banks $00-$08.
  
  Each is either a pointer (type it) or a constant (give the reason). Expected: only the headers.
- [ ] **Step 4:** Write `docs/systems/graphics_banks.md`:
  - the decompressor and the format;
  - the header table and its callers;
  - `$7F:8000` (the buffer offset per stream), which `object_queue_sprite_tiles` reads at $04:8FEF;
  - a map of $1A-$2A and the shift verdicts. Expected: $2A shifts directly by its padding, and $1A-$29 shift only by a cascade chain (Task 7).
  
  Update `bank_06.md` ($F6F7 is typed) and `shift_blockers.md`. Add a dated HISTORY line.
- [ ] **Step 5:** pytest (report the time), check_build MATCH, validate_hints clean. Expected: `long data table words: 502` (333 + 169), with every other count unchanged and the 18 sha1s unchanged. Pin the new count in `tests/test_check_build.py`. Report how long `check_build` takes before and after.

### Task 4: Research wave 12 — sprite banks $0D-$11 and tile banks $2B-$2F

This is a research task on Opus with no commits by the researcher. A Sonnet agent commits after review.

Survey (2026-12-17):
- **Metasprites.** The sprite builder ($00:D582, DB $8D) reads `$8D:8000` with X = 3 × (+$16 & $FF) at $00:D6E2/$00:D6E8, which gives a 24-bit pointer in $1C-$1E.
  - It indexes that pointer by 3 × (+$17 & $7F) for a frame pointer in $18-$1A.
  - It reads the frame with `[$18],Y`: a piece count, then 4 bytes per piece.
- `$8D:8000` has 176 entries, because its first target is $8D:8210. They point to 176 lists that fill $8D:8210-$8D:AA56 with 3,437 long words. The lists point to 3,143 distinct frames in banks $8D-$91.
- Frames run from $8D:AA57 to the padding of each bank and never cross a bank. A frame is 1 + 4n bytes, and the gaps between frame starts agree everywhere but the four bank ends.
- The trailing `$FF` runs are 54 bytes in $0D, 32 in $0E, 28 in $0F, 29 in $10 and 4,263 in $11.
- **Animations.** $04:8F07 reads `$AF:A000` with the same index (+$16 × 3). It has 176 entries; the first target is $AF:A210.
  - The entries point to 157 distinct structures at $2F:A210-$2F:E98F. Each is a table of 16-bit offsets from its own start, read with `LDA ($14),Y` / `ADC $14`.
  - $2F:E990-$2F:FFFF is 5,744 bytes of `$FF`, and $2F:8000-$2F:9FFF looks like tiles.
- **Tiles in $2B-$2F.** They are read by DMA:
  - 7-byte records (size, VRAM address, source word, source bank) in the lists from `$86:98C5`, which name banks $AB-$AF and are read at $00:8A87;
  - the sprite set frame entries in bank $05, read by `object_queue_sprite_tiles`. Their source bank comes from the entry ($AD, $AE, $AF, $8C or $7F), and the source word gets the `$7F:8000` buffer offset of the object's stream added at run time.
  
  `LDA #$8000` at $00:8ACC is the second half of a DMA split at a bank end, not a pointer. The open `$0505` issue should say so.

**Files:**
- Modify: `config/hints.yaml`, `config/assets.yaml`, `symbols/rom.txt`, `tests/test_check_build.py`, `docs/systems/graphics_banks.md`, `docs/systems/bank_05.md`, `docs/systems/bank_06.md`, `docs/systems/shift_blockers.md`, `docs/ISSUES.md`, `docs/HISTORY.md`
- Create: `docs/systems/sprite_banks.md`

- [ ] **Step 1:** Prove the count of 176 for `$8D:8000` and `$AF:A000`: the largest +$16 any code stores, and the first target. Add both as `long_data_tables`, and the 176 lists as `long_data_tables` with counts ending at the next list start. Name them, for example `metasprite_table`, `metasprite_list_NN` and `sprite_anim_table`. The reads of `$8D:8002` and `$AF:A002` become `table+2`.
- [ ] **Step 2:** Give each frame start a label. Frames stay typed `db`: they are not assets, because the list words point at them and an asset may not hold a label inside it. Explain the four bank-end gaps. Add one `offset_tables` entry covering $2F:A210-$2F:E98F, unless each structure's end can be walked, in which case add one entry per structure.
- [ ] **Step 3:** For $2B-$2F, list every source that reads them: the DMA record lists from `$86:98C5`, the `$86:A116` records, the sprite set frame entries in bank $05, and any other DMA, long operand or `[dp]` bank byte. Then:
  - Type each fixed-format source run with `record_pointers` `long: true`.
  - Decide for each bank whether every reference is typed. A sprite set frame entry whose source word gets the `$7F:8000` offset is typed only if the offset is proved to be 0 for every object that uses a ROM bank. Otherwise the bank is blocked.
  - Split the plain tile ranges into assets, for example `tiles_2b8000` of kind `tiles`, only where a DMA record fixes both ends.
- [ ] **Step 4:** List every other possible reference into $0D-$11 and $2B-$2F, as in Task 3 Step 3. That includes `#$8C`-`#$91` and `#$AB`-`#$AF`, and the `LDA #$8D` at $07:9906. Each is a pointer or a constant, with the reason.
- [ ] **Step 5:** Write `docs/systems/sprite_banks.md`: the metasprite tables, the frame format with its reader, and the animation table. Extend `graphics_banks.md` with $2B-$2F, the DMA record format and a verdict per bank. Expected verdicts:
  - $0D-$11 shift by their padding;
  - $2F shifts if its DMA sources are all typed;
  - $2B-$2E are blocked by the sprite set entries unless Step 3 proves the offset.
  
  Update `shift_blockers.md`, `bank_05.md` and `bank_06.md`, and fix the `$0505` issue line. Add a dated HISTORY line.
- [ ] **Step 6:** pytest (time), check_build MATCH, validate_hints clean, the 18 sha1s unchanged. Expected `long data table words` is 502 + 176 + 3,437 + 176 = 4,291, plus any DMA records typed in Step 3. Pin the number.

### Task 5: SPC payload layouts

Every non-driver payload is one `incbin` today. To type the structures inside a payload without `base` (which would break at the bank crossings of `spc_common_samples`, `spc_music_1a` and `spc_sample_set_45_brr`), each sound-RAM pointer is written as an expression over ROM labels:

`$AAAA+target-spc_block_NAME`, with `-$8000*((target>>16)-(spc_block_NAME>>16))` added when the two labels are in different banks.

Here `$AAAA` and `spc_block_NAME` belong to the block that holds the target. The bytes stay the same wherever the bank moves.

**Files:**
- Modify: `tools/spc_trace.py`, `tools/extract_assets.py`, `tools/emit_spc.py`, `tools/emit.py`, `tools/shift_build.py`, `tools/check_build.py`, `docs/systems/sound.md`
- Test: `tests/test_spc_trace.py`, `tests/test_extract_assets.py`, `tests/test_emit.py`, `tests/test_shift_build.py`, `tests/test_check_build.py`

**Interfaces:**
- Produces: a `layout` key on a non-driver block in `spc.yaml`. It is an ordered list of items with an `at` sound-RAM address and a kind:
  - `pointers`: `count`, `order` (`le` or `be`). Each word is a sound-RAM address in the same upload chain, or 0, which stays numeric.
  - `directory`: `count` entries of a start word and a loop word, little-endian. Each start must be the start of a `brr` sample; each loop must lie in the same sample.
  - `records`: `stride`, `count`, optional `name`. Emitted as one `db` line per record under a label `<block>_<name>`.
  - `brr`: runs to the next item or the block end. It is split into one asset per sample, by walking 9-byte blocks to the end flag from every directory start that lands in it. The samples must tile the range exactly.
  - `split`: runs to the next item or the block end. It is cut into assets at every target of a `pointers` item.
  
  Bytes no item covers are an error.
- Produces: `spc_trace.SpcLayoutItem` and `load_spc_blocks` validation errors:
  - `layout item at $AAAA is outside block NAME`
  - `layout items at $AAAA and $BBBB overlap`
  - `BRR sample at $AAAA has no end block before $BBBB`
  - `pointer at $AAAA names $BBBB, which starts no item in upload NN`
- Produces: `extract_assets.spc_assets(blocks)` returns the sub-assets:
  - `<block>_brr_NN`, with NN the first directory index that uses the sample;
  - `<block>_part_AAAA`;
  - `<block>_track_AAAA`.
  
  A part that crosses a bank is split `_a`/`_b`. `check_payload_alignment` accepts any set of assets that tiles the payload with the layout items.
- Produces: `emit_spc` emits each item with a label per sound-RAM item start: the pointer expressions above, `db (expr)>>8&$FF,(expr)&$FF` for big-endian words, `label+$NN` for a loop word inside a sample, and `incbin` per part.
- Produces: `shift_build.crossing_payload` accepts any `<X>_a`/`<X>_b` pair where `<X>` is an asset inside a non-driver payload. The `_0A` cascade still finds `spc_music_1a`'s crossing part after the layouts land.
- Produces: `check_build` prints `spc pointer words: N` after `spc code bytes`.

- [ ] **Step 1: Write the failing tests.**

```python
def test_layout_items_parse_in_order():
    assert [i.kind for i in block.layout] == ["directory", "records", "brr"]

def test_layout_item_outside_the_block_is_an_error():
    with pytest.raises(ValueError, match="outside block"): ...

def test_layout_items_that_overlap_are_an_error():
    with pytest.raises(ValueError, match="overlap"): ...

def test_brr_item_splits_one_asset_per_sample():
    assert [a.name for a in spc_assets(blocks)] == ["spc_x_part_4700", "spc_x_brr_00", "spc_x_brr_01"]

def test_brr_sample_without_an_end_block_is_an_error():
    with pytest.raises(ValueError, match="no end block"): ...

def test_directory_word_emits_a_sound_ram_expression(tmp_path):
    assert "dw $4700+spc_x_brr_00-spc_block_spc_x" in text and assemble(out / "main.asm") == rom

def test_loop_word_inside_a_sample_uses_label_plus_offset(tmp_path):
    assert "+$1B" in loop_line and assemble(out / "main.asm") == rom

def test_big_endian_pointer_emits_the_high_byte_first(tmp_path):
    assert "db ($0DB0+spc_m_track_0DC0-spc_block_spc_m)>>8&$FF" in text and assemble(out / "main.asm") == rom

def test_pointer_to_a_target_across_a_bank_subtracts_8000_per_bank(tmp_path):
    assert "-$8000*((" in line and assemble(out / "main.asm") == rom

def test_crossing_payload_accepts_a_layout_part():
    assert crossing_payload(lines, next_lines, blocks) == ("spc_m_track_0E10_a", "spc_m_track_0E10_b")

def test_check_build_prints_spc_pointer_words():
    assert out.index("spc code bytes:") < out.index("spc pointer words:")
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.** `config/spc.yaml` does not change in this task. `extract_assets --from-spc` still writes today's 81 SPC assets.
- [ ] **Step 4: Full suite (time), check_build MATCH with `spc pointer words: 0`, the 18 sha1s unchanged.**
- [ ] **Step 5: Commit.**

### Task 6: Research wave 13 — sound driver data structures

This is a research task on Opus with no commits by the researcher. A Sonnet agent commits after review.

Survey (2026-12-17):
- `spc_common_samples` (sound RAM $4700-$C22D) is:
  - the sample directory: 43 entries, $4700-$47AB;
  - the instrument table: 43 records of 6 bytes, $47AC-$48AD. Each record is SRCN, ADSR1, ADSR2, GAIN, then a 16-bit pitch value; the driver at $0974-$097F multiplies by 6 and adds `#$AC`/`#$47`.
  - BRR from $48AE to the block end, tiled exactly by 23 samples. The last is entry $2A at $B817-$C22D.
  
  Entries $1B-$23 point at the placeholder sample $AB5D. The sample sets overwrite entries $1E-$23 and instruments $1E-$23.
- Each of the nine sample sets ($40-$48) has a directory block (1-2 entries) and an instrument block (1-2 records). Its BRR block is tiled exactly by its samples: 10 samples in all, with two directory entries sharing a start in sets $40, $42, $43 and $48.
- Two samples cross a bank:
  - the common sample $887D-$9266 crosses at sound RAM $90AE ($0A:8000);
  - the set $45 sample crosses at $0C:8000.
- `spc_sound_effects` ($1C00) is:
  - a count byte $B1 (177) and one more byte;
  - 177 big-endian pointers at $1C02. The first is $0000, and the second, $1D64, is where the table ends.
  - the sequences.
- Every music block ($0DB0) starts with 8 big-endian track pointers. All 384 of them in the 48 songs point inside their own block. Uploads $31-$3F are 8 one-byte tracks of $17.
- The music opcode handlers are at $08E9. Whether some opcodes take a sound-RAM address (jumps, loops, calls) is not known yet.

**Files:**
- Modify: `config/spc.yaml`, `config/assets.yaml` (through `python -m tools.extract_assets --from-spc`), `symbols/rom.txt` if any ROM name is needed, `tests/test_check_build.py`, `docs/systems/sound.md`, `docs/HISTORY.md`, `docs/ISSUES.md`

- [ ] **Step 1:** Prove each structure from the driver: the code that reads the directory (DSP DIR = $47), the instrument table, the sound effect table ($1C00/$1C01/$1C02) and the track pointers at $0DB0. Name the routine and the instruction for each.
- [ ] **Step 2:** Add the layouts:
  - `spc_common_samples`: `directory` 43, `records` stride 6 count 43 `instruments`, `brr`;
  - each sample set: `directory`, `records`, `brr`;
  - `spc_sound_effects`: `records` 2 bytes, `pointers` 177 `be`, `split`;
  - each music block: `pointers` 8 `be`, `split`.
  
  Run `--from-spc` and check_build.
- [ ] **Step 3:** Measure `check_build` and the full suite before and after, then decide:
  - If the track and sound-effect splits add more than 1 s, keep those payloads as one `split` with no cut. Their pointers then stay numbers, written as `label+$NN` of the whole part.
  - Keep the sample split either way.
  
  Report the numbers.
- [ ] **Step 4:** Find the opcode argument lengths (the table near $0896 or $0B03 and the handlers at $08E9), and list every opcode that takes a sound-RAM address. Do not type these here; record them in `sound.md` and log an open issue. Answer the open questions in `sound.md` that the layouts settle, for example the table sample sets write at $4860, which is instruments $1E-$1F.
- [ ] **Step 5:** pytest (time), check_build MATCH. `spc code bytes: 2518` is unchanged. Pin `spc pointer words: N`. Expected without the fallback: 675. That is 86 for the common directory (43 entries × 2 words), 28 for the sample set directories (14 entries), 177 for the sound effect table and 384 for the music tracks. The 18 sha1s must be unchanged; rebuild `_09`, `_0A`, `_0B` and `_0C` to check.

### Task 7: Cascade chains, `_b` refusal and the hitbox half-pair scan

Banks $1A-$29 have no free byte, and each ends in the `_a` part of a crossing stream. An insert in $BB moves one byte into $BB+1, which then has no free byte either, and so on until $2A gives up a padding byte. The 2h cascade does one hop and only for upload payloads.

The carry-over from `docs/ISSUES.md`: the half-pair scan covers only bank $05 targets. The 29 hitbox pointers stored as `LDA #lo`/`STA $20`, `LDA #hi`/`STA $21` are listed in `bank_06.md` but not checked by any test. Typing them waits for the same proof as the 378 hitbox immediates (D is an object slot), so this task only makes the scan find exactly those 29.

**Files:**
- Modify: `tools/shift_build.py`, `tests/test_shift_build.py`, `README.md` (the cascade paragraph), `docs/systems/shift_blockers.md`, `docs/systems/bank_06.md`, `docs/ISSUES.md`
- Test: `tests/test_shift_build.py`

**Interfaces:**
- Produces: `shift_build.crossing_asset(lines, next_lines, spc_blocks, assets) -> tuple[str, str] | None`. It replaces `crossing_payload` and accepts a pair whose stem is inside a non-driver payload or is an asset of kind `gfx_compressed`.
- Produces: `shift_build.cascade_chain(bank_lines: list[list[str]], index, parts: list[tuple[bytes, bytes]]) -> Cascade | None`. It inserts in `bank_lines[0]`, moves one byte per hop, and trims the first bank in the chain that has padding or chain filler. It does nothing past that bank.
- Produces: new refusals:
  - `cascade from bank $BB stops at bank $CC: its last bytes are not a bank-crossing asset`
  - `cascade from bank $BB found no free byte by bank $CC`
  
  The Phase 2h rules (`--force` for a refused bank, offset table at a bank start) apply to every bank in the chain.
- Produces: `--at` on the first byte of an `<X>_b` asset is refused with `inside bank-crossing asset <X>`.
- Produces: the test helper `_field_half_pairs(real_check, low_field)`. It finds `LDA #`/`STA` pairs stored to `low_field` and `low_field + 1` (direct, or absolute X), and `HITBOX_HALF_PAIRS` lists the 29 `LDA #lo` addresses from `bank_06.md`.

- [ ] **Step 1: Write the failing tests.** The synthetic tests build three banks with `gfx_compressed` streams crossing 1→2 and 2→3, and padding in bank 3.

```python
def test_cascade_passes_through_a_bank_that_ends_in_a_crossing_stream(tmp_path):
    assert built == rom[:pc] + b"\x00" + rom[pc:pad] + rom[pad + 1:]
    assert built[snes_to_pc(0x038000)] == rom[snes_to_pc(0x038000) - 1]

def test_cascade_refused_when_a_middle_bank_ends_in_plain_data(tmp_path):
    assert not result.ok and "stops at bank $02" in result.reason

def test_cascade_refused_when_no_bank_in_the_chain_has_a_free_byte(tmp_path):
    assert not result.ok and "found no free byte by bank $03" in result.reason

def test_crossing_asset_accepts_only_upload_parts_and_compressed_streams():
    assert crossing_asset(lines_tiles, next_lines, blocks, assets) is None

def test_insert_at_the_start_of_a_b_part_is_refused(tmp_path):
    assert not result.ok and "inside bank-crossing asset gfx_0d" in result.reason

def test_cascade_into_a_refused_middle_bank_needs_force(tmp_path, monkeypatch):
    assert not result.ok and forced.ok

def test_real_rom_bank_six_hitbox_half_pairs_are_the_listed_29(real_check):
    assert {lo for hi, lo in _field_half_pairs(real_check, 0x20)} == HITBOX_HALF_PAIRS
```

  `test_real_rom_shift_bank_0a_cascades_into_0b` must still pass unchanged.
- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Full suite (time), check_build MATCH. Rebuild `_0A` and `_0B` and confirm 5c1e2189 and ba23060a.**
- [ ] **Step 5: Update the README cascade paragraph and `shift_blockers.md`. Change the half-pair issue line to "scanned (29), typing waits for the hitbox proof". Commit.**

### Task 8: Shift proofs for the graphics and sprite banks

**Files:**
- Modify: `tests/test_shift_build.py`, `tools/shift_build.py` (the refusal list), `README.md`, `docs/systems/shift_blockers.md`, `docs/systems/graphics_banks.md`, `docs/systems/sprite_banks.md`, `docs/ISSUES.md`, `docs/HISTORY.md`
- Test: `tests/test_shift_build.py`

**Interfaces:**
- Consumes: the hints and assets from Tasks 3, 4 and 6, and `cascade_chain` from Task 7.
- Produces:
  - `GRAPHICS_BANKS`: $0D-$11, $1A-$2A, and the banks of $2B-$2F that Task 4 found fully typed.
  - `GROWN_INTO[bank]`: the exact classifier counts per bank.
  - `SAMPLE_GRAPHICS_BANKS = [0x0D, 0x1A, 0x2A]`, plus $2F if it is shiftable. These are built in `build_shifted`. Every other graphics bank is skipped unless `MMX_SHIFT_ALL=1` is set, so the suite grows by at most 3-4 builds.
- Produces: `_site` for a graphics bank:
  - $BB:8000 for $0D-$11 and $1A;
  - the first stream start (Task 3's list) for $1B-$2A;
  - the first asset start for a tile bank.
  
  A data byte `$00` is inserted.
- Produces: `shift_build` refuses each bank Task 4 left blocked, unless `--force`, with a reason that names the untyped references. It works like bank $06's refusal.
- Produces: `build/shifted_BB.sfc` for every bank in `GRAPHICS_BANKS`, with the sha1s in HISTORY.

- [ ] **Step 1: Write the failing tests.**

```python
@pytest.mark.parametrize("bank", GRAPHICS_BANKS)
def test_real_rom_shift_each_graphics_bank(rom, real_check, first_placed, shifted, bank):
    assert grown == GROWN_INTO[bank] and not bad and not unexplained and not missed

def test_real_rom_bank_1a_cascade_moves_one_byte_into_every_bank_to_2a(rom, shifted):
    assert all(built[snes_to_pc(b << 16 | 0x8000)] == rom[snes_to_pc(b << 16 | 0x8000) - 1] for b in range(0x1B, 0x2B))
    assert built[snes_to_pc(0x2AFFFF)] == 0xFF and built[snes_to_pc(0x2B8000):] == rom[snes_to_pc(0x2B8000):]

def test_real_rom_sprite_bank_frames_keep_their_bank(rom, real_check, shifted):
    assert all(new >> 16 == old >> 16 for old, new in moved_list_words(0x0D))

@pytest.mark.parametrize("bank", BLOCKED_GRAPHICS_BANKS)
def test_real_rom_blocked_graphics_bank_is_refused_without_force(tmp_path, rom, bank):
    assert not result.ok and "untyped" in result.reason
```

- [ ] **Step 2: Run them; they fail.**
- [ ] **Step 3: Fix each gap, test first for any tool change.** A bank that cannot be proved leaves `GRAPHICS_BANKS`, with its reason in `graphics_banks.md` or `sprite_banks.md`.
- [ ] **Step 4: Full suite (time), and once more with `MMX_SHIFT_ALL=1`.** Check:
  - check_build MATCH;
  - build every `build/shifted_BB.sfc` with `python -m tools.shift_build --at '$BB:AAAA' --out build/shifted_BB.sfc`;
  - report the sha1s and the classifier counts;
  - confirm the 18 older sha1s.
- [ ] **Step 5: README.**
  - Fix the "Relocation check" list, where the file table and two paragraphs cut steps 1 and 2 apart and step 3 holds a second table. Keep steps 1-4 one numbered list, and move the file table, the `--at` rules and the play list into sub-sections after it.
  - Add one row per new file, grouped by bank range where the command differs only in the bank.
  - Add to the play list: the intro stage and one stage select level for $1A-$2A (watch the stage tiles, the boss and the weapon get screen), and Mega Man's poses and the enemies for $0D-$11.
  - Update `shift_blockers.md`, add a HISTORY line, and close or open issues. Commit.

## After this plan

- Import the user's Mesen log. Bank $06 leaves the refusal list only if every yield-dependent ref is verified with no contradictions; then type the 29 hitbox half pairs and the 378 hitbox immediates.
- Type the music opcodes that take a sound-RAM address (Task 6 Step 4).
- A decompressed-graphics export (`extract_assets --decompress`) if Phase 3 needs viewable tiles.
- Ask the user about merging the stacked Phase 2 branches, then plan Phase 3.

## Your part (in parallel)

- Boot the new shifted ROMs: $0D-$11 (watch Mega Man and the enemies for broken poses), then $1A, $2A and any other bank in the README table (watch the stage tiles, the boss intro and the weapon get screen). The eighteen older files still wait to be booted too.
- Run `tools/mesen/db_trace.lua` (README "Data bank trace") and send the log path.
- Decide on pytest-xdist; the suite is over its 70 s target without it.
