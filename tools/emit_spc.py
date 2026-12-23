from tools.extract_assets import payload_parts
from tools.rom import pc_to_snes, snes_to_pc
from tools.spc_trace import (
    UPLOAD_BANK_BIAS,
    read_upload_table,
    resolve_layouts,
    spc_lines,
    spc_trace,
    walk_upload,
)

BIAS_DEFINE = f"!SPC_UPLOAD_BANK_BIAS = ${UPLOAD_BANK_BIAS:02X}"
BIAS_NAME = "!SPC_UPLOAD_BANK_BIAS"
TABLE_SYMBOL = "spc_upload_table"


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


def plan_uploads(rom, spc_blocks, assets, placed, symbols, written, spc_at):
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
            written.upload_chains.append((snes_to_pc(headers[0]), snes_to_pc(chain.end_header) + 4, f"spc_upload_{entry.index:02x}"))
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
            written.spc_typed_blocks.update(b.name for _, b in chain.headers)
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


def bias_overrides(placed, data_plan, table):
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


def _table_address(symbols):
    return next((a for a, n in symbols.rom.items() if n == TABLE_SYMBOL), None)


def check_payload_alignment(assets, spc_blocks, rom=None, table=None):
    plans = resolve_layouts(rom, list(spc_blocks), table) if rom is not None and any(b.layout for b in spc_blocks) else {}
    for block in spc_blocks:
        if block.kind == "driver":
            continue
        lo = snes_to_pc(block.start)
        hi = lo + block.length
        if block.layout and block.name in plans:
            parts = {(snes_to_pc(p.rom), snes_to_pc(p.rom) + p.length) for p in plans[block.name].pieces if p.asset is not None}
        elif block.layout:
            first = lo - block.aram
            parts = {(first + i.at, first + i.end) for i in block.layout if i.kind in ("brr", "split")}
        else:
            parts = {(snes_to_pc(s), snes_to_pc(s) + n) for s, n in payload_parts(block)}
        for asset in assets:
            a_lo = snes_to_pc(asset.start)
            a_hi = a_lo + asset.length
            if a_lo >= hi or lo >= a_hi:
                continue
            if block.layout and block.name not in plans:
                fits = any(p_lo <= a_lo and a_hi <= p_hi for p_lo, p_hi in parts)
            else:
                fits = (a_lo, a_hi) in parts
            if not fits:
                raise ValueError(f"asset {asset.name}: does not line up with upload block {block.name}")


def plan_spc(rom, spc_blocks, assets, names, data_names, written, spc_at):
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


def _ref_expression(ref):
    block = ref.block
    base = f"spc_block_{block.name}"
    text = f"${block.aram:04X}+{ref.label}"
    if ref.offset:
        text += f"+${ref.offset:02X}"
    text += f"-{base}"
    if ref.rom >> 16 != block.rom >> 16:
        text += f"-$8000*(({ref.label}>>16)-({base}>>16))"
    return text


def _words(refs, written):
    out = []
    for ref in refs:
        if ref is None:
            out.append(("$0000", "$00,$00"))
            continue
        written.spc_pointer_words += 1
        expr = _ref_expression(ref)
        out.append((expr, f"({expr})>>8&$FF,({expr})&$FF"))
    return out


def _chunks(items, size):
    return [items[i:i + size] for i in range(0, len(items), size)]


def _track_lines(rom, block, piece, plan, written):
    pc = snes_to_pc(piece.rom)
    end = piece.aram + piece.length
    lines = []
    plain = []
    at = piece.aram
    while at < end:
        words = []
        while at in plan.refs and len(words) < 4:
            words += _words(plan.refs[at], written)
            at += 2
        if words:
            lines += [f"db {','.join(group)}" for group in _chunks(plain, 16)]
            plain = []
            lines.append("db " + ",".join(w[1] for w in words))
        else:
            plain.append(f"${rom[pc + at - piece.aram]:02X}")
            at += 1
    return lines + [f"db {','.join(group)}" for group in _chunks(plain, 16)]


def _item_lines(rom, block, item, plan, written):
    if item.kind == "pointers":
        words = _words(plan.refs[item.at], written)
        if item.order == "be":
            return ["db " + ",".join(w[1] for w in group) for group in _chunks(words, 4)]
        return ["dw " + ",".join(w[0] for w in group) for group in _chunks(words, 8)]
    if item.kind == "directory":
        words = _words(plan.refs[item.at], written)
        return ["dw " + ", ".join(w[0] for w in group) for group in _chunks(words, 2)]
    pc = snes_to_pc(block.rom) + item.at - block.aram
    return [
        "db " + ",".join(f"${b:02X}" for b in rom[pc + i * item.stride:pc + (i + 1) * item.stride])
        for i in range(item.count)
    ]


def plan_layouts(rom, spc_blocks, symbols, names, data_names, written, spc_at):
    for block in spc_blocks:
        if block.layout and block.name not in written.spc_typed_blocks:
            raise ValueError(f"layout block {block.name} is not in a typed upload chain")
    typed = [b for b in spc_blocks if b.layout]
    if not typed:
        return
    table = _table_address(symbols)
    plans = resolve_layouts(rom, list(spc_blocks), table)
    taken = set(names.values()) | set(data_names.values()) | set(symbols.rom.values())
    seen = set()
    for block in typed:
        plan = plans[block.name]
        items = {item.at: item for item in block.layout}
        for piece in plan.pieces:
            if piece.label in taken or piece.label in seen:
                raise ValueError(f"layout label {piece.label} collides with another label")
            seen.add(piece.label)
            if piece.asset is not None:
                _point(spc_at, piece.rom, [f"{piece.label}:"])
                continue
            end = piece.rom + piece.length
            if pc_to_snes(snes_to_pc(piece.rom) + piece.length - 1) >> 16 != piece.rom >> 16:
                raise ValueError(f"layout item at ${piece.aram:04X} in block {block.name} crosses a bank boundary")
            item = items[piece.item]
            if item.kind in ("tracks", "sequences"):
                body = _track_lines(rom, block, piece, plan, written)
            else:
                body = _item_lines(rom, block, item, plan, written)
            lines = [f"{piece.label}:"] + body
            _point(spc_at, piece.rom, lines, end)
