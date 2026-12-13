import re
from dataclasses import dataclass

from tools.spc_opcodes import SPC_OPCODES, encoded_order

_TOKEN = re.compile(r"\{([a-z])\}")
_WIDTH = {"i": 1, "d": 1, "r": 1, "p": 1, "a": 2, "m": 2}


@dataclass
class SpcInstr:
    addr: int
    opcode: int
    mnemonic: str
    mode: str
    size: int
    operands: tuple


def spc_decode(data, pos, addr):
    opcode = data[pos]
    op = SPC_OPCODES[opcode]
    if pos + op.size > len(data):
        raise ValueError(f"instruction at ${addr:04X} runs past end of data")
    kinds = _TOKEN.findall(op.mode)
    encoded_kinds, order = encoded_order(op.mode)
    values = {}
    cursor = pos + 1
    encoded_slots = [i for i, k in enumerate(kinds) if k in _WIDTH]
    for rank in order:
        slot = encoded_slots[rank]
        width = _WIDTH[kinds[slot]]
        values[slot] = int.from_bytes(data[cursor:cursor + width], "little")
        cursor += width
    operands = []
    for slot, kind in enumerate(kinds):
        if kind == "b":
            operands.append(opcode >> 5)
        elif kind == "t":
            operands.append(opcode >> 4)
        elif kind == "r":
            raw = values[slot]
            if raw >= 0x80:
                raw -= 0x100
            operands.append((addr + op.size + raw) & 0xFFFF)
        elif kind == "m":
            raw = values[slot]
            operands.extend((raw & 0x1FFF, raw >> 13))
        else:
            operands.append(values[slot])
    return SpcInstr(addr, opcode, op.mnemonic, op.mode, op.size, tuple(operands))


def _address(value, names):
    if names and value in names:
        return names[value]
    return f"${value:04X}"


def format_spc(instr, names=None):
    kinds = _TOKEN.findall(instr.mode)
    values = iter(instr.operands)
    pieces = []
    for kind in kinds:
        value = next(values)
        if kind in ("i", "d", "p"):
            pieces.append(f"${value:02X}")
        elif kind in ("a", "r"):
            pieces.append(_address(value, names))
        elif kind == "m":
            bit = next(values)
            pieces.append(f"{_address(value, names)}.{bit}")
        else:
            pieces.append(str(value))
    text = _TOKEN.sub(lambda _: pieces.pop(0), instr.mode)
    return f"{instr.mnemonic} {text}".rstrip()
