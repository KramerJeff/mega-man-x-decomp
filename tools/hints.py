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
            raise ValueError(f"inline_args {fmt_addr(callee)} needs a positive byte count")
        inline_args[callee] = count
    return Hints(tables, returns, entries, reject, pointers, code_tables, inline_args)
