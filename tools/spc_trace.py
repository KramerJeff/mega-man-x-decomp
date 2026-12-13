import os
import re
from dataclasses import dataclass, field

import yaml

from tools.rom import canonical
from tools.spc_decode import format_spc, spc_decode

_TOKEN = re.compile(r"\{([a-z])\}")
_STOPS = {"bra", "jmp", "ret", "reti", "brk", "stop", "sleep"}
_ADDR = re.compile(r"^\$([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})$")
_ARAM = re.compile(r"^\$([0-9A-Fa-f]{4})$")


@dataclass
class SpcMap:
    instrs: dict = field(default_factory=dict)
    labels: set = field(default_factory=set)
    raw_branches: int = 0
    tables: dict = field(default_factory=dict)

    @property
    def code_bytes(self):
        return sum(i.size for i in self.instrs.values())


@dataclass(frozen=True)
class SpcBlock:
    name: str
    rom: int
    aram: int
    length: int
    kind: str
    entry: int = None
    entries: tuple = ()
    code_tables: tuple = ()
    data: tuple = ()

    @property
    def start(self):
        return self.rom

    @property
    def end(self):
        return self.rom + self.length


def _target(instr):
    kinds = _TOKEN.findall(instr.mode)
    if "r" in kinds:
        return instr.operands[-1]
    if instr.mnemonic in ("call", "jmp") and instr.mode == "{a}":
        return instr.operands[0]
    return None


def spc_trace(block_bytes, aram, entries, code_tables=()):
    end = aram + len(block_bytes)
    result = SpcMap()
    covered = {}
    table_cover = set()
    pending = list(entries)
    for table, count in code_tables:
        words = []
        for i in range(count):
            at = table + 2 * i
            if not (aram <= at and at + 2 <= end):
                raise ValueError(f"code table at ${table:04X} runs outside the block")
            pos = at - aram
            words.append(int.from_bytes(block_bytes[pos:pos + 2], "little"))
            table_cover.update((at, at + 1))
        result.tables[table] = words
        for word in words:
            if not aram <= word < end:
                raise ValueError(f"code table at ${table:04X} points outside the block: ${word:04X}")
        pending.extend(words)
    result.labels.update(pending)
    while pending:
        addr = pending.pop()
        while True:
            if addr in result.instrs:
                break
            if addr >= end:
                break
            if addr < aram:
                raise ValueError(f"entry ${addr:04X} is below the block")
            instr = spc_decode(block_bytes, addr - aram, addr)
            span = range(addr, addr + instr.size)
            for b in span:
                if b in covered or b in table_cover:
                    raise ValueError(f"instruction at ${addr:04X} overlaps another at ${b:04X}")
            for b in span:
                covered[b] = addr
            result.instrs[addr] = instr
            target = _target(instr)
            if target is not None:
                if aram <= target < end:
                    result.labels.add(target)
                    pending.append(target)
                else:
                    result.raw_branches += 1
            if instr.mnemonic in _STOPS:
                break
            addr += instr.size
    for addr in result.labels:
        if addr in covered and covered[addr] != addr:
            raise ValueError(f"label ${addr:04X} falls inside the instruction at ${covered[addr]:04X}")
    return result


def spc_label(addr):
    return f"spc_{addr:04X}"


def spc_lines(block_bytes, aram, spc, data_labels=()):
    end = aram + len(block_bytes)
    covered = {}
    for instr in spc.instrs.values():
        for b in range(instr.addr, instr.addr + instr.size):
            covered[b] = instr.addr
    for table, words in spc.tables.items():
        for b in range(table, table + 2 * len(words)):
            covered[b] = table
    labels = set(spc.labels) | set(spc.tables)
    for a in data_labels:
        if not aram <= a < end:
            raise ValueError(f"data address ${a:04X} is outside the block")
        if covered.get(a, a) != a:
            raise ValueError(f"data address ${a:04X} falls inside the code at ${covered[a]:04X}")
    labels.update(data_labels)
    names = {a: spc_label(a) for a in labels}
    lines = ["arch spc700", f"base ${aram:04X}"]
    pos = aram
    while pos < end:
        if pos in names:
            lines.append(names[pos] + ":")
        if pos in spc.instrs:
            instr = spc.instrs[pos]
            lines.append(format_spc(instr, names))
            pos += instr.size
        elif pos in spc.tables:
            for word in spc.tables[pos]:
                lines.append(f"dw {names[word]}")
            pos += 2 * len(spc.tables[pos])
        else:
            stop = pos + 1
            while stop < end and stop not in covered and stop not in names:
                stop += 1
            chunk = block_bytes[pos - aram:stop - aram]
            for i in range(0, len(chunk), 16):
                lines.append("db " + ",".join(f"${b:02X}" for b in chunk[i:i + 16]))
            pos = stop
    lines += ["base off", "arch 65816"]
    return lines, names


def _aram(text, where):
    match = _ARAM.match(str(text))
    if not match:
        raise ValueError(f"{where}: sound-RAM addresses look like $AAAA")
    return int(match.group(1), 16)


def _parse_block(entry, index):
    name = entry.get("name", index)
    match = _ADDR.match(str(entry.get("rom", "")))
    if not match:
        raise ValueError(f"spc block {name}: rom must look like $BB:AAAA")
    rom = canonical((int(match.group(1), 16) << 16) | int(match.group(2), 16))
    extra = {}
    if "entry" in entry:
        extra["entry"] = _aram(entry["entry"], f"spc block {name}")
    extra["entries"] = tuple(_aram(a, f"spc block {name}") for a in entry.get("entries", ()))
    extra["code_tables"] = tuple(
        (_aram(t["table"], f"spc block {name}"), t["count"]) for t in entry.get("code_tables", ())
    )
    extra["data"] = tuple(_aram(a, f"spc block {name}") for a in entry.get("data", ()))
    return SpcBlock(name, rom, _aram(entry["aram"], f"spc block {name}"), entry["length"], entry["kind"], **extra)


def load_spc_blocks(path):
    if not os.path.exists(path):
        return []
    with open(path, "r", encoding="utf-8") as f:
        raw = yaml.safe_load(f) or []
    return [_parse_block(entry, i) for i, entry in enumerate(raw)]
