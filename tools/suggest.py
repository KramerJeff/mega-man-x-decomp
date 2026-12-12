import argparse
import os
from dataclasses import dataclass

from tools.decode import decode, instr_size
from tools.rom import canonical, snes_to_pc
from tools.trace import _pc_or_none

MAX_SCAN = 64
MIN_SCORE = 8
MIN_CLEAN = 3
MIN_RUN = 3
MAX_RUN = 64
TERMINATORS = {"RTS", "RTL", "RTI", "JMP", "JML", "BRA", "BRL"}
BAD_MNEMONICS = {"BRK", "COP", "STP", "WDM"}


@dataclass
class Candidate:
    at: int
    target: int
    kind: str
    score: int


def _covered(cm):
    inner = set()
    for addr, instr in cm.instrs.items():
        for b in range(1, instr.size):
            inner.add(addr + b)
    return inner


def _scan(rom, cm, inner, target, m8, x8):
    addr = canonical(target)
    count = 0
    while count < MAX_SCAN:
        if count and addr in cm.instrs:
            return count, True
        pc = _pc_or_none(rom, addr)
        if pc is None:
            return 0, False
        opcode = rom[pc]
        size = instr_size(opcode, m8, x8)
        if (addr & 0xFFFF) + size > 0x10000 or pc + size > len(rom):
            return 0, False
        for b in range(size):
            if (addr + b) in inner or (b > 0 and (addr + b) in cm.instrs):
                return 0, False
        instr = decode(rom, pc, addr, m8, x8)
        if instr.mnemonic in BAD_MNEMONICS:
            return 0, False
        count += 1
        if instr.mnemonic in TERMINATORS:
            return count, True
        if instr.mnemonic == "REP":
            m8 = m8 and not instr.operand & 0x20
            x8 = x8 and not instr.operand & 0x10
        elif instr.mnemonic == "SEP":
            m8 = m8 or bool(instr.operand & 0x20)
            x8 = x8 or bool(instr.operand & 0x10)
        addr += size
    return count, False


def _keep(score, clean):
    return score >= MIN_SCORE or (clean and score >= MIN_CLEAN)


def _immediates(rom, cm, inner):
    found = []
    for addr, instr in cm.instrs.items():
        if instr.mode not in ("immediate_m", "immediate_x") or instr.size != 3:
            continue
        if instr.operand < 0x8000:
            continue
        target = canonical((addr & 0xFF0000) | instr.operand)
        if target in cm.instrs:
            continue
        m8, x8 = cm.flags[addr]
        score, clean = max(
            _scan(rom, cm, inner, target, m8, x8),
            _scan(rom, cm, inner, target, True, True),
        )
        if _keep(score, clean):
            found.append(Candidate(addr, target, "immediate", score))
    return found


def _word(rom, pc):
    return rom[pc] | (rom[pc + 1] << 8)


def _tables(rom, cm, inner):
    found = []
    for bank in range(len(rom) // 0x8000):
        base = bank << 16
        pos = 0x8000
        while pos <= 0xFFFE:
            addr = base | pos
            run = []
            cursor = pos
            while cursor <= 0xFFFE and len(run) < MAX_RUN:
                a = base | cursor
                if a in inner or a in cm.instrs or (a + 1) in inner or (a + 1) in cm.instrs:
                    break
                word = _word(rom, snes_to_pc(a))
                if word < 0x8000:
                    break
                run.append(base | word)
                cursor += 2
            if len(run) < MIN_RUN:
                pos += 1
                continue
            pos = cursor
            run = [t for t in run if t not in cm.instrs]
            if not run:
                continue
            results = [_scan(rom, cm, inner, t, True, True) for t in run]
            score = min(r[0] for r in results)
            clean = all(r[1] for r in results)
            if _keep(score, clean):
                found.append(Candidate(addr, run[0], "table", score))
    return found


def suggest(rom, cm):
    inner = _covered(cm)
    found = _immediates(rom, cm, inner) + _tables(rom, cm, inner)
    found.sort(key=lambda c: (c.kind != "immediate", -c.score, c.at))
    return found


def format_candidate(c):
    return (
        f"${c.at >> 16:02X}:{c.at & 0xFFFF:04X} -> "
        f"${c.target >> 16:02X}:{c.target & 0xFFFF:04X} {c.kind} {c.score}"
    )


def main():
    from tools.rom import load_rom, rom_path
    from tools.trace import trace_project

    parser = argparse.ArgumentParser()
    parser.add_argument("--bank", type=lambda v: int(v.lstrip("$"), 16))
    parser.add_argument("--limit", type=int)
    args = parser.parse_args()
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    rom = load_rom(rom_path())
    found = suggest(rom, trace_project(rom, root))
    if args.bank is not None:
        found = [c for c in found if c.at >> 16 == args.bank]
    if args.limit is not None:
        found = found[:args.limit]
    for c in found:
        print(format_candidate(c))


if __name__ == "__main__":
    main()
