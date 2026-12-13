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
        start = canonical(table.table)
        beyond = [t for t in targets if t > start]
        if beyond:
            room = (min(beyond) - start) // 2
            if table.count > room:
                problems.append(
                    Problem(
                        "table_too_long",
                        at,
                        f"count {table.count} but only {room} words before {fmt_addr(min(beyond))}",
                    )
                )
        m8, x8 = cm.flags.get(at, (True, True))
        for target in sorted(set(targets)):
            if target in inside:
                problems.append(Problem("target_mid_instruction", at, f"target {fmt_addr(target)}"))
                continue
            reason = _target_problem(rom, target, m8, x8)
            if reason:
                problems.append(Problem("bad_target", at, f"target {fmt_addr(target)} {reason}"))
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
