import argparse
import os
from dataclasses import dataclass

import yaml

from tools.rom import canonical, fmt_addr, load_rom, pc_to_snes, rom_path
from tools.hints import Entry, load_hints, parse_addr

CODE = 0x01
DATA = 0x02
JUMP_TARGET = 0x04
SUB_ENTRY = 0x08
INDEX_8 = 0x10
MEMORY_8 = 0x20

HINTS_PATH = os.path.join(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "config", "hints.yaml"
)


@dataclass
class CdlByte:
    offset: int
    code: bool
    data: bool
    jump_target: bool
    sub_entry: bool
    x8: bool
    m8: bool


def read_cdl(path, rom_size):
    with open(path, "rb") as f:
        raw = f.read()
    if len(raw) < rom_size:
        raise ValueError(f"cdl has {len(raw)} bytes, need at least {rom_size}")
    flags = raw[len(raw) - rom_size:]
    return [
        CdlByte(
            i,
            bool(b & CODE),
            bool(b & DATA),
            bool(b & JUMP_TARGET),
            bool(b & SUB_ENTRY),
            bool(b & INDEX_8),
            bool(b & MEMORY_8),
        )
        for i, b in enumerate(flags)
    ]


def cdl_to_entries(cdl):
    entries = [
        Entry(pc_to_snes(b.offset), b.m8, b.x8)
        for b in cdl
        if b.code and (b.sub_entry or b.jump_target)
    ]
    return sorted(entries, key=lambda e: e.addr)


def format_bank(bank):
    return f"${bank:02X}"


def _normalize(raw):
    tables = raw.get("jump_tables")
    if tables:
        raw["jump_tables"] = [
            {
                **t,
                "at": fmt_addr(parse_addr(t["at"])),
                "table": fmt_addr(parse_addr(t["table"])),
                "bank": format_bank(parse_addr(t["bank"])),
            }
            for t in tables
        ]
    returns = raw.get("returns")
    if returns:
        raw["returns"] = {fmt_addr(parse_addr(k)): v for k, v in returns.items()}


def merge_into_hints(hints_path, entries):
    with open(hints_path, "r", encoding="utf-8") as f:
        raw = yaml.safe_load(f) or {}
    existing = raw.get("entries") or []
    known = {canonical(parse_addr(e["addr"])) for e in existing}
    generated = os.path.join(os.path.dirname(hints_path), "hints_generated.yaml")
    if os.path.exists(generated):
        known |= {canonical(e.addr) for e in load_hints(generated).entries}
    added = 0
    for e in entries:
        key = canonical(e.addr)
        if key in known:
            continue
        known.add(key)
        existing.append({"addr": fmt_addr(e.addr), "m8": e.m8, "x8": e.x8})
        added += 1
    if added:
        raw["entries"] = existing
        _normalize(raw)
        with open(hints_path, "w", encoding="utf-8", newline="\n") as f:
            yaml.safe_dump(raw, f, sort_keys=False)
    return added


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("cdl")
    args = parser.parse_args(argv)
    rom = load_rom(rom_path())
    entries = cdl_to_entries(read_cdl(args.cdl, len(rom)))
    print(merge_into_hints(HINTS_PATH, entries))


if __name__ == "__main__":
    main()
