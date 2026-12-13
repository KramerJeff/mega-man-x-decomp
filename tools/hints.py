from dataclasses import dataclass, field

import yaml

from tools.rom import canonical, fmt_addr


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
class Hints:
    jump_tables: list = field(default_factory=list)
    returns: dict = field(default_factory=dict)
    entries: list = field(default_factory=list)
    reject: list = field(default_factory=list)
    code_pointers: list = field(default_factory=list)
    code_tables: list = field(default_factory=list)
    inline_args: dict = field(default_factory=dict)


def parse_addr(value):
    if isinstance(value, int):
        return value
    text = str(value).strip().replace(":", "")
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
}


def _items(raw, section, keys):
    items = raw.get(section) or []
    for index, item in enumerate(items):
        if not isinstance(item, dict):
            raise ValueError(f"{section}[{index}]: expected a mapping")
        for key in keys:
            if key not in item:
                raise ValueError(f"{section}[{index}]: missing {key}")
        yield index, item


def _positive(section, index, item, key):
    value = item[key]
    if not isinstance(value, int) or isinstance(value, bool) or value < 1:
        raise ValueError(f"{section}[{index}]: {key} must be a positive integer")
    return value


def _return_flags(key, value):
    if isinstance(value, dict) and set(value) == {"m8", "x8"}:
        return bool(value["m8"]), bool(value["x8"])
    if isinstance(value, (list, tuple)) and len(value) == 2:
        return bool(value[0]), bool(value[1])
    raise ValueError(f"returns {fmt_addr(key)}: expected [m8, x8] or {{m8:, x8:}}")


def load_hints(path):
    with open(path, "r", encoding="utf-8") as f:
        raw = yaml.safe_load(f) or {}
    for key in raw:
        if key not in SECTIONS:
            raise ValueError(f"unknown hint section {key}")
    tables = [
        JumpTable(
            parse_addr(t["at"]),
            parse_addr(t["table"]),
            _positive("jump_tables", index, t, "count"),
            parse_addr(t["bank"]),
        )
        for index, t in _items(raw, "jump_tables", ("at", "table", "count", "bank"))
    ]
    returns = {}
    for k, v in (raw.get("returns") or {}).items():
        callee = canonical(parse_addr(k))
        returns[callee] = _return_flags(callee, v)
    entries = [
        Entry(parse_addr(e["addr"]), bool(e["m8"]), bool(e["x8"]))
        for _, e in _items(raw, "entries", ("addr", "m8", "x8"))
    ]
    reject = [canonical(parse_addr(a)) for a in raw.get("reject") or []]
    pointers = [
        CodePointer(parse_addr(p["at"]), parse_addr(p["bank"]), bool(p["m8"]), bool(p["x8"]))
        for _, p in _items(raw, "code_pointers", ("at", "bank", "m8", "x8"))
    ]
    code_tables = []
    for index, t in _items(raw, "code_tables", ("table", "count", "bank", "m8", "x8")):
        stride = _positive("code_tables", index, t, "stride") if "stride" in t else None
        code_tables.append(
            CodeTable(
                parse_addr(t["table"]),
                _positive("code_tables", index, t, "count"),
                parse_addr(t["bank"]),
                bool(t["m8"]),
                bool(t["x8"]),
                stride,
                bool(t.get("long", False)),
            )
        )
    inline_args = {}
    for key, count in (raw.get("inline_args") or {}).items():
        callee = canonical(parse_addr(key))
        if not isinstance(count, int) or isinstance(count, bool) or count < 1:
            raise ValueError(f"inline_args {fmt_addr(callee)} needs a positive byte count")
        inline_args[callee] = count
    return Hints(tables, returns, entries, reject, pointers, code_tables, inline_args)
