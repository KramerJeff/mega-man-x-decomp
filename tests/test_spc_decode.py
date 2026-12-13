from tools.check_build import run_asar
from tools.spc_decode import format_spc, spc_decode
from tools.spc_opcodes import SPC_OPCODES

BASE = 0x0400
FILLER = (0x34, 0x52, 0x6A)


def test_all_256_opcodes_defined():
    assert len(SPC_OPCODES) == 256
    assert set(SPC_OPCODES) == set(range(256))


def test_sizes_are_one_to_three():
    assert {op.size for op in SPC_OPCODES.values()} == {1, 2, 3}


def test_mov_a_imm():
    assert format_spc(spc_decode(b"\xE8\x12", 0, 0x0400)) == "mov a,#$12"


def test_bbs_relative_target():
    assert spc_decode(b"\x03\x10\x05", 0, 0x0400).operands[-1] == 0x0408


def test_bbs_operands_carry_bit():
    assert spc_decode(b"\x23\x10\x05", 0, 0x0400).operands[:2] == (0x10, 1)


def test_backward_branch():
    assert spc_decode(b"\x2F\xFE", 0, 0x0400).operands == (0x0400,)


def test_two_dp_move_is_dst_then_src():
    instr = spc_decode(b"\xFA\x11\x22", 0, 0x0400)
    assert instr.operands == (0x22, 0x11)
    assert format_spc(instr) == "mov $22,$11"


def test_dp_immediate_is_dp_then_imm():
    assert format_spc(spc_decode(b"\x8F\x55\x22", 0, 0x0400)) == "mov $22,#$55"


def test_absolute_uses_four_digits():
    assert format_spc(spc_decode(b"\xE5\x12\x00", 0, 0x0400)) == "mov a,$0012"


def test_names_replace_absolute_and_branch_targets():
    names = {0x1234: "tbl", 0x0408: "loop"}
    assert format_spc(spc_decode(b"\xE5\x34\x12", 0, 0x0400), names) == "mov a,tbl"
    assert format_spc(spc_decode(b"\x2F\x06", 0, 0x0400), names) == "bra loop"


def test_names_do_not_touch_direct_page():
    assert format_spc(spc_decode(b"\xE4\x12", 0, 0x0400), {0x12: "x"}) == "mov a,$12"


def test_truncated_instruction_raises():
    try:
        spc_decode(b"\xE5\x12", 0, 0x0400)
    except ValueError:
        return
    raise AssertionError


def test_every_opcode_round_trips_through_asar(tmp_path):
    original = bytearray()
    lines = ["arch spc700", "norom", "org 0", f"base ${BASE:04X}"]
    for opcode in range(256):
        size = SPC_OPCODES[opcode].size
        raw = bytes([opcode]) + bytes(FILLER[k] for k in range(size - 1))
        instr = spc_decode(raw, 0, BASE + len(original))
        assert instr.size == size
        lines.append(format_spc(instr))
        original += raw
    src = tmp_path / "spc.asm"
    out = tmp_path / "spc.bin"
    src.write_text("\n".join(lines) + "\n")
    run_asar(src, out)
    assembled = out.read_bytes()
    assert len(assembled) == len(original)
    bad = [i for i in range(len(original)) if assembled[i] != original[i]]
    assert assembled == bytes(original), f"first diff at {bad[:1]}"
