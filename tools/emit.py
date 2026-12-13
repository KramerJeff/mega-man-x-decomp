import os

from tools.rom import canonical, snes_to_pc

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


ABSOLUTE_JUMPS = (0x20, 0x4C)
LONG_JUMPS = (0x22, 0x5C)


def jump_target(instr):
    if instr.opcode in ABSOLUTE_JUMPS:
        return (instr.addr & 0xFF0000) | instr.operand, 0
    if instr.opcode in LONG_JUMPS:
        return canonical(instr.operand), instr.operand & 0x800000
    return None


def format_instr(instr, names=None):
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
        return f"{mn}.w #${op:04X}"
    if mode == "block_move":
        return f"{mn} ${op & 0xFF:02X},${op >> 8:02X}"
    if mode in ("relative", "relative_long"):
        if names and op in names:
            return f"{mn} {names[op]}"
        width = 0xFF if mode == "relative" else 0xFFFF
        raw = (op - (instr.addr + instr.size)) & width
        return f"{mn} ${raw:0{2 if mode == 'relative' else 4}X}"
    target = jump_target(instr)
    if target and names and target[0] in names:
        suffix = "|$800000" if target[1] else ""
        return f"{mn}{SUFFIX[mode]} {names[target[0]]}{suffix}"
    return f"{mn}{SUFFIX[mode]} " + OPERAND[mode].format(op)


def _db_lines(data):
    for i in range(0, len(data), 16):
        yield "db " + ",".join(f"${b:02X}" for b in data[i:i + 16])


def _label(symbols, addr):
    name = symbols.name_for(addr)
    return name if name else f"code_{addr:06X}"


def emit(rom, cm, symbols, out_dir):
    out_dir = str(out_dir)
    os.makedirs(out_dir, exist_ok=True)
    banks = len(rom) // 0x8000
    by_bank = {}
    written = Emitted()
    end_of = {}
    inline_bytes = {
        start + i for start, length in cm.inline_data.items() for i in range(length)
    }
    for addr in sorted(cm.instrs):
        instr = cm.instrs[addr]
        bank = addr >> 16
        top = end_of.get(bank, 0)
        if any(b in inline_bytes for b in range(addr, addr + instr.size)):
            written.skipped += 1
            continue
        if addr < top or (addr & 0xFFFF) + instr.size > 0x10000 or bank >= banks:
            written.skipped += 1
            continue
        end_of[bank] = addr + instr.size
        by_bank.setdefault(bank, []).append(instr)
    starts = {i.addr for group in by_bank.values() for i in group}
    wanted = {a for a in cm.labels if a in starts}
    named = {a for a in symbols.rom if a in starts}
    wanted |= named
    written.unplaced = len(symbols.rom) - len(named)
    for instr in (i for group in by_bank.values() for i in group):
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
                else:
                    written.raw_jumps += 1
    names = {a: _label(symbols, a) for a in wanted}
    for bank in range(banks):
        lines = [f"org ${bank:02X}8000"]
        base = bank << 16 | 0x8000
        pos = base
        end = base + 0x8000
        for instr in by_bank.get(bank, []):
            addr = instr.addr
            if addr > pos:
                start = snes_to_pc(pos)
                lines.extend(_db_lines(rom[start:start + addr - pos]))
            if addr in names:
                lines.append(names[addr] + ":")
            lines.append(format_instr(instr, names))
            pos = addr + instr.size
        if pos < end:
            start = snes_to_pc(pos)
            lines.extend(_db_lines(rom[start:start + end - pos]))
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
