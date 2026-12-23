import hashlib
import heapq
import os
from dataclasses import dataclass, field
from typing import NamedTuple

from tools.decode import decode, instr_size
from tools.bank_facts import load_bank_facts
from tools.hints import CodePointer, CodePointerHalves, CodeTable, DataPointer, DataPointerHalves, DataPointerPair, DataTable, Entry, HALF_LOADS, POINTER_MNEMONICS, Hints, JumpTable, expand_long_record_pointers, expand_record_pointers, load_hints, load_project_hints, parse_addr
from tools.import_db_trace import load_db_trace
from tools.offset_words import walk
from tools.rom import canonical, fmt_addr, pc_or_none, snes_to_pc
from tools.structs import common_struct, load_project_structs, slot_struct


@dataclass
class Stop:
    addr: int
    reason: str


@dataclass
class Conflict:
    addr: int
    first: tuple
    second: tuple


@dataclass
class TableUse:
    table: int
    count: int
    stride: int
    long: bool
    bank: int
    kind: str


@dataclass
class CodeMap:
    instrs: dict = field(default_factory=dict)
    flags: dict = field(default_factory=dict)
    labels: set = field(default_factory=set)
    conflicts: list = field(default_factory=list)
    stops: list = field(default_factory=list)
    auto_tables: list = field(default_factory=list)
    inline_data: dict = field(default_factory=dict)
    unused_hints: list = field(default_factory=list)
    tables: dict = field(default_factory=dict)
    code_pointer_sites: dict = field(default_factory=dict)
    code_pointer_half_sites: dict = field(default_factory=dict)
    data_pointer_sites: dict = field(default_factory=dict)
    data_pointer_pair_sites: dict = field(default_factory=dict)
    data_pointer_half_sites: dict = field(default_factory=dict)
    data_tables: list = field(default_factory=list)
    long_data_tables: list = field(default_factory=list)
    data_bank: dict = field(default_factory=dict)
    indirect_targets: dict = field(default_factory=dict)
    seeds: set = field(default_factory=set)
    code_table_spans: list = field(default_factory=list)
    callee_db_exit: dict = field(default_factory=dict)
    callee_db_exits: dict = field(default_factory=dict)
    yield_db: int | None = None
    yield_dependent: set = field(default_factory=set)
    keep_data_bank: dict = field(default_factory=dict)
    reset_path: set = field(default_factory=set)
    traced_data_bank: dict = field(default_factory=dict)
    db_trace_split: dict = field(default_factory=dict)
    db_trace_origins: dict = field(default_factory=dict)
    direct_page: dict = field(default_factory=dict)
    index_regs: dict = field(default_factory=dict)
    indexed_bases: dict = field(default_factory=dict)
    not_routines: set = field(default_factory=set)
    offset_words: dict = field(default_factory=dict)
    observed_db: dict = field(default_factory=dict)
    dropping_callees: set = field(default_factory=set)

    def strict_db(self, addr):
        if addr in self.traced_data_bank:
            return self.traced_data_bank[addr]
        known = self.data_bank.get(addr)
        return self.observed_db.get(addr) if known is None else known

    def label_db(self, addr):
        known = self.keep_data_bank.get(addr, self.data_bank.get(addr))
        return self.observed_db.get(addr) if known is None else known

    def add_table(self, use):
        known = self.tables.get(use.table)
        if known is None or use.count > known.count:
            self.tables[use.table] = use

    @classmethod
    def empty(cls):
        return cls()

    def placed_instrs(self):
        inline = {
            start + i for start, length in self.inline_data.items() for i in range(length)
        }
        return {
            addr: instr
            for addr, instr in self.instrs.items()
            if not any(b in inline for b in range(addr, addr + instr.size))
        }


ENDS_PATH = {"RTS", "RTL", "RTI", "JMP", "JML", "BRA", "BRL", "BRK", "COP", "STP"}
INDIRECT_MODES = {"absolute_indirect", "absolute_indirect_long", "absolute_x_indirect"}


def jump_target(instr):
    if instr.mode == "long":
        return canonical(instr.operand)
    if instr.mode == "absolute":
        return canonical((instr.addr & 0xFF0000) | instr.operand)
    return canonical(instr.operand)


MAX_AUTO_ENTRIES = 128


def _guess_table(rom, instr):
    if instr.mode != "absolute_x_indirect":
        return None
    bank = instr.addr & 0xFF0000
    base = (instr.addr & 0xFFFF) + 3
    if instr.operand != base:
        return None
    lowest = 0x10000
    count = 0
    while count < MAX_AUTO_ENTRIES:
        pos = base + 2 * count
        if pos >= lowest or pos + 2 > 0x10000:
            break
        tpc = pc_or_none(rom, bank | pos)
        if tpc is None or tpc + 2 > len(rom):
            break
        word = int.from_bytes(rom[tpc:tpc + 2], "little")
        if word < 0x8000:
            break
        if word >= base:
            lowest = min(lowest, word)
        count += 1
    if count == 0:
        return None
    return JumpTable(instr.addr, bank | base, count, bank >> 16, True)


def trace(rom, entries, hints, auto_tables=True, db_trace=None, structs=None, bank_facts=None):
    cm = CodeMap.empty()
    cm.observed_db = dict(bank_facts or {})
    cm.not_routines = {canonical(a) for a in hints.not_routines}
    for table in hints.offset_tables:
        if table.form:
            cm.offset_words.update(walk(rom, canonical(table.base), table.form).words)
    tables = {canonical(t.at): t for t in hints.jump_tables}
    rejected = {canonical(a) for a in hints.reject}
    pointers = {canonical(p.at): p for p in hints.code_pointers}
    half_sites = {}
    for h in hints.code_pointer_halves:
        half_sites[canonical(h.hi)] = (h, "hi")
        half_sites[canonical(h.lo)] = (h, "lo")
    half_values = {}
    data_pointers = {canonical(p.at): p for p in hints.data_pointers}
    pair_sites = {}
    for pair in hints.data_pointer_pairs:
        pair_sites[canonical(pair.lo)] = (pair, "lo")
        pair_sites[canonical(pair.bank_at)] = (pair, "bank")
    pair_values = {}
    data_half_sites = {}
    for dh in hints.data_pointer_halves:
        data_half_sites[canonical(dh.hi)] = (dh, "hi")
        data_half_sites[canonical(dh.lo)] = (dh, "lo")
    data_half_values = {}
    returns = {canonical(k): v for k, v in hints.returns.items()}
    inline_args = {canonical(k): v for k, v in hints.inline_args.items()}
    seen_conflicts = set()
    owner = {}
    seen_overlaps = set()
    work = []
    used = set()
    table_bytes = set()

    for entry in list(entries) + list(hints.entries):
        addr = canonical(entry.addr)
        cm.labels.add(addr)
        cm.seeds.add(addr)
        heapq.heappush(work, (addr, entry.m8, entry.x8, ()))

    def target(addr, instr_addr, m8, x8, keep=()):
        if pc_or_none(rom, addr) is None:
            cm.stops.append(Stop(instr_addr, "non_rom_target"))
            return False
        cm.labels.add(addr)
        heapq.heappush(work, (addr, m8, x8, keep))
        return True

    for jt in hints.jump_tables:
        jpc = pc_or_none(rom, jt.table)
        if jt.count >= 1 and jpc is not None and jpc + 2 * jt.count <= len(rom):
            table_bytes.update(range(canonical(jt.table), canonical(jt.table) + 2 * jt.count))

    record_tables = []
    long_record_tables = []
    for rp in hints.record_pointers:
        used.add(("record_pointers", canonical(rp.start)))
        try:
            record_tables.extend(expand_record_pointers(rom, Hints(record_pointers=[rp])))
            long_record_tables.extend(expand_long_record_pointers(rom, Hints(record_pointers=[rp])))
        except ValueError:
            cm.stops.append(Stop(canonical(rp.start), "bad_hint"))
    for dt in list(hints.data_tables) + record_tables:
        dpc = pc_or_none(rom, dt.table)
        if dpc is None or dpc + 2 * dt.count > len(rom):
            cm.stops.append(Stop(canonical(dt.table), "bad_hint"))
            continue
        used.add(("data_table", canonical(dt.table)))
        cm.data_tables.append(dt)
        table_bytes.update(range(canonical(dt.table), canonical(dt.table) + 2 * dt.count))

    for lt in list(hints.long_data_tables) + long_record_tables:
        lpc = pc_or_none(rom, lt.table)
        if lpc is None or lpc + 3 * lt.count > len(rom):
            cm.stops.append(Stop(canonical(lt.table), "bad_hint"))
            continue
        used.add(("long_data_table", canonical(lt.table)))
        cm.long_data_tables.append(lt)
        table_bytes.update(range(canonical(lt.table), canonical(lt.table) + 3 * lt.count))

    for ct in hints.code_tables:
        size = 3 if ct.long else 2
        tpc = pc_or_none(rom, ct.table)
        last = ct.stride * (ct.count - 1) + size
        if ct.count < 1 or ct.stride < 1 or tpc is None or tpc + last > len(rom):
            cm.stops.append(Stop(canonical(ct.table), "bad_hint"))
            continue
        used.add(("code_table", canonical(ct.table)))
        cm.add_table(TableUse(canonical(ct.table), ct.count, ct.stride, ct.long, ct.bank, "code"))
        table_bytes.update(range(canonical(ct.table), canonical(ct.table) + last))
        dests = []
        for i in range(ct.count):
            raw = int.from_bytes(rom[tpc + ct.stride * i:tpc + ct.stride * i + size], "little")
            dest = raw if ct.long else (ct.bank << 16) | raw
            if target(canonical(dest), canonical(ct.table), ct.m8, ct.x8):
                dests.append(canonical(dest))
        cm.code_table_spans.append((canonical(ct.table), canonical(ct.table) + last, dests))

    while work:
        addr, m8, x8, stack = heapq.heappop(work)
        while True:
            addr = canonical(addr)
            pc = pc_or_none(rom, addr)
            if pc is None:
                cm.stops.append(Stop(addr, "non_rom"))
                break
            if addr in cm.flags:
                if cm.flags[addr] != (m8, x8):
                    key = (addr, cm.flags[addr], (m8, x8))
                    if key not in seen_conflicts:
                        seen_conflicts.add(key)
                        cm.conflicts.append(Conflict(addr, cm.flags[addr], (m8, x8)))
                break
            size = instr_size(rom[pc], m8, x8)
            if addr in owner or any(addr + b in table_bytes for b in range(size)):
                if addr not in seen_overlaps:
                    seen_overlaps.add(addr)
                    cm.stops.append(Stop(addr, "overlap"))
                break
            if (addr & 0xFFFF) + size > 0x10000:
                cm.stops.append(Stop(addr, "bank_cross"))
                break
            if pc + size > len(rom):
                cm.stops.append(Stop(addr, "non_rom"))
                break
            instr = decode(rom, pc, addr, m8, x8)
            cm.instrs[addr] = instr
            for b in range(1, size):
                owner[addr + b] = addr
            cm.flags[addr] = (m8, x8)
            mn = instr.mnemonic
            next_addr = addr + size
            ends = mn in ENDS_PATH
            inline_count = 0

            if mn == "REP":
                if instr.operand & 0x20:
                    m8 = False
                if instr.operand & 0x10:
                    x8 = False
            elif mn == "SEP":
                if instr.operand & 0x20:
                    m8 = True
                if instr.operand & 0x10:
                    x8 = True
            elif mn == "PHP":
                stack = stack + ((m8, x8),)
            elif mn == "PLP":
                if stack:
                    m8, x8 = stack[-1]
                    stack = stack[:-1]
                else:
                    cm.stops.append(Stop(addr, "plp_unknown"))
                    break
            elif mn in ("TCS", "TXS"):
                stack = ()
            elif mn in ("JSR", "JSL", "JMP", "JML") and instr.mode in INDIRECT_MODES:
                table = tables.get(addr)
                if table is None and auto_tables and addr not in rejected:
                    table = _guess_table(rom, instr)
                    if table is not None:
                        cm.auto_tables.append(table)
                        table_bytes.update(range(table.table, table.table + 2 * table.count))
                if table is None:
                    cm.stops.append(Stop(addr, "indirect"))
                else:
                    tpc = pc_or_none(rom, table.table)
                    if table.count < 1 or tpc is None or tpc + 2 * table.count > len(rom):
                        cm.stops.append(Stop(addr, "bad_hint"))
                    else:
                        if not table.auto:
                            used.add(("jump_table", addr))
                        cm.add_table(TableUse(
                            canonical(table.table), table.count, 2, False, table.bank, "auto" if table.auto else "jump"
                        ))
                        for i in range(table.count):
                            ptr = int.from_bytes(rom[tpc + 2 * i:tpc + 2 * i + 2], "little")
                            dest = canonical((table.bank << 16) | ptr)
                            if target(dest, addr, m8, x8, stack if mn in ("JMP", "JML") else ()):
                                cm.indirect_targets.setdefault(addr, []).append(dest)
            elif mn in ("JSR", "JSL", "JMP", "JML"):
                dest = jump_target(instr)
                ok = target(dest, addr, m8, x8, stack if mn in ("JMP", "JML") else ())
                if mn in ("JSR", "JSL") and ok and dest in returns:
                    m8, x8 = returns[dest]
                    used.add(("returns", dest))
                if mn in ("JSR", "JSL") and ok:
                    inline_count = inline_args.get(dest, 0)
                    if inline_count:
                        used.add(("inline_args", dest))
            elif instr.mode in ("relative", "relative_long"):
                target(canonical(instr.operand), addr, m8, x8, stack)

            pointer = pointers.get(addr)
            if pointer is not None and size == 3 and instr.mode in ("immediate_m", "immediate_x"):
                used.add(("code_pointer", addr))
                dest = canonical((pointer.bank << 16) | instr.operand)
                cm.code_pointer_sites[addr] = dest
                target(dest, addr, pointer.m8, pointer.x8)

            data_pointer = data_pointers.get(addr)
            if data_pointer is not None and size == 3 and instr.mnemonic in POINTER_MNEMONICS and (
                instr.mode in ("immediate_m", "immediate_x") or instr.mnemonic == "PEA"
            ):
                used.add(("data_pointer", addr))
                cm.data_pointer_sites[addr] = canonical((data_pointer.bank << 16) | instr.operand)

            pair_site = pair_sites.get(addr)
            if pair_site is not None and instr.mnemonic in POINTER_MNEMONICS and instr.mode in ("immediate_m", "immediate_x") and size == (
                3 if pair_site[1] == "lo" else 2
            ):
                pair, part = pair_site
                key = canonical(pair.lo)
                pair_values[(key, part)] = (addr, instr.operand)
                lo = pair_values.get((key, "lo"))
                bank = pair_values.get((key, "bank"))
                if lo is not None and bank is not None and (key, "done") not in pair_values:
                    pair_values[(key, "done")] = True
                    used.add(("data_pointer_pairs", key))
                    dest = canonical(((bank[1] & 0x7F) << 16) | lo[1])
                    cm.data_pointer_pair_sites[lo[0]] = (dest, "lo")
                    cm.data_pointer_pair_sites[bank[0]] = (dest, "bank")

            data_half = data_half_sites.get(addr)
            if data_half is not None and size == 2 and (instr.mnemonic, instr.mode) in HALF_LOADS:
                hint, part = data_half
                key = canonical(hint.hi)
                data_half_values[(key, part)] = (addr, instr.operand)
                hi = data_half_values.get((key, "hi"))
                lo = data_half_values.get((key, "lo"))
                if hi is not None and lo is not None and (key, "done") not in data_half_values:
                    data_half_values[(key, "done")] = True
                    used.add(("data_pointer_halves", key))
                    dest = canonical(((hint.bank & 0x7F) << 16) | (hi[1] << 8) | lo[1])
                    cm.data_pointer_half_sites[hi[0]] = (dest, "hi")
                    cm.data_pointer_half_sites[lo[0]] = (dest, "lo")

            half = half_sites.get(addr)
            if half is not None and size == 2 and instr.mode == "immediate_m":
                hint, part = half
                half_values[(canonical(hint.hi), part)] = (addr, instr.operand)
                hi = half_values.get((canonical(hint.hi), "hi"))
                lo = half_values.get((canonical(hint.hi), "lo"))
                if hi is not None and lo is not None and (canonical(hint.hi), "done") not in half_values:
                    half_values[(canonical(hint.hi), "done")] = True
                    used.add(("code_pointer_halves", canonical(hint.hi)))
                    dest = canonical((hint.bank << 16) | (hi[1] << 8) | lo[1])
                    cm.code_pointer_half_sites[hi[0]] = (dest, "hi")
                    cm.code_pointer_half_sites[lo[0]] = (dest, "lo")
                    target(dest, lo[0], hint.m8, hint.x8)

            if ends:
                break
            if (addr & 0xFFFF) + size == 0x10000:
                cm.stops.append(Stop(addr, "bank_cross"))
                break
            if inline_count:
                if (next_addr & 0xFFFF) + inline_count > 0x10000:
                    cm.stops.append(Stop(addr, "bank_cross"))
                    break
                cm.inline_data[next_addr] = inline_count
                for b in range(inline_count):
                    owner.setdefault(next_addr + b, next_addr)
                next_addr += inline_count
            addr = next_addr
    cm.unused_hints = _unused_hints(hints, used, cm)
    cm.reset_path = _reset_path(rom, cm)
    cm.dropping_callees = find_dropping_callees(cm)
    cm.callee_db_exit = summarize_callee_db(cm, hints)
    cm.data_bank = track_data_bank(cm, hints)
    keep = _keep_rule_data_bank(cm, hints)
    cm.keep_data_bank = {
        a: db for a, db in keep.items() if db is not None and cm.data_bank.get(a, db) != db
    }
    cm.yield_dependent = {a for a in cm.keep_data_bank if cm.data_bank.get(a) is None}
    _apply_db_trace(cm, hints, db_trace)
    cm.direct_page = track_direct_page(cm, hints, structs)
    cm.index_regs = track_index_registers(cm, hints, structs or {})
    cm.indexed_bases = {canonical(b.at): b.symbol for b in hints.indexed_bases}
    return cm


def _apply_db_trace(cm, hints, db_trace):
    if db_trace is None:
        return
    values = db_trace.resume_values()
    callers = db_trace.callers()
    cm.db_trace_split = {a: v for a, v in values.items() if len(v) > 1}
    cm.db_trace_origins = _db_trace_origins(cm, values, callers)
    resume = {a: next(iter(v)) for a, v in values.items() if len(v) == 1}
    if not resume:
        return
    view = TracedView(resume, set(values) | set(callers), cm.callee_db_exits)
    summaries = _summaries(cm, hints, True, cm.callee_db_exits, view)
    traced, _ = _track(cm, hints, summaries, view)
    cm.traced_data_bank = {a: db for a, db in traced.items() if db != cm.data_bank.get(a)}


@dataclass
class TracedView:
    resume: dict
    allowed: set
    base: dict

    def summaries_at(self, summaries, after):
        return summaries if after in self.allowed else self.base

    def apply(self, values, after):
        return _with_resume(values, self.resume, after)


def _yield_returns(cm):
    for addr, instr in cm.instrs.items():
        if instr.mnemonic not in ("JSR", "JSL"):
            continue
        if any(YIELD_DB in cm.callee_db_exits.get(c, ()) for c in _call_targets(cm, instr)):
            after = addr + instr.size
            yield after + cm.inline_data.get(after, 0)


def _db_trace_origins(cm, values, callers):
    origins = {}
    work = []
    for after in _yield_returns(cm):
        found = ({after} if after in values else set()) | callers.get(after, set())
        if found and after in cm.instrs and cm.data_bank.get(after) is None:
            origins[after] = origins.get(after, frozenset()) | frozenset(found)
            work.append(after)
    while work:
        addr = work.pop()
        for dest, _ in successors(cm, cm.instrs[addr]):
            if dest not in cm.instrs or cm.data_bank.get(dest) is not None:
                continue
            merged = origins.get(dest, frozenset()) | origins[addr]
            if merged != origins.get(dest):
                origins[dest] = merged
                work.append(dest)
    return {a: o for a, o in origins.items() if a in cm.yield_dependent}


KEEPS = "keeps"
NEVER_RETURNS = "never_returns"
ENTRY_DB = "entry"
YIELD_DB = "yield"
SITE = "site"
DB_SET_CAP = 8
STACK_CAP = 16
MIRROR_BIT = 0x80
CONDITIONAL = {"BCC", "BCS", "BEQ", "BNE", "BMI", "BPL", "BVC", "BVS"}


def _meet_stack(a, b):
    n = min(len(a), len(b))
    if n == 0:
        return ()
    return tuple(x if x == y else None for x, y in zip(a[-n:], b[-n:]))


def _meet(old, new):
    if old is None:
        return new
    db = old[0] if old[0] == new[0] else None
    imm = old[2] if old[2] == new[2] else None
    return db, _meet_stack(old[1], new[1]), imm


class _Flow:
    def __init__(self, instrs, meet):
        self.instrs = instrs
        self.meet = meet
        self.states = {}
        self.work = []

    def join(self, addr, state):
        if addr not in self.instrs:
            return
        merged = self.meet(self.states.get(addr), state)
        if merged != self.states.get(addr):
            self.states[addr] = merged
            self.work.append(addr)


class _Pushed(NamedTuple):
    value: object
    reg: str
    size: int
    kept: bool = False


def _unwrap(item):
    return item.value if isinstance(item, _Pushed) else item


def _push(stack, items):
    return (stack + tuple(items))[-STACK_CAP:]


def _pop(stack, count):
    return stack[:-count] if count <= len(stack) else ()


def _tag(values, reg):
    return [_Pushed(v, reg, len(values)) for v in values]


RETURN_BYTE = _Pushed(None, "return", 1)
RETURN_BYTES = {"JSR": (RETURN_BYTE,) * 2, "JSL": (RETURN_BYTE,) * 3}
PUSH_UNKNOWN = {"PHB": 1, "PEI": 2, "PER": 2}
PULL_FIXED = {"PLB": 1, "PLD": 2}
PUSH_REG = {"PHD": "D", "PHX": "X", "PHY": "Y", "PHA": "A"}
FLAG_RESET = {"SEP", "REP", "XCE", "RTI"}


def _pull_size(stack, reg, decoded):
    top = stack[-1] if stack else None
    if isinstance(top, _Pushed) and top.reg == reg and top.size != decoded and top.kept:
        run = stack[-top.size:]
        if len(run) == top.size and all(isinstance(i, _Pushed) and i.reg == reg and i.size == top.size and i.kept for i in run):
            return top.size
    return decoded


def _clear_stamps(stack):
    return tuple(i._replace(kept=False) if isinstance(i, _Pushed) else i for i in stack)


def _restore_flags(stack):
    if not stack or not isinstance(stack[-1], _Pushed) or stack[-1].reg != "P":
        return _pop(_clear_stamps(stack), 1)
    m8, x8 = stack[-1].value
    rest = list(stack[:-1])
    for i, item in enumerate(rest):
        if not isinstance(item, _Pushed) or item.reg not in ("A", "X", "Y"):
            continue
        narrow = m8 if item.reg == "A" else x8
        rest[i] = item._replace(kept=(item.size == 1) == narrow)
    return tuple(rest)


def _stack_step(instr, m8, x8, stack, imm, pushed=None):
    mn = instr.mnemonic
    if mn in FLAG_RESET:
        stack = tuple(i._replace(kept=False) if isinstance(i, _Pushed) else i for i in stack)
    if pushed is not None:
        return _push(stack, _tag(pushed, PUSH_REG[mn]) if mn in PUSH_REG else pushed), None
    if mn == "PHK":
        return _push(stack, [MIRROR_BIT | (instr.addr >> 16)]), None
    if mn == "PEA":
        return _push(stack, [(instr.operand >> 8) & 0xFF, instr.operand & 0xFF]), None
    if mn == "PHP":
        return _push(stack, [_Pushed((m8, x8), "P", 1)]), None
    if mn in ("PHA", "PHX", "PHY"):
        reg = mn[2]
        wide = not (m8 if reg == "A" else x8)
        if imm is not None and imm[0] == reg and imm[2] == wide:
            value = imm[1]
            return _push(stack, _tag([value >> 8, value & 0xFF] if wide else [value], reg)), None
        return _push(stack, _tag([None] * (2 if wide else 1), reg)), None
    if mn == "PHD":
        return _push(stack, _tag([None, None], "D")), None
    if mn in PUSH_UNKNOWN:
        return _push(stack, [None] * PUSH_UNKNOWN[mn]), None
    if mn == "PLP":
        return _restore_flags(stack), None
    if mn in PULL_FIXED:
        return _pop(stack, PULL_FIXED[mn]), None
    if mn == "PLA":
        return _pop(stack, _pull_size(stack, "A", 1 if m8 else 2)), None
    if mn in ("PLX", "PLY"):
        return _pop(stack, _pull_size(stack, mn[2], 1 if x8 else 2)), None
    if mn in ("TCS", "TXS"):
        return (), None
    if mn in ("LDA", "LDX", "LDY") and instr.mode in ("immediate_m", "immediate_x"):
        return stack, (mn[2], instr.operand, instr.size == 3)
    return stack, None


def _step(instr, m8, x8, db, stack, imm):
    mn = instr.mnemonic
    pushed = [db] if mn == "PHB" else None
    if mn == "PLB":
        db = _unwrap(stack[-1]) if stack else None
    elif mn in ("MVN", "MVP"):
        db = instr.operand & 0xFF
    stack, new_imm = _stack_step(instr, m8, x8, stack, imm, pushed)
    return db, stack, new_imm


def successors(cm, instr):
    mn = instr.mnemonic
    after = instr.addr + instr.size
    after += cm.inline_data.get(after, 0)
    out = []
    if mn in ("JSR", "JSL"):
        callees = cm.indirect_targets.get(instr.addr)
        if callees is None:
            callees = [] if instr.mode in INDIRECT_MODES else [jump_target(instr)]
        return [(c, True) for c in callees] + [(after, False)]
    if mn in ("JMP", "JML"):
        if instr.mode in INDIRECT_MODES:
            return [(c, False) for c in cm.indirect_targets.get(instr.addr, [])]
        return [(jump_target(instr), False)]
    if mn in ("BRA", "BRL"):
        return [(canonical(instr.operand), False)]
    if mn in ENDS_PATH:
        return []
    if instr.mode in ("relative", "relative_long"):
        out.append((canonical(instr.operand), False))
    out.append((after, False))
    return out


def _edge_targets(cm, instr, db):
    dests = []
    pointer = cm.code_pointer_sites.get(instr.addr)
    if pointer is not None:
        dests.append(pointer)
    if instr.mode in ("absolute", "absolute_x", "absolute_y"):
        bank = (db << 16) if db is not None else (instr.addr & 0xFF0000)
        used_at = canonical(bank | instr.operand)
    elif instr.mode in ("long", "long_x"):
        used_at = canonical(instr.operand)
    else:
        return dests
    for start, end, targets in cm.code_table_spans:
        if start <= used_at < end:
            dests.extend(targets)
    return dests


STACK_BYTES = {
    "PHB": 1, "PHK": 1, "PHP": 1, "PHD": 2, "PEA": 2, "PEI": 2, "PER": 2, "PLB": -1, "PLP": -1, "PLD": -2,
}
CALL_BYTES = {"JSR": 2, "JSL": 3}


def _in_callee(stack):
    return bool(stack) and stack[-1] == RETURN_BYTE


def _stack_change(instr, m8, x8):
    mn = instr.mnemonic
    if mn in ("PHA", "PLA", "PHX", "PLX", "PHY", "PLY"):
        size = 1 if (m8 if mn[2] == "A" else x8) else 2
        return size if mn[1] == "H" else -size
    return STACK_BYTES.get(mn, 0)


def _dropped_exits(cm, entry, drops, reads):
    depths = {}
    work = [(entry, 0)]
    found = set()
    while work:
        addr, depth = work.pop()
        if addr in depths or addr not in cm.instrs or addr in cm.reset_path:
            continue
        depths[addr] = depth
        instr = cm.instrs[addr]
        if instr.mnemonic in ("RTS", "RTL"):
            found.add(depth)
            continue
        if instr.mnemonic in ("TCS", "TXS"):
            continue
        if instr.mnemonic in CALL_BYTES:
            for callee in _call_targets(cm, instr):
                reads.setdefault(callee, set()).add(entry)
                found.update(depth + CALL_BYTES[instr.mnemonic] + d for d in drops.get(callee, ()))
        after = depth + _stack_change(instr, *cm.flags[addr])
        work.extend((dest, after) for dest, is_call in successors(cm, instr) if not is_call)
    return {depth for depth in found if depth < 0}


def find_dropping_callees(cm):
    callees = {c for i in cm.instrs.values() if i.mnemonic in CALL_BYTES for c in _call_targets(cm, i) if c in cm.instrs}
    drops = {}
    readers = {}
    pending = set(callees)
    while pending:
        callee = min(pending)
        pending.discard(callee)
        found = _dropped_exits(cm, callee, drops, readers) | drops.get(callee, set())
        found = {max(depth, -STACK_CAP) for depth in found}
        if found != drops.get(callee, set()):
            drops[callee] = found
            pending |= readers.get(callee, set()) & callees
    return set(drops)


def _call_targets(cm, instr):
    callees = cm.indirect_targets.get(instr.addr)
    if callees is None:
        callees = [] if instr.mode in INDIRECT_MODES else [jump_target(instr)]
    return callees


def _merge_mirrors(values):
    ints = {v for v in values if isinstance(v, int)}
    drop = {v for v in ints if v < 0x40 and (v | MIRROR_BIT) in ints}
    return values - drop


def _is_site(value):
    return isinstance(value, tuple)


def _apply_summary(summaries, callees, dbs):
    if not callees:
        return {None}
    out = set()
    for callee in callees:
        for value in summaries.get(callee, ()):
            if value == ENTRY_DB:
                out |= dbs
            elif _is_site(value) and value[1] == ENTRY_DB:
                out |= {(SITE, d) for d in dbs}
            else:
                out.add(value)
    return _merge_mirrors(out)


def _split_sites(values):
    sites = {v[1] for v in values if _is_site(v)}
    return sites, {v for v in values if not _is_site(v)}


def _one_db(values):
    return next(iter(values)) if len(values) == 1 else None


def _classify(exits):
    exits = _merge_mirrors(_split_sites(exits)[1])
    if not exits:
        return NEVER_RETURNS
    if exits == {ENTRY_DB}:
        return KEEPS
    if len(exits) == 1:
        return next(iter(exits))
    return None


def _wrap(db):
    return db if isinstance(db, frozenset) else frozenset({db})


def _meet_sets(old, new):
    if old is None:
        return new
    dbs = old[0] | new[0]
    if len(dbs) > DB_SET_CAP:
        dbs = frozenset({None})
    imm = old[2] if old[2] == new[2] else None
    return dbs, _meet_stack(old[1], new[1]), imm


def _with_resume(values, resume, after):
    if YIELD_DB not in values or after not in resume:
        return values
    return _merge_mirrors((values - {YIELD_DB}) | {resume[after]})


def _routine_exit(cm, entry, forced, summaries, callee_set, reads=None, yields=True, view=None):
    flow = _Flow(cm.instrs, _meet_sets)
    states, work, join = flow.states, flow.work, flow.join
    exits = set()

    join(entry, (frozenset({ENTRY_DB}), (), None))
    while work:
        addr = work.pop()
        instr = cm.instrs[addr]
        dbs, stack, imm = states[addr]
        if addr in forced:
            dbs = frozenset({forced[addr]})
        mn = instr.mnemonic
        if mn in ("RTS", "RTL"):
            if not _in_callee(stack):
                exits |= dbs
            continue
        if mn in ("TCS", "TXS"):
            if yields:
                exits |= {(SITE, d) for d in dbs}
                exits.add(YIELD_DB)
            else:
                exits |= dbs
            continue
        if mn == "PLB" and not stack:
            continue
        m8, x8 = cm.flags[addr]
        out_db, out_stack, out_imm = _step(instr, m8, x8, dbs, stack, imm)
        out_db = _wrap(out_db)
        after = instr.addr + instr.size
        after += cm.inline_data.get(after, 0)
        if mn in ("JSR", "JSL"):
            callees = _call_targets(cm, instr)
            if reads is not None:
                reads.update(callees)
            use = summaries if view is None else view.summaries_at(summaries, after)
            sites, values = _split_sites(_apply_summary(use, callees, dbs))
            if view is not None:
                values = view.apply(values, after)
            exits |= {(SITE, d) for d in sites}
            for callee in cm.dropping_callees.intersection(callees):
                join(callee, (dbs, _push(stack, RETURN_BYTES[mn]), None))
            if values:
                join(after, (frozenset(values), stack, None))
        elif mn in ("JMP", "JML"):
            if instr.mode in INDIRECT_MODES:
                targets = cm.indirect_targets.get(instr.addr, [])
            else:
                targets = [jump_target(instr)]
            for dest in targets:
                if dest in cm.reset_path:
                    continue
                if dest in callee_set and _in_callee(stack):
                    if dest in cm.dropping_callees:
                        join(dest, (out_db, out_stack, out_imm))
                elif dest in callee_set:
                    if reads is not None:
                        reads.add(dest)
                    exits |= _apply_summary(summaries, [dest], dbs)
                else:
                    join(dest, (out_db, out_stack, out_imm))
        else:
            for dest, _ in successors(cm, instr):
                join(dest, (out_db, out_stack, out_imm))
    return exits


def summarize_callee_db(cm, hints):
    summaries = _summaries(cm, hints, True)
    cm.callee_db_exits = summaries
    return {c: _classify(v) for c, v in summaries.items()}


def _yields(exits):
    return YIELD_DB in exits or any(_is_site(v) for v in exits)


def _summaries(cm, hints, yields, start=None, view=None):
    forced = {canonical(a): b for a, b in hints.data_banks.items()}
    callee_set = set()
    for addr, instr in cm.instrs.items():
        if instr.mnemonic in ("JSR", "JSL"):
            callee_set.update(c for c in _call_targets(cm, instr) if c in cm.instrs)
    summaries = {c: set() for c in callee_set}
    pending = set(callee_set)
    if start is not None:
        pending = {c for c in callee_set if _yields(start.get(c, ()))}
        summaries.update({c: set(start[c]) for c in callee_set - pending if c in start})
    readers = {}
    while pending:
        callee = min(pending)
        pending.discard(callee)
        reads = set()
        new = summaries[callee] | _routine_exit(cm, callee, forced, summaries, callee_set, reads, yields, view)
        for read in reads:
            readers.setdefault(read, set()).add(callee)
        if new != summaries[callee]:
            summaries[callee] = new
            pending |= readers.get(callee, set())
    return summaries


def track_data_bank(cm, hints):
    result, cm.yield_db = _track(cm, hints, cm.callee_db_exits)
    return result


def _keep_rule_data_bank(cm, hints):
    return _track(cm, hints, _summaries(cm, hints, False, cm.callee_db_exits))[0]


def _track(cm, hints, summaries, view=None):
    forced = {canonical(a): b for a, b in hints.data_banks.items()}
    flow = _Flow(cm.instrs, _meet)
    states, work, join = flow.states, flow.work, flow.join
    site_values = set()
    yield_returns = set()
    yield_db = [YIELD_DB]

    def resolve(values):
        out = {yield_db[0] if v == YIELD_DB else v for v in values}
        out.discard(YIELD_DB)
        return _merge_mirrors(out)

    def add_sites(sites):
        sites = {v for v in sites if v != YIELD_DB}
        if sites <= site_values:
            return
        site_values.update(sites)
        new = _one_db(_merge_mirrors(set(site_values)))
        if new != yield_db[0]:
            yield_db[0] = new
            for dest, stack in yield_returns:
                join(dest, (new, stack, None))

    for addr in cm.seeds:
        join(addr, (None, (), None))
    while work:
        addr = work.pop()
        instr = cm.instrs[addr]
        db, stack, imm = states[addr]
        if addr in forced:
            db = forced[addr]
        m8, x8 = cm.flags[addr]
        out_db, out_stack, out_imm = _step(instr, m8, x8, db, stack, imm)
        for dest in _edge_targets(cm, instr, db):
            join(dest, (db, (), None))
        for dest, is_call in successors(cm, instr):
            if is_call:
                join(dest, (db, (), None))
            elif instr.mnemonic in ("JSR", "JSL"):
                use = summaries if view is None else view.summaries_at(summaries, dest)
                sites, values = _split_sites(_apply_summary(use, _call_targets(cm, instr), {db}))
                add_sites(sites)
                if YIELD_DB in values and view is not None and dest in view.resume:
                    join(dest, (_one_db(view.apply(values, dest)), stack, None))
                elif YIELD_DB in values:
                    yield_returns.add((dest, stack))
                    resolved = resolve(values)
                    if resolved:
                        join(dest, (_one_db(resolved), stack, None))
                else:
                    join(dest, (_one_db(values) if values else db, stack, None))
            else:
                join(dest, (out_db, out_stack, out_imm))
    result = {}
    for addr in cm.instrs:
        state = states.get(addr)
        db = forced.get(addr, state[0] if state else None)
        result[addr] = db
    return result, None if yield_db[0] == YIELD_DB else yield_db[0]


ENTRY_D = ("entry_d",)
ENTRY_X = ("entry_x",)
ENTRY_Y = ("entry_y",)


def _forced_direct_pages(hints):
    return {canonical(d.at): d.value if d.struct is None else d.struct for d in hints.direct_pages}


def _d_bytes(d):
    if isinstance(d, int):
        return [d >> 8, d & 0xFF]
    if d is None:
        return [None, None]
    return [("d", d, "hi"), ("d", d, "lo")]


def _d_pull(stack):
    if len(stack) < 2:
        return None
    hi, lo = _unwrap(stack[-2]), _unwrap(stack[-1])
    if isinstance(hi, int) and isinstance(lo, int):
        return (hi << 8) | lo
    if isinstance(hi, tuple) and isinstance(lo, tuple) and hi[2] == "hi" and lo[2] == "lo" and hi[1] == lo[1]:
        return hi[1]
    return None


def _step_d(instr, m8, x8, d, stack, imm):
    mn = instr.mnemonic
    pushed = _d_bytes(d) if mn == "PHD" else None
    if mn == "PLD":
        d = _d_pull(stack)
    elif mn == "TCD":
        d = imm[1] if imm is not None and imm[0] == "A" and imm[2] else None
    stack, new_imm = _stack_step(instr, m8, x8, stack, imm, pushed)
    return d, stack, new_imm


def _meet_value(structs, a, b):
    if a == b:
        return a
    if isinstance(a, str) and isinstance(b, str):
        return common_struct(structs, a, b)
    if isinstance(a, str) and isinstance(b, int) and not isinstance(b, bool):
        a, b = b, a
    if isinstance(a, int) and not isinstance(a, bool) and isinstance(b, str):
        slot = slot_struct(structs, a)
        return common_struct(structs, b, slot) if slot is not None else None
    return None


def _regs_meet(structs):
    def meet(old, new):
        if old is None:
            return new
        regs = tuple(_meet_value(structs, a, b) for a, b in zip(old[0], new[0]))
        imm = old[2] if old[2] == new[2] else None
        return regs, _meet_stack(old[1], new[1]), imm

    return meet


class _DirectPageTracker:
    tracked = 1

    def __init__(self, hints, structs=None):
        self.meet = _regs_meet(structs or {})
        self.forced = _forced_direct_pages(hints)
        self.entry = (ENTRY_D,)
        self.unknown = (None,)

    def enter(self, cm, addr, regs, forced=True):
        if forced and addr in self.forced:
            return (self.forced[addr],)
        return regs

    def step(self, cm, instr, m8, x8, regs, stack, imm):
        d, stack, imm = _step_d(instr, m8, x8, regs[0], stack, imm)
        return (d,), stack, imm

    def call_entry(self, regs):
        return regs

    def after_call(self, regs, keeps):
        return (regs[0] if keeps[0] else None,)

    def after_return(self, regs, callees):
        return regs

    def learn(self, cm, summaries):
        return None

    def result(self, regs):
        return regs[0]


INDEX_FLAG_WRITERS = {"PLP", "XCE", "RTI", "MVN", "MVP"}
X_WRITERS = {"INX", "DEX", "TSX"}
Y_WRITERS = {"INY", "DEY"}


def _index_bytes(value):
    return [("ix", value, "hi"), ("ix", value, "lo")]


def _index_pull(stack, structs):
    if len(stack) < 2:
        return None
    hi, lo = _unwrap(stack[-2]), _unwrap(stack[-1])
    if isinstance(hi, int) and isinstance(lo, int):
        return slot_struct(structs, (hi << 8) | lo)
    if isinstance(hi, tuple) and isinstance(lo, tuple) and hi[0] == lo[0] == "ix" and hi[2] == "hi" and lo[2] == "lo" and hi[1] == lo[1]:
        return hi[1]
    return None


class _IndexTracker:
    tracked = 2

    def __init__(self, hints, structs):
        self.structs = structs
        self.meet = _regs_meet(structs)
        self.forced = {}
        for i in hints.index_registers:
            self.forced.setdefault(canonical(i.at), {})[i.reg] = i.struct
        self.entry = (ENTRY_X, ENTRY_Y, None, None)
        self.returned = {}
        self.unknown = (None, None, None, None)

    def enter(self, cm, addr, regs, forced=True):
        x, y, a, wide = regs
        if cm.flags[addr][1] and not wide:
            x = y = None
        forced = self.forced.get(addr) if forced else None
        if forced:
            x = forced.get("x", x)
            y = forced.get("y", y)
        return x, y, a, wide

    def _accumulator(self, instr, m8, x8, x, y, a, d):
        mn = instr.mnemonic
        wide_imm = instr.mode == "immediate_m" and instr.size == 3
        if mn == "TDC":
            found = d if isinstance(d, str) and d in self.structs else None
            if isinstance(d, int):
                found = slot_struct(self.structs, d)
            return (found, False) if found else None
        if mn in ("TXA", "TYA") and not m8 and not x8:
            source = x if mn == "TXA" else y
            return (source, False) if isinstance(source, str) else None
        if mn == "LDA" and wide_imm:
            found = slot_struct(self.structs, instr.operand)
            return (found, False) if found else None
        if mn == "CLC" and a is not None:
            return a[0], True
        if mn == "ADC" and wide_imm and a is not None and a[1]:
            struct = self.structs.get(a[0])
            if struct is not None and instr.operand in struct.strides():
                return a[0], False
        return None

    def _loaded(self, cm, instr, x8):
        if instr.mode == "immediate_x" and instr.size == 3:
            return slot_struct(self.structs, instr.operand)
        if instr.mode != "direct" or x8:
            return None
        d = cm.direct_page.get(instr.addr)
        struct = self.structs.get(d if isinstance(d, str) else slot_struct(self.structs, d))
        return struct.held_at(instr.operand) if struct is not None else None

    def step(self, cm, instr, m8, x8, regs, stack, imm):
        x, y, a, wide = regs
        mn = instr.mnemonic
        pushed = None
        if mn in ("PHX", "PHY") and not x8:
            value = x if mn == "PHX" else y
            if value is not None:
                pushed = _index_bytes(value)
        new_a = self._accumulator(instr, m8, x8, x, y, a, cm.direct_page.get(instr.addr))
        if mn in ("PLX", "PLY"):
            size = _pull_size(stack, mn[2], 1 if x8 else 2)
            pulled = None if size == 1 else _index_pull(stack, self.structs)
            if size == 2 and x8:
                wide = True
            if mn == "PLX":
                x = pulled
            else:
                y = pulled
        elif mn == "LDX":
            x = self._loaded(cm, instr, x8)
        elif mn == "LDY":
            y = self._loaded(cm, instr, x8)
        elif mn == "TAX":
            x = a[0] if a is not None else None
        elif mn == "TAY":
            y = a[0] if a is not None else None
        elif mn == "TXY":
            y = x
        elif mn == "TYX":
            x = y
        elif mn in X_WRITERS:
            x = None
        elif mn in Y_WRITERS:
            y = None
        elif mn in INDEX_FLAG_WRITERS or (mn in ("SEP", "REP") and instr.operand & 0x10):
            x = y = None
        if mn in INDEX_FLAG_WRITERS or mn in ("SEP", "REP"):
            wide = None
        if x8 and not wide:
            x = y = None
        stack, imm = _stack_step(instr, m8, x8, stack, imm, pushed)
        return (x, y, new_a, wide), stack, imm

    def call_entry(self, regs):
        return regs[0], regs[1], None, None

    def after_call(self, regs, keeps):
        return regs[0] if keeps[0] else None, regs[1] if keeps[1] else None, None, None

    def learn(self, cm, summaries):
        _find_returns(cm, self, summaries)

    def after_return(self, regs, callees):
        found = [self.returned.get(c, (None, None)) for c in callees] or [(None, None)]
        joined = found[0]
        for other in found[1:]:
            joined = tuple(_meet_value(self.structs, a, b) for a, b in zip(joined, other))
        return tuple(a if a is not None else b for a, b in zip(regs, joined)) + regs[2:]

    def result(self, regs):
        found = {r: v for r, v in (("x", regs[0]), ("y", regs[1])) if isinstance(v, str)}
        return found or None


def _keeps(summaries, callees, width):
    if not callees:
        return (False,) * width
    return tuple(all(summaries.get(c, (False,) * width)[i] for c in callees) for i in range(width))


def _routine_keeps(cm, tracker, entry, summaries, callee_set, reads):
    width = tracker.tracked
    flow = _Flow(cm.instrs, tracker.meet)
    states, work, join = flow.states, flow.work, flow.join
    keeps = (True,) * width

    join(entry, (tracker.entry, (), None))
    while work and any(keeps):
        addr = work.pop()
        instr = cm.instrs[addr]
        regs, stack, imm = states[addr]
        regs = tracker.enter(cm, addr, regs, forced=False)
        mn = instr.mnemonic
        if mn in ("RTS", "RTL"):
            if _in_callee(stack):
                continue
            keeps = tuple(k and regs[i] == tracker.entry[i] for i, k in enumerate(keeps))
            continue
        if mn in ("TCS", "TXS"):
            keeps = (False,) * width
            continue
        m8, x8 = cm.flags[addr]
        out_regs, out_stack, out_imm = tracker.step(cm, instr, m8, x8, regs, stack, imm)
        if mn in ("JSR", "JSL"):
            callees = _call_targets(cm, instr)
            reads.update(callees)
            for callee in cm.dropping_callees.intersection(callees):
                join(callee, (tracker.call_entry(regs), _push(_clear_stamps(stack), RETURN_BYTES[mn]), None))
            after = instr.addr + instr.size
            after += cm.inline_data.get(after, 0)
            join(after, (tracker.after_call(regs, _keeps(summaries, callees, width)), _clear_stamps(stack), None))
        elif mn in ("JMP", "JML"):
            if instr.mode in INDIRECT_MODES:
                targets = cm.indirect_targets.get(instr.addr, [])
            else:
                targets = [jump_target(instr)]
            for dest in targets:
                if dest in cm.reset_path:
                    continue
                if dest in callee_set and _in_callee(stack):
                    if dest in cm.dropping_callees:
                        join(dest, (out_regs, out_stack, out_imm))
                elif dest in callee_set:
                    reads.add(dest)
                    kept = summaries.get(dest, (False,) * width)
                    keeps = tuple(k and kept[i] and regs[i] == tracker.entry[i] for i, k in enumerate(keeps))
                else:
                    join(dest, (out_regs, out_stack, out_imm))
        else:
            for dest, _ in successors(cm, instr):
                join(dest, (out_regs, out_stack, out_imm))
    return keeps


def _routine_returns(cm, tracker, entry, summaries, callee_set, reads):
    flow = _Flow(cm.instrs, tracker.meet)
    states, work, join = flow.states, flow.work, flow.join
    exits = {}

    join(entry, (tracker.entry, (), None))
    while work:
        addr = work.pop()
        instr = cm.instrs[addr]
        regs, stack, imm = states[addr]
        regs = tracker.enter(cm, addr, regs)
        mn = instr.mnemonic
        if mn in ("RTS", "RTL"):
            if not _in_callee(stack):
                exits[addr] = regs[:2]
            continue
        if mn in ("TCS", "TXS"):
            exits[addr] = (None, None)
            continue
        m8, x8 = cm.flags[addr]
        out_regs, out_stack, out_imm = tracker.step(cm, instr, m8, x8, regs, stack, imm)
        if mn in ("JSR", "JSL"):
            callees = _call_targets(cm, instr)
            reads.update(callees)
            for callee in cm.dropping_callees.intersection(callees):
                join(callee, (tracker.call_entry(regs), _push(_clear_stamps(stack), RETURN_BYTES[mn]), None))
            after = instr.addr + instr.size
            after += cm.inline_data.get(after, 0)
            kept = tracker.after_call(regs, _keeps(summaries, callees, tracker.tracked))
            join(after, (tracker.after_return(kept, callees), _clear_stamps(stack), None))
        elif mn in ("JMP", "JML"):
            if instr.mode in INDIRECT_MODES:
                targets = cm.indirect_targets.get(instr.addr, [])
            else:
                targets = [jump_target(instr)]
            if not targets:
                exits[addr] = (None, None)
            for dest in targets:
                if dest in cm.reset_path:
                    continue
                if dest in callee_set and _in_callee(stack):
                    if dest in cm.dropping_callees:
                        join(dest, (out_regs, out_stack, out_imm))
                elif dest in callee_set:
                    reads.add(dest)
                    kept = tracker.after_call(regs, _keeps(summaries, [dest], tracker.tracked))
                    exits[addr, dest] = tracker.after_return(kept, [dest])[:2]
                else:
                    join(dest, (out_regs, out_stack, out_imm))
        else:
            for dest, _ in successors(cm, instr):
                join(dest, (out_regs, out_stack, out_imm))
    values = list(exits.values()) or [(None, None)]
    joined = values[0]
    for other in values[1:]:
        joined = tuple(_meet_value(tracker.structs, a, b) for a, b in zip(joined, other))
    return tuple(v if isinstance(v, str) else None for v in joined)


def _find_returns(cm, tracker, summaries):
    callee_set = set(summaries)
    pending = {c for c in callee_set if not all(summaries[c])}
    readers = {}
    while pending:
        callee = min(pending)
        pending.discard(callee)
        reads = set()
        found = _routine_returns(cm, tracker, callee, summaries, callee_set, reads)
        for read in reads:
            readers.setdefault(read, set()).add(callee)
        if found != tracker.returned.get(callee, (None, None)):
            tracker.returned[callee] = found
            pending |= readers.get(callee, set())


def _summarize_regs(cm, tracker):
    width = tracker.tracked
    callee_set = set()
    for instr in cm.instrs.values():
        if instr.mnemonic in ("JSR", "JSL"):
            callee_set.update(c for c in _call_targets(cm, instr) if c in cm.instrs)
    summaries = {c: (True,) * width for c in callee_set}
    readers = {}
    pending = set(callee_set)
    while pending:
        callee = min(pending)
        pending.discard(callee)
        if not any(summaries[callee]):
            continue
        reads = set()
        keeps = _routine_keeps(cm, tracker, callee, summaries, callee_set, reads)
        for read in reads:
            readers.setdefault(read, set()).add(callee)
        keeps = tuple(a and b for a, b in zip(summaries[callee], keeps))
        if keeps != summaries[callee]:
            summaries[callee] = keeps
            pending |= readers.get(callee, set())
    return summaries


def _track_regs(cm, tracker):
    summaries = _summarize_regs(cm, tracker)
    tracker.learn(cm, summaries)
    width = tracker.tracked
    flow = _Flow(cm.instrs, tracker.meet)
    states, work, join = flow.states, flow.work, flow.join

    for addr in cm.seeds:
        join(addr, (tracker.unknown, (), None))
    while work:
        addr = work.pop()
        instr = cm.instrs[addr]
        regs, stack, imm = states[addr]
        regs = tracker.enter(cm, addr, regs)
        m8, x8 = cm.flags[addr]
        out_regs, out_stack, out_imm = tracker.step(cm, instr, m8, x8, regs, stack, imm)
        for dest in _edge_targets(cm, instr, cm.data_bank.get(addr)):
            join(dest, (tracker.unknown, (), None))
        for dest, is_call in successors(cm, instr):
            if is_call:
                join(dest, (tracker.call_entry(regs), (), None))
            elif instr.mnemonic in ("JSR", "JSL"):
                callees = _call_targets(cm, instr)
                kept = tracker.after_call(regs, _keeps(summaries, callees, width))
                join(dest, (tracker.after_return(kept, callees), _clear_stamps(stack), None))
            else:
                join(dest, (out_regs, out_stack, out_imm))
    result = {}
    for addr in cm.instrs:
        state = states.get(addr)
        regs = tracker.enter(cm, addr, state[0] if state else tracker.unknown)
        value = tracker.result(regs)
        if value is not None:
            result[addr] = value
    return result


def track_direct_page(cm, hints, structs=None):
    return _track_regs(cm, _DirectPageTracker(hints, structs))


def track_index_registers(cm, hints, structs):
    return _track_regs(cm, _IndexTracker(hints, structs))


def _unused_hints(hints, used, cm):
    declared = {("jump_table", canonical(t.at)) for t in hints.jump_tables}
    declared |= {("code_pointer", canonical(p.at)) for p in hints.code_pointers}
    declared |= {("code_table", canonical(t.table)) for t in hints.code_tables}
    declared |= {("code_pointer_halves", canonical(h.hi)) for h in hints.code_pointer_halves}
    declared |= {("data_table", canonical(t.table)) for t in hints.data_tables}
    declared |= {("long_data_table", canonical(t.table)) for t in hints.long_data_tables}
    declared |= {("record_pointers", canonical(r.start)) for r in hints.record_pointers}
    declared |= {("data_pointer", canonical(p.at)) for p in hints.data_pointers}
    declared |= {("data_pointer_pairs", canonical(p.lo)) for p in hints.data_pointer_pairs}
    declared |= {("data_pointer_halves", canonical(h.hi)) for h in hints.data_pointer_halves}
    declared |= {("returns", canonical(a)) for a in hints.returns}
    declared |= {("inline_args", canonical(a)) for a in hints.inline_args}
    for d in hints.direct_pages:
        addr = canonical(d.at)
        declared.add(("direct_page", addr))
        if addr in cm.instrs:
            used.add(("direct_page", addr))
    for i in hints.index_registers:
        addr = canonical(i.at)
        declared.add(("index_register", addr))
        if addr in cm.instrs:
            used.add(("index_register", addr))
    for b in hints.indexed_bases:
        addr = canonical(b.at)
        declared.add(("indexed_base", addr))
        if addr in cm.instrs:
            used.add(("indexed_base", addr))
    called = {jump_target(i) for i in cm.instrs.values() if i.mnemonic in ("JSR", "JSL") and i.mode not in INDIRECT_MODES}
    for a in hints.not_routines:
        declared.add(("not_routine", canonical(a)))
        if canonical(a) in called:
            used.add(("not_routine", canonical(a)))
    for a in hints.data_banks:
        addr = canonical(a)
        declared.add(("data_bank", addr))
        if addr in cm.instrs:
            used.add(("data_bank", addr))
    for entry in hints.entries:
        addr = canonical(entry.addr)
        declared.add(("entry", addr))
        if addr in cm.instrs:
            used.add(("entry", addr))
    return sorted((kind, fmt_addr(addr)) for kind, addr in declared - used)


VECTORS = (
    ("NMI", 0xFFEA),
    ("IRQ", 0xFFEE),
    ("RESET", 0xFFFC),
    ("COP", 0xFFE4),
    ("BRK", 0xFFE6),
)


RESET_VECTOR = 0xFFFC


def _reset_path(rom, cm):
    pc = snes_to_pc(RESET_VECTOR)
    if pc + 2 > len(rom):
        return set()
    start = int.from_bytes(rom[pc:pc + 2], "little")
    seen = set()
    work = [start]
    while work:
        addr = work.pop()
        if addr in seen or addr not in cm.instrs:
            continue
        seen.add(addr)
        instr = cm.instrs[addr]
        if instr.mnemonic in ("TCS", "TXS"):
            continue
        work.extend(dest for dest, is_call in successors(cm, instr) if not is_call)
    return seen


def vector_entries(rom):
    entries = []
    skipped = []
    for name, at in VECTORS:
        pc = snes_to_pc(at)
        ptr = int.from_bytes(rom[pc:pc + 2], "little")
        if ptr < 0x8000:
            skipped.append((name, ptr))
        else:
            entries.append(Entry(ptr, True, True))
    return entries, skipped


def project_bank_facts(rom, root):
    facts = load_bank_facts(os.path.join(root, "config", "db_facts.yaml"))
    return facts.banks if facts is not None and facts.sha1 == hashlib.sha1(rom).hexdigest() else None


def project_db_trace(rom, root):
    db_trace = load_db_trace(os.path.join(root, "config", "db_trace.yaml"))
    return db_trace if db_trace.sha1 == hashlib.sha1(rom).hexdigest() else None


def trace_project(rom, root):
    hints = load_project_hints(root)
    entries, _ = vector_entries(rom)
    return trace(rom, entries, hints, db_trace=project_db_trace(rom, root), structs=load_project_structs(root), bank_facts=project_bank_facts(rom, root))


def summarize(cm):
    reasons = {}
    for stop in cm.stops:
        reasons[stop.reason] = reasons.get(stop.reason, 0) + 1
    placed = cm.placed_instrs()
    return {
        "instructions": len(placed),
        "code_bytes": sum(i.size for i in placed.values()),
        "labels": len(cm.labels),
        "stops": reasons,
        "conflicts": len(cm.conflicts),
    }


def main():
    import os

    from tools.rom import load_rom, rom_path

    rom = load_rom(rom_path())
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    _, skipped = vector_entries(rom)
    for name, ptr in skipped:
        print(f"skipped {name} vector: ${ptr:04X} is below $8000")
    summary = summarize(trace_project(rom, root))
    print(f"instructions: {summary['instructions']}")
    print(f"code bytes: {summary['code_bytes']}")
    print(f"labels: {summary['labels']}")
    for reason in sorted(summary["stops"]):
        print(f"stops {reason}: {summary['stops'][reason]}")
    print(f"conflicts: {summary['conflicts']}")


if __name__ == "__main__":
    main()
