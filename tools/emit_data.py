from dataclasses import dataclass

from tools.rom import canonical, pc_or_none

ABSOLUTE_JUMPS = (0x20, 0x4C)
LONG_JUMPS = (0x22, 0x5C)
PUSH_ABSOLUTE = 0xF4
ABSOLUTE_DATA_MODES = ("absolute", "absolute_x", "absolute_y")
LONG_DATA_MODES = ("long", "long_x")
WRAM_BANKS = (0x7E, 0x7F)
MIRROR_BANKS = (0x40, 0x70)
BANK_MASK = 0x7F
YIELD_CLASSES = ("verified", "unverified", "contradicted")


@dataclass
class DataUse:
    table: int
    count: int
    bank: int
    long: bool = False
    stride: int = 2


def split_mirror(operand):
    target = canonical(operand)
    mirror = operand & 0x800000
    if MIRROR_BANKS[0] <= target >> 16 < MIRROR_BANKS[1]:
        target -= 0x400000
        mirror |= 0x400000
    return target, mirror


def data_target(rom, instr, db):
    if instr.opcode in ABSOLUTE_JUMPS or instr.opcode in LONG_JUMPS:
        return None
    if instr.mode in ABSOLUTE_DATA_MODES and instr.opcode != PUSH_ABSOLUTE:
        if instr.operand < 0x8000:
            return None
        if db is None:
            return "raw"
        if db in WRAM_BANKS:
            return None
        target = ((db & 0x7F) << 16) | instr.operand
        return (target, 0) if pc_or_none(rom, target) is not None else "raw"
    if instr.mode in LONG_DATA_MODES:
        target, mirror = split_mirror(instr.operand)
        if (target >> 16) in WRAM_BANKS or (target & 0xFFFF) < 0x8000:
            return None
        return (target, mirror) if pc_or_none(rom, target) is not None else "raw"
    return None


def indirect_target(rom, instr, tables):
    if instr.operand < 0x8000:
        return None
    target = (instr.addr & 0xFF0000) | instr.operand
    if target in tables and pc_or_none(rom, target) is not None:
        return (target, 0)
    return "raw"


def yield_class(cm, addr):
    keep = cm.keep_data_bank[addr]
    traced = cm.strict_db(addr)
    if traced is None:
        return "unverified"
    if traced & BANK_MASK == keep & BANK_MASK:
        return "verified"
    if addr in cm.yield_dependent:
        return "contradicted"
    return "unverified"


def plan_data(rom, cm, placed, tables, wanted, written):
    table_cover = {}
    for at, (use, sz, _, _) in tables.items.items():
        for b in range(at, at + sz):
            table_cover[b] = at
    plan = {}
    targets = set()
    direct_targets = set()
    raw_sites = []
    raw_indirect = []
    yield_banks = {}
    yield_classes = {name: {} for name in YIELD_CLASSES}
    yield_sites = set()
    for instr in (i for group in placed.by_bank.values() for i in group):
        indirect = instr.mode == "absolute_x_indirect"
        if indirect:
            found = indirect_target(rom, instr, cm.tables)
        else:
            found = data_target(rom, instr, cm.label_db(instr.addr))
            if instr.addr in cm.keep_data_bank and instr.mode in ABSOLUTE_DATA_MODES and isinstance(found, tuple):
                bank = found[0] >> 16
                yield_banks[bank] = yield_banks.get(bank, 0) + 1
                counts = yield_classes[yield_class(cm, instr.addr)]
                counts[bank] = counts.get(bank, 0) + 1
                yield_sites |= cm.db_trace_origins.get(instr.addr, frozenset())
        if found is None:
            continue
        sites = raw_indirect if indirect else raw_sites
        if found == "raw":
            sites.append(instr.addr)
            continue
        target, mirror = found
        if target in placed.starts:
            wanted.add(target)
            plan[instr.addr] = (target, None, mirror)
        elif target in placed.covered:
            start = placed.covered[target]
            wanted.add(start)
            plan[instr.addr] = (target, start, mirror)
            written.data_refs_code_offset += 1
        elif table_cover.get(target, target) != target:
            use = tables.items[table_cover[target]][0]
            if indirect:
                sites.append(instr.addr)
                continue
            targets.add(use.table)
            if isinstance(use, DataUse):
                direct_targets.add(use.table)
            plan[instr.addr] = (target, use.table, mirror)
        elif target - 1 in cm.offset_words:
            targets.add(target - 1)
            direct_targets.add(target - 1)
            plan[instr.addr] = (target, target - 1, mirror)
        else:
            targets.add(target)
            if not indirect:
                direct_targets.add(target)
            plan[instr.addr] = (target, None, mirror)
        if indirect:
            written.indirect_labelled += 1
        elif instr.mode in LONG_DATA_MODES:
            written.data_refs_long += 1
        else:
            written.data_refs_absolute += 1
    written.raw_data_refs = len(raw_sites)
    written.yield_dependent_refs = sum(yield_banks.values())
    written.yield_dependent_ref_banks = dict(sorted(yield_banks.items()))
    written.yield_ref_sites = yield_sites
    for name, counts in yield_classes.items():
        setattr(written, f"yield_{name}_refs", sum(counts.values()))
        setattr(written, f"yield_{name}_ref_banks", dict(sorted(counts.items())))
    written.raw_indirect = len(raw_indirect)
    written.raw_data_ref_sites = tuple(sorted(raw_sites))
    return plan, targets, targets - direct_targets


def data_label_names(symbols, targets, indirect_only):
    names = {}
    for t in targets:
        prefix = "jtbl" if t in indirect_only else "data"
        names[t] = symbols.name_for(t) or f"{prefix}_{t:06X}"
    return names


def plan_data_pointers(rom, cm, placed, tables, assets, wanted):
    entry_cover = {}
    for at, (_, sz, _, _) in tables.items.items():
        for b in range(at, at + sz):
            entry_cover[b] = at
    sites = {}
    for addr, target in cm.data_pointer_sites.items():
        sites[addr] = (target, "lo")
    for addr, (target, part) in cm.data_pointer_pair_sites.items():
        sites[addr] = (target, part)
    for addr, (target, part) in cm.data_pointer_half_sites.items():
        sites[addr] = (target, f"{part}_byte")
    plan = {}
    labels = set()
    for addr in sorted(sites):
        if addr not in placed.starts:
            continue
        target, part = sites[addr]
        if target in placed.starts:
            wanted.add(target)
            plan[addr] = (target, 0, part)
            continue
        if target in placed.covered:
            raise ValueError(f"data pointer at ${addr:06X}: target ${target:06X} is inside an instruction")
        if (target & 0xFFFF) < 0x8000 or pc_or_none(rom, target) is None:
            raise ValueError(f"data pointer at ${addr:06X}: target ${target:06X} is not in the ROM")
        anchor = target
        asset = next((a for a in assets if a.start < target < a.end), None)
        if asset is not None:
            anchor = asset.start
        elif target in entry_cover:
            anchor = entry_cover[target]
        labels.add(anchor)
        plan[addr] = (anchor, target - anchor, part)
    return plan, labels
