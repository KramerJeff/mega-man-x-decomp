import os
import re
import sys
from dataclasses import dataclass

import yaml

from tools.rom import canonical, fmt_addr, load_rom, rom_path, snes_to_pc, verify_rom

NAME = re.compile(r"^[A-Za-z][A-Za-z0-9_]*$")
ADDR = re.compile(r"^\$([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})$")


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
        raise ValueError(f"asset {index}: name must be snake_case")
    match = ADDR.match(str(entry.get("start", "")))
    if not match:
        raise ValueError(f"asset {name}: start must look like $BB:AAAA")
    start = canonical((int(match.group(1), 16) << 16) | int(match.group(2), 16))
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
    seen = {}
    for asset in assets:
        key = asset.name.lower()
        if key in seen:
            raise ValueError(f"duplicate asset name {asset.name}")
        seen[key] = asset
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


def main(argv=None):
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    rom = load_rom(rom_path())
    verify_rom(rom)
    assets = load_assets(os.path.join(root, "config", "assets.yaml"))
    extract(rom, assets, os.path.join(root, "assets"))
    print(f"extracted {len(assets)} assets")
    return 0


if __name__ == "__main__":
    sys.exit(main())
