import os
from dataclasses import dataclass, field

from tools.emit_data import (
    ABSOLUTE_DATA_MODES,
    ABSOLUTE_JUMPS,
    LONG_DATA_MODES,
    LONG_JUMPS,
    data_label_names,
    plan_data,
    split_mirror,
)
from tools.extract_assets import payload_parts
from tools.rom import canonical, pc_or_none, pc_to_snes, snes_to_pc
from tools.spc_trace import (
    UPLOAD_BANK_BIAS,
    read_upload_table,
    spc_lines,
    spc_trace,
    walk_upload,
)

BIAS_DEFINE = f"!SPC_UPLOAD_BANK_BIAS = ${UPLOAD_BANK_BIAS:02X}"
BIAS_NAME = "!SPC_UPLOAD_BANK_BIAS"
TABLE_SYMBOL = "spc_upload_table"

VECTORS_START = 0xFFE4
VECTORS_END = 0x10000
HEADER_AT = 0xFFC0

SUFFIX = {
    "direct": ".b",
    "direct_x": ".b",
    "direct_y": ".b",
    "direct_indirect": ".b",
    "direct_indirect_long": ".b",
    "direct_x_indirect": ".b",
    "direct_indirect_y": ".b",
    "direct_indirect_long_y": ".b",
    "stack_relative": ".b",
    "stack_relative_indirect_y": ".b",
    "absolute": ".w",
    "absolute_x": ".w",
    "absolute_y": ".w",
    "absolute_indirect": ".w",
    "absolute_indirect_long": ".w",
    "absolute_x_indirect": ".w",
    "long": ".l",
    "long_x": ".l",
}

OPERAND = {
    "direct": "${:02X}",
    "direct_x": "${:02X},x",
    "direct_y": "${:02X},y",
    "direct_indirect": "(${:02X})",
    "direct_indirect_long": "[${:02X}]",
    "direct_x_indirect": "(${:02X},x)",
    "direct_indirect_y": "(${:02X}),y",
    "direct_indirect_long_y": "[${:02X}],y",
    "stack_relative": "${:02X},s",
    "stack_relative_indirect_y": "(${:02X},s),y",
    "absolute": "${:04X}",
    "absolute_x": "${:04X},x",
    "absolute_y": "${:04X},y",
    "absolute_indirect": "(${:04X})",
    "absolute_indirect_long": "[${:04X}]",
    "absolute_x_indirect": "(${:04X},x)",
    "long": "${:06X}",
    "long_x": "${:06X},x",
    "relative": "${:06X}",
    "relative_long": "${:06X}",
}


class Emitted(list):
    skipped = 0
    unplaced = 0
    raw_branches = 0
    raw_jumps = 0
    raw_table_words = 0
    tables_written = 0
    tables_skipped = 0
    table_entries_labelled = 0
    code_pointers_labelled = 0
    code_pointer_halves_labelled = 0
    data_table_words = 0
    raw_data_refs = 0
    raw_indirect = 0
    indirect_labelled = 0
    data_refs_absolute = 0
    data_refs_long = 0
    data_labels = 0
    data_refs_code_offset = 0
    raw_data_ref_sites = ()
    yield_dependent_refs = 0
    yield_dependent_ref_banks = {}
    spc_code_bytes = 0
    spc_raw_branches = 0
    spc_upload_entries_typed = 0
    spc_upload_entries_numeric = 0
    spc_headers_typed = 0
    vectors_labelled = 0


INDEX = {"absolute_x": ",x", "absolute_y": ",y", "long_x": ",x"}


def jump_target(instr):
    if instr.opcode in ABSOLUTE_JUMPS:
        return (instr.addr & 0xFF0000) | instr.operand, 0
    if instr.opcode in LONG_JUMPS:
        return split_mirror(instr.operand)
    return None


def format_instr(instr, names=None, pointers=None, covered=None, data_refs=None):
    mn = instr.mnemonic.lower()
    mode = instr.mode
    op = instr.operand
    if mode == "implied":
        return mn
    if mode == "accumulator":
        return f"{mn} a"
    if mode == "immediate8":
        return f"{mn} #${op:02X}"
    if mode in ("immediate_m", "immediate_x"):
        if instr.size == 2:
            return f"{mn}.b #${op:02X}"
        dest = pointers.get(instr.addr) if pointers else None
        if dest is not None and names and dest in names:
            mask = "" if dest >> 16 == instr.addr >> 16 else "&$FFFF"
            return f"{mn}.w #{names[dest]}{mask}"
        return f"{mn}.w #${op:04X}"
    if mode == "block_move":
        return f"{mn} ${op & 0xFF:02X},${op >> 8:02X}"
    if mode in ("relative", "relative_long"):
        if names and op in names:
            return f"{mn} {names[op]}"
        width = 0xFF if mode == "relative" else 0xFFFF
        raw = (op - (instr.addr + instr.size)) & width
        return f"{mn} ${raw:0{2 if mode == 'relative' else 4}X}"
    ref = data_refs.get(instr.addr) if data_refs else None
    if ref and mode == "absolute_x_indirect":
        return f"{mn}.w ({ref[1]},x)"
    if ref:
        target, text, mirror = ref
        mask = "&$FFFF" if mode in ABSOLUTE_DATA_MODES and target >> 16 != instr.addr >> 16 else ""
        suffix = f"|${mirror:06X}" if mirror else ""
        return f"{mn}{SUFFIX[mode]} {text}{mask}{suffix}{INDEX.get(mode, '')}"
    target = jump_target(instr)
    suffix = f"|${target[1]:06X}" if target and target[1] else ""
    if target and names and target[0] in names:
        return f"{mn}{SUFFIX[mode]} {names[target[0]]}{suffix}"
    if target and names and covered and target[0] in covered:
        start = covered[target[0]]
        return f"{mn}{SUFFIX[mode]} {names[start]}+{target[0] - start}{suffix}"
    return f"{mn}{SUFFIX[mode]} " + OPERAND[mode].format(op)


def _db_lines(data):
    for i in range(0, len(data), 16):
        yield "db " + ",".join(f"${b:02X}" for b in data[i:i + 16])


def _label(symbols, addr):
    name = symbols.name_for(addr)
    return name if name else f"code_{addr:06X}"


def _table_entries(rom, use):
    size = 3 if use.long else 2
    pc = snes_to_pc(use.table)
    for i in range(use.count):
        at = use.table + i * use.stride
        raw = int.from_bytes(rom[pc + i * use.stride:pc + i * use.stride + size], "little")
        if use.long:
            target, mirror = split_mirror(raw)
            yield at, 3, target, mirror
        else:
            yield at, 2, canonical((use.bank << 16) | raw), 0


def _entry_line(is_long, name, target, mirror, home_bank):
    if is_long:
        return f"dl {name}" + (f"|${mirror:06X}" if mirror else "")
    mask = "" if target >> 16 == home_bank else "&$FFFF"
    return f"dw {name}{mask}"


@dataclass
class Placed:
    by_bank: dict = field(default_factory=dict)
    starts: set = field(default_factory=set)
    covered: dict = field(default_factory=dict)
    skipped: int = 0
    named: set = field(default_factory=set)


@dataclass
class Tables:
    items: dict = field(default_factory=dict)
    written: int = 0
    skipped: int = 0
    skipped_entries: int = 0
    data_words: int = 0


def _place(rom, cm, symbols):
    placed = Placed()
    banks = len(rom) // 0x8000
    end_of = {}
    inline_bytes = {
        start + i for start, length in cm.inline_data.items() for i in range(length)
    }
    for addr in sorted(cm.instrs):
        instr = cm.instrs[addr]
        bank = addr >> 16
        top = end_of.get(bank, 0)
        if any(b in inline_bytes for b in range(addr, addr + instr.size)):
            placed.skipped += 1
            continue
        if addr < top or (addr & 0xFFFF) + instr.size > 0x10000 or bank >= banks:
            placed.skipped += 1
            continue
        end_of[bank] = addr + instr.size
        placed.by_bank.setdefault(bank, []).append(instr)
    for group in placed.by_bank.values():
        for i in group:
            placed.starts.add(i.addr)
            for b in range(i.addr, i.addr + i.size):
                placed.covered[b] = i.addr
    placed.named = {a for a in symbols.rom if a in placed.starts}
    return placed


def _select_tables(rom, cm, placed):
    tables = Tables()
    covered = {}
    for use in cm.tables.values():
        size = 3 if use.long else 2
        span = range(use.table, use.table + (use.count - 1) * use.stride + size)
        items = list(_table_entries(rom, use)) if use.count >= 1 and use.stride >= size else []
        crosses = any(
            (at & 0xFFFF) < 0x8000 or (at & 0xFFFF) + sz > 0x10000 for at, sz, _, _ in items
        )
        clashes = any(
            covered.get(b, (at, sz)) != (at, sz)
            for at, sz, _, _ in items
            for b in range(at, at + sz)
        )
        if (
            not items
            or crosses
            or clashes
            or snes_to_pc(use.table) + len(span) > len(rom)
            or any(b in placed.covered for b in span)
        ):
            tables.skipped += 1
            tables.skipped_entries += max(use.count, 0)
            continue
        tables.written += 1
        for at, sz, target, mirror in items:
            covered.update((b, (at, sz)) for b in range(at, at + sz))
            tables.items[at] = (use, sz, target, mirror)
    return tables


@dataclass
class DataUse:
    table: int
    count: int
    bank: int
    long: bool = False
    stride: int = 2
    data: bool = True


def _select_data_tables(rom, cm, placed, tables):
    targets = set()
    starts = set()
    covered = {b: at for at, (_, sz, _, _) in tables.items.items() for b in range(at, at + sz)}
    for dt in cm.data_tables:
        table = canonical(dt.table)
        tpc = snes_to_pc(table)
        span = range(table, table + 2 * dt.count)
        words = [int.from_bytes(rom[tpc + 2 * i:tpc + 2 * i + 2], "little") for i in range(dt.count)]
        found = [canonical((dt.bank << 16) | w) for w in words]
        bad = (
            tpc + 2 * dt.count > len(rom)
            or (table & 0xFFFF) < 0x8000
            or (table & 0xFFFF) + 2 * dt.count > 0x10000
            or any(b in placed.covered or b in covered for b in span)
            or any(w < 0x8000 or pc_or_none(rom, t) is None for w, t in zip(words, found))
            or any(t in placed.covered or t in covered or t in span for t in found)
        )
        if bad:
            tables.skipped += 1
            tables.skipped_entries += dt.count
            continue
        tables.written += 1
        use = DataUse(table, dt.count, dt.bank)
        starts.add(table)
        for i, target in enumerate(found):
            at = table + 2 * i
            covered.update((b, at) for b in (at, at + 1))
            tables.items[at] = (use, 2, target, 0)
            targets.add(target)
            tables.data_words += 1
    return targets, starts


def _select_vectors(rom, placed, tables):
    if len(rom) < 0x8000:
        return {}
    table_cover = {b for at, (_, sz, _, _) in tables.items.items() for b in range(at, at + sz)}
    found = {}
    for at in range(VECTORS_START, VECTORS_END, 2):
        target = int.from_bytes(rom[snes_to_pc(at):snes_to_pc(at) + 2], "little")
        if (
            target in placed.starts
            and at not in placed.covered
            and at + 1 not in placed.covered
            and at not in table_cover
            and at + 1 not in table_cover
        ):
            found[at] = target
    return found


def _render_bank(rom, bank, placed, names, pointer_sites, table_lines, data_names=None, data_refs=None, asset_at=None, spc_at=None, overrides=None):
    overrides = overrides or {}
    data_names = data_names or {}
    asset_at = asset_at or {}
    spc_at = spc_at or {}

    def data_lines(start_addr, end_addr):
        cursor = start_addr
        points = sorted(a for a in set(table_lines) | set(data_names) | set(asset_at) | set(spc_at) if start_addr <= a < end_addr)
        for at in points:
            if at > cursor:
                pc = snes_to_pc(cursor)
                yield from _db_lines(rom[pc:pc + at - cursor])
                cursor = at
            if at in data_names:
                yield data_names[at] + ":"
            if at in table_lines:
                yield table_lines[at][1]
                cursor = at + table_lines[at][0]
            if at in spc_at:
                yield from spc_at[at][0]
                cursor = spc_at[at][1]
            if at in asset_at:
                yield f'incbin "../assets/{asset_at[at].name}.bin"'
                cursor = asset_at[at].end
        if cursor < end_addr:
            pc = snes_to_pc(cursor)
            yield from _db_lines(rom[pc:pc + end_addr - cursor])

    lines = [f"org ${bank:02X}8000"]
    pos = bank << 16 | 0x8000
    end = pos + 0x8000
    for instr in placed.by_bank.get(bank, []):
        addr = instr.addr
        if addr > pos:
            lines.extend(data_lines(pos, addr))
        if addr in names:
            lines.append(names[addr] + ":")
        lines.append(overrides.get(addr) or format_instr(instr, names, pointer_sites, placed.covered, data_refs))
        pos = addr + instr.size
    if pos < end:
        lines.extend(data_lines(pos, end))
    return lines


def _check_assets(assets, placed, names, data_names, table_lines, symbols):
    label_addrs = sorted(set(names) | set(data_names) | set(symbols.rom))
    spans = [(at, at + size) for at, (size, _) in table_lines.items()]
    for asset in assets:
        for b in range(asset.start, asset.end):
            if b in placed.covered:
                raise ValueError(f"asset {asset.name}: instruction at ${placed.covered[b]:06X} overlaps it")
        for a in label_addrs:
            if asset.start < a < asset.end or (a == asset.start and a in symbols.rom and a not in names and a not in data_names):
                raise ValueError(f"asset {asset.name}: label {symbols.rom.get(a) or names.get(a) or data_names.get(a)} at ${a:06X} inside it")
        for lo, hi in spans:
            if lo < asset.end and asset.start < hi:
                raise ValueError(f"asset {asset.name}: table entry at ${lo:06X} inside it")


def _point(spc_at, at, lines, end=None):
    end = at if end is None else end
    if at in spc_at:
        old_lines, old_end = spc_at[at]
        spc_at[at] = (old_lines + lines, max(old_end, end))
    else:
        spc_at[at] = (lines, end)


def _bank_byte_expression(label, bank):
    base = f"({label}|$800000)" if bank & 0x80 else label
    text = f"({base}>>16)-{BIAS_NAME}"
    return f"({text})&$FF" if bank < UPLOAD_BANK_BIAS else text


def _length_expression(start_label, end_label, crossing):
    text = f"{end_label}-{start_label}"
    if crossing:
        text += f"-$8000*(({end_label}>>16)-({start_label}>>16))"
    return text


def _plan_uploads(rom, spc_blocks, assets, placed, symbols, written, spc_at):
    table = next((a for a, n in symbols.rom.items() if n == TABLE_SYMBOL), None)
    if table is None or not spc_blocks:
        return set(), None
    entries = read_upload_table(rom, table)
    asset_spans = [(snes_to_pc(a.start), snes_to_pc(a.start) + a.length) for a in assets]
    labels = []
    first_label = {}
    claimed = set()
    typed = 0
    for entry in entries:
        if not entry.used:
            continue
        chain = walk_upload(rom, list(spc_blocks), entry.header)
        if chain is None:
            continue
        if any(b in placed.covered for b in range(entry.at, entry.at + 3)):
            continue
        label = first_label.get(entry.header)
        if label is None:
            headers = [h for h, _ in chain.headers] + [chain.end_header]
            edges = list(headers) + [h + 4 for h, _ in chain.headers]
            edges += [pc_to_snes(snes_to_pc(h) + 4 + b.length) for h, b in chain.headers]
            if (
                any(snes_to_pc(h) < a_hi and a_lo < snes_to_pc(h) + 4 for h in headers for a_lo, a_hi in asset_spans)
                or any(b in placed.covered for h in headers for b in range(h, h + 4))
                or any(e in placed.covered for e in edges)
                or any(h in claimed for h in headers)
            ):
                continue
            claimed.update(headers)
            label = f"spc_upload_{entry.index:02x}"
            first_label[entry.header] = label
            labels.append(label)
            for n, (hdr, block) in enumerate(chain.headers):
                start = hdr + 4
                end = pc_to_snes(snes_to_pc(start) + block.length)
                start_label = f"spc_block_{block.name}"
                end_label = f"{start_label}_end"
                labels += [start_label, end_label]
                length = _length_expression(start_label, end_label, end >> 16 != start >> 16)
                lines = ([f"{label}:"] if n == 0 else []) + [f"dw {length}, ${block.aram:04X}"]
                _point(spc_at, hdr, lines, hdr + 4)
                _point(spc_at, start, [f"{start_label}:"])
                _point(spc_at, end, [f"{end_label}:"])
            lines = ([f"{label}:"] if not chain.headers else []) + [f"dw 0, ${chain.entry:04X}"]
            _point(spc_at, chain.end_header, lines, chain.end_header + 4)
            written.spc_headers_typed += len(chain.headers) + 1
        word = f"{label}&$7FFF"
        if entry.word & 0x8000:
            word = f"({word})|$8000"
        _point(spc_at, entry.at, [f"dw {word}"], entry.at + 2)
        _point(spc_at, entry.at + 2, [f"db {_bank_byte_expression(label, entry.bank)}"], entry.at + 3)
        typed += 1
    written.spc_upload_entries_typed = typed
    written.spc_upload_entries_numeric = len(entries) - typed
    if len(set(labels)) != len(labels):
        raise ValueError("upload labels are not unique")
    return set(labels), (table if typed else None)


def _bias_overrides(placed, data_plan, table):
    overrides = {}
    for addr, (target, _, _) in data_plan.items():
        if target != table + 2:
            continue
        group = placed.by_bank.get(addr >> 16, [])
        index = next((i for i, x in enumerate(group) if x.addr == addr), None)
        if index is None or index + 2 >= len(group):
            continue
        clc, adc = group[index + 1], group[index + 2]
        if (
            clc.mnemonic.lower() == "clc"
            and adc.mnemonic.lower() == "adc"
            and adc.mode == "immediate_m"
            and adc.size == 2
            and adc.operand == UPLOAD_BANK_BIAS
        ):
            overrides[adc.addr] = f"adc.b #{BIAS_NAME}"
    return overrides


def _check_payload_alignment(assets, spc_blocks):
    for block in spc_blocks:
        if block.kind == "driver":
            continue
        lo = snes_to_pc(block.start)
        hi = lo + block.length
        parts = {(snes_to_pc(s), snes_to_pc(s) + n) for s, n in payload_parts(block)}
        for asset in assets:
            a_lo = snes_to_pc(asset.start)
            a_hi = a_lo + asset.length
            if a_lo < hi and lo < a_hi and (a_lo, a_hi) not in parts:
                raise ValueError(f"asset {asset.name}: does not line up with upload block {block.name}")


def _plan_spc(rom, spc_blocks, assets, names, data_names, written, spc_at):
    seen = {}
    drivers = [b for b in spc_blocks if b.kind == "driver"]
    for block in drivers:
        if (block.start & 0xFFFF) + block.length > 0x10000:
            raise ValueError(f"driver {block.name}: crosses a bank boundary")
        pc = snes_to_pc(block.start)
        if pc + block.length > len(rom):
            raise ValueError(f"driver {block.name}: runs past the end of the ROM")
        for asset in assets:
            if asset.start < block.end and block.start < asset.end:
                raise ValueError(f"driver {block.name}: asset {asset.name} overlaps it")
        for other in drivers:
            if other is not block and other.start < block.end and block.start < other.end:
                raise ValueError(f"driver {block.name}: driver {other.name} overlaps it")
        data = rom[pc:pc + block.length]
        entries = ([block.entry] if block.entry is not None else []) + list(block.entries)
        spc = spc_trace(data, block.aram, entries, block.code_tables)
        lines, labels = spc_lines(data, block.aram, spc, block.data)
        for addr, label in labels.items():
            if label in seen:
                raise ValueError(f"driver {block.name}: label {label} already used by driver {seen[label]}")
            seen[label] = block.name
            if label in names.values() or label in data_names.values():
                raise ValueError(f"driver {block.name}: label {label} collides with a 65816 label")
        written.spc_code_bytes += spc.code_bytes
        written.spc_raw_branches += spc.raw_branches
        _point(spc_at, block.start, lines, block.end)
    return drivers


def emit(rom, cm, symbols, out_dir, assets=(), spc_blocks=()):
    out_dir = str(out_dir)
    os.makedirs(out_dir, exist_ok=True)
    banks = len(rom) // 0x8000
    written = Emitted()
    placed = _place(rom, cm, symbols)
    written.skipped = placed.skipped
    starts = placed.starts
    wanted = {a for a in cm.labels if a in starts} | placed.named
    for instr in (i for group in placed.by_bank.values() for i in group):
        if instr.mode in ("relative", "relative_long"):
            if instr.operand in starts:
                wanted.add(instr.operand)
            else:
                written.raw_branches += 1
        else:
            target = jump_target(instr)
            if target:
                if target[0] in starts:
                    wanted.add(target[0])
                elif target[0] in placed.covered:
                    wanted.add(placed.covered[target[0]])
                else:
                    written.raw_jumps += 1
    tables = _select_tables(rom, cm, placed)
    data_table_targets, data_table_starts = _select_data_tables(rom, cm, placed, tables)
    written.data_table_words = tables.data_words
    written.tables_written = tables.written
    written.tables_skipped = tables.skipped
    written.raw_table_words += tables.skipped_entries
    for at, (use, sz, target, mirror) in tables.items.items():
        if target in starts:
            wanted.add(target)
    pointer_sites = {
        a: d for a, d in cm.code_pointer_sites.items() if a in starts and d in starts
    }
    wanted.update(pointer_sites.values())
    written.code_pointers_labelled = len(pointer_sites)
    half_sites = {
        a: (d, part)
        for a, (d, part) in cm.code_pointer_half_sites.items()
        if a in starts and d in starts
    }
    wanted.update(d for d, _ in half_sites.values())
    written.code_pointer_halves_labelled = len(half_sites)
    vectors = _select_vectors(rom, placed, tables)
    wanted.update(vectors.values())
    data_plan, data_targets, indirect_only = plan_data(rom, cm, placed, tables, wanted, written)
    names = {a: _label(symbols, a) for a in wanted}
    table_lines = {}
    for at, (use, sz, target, mirror) in tables.items.items():
        if getattr(use, "data", False):
            continue
        if target in names:
            written.table_entries_labelled += 1
            table_lines[at] = (sz, _entry_line(use.long, names[target], target, mirror, use.table >> 16))
        else:
            written.raw_table_words += 1
            pc = snes_to_pc(at)
            raw = int.from_bytes(rom[pc:pc + sz], "little")
            table_lines[at] = (sz, f"{'dl' if use.long else 'dw'} ${raw:0{2 * sz}X}")
    for at, target in vectors.items():
        table_lines[at] = (2, f"dw {names[target]}")
    written.vectors_labelled = len(vectors)
    data_targets = data_targets | data_table_targets | data_table_starts
    data_names = data_label_names(symbols, data_targets, indirect_only - data_table_targets - data_table_starts)
    for at, (use, sz, target, mirror) in tables.items.items():
        if getattr(use, "data", False):
            table_lines[at] = (sz, _entry_line(False, data_names[target], target, 0, use.table >> 16))
    if len(rom) >= 0x8000 and HEADER_AT not in placed.covered and HEADER_AT not in tables.items:
        data_names[HEADER_AT] = "rom_header"
    written.data_labels = len(data_names)
    emitted_names = set(names.values()) | set(data_names.values())
    written.unplaced = sum(1 for name in set(symbols.rom.values()) if name not in emitted_names)
    spc_at = {}
    upload_labels, upload_table = _plan_uploads(rom, spc_blocks, assets, placed, symbols, written, spc_at)
    taken = set(names.values()) | set(data_names.values()) | set(symbols.rom.values())
    for label in sorted(upload_labels & taken):
        raise ValueError(f"upload label {label} collides with another label")
    bias = _bias_overrides(placed, data_plan, upload_table) if upload_table is not None else {}
    if upload_table is not None and not bias:
        raise ValueError("upload table is typed but the bias add in apu_upload was not found")
    overrides = dict(bias)
    for a, (dest, part) in half_sites.items():
        mn = cm.instrs[a].mnemonic.lower()
        expr = f"({names[dest]}>>8)&$FF" if part == "hi" else f"{names[dest]}&$FF"
        overrides[a] = f"{mn}.b #{expr}"
    _check_payload_alignment(assets, spc_blocks)
    drivers = _plan_spc(rom, spc_blocks, assets, names, data_names, written, spc_at)
    _check_assets(list(assets) + drivers, placed, names, data_names, table_lines, symbols)
    asset_at = {a.start: a for a in assets}
    data_refs = {}
    for addr, (target, offset_from, mirror) in data_plan.items():
        if offset_from is None:
            text = names[target] if target in names else data_names[target]
        else:
            text = f"{names[offset_from]}+{target - offset_from}"
        data_refs[addr] = (target, text, mirror)
    for bank in range(banks):
        lines = _render_bank(rom, bank, placed, names, pointer_sites, table_lines, data_names, data_refs, asset_at, spc_at, overrides)
        path = os.path.join(out_dir, f"bank_{bank:02X}.asm")
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines) + "\n")
        written.append(path)
    main = ["lorom"] + ([BIAS_DEFINE] if upload_table is not None else []) + [f'incsrc "bank_{b:02X}.asm"' for b in range(banks)]
    main_path = os.path.join(out_dir, "main.asm")
    with open(main_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(main) + "\n")
    written.insert(0, main_path)
    return written
