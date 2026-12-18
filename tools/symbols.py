import os
import re
import sys

from tools.rom import canonical, is_rom_address, snes_to_pc

LINE = re.compile(
    r"^\s*(\S+)\s*=\s*\$([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})\s*(?:;\s*0x([0-9A-Fa-f]+))?\s*$"
)
LABEL = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


class SymbolError(Exception):
    pass


def is_ram_address(addr):
    bank = addr >> 16
    return bank in (0x7E, 0x7F) or (0x70 <= bank <= 0x7D and (addr & 0xFFFF) < 0x8000)


class Symbols:
    def __init__(self, rom=None, ram=None, sizes=None):
        self.rom = {canonical(a): n for a, n in (rom or {}).items()}
        self.ram = dict(ram or {})
        self.sizes = dict(sizes or {})
        self.by_name = {}
        for table in (self.rom, self.ram):
            for addr, name in table.items():
                if name in self.by_name:
                    raise SymbolError(f"duplicate name {name}")
                self.by_name[name] = addr

    def name_for(self, addr):
        if is_ram_address(addr):
            return self.ram.get(addr)
        return self.rom.get(canonical(addr))

    def addr_for(self, name):
        return self.by_name[name]

    def size_for(self, name):
        return self.sizes.get(name)


def parse_file(path, is_ram, rom, ram, sizes, names):
    if not os.path.exists(path):
        return
    base = os.path.basename(path)
    with open(path, "r", encoding="utf-8") as f:
        lines = f.read().splitlines()
    for number, raw in enumerate(lines, 1):
        text = raw.strip()
        if not text or text.startswith("#"):
            continue
        match = LINE.match(text)
        if not match:
            raise SymbolError(f"{base}:{number}: malformed line: {raw}")
        name, bank, offset, size = match.groups()
        if not LABEL.match(name):
            raise SymbolError(f"{base}:{number}: invalid label name {name}")
        addr = (int(bank, 16) << 16) | int(offset, 16)
        if is_ram and not is_ram_address(addr):
            raise SymbolError(f"{base}:{number}: not a RAM address: {raw}")
        if not is_ram and not is_rom_address(addr):
            raise SymbolError(f"{base}:{number}: not a ROM address: {raw}")
        table = ram if is_ram else rom
        key = addr if is_ram else canonical(addr)
        if name in names:
            raise SymbolError(f"{base}:{number}: duplicate name {name}")
        if key in table:
            raise SymbolError(f"{base}:{number}: second name for ${addr:06X}")
        names.add(name)
        table[key] = name
        if size is not None:
            sizes[name] = int(size, 16)


def load_symbols(directory):
    rom, ram, sizes, names = {}, {}, {}, set()
    parse_file(os.path.join(directory, "rom.txt"), False, rom, ram, sizes, names)
    parse_file(os.path.join(directory, "ram.txt"), True, rom, ram, sizes, names)
    return Symbols(rom, ram, sizes)


def export_mlb(sym, path):
    lines = []
    for addr in sorted(sym.rom):
        lines.append(f"SnesPrgRom:{snes_to_pc(addr):X}:{sym.rom[addr]}")
    for addr in sorted(sym.ram):
        if addr >> 16 < 0x7E:
            lines.append(f"SnesSaveRam:{(addr >> 16) * 0x8000 - 0x380000 + (addr & 0xFFFF):X}:{sym.ram[addr]}")
        else:
            lines.append(f"SnesWorkRam:{addr - 0x7E0000:X}:{sym.ram[addr]}")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def export_sym(sym, path):
    entries = sorted({**sym.rom, **sym.ram}.items())
    lines = ["[labels]"]
    for addr, name in entries:
        lines.append(f"{addr >> 16:02X}:{addr & 0xFFFF:04X} {name}")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def main(argv):
    if argv[:1] != ["export"]:
        print("usage: python -m tools.symbols export")
        return 2
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    sym = load_symbols(os.path.join(root, "symbols"))
    build = os.path.join(root, "build")
    os.makedirs(build, exist_ok=True)
    export_mlb(sym, os.path.join(build, "mmx.mlb"))
    export_sym(sym, os.path.join(build, "mmx.sym"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
