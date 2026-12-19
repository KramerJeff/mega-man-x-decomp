# Data tables and bank $01 references

This page lists the tables and stored addresses that point into bank $01, and every reference into bank $01 that the emitted asm still writes as a number. The goal (Phase 2c) is that one routine in bank $01 can grow by one byte, with the free space at the end of the bank shrinking by one, and the ROM still runs. Anything that holds a bank $01 address as a plain number breaks that, if the address is after the inserted byte.

Wave 5 (2026-12-13) found no pointer table and no immediate that needs a new hint. It found one emitter gap that breaks a shift: the operands of the 131 `JMP (table,X)` / `JSR (table,X)` instructions in bank $01 (see "Still hard-coded").

## What bank $01 holds

Bank $01 is code (31,433 bytes), its own jump tables, seven short unreached code fragments written as `db`, and $FF padding at the end. It holds no data that other code reads, apart from four tamper checks that read its own code bytes (below).

## References that are already labels

| Kind | Count | How it is emitted |
| --- | --- | --- |
| Jump tables inside bank $01 (61 hinted, 70 found automatically) | 131 tables, 547 entries | `dw code_01xxxx` |
| `JSL`/`JML` into bank $01 from other banks | 78 from bank $00, 3 from bank $02 | `jsl.l name\|$800000` |
| `JSR`/`JMP`/branches inside bank $01 | all | labels |
| Object type tables ($00:F320-$00:F8DD) | 8 tables | they point at the 5-byte stubs in bank $00, whose `JSL` is a label |
| Long reads of code bytes (tamper checks) at $01:943C, $01:960C, $01:995A, $01:995E | 4 | `cmp.l code_018544`, `lda.l code_018544+1`, `lda.l code_01853D`, `cmp.l code_019674` |

No table outside bank $01 has bank $01 entries, and no `code_pointers` hint into bank $01 is needed.

## Why no immediate is a bank $01 code address

A 16-bit immediate can only act as a code address if some code jumps through it. The traced code has no `JMP (abs)`, no `JML [abs]`, no `PER`, no push followed by `RTS` or `RTL`, and no writes to the stack with `n,S`. Every `PEA` pushes a data bank (`$8685`, `$867E`, `$867F`, `$8684`) or a direct page (`$0000`, `$0BA8`, `$0E68`, ...). All 673 indirect jumps are `JMP`/`JSR (abs,X)`; 672 have typed tables and the last is the scheduler's `JMP ($32,X)` in bank $00, whose tasks are all in bank $00.

The 16-bit immediates in bank $01 code that fall inside bank $01's address range are either masks and constants (`ORA #$FF00`, `AND #$8000`, `LDX #$FE88` and the like) or object-field values: speeds stored to +$1A/+$1C and pointers stored to +$20, +$27, +$31 and +$38. They are read with DB $86 (or $85), so they point into banks $06 and $05. See "Field pointers and speeds" in `objects.md`.

## Data bank

The data bank is $86 almost everywhere (set in `reset_init`). Every `PLB` in traced code takes its value from one of: `PEA $86xx` (DB $85, $7E, $7F or $84), `LDA #$7E`/`#$7F`/`#$84`/`#$85`/`#$86`/`#$8D`/`#$AF`/`#$00` then `PHA`, `LDX #$7F` then `PHX`, `PHK` in the NMI and IRQ handlers (bank $80), an `MVN`/`MVP` destination ($00 or $7F), a saved `PHB`, the bank byte of the animation table at $AF:A000 (always $AF), or `$1FAF`, which is the bank byte of a stage pointer ($92-$99). No path sets DB to $01 or $81, so no absolute data read can land in bank $01. Before the yield rule, the 22 reads with unknown DB were in the scheduler tasks in bank $00 ($00:B0AE-$00:B4C8) and in $02:8021/$02:8026; whatever their DB, it is not $01 or $81.

No `MVN`/`MVP` has bank $01 or $81 as its source (sources are $86, $7F, $8C and $00).

### Data bank after a call

The tracer gives every called routine a data bank exit summary. It walks the routine from its entry with a symbolic entry bank and collects the bank at each `RTS` and `RTL`. A call or `JMP` into another routine uses that routine's summary, and the summaries are iterated until they stop changing (a recursive routine starts with no exits and grows). The caller's bank after a call is then:

- its own bank, when every exit still holds the entry bank ("keeps");
- the callee's bank, when every exit agrees on one value set inside the callee. Banks below $40 and their $80 mirror count as the same value ($7E and $FE do not);
- unknown, when the exits disagree for this caller (for example one exit sets $7E and another keeps the caller's $86), or when an exit takes its bank from a `PLB` of an unknown value.

A path that does not return is dropped, not made unknown: a `PLB` on an empty tracked stack (the routine pops a byte its caller pushed, as the early abort at $00:D765 does through $00:D5DC), a call to an address that is not decoded code, and a routine with no reachable exit. A caller keeps its own bank after a call that never returns. The summaries are in `CodeMap.callee_db_exit`; `CodeMap.callee_db_exits` holds the full exit sets.

Why the strict rule cannot be used without a gate on it: an unknown bank after one call flows into every routine that shares a helper with the caller, because each routine has one merged entry bank. The first version collapsed known banks from 83,718 to about 2,500 and raised raw data refs from 25 to 791. The root was the dead handler `obj_1d08_0a_lock_camera` ($01:FEBB) chained to the main loop.

### Data bank after a yield

A task yields by calling `task_yield` ($00:8100), `task_sleep` ($00:810C) or `task_yield_if_frame_over` ($00:8121, whose yield path at $00:8127 jumps to $00:8099 and reaches `TXS` at $00:809E). Those routines push X, Y and P only; `task_scheduler_resume_task` pulls them back. The scheduler loop ($00:8099-$00:80F7) never sets the data bank. So when a task resumes it sees whatever bank the task that ran just before it had when it yielded, not its own.

The tracer models this. In a routine walk a `TCS` or `TXS` is a yield site: the bank there is recorded as a site value and the routine's exit is a symbolic "yield bank". `CodeMap.yield_db` is the join of the bank at every yield site in the program (site values of callers resolve through their callers' banks). After a call that yields, the caller's bank is `yield_db`, not its own. A routine that sometimes returns at once (`task_yield_if_frame_over`) gives the join of the caller's bank and `yield_db`.

The soft reset is not a yield. `play_in_game` jumps to the reset code (`JML $808016` at $00:9B82), which reaches `TXS` at $00:8060. `CodeMap.reset_path` holds the instructions reached from the reset vector up to its first `TCS`/`TXS`; in a routine walk a `JMP` or `JML` into that set never returns, so it adds no yield site.

The tracer keeps two views of the bank. `CodeMap.data_bank` is the strict view: after a yield the bank is `yield_db`. The keep view assumes a yield keeps the caller's bank, as the tracer did before; `CodeMap.keep_data_bank` holds its bank for every instruction where the keep view is known and differs from the strict view, and `CodeMap.yield_dependent` is the subset where the strict view is unknown. On the real ROM the two are the same 81,328 instructions. The old-rule pass reuses every routine summary that cannot reach a yield, so it costs under a second.

Data labels are emitted from the keep view (`keep_data_bank` where present, else `data_bank`). So every data label on a yield-dependent read assumes the bank survives the yield. `check_build` prints `yield-dependent refs: N`, the absolute data operands in `keep_data_bank` that get a data label this way, and `yield-dependent refs by bank:` with the bank each one points into; `docs/COVERAGE.md` has the same rows. The mapping is `Emitted.yield_dependent_ref_banks`. A bank that yield-dependent refs point into must not be shifted until those refs are verified. If the trace below shows a bank other than $86 at some resume, the bank those reads would then hit is at risk too and must not be shifted either until checked.

RAM and hardware operand names use the keep view too. Of the 4003 RAM and 370 hardware operands named, 3714 and 194 get their bank only from the keep view (`ram operands yield-dependent` and `hardware operands yield-dependent` in `check_build`). A low-RAM name ($0000-$1FFF) is the same for $7E and every system bank ($00-$3F, $80-$BF), so any of those after a yield is right; it would be wrong only if the resumed bank were $7F, which selects the other 8K of WRAM. Hardware names need a system bank, and a yield into $7E would leave the operand wrongly named. Named operands assemble to the same bytes either way, so a wrong bank costs a misleading name, not a mismatch.

A `data_banks` hint still forces the bank at its instruction, so a hint just after a yield call restores a bank by hand. Such a hint is allowed only where the code proves the bank: a `PHK`/`PLB`, `LDA #$xx`/`PHA`/`PLB`, `PEA`/`PLB` or a call whose summary returns a value between the yield and the read (the tracer finds all of these itself, so none needs a hint), or a task that the code proves is always resumed after a site with a known bank. A hint that only restates "the bank survived the yield" is not allowed.

Result on the real ROM: `yield_db` is unknown. Of the 267 calls that can yield, 23 still yield with an unknown bank even if every yield is assumed to come back with $86: the direct yields at $00:898F, $00:89B1, $00:B0C7, $00:B2D0, $00:B3B2, $00:B46C, $00:B4BF, $00:B58C and $00:E9C9, and 14 calls through dispatch routines that reach them ($00:89C9, $00:89DB, $00:8C58, $00:8C66, $00:90C0, $00:94DB, $00:99B7, $00:9BDA, $00:9C53, $00:A641, $00:A715, $00:ABA3, $00:C42E, $00:E6B3). In the strict view instructions with a known bank fall from 83,926 to 2,598; 81,328 instructions are yield-dependent. 767 data reads are yield-dependent refs, all into bank $06 (keep-view bank $86). With labels from the keep view, raw data refs stay at 22 and the asm is unchanged; in the strict view they would be 789 and 532 data labels in bank $06 would be lost.

Evidence that the bank survives a yield: `reset_init` sets $86 and almost every routine that changes the bank restores it; under the keep view all 767 yield-dependent reads land in bank $06, where the game keeps its other tables. Evidence against: the scheduler does not save or set the bank, $00:B58C yields with the stage bank ($92-$99, a `PLB` at $00:B830 from $1FAF), and the other unknown yield sites above could leave any bank for the next task. No code the tracer cannot see fixes the bank after a yield, so no `data_banks` hint was added.

How to verify: run `tools/mesen/db_trace.lua` in Mesen2 and import its log (README, "Data bank trace"). The next section says what the script logs and how the tracer uses it.

On the real ROM 2,610 routines are called. Of those, 2,503 keep the bank, 1 never returns (`obj_1d08_0a_lock_camera`, $01:FEBB, marked `NEVER_RETURNS`; its callers keep their bank), 6 return $86 ($00:9434, $00:9448, $00:E97E, $02:C30C, `obj_1928_2f_write_scroll_table` ($03:FB79), $04:8F7D), 92 sometimes set $86 and sometimes keep the caller's, 1 ($00:83D9) sometimes sets $00 and sometimes keeps, and 7 are unknown on every exit ($00:B595, $00:B620, $00:B640, $00:B660, $00:B668, $00:B670, $00:B787). Instructions with a known bank went from 83,718 to 83,926 and the emitted asm is unchanged. These counts predate the yield rule in the next section. With it, 2,459 routines keep the bank, 27 always exit with the yield bank (`callee_db_exit` value `"yield"`: $00:8100, $00:810C, $00:8995, $00:899B, $00:8A45, $00:8C8D, $00:8CE1, $00:935D, $00:94E7, $00:A028, $00:A083, $00:A538, $00:A658, $00:A905, $00:A930, $00:ABBA, $00:AF05, $00:AF3F, $00:BCE1, $00:C4ED, $00:EA07, $00:EE85, $00:EEC6, $00:EFA4, $00:EFBE, $00:EFF8, $00:F071), 117 are unknown, 6 return $86 and 1 never returns.

### Data bank trace

`tools/mesen/db_trace.lua` hooks two instructions of the scheduler, in bank $00 and in its FastROM mirror $80 (the game runs from $80 after `reset`):

- `task_scheduler_start_task` ($00:80DA), the first instruction of a task start. X is the slot offset (slot times $10). The task starts at the word in `wram_task_start_addr` ($32,x), in the program bank, and runs with the data bank the scheduler has now. The script logs `start,<pc>,<slot>,<db>`.
- `task_scheduler_resume_task` ($00:80E9), the first instruction of a resume. The yield routines push X, Y and P on the task's stack after the `JSR` return address and save S in `wram_task_saved_sp` ($34,x). So P is at S+1; if its X flag (bit 4) is set, Y and X are one byte each and the return address is at S+4, otherwise two bytes each and it is at S+6. The task resumes at that word plus one, in the program bank. The scheduler does not touch the data bank between here and the `RTS`, so DB here is the task's DB after its yield. The script logs `resume,<pc>,<slot>,<db>,<stack>`.

`stack` is the task's raw stack in hex, two digits a byte with no separators: every byte from S+1 up to and including the slot's stack top (`wram_task_stack_top`, $36,x, the S that `task_scheduler_start_task` loads), at most 64 bytes. The script does not read opcodes or guess frames; it still works out `pc` from P bit 4.

The importer decodes the frames (`import_db_trace.decode_frames`). It reads P at byte 0 and skips Y and X, one byte each if P bit 4 is set, else two. Then it walks the return addresses outward from the innermost, starting in bank $00 (every yield is entered by `JSR` in bank $00). At each step it reads the word w at the current offset. If the ROM holds a `JSR` ($20 or $FC) at bank:w-2 in the current bank, the frame is a `JSR` and its return site is bank:w+1; the walk moves on 2 bytes. Otherwise, if a third byte is there, it is a bank b, and the ROM holds a `JSL` ($22) at b:w-3, the frame is a `JSL` with return site b:w+1; the walk moves on 3 bytes and b becomes the current bank. Otherwise the walk stops. It moves frame by frame and never slides one byte. A task's top level has no return address (`task_scheduler_start_task` enters it with `JMP ($0032,x)`), so the walk usually stops at the first byte the task's top level pushed, or at the stack top. The first decoded site must equal the logged pc, or the whole line is rejected and counted (`rejected lines: N (innermost frame is not the pc)`); a rejected line is not stored in `seen`, so a fixed decoder can import it later. The other decoded sites are the line's callers. Bytes a routine pushed that happen to look like a return address can still pass; the tracer ignores any caller that is not the return of a call to a routine that can yield. `--rom` picks the ROM, default the project ROM.

Logs from the earlier script have a `chain` field of `+`-joined sites instead of `stack`. The importer still accepts them but drops their chains, so only the resume pc counts, and prints `old-format lines: N (callers dropped)`. A `stack` of exactly six hex digits would read as an old chain; a real stack is always at least five bytes (P, Y, X and a return word).

Every pc is a full 24-bit address; the importer folds $80 into $00. The first line is `sha1 <hex>`, from Mesen2's ROM info, or `sha1 unknown` if Mesen2 gives none, which the importer refuses. The script writes each distinct line once.

`python -m tools.import_db_trace LOG` merges a log into `config/db_trace.yaml`:

```
sha1: <hex>
sites:
  "resume $00:8123": {dbs: ["$86"], lines: 2, callers: ["$00:857B"]}
  "start $00:852C": {dbs: ["$86"], lines: 1, callers: []}
seen:
  - "<16 hex digits>"
```

Sites are keyed by kind and pc, so a pc logged as both a start and a resume keeps two entries. `dbs` and `callers` (the decoded caller sites) are unioned. `lines` counts the distinct logged lines for the site, not hits. `seen` holds a short hash of every line already imported, so importing the same log again changes nothing. A log or config whose sha1 is not the target ROM's is refused, and the message says to check the log's sha1 line. The committed file has no sites.

How the tracer uses it (`trace_project` loads it only when its sha1 matches the ROM being traced):

- A return site R of a call that can yield is reached by the trace if R is a logged resume pc or a caller decoded from a logged stack.
- At a resume pc with one traced value, the strict view uses that value at the return of the yield call.
- Inside a routine B whose own yield call returns at a traced resume pc, B's exit uses the traced value. B's callers see that exit only at return sites that are reached; at every other caller of B the call still returns an unknown bank. So playing one `fade_in` verifies only the callers that were on the stack when it yielded.
- A resume pc with two or more values stays unknown and is listed by `check_build` as `db trace sites with several data banks`.
- Start sites are recorded but not used by the tracer.
- `CodeMap.strict_db` gives the traced strict view; `CodeMap.data_bank`, `keep_data_bank`, `yield_dependent` and `label_db` stay as they are without the trace, so labels do not change. `CodeMap.db_trace_origins` maps each yield-dependent instruction to the traced resume pcs whose value can reach it: it starts at each reached return site, with the resume pcs it stands for (itself, or the pcs whose decoded callers hold it), and follows the flow through instructions whose untraced bank is unknown.

`check_build` sorts each yield-dependent reference (a data read labelled from the keep view at an instruction whose untraced strict bank is unknown):

- verified: its traced strict bank is known and equals its keep bank, bit 7 ignored. Reached return sites come only from resume pcs and from callers decoded from logged stacks, as above. The traced strict bank is known only if every path into the read that crosses a yield crosses it at a reached return site with one traced value, and the flow from there to the read sets the same bank.
- contradicted: its traced strict bank is known and differs from its keep bank. It keeps its keep-view label until Phase 2g.
- unverified: everything else.

It prints `yield-dependent refs verified: N` and `yield-dependent refs unverified: N`, and `yield-dependent refs contradicted: N` when there are any.

`shift_build` refuses a bank (without `--force`) if any of these holds, and the reason names the rule:

- it is bank $06, "untyped data pointers (Phase 2g)", which is refused before tracing.
- it is B = db & $7F for a traced value db at a resume pc that yield-dependent references read after (it is in their `db_trace_origins`), and B is not $06. A traced $80 at a pc no reference reads after refuses nothing.
- it is read by a contradicted or unverified yield-dependent reference.

With the empty trace this is $05 and $06, as before.

Check on the real ROM: with all 267 return sites of a call that can yield logged as resume pcs with $86, all 81,373 yield-dependent instructions get a known strict bank equal to the keep bank, so a complete trace that shows $86 everywhere verifies all 767 references.

## Long pointer tables checked

These tables hold 24-bit pointers read with `[dp]` addressing. None of them points into bank $01, so none needs typing for the shift. They stay `db` until assets are extracted (Phase 2d).

| Table | Entries | Points into | Read by |
| --- | --- | --- | --- |
| $86:8D24, then every $6F bytes up to $86:909C | 9 tables of 37 three-byte entries, indexed by `wram_level_id` × 3; typed with `long_data_tables` since Phase 2h Task 5 (`stage_banks.md`) | banks $92-$99 | stage setup at $00:BAD4-$00:BB4C, into $10/$18/$20/$0B92/$0B95/$0B98 |
| $AF:A000 | 176 three-byte entries, indexed by +$16 | bank $AF | $04:8F07 (animation start), which also loads DB from the bank byte |
| $86:F6F7 | headers for `decompress_task`, bank byte at +4 | banks $9A-$AA | $00:B275-$00:B289 |
| $89:8000 | three-byte entries, bank byte relative to $89 | bank $89 | $00:86D3-$00:86E9 |
| $8D:8000 | three-byte entries | bank $8D | $00:D6E2-$00:D6EC |

The other `[dp]` reads take their bank from `#$7E`, `#$7F`, `#$85` or from these tables.

A byte scan of every non-code byte in the ROM found 313 three-byte runs that end in $01 or $81 and whose first two bytes are a bank $01 call target. The ones next to data labels in bank $06 (for example `data_06C11F`, `data_06BE81`) are tables of speeds and offsets read one byte or word at a time; no code reads any of them as a pointer. Runs of 16-bit words matching bank $01 call targets are repeated values ($8000, $C040, ...) in graphics banks.

## Bank $06 tables (wave 9)

Phase 2g Task 4 typed 14 pointer tables inside bank $06 (`bank_06.md`): the 13 second-level camera region lists at $06:E4FC-$06:E645 and `gfx_list_table` ($06:F56F). Each is proved by a reader with DB $86 in the strict view ($01:F6D7, and $00:B2EB/$00:C5B6), not by the keep view, so none depends on a yield.

A data table word may point at the exact first byte of another data table, in `validate_hints` and in the emitter, whatever the hint order. A word into the middle of another table, or anywhere in its own table, is still refused. `camera_region_table` ($06:E4E2, 13 words) is typed this way. The table at $86:910B validates (117 words) but is not typed, because its interior read `lda $910C,y` would become a raw data ref. $98C5 needs more than that rule: its lists are read with `LDA ($10),Y` and end on a word with bit 0 set, some words are byte-adjacent entry points ($996D/$996E, $9986/$9987), and $9AB3 is the $FF byte before $9AB4, not a table start, so it needs record-level work.

## Data bank views

`CodeMap.label_db(addr)` is the keep view (the yield keep rule where it applies, else the untraced strict value `CodeMap.data_bank`); `emit_data.plan_data` uses it to decide which data reads become labels, and the shift test uses it to find each operand's target bank. `CodeMap.strict_db(addr)` is the flow value with no keep rule, using the data bank trace at traced resume sites (`CodeMap.traced_data_bank` holds where that differs); the emitter uses it only to sort yield-dependent references into verified, unverified and contradicted, never for labels.

## Still hard-coded

| Where | What | Why it is not typed | Effect |
| --- | --- | --- | --- |
| 131 sites in bank $01 | The table operand of `JMP (table,X)` and `JSR (table,X)` | Now typed: the table start has a label and the jump is `jmp.w (data_01xxxx,x)` | None. Checked by `raw indirect: 0` in `check_build` |
| $01:9999 (`db`) | `JSR $999E` / `RTL`, a long-call wrapper with its target in the same unreached fragment | Unreached; nothing in the ROM holds $01:9999 as a pointer | Harmless |
| $01:9D63 (`db`) | `JSR $9D67` / `RTL`, a long-call wrapper for `player_collide_terrain` ($01:9D67) | Unreached; nothing holds $01:9D63 as a pointer (`objects_update_all` calls $01:9D67 itself) | Harmless while unreached; would jump to the wrong place after a shift before $9D67 if it were ever called |
| `obj_1d08_0a_lock_camera` ($01:FEBB), `obj_1d08_0a_release` ($01:FEF6) | Stale calls of $1D08 type $0A to $01:A274 and $01:A290 (`jsr.w code_01A273+1`, `code_01A28F+1`) and to $01:9F8A, $01:A18C, $01:9FB2 | Already symbolic; they keep the same wrong target relative to the code | Harmless (the type looks unused) |
| $01:A19D, $01:A1B7 | `LDA [$1A],Y` at the label $01:A18C inside `obj_0c98_type_00`, reached from that handler and by the stale call above | Its pointer comes from the caller's slot | Harmless |
| End of bank $01 | $FF padding emitted as `db` | `tools.shift_build` removes one byte | Needed by the shift |
| $00:FFDC-$00:FFDF | Header checksum | `check_build` assembles with `--fix-checksum=off` to match the ROM; `shift_build` assembles with the checksum fixed | None |

The game checks its own code bytes in four places in bank $01: `cmp.l code_018544` at $01:943C, `lda.l code_018544+1` at $01:960C (the operand of `INC $1F9E`, compared with `#$1F9E`), `lda.l code_01853D` at $01:995A and `cmp.l code_019674` at $01:995E. Each sets bit $80 of $1F9E on a mismatch. $04:9F9C-$04:9FA6 compare code bytes in bank $04 with each other. All are labels, so they still match after a shift.

## Long data tables

`long_data_tables: [{table: "$BB:AAAA", count: N}]` types a run of N 3-byte entries, each a 24-bit data address. The stage banks hold their pointers this way, as long pointers in bank $06.

- An entry is emitted `dl label`, or `dl label|$800000` when bit 7 of the bank byte is set, so the mirror bit survives a rebuild.
- Each target gets one shared label. A label also goes at the table start.
- A read inside an entry is emitted `table+offset`, as for `data_tables`.
- `validate_hints` reports `bad_target` (outside the ROM, or below $8000), `target_in_code`, and `target_in_table` (inside any table, unless it is the exact start of a data or long table). Overlap with any other table is `table_overlap`. Owners are keyed by table, count and stride, so two jump hints on one table with different counts are reported as an overlap; two with the same count are one owner.
- `check_build` prints `long data table words: N`.
- `shift_build` tests judge each entry by the folded bank of its own value.
- A table whose targets fail these checks stays numeric and counts under `tables skipped`.

The nine stage tables at $06:8D24-$06:910A are the first user: 9 × 37 entries, `long data table words: 333` (Phase 2h Task 5, `stage_banks.md`).

## Long record pointers

`record_pointers` with `long: true` types a 24-bit pointer inside fixed-stride records. It takes no `bank`; the pointer is three bytes at `offset`, so `offset + 3` must fit inside `stride` and inside the bank. The emitter writes the pointer as `dl label`, or `dl label|$800000` when the mirror bit is set, and the other record bytes as `db`. A target at the exact start of another table or asset gets that label.

The tracer expands each record into a one-word long data table marked as a record. `validate_hints` checks it like a `long_data_tables` word: `bad_target` below $8000 or outside the ROM, `target_in_code`, `target_in_table` with the same start-of-table exemption, and `table_overlap` with kind `record`. Long record words count in `long data table words`.

`shift_build` lists each one as a `long_record_pointer` item and judges it by file offset, so a target moved from $BB:FFFF to the next bank at $8000 counts as grown by one.
