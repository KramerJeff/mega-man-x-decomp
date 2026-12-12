from tools.decode import Instr, decode
from tools.opcodes import MODES, OPCODES

M_IMM = {0x09, 0x29, 0x49, 0x69, 0x89, 0xA9, 0xC9, 0xE9}
X_IMM = {0xA0, 0xA2, 0xC0, 0xE0}


def test_lda_imm_follows_m():
    assert decode(b"\xA9\x34\x12", 0, 0x8000, m8=False, x8=True).size == 3
    assert decode(b"\xA9\x34\x12", 0, 0x8000, m8=True, x8=True).size == 2


def test_ldx_imm_follows_x():
    assert decode(b"\xA2\x00\x10", 0, 0x8000, m8=True, x8=False).size == 3
    assert decode(b"\xA2\x00\x10", 0, 0x8000, m8=True, x8=True).size == 2


def test_jsl_long():
    i = decode(b"\x22\x56\x34\x12", 0, 0x8000, True, True)
    assert (i.mnemonic, i.mode, i.operand) == ("JSL", "long", 0x123456)


def test_branch_target_is_absolute():
    assert decode(b"\x80\xFE", 0, 0x8010, True, True).operand == 0x8010


def test_branch_forward_and_bank():
    assert decode(b"\xD0\x10", 0, 0x808000, True, True).operand == 0x808012


def test_branch_wraps_within_bank():
    assert decode(b"\x80\x10", 0, 0x80FFF0, True, True).operand == 0x800002


def test_brl_target():
    i = decode(b"\x82\xFD\xFF", 0, 0x8000, True, True)
    assert (i.mnemonic, i.mode, i.size, i.operand) == ("BRL", "relative_long", 3, 0x8000)


def test_per_target():
    assert decode(b"\x62\x00\x01", 0, 0x018000, True, True).operand == 0x018103


def test_mvn_operand_and_size():
    i = decode(b"\x54\x7E\x80", 0, 0x8000, True, True)
    assert (i.mnemonic, i.mode, i.size, i.operand) == ("MVN", "block_move", 3, 0x807E)


def test_rep_sep_always_two_bytes():
    for op in (0xC2, 0xE2, 0x00, 0x02, 0x42):
        for m8 in (True, False):
            for x8 in (True, False):
                assert decode(bytes([op, 0x30, 0]), 0, 0x8000, m8, x8).size == 2


def test_implied_and_accumulator_have_no_operand():
    assert decode(b"\xEA", 0, 0x8000, True, True).operand is None
    i = decode(b"\x0A", 0, 0x8000, True, True)
    assert (i.mode, i.operand) == ("accumulator", None)


def test_absolute_operand_little_endian():
    i = decode(b"\xAD\x34\x12", 0, 0x8000, True, True)
    assert (i.mnemonic, i.mode, i.operand, i.size) == ("LDA", "absolute", 0x1234, 3)


def test_pc_offset_and_addr_recorded():
    i = decode(b"\x00\x00\xA5\x42", 2, 0x9000, True, True)
    assert (i.addr, i.opcode, i.mode, i.operand) == (0x9000, 0xA5, "direct", 0x42)


def test_every_opcode_has_entry():
    assert len(OPCODES) == 256
    for mnemonic, mode in OPCODES:
        assert mnemonic == mnemonic.upper()
        assert mode in MODES


def test_sizes_across_all_opcodes_and_widths():
    for op in range(256):
        sizes = {}
        for m8 in (True, False):
            for x8 in (True, False):
                data = bytes([op, 0x10, 0x20, 0x30])
                i = decode(data, 0, 0x8000, m8, x8)
                assert 1 <= i.size <= 4
                sizes[(m8, x8)] = i.size
        if op in M_IMM:
            assert sizes[(False, True)] == sizes[(True, True)] + 1
            assert sizes[(True, False)] == sizes[(True, True)]
        elif op in X_IMM:
            assert sizes[(True, False)] == sizes[(True, True)] + 1
            assert sizes[(False, True)] == sizes[(True, True)]
        else:
            assert len(set(sizes.values())) == 1


def test_truncated_operand_raises():
    import pytest

    with pytest.raises(ValueError):
        decode(b"\xA9\x34", 0, 0x8000, m8=False, x8=True)
