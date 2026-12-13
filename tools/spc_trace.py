import os
import re
from dataclasses import dataclass, field

import yaml

from tools.rom import canonical, fmt_addr, parse_aram_addr, parse_snes_addr, pc_or_none, pc_to_snes, snes_to_pc
from tools.spc_decode import format_spc, spc_decode

_TOKEN = re.compile(r"\{([a-z])\}")
_STOPS = {"bra", "jmp", "ret", "reti", "brk", "stop", "sleep"}
_KEYS = {"name", "rom", "aram", "length", "kind", "entry", "entries", "code_tables", "data"}
_KINDS = ("driver", "music", "samples", "data")
UPLOAD_BANK_BIAS = 0x89
MAX_CHAIN = 64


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
                result.raw_branches += 1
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
    try:
        return parse_aram_addr(text)
    except ValueError:
        raise ValueError(f"{where}: sound-RAM addresses look like $AAAA, got {text!r}") from None


def _aram_list(entry, key, where):
    values = entry.get(key, ())
    if not isinstance(values, (list, tuple)):
        raise ValueError(f"{where}: {key} must be a list")
    return tuple(_aram(a, where) for a in values)


def _code_tables(entry, where):
    items = entry.get("code_tables", ())
    if not isinstance(items, (list, tuple)):
        raise ValueError(f"{where}: code_tables must be a list")
    tables = []
    for item in items:
        if not isinstance(item, dict):
            raise ValueError(f"{where}: code_tables items must be mappings")
        unknown = set(item) - {"table", "count"}
        if unknown:
            raise ValueError(f"{where}: unknown code_tables keys {sorted(unknown)}")
        if "table" not in item or "count" not in item:
            raise ValueError(f"{where}: code_tables items need table and count")
        count = item["count"]
        if not isinstance(count, int) or isinstance(count, bool) or count < 1:
            raise ValueError(f"{where}: code_tables count must be a positive integer")
        tables.append((_aram(item["table"], where), count))
    return tuple(tables)


def _parse_block(entry, index):
    if not isinstance(entry, dict):
        raise ValueError(f"spc block {index}: expected a mapping")
    name = entry.get("name", index)
    where = f"spc block {name}"
    unknown = set(entry) - _KEYS
    if unknown:
        raise ValueError(f"{where}: unknown keys {sorted(unknown)}")
    for key in ("rom", "aram", "length", "kind"):
        if key not in entry:
            raise ValueError(f"{where}: missing {key}")
    if not isinstance(name, str) or not name:
        raise ValueError(f"spc block {index}: name must be a string")
    kind = entry["kind"]
    if kind not in _KINDS:
        raise ValueError(f"{where}: kind {kind!r} must be one of {', '.join(_KINDS)}")
    length = entry["length"]
    if not isinstance(length, int) or isinstance(length, bool) or length <= 0:
        raise ValueError(f"{where}: length must be a positive integer")
    try:
        rom = parse_snes_addr(entry["rom"])
    except ValueError:
        raise ValueError(f"{where}: rom must look like $BB:AAAA") from None
    if (rom & 0xFFFF) < 0x8000:
        raise ValueError(f"{where}: {fmt_addr(rom)} is not a ROM address")
    aram = _aram(entry["aram"], where)
    if aram + length > 0x10000:
        raise ValueError(f"{where}: runs past the end of sound-RAM")
    extra = {}
    if "entry" in entry:
        extra["entry"] = _aram(entry["entry"], where)
    extra["entries"] = _aram_list(entry, "entries", where)
    extra["code_tables"] = _code_tables(entry, where)
    extra["data"] = _aram_list(entry, "data", where)
    return SpcBlock(name, rom, aram, length, kind, **extra)


def load_spc_blocks(path):
    if not os.path.exists(path):
        return []
    with open(path, "r", encoding="utf-8") as f:
        raw = yaml.safe_load(f) or []
    if not isinstance(raw, list):
        raise ValueError("spc file must be a list")
    blocks = [_parse_block(entry, i) for i, entry in enumerate(raw)]
    names = set()
    for block in blocks:
        if block.name in names:
            raise ValueError(f"duplicate spc block name {block.name}")
        names.add(block.name)
    ordered = sorted(blocks, key=lambda b: snes_to_pc(b.start))
    for a, b in zip(ordered, ordered[1:]):
        if snes_to_pc(b.start) < snes_to_pc(a.start) + a.length:
            raise ValueError(f"spc blocks {a.name} and {b.name} overlap")
    return blocks


@dataclass(frozen=True)
class UploadEntry:
    index: int
    at: int
    word: int
    bank_byte: int

    @property
    def used(self):
        return self.word != 0 or self.bank_byte != 0

    @property
    def bank(self):
        return (self.bank_byte + UPLOAD_BANK_BIAS) & 0xFF

    @property
    def header(self):
        return canonical((self.bank << 16) | (self.word & 0x7FFF) | 0x8000)

    @property
    def mirror(self):
        return self.bank & 0x80


@dataclass(frozen=True)
class UploadChain:
    headers: tuple
    end_header: int
    entry: int


def read_upload_table(rom, table):
    pc = pc_or_none(rom, table)
    if pc is None or pc + 3 > len(rom):
        return []
    first = UploadEntry(0, table, int.from_bytes(rom[pc:pc + 2], "little"), rom[pc + 2])
    first_pc = pc_or_none(rom, first.header)
    if not first.used or first_pc is None or first_pc <= pc or (first_pc - pc) % 3:
        return []
    count = (first_pc - pc) // 3
    entries = []
    for i in range(count):
        at = pc + 3 * i
        entries.append(UploadEntry(i, table + 3 * i, int.from_bytes(rom[at:at + 2], "little"), rom[at + 2]))
    return entries


def walk_upload(rom, blocks, header):
    by_rom = {b.rom: b for b in blocks}
    headers = []
    at = header
    while len(headers) <= MAX_CHAIN:
        if (at & 0xFFFF) + 4 > 0x10000:
            return None
        pc = pc_or_none(rom, at)
        if pc is None or pc + 4 > len(rom):
            return None
        length = int.from_bytes(rom[pc:pc + 2], "little")
        aram = int.from_bytes(rom[pc + 2:pc + 4], "little")
        if length == 0:
            return UploadChain(tuple(headers), at, aram)
        block = by_rom.get(pc_to_snes(pc + 4))
        if block is None or block.length != length or block.aram != aram:
            return None
        headers.append((at, block))
        at = pc_to_snes(pc + 4 + length)
    return None
