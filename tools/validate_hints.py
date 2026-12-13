import os
import sys
from dataclasses import dataclass

from tools.decode import decode, instr_size
from tools.hints import load_project_hints
from tools.rom import canonical, fmt_addr, load_rom, pc_or_none, rom_path
from tools.trace import trace_project

BAD_MNEMONICS = {"BRK", "COP", "WDM", "STP"}
ENDS = {"RTS", "RTL", "RTI", "JMP", "JML", "BRA", "BRL"}
LOOKAHEAD = 6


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


def _table_cover(hints):
    cover = {}
    for t in hints.jump_tables:
        for b in range(canonical(t.table), canonical(t.table) + 2 * t.count):
            cover.setdefault(b, canonical(t.table))
    for t in hints.code_tables:
        size = 3 if t.long else 2
        for i in range(t.count):
            for b in range(canonical(t.table) + i * t.stride, canonical(t.table) + i * t.stride + size):
                cover.setdefault(b, canonical(t.table))
    for t in hints.data_tables:
        for b in range(canonical(t.table), canonical(t.table) + 2 * t.count):
            cover.setdefault(b, canonical(t.table))
    return cover


def _data_table_problems(rom, hints, placed, inside):
    problems = []
    cover = _table_cover(hints)
    for table in hints.data_tables:
        at = canonical(table.table)
        tpc = pc_or_none(rom, at)
        if tpc is None or tpc + 2 * table.count > len(rom):
            problems.append(Problem("bad_table", at, f"{table.count} words run outside the ROM"))
            continue
        if any(b in placed or b in inside for b in range(at, at + 2 * table.count)):
            problems.append(Problem("table_in_code", at, "table bytes are placed code"))
        if any(cover.get(b, at) != at for b in range(at, at + 2 * table.count)):
            problems.append(Problem("table_overlap", at, "table bytes overlap another table"))
        for i in range(table.count):
            word = int.from_bytes(rom[tpc + 2 * i:tpc + 2 * i + 2], "little")
            target = canonical((table.bank << 16) | word)
            if word < 0x8000 or pc_or_none(rom, target) is None:
                problems.append(Problem("bad_target", at, f"target {fmt_addr(target)} is not in the bank"))
            elif target in placed or target in inside:
                problems.append(Problem("target_in_code", at, f"target {fmt_addr(target)} is placed code"))
            elif at <= target < at + 2 * table.count:
                problems.append(Problem("target_in_table", at, f"target {fmt_addr(target)} is inside its own table"))
            elif cover.get(target, at) != at:
                problems.append(Problem("target_in_table", at, f"target {fmt_addr(target)} is inside another table"))
    return problems


def validate(rom, hints, cm):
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
    for site in hints.data_banks:
        at = canonical(site)
        if at not in cm.instrs:
            problems.append(Problem("at_not_traced", at, "no traced instruction at the hint site"))
    return problems


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    rom = load_rom(rom_path())
    problems = validate(rom, load_project_hints(root), trace_project(rom, root))
    for p in problems:
        print(f"{p.kind} {fmt_addr(p.at)}: {p.detail}")
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
