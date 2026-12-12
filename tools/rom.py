import hashlib
import os

ROM_SHA1 = "c65216760ba99178100a10d98457cf11496c2097"
ROM_NAME = "Mega Man X (USA) (Rev 1).sfc"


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
