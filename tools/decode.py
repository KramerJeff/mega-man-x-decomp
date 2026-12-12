from dataclasses import dataclass

from tools.opcodes import OPCODES

_OPERAND_BYTES = {
    "implied": 0,
    "accumulator": 0,
    "immediate8": 1,
    "direct": 1,
    "direct_x": 1,
    "direct_y": 1,
    "direct_indirect": 1,
    "direct_indirect_long": 1,
    "direct_x_indirect": 1,
    "direct_indirect_y": 1,
    "direct_indirect_long_y": 1,
    "stack_relative": 1,
    "stack_relative_indirect_y": 1,
    "relative": 1,
    "absolute": 2,
    "absolute_x": 2,
    "absolute_y": 2,
    "absolute_indirect": 2,
    "absolute_indirect_long": 2,
    "absolute_x_indirect": 2,
    "block_move": 2,
    "relative_long": 2,
    "long": 3,
    "long_x": 3,
}


@dataclass
class Instr:
    addr: int
    opcode: int
    mnemonic: str
    mode: str
    size: int
    operand: int | None


def _operand_bytes(mode, m8, x8):
    if mode == "immediate_m":
        return 1 if m8 else 2
    if mode == "immediate_x":
        return 1 if x8 else 2
    return _OPERAND_BYTES[mode]


def instr_size(opcode, m8, x8):
    return 1 + _operand_bytes(OPCODES[opcode][1], m8, x8)


def decode(data, pc, addr, m8, x8):
    opcode = data[pc]
    mnemonic, mode = OPCODES[opcode]
    count = _operand_bytes(mode, m8, x8)
    size = 1 + count
    if pc + size > len(data):
        raise ValueError(f"instruction at ${addr:06X} runs past end of data")
    if count == 0:
        return Instr(addr, opcode, mnemonic, mode, size, None)
    raw = int.from_bytes(data[pc + 1:pc + size], "little")
    if mode == "relative":
        if raw >= 0x80:
            raw -= 0x100
        raw = (addr & 0xFF0000) | ((addr + size + raw) & 0xFFFF)
    elif mode == "relative_long":
        if raw >= 0x8000:
            raw -= 0x10000
        raw = (addr & 0xFF0000) | ((addr + size + raw) & 0xFFFF)
    return Instr(addr, opcode, mnemonic, mode, size, raw)
