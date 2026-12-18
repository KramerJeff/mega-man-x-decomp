import argparse
import os
import sys
from dataclasses import dataclass, field

from tools.rom import canonical
from tools.trace import INDIRECT_MODES, _jump_target, _successors

RETURNS = {"RTS", "RTL", "RTI"}
CALLS = {"JSR", "JSL"}
TAIL_JUMPS = {"JMP", "JML", "BRA", "BRL"}


@dataclass
class Routine:
    addr: int
    size: int = 0
    callers: int = 0
    callees: set = field(default_factory=set)
    returns: bool = True


def _direct_call(instr):
    return instr.mnemonic in CALLS and instr.mode not in INDIRECT_MODES


def routine_starts(cm):
    starts = set(cm.seeds)
    placed = cm.placed_instrs()
    for instr in placed.values():
        if _direct_call(instr):
            starts.add(_jump_target(instr))
    for targets in cm.indirect_targets.values():
        starts.update(targets)
    for _, _, targets in cm.code_table_spans:
        starts.update(targets)
    return {a for a in starts if a in placed}


def _measure(cm, placed, starts, entry):
    seen = set()
    callees = set()
    returns = False
    work = [entry]
    while work:
        addr = work.pop()
        if addr in seen or addr not in placed:
            continue
        seen.add(addr)
        instr = placed[addr]
        mn = instr.mnemonic
        if mn in RETURNS:
            returns = True
            continue
        if mn in CALLS:
            callees.update(cm.indirect_targets.get(addr, []) if instr.mode in INDIRECT_MODES else [_jump_target(instr)])
            work.append(addr + instr.size + cm.inline_data.get(addr + instr.size, 0))
            continue
        if mn in TAIL_JUMPS and instr.mode not in INDIRECT_MODES:
            dest = _jump_target(instr) if mn in ("JMP", "JML") else canonical(instr.operand)
            if dest != entry and dest in starts:
                callees.add(dest)
            else:
                work.append(dest)
            continue
        for dest, _ in _successors(cm, instr):
            if mn in TAIL_JUMPS and dest in starts and dest != entry:
                callees.add(dest)
            else:
                work.append(dest)
    return sum(placed[a].size for a in seen), callees, returns


def routines(cm):
    placed = cm.placed_instrs()
    starts = routine_starts(cm)
    callers = {}
    for instr in placed.values():
        if _direct_call(instr):
            dest = _jump_target(instr)
            callers[dest] = callers.get(dest, 0) + 1
    found = {}
    for addr in sorted(starts):
        size, callees, returns = _measure(cm, placed, starts, addr)
        found[addr] = Routine(addr, size, callers.get(addr, 0), callees, returns)
    return found


def queue(cm, symbols, bank=None):
    items = [
        r for r in routines(cm).values()
        if symbols.name_for(r.addr) is None and (bank is None or r.addr >> 16 == bank)
    ]
    return sorted(items, key=lambda r: (-r.callers, r.size, r.addr))


def format_routine(routine, symbols):
    named = sum(1 for c in routine.callees if symbols.name_for(c) is not None)
    return f"code_{routine.addr:06X}  {routine.size}  {routine.callers}  {named}/{len(routine.callees)}"


def parse_bank(text):
    text = text.strip().lstrip("$")
    if text.lower().startswith("0x"):
        text = text[2:]
    return int(text, 16)


def _load():
    from tools.rom import load_rom, rom_path
    from tools.symbols import load_symbols
    from tools.trace import trace_project

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    cm = trace_project(load_rom(rom_path()), root)
    return cm, load_symbols(os.path.join(root, "symbols"))


def main(argv=None):
    parser = argparse.ArgumentParser(prog="name_queue")
    parser.add_argument("--bank", type=parse_bank)
    parser.add_argument("--limit", type=int, default=30)
    args = parser.parse_args(argv)
    cm, symbols = _load()
    for routine in queue(cm, symbols, args.bank)[:args.limit]:
        print(format_routine(routine, symbols))
    return 0


if __name__ == "__main__":
    sys.exit(main())
