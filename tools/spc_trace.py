import os
import re
from bisect import bisect_right
from dataclasses import dataclass, field

import yaml

from tools.rom import canonical, fmt_addr, parse_aram_addr, parse_snes_addr, pc_or_none, pc_to_snes, snes_to_pc
from tools.spc_decode import format_spc, spc_decode
from tools.spc_track import SEQUENCE_BYTES, walk_tracks

_TOKEN = re.compile(r"\{([a-z])\}")
_STOPS = {"bra", "jmp", "ret", "reti", "brk", "stop", "sleep"}
_KEYS = {"name", "rom", "aram", "length", "kind", "entry", "entries", "code_tables", "data", "layout"}
_ITEM_KEYS = {"at", "kind", "count", "order", "stride", "name"}
_ITEM_KINDS = ("pointers", "directory", "records", "brr", "split", "tracks", "sequences")
_TRACK_KINDS = ("tracks", "sequences")
_LABEL = re.compile(r"^[a-z][a-z0-9_]*$")
BANK_BYTES = 0x8000
BRR_BLOCK = 9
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
class SpcLayoutItem:
    at: int
    kind: str
    end: int = 0
    count: int = 0
    order: str = "le"
    stride: int = 0
    name: str = None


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
    layout: tuple = ()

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


def _positive(item, key, where):
    value = item.get(key)
    if not isinstance(value, int) or isinstance(value, bool) or value < 1:
        raise ValueError(f"{where}: layout {item.get('kind')} item needs a positive integer {key}")
    return value


def _layout_item(item, where):
    if not isinstance(item, dict):
        raise ValueError(f"{where}: layout items must be mappings")
    unknown = set(item) - _ITEM_KEYS
    if unknown:
        raise ValueError(f"{where}: unknown layout keys {sorted(unknown)}")
    kind = item.get("kind")
    if kind not in _ITEM_KINDS:
        raise ValueError(f"{where}: layout kind {kind!r} must be one of {', '.join(_ITEM_KINDS)}")
    if "at" not in item:
        raise ValueError(f"{where}: layout items need at")
    at = _aram(item["at"], where)
    allowed = {"at", "kind"} | {"pointers": {"count", "order"}, "directory": {"count"}, "records": {"count", "stride", "name"}}.get(kind, set())
    extra = set(item) - allowed
    if extra:
        raise ValueError(f"{where}: layout {kind} item at ${at:04X} does not take {sorted(extra)}")
    fields = {}
    if kind in ("pointers", "directory", "records"):
        fields["count"] = _positive(item, "count", where)
    if kind == "records":
        fields["stride"] = _positive(item, "stride", where)
        if "name" in item:
            if not isinstance(item["name"], str) or not _LABEL.match(item["name"]):
                raise ValueError(f"{where}: records name must be lower snake_case")
            fields["name"] = item["name"]
    if kind == "pointers":
        order = item.get("order", "le")
        if order not in ("le", "be"):
            raise ValueError(f"{where}: pointers order must be le or be")
        fields["order"] = order
    return at, kind, fields


def _layout(raw, name, aram, length, where):
    if not isinstance(raw, (list, tuple)) or not raw:
        raise ValueError(f"{where}: layout must be a non-empty list")
    parsed = sorted((_layout_item(item, where) for item in raw), key=lambda p: p[0])
    limit = aram + length
    for at, _, _ in parsed:
        if not aram <= at < limit:
            raise ValueError(f"layout item at ${at:04X} is outside block {name}")
    items = []
    for i, (at, kind, fields) in enumerate(parsed):
        if kind == "pointers":
            span = 2 * fields["count"]
        elif kind == "directory":
            span = 4 * fields["count"]
        elif kind == "records":
            span = fields["stride"] * fields["count"]
        else:
            span = None
        if span is None:
            end = parsed[i + 1][0] if i + 1 < len(parsed) else limit
        else:
            end = at + span
        if end > limit:
            raise ValueError(f"layout item at ${at:04X} is outside block {name}")
        items.append(SpcLayoutItem(at, kind, end, **fields))
    for a, b in zip(items, items[1:]):
        if b.at < a.end or b.at == a.at:
            raise ValueError(f"layout items at ${a.at:04X} and ${b.at:04X} overlap")
    cursor = aram
    for item in items:
        if item.at != cursor:
            raise ValueError(f"layout of block {name} leaves ${cursor:04X}-${item.at:04X} uncovered")
        cursor = item.end
    if cursor != limit:
        raise ValueError(f"layout of block {name} leaves ${cursor:04X}-${limit:04X} uncovered")
    return tuple(items)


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
    if "layout" in entry:
        if kind == "driver":
            raise ValueError(f"{where}: a driver block cannot have a layout")
        extra["layout"] = _layout(entry["layout"], name, aram, length, where)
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


@dataclass(frozen=True)
class LayoutPiece:
    kind: str
    label: str
    aram: int
    length: int
    rom: int
    item: int
    asset: str = None
    first: str = None


@dataclass(frozen=True)
class SpcRef:
    block: SpcBlock
    label: str
    offset: int
    rom: int


@dataclass
class LayoutPlan:
    pieces: list = field(default_factory=list)
    refs: dict = field(default_factory=dict)


def stream_rom(block, aram):
    return pc_to_snes(snes_to_pc(block.rom) + aram - block.aram)


def _stream_bytes(rom, block, lo, hi):
    pc = snes_to_pc(block.rom) + lo - block.aram
    return rom[pc:pc + hi - lo]


def bank_parts(start, length):
    lo = snes_to_pc(start)
    hi = lo + length
    parts = []
    while lo < hi:
        cut = min(hi, (lo // BANK_BYTES + 1) * BANK_BYTES)
        parts.append((pc_to_snes(lo), cut - lo))
        lo = cut
    return parts


def upload_groups(rom, blocks, table=None):
    by_rom = {b.rom: b for b in blocks}
    followers = {}
    for block in blocks:
        end_pc = snes_to_pc(block.rom) + block.length
        follower = by_rom.get(pc_to_snes(end_pc + 4))
        if (
            follower is not None
            and end_pc + 4 <= len(rom)
            and int.from_bytes(rom[end_pc:end_pc + 2], "little") == follower.length
            and int.from_bytes(rom[end_pc + 2:end_pc + 4], "little") == follower.aram
        ):
            followers[block.name] = follower
    followed = {f.name for f in followers.values()}
    numbers = {}
    if table is not None:
        for entry in read_upload_table(rom, table):
            if entry.used:
                numbers.setdefault(entry.header, entry.index)
    groups = []
    for block in blocks:
        if block.name in followed:
            continue
        chain = [block]
        while chain[-1].name in followers:
            chain.append(followers[chain[-1].name])
        groups.append((numbers.get(pc_to_snes(snes_to_pc(block.rom) - 4)), chain))
    return groups


def _item_words(rom, block, item):
    width = 2 * item.count if item.kind == "pointers" else 4 * item.count
    data = _stream_bytes(rom, block, item.at, item.at + width)
    order = "big" if item.order == "be" else "little"
    return [int.from_bytes(data[i:i + 2], order) for i in range(0, len(data), 2)]


def _locate(entries, target, prefer):
    for block, item in sorted(entries, key=lambda e: e[0] is not prefer):
        if item.at <= target < item.end:
            return block, item
    return None


def _walk_sample(rom, block, start, bound):
    pos = start
    while True:
        if pos + BRR_BLOCK > bound:
            raise ValueError(f"BRR sample at ${start:04X} has no end block before ${bound:04X}")
        if _stream_bytes(rom, block, pos, pos + 1)[0] & 1:
            return pos + BRR_BLOCK
        pos += BRR_BLOCK


def _asset_pieces(block, kind, label, aram, length, item_at):
    parts = bank_parts(stream_rom(block, aram), length)
    if len(parts) > 26:
        raise ValueError(f"spc block {block.name}: item at ${item_at:04X} spans too many banks")
    pieces = []
    offset = 0
    for i, (start, size) in enumerate(parts):
        suffix = "" if len(parts) == 1 else "_" + chr(ord("a") + i)
        pieces.append(LayoutPiece(kind, label + suffix, aram + offset, size, start, item_at, (label + suffix).lower(), label + "_a" if i else None))
        offset += size
    return pieces


def _track_targets(rom, entries, cuts):
    refs = []
    opcodes = {}
    for block, item in entries:
        if item.kind not in _TRACK_KINDS:
            continue
        key = (block.name, item.at)
        named = {at: "track" for at in cuts.get(key, ())}
        starts = set(named)
        data = _stream_bytes(rom, block, item.at, item.end)
        found = {}
        sizes = {}
        if item.kind == "sequences":
            heads, starts = starts, set()
            for head in heads:
                named[head] = "sequence"
                sizes[head] = SEQUENCE_BYTES
                if head + SEQUENCE_BYTES > item.end:
                    raise ValueError(f"sequence at ${head:04X} runs past ${item.end:04X}")
                for at in range(head + 1, head + SEQUENCE_BYTES, 2):
                    found[at] = int.from_bytes(data[at - item.at:at - item.at + 2], "big")
                    starts.add(found[at])
            named.update((at, "track") for at in starts)
        track_sizes, addresses = walk_tracks(data, item.at, starts)
        clash = [h for h in sizes if any(at in track_sizes for at in range(h, h + SEQUENCE_BYTES))]
        if clash:
            raise ValueError(f"sequence at ${min(clash):04X} overlaps a track")
        sizes.update(track_sizes)
        found.update(addresses)
        for target in addresses.values():
            named.setdefault(target, "loop")
        cuts[key] = named
        spans = sorted((at, at + sizes[at]) for at in sizes if any(w in found for w in range(at, at + sizes[at])))
        opcodes[key] = spans
        refs += [(block, at, target) for at, target in sorted(found.items())]
    return refs, opcodes


def _track_pieces(block, item, cuts, spans):
    bname = block.name.lower()
    named = dict(cuts[(block.name, item.at)])
    named.setdefault(item.at, "part")
    edge = None
    first = bank_parts(stream_rom(block, item.at), item.end - item.at)[0][1]
    if item.at + first < item.end:
        edge = item.at + first
        for lo, hi in spans:
            if lo < edge < hi:
                raise ValueError(f"address opcode at ${lo:04X} in block {block.name} crosses a bank boundary")
        if edge not in named:
            before = max(at for at in named if at < edge)
            after = min([at for at in named if at > edge] + [item.end])
            named.setdefault(max([before] + [hi for _, hi in spans if before < hi <= edge]), "part")
            named.setdefault(min([after] + [lo for lo, _ in spans if edge <= lo < after]), "part")
            named.pop(item.end, None)
    points = sorted(named) + [item.end]
    pieces = []
    for lo, hi in zip(points, points[1:]):
        label = f"{bname}_{named[lo]}_{lo:04X}"
        if edge is not None and lo < edge < hi:
            pieces += _asset_pieces(block, named[lo], label, lo, hi - lo, item.at)
        else:
            pieces.append(LayoutPiece(named[lo], label, lo, hi - lo, stream_rom(block, lo), item.at))
    return pieces


def _chain_pieces(rom, chain, number):
    where = "??" if number is None else f"{number:02X}"
    entries = [(b, i) for b in chain for i in b.layout]
    plans = {b.name: LayoutPlan() for b in chain if b.layout}
    words = {}
    for block, item in entries:
        if item.kind in ("pointers", "directory"):
            words[(block.name, item.at)] = _item_words(rom, block, item)
    sample_starts = {}
    cuts = {}
    for block, item in entries:
        if item.kind not in ("pointers", "directory"):
            continue
        values = words[(block.name, item.at)]
        step = 2 if item.kind == "directory" else 1
        for i in range(0, len(values), step):
            word_at = item.at + 2 * i
            target = values[i]
            if target == 0 and item.kind == "pointers":
                continue
            found = _locate(entries, target, block)
            if found is None:
                noun = "directory entry" if item.kind == "directory" else "pointer"
                raise ValueError(f"{noun} at ${word_at:04X} names ${target:04X}, which starts no item in upload {where}")
            holder, hit = found
            if item.kind == "directory":
                if hit.kind != "brr":
                    raise ValueError(f"directory entry at ${word_at:04X} names ${target:04X}, which is not a BRR sample")
                sample_starts.setdefault((holder.name, hit.at), {}).setdefault(target, i // 2)
            elif hit.kind == "split" or hit.kind in _TRACK_KINDS:
                cuts.setdefault((holder.name, hit.at), set()).add(target)
            elif hit.kind == "brr":
                continue
            elif target != hit.at:
                raise ValueError(f"pointer at ${word_at:04X} names ${target:04X}, which starts no item in upload {where}")
    track_refs, opcodes = _track_targets(rom, entries, cuts)
    sample_ends = {}
    for block, item in entries:
        plan = plans[block.name]
        bname = block.name.lower()
        length = item.end - item.at
        if item.kind in ("pointers", "directory", "records"):
            label = f"{bname}_{item.name}" if item.name else f"{bname}_{item.kind}_{item.at:04X}"
            plan.pieces.append(LayoutPiece(item.kind, label, item.at, length, stream_rom(block, item.at), item.at))
        elif item.kind in _TRACK_KINDS:
            plan.pieces += _track_pieces(block, item, cuts, opcodes[(block.name, item.at)])
        elif item.kind == "split":
            points = sorted(cuts.get((block.name, item.at), set()) | {item.at})
            points.append(item.end)
            for lo, hi in zip(points, points[1:]):
                kind = "part" if lo == item.at and lo not in cuts.get((block.name, item.at), ()) else "track"
                plan.pieces += _asset_pieces(block, kind, f"{bname}_{kind}_{lo:04X}", lo, hi - lo, item.at)
        else:
            starts = sample_starts.get((block.name, item.at), {})
            ordered = sorted(starts)
            if not ordered or ordered[0] != item.at:
                raise ValueError(f"BRR item at ${item.at:04X} has no sample starting at ${item.at:04X}")
            bounds = ordered[1:] + [item.end]
            for lo, hi in zip(ordered, bounds):
                end = _walk_sample(rom, block, lo, hi)
                if end != hi:
                    raise ValueError(f"BRR sample at ${lo:04X} ends at ${end:04X}, leaving ${end:04X}-${hi:04X} in no sample")
                sample_ends[(block.name, lo)] = end
                plan.pieces += _asset_pieces(block, "brr", f"{bname}_brr_{starts[lo]:02X}", lo, hi - lo, item.at)
    for plan in plans.values():
        plan.pieces.sort(key=lambda p: p.aram)

    starts = {name: [p.aram for p in plan.pieces] for name, plan in plans.items()}

    def holding(name, target):
        i = bisect_right(starts[name], target) - 1
        piece = plans[name].pieces[i] if i >= 0 else None
        return piece if piece is not None and target < piece.aram + piece.length else None

    def ref(target, prefer):
        holder = next(b for b in [prefer, *chain] if b.name in plans and holding(b.name, target) is not None)
        piece = holding(holder.name, target)
        if piece.first:
            piece = next(p for p in plans[holder.name].pieces if p.label == piece.first)
        return SpcRef(holder, piece.label, target - piece.aram, piece.rom)

    for block, word_at, target in track_refs:
        plans[block.name].refs[word_at] = [ref(target, block)]

    for block, item in entries:
        if item.kind not in ("pointers", "directory"):
            continue
        values = words[(block.name, item.at)]
        out = []
        for i, target in enumerate(values):
            if item.kind == "pointers":
                located = _locate(entries, target, block) if target else None
                if located is not None and located[1].kind == "brr" and (located[0].name, target) not in sample_ends:
                    raise ValueError(f"pointer at ${item.at + 2 * i:04X} names ${target:04X}, which starts no item in upload {where}")
                out.append(ref(target, block) if target else None)
                continue
            if i % 2 == 0:
                out.append(ref(target, block))
                continue
            start = values[i - 1]
            holder = _locate(entries, start, block)[0]
            end = sample_ends[(holder.name, start)]
            if not start <= target < end:
                raise ValueError(f"loop at ${item.at + 2 * i:04X} names ${target:04X}, which is outside the sample at ${start:04X}")
            out.append(ref(target, holder))
        plans[block.name].refs[item.at] = out
    return plans


def resolve_layouts(rom, blocks, table=None):
    plans = {}
    for number, chain in upload_groups(rom, blocks, table):
        if any(b.layout for b in chain):
            plans.update(_chain_pieces(rom, chain, number))
    return plans
