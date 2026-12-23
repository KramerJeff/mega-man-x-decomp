import argparse
import os
import sys
from dataclasses import dataclass, replace

from tools.decode import decode, instr_size
from tools.hints import HALF_LOADS, POINTER_MNEMONICS, Hints, expand_long_record_pointers, expand_record_pointers, load_project_hints, record_pointer_span
from tools.offset_words import walk
from tools.rom import canonical, fmt_addr, load_rom, pc_or_none, rom_path
from tools.symbols import load_symbols
from tools.structs import load_project_structs
from tools.trace import track_direct_page, track_index_registers, trace_project

BAD_MNEMONICS = {"BRK", "COP", "WDM", "STP"}
ENDS = {"RTS", "RTL", "RTI", "JMP", "JML", "BRA", "BRL"}
LOOKAHEAD = 6
IMMEDIATE_MODES = ("immediate_m", "immediate_x")


@dataclass
class Problem:
    kind: str
    at: int
    detail: str


def _read_targets(rom, table):
    tpc = pc_or_none(rom, table.table)
    if tpc is None or tpc + 2 * table.count > len(rom):
        return None
    bank = table.bank << 16
    return [
        canonical(bank | int.from_bytes(rom[tpc + 2 * i:tpc + 2 * i + 2], "little"))
        for i in range(table.count)
    ]


def _read_code_table(rom, table):
    size = 3 if table.long else 2
    tpc = pc_or_none(rom, table.table)
    if tpc is None or tpc + (table.count - 1) * table.stride + size > len(rom):
        return None
    targets = []
    for i in range(table.count):
        raw = int.from_bytes(rom[tpc + i * table.stride:tpc + i * table.stride + size], "little")
        targets.append(canonical(raw if table.long else (table.bank << 16) | raw))
    return targets


def _target_problem(rom, target, m8, x8):
    addr = target
    for _ in range(LOOKAHEAD):
        pc = pc_or_none(rom, addr)
        if pc is None or pc >= len(rom):
            return "not in ROM"
        try:
            size = instr_size(rom[pc], m8, x8)
            if (addr & 0xFFFF) + size > 0x10000:
                return "runs past the bank"
            instr = decode(rom, pc, addr, m8, x8)
        except (ValueError, KeyError, IndexError):
            return "does not decode"
        if instr.mnemonic in BAD_MNEMONICS:
            return f"decodes to {instr.mnemonic}"
        if instr.mnemonic in ENDS:
            return None
        if instr.mnemonic == "REP":
            m8 = m8 and not instr.operand & 0x20
            x8 = x8 and not instr.operand & 0x10
        elif instr.mnemonic == "SEP":
            m8 = m8 or bool(instr.operand & 0x20)
            x8 = x8 or bool(instr.operand & 0x10)
        addr += size
    return None


def _table_problems(rom, at, start, stride, count, targets, inside, m8, x8):
    problems = []
    beyond = [t for t in targets if t > start]
    if beyond:
        room = (min(beyond) - start) // stride
        if count > room:
            problems.append(
                Problem(
                    "table_too_long",
                    at,
                    f"count {count} but only {room} entries before {fmt_addr(min(beyond))}",
                )
            )
    for target in sorted(set(targets)):
        if target in inside:
            problems.append(Problem("target_mid_instruction", at, f"target {fmt_addr(target)}"))
            continue
        reason = _target_problem(rom, target, m8, x8)
        if reason:
            problems.append(Problem("bad_target", at, f"target {fmt_addr(target)} {reason}"))
    return problems


def _record_problems(rom, hints):
    problems = []
    tables = []
    long_tables = []
    spans = []
    for rp in hints.record_pointers:
        try:
            spans.append(record_pointer_span(rom, rp) + (canonical(rp.start),))
            tables.extend(expand_record_pointers(rom, Hints(record_pointers=[rp])))
            long_tables.extend(expand_long_record_pointers(rom, Hints(record_pointers=[rp])))
        except ValueError as err:
            problems.append(Problem("bad_record_run", canonical(rp.start), str(err)))
    spans.sort()
    for (first_start, first_end, first_at), (second_start, _, second_at) in zip(spans, spans[1:]):
        if second_start < first_end:
            problems.append(
                Problem("record_overlap", second_at, f"run overlaps the run at {fmt_addr(first_at)}")
            )
    return problems, tables, long_tables


def _table_cover(hints, data_tables, long_records):
    cover = {}

    def own(owner, start, size):
        for b in range(start, start + size):
            cover.setdefault(b, set()).add(owner)

    for t in hints.jump_tables:
        own(("jump", canonical(t.table), t.count), canonical(t.table), 2 * t.count)
    for t in hints.code_tables:
        size = 3 if t.long else 2
        for i in range(t.count):
            own(("code", canonical(t.table), t.count, t.stride, t.long), canonical(t.table) + i * t.stride, size)
    for index, t in enumerate(data_tables):
        own(("data", index), canonical(t.table), 2 * t.count)
    for index, t in enumerate(hints.long_data_tables):
        own(("long", index), canonical(t.table), 3 * t.count)
    for index, t in enumerate(long_records):
        own(("record", index), canonical(t.table), 3)
    return cover


def _overlap_problems(cover):
    starts = {}
    pairs = set()
    for byte in sorted(cover):
        owners = sorted(cover[byte])
        for owner in owners:
            starts.setdefault(owner, byte)
        for i, first in enumerate(owners):
            for second in owners[i + 1:]:
                pairs.add((first, second))
    problems = []
    for first, second in pairs:
        later = max((first, second), key=lambda o: (starts[o], o))
        other = second if later == first else first
        problems.append(
            Problem(
                "table_overlap",
                starts[later],
                f"table bytes overlap {later[0]} table at {fmt_addr(starts[later])}"
                f" and {other[0]} table at {fmt_addr(starts[other])}",
            )
        )
    return sorted(problems, key=lambda p: (p.at, p.detail))


def _data_table_problems(rom, hints, placed, inside):
    problems, expanded, long_records = _record_problems(rom, hints)
    starts = {canonical(t.table) for t in hints.data_tables} | {canonical(rp.start) for rp in hints.record_pointers}
    starts |= {canonical(t.table) for t in hints.long_data_tables}
    starts |= {canonical(t.table) for t in long_records}
    data_tables = list(hints.data_tables) + expanded
    cover = _table_cover(hints, data_tables, long_records)
    problems.extend(_overlap_problems(cover))
    declared = [(("data", i), t, 2, t.bank) for i, t in enumerate(data_tables)]
    declared += [(("long", i), t, 3, None) for i, t in enumerate(hints.long_data_tables)]
    declared += [(("record", i), t, 3, None) for i, t in enumerate(long_records)]
    for own_key, table, size, bank in declared:
        at = canonical(table.table)
        own = {own_key}
        length = size * table.count
        tpc = pc_or_none(rom, at)
        if tpc is None or tpc + length > len(rom):
            problems.append(Problem("bad_table", at, f"{table.count} words run outside the ROM"))
            continue
        if any(b in placed or b in inside for b in range(at, at + length)):
            problems.append(Problem("table_in_code", at, "table bytes are placed code"))
        for i in range(table.count):
            word = int.from_bytes(rom[tpc + size * i:tpc + size * i + size], "little")
            target = canonical((bank << 16) | word) if bank is not None else canonical(word)
            if (word & 0xFFFF) < 0x8000 or pc_or_none(rom, target) is None:
                problems.append(Problem("bad_target", at, f"target {fmt_addr(target)} is not in the bank"))
            elif target in placed or target in inside:
                problems.append(Problem("target_in_code", at, f"target {fmt_addr(target)} is placed code"))
            elif at <= target < at + length:
                problems.append(Problem("target_in_table", at, f"target {fmt_addr(target)} is inside its own table"))
            elif cover.get(target, own) - own and target not in starts:
                problems.append(Problem("target_in_table", at, f"target {fmt_addr(target)} is inside another table"))
    return problems


def _site_problem(instr, at, width):
    if instr.mnemonic not in POINTER_MNEMONICS:
        return Problem("data_pointer_mismatch", at, f"{instr.mnemonic} is not a pointer-holding instruction")
    if instr.mnemonic == "PEA":
        ok = width == 3
    else:
        ok = instr.mode in IMMEDIATE_MODES and instr.size == width
    if not ok:
        return Problem(
            "data_pointer_mismatch", at, f"{instr.mnemonic} {instr.mode} is not a {8 * (width - 1)}-bit immediate"
        )
    return None


def _pointer_target_problem(rom, at, target, inside):
    if (target & 0xFFFF) < 0x8000 or pc_or_none(rom, target) is None:
        return Problem("data_pointer_target", at, f"target {fmt_addr(target)} is not in the ROM bank")
    if target in inside:
        return Problem("data_pointer_target", at, f"target {fmt_addr(target)} is inside an instruction")
    return None


def _duplicate_site_problems(hints):
    sites = [("data_pointers", canonical(p.at)) for p in hints.data_pointers]
    for p in hints.data_pointer_pairs:
        sites.append(("data_pointer_pairs", canonical(p.lo)))
        sites.append(("data_pointer_pairs", canonical(p.bank_at)))
    for h in hints.data_pointer_halves:
        sites.append(("data_pointer_halves", canonical(h.hi)))
        sites.append(("data_pointer_halves", canonical(h.lo)))
    if not sites:
        return []
    sites += [("code_pointers", canonical(p.at)) for p in hints.code_pointers]
    for h in hints.code_pointer_halves:
        sites.append(("code_pointer_halves", canonical(h.hi)))
        sites.append(("code_pointer_halves", canonical(h.lo)))
    seen = {}
    problems = []
    for key, addr in sites:
        if addr in seen:
            if seen[addr] is not None:
                problems.append(
                    Problem("duplicate_hint_site", addr, f"site is used by {seen[addr]} and {key}")
                )
                seen[addr] = None
        else:
            seen[addr] = key
    return problems


def _data_pointer_problems(rom, hints, cm, placed, inside):
    problems = list(_duplicate_site_problems(hints))
    for pointer in hints.data_pointers:
        at = canonical(pointer.at)
        instr = cm.instrs.get(at)
        if instr is None:
            problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
            continue
        bad = _site_problem(instr, at, 3)
        if bad:
            problems.append(bad)
            continue
        bad = _pointer_target_problem(rom, at, canonical((pointer.bank << 16) | instr.operand), inside)
        if bad:
            problems.append(bad)
    for pair in hints.data_pointer_pairs:
        found = {}
        for part, site, width in (("lo", pair.lo, 3), ("bank", pair.bank_at, 2)):
            at = canonical(site)
            instr = cm.instrs.get(at)
            if instr is None:
                problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
                continue
            bad = _site_problem(instr, at, width) if instr.mnemonic != "PEA" else Problem(
                "data_pointer_mismatch", at, "PEA cannot hold half of a pair"
            )
            if bad:
                problems.append(bad)
                continue
            found[part] = instr.operand
        if len(found) == 2:
            if pair.bank is not None and (found["bank"] ^ pair.bank) & 0x7F:
                detail = f"the bank byte is ${found['bank']:02X}, not bank ${pair.bank:02X}"
                problems.append(Problem("data_pointer_bank", canonical(pair.bank_at), detail))
                continue
            target = canonical(((found["bank"] & 0x7F) << 16) | found["lo"])
            bad = _pointer_target_problem(rom, canonical(pair.lo), target, inside)
            if bad:
                problems.append(bad)
    for halves in hints.data_pointer_halves:
        found = {}
        for part, site in (("hi", halves.hi), ("lo", halves.lo)):
            at = canonical(site)
            instr = cm.instrs.get(at)
            if instr is None:
                problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
                continue
            if (instr.mnemonic, instr.mode) not in HALF_LOADS or instr.size != 2:
                problems.append(
                    Problem("data_pointer_mismatch", at, f"{instr.mnemonic} {instr.mode} is not an 8-bit immediate load")
                )
                continue
            found[part] = instr.operand
        if len(found) == 2:
            target = canonical(((halves.bank & 0x7F) << 16) | (found["hi"] << 8) | found["lo"])
            bad = _pointer_target_problem(rom, canonical(halves.hi), target, inside)
            if bad:
                problems.append(bad)
    return problems


def _indexed_base_problem(instr, symbol, symbols):
    if instr.mode not in ("absolute_x", "absolute_y", "long_x"):
        return Problem("indexed_base_not_indexed", instr.addr, f"{instr.mnemonic} {instr.mode} is not an indexed absolute or long instruction")
    if symbols is None:
        return None
    target = symbols.by_name.get(symbol)
    if target is None or symbols.ram.get(target) != symbol:
        return Problem("indexed_base_unknown_symbol", instr.addr, f"{symbol} is not a RAM name")
    operand = instr.operand if instr.mode == "long_x" else (target & 0xFF0000) | instr.operand
    if abs(operand - target) > 0xFF:
        return Problem("indexed_base_out_of_range", instr.addr, f"operand is {abs(operand - target)} bytes from {symbol}, more than $FF")
    return None


def validate(rom, hints, cm, symbols=None):
    problems = []
    placed = cm.placed_instrs()
    inside = {a + b for a, i in placed.items() for b in range(1, i.size)}
    for table in hints.jump_tables:
        at = canonical(table.at)
        instr = cm.instrs.get(at)
        if instr is None:
            problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
            continue
        table_addr = canonical(table.table)
        if (
            instr.mode != "absolute_x_indirect"
            or instr.mnemonic not in ("JMP", "JSR")
            or instr.operand != table_addr & 0xFFFF
            or table_addr >> 16 != at >> 16
        ):
            problems.append(
                Problem(
                    "operand_mismatch",
                    at,
                    f"{instr.mnemonic} {instr.mode} operand {instr.operand:04X} vs table {fmt_addr(table_addr)}",
                )
            )
        targets = _read_targets(rom, table)
        if targets is None:
            continue
        m8, x8 = cm.flags.get(at, (True, True))
        problems.extend(_table_problems(rom, at, canonical(table.table), 2, table.count, targets, inside, m8, x8))
    for table in hints.code_tables:
        at = canonical(table.table)
        targets = _read_code_table(rom, table)
        if targets is None:
            continue
        problems.extend(
            _table_problems(rom, at, at, table.stride, table.count, targets, inside, table.m8, table.x8)
        )
    for pointer in hints.code_pointers:
        at = canonical(pointer.at)
        instr = cm.instrs.get(at)
        if instr is None:
            problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
            continue
        target = canonical((pointer.bank << 16) | instr.operand)
        if instr.mode not in ("immediate_m", "immediate_x") or instr.size != 3:
            problems.append(
                Problem("code_pointer_mismatch", at, f"{instr.mnemonic} {instr.mode} is not a 16-bit immediate load")
            )
        elif target not in placed:
            problems.append(
                Problem("code_pointer_mismatch", at, f"target {fmt_addr(target)} is not a placed instruction start")
            )
    for halves in hints.code_pointer_halves:
        sites = {}
        for part, site in (("hi", halves.hi), ("lo", halves.lo)):
            at = canonical(site)
            instr = cm.instrs.get(at)
            if instr is None:
                problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
                continue
            if instr.mnemonic != "LDA" or instr.mode != "immediate_m" or instr.size != 2:
                problems.append(
                    Problem("code_pointer_mismatch", at, f"{instr.mnemonic} {instr.mode} is not an 8-bit immediate load")
                )
                continue
            sites[part] = instr.operand
        if len(sites) == 2:
            target = canonical((halves.bank << 16) | (sites["hi"] << 8) | sites["lo"])
            if target not in placed:
                problems.append(
                    Problem(
                        "code_pointer_mismatch",
                        canonical(halves.hi),
                        f"target {fmt_addr(target)} is not a placed instruction start",
                    )
                )
    problems.extend(_data_table_problems(rom, hints, placed, inside))
    problems.extend(_data_pointer_problems(rom, hints, cm, placed, inside))
    for table in hints.offset_tables:
        for part, site in (("base", table.base), ("end", table.end)):
            at = canonical(site)
            if (at & 0xFFFF) < 0x8000 or pc_or_none(rom, at) is None:
                problems.append(Problem("bad_offset_table", canonical(table.base), f"{table.note} {part} {fmt_addr(at)} is not in the ROM"))
                break
        else:
            if table.form and walk(rom, canonical(table.base), table.form).end != canonical(table.end):
                problems.append(Problem("bad_offset_table", canonical(table.base), f"{table.note} does not end at {fmt_addr(canonical(table.end))} when it is walked"))
    for site in hints.data_banks:
        at = canonical(site)
        if at not in cm.instrs:
            problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
    for d in hints.direct_pages:
        at = canonical(d.at)
        if at not in cm.instrs:
            problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
    for i in hints.index_registers:
        at = canonical(i.at)
        if at not in cm.instrs:
            problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
        elif cm.flags[at][1]:
            problems.append(Problem("index_at_x8", at, "the index registers are 8-bit at the hint site"))
    for b in hints.indexed_bases:
        at = canonical(b.at)
        instr = cm.instrs.get(at)
        if instr is None:
            problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
            continue
        found = _indexed_base_problem(instr, b.symbol, symbols)
        if found is not None:
            problems.append(found)
    return problems


def redundant_hints(cm, hints, structs):
    found = []
    current = hints
    for hint in list(hints.direct_pages):
        at = canonical(hint.at)
        wanted = hint.value if hint.struct is None else hint.struct
        trial = replace(current, direct_pages=[h for h in current.direct_pages if h is not hint])
        if track_direct_page(cm, trial, structs).get(at) == wanted:
            found.append(Problem("redundant_direct_page", at, f"the tracker already computes {wanted} without it"))
            current = trial
    tracked = replace(cm, direct_page=track_direct_page(cm, current, structs))
    for hint in list(hints.index_registers):
        at = canonical(hint.at)
        trial = replace(current, index_registers=[h for h in current.index_registers if h is not hint])
        if track_index_registers(tracked, trial, structs).get(at, {}).get(hint.reg) == hint.struct:
            found.append(Problem("redundant_index_register", at, f"the tracker already computes {hint.struct} without it"))
            current = trial
    return found


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--redundant", action="store_true")
    args = parser.parse_args()
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    rom = load_rom(rom_path())
    hints = load_project_hints(root)
    cm = trace_project(rom, root)
    if args.redundant:
        for p in redundant_hints(cm, hints, load_project_structs(root)):
            print(f"{p.kind} {fmt_addr(p.at)}: {p.detail}")
        sys.exit(0)
    problems = validate(rom, hints, cm, load_symbols(os.path.join(root, "symbols")))
    for p in problems:
        print(f"{p.kind} {fmt_addr(p.at)}: {p.detail}")
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
