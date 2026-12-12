from dataclasses import dataclass, field

import yaml

from tools.decode import decode, instr_size
from tools.rom import canonical, snes_to_pc


@dataclass
class Entry:
    addr: int
    m8: bool
    x8: bool


@dataclass
class Stop:
    addr: int
    reason: str


@dataclass
class Conflict:
    addr: int
    first: tuple
    second: tuple


@dataclass
class JumpTable:
    at: int
    table: int
    count: int
    bank: int
    auto: bool = False


@dataclass
class CodePointer:
    at: int
    bank: int
    m8: bool
    x8: bool


@dataclass
class CodeTable:
    table: int
    count: int
    bank: int
    m8: bool
    x8: bool
    stride: int = 2
    long: bool = False


@dataclass
class Hints:
    jump_tables: list = field(default_factory=list)
    returns: dict = field(default_factory=dict)
    entries: list = field(default_factory=list)
    reject: list = field(default_factory=list)
    code_pointers: list = field(default_factory=list)
    code_tables: list = field(default_factory=list)
    inline_args: dict = field(default_factory=dict)


@dataclass
class CodeMap:
    instrs: dict = field(default_factory=dict)
    flags: dict = field(default_factory=dict)
    labels: set = field(default_factory=set)
    conflicts: list = field(default_factory=list)
    stops: list = field(default_factory=list)
    auto_tables: list = field(default_factory=list)
    inline_data: dict = field(default_factory=dict)

    @classmethod
    def empty(cls):
        return cls()


ENDS_PATH = {"RTS", "RTL", "RTI", "JMP", "JML", "BRA", "BRL", "BRK", "COP", "STP"}
INDIRECT_MODES = {"absolute_indirect", "absolute_indirect_long", "absolute_x_indirect"}


def parse_addr(value):
    if isinstance(value, int):
        return value
    text = str(value).strip().replace(":", "")
    if text.startswith("$"):
        return int(text[1:], 16)
    return int(text, 0)


def load_hints(path):
    with open(path, "r", encoding="utf-8") as f:
        raw = yaml.safe_load(f) or {}
    tables = []
    for index, t in enumerate(raw.get("jump_tables") or []):
        for key in ("at", "table", "count", "bank"):
            if key not in t:
                raise ValueError(f"jump_tables[{index}] is missing {key}")
        tables.append(
            JumpTable(
                parse_addr(t["at"]),
                parse_addr(t["table"]),
                t["count"],
                parse_addr(t["bank"]),
            )
        )
    returns = {
        canonical(parse_addr(k)): (bool(v[0]), bool(v[1]))
        for k, v in (raw.get("returns") or {}).items()
    }
    entries = [
        Entry(parse_addr(e["addr"]), bool(e["m8"]), bool(e["x8"]))
        for e in raw.get("entries") or []
    ]
    reject = [canonical(parse_addr(a)) for a in raw.get("reject") or []]
    pointers = []
    for index, p in enumerate(raw.get("code_pointers") or []):
        for key in ("at", "bank", "m8", "x8"):
            if key not in p:
                raise ValueError(f"code_pointers[{index}] is missing {key}")
        pointers.append(
            CodePointer(parse_addr(p["at"]), parse_addr(p["bank"]), bool(p["m8"]), bool(p["x8"]))
        )
    code_tables = []
    for index, t in enumerate(raw.get("code_tables") or []):
        for key in ("table", "count", "bank", "m8", "x8"):
            if key not in t:
                raise ValueError(f"code_tables[{index}] is missing {key}")
        long = bool(t.get("long", False))
        stride = t.get("stride", 3 if long else 2)
        code_tables.append(
            CodeTable(
                parse_addr(t["table"]),
                t["count"],
                parse_addr(t["bank"]),
                bool(t["m8"]),
                bool(t["x8"]),
                stride,
                long,
            )
        )
    inline_args = {}
    for key, count in (raw.get("inline_args") or {}).items():
        callee = canonical(parse_addr(key))
        if not isinstance(count, int) or isinstance(count, bool) or count < 1:
            raise ValueError(f"inline_args {callee:06X} needs a positive byte count")
        inline_args[callee] = count
    return Hints(tables, returns, entries, reject, pointers, code_tables, inline_args)


def _pc_or_none(rom, addr):
    try:
        pc = snes_to_pc(addr)
    except ValueError:
        return None
    return pc if pc < len(rom) else None


def _jump_target(instr):
    if instr.mode == "long":
        return canonical(instr.operand)
    if instr.mode == "absolute":
        return canonical((instr.addr & 0xFF0000) | instr.operand)
    return canonical(instr.operand)


MAX_AUTO_ENTRIES = 128


def _guess_table(rom, instr):
    if instr.mode != "absolute_x_indirect":
        return None
    bank = instr.addr & 0xFF0000
    base = (instr.addr & 0xFFFF) + 3
    if instr.operand != base:
        return None
    lowest = 0x10000
    count = 0
    while count < MAX_AUTO_ENTRIES:
        pos = base + 2 * count
        if pos >= lowest or pos + 2 > 0x10000:
            break
        tpc = _pc_or_none(rom, bank | pos)
        if tpc is None or tpc + 2 > len(rom):
            break
        word = int.from_bytes(rom[tpc:tpc + 2], "little")
        if word < 0x8000:
            break
        lowest = min(lowest, word)
        count += 1
    if count == 0:
        return None
    return JumpTable(instr.addr, bank | base, count, bank >> 16, True)


def trace(rom, entries, hints, auto_tables=True):
    cm = CodeMap.empty()
    tables = {canonical(t.at): t for t in hints.jump_tables}
    rejected = {canonical(a) for a in hints.reject}
    pointers = {canonical(p.at): p for p in hints.code_pointers}
    seen_conflicts = set()
    owner = {}
    seen_overlaps = set()
    work = []

    for entry in list(entries) + list(hints.entries):
        addr = canonical(entry.addr)
        cm.labels.add(addr)
        work.append((addr, entry.m8, entry.x8, ()))

    def target(addr, instr_addr, m8, x8, keep=()):
        if _pc_or_none(rom, addr) is None:
            cm.stops.append(Stop(instr_addr, "non_rom_target"))
            return False
        cm.labels.add(addr)
        work.append((addr, m8, x8, keep))
        return True

    for ct in hints.code_tables:
        size = 3 if ct.long else 2
        tpc = _pc_or_none(rom, ct.table)
        last = ct.stride * (ct.count - 1) + size
        if ct.count < 1 or tpc is None or tpc + last > len(rom):
            cm.stops.append(Stop(canonical(ct.table), "non_rom_target"))
            continue
        for i in range(ct.count):
            raw = int.from_bytes(rom[tpc + ct.stride * i:tpc + ct.stride * i + size], "little")
            dest = raw if ct.long else (ct.bank << 16) | raw
            target(canonical(dest), canonical(ct.table), ct.m8, ct.x8)

    while work:
        addr, m8, x8, stack = work.pop()
        while True:
            addr = canonical(addr)
            pc = _pc_or_none(rom, addr)
            if pc is None:
                cm.stops.append(Stop(addr, "non_rom"))
                break
            if addr in cm.flags:
                if cm.flags[addr] != (m8, x8):
                    key = (addr, cm.flags[addr], (m8, x8))
                    if key not in seen_conflicts:
                        seen_conflicts.add(key)
                        cm.conflicts.append(Conflict(addr, cm.flags[addr], (m8, x8)))
                break
            if addr in owner:
                if addr not in seen_overlaps:
                    seen_overlaps.add(addr)
                    cm.stops.append(Stop(addr, "overlap"))
                break
            size = instr_size(rom[pc], m8, x8)
            if (addr & 0xFFFF) + size > 0x10000:
                cm.stops.append(Stop(addr, "bank_cross"))
                break
            if pc + size > len(rom):
                cm.stops.append(Stop(addr, "non_rom"))
                break
            instr = decode(rom, pc, addr, m8, x8)
            cm.instrs[addr] = instr
            for b in range(1, size):
                owner[addr + b] = addr
            cm.flags[addr] = (m8, x8)
            mn = instr.mnemonic
            next_addr = addr + size
            ends = mn in ENDS_PATH
            inline_count = 0

            if mn == "REP":
                if instr.operand & 0x20:
                    m8 = False
                if instr.operand & 0x10:
                    x8 = False
            elif mn == "SEP":
                if instr.operand & 0x20:
                    m8 = True
                if instr.operand & 0x10:
                    x8 = True
            elif mn == "PHP":
                stack = stack + ((m8, x8),)
            elif mn == "PLP":
                if stack:
                    m8, x8 = stack[-1]
                    stack = stack[:-1]
                else:
                    cm.stops.append(Stop(addr, "plp_unknown"))
            elif mn in ("JSR", "JSL", "JMP", "JML") and instr.mode in INDIRECT_MODES:
                table = tables.get(addr)
                if table is None and auto_tables and addr not in rejected:
                    table = _guess_table(rom, instr)
                    if table is not None:
                        cm.auto_tables.append(table)
                if table is None:
                    cm.stops.append(Stop(addr, "indirect"))
                else:
                    tpc = _pc_or_none(rom, table.table)
                    if tpc is None or tpc + 2 * table.count > len(rom):
                        cm.stops.append(Stop(addr, "non_rom_target"))
                    else:
                        for i in range(table.count):
                            ptr = int.from_bytes(rom[tpc + 2 * i:tpc + 2 * i + 2], "little")
                            target(canonical((table.bank << 16) | ptr), addr, m8, x8, stack if mn in ("JMP", "JML") else ())
            elif mn in ("JSR", "JSL", "JMP", "JML"):
                dest = _jump_target(instr)
                ok = target(dest, addr, m8, x8, stack if mn in ("JMP", "JML") else ())
                if mn in ("JSR", "JSL") and ok and dest in hints.returns:
                    m8, x8 = hints.returns[dest]
                if mn in ("JSR", "JSL") and ok:
                    inline_count = hints.inline_args.get(dest, 0)
            elif instr.mode in ("relative", "relative_long"):
                target(canonical(instr.operand), addr, m8, x8, stack)

            pointer = pointers.get(addr)
            if pointer is not None and size == 3 and instr.mode != "relative_long":
                dest = canonical((pointer.bank << 16) | instr.operand)
                target(dest, addr, pointer.m8, pointer.x8)

            if ends:
                break
            if (addr & 0xFFFF) + size == 0x10000:
                cm.stops.append(Stop(addr, "bank_cross"))
                break
            if inline_count:
                if (next_addr & 0xFFFF) + inline_count > 0x10000:
                    cm.stops.append(Stop(addr, "bank_cross"))
                    break
                cm.inline_data[next_addr] = inline_count
                for b in range(inline_count):
                    owner.setdefault(next_addr + b, next_addr)
                next_addr += inline_count
            addr = next_addr
    return cm


VECTORS = (
    ("NMI", 0xFFEA),
    ("IRQ", 0xFFEE),
    ("RESET", 0xFFFC),
    ("COP", 0xFFE4),
    ("BRK", 0xFFE6),
)


def vector_entries(rom):
    entries = []
    skipped = []
    for name, at in VECTORS:
        pc = snes_to_pc(at)
        ptr = int.from_bytes(rom[pc:pc + 2], "little")
        if ptr < 0x8000:
            skipped.append((name, ptr))
        else:
            entries.append(Entry(ptr, True, True))
    return entries, skipped


def trace_project(rom, root):
    import os

    hints = load_hints(os.path.join(root, "config", "hints.yaml"))
    entries, _ = vector_entries(rom)
    return trace(rom, entries, hints)


def summarize(cm):
    reasons = {}
    for stop in cm.stops:
        reasons[stop.reason] = reasons.get(stop.reason, 0) + 1
    return {
        "instructions": len(cm.instrs),
        "code_bytes": sum(i.size for i in cm.instrs.values()),
        "labels": len(cm.labels),
        "stops": reasons,
        "conflicts": len(cm.conflicts),
    }


def main():
    import os

    from tools.rom import load_rom, rom_path

    rom = load_rom(rom_path())
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    _, skipped = vector_entries(rom)
    for name, ptr in skipped:
        print(f"skipped {name} vector: ${ptr:04X} is below $8000")
    summary = summarize(trace_project(rom, root))
    print(f"instructions: {summary['instructions']}")
    print(f"code bytes: {summary['code_bytes']}")
    print(f"labels: {summary['labels']}")
    for reason in sorted(summary["stops"]):
        print(f"stops {reason}: {summary['stops'][reason]}")
    print(f"conflicts: {summary['conflicts']}")


if __name__ == "__main__":
    main()
