import argparse
import os
import re
import shutil
import sys
import tempfile
from dataclasses import dataclass

from tools.check_build import ROOT, run_asar
from tools.emit import emit, plan_mark
from tools.extract_assets import extract, load_assets
from tools.hints import load_project_hints
from tools.rom import canonical, fmt_addr, load_rom, parse_snes_addr, rom_path
from tools.spc_trace import load_spc_blocks
from tools.symbols import load_symbols
from tools.trace import project_db_trace, trace_project

MARK = "shift_here"
MIN_PADDING = 16
TAIL_LINES = 64
UNTYPED_POINTER_BANKS = {
    0x06: "untyped data pointers (Phase 2g)",
}
TARGET_BANK = 0x06
BANK_MASK = 0x7F
UNVERIFIED = "holds data read after a task yield whose data bank is not verified by config/db_trace.yaml"
CONTRADICTED = "holds data read after a task yield whose traced data bank contradicts the keep view"
BYTE = re.compile(r"\$([0-9A-Fa-f]{2})")
CHAIN_END = re.compile(r"dw 0, \$[0-9A-F]{4}$")
UPLOAD_LABEL = re.compile(r"spc_upload_[0-9a-f]+:$")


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
    last = max(i for i, line in enumerate(lines) if not line.startswith("db "))
    tail = [b for line in lines[last + 1:] for b in BYTE.findall(line)]
    run = 0
    while run < len(tail) and tail[-1 - run] == tail[-1]:
        run += 1
    if run < MIN_PADDING or tail[-1] not in ("FF", "00"):
        return None
    return _drop_last_byte(lines, len(lines) - 1)


def _trim_chain_filler(lines, start):
    for j in range(len(lines) - 2, start, -1):
        if lines[j] == "db $FF" and CHAIN_END.match(lines[j - 1]) and UPLOAD_LABEL.match(lines[j + 1]):
            return lines[:j] + lines[j + 1:]
    return None


def shift_lines(lines, index, data):
    inserted = lines[:index] + ["db $00" if data else "nop"] + lines[index:]
    trimmed = _trim_padding(inserted)
    if trimmed is None and data:
        trimmed = _trim_chain_filler(inserted, index)
    return trimmed


def _refusal(bank, why):
    return ShiftResult(False, f"bank ${bank:02X} refused: {why}; use --force to build it anyway")


def traced_banks(db_trace, ref_sites):
    banks = {}
    if db_trace is None:
        return banks
    for pc, dbs in sorted(db_trace.resume_values().items()):
        if pc not in ref_sites:
            continue
        for db in sorted(dbs):
            if db & BANK_MASK != TARGET_BANK:
                banks.setdefault(db & BANK_MASK, f"is the data bank ${db:02X} traced at task resume {fmt_addr(pc)}, which yield-dependent refs read after")
    return banks


def refused_banks(emitted, db_trace):
    refused = dict(UNTYPED_POINTER_BANKS)
    ref_sites = frozenset() if emitted is None else emitted.yield_ref_sites
    contradicted = {} if emitted is None else emitted.yield_contradicted_ref_banks
    unverified = {} if emitted is None else emitted.yield_unverified_ref_banks
    for bank, why in traced_banks(db_trace, ref_sites).items():
        refused.setdefault(bank, why)
    for bank in contradicted:
        refused.setdefault(bank, CONTRADICTED)
    for bank in unverified:
        refused.setdefault(bank, UNVERIFIED)
    return refused


def offset_table_refusal(hints, at):
    for table in hints.offset_tables:
        if canonical(table.base) < canonical(at) <= canonical(table.end):
            return f"${at >> 16 & 0x7F:02X}:{at & 0xFFFF:04X} is inside offset table {table.note} ({fmt_addr(canonical(table.base))}-{fmt_addr(canonical(table.end))})"
    return None


def _shift(rom, root, at, work, force=False):
    bank = at >> 16
    if not force:
        inside = offset_table_refusal(load_project_hints(root), at)
        if inside:
            return _refusal(bank, inside)
    db_trace = project_db_trace(rom, root)
    early = refused_banks(None, db_trace)
    if bank in early and not force:
        return _refusal(bank, early[bank])
    codemap = trace_project(rom, root)
    base = load_symbols(os.path.join(root, "symbols"))
    assets = load_assets(os.path.join(root, "config", "assets.yaml"))
    extract(rom, assets, os.path.join(os.path.dirname(work), "assets"))
    spc_blocks = load_spc_blocks(os.path.join(root, "config", "spc.yaml"))
    plan = plan_mark(rom, codemap, base, assets, spc_blocks, at)
    refused = refused_banks(plan[0], db_trace)
    if bank in refused and not force:
        return _refusal(bank, refused[bank])
    if plan[0].mark_error:
        return ShiftResult(False, f"${at >> 16:02X}:{at & 0xFFFF:04X} is {plan[0].mark_error}")
    emitted = emit(rom, codemap, base, work, assets, spc_blocks, (at, MARK), plan)
    path = os.path.join(work, f"bank_{at >> 16:02X}.asm")
    with open(path, "r", encoding="utf-8") as f:
        lines = f.read().splitlines()
    if f"{MARK}:" not in lines:
        return ShiftResult(False, f"${at >> 16:02X}:{at & 0xFFFF:04X} is not placed in the emitted bank")
    trimmed = shift_lines(lines, lines.index(f"{MARK}:"), emitted.mark_data)
    if trimmed is None and emitted.mark_data and any(UPLOAD_LABEL.match(line) for line in lines):
        return ShiftResult(False, f"bank ${at >> 16:02X} has no $FF filler after a chain end header past the insert point")
    if trimmed is None:
        return ShiftResult(False, f"bank ${at >> 16:02X} has no free space at its end to remove (padding before a tail needs a tail with no run of {MIN_PADDING} $FF bytes)")
    return os.path.basename(path), trimmed


INCSRC = re.compile(r'incsrc "([^"]+)"$')


def _overlay_main(asm_dir, names):
    source = os.path.abspath(asm_dir).replace("\\", "/")
    with open(os.path.join(asm_dir, "main.asm"), "r", encoding="utf-8") as f:
        lines = f.read().splitlines()
    out = []
    for line in lines:
        found = INCSRC.match(line)
        if found and found.group(1) not in names:
            line = f'incsrc "{source}/{found.group(1)}"'
        out.append(line)
    return out


def assemble_lines(files, asm_dir):
    parent = tempfile.mkdtemp(prefix="mmx_asm_")
    try:
        work = os.path.join(parent, "asm")
        os.makedirs(work)
        assets = os.path.join(os.path.dirname(os.path.abspath(asm_dir)), "assets")
        if os.path.isdir(assets):
            shutil.copytree(assets, os.path.join(parent, "assets"))
        contents = dict(files)
        contents["main.asm"] = _overlay_main(asm_dir, set(files))
        for name, lines in contents.items():
            with open(os.path.join(work, name), "w", encoding="utf-8", newline="\n") as f:
                f.write("\n".join(lines) + "\n")
        built = os.path.join(parent, "shifted.sfc")
        run_asar(os.path.join(work, "main.asm"), built, fix_checksum=True)
        with open(built, "rb") as f:
            return f.read()
    finally:
        shutil.rmtree(parent, ignore_errors=True)


def shift_build(rom, root, at, out, force=False):
    parent = tempfile.mkdtemp(prefix="mmx_shift_")
    work = os.path.join(parent, "asm")
    try:
        shifted = _shift(rom, str(root), at, work, force)
        if isinstance(shifted, ShiftResult):
            return shifted
        try:
            data = assemble_lines({shifted[0]: shifted[1]}, work)
        except RuntimeError as error:
            return ShiftResult(False, str(error))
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
