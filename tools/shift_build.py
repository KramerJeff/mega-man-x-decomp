import argparse
import os
import re
import shutil
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass

from tools.check_build import ROOT, run_asar
from tools.emit import emit, plan_mark
from tools.extract_assets import extract, load_assets
from tools.hints import load_project_hints, record_pointer_sites
from tools.layout import bank_view, project_layout, write_lines
from tools.offset_words import walk
from tools.rom import canonical, fmt_addr, load_rom, parse_snes_addr, rom_path, snes_to_pc
from tools.spc_trace import load_spc_blocks
from tools.structs import load_project_structs
from tools.symbols import load_symbols
from tools.trace import project_db_trace, trace_project

MARK = "shift_here"
MIN_PADDING = 16
TAIL_LINES = 64
UNTYPED_POINTER_BANKS = {}
SPRITE_SET_BANK = 0x05
REFUSED_RANGES = {}
TILEMAP_RECTS = 0x069AF4
TARGET_BANK = 0x06
BANK_MASK = 0x7F
UNVERIFIED = "holds data read after a task yield whose data bank is not verified by config/db_trace.yaml"
CONTRADICTED = "holds data read after a task yield whose traced data bank contradicts the keep view"
BYTE = re.compile(r"\$([0-9A-Fa-f]{2})")
CHAIN_END = re.compile(r"dw 0, \$[0-9A-F]{4}$")
UPLOAD_LABEL = re.compile(r"spc_upload_[0-9a-f]+:$")
PAYLOAD_PART = re.compile(r'incbin "\.\./assets/(\w+)_([ab])\.bin"$')
INCBIN_ASSET = re.compile(r'[ \t]*incbin[ \t]+"(?:\.\./)+assets/([^"]+)\.bin"[ \t]*$')
BANK_ORG = re.compile(r"org \$([0-9A-Fa-f]{2})8000$")
ADDRESS_LABEL = re.compile(r"[A-Za-z]\w*_([0-9A-F]{2})([0-9A-F]{4}):$")


EVERY_BANK = (
    0x008000, 0x018000, 0x028000, 0x038000, 0x048000, 0x058000, 0x068000, 0x078000, 0x088000,
    0x098000, 0x0AB185, 0x0C8229, 0x0D8000, 0x0E8000, 0x0F8000, 0x108000, 0x118000,
    0x128000, 0x158000, 0x168000, 0x178000, 0x188000, 0x198000, 0x1A8000, 0x2C8000, 0x2D8000, 0x2F8000,
)


@dataclass
class ShiftResult:
    ok: bool
    reason: str = ""


@dataclass
class Cascade:
    files: dict[str, list[str]]
    assets: dict[str, bytes]


def _drop_last_byte(lines, index):
    values = BYTE.findall(lines[index])
    kept = lines[:index]
    if len(values) > 1:
        kept.append("db " + ",".join(f"${v}" for v in values[:-1]))
    return kept + lines[index + 1:]


def _trim_is_protected(lines, label_index, protected):
    if not protected:
        return False
    org = BANK_ORG.match(lines[0])
    bank = int(org.group(1), 16) if org else None
    found = ADDRESS_LABEL.match(lines[label_index]) if label_index < len(lines) else None
    if found:
        address = int(found.group(1) + found.group(2), 16) - 1
        return any(low <= address < high for low, high in protected)
    if bank is None:
        return False
    start = bank << 16 | 0x8000
    return any(low <= start and bank << 16 | 0xFFFF < high for low, high in protected)


def _trim_tail_padding(lines, index, protected=()):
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
            if j < index or _trim_is_protected(lines, j + 1, protected):
                return None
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


def _trim_padding(lines, index, protected=()):
    if lines[-1].startswith("db "):
        return _trim_end_padding(lines, protected)
    return _trim_tail_padding(lines, index, protected)


def _trim_end_padding(lines, protected=()):
    bank = int(BANK_ORG.match(lines[0]).group(1), 16) if BANK_ORG.match(lines[0]) else None
    if bank is not None and any(low <= bank << 16 | 0xFFFF < high for low, high in protected):
        return None
    last = max(i for i, line in enumerate(lines) if not line.startswith("db "))
    tail = [b for line in lines[last + 1:] for b in BYTE.findall(line)]
    run = 0
    while run < len(tail) and tail[-1 - run] == tail[-1]:
        run += 1
    if run < MIN_PADDING or tail[-1] not in ("FF", "00"):
        return None
    return _drop_last_byte(lines, len(lines) - 1)


def _trim_chain_filler(lines, start, protected=()):
    for j in range(len(lines) - 2, start, -1):
        if lines[j] == "db $FF" and CHAIN_END.match(lines[j - 1]) and UPLOAD_LABEL.match(lines[j + 1]):
            if _trim_is_protected(lines, j + 1, protected):
                return None
            return lines[:j] + lines[j + 1:]
    return None


def shift_lines(lines, index, data, protected=()):
    inserted = lines[:index] + ["db $00" if data else "nop"] + lines[index:]
    trimmed = _trim_padding(inserted, index, protected)
    if trimmed is None and data:
        trimmed = _trim_chain_filler(inserted, index, protected)
    if trimmed is None:
        trimmed = _trim_start_padding(inserted, index)
    return trimmed


def _trim_start_padding(lines, index):
    end = 1
    while end < index and lines[end].startswith("db "):
        end += 1
    run = 0
    for value in [b for line in lines[1:end] for b in BYTE.findall(line)]:
        if value != "FF":
            break
        run += 1
    moved = any(not LABEL_LINE.match(line) for line in lines[end:index])
    if not BANK_ORG.match(lines[0]) or run < MIN_PADDING or not moved:
        return None
    return lines[:1] + _drop_last_byte(lines[1:2], 0) + lines[2:]


LABEL_LINE = re.compile(r"[A-Za-z_]\w*:$")
ASSET_SUFFIX = re.compile(r"(brr_[0-9a-f]{2}|part_[0-9a-f]{4}|track_[0-9a-f]{4}|loop_[0-9a-f]{4})$")


def _planned_asset(name, spc_blocks):
    lowered = name.lower()
    for block in spc_blocks:
        if block.kind == "driver":
            continue
        own = block.name.lower()
        if lowered == own or (lowered.startswith(own + "_") and ASSET_SUFFIX.match(lowered[len(own) + 1:])):
            return True
    return False


def _compressed_stream(name, assets):
    kinds = {a.name: a.kind for a in assets}
    return kinds.get(f"{name}_a") == kinds.get(f"{name}_b") == "gfx_compressed"


def crossing_asset(lines, next_lines, spc_blocks, assets):
    if not lines or not next_lines or len(next_lines) < 2 or not BANK_ORG.match(next_lines[0]):
        return None
    following = 1
    while following < len(next_lines) and LABEL_LINE.match(next_lines[following]):
        following += 1
    if following >= len(next_lines):
        return None
    last = PAYLOAD_PART.match(lines[-1])
    first = PAYLOAD_PART.match(next_lines[following])
    if not last or not first or last.group(2) != "a" or first.group(2) != "b" or last.group(1) != first.group(1):
        return None
    name = last.group(1)
    if not _planned_asset(name, spc_blocks) and not _compressed_stream(name, assets):
        return None
    return f"{name}_a", f"{name}_b"


def _bank_file(lines):
    return f"bank_{BANK_ORG.match(lines[0]).group(1).upper()}.asm"


def _trim_free(lines, protected=()):
    trimmed = _trim_padding(lines, 0, protected)
    if trimmed is None:
        trimmed = _trim_chain_filler(lines, 1, protected)
    return trimmed


def cascade_chain(bank_lines, index, parts, protected=()):
    first = bank_lines[0]
    files = {_bank_file(first): first[:index] + ["db $00"] + first[index:]}
    assets = {}
    for hop in range(1, len(bank_lines)):
        payload_a, payload_b = parts[hop - 1]
        if len(payload_a) < 2:
            return None
        name = PAYLOAD_PART.match(bank_lines[hop - 1][-1]).group(1)
        assets[f"{name}_a"] = payload_a[:-1]
        assets[f"{name}_b"] = payload_a[-1:] + payload_b
        trimmed = _trim_free(bank_lines[hop], protected)
        files[_bank_file(bank_lines[hop])] = bank_lines[hop] if trimmed is None else trimmed
        if trimmed is not None:
            return Cascade(files, assets)
    return None


def _cascade_refusal(root, bank, refused, force):
    if force:
        return None
    if bank in refused:
        return _refusal(bank, refused[bank])
    barred = range_refusal(bank << 16 | 0x8000)
    if barred:
        return _refusal(bank, barred)
    inside = offset_table_refusal(load_project_hints(root), bank << 16 | 0x8000)
    return _refusal(bank, inside) if inside else None


def _trimmed_address(lines, trimmed, bank):
    first = next((i for i, (a, b) in enumerate(zip(lines, trimmed)) if a != b), None)
    if first is None or first == len(lines) - 1:
        return bank << 16 | 0xFFFF
    if first + 1 >= len(lines):
        return None
    found = ADDRESS_LABEL.match(lines[first + 1])
    if not found:
        return None
    return int(found.group(1) + found.group(2), 16) - 1


def tail_table_refusal(hints, bank, lines, trimmed):
    address = _trimmed_address(lines, trimmed, bank)
    for table in hints.offset_tables:
        base, end = canonical(table.base), canonical(table.end)
        if base >> 16 != bank:
            continue
        if address is None or base < address <= end:
            where = "the trimmed byte" if address is None else f"the trimmed byte {fmt_addr(address)}"
            return f"{where} is inside offset table {table.note} ({fmt_addr(base)}-{fmt_addr(end)})"
    return None


def _read_bank(work, bank):
    if not os.path.exists(os.path.join(work, f"bank_{bank:02X}.asm")):
        return None
    return bank_view(work, bank)


def _cascade(root, work, bank, lines, index, spc_blocks, assets, detail, refused, force, protected=()):
    bank_lines = [lines]
    parts = []
    current = bank
    while True:
        next_lines = _read_bank(work, current + 1)
        names = crossing_asset(bank_lines[-1], next_lines, spc_blocks, assets)
        if names is None and current == bank:
            return ShiftResult(False, f"bank ${bank:02X} has no free byte and its last bytes are not a bank-crossing asset that crosses into bank ${bank + 1:02X} ({detail})")
        if names is None and next_lines is None:
            return ShiftResult(False, f"cascade from bank ${bank:02X} found no free byte by bank ${current:02X}")
        if names is None:
            return ShiftResult(False, f"cascade from bank ${bank:02X} stops at bank ${current:02X}: its last bytes are not a bank-crossing asset")
        blocked = _cascade_refusal(root, current + 1, refused, force)
        if blocked is not None:
            return blocked
        payloads = []
        for name in names:
            with open(os.path.join(os.path.dirname(work), "assets", f"{name}.bin"), "rb") as f:
                payloads.append(f.read())
        if len(payloads[0]) < 2:
            return ShiftResult(False, f"cascade from bank ${bank:02X} would leave {names[0]} empty")
        parts.append((payloads[0], payloads[1]))
        bank_lines.append(next_lines)
        trimmed = _trim_free(next_lines, protected)
        if trimmed is not None:
            if not force:
                inside = tail_table_refusal(load_project_hints(root), current + 1, next_lines, trimmed)
                if inside:
                    return _refusal(current + 1, inside)
            break
        current += 1
    found = cascade_chain(bank_lines, index, parts, protected)
    return found.files, found.assets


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


def dma_record_ranges(rom, hints):
    ranges = []
    for rp in hints.record_pointers:
        rects = canonical(rp.start) == TILEMAP_RECTS
        frames = canonical(rp.start) >> 16 == SPRITE_SET_BANK
        if not rp.long or (rp.count is not None and not rects and not frames):
            continue
        for site in record_pointer_sites(rom, rp):
            pc = snes_to_pc(canonical(site))
            bank = rom[pc + 2] & BANK_MASK
            if bank >= 0x40:
                continue
            source = bank << 16 | int.from_bytes(rom[pc:pc + 2], "little")
            record = rom[pc - rp.offset:pc]
            if rects:
                size = 2 * record[0] * record[1]
            elif frames:
                size = 16 * record[0]
            else:
                size = int.from_bytes(record[:2], "little")
            ranges.append((source, source + size))
    return sorted(set(ranges))


def protected_ranges(rom, hints, assets):
    refused = [(bank << 16 | low, (bank << 16) + high + 1) for bank, (low, high, _) in REFUSED_RANGES.items()]
    return tuple([(a.start, a.end) for a in assets] + dma_record_ranges(rom, hints) + refused)


def range_refusal(at):
    found = REFUSED_RANGES.get(at >> 16 & BANK_MASK)
    if found and found[0] <= at & 0xFFFF <= found[1]:
        return found[2]
    return None


def offset_table_refusal(hints, at, rom=None):
    for table in hints.offset_tables:
        if canonical(table.base) < canonical(at) <= canonical(table.end):
            if table.form and rom is not None and canonical(at) in walk(rom, canonical(table.base), table.form).safe:
                return None
            return f"${at >> 16 & 0x7F:02X}:{at & 0xFFFF:04X} is inside offset table {table.note} ({fmt_addr(canonical(table.base))}-{fmt_addr(canonical(table.end))})"
    return None


def _shift(rom, root, at, work, force=False):
    bank = at >> 16
    if not force:
        barred = range_refusal(at)
        if barred:
            return _refusal(bank, barred)
        inside = offset_table_refusal(load_project_hints(root), at, rom)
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
    plan = plan_mark(rom, codemap, base, assets, spc_blocks, at, MARK, load_project_structs(root))
    refused = refused_banks(plan[0], db_trace)
    if bank in refused and not force:
        return _refusal(bank, refused[bank])
    if plan[0].mark_error:
        return ShiftResult(False, f"${at >> 16:02X}:{at & 0xFFFF:04X} is {plan[0].mark_error}")
    emitted = emit(rom, codemap, base, work, assets, spc_blocks, None, plan, layout=project_layout(root, base))
    path = os.path.join(work, f"bank_{at >> 16:02X}.asm")
    lines = bank_view(work, at >> 16)
    if f"{MARK}:" not in lines:
        return ShiftResult(False, f"${at >> 16:02X}:{at & 0xFFFF:04X} is not placed in the emitted bank")
    index = lines.index(f"{MARK}:")
    protected = protected_ranges(rom, load_project_hints(root), assets)
    trimmed = shift_lines(lines, index, emitted.mark_data, protected)
    if trimmed is not None:
        if not force:
            inserted = lines[:index] + ["db $00" if emitted.mark_data else "nop"] + lines[index:]
            inside = tail_table_refusal(load_project_hints(root), bank, inserted, trimmed)
            if inside:
                return _refusal(bank, inside)
        return {os.path.basename(path): trimmed}, None
    if any(UPLOAD_LABEL.match(line) for line in lines) and emitted.mark_data:
        detail = "no $FF filler after a chain end header past the insert point"
    else:
        detail = f"no free space at its end to remove (padding before a tail needs a tail with no run of {MIN_PADDING} $FF bytes)"
    if not emitted.mark_data:
        return ShiftResult(False, f"bank ${bank:02X} has {detail}")
    return _cascade(root, work, bank, lines, index, spc_blocks, assets, detail, refused, force, protected)


def _incbin_names(files):
    return {found.group(1) for lines in files.values() for line in lines for found in [INCBIN_ASSET.match(line)] if found}


INCBIN_LINE = re.compile(r'^([ \t]*)incbin[ \t]+"(?:\.\./)+assets/([^"]+)\.bin"[ \t]*$', re.M)


def _copy_tree(asm_dir, work, skip, source, overrides):
    def pin(found):
        name = found.group(2)
        if name in overrides:
            return found.group(0)
        return f'{found.group(1)}incbin "{source}/{name}.bin"'

    for folder, _, names in os.walk(asm_dir):
        target = os.path.join(work, os.path.relpath(folder, asm_dir))
        os.makedirs(target, exist_ok=True)
        for name in names:
            path = os.path.join(folder, name)
            if os.path.relpath(path, asm_dir).replace("\\", "/") in skip:
                continue
            if not name.endswith(".asm"):
                shutil.copy2(path, os.path.join(target, name))
                continue
            with open(path, "r", encoding="utf-8") as f:
                text = f.read()
            with open(os.path.join(target, name), "w", encoding="utf-8", newline="\n") as f:
                f.write(INCBIN_LINE.sub(pin, text))


def assemble_lines(files, asm_dir, assets=None):
    parent = tempfile.mkdtemp(prefix="mmx_asm_")
    try:
        work = os.path.join(parent, "asm")
        source = os.path.join(os.path.dirname(os.path.abspath(asm_dir)), "assets")
        _copy_tree(asm_dir, work, set(files), source.replace("\\", "/"), assets or {})
        os.makedirs(os.path.join(parent, "assets"), exist_ok=True)
        for name in sorted(_incbin_names(files)):
            path = os.path.join(source, f"{name}.bin")
            if name not in (assets or {}) and os.path.exists(path):
                shutil.copy2(path, os.path.join(parent, "assets", f"{name}.bin"))
        for name, data in (assets or {}).items():
            with open(os.path.join(parent, "assets", f"{name}.bin"), "wb") as f:
                f.write(data)
        for name, lines in files.items():
            write_lines(os.path.join(work, *name.split("/")), lines)
        built = os.path.join(parent, "shifted.sfc")
        run_asar(os.path.join(work, "main.asm"), built, fix_checksum=True)
        with open(built, "rb") as f:
            return f.read()
    finally:
        shutil.rmtree(parent, ignore_errors=True)


def merge_shifts(shifts):
    files = {}
    assets = {}
    for shift in shifts:
        if isinstance(shift, ShiftResult):
            return shift
        for name in shift[0]:
            if name in files:
                return ShiftResult(False, f"two inserts move {name}; give each bank one insert")
            files[name] = [line for line in shift[0][name] if line != f"{MARK}:"]
        assets.update(shift[1] or {})
    return files, assets


def shift_build(rom, root, at, out, force=False):
    parent = tempfile.mkdtemp(prefix="mmx_shift_")
    addresses = [at] if isinstance(at, int) else list(at)
    folders = [os.path.join(parent, str(i), "asm") for i in range(len(addresses))]
    for folder in folders:
        os.makedirs(os.path.dirname(folder))
    try:
        jobs = [(rom, str(root), address, folder, force) for address, folder in zip(addresses, folders)]
        if len(jobs) == 1:
            shifted = merge_shifts([_shift(*jobs[0])])
        else:
            with ProcessPoolExecutor(min(len(jobs), max(1, (os.cpu_count() or 2) - 2))) as pool:
                shifted = merge_shifts([done.result() for done in [pool.submit(_shift, *job) for job in jobs]])
        if isinstance(shifted, ShiftResult):
            return shifted
        try:
            data = assemble_lines(shifted[0], folders[0], shifted[1])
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
    where = parser.add_mutually_exclusive_group(required=True)
    where.add_argument("--at", nargs="+")
    where.add_argument("--all", action="store_true")
    parser.add_argument("--out", default=os.path.join(ROOT, "build", "shifted.sfc"))
    parser.add_argument("--force", action="store_true")
    args = parser.parse_args(argv)
    rom = load_rom(rom_path())
    result = shift_build(rom, ROOT, EVERY_BANK if args.all else [parse_address(at) for at in args.at], args.out, args.force)
    if not result.ok:
        print(f"FAILED {result.reason}")
        return 1
    print(f"WROTE {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
