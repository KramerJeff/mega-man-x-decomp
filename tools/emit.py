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
from tools.rom import canonical, snes_to_pc
from tools.spc_trace import spc_lines, spc_trace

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


def _render_bank(rom, bank, placed, names, pointer_sites, table_lines, data_names=None, data_refs=None, asset_at=None, spc_at=None):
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
            if at in asset_at:
                yield f'incbin "../assets/{asset_at[at].name}.bin"'
                cursor = asset_at[at].end
            if at in spc_at:
                yield from spc_at[at][0]
                cursor = spc_at[at][1]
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
        lines.append(format_instr(instr, names, pointer_sites, placed.covered, data_refs))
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
            if asset.start <= a < asset.end:
                raise ValueError(f"asset {asset.name}: label {symbols.rom.get(a) or names.get(a) or data_names.get(a)} at ${a:06X} inside it")
        for lo, hi in spans:
            if lo < asset.end and asset.start < hi:
                raise ValueError(f"asset {asset.name}: table entry at ${lo:06X} inside it")


def _plan_spc(rom, spc_blocks, assets, names, data_names, written):
    spc_at = {}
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
        spc_at[block.start] = (lines, block.end)
    return drivers, spc_at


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
    vectors = _select_vectors(rom, placed, tables)
    wanted.update(vectors.values())
    data_plan, data_targets, indirect_only = plan_data(rom, cm, placed, tables, wanted, written)
    names = {a: _label(symbols, a) for a in wanted}
    table_lines = {}
    for at, (use, sz, target, mirror) in tables.items.items():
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
    data_names = data_label_names(symbols, data_targets, indirect_only)
    if len(rom) >= 0x8000 and HEADER_AT not in placed.covered and HEADER_AT not in tables.items:
        data_names[HEADER_AT] = "rom_header"
    written.data_labels = len(data_names)
    emitted_names = set(names.values()) | set(data_names.values())
    written.unplaced = sum(1 for name in set(symbols.rom.values()) if name not in emitted_names)
    drivers, spc_at = _plan_spc(rom, spc_blocks, assets, names, data_names, written)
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
        lines = _render_bank(rom, bank, placed, names, pointer_sites, table_lines, data_names, data_refs, asset_at, spc_at)
        path = os.path.join(out_dir, f"bank_{bank:02X}.asm")
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines) + "\n")
        written.append(path)
    main = ["lorom"] + [f'incsrc "bank_{b:02X}.asm"' for b in range(banks)]
    main_path = os.path.join(out_dir, "main.asm")
    with open(main_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(main) + "\n")
    written.insert(0, main_path)
    return written
