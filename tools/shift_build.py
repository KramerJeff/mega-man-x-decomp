import argparse
import os
import re
import shutil
import sys
import tempfile
from dataclasses import dataclass

from tools.check_build import ROOT, run_asar
from tools.emit import emit
from tools.rom import load_rom, rom_path
from tools.symbols import Symbols, load_symbols
from tools.trace import trace_project

MARK = "shift_here"
BYTE = re.compile(r"\$([0-9A-Fa-f]{2})")


@dataclass
class ShiftResult:
    ok: bool
    reason: str = ""


def _trim_padding(lines):
    last = max(i for i, line in enumerate(lines) if not line.startswith("db "))
    tail = [b for line in lines[last + 1:] for b in BYTE.findall(line)]
    run = 0
    while run < len(tail) and tail[-1 - run] == tail[-1]:
        run += 1
    if run < 2:
        return None
    end = lines[-1]
    values = BYTE.findall(end)
    kept = lines[:-1]
    if len(values) > 1:
        kept.append("db " + ",".join(f"${v}" for v in values[:-1]))
    return kept


def _shift(rom, root, at, work):
    codemap = trace_project(rom, root)
    base = load_symbols(os.path.join(root, "symbols"))
    symbols = Symbols({**base.rom, at: MARK}, base.ram, base.sizes)
    emit(rom, codemap, symbols, work)
    path = os.path.join(work, f"bank_{at >> 16:02X}.asm")
    with open(path, "r", encoding="utf-8") as f:
        lines = f.read().splitlines()
    if f"{MARK}:" not in lines:
        return ShiftResult(False, f"${at:06X} is not the start of a placed instruction")
    lines.insert(lines.index(f"{MARK}:"), "nop")
    trimmed = _trim_padding(lines)
    if trimmed is None:
        return ShiftResult(False, f"bank ${at >> 16:02X} has no free space at its end to remove")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(trimmed) + "\n")
    return None


def shift_build(rom, root, at, out):
    work = tempfile.mkdtemp(prefix="mmx_shift_")
    try:
        failed = _shift(rom, str(root), at, work)
        if failed:
            return failed
        built = os.path.join(work, "shifted.sfc")
        try:
            run_asar(os.path.join(work, "main.asm"), built)
        except RuntimeError as error:
            return ShiftResult(False, str(error))
        with open(built, "rb") as f:
            data = f.read()
        if len(data) != len(rom):
            return ShiftResult(False, f"built size {len(data)} differs from ROM size {len(rom)}")
        os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
        with open(out, "wb") as f:
            f.write(data)
        return ShiftResult(True, "")
    finally:
        shutil.rmtree(work, ignore_errors=True)


def parse_address(text):
    bank, offset = text.lstrip("$").split(":")
    return (int(bank, 16) << 16) | int(offset, 16)


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("--at", required=True)
    parser.add_argument("--out", default=os.path.join(ROOT, "build", "shifted.sfc"))
    args = parser.parse_args(argv)
    rom = load_rom(rom_path())
    result = shift_build(rom, ROOT, parse_address(args.at), args.out)
    if not result.ok:
        print(f"FAILED {result.reason}")
        return 1
    print(f"WROTE {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
