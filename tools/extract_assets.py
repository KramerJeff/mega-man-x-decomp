import os
import re
import sys
from dataclasses import dataclass

import yaml

from tools.rom import fmt_addr, load_rom, parse_snes_addr, pc_to_snes, rom_path, snes_to_pc, verify_rom

NAME = re.compile(r"^[a-z][a-z0-9_]*$")


@dataclass(frozen=True)
class Asset:
    name: str
    start: int
    length: int
    kind: str

    @property
    def end(self):
        return self.start + self.length


def _parse(entry, index):
    if not isinstance(entry, dict):
        raise ValueError(f"asset {index}: expected a mapping")
    unknown = set(entry) - {"name", "start", "length", "kind"}
    if unknown:
        raise ValueError(f"asset {index}: unknown keys {sorted(unknown)}")
    name = entry.get("name")
    if not isinstance(name, str) or not NAME.match(name):
        raise ValueError(f"asset {index}: name {name!r} must be lower snake_case")
    try:
        start = parse_snes_addr(entry.get("start"))
    except ValueError:
        raise ValueError(f"asset {name}: start must look like $BB:AAAA") from None
    length = entry.get("length")
    if not isinstance(length, int) or isinstance(length, bool) or length <= 0:
        raise ValueError(f"asset {name}: length must be a positive integer")
    kind = entry.get("kind")
    if not isinstance(kind, str) or not kind:
        raise ValueError(f"asset {name}: kind is required")
    if (start & 0xFFFF) < 0x8000:
        raise ValueError(f"asset {name}: {fmt_addr(start)} is not a ROM address")
    if (start & 0xFFFF) + length > 0x10000:
        raise ValueError(f"asset {name}: crosses a bank boundary")
    return Asset(name, start, length, kind)


def load_assets(path):
    if not os.path.exists(path):
        return []
    with open(path, "r", encoding="utf-8") as f:
        raw = yaml.safe_load(f) or []
    if not isinstance(raw, list):
        raise ValueError("assets file must be a list")
    assets = [_parse(entry, i) for i, entry in enumerate(raw)]
    seen = set()
    for asset in assets:
        if asset.name in seen:
            raise ValueError(f"duplicate asset name {asset.name}")
        seen.add(asset.name)
    ordered = sorted(assets, key=lambda a: a.start)
    for a, b in zip(ordered, ordered[1:]):
        if b.start < a.end:
            raise ValueError(f"assets {a.name} and {b.name} overlap")
    return assets


def extract(rom, assets, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    for asset in assets:
        pc = snes_to_pc(asset.start)
        if pc + asset.length > len(rom):
            raise ValueError(f"asset {asset.name}: runs past the end of the ROM")
        with open(os.path.join(out_dir, f"{asset.name}.bin"), "wb") as f:
            f.write(rom[pc:pc + asset.length])


BANK_BYTES = 0x8000


def payload_parts(block):
    lo = snes_to_pc(block.start)
    hi = lo + block.length
    parts = []
    while lo < hi:
        cut = min(hi, (lo // BANK_BYTES + 1) * BANK_BYTES)
        parts.append((pc_to_snes(lo), cut - lo))
        lo = cut
    return parts


def spc_assets(blocks, rom=None, table=None):
    from tools.spc_trace import resolve_layouts

    plans = {}
    if any(b.layout for b in blocks):
        plans = resolve_layouts(load_rom(rom_path()) if rom is None else rom, blocks, table)
    assets = []
    for block in blocks:
        if block.kind == "driver":
            continue
        if block.name in plans:
            for piece in plans[block.name].pieces:
                if piece.asset is not None:
                    assets.append(Asset(piece.asset, piece.rom, piece.length, block.kind))
            continue
        name = block.name.lower()
        parts = payload_parts(block)
        if len(parts) > 26:
            raise ValueError(f"spc block {block.name}: spans too many banks")
        for i, (start, length) in enumerate(parts):
            suffix = "" if len(parts) == 1 else "_" + chr(ord("a") + i)
            assets.append(Asset(name + suffix, start, length, block.kind))
    return sorted(assets, key=lambda a: snes_to_pc(a.start))


def _overlaps_block(asset, blocks):
    lo = snes_to_pc(asset.start)
    hi = lo + asset.length
    return any(snes_to_pc(b.start) < hi and lo < snes_to_pc(b.start) + b.length for b in blocks)


def rewrite_from_spc(spc_path, assets_path, rom=None, table=None):
    from tools.spc_trace import load_spc_blocks

    blocks = load_spc_blocks(spc_path)
    kept = [a for a in load_assets(assets_path) if not _overlaps_block(a, blocks)]
    assets = sorted(kept + spc_assets(blocks, rom, table), key=lambda a: snes_to_pc(a.start))
    lines = [
        f'- {{name: {a.name}, start: "{fmt_addr(a.start)}", length: {a.length}, kind: {a.kind}}}'
        for a in assets
    ]
    with open(assets_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    return len(assets)


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if "--from-spc" in argv:
        from tools.symbols import load_symbols

        symbols = load_symbols(os.path.join(root, "symbols"))
        count = rewrite_from_spc(
            os.path.join(root, "config", "spc.yaml"),
            os.path.join(root, "config", "assets.yaml"),
            table=symbols.by_name.get("spc_upload_table"),
        )
        print(f"wrote {count} assets")
        return 0
    rom = load_rom(rom_path())
    verify_rom(rom)
    assets = load_assets(os.path.join(root, "config", "assets.yaml"))
    extract(rom, assets, os.path.join(root, "assets"))
    print(f"extracted {len(assets)} assets")
    return 0


if __name__ == "__main__":
    sys.exit(main())
