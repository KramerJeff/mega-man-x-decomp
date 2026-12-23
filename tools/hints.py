import os
from dataclasses import dataclass, field

import yaml

from tools.offset_words import FORMS
from tools.rom import canonical, fmt_addr, parse_snes_addr, pc_or_none
from tools.structs import SNAKE_CASE, load_project_structs


@dataclass
class Entry:
    addr: int
    m8: bool
    x8: bool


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
class CodePointerHalves:
    hi: int
    lo: int
    bank: int
    m8: bool
    x8: bool


@dataclass
class DataPointer:
    at: int
    bank: int


@dataclass
class DataPointerPair:
    lo: int
    bank_at: int
    bank: int | None = None


@dataclass
class DataPointerHalves:
    hi: int
    lo: int
    bank: int


@dataclass
class DataTable:
    table: int
    count: int
    bank: int


@dataclass
class LongDataTable:
    table: int
    count: int
    record: bool = False


@dataclass
class RecordPointers:
    start: int
    stride: int
    offset: int
    bank: int
    count: int = None
    end: int = None
    end_byte: int = None
    long: bool = False


@dataclass
class CodeTable:
    table: int
    count: int
    bank: int
    m8: bool
    x8: bool
    stride: int = None
    long: bool = False

    def __post_init__(self):
        if self.stride is None:
            self.stride = 3 if self.long else 2


@dataclass
class OffsetTable:
    base: int
    end: int
    note: str
    form: str | None = None


@dataclass
class DirectPage:
    at: int
    value: int | None
    struct: str | None


@dataclass
class IndexRegister:
    at: int
    reg: str
    struct: str


@dataclass
class IndexedBase:
    at: int
    symbol: str


@dataclass
class Hints:
    jump_tables: list = field(default_factory=list)
    returns: dict = field(default_factory=dict)
    entries: list = field(default_factory=list)
    reject: list = field(default_factory=list)
    code_pointers: list = field(default_factory=list)
    code_tables: list = field(default_factory=list)
    inline_args: dict = field(default_factory=dict)
    data_banks: dict = field(default_factory=dict)
    code_pointer_halves: list = field(default_factory=list)
    data_tables: list = field(default_factory=list)
    record_pointers: list = field(default_factory=list)
    data_pointers: list = field(default_factory=list)
    data_pointer_pairs: list = field(default_factory=list)
    data_pointer_halves: list = field(default_factory=list)
    offset_tables: list = field(default_factory=list)
    long_data_tables: list = field(default_factory=list)
    direct_pages: list = field(default_factory=list)
    index_registers: list = field(default_factory=list)
    indexed_bases: list = field(default_factory=list)
    not_routines: list = field(default_factory=list)


def parse_addr(value):
    if isinstance(value, int):
        return value
    if isinstance(value, str) and ":" in value:
        text = value.strip()
        return parse_snes_addr(text) | ((int(text[1:3], 16) & 0x80) << 16)
    text = str(value).strip()
    if text.startswith("$"):
        return int(text[1:], 16)
    return int(text, 0)


SECTIONS = {
    "jump_tables",
    "returns",
    "entries",
    "reject",
    "code_pointers",
    "code_tables",
    "inline_args",
    "data_banks",
    "code_pointer_halves",
    "data_tables",
    "record_pointers",
    "data_pointers",
    "data_pointer_pairs",
    "data_pointer_halves",
    "offset_tables",
    "long_data_tables",
    "direct_pages",
    "index_registers",
    "indexed_bases",
    "not_routines",
}

ITEM_KEYS = {
    "jump_tables": ("at", "table", "count", "bank"),
    "entries": ("addr", "m8", "x8"),
    "code_pointers": ("at", "bank", "m8", "x8"),
    "code_pointer_halves": ("hi", "lo", "bank", "m8", "x8"),
    "data_tables": ("table", "count", "bank"),
    "record_pointers": ("start", "stride", "offset"),
    "data_pointers": ("at", "bank"),
    "data_pointer_pairs": ("lo", "bank_at", "bank"),
    "data_pointer_halves": ("hi", "lo", "bank"),
    "code_tables": ("table", "count", "bank", "m8", "x8"),
    "offset_tables": ("base", "end", "note"),
    "long_data_tables": ("table", "count"),
    "direct_pages": ("at",),
    "index_registers": ("at", "reg", "struct"),
    "indexed_bases": ("at", "symbol"),
}
OPTIONAL_KEYS = {
    "offset_tables": ("form",),
    "code_tables": ("stride", "long"),
    "record_pointers": ("bank", "count", "end", "end_byte", "long"),
    "direct_pages": ("value", "struct"),
}


def _addr(where, key, value):
    if isinstance(value, bool):
        raise ValueError(f"{where}: bad address {value!r} for {key}")
    try:
        return parse_addr(value)
    except (ValueError, TypeError):
        raise ValueError(f"{where}: bad address {value!r} for {key}") from None


def _flag(where, key, value):
    if not isinstance(value, bool):
        raise ValueError(f"{where}: {key} must be a boolean")
    return value


def _items(raw, section):
    items = raw.get(section) or []
    if not isinstance(items, list):
        raise ValueError(f"{section}: expected a list")
    required = ITEM_KEYS[section]
    allowed = set(required) | set(OPTIONAL_KEYS.get(section, ()))
    for index, item in enumerate(items):
        where = f"{section}[{index}]"
        if not isinstance(item, dict):
            raise ValueError(f"{where}: expected a mapping")
        for key in required:
            if key not in item:
                raise ValueError(f"{where}: missing {key}")
        for key in item:
            if key not in allowed:
                raise ValueError(f"{where}: unknown key {key}")
        yield index, where, item


def _positive(where, item, key):
    value = item[key]
    if not isinstance(value, int) or isinstance(value, bool) or value < 1:
        raise ValueError(f"{where}: {key} must be a positive integer")
    return value


def _bounded(where, key, value, limit):
    if isinstance(value, bool):
        raise ValueError(f"{where}: bad value {value!r} for {key}")
    try:
        number = parse_addr(value)
    except (ValueError, TypeError):
        raise ValueError(f"{where}: bad value {value!r} for {key}") from None
    if number < 0 or number > limit:
        raise ValueError(f"{where}: {key} {value!r} is out of range")
    return number


def _record_pointers(where, r):
    given = [key for key in ("count", "end", "end_byte") if key in r]
    if len(given) != 1:
        raise ValueError(f"{where}: needs exactly one of count, end, end_byte")
    stride = _positive(where, r, "stride")
    offset = r["offset"]
    if not isinstance(offset, int) or isinstance(offset, bool) or offset < 0:
        raise ValueError(f"{where}: offset must be a non-negative integer")
    long = _flag(where, "long", r["long"]) if "long" in r else False
    if long and "bank" in r:
        raise ValueError(f"{where}: long record_pointers take no bank")
    if not long and "bank" not in r:
        raise ValueError(f"{where}: missing bank")
    width = 3 if long else 2
    if offset + width > stride:
        raise ValueError(f"{where}: offset {offset} leaves no room for a word inside stride {stride}")
    return RecordPointers(
        _addr(where, "start", r["start"]),
        stride,
        offset,
        None if long else _addr(where, "bank", r["bank"]),
        _positive(where, r, "count") if "count" in r else None,
        _bounded(where, "end", r["end"], 0xFFFF) if "end" in r else None,
        _bounded(where, "end_byte", r["end_byte"], 0xFF) if "end_byte" in r else None,
        long,
    )


POINTER_MNEMONICS = {"LDA", "LDX", "LDY", "ADC", "CMP", "CPX", "CPY", "PEA"}
HALF_LOADS = {("LDA", "immediate_m"), ("LDX", "immediate_x"), ("LDY", "immediate_x")}


def _offset_table(where, o):
    base = _addr(where, "base", o["base"])
    end = _addr(where, "end", o["end"])
    note = o["note"]
    if not isinstance(note, str) or not SNAKE_CASE.match(note):
        raise ValueError(f"{where}: note {note!r} must be snake_case")
    if canonical(base) >> 16 != canonical(end) >> 16:
        raise ValueError(f"{where}: base and end must be in the same bank")
    if canonical(base) >= canonical(end):
        raise ValueError(f"{where}: base {fmt_addr(canonical(base))} must be before end {fmt_addr(canonical(end))}")
    form = o.get("form")
    if form is not None and form not in FORMS:
        raise ValueError(f"{where}: form {form!r} is not one of {', '.join(sorted(FORMS))}")
    return OffsetTable(base, end, note, form)


def _direct_page(where, d):
    given = [key for key in ("value", "struct") if key in d]
    if len(given) != 1:
        raise ValueError(f"{where}: needs exactly one of value, struct")
    at = _addr(where, "at", d["at"])
    if "value" in d:
        return DirectPage(at, _bounded(where, "value", d["value"], 0xFFFF), None)
    if not isinstance(d["struct"], str) or not SNAKE_CASE.match(d["struct"]):
        raise ValueError(f"{where}: struct {d['struct']!r} must be a snake_case struct name")
    return DirectPage(at, None, d["struct"])


def _index_register(where, item):
    at = _addr(where, "at", item["at"])
    if item["reg"] not in ("x", "y"):
        raise ValueError(f"{where}: reg {item['reg']!r} must be x or y")
    if not isinstance(item["struct"], str) or not SNAKE_CASE.match(item["struct"]):
        raise ValueError(f"{where}: struct {item['struct']!r} must be a snake_case struct name")
    return IndexRegister(at, item["reg"], item["struct"])


def _indexed_base(where, item):
    at = _addr(where, "at", item["at"])
    if not isinstance(item["symbol"], str) or not SNAKE_CASE.match(item["symbol"]):
        raise ValueError(f"{where}: symbol {item['symbol']!r} must be a snake_case symbol name")
    return IndexedBase(at, item["symbol"])


def check_index_register_structs(hints, structs):
    for i in hints.index_registers:
        if i.struct not in structs:
            raise ValueError(f"index_registers {fmt_addr(canonical(i.at))}: unknown struct {i.struct}")


def check_direct_page_structs(hints, structs):
    for d in hints.direct_pages:
        if d.struct is not None and d.struct not in structs:
            raise ValueError(f"direct_pages {fmt_addr(canonical(d.at))}: unknown struct {d.struct}")


def check_offset_overlaps(tables):
    ordered = sorted(tables, key=lambda t: canonical(t.base))
    for first, second in zip(ordered, ordered[1:]):
        if canonical(second.base) <= canonical(first.end):
            raise ValueError(f"offset_tables {first.note} and {second.note} overlap")


def _in_bank(rom, at, width):
    pc = pc_or_none(rom, at)
    return pc is not None and (at & 0xFFFF) + width <= 0x10000 and pc + width <= len(rom)


def record_pointer_sites(rom, rp):
    start = canonical(rp.start)
    width = 2 if rp.end is not None else 1 if rp.end_byte is not None else 0
    if not _in_bank(rom, start, 0):
        raise ValueError(f"record_pointers {fmt_addr(start)}: start outside the ROM")
    sites = []
    while rp.count is None or len(sites) < rp.count:
        at = start + rp.stride * len(sites)
        if rp.count is None:
            if not _in_bank(rom, at, width):
                raise ValueError(f"record_pointers {fmt_addr(start)}: no terminator before the end of the bank")
            pc = pc_or_none(rom, at)
            if int.from_bytes(rom[pc:pc + width], "little") == (rp.end if rp.end is not None else rp.end_byte):
                break
        if not _in_bank(rom, at + rp.offset, 3 if rp.long else 2):
            if rp.count is None:
                raise ValueError(f"record_pointers {fmt_addr(start)}: no terminator before the end of the bank")
            raise ValueError(f"record_pointers {fmt_addr(start)}: record {len(sites)} runs past the bank")
        sites.append(at + rp.offset)
    return sites


def record_pointer_span(rom, rp):
    start = canonical(rp.start)
    return start, start + rp.stride * len(record_pointer_sites(rom, rp))


def expand_record_pointers(rom, hints):
    tables = []
    for rp in hints.record_pointers:
        if not rp.long:
            tables.extend(DataTable(site, 1, rp.bank) for site in record_pointer_sites(rom, rp))
    return tables


def expand_long_record_pointers(rom, hints):
    tables = []
    for rp in hints.record_pointers:
        if rp.long:
            tables.extend(LongDataTable(site, 1, record=True) for site in record_pointer_sites(rom, rp))
    return tables


def _return_flags(key, value):
    where = f"returns {fmt_addr(key)}"
    if isinstance(value, dict) and set(value) == {"m8", "x8"}:
        return _flag(where, "m8", value["m8"]), _flag(where, "x8", value["x8"])
    if isinstance(value, (list, tuple)) and len(value) == 2:
        return _flag(where, "m8", value[0]), _flag(where, "x8", value[1])
    raise ValueError(f"{where}: expected [m8, x8] or {{m8:, x8:}}")


def _mapping(raw, section):
    value = raw.get(section) or {}
    if not isinstance(value, dict):
        raise ValueError(f"{section}: expected a mapping")
    return value


MAPPING_SECTIONS = ("returns", "inline_args", "data_banks")


def _check_mapping_keys(text):
    root = yaml.compose(text)
    if not isinstance(root, yaml.MappingNode):
        return
    names = set()
    for key_node, _ in root.value:
        if key_node.value in names:
            raise ValueError(f"section {key_node.value} is listed twice")
        names.add(key_node.value)
    for key_node, value_node in root.value:
        section = key_node.value
        if section not in MAPPING_SECTIONS or not isinstance(value_node, yaml.MappingNode):
            continue
        seen = set()
        for inner, _ in value_node.value:
            try:
                addr = canonical(parse_addr(inner.value))
            except (ValueError, TypeError):
                continue
            if addr in seen:
                raise ValueError(f"{section} {fmt_addr(addr)} is listed twice")
            seen.add(addr)


def _check_unique(section, addresses):
    seen = set()
    for addr in addresses:
        addr = canonical(addr)
        if addr in seen:
            raise ValueError(f"{section} {fmt_addr(addr)} is listed twice")
        seen.add(addr)


def _addresses(raw, section):
    listed = raw.get(section) or []
    if not isinstance(listed, list):
        raise ValueError(f"{section}: expected a list")
    return [canonical(_addr(f"{section}[{i}]", "address", a)) for i, a in enumerate(listed)]


def load_hints(path):
    with open(path, "r", encoding="utf-8") as f:
        text = f.read()
    _check_mapping_keys(text)
    raw = yaml.safe_load(text) or {}
    if not isinstance(raw, dict):
        raise ValueError("hints file must be a mapping of sections")
    for key in raw:
        if key not in SECTIONS:
            raise ValueError(f"unknown hint section {key}")
    tables = [
        JumpTable(
            _addr(where, "at", t["at"]),
            _addr(where, "table", t["table"]),
            _positive(where, t, "count"),
            _addr(where, "bank", t["bank"]),
        )
        for _, where, t in _items(raw, "jump_tables")
    ]
    returns = {}
    for k, v in _mapping(raw, "returns").items():
        callee = canonical(_addr("returns", "address", k))
        returns[callee] = _return_flags(callee, v)
    entries = [
        Entry(
            _addr(where, "addr", e["addr"]),
            _flag(where, "m8", e["m8"]),
            _flag(where, "x8", e["x8"]),
        )
        for _, where, e in _items(raw, "entries")
    ]
    reject = _addresses(raw, "reject")
    not_routines = _addresses(raw, "not_routines")
    pointers = [
        CodePointer(
            _addr(where, "at", p["at"]),
            _addr(where, "bank", p["bank"]),
            _flag(where, "m8", p["m8"]),
            _flag(where, "x8", p["x8"]),
        )
        for _, where, p in _items(raw, "code_pointers")
    ]
    code_tables = []
    for _, where, t in _items(raw, "code_tables"):
        stride = _positive(where, t, "stride") if "stride" in t else None
        code_tables.append(
            CodeTable(
                _addr(where, "table", t["table"]),
                _positive(where, t, "count"),
                _addr(where, "bank", t["bank"]),
                _flag(where, "m8", t["m8"]),
                _flag(where, "x8", t["x8"]),
                stride,
                _flag(where, "long", t["long"]) if "long" in t else False,
            )
        )
    halves = [
        CodePointerHalves(
            _addr(where, "hi", h["hi"]),
            _addr(where, "lo", h["lo"]),
            _addr(where, "bank", h["bank"]),
            _flag(where, "m8", h["m8"]),
            _flag(where, "x8", h["x8"]),
        )
        for _, where, h in _items(raw, "code_pointer_halves")
    ]
    data_tables = [
        DataTable(
            _addr(where, "table", t["table"]),
            _positive(where, t, "count"),
            _addr(where, "bank", t["bank"]),
        )
        for _, where, t in _items(raw, "data_tables")
    ]
    long_data_tables = [
        LongDataTable(_addr(where, "table", t["table"]), _positive(where, t, "count"))
        for _, where, t in _items(raw, "long_data_tables")
    ]
    record_pointers = [_record_pointers(where, r) for _, where, r in _items(raw, "record_pointers")]
    data_pointers = [
        DataPointer(_addr(where, "at", p["at"]), _addr(where, "bank", p["bank"]))
        for _, where, p in _items(raw, "data_pointers")
    ]
    data_pointer_pairs = [
        DataPointerPair(_addr(where, "lo", p["lo"]), _addr(where, "bank_at", p["bank_at"]), _addr(where, "bank", p["bank"]))
        for _, where, p in _items(raw, "data_pointer_pairs")
    ]
    data_pointer_halves = [
        DataPointerHalves(_addr(where, "hi", h["hi"]), _addr(where, "lo", h["lo"]), _addr(where, "bank", h["bank"]))
        for _, where, h in _items(raw, "data_pointer_halves")
    ]
    offset_tables = [_offset_table(where, o) for _, where, o in _items(raw, "offset_tables")]
    check_offset_overlaps(offset_tables)
    direct_pages = [_direct_page(where, d) for _, where, d in _items(raw, "direct_pages")]
    index_registers = [_index_register(where, i) for _, where, i in _items(raw, "index_registers")]
    seen_index = set()
    for i in index_registers:
        key = (canonical(i.at), i.reg)
        if key in seen_index:
            raise ValueError(f"index_registers {fmt_addr(key[0])} {i.reg} is listed twice")
        seen_index.add(key)
    indexed_bases = [_indexed_base(where, b) for _, where, b in _items(raw, "indexed_bases")]
    inline_args = {}
    for key, count in _mapping(raw, "inline_args").items():
        callee = canonical(_addr("inline_args", "address", key))
        if not isinstance(count, int) or isinstance(count, bool) or count < 1:
            raise ValueError(f"inline_args {fmt_addr(callee)} needs a positive byte count")
        inline_args[callee] = count
    data_banks = {}
    for key, value in _mapping(raw, "data_banks").items():
        site = canonical(_addr("data_banks", "address", key))
        bank = _addr("data_banks", "bank", value)
        if bank < 0 or bank > 0xFF:
            raise ValueError(f"data_banks {fmt_addr(site)}: bank {value!r} is not a byte")
        data_banks[site] = bank
    _check_unique("jump_tables", (t.at for t in tables))
    _check_unique("entries", (e.addr for e in entries))
    _check_unique("direct_pages", (d.at for d in direct_pages))
    _check_unique("indexed_bases", (b.at for b in indexed_bases))
    _check_unique("reject", reject)
    _check_unique("not_routines", not_routines)
    _check_unique("code_pointers", (p.at for p in pointers))
    _check_unique("code_tables", (t.table for t in code_tables))
    _check_unique(
        "code_pointer_halves",
        [a for h in halves for a in (h.hi, h.lo)] + [p.at for p in pointers],
    )
    _check_unique("data_tables", (t.table for t in data_tables))
    _check_unique("long_data_tables", (t.table for t in long_data_tables))
    _check_unique("record_pointers", (r.start for r in record_pointers))
    _check_unique(
        "data_pointers",
        [p.at for p in data_pointers]
        + [a for p in data_pointer_pairs for a in (p.lo, p.bank_at)]
        + [p.at for p in pointers]
        + [a for h in halves for a in (h.hi, h.lo)],
    )
    _check_unique(
        "data_pointer_halves",
        [a for h in data_pointer_halves for a in (h.hi, h.lo)]
        + [p.at for p in data_pointers]
        + [a for p in data_pointer_pairs for a in (p.lo, p.bank_at)]
        + [p.at for p in pointers]
        + [a for h in halves for a in (h.hi, h.lo)],
    )
    return Hints(
        tables, returns, entries, reject, pointers, code_tables, inline_args, data_banks, halves, data_tables,
        record_pointers, data_pointers, data_pointer_pairs, data_pointer_halves, offset_tables,
        long_data_tables, direct_pages, index_registers, indexed_bases, not_routines,
    )


def _keyed(hints):
    keyed = {}
    for t in hints.jump_tables:
        keyed[("jump_tables", canonical(t.at))] = t
    for e in hints.entries:
        keyed[("entries", canonical(e.addr))] = e
    for p in hints.code_pointers:
        keyed[("code_pointers", canonical(p.at))] = p
    for t in hints.code_tables:
        keyed[("code_tables", canonical(t.table))] = t
    for t in hints.data_tables:
        keyed[("data_tables", canonical(t.table))] = t
    for t in hints.long_data_tables:
        keyed[("long_data_tables", canonical(t.table))] = t
    for r in hints.record_pointers:
        keyed[("record_pointers", canonical(r.start))] = r
    for h in hints.code_pointer_halves:
        keyed[("code_pointer_halves", canonical(h.hi))] = h
        keyed[("code_pointer_halves", canonical(h.lo))] = h
    for p in hints.data_pointers:
        keyed[("data_pointers", canonical(p.at))] = p
    for p in hints.data_pointer_pairs:
        keyed[("data_pointer_pairs", canonical(p.lo))] = p
        keyed[("data_pointer_pairs", canonical(p.bank_at))] = p
    for h in hints.data_pointer_halves:
        keyed[("data_pointer_halves", canonical(h.hi))] = h
        keyed[("data_pointer_halves", canonical(h.lo))] = h
    for a, v in hints.returns.items():
        keyed[("returns", canonical(a))] = v
    for a, v in hints.inline_args.items():
        keyed[("inline_args", canonical(a))] = v
    for a, v in hints.data_banks.items():
        keyed[("data_banks", canonical(a))] = v
    for a in hints.reject:
        keyed[("reject", canonical(a))] = a
    for a in hints.not_routines:
        keyed[("not_routines", canonical(a))] = a
    for i in hints.index_registers:
        keyed[("index_registers", canonical(i.at), i.reg)] = i
    for d in hints.direct_pages:
        keyed[("direct_pages", canonical(d.at))] = d
    for b in hints.indexed_bases:
        keyed[("indexed_bases", canonical(b.at))] = b
    return keyed


def merge_hints(first, second, first_name="hints.yaml", second_name="hints_generated.yaml"):
    clash = sorted(set(_keyed(first)) & set(_keyed(second)))
    if clash:
        section, addr = clash[0][:2]
        if len(clash[0]) > 2:
            raise ValueError(f"{section} {fmt_addr(addr)} {clash[0][2]} is in both {first_name} and {second_name}")
        raise ValueError(f"{section} {fmt_addr(addr)} is in both {first_name} and {second_name}")
    offset_tables = first.offset_tables + second.offset_tables
    check_offset_overlaps(offset_tables)
    return Hints(
        first.jump_tables + second.jump_tables,
        {**first.returns, **second.returns},
        first.entries + second.entries,
        first.reject + second.reject,
        first.code_pointers + second.code_pointers,
        first.code_tables + second.code_tables,
        {**first.inline_args, **second.inline_args},
        {**first.data_banks, **second.data_banks},
        first.code_pointer_halves + second.code_pointer_halves,
        first.data_tables + second.data_tables,
        first.record_pointers + second.record_pointers,
        first.data_pointers + second.data_pointers,
        first.data_pointer_pairs + second.data_pointer_pairs,
        first.data_pointer_halves + second.data_pointer_halves,
        offset_tables,
        first.long_data_tables + second.long_data_tables,
        first.direct_pages + second.direct_pages,
        first.index_registers + second.index_registers,
        first.indexed_bases + second.indexed_bases,
        first.not_routines + second.not_routines,
    )


def load_project_hints(root):
    main = load_hints(os.path.join(root, "config", "hints.yaml"))
    generated = os.path.join(root, "config", "hints_generated.yaml")
    hints = merge_hints(main, load_hints(generated)) if os.path.exists(generated) else main
    structs = load_project_structs(root)
    check_direct_page_structs(hints, structs)
    check_index_register_structs(hints, structs)
    return hints
