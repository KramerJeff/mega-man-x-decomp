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
from tools.rom import load_rom, parse_snes_addr, rom_path
from tools.spc_trace import load_spc_blocks
from tools.symbols import Symbols, load_symbols
from tools.trace import trace_project

MARK = "shift_here"
MIN_PADDING = 16
TAIL_LINES = 64
UNPROVEN_BANKS = (0x05, 0x06)
BYTE = re.compile(r"\$([0-9A-Fa-f]{2})")


@dataclass
class ShiftResult:
    ok: bool
    reason: str = ""


def _drop_last_byte(lines, index):
    values = BYTE.findall(lines[index])
    kept = lines[:index]
    if len(values) > 1:
        kept.append("db " + ",".join(f"${v}" for v in values[:-1]))
    return kept + lines[index + 1:]


def _trim_tail_padding(lines):
    for j in range(len(lines) - 2, max(len(lines) - TAIL_LINES, 0), -1):
        if not (lines[j].startswith("db ") and lines[j + 1].endswith(":")):
            continue
        run = 0
        k = j
        while k >= 0 and lines[k].startswith("db "):
            values = BYTE.findall(lines[k])
            if any(v != "FF" for v in values):
                break
            run += len(values)
            k -= 1
        if run >= MIN_PADDING and not _run_after(lines, j + 1):
            return _drop_last_byte(lines, j)
    return None


def _run_after(lines, start):
    run = 0
    for line in lines[start:]:
        if not line.startswith("db "):
            run = 0
            continue
        for value in BYTE.findall(line):
            run = run + 1 if value == "FF" else 0
            if run >= MIN_PADDING:
                return True
    return False


def _trim_padding(lines):
    if lines[-1].startswith("db "):
        return _trim_end_padding(lines)
    return _trim_tail_padding(lines)


def _trim_end_padding(lines):
    if not lines[-1].startswith("db "):
        return None
    last = max(i for i, line in enumerate(lines) if not line.startswith("db "))
    tail = [b for line in lines[last + 1:] for b in BYTE.findall(line)]
    run = 0
    while run < len(tail) and tail[-1 - run] == tail[-1]:
        run += 1
    if run < MIN_PADDING or tail[-1] not in ("FF", "00"):
        return None
    return _drop_last_byte(lines, len(lines) - 1)


def _refusal(bank, why):
    return ShiftResult(False, f"bank ${bank:02X} {why}; use --force to build it anyway")


def _shift(rom, root, at, work, force=False):
    bank = at >> 16
    if bank in UNPROVEN_BANKS and not force:
        return _refusal(bank, "is read through raw data references with an unknown data bank and through yield-dependent references")
    codemap = trace_project(rom, root)
    base = load_symbols(os.path.join(root, "symbols"))
    symbols = Symbols({**base.rom, at: MARK}, base.ram, base.sizes)
    assets = load_assets(os.path.join(root, "config", "assets.yaml"))
    extract(rom, assets, os.path.join(os.path.dirname(work), "assets"))
    emitted = emit(rom, codemap, symbols, work, assets, load_spc_blocks(os.path.join(root, "config", "spc.yaml")))
    if bank in emitted.yield_dependent_ref_banks and not force:
        return _refusal(bank, "holds data read after a task yield, which only follows the bank if the data bank survives the yield")
    path = os.path.join(work, f"bank_{at >> 16:02X}.asm")
    with open(path, "r", encoding="utf-8") as f:
        lines = f.read().splitlines()
    label = lines.index(f"{MARK}:") if f"{MARK}:" in lines else None
    if label is None or lines[label + 1].startswith(("db ", "dw ", "dl ")):
        return ShiftResult(False, f"${at:06X} is not the start of a placed instruction")
    lines.insert(label, "nop")
    trimmed = _trim_padding(lines)
    if trimmed is None:
        return ShiftResult(False, f"bank ${at >> 16:02X} has no free space at its end to remove (padding before a tail needs a tail with no run of {MIN_PADDING} $FF bytes)")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(trimmed) + "\n")
    return None


def shift_build(rom, root, at, out, force=False):
    parent = tempfile.mkdtemp(prefix="mmx_shift_")
    work = os.path.join(parent, "asm")
    try:
        failed = _shift(rom, str(root), at, work, force)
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
    return parse_snes_addr(text)


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("--at", required=True)
    parser.add_argument("--out", default=os.path.join(ROOT, "build", "shifted.sfc"))
    parser.add_argument("--force", action="store_true")
    args = parser.parse_args(argv)
    rom = load_rom(rom_path())
    result = shift_build(rom, ROOT, parse_address(args.at), args.out, args.force)
    if not result.ok:
        print(f"FAILED {result.reason}")
        return 1
    print(f"WROTE {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
