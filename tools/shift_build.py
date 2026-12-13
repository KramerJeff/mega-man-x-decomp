import argparse
import os
import re
import shutil
import sys
import tempfile
from dataclasses import dataclass

from tools.check_build import ROOT, run_asar
from tools.emit import emit
from tools.extract_assets import extract, load_assets
from tools.rom import load_rom, rom_path
from tools.spc_trace import load_spc_blocks
from tools.symbols import Symbols, load_symbols
from tools.trace import trace_project

MARK = "shift_here"
MIN_PADDING = 16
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
    if run < MIN_PADDING or tail[-1] not in ("FF", "00"):
        return None
    end = lines[-1]
    values = BYTE.findall(end)
    kept = lines[:-1]
    if len(values) > 1:
        kept.append("db " + ",".join(f"${v}" for v in values[:-1]))
    return kept


def _shift(rom, root, at, work):
    if at >> 16 == 0:
        return ShiftResult(False, "bank $00 holds the header and vectors and has no free space to remove")
    codemap = trace_project(rom, root)
    base = load_symbols(os.path.join(root, "symbols"))
    symbols = Symbols({**base.rom, at: MARK}, base.ram, base.sizes)
    assets = load_assets(os.path.join(root, "config", "assets.yaml"))
    extract(rom, assets, os.path.join(os.path.dirname(work), "assets"))
    emit(rom, codemap, symbols, work, assets, load_spc_blocks(os.path.join(root, "config", "spc.yaml")))
    path = os.path.join(work, f"bank_{at >> 16:02X}.asm")
    with open(path, "r", encoding="utf-8") as f:
        lines = f.read().splitlines()
    label = lines.index(f"{MARK}:") if f"{MARK}:" in lines else None
    if label is None or lines[label + 1].startswith(("db ", "dw ", "dl ")):
        return ShiftResult(False, f"${at:06X} is not the start of a placed instruction")
    lines.insert(label, "nop")
    trimmed = _trim_padding(lines)
    if trimmed is None:
        return ShiftResult(False, f"bank ${at >> 16:02X} has no free space at its end to remove")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(trimmed) + "\n")
    return None


def shift_build(rom, root, at, out):
    parent = tempfile.mkdtemp(prefix="mmx_shift_")
    work = os.path.join(parent, "asm")
    try:
        failed = _shift(rom, str(root), at, work)
        if failed:
            return failed
        built = os.path.join(work, "shifted.sfc")
        try:
            run_asar(os.path.join(work, "main.asm"), built, fix_checksum=True)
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
        shutil.rmtree(parent, ignore_errors=True)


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
