import hashlib
import os
import re

ROM_SHA1 = "c65216760ba99178100a10d98457cf11496c2097"
ROM_SIZE = 0x180000
ROM_NAME = "Mega Man X (USA) (Rev 1).sfc"

_SNES_ADDR = re.compile(r"^\$([0-9A-Fa-f]{2}):([0-9A-Fa-f]{4})$")
_ARAM_ADDR = re.compile(r"^\$([0-9A-Fa-f]{4})$")


class RomMismatch(Exception):
    pass


def rom_path() -> str:
    env = os.environ.get("MMX_ROM")
    if env:
        return env
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    return os.path.join(root, ROM_NAME)


def load_rom(path: str) -> bytes:
    with open(path, "rb") as f:
        return f.read()


def verify_rom(data: bytes) -> None:
    digest = hashlib.sha1(data).hexdigest()
    if digest != ROM_SHA1:
        raise RomMismatch(f"expected {ROM_SHA1}, got {digest}")


def canonical(addr: int) -> int:
    return addr & 0x7FFFFF


def snes_to_pc(addr: int) -> int:
    addr = canonical(addr)
    bank = addr >> 16
    offset = addr & 0xFFFF
    if bank >= 0x7E or offset < 0x8000:
        raise ValueError(f"not a ROM address: ${addr:06X}")
    return (bank << 15) | (offset - 0x8000)


def is_rom_address(addr: int) -> bool:
    try:
        return snes_to_pc(addr) < ROM_SIZE
    except ValueError:
        return False


def pc_to_snes(offset: int, fast: bool = False) -> int:
    addr = ((offset >> 15) << 16) | (offset & 0x7FFF) | 0x8000
    return addr | 0x800000 if fast else addr


def pc_or_none(rom, addr):
    try:
        pc = snes_to_pc(addr)
    except ValueError:
        return None
    return pc if pc < len(rom) else None


def fmt_addr(addr: int) -> str:
    return f"${addr >> 16:02X}:{addr & 0xFFFF:04X}"


def parse_snes_addr(text) -> int:
    match = _SNES_ADDR.match(text) if isinstance(text, str) else None
    if not match:
        raise ValueError(f"expected $BB:AAAA, got {text!r}")
    return canonical((int(match.group(1), 16) << 16) | int(match.group(2), 16))


def parse_aram_addr(text) -> int:
    match = _ARAM_ADDR.match(text) if isinstance(text, str) else None
    if not match:
        raise ValueError(f"expected $AAAA, got {text!r}")
    return int(match.group(1), 16)
