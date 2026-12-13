import pytest

from tools.spc_trace import spc_trace

BASE = 0x0400


def _trace(data, entries=(BASE,), tables=()):
    return spc_trace(bytes(data), BASE, list(entries), tables)


def test_straight_line_stops_at_ret():
    m = _trace(b"\xE8\x05\x6F\xFF\xFF")
    assert sorted(m.instrs) == [0x0400, 0x0402]


def test_conditional_branch_follows_both_ways():
    m = _trace(b"\xD0\x01\x6F\x6F")
    assert sorted(m.instrs) == [0x0400, 0x0402, 0x0403]
    assert 0x0403 in m.labels


def test_bra_does_not_fall_through():
    m = _trace(b"\x2F\x01\xFF\x6F")
    assert sorted(m.instrs) == [0x0400, 0x0403]


def test_call_follows_target_and_falls_through():
    m = _trace(b"\x3F\x05\x04\x6F\xFF\x6F")
    assert sorted(m.instrs) == [0x0400, 0x0403, 0x0405]
    assert 0x0405 in m.labels


def test_jmp_absolute_follows_target_only():
    m = _trace(b"\x5F\x04\x04\xFF\x6F")
    assert sorted(m.instrs) == [0x0400, 0x0404]


def test_reti_and_brk_stop():
    assert sorted(_trace(b"\x7F\x6F").instrs) == [0x0400]
    assert sorted(_trace(b"\x0F\x6F").instrs) == [0x0400]


def test_branch_outside_block_counts_raw():
    m = _trace(b"\xD0\x7E\x6F")
    assert m.raw_branches == 1
    assert sorted(m.instrs) == [0x0400, 0x0402]
    assert m.labels == {0x0400}


def test_call_outside_block_counts_raw():
    m = _trace(b"\x3F\x00\x90\x6F")
    assert m.raw_branches == 1


def test_extra_entries_are_traced_and_labelled():
    m = _trace(b"\x6F\xFF\x6F", entries=[BASE, 0x0402])
    assert 0x0402 in m.instrs and 0x0402 in m.labels


def test_code_table_words_become_entries():
    m = _trace(b"\x6F\x05\x04\x06\x04\x6F\x6F", tables=[(0x0401, 2)])
    assert m.tables == {0x0401: [0x0405, 0x0406]}
    assert 0x0405 in m.instrs and 0x0406 in m.instrs
    assert {0x0405, 0x0406} <= m.labels


def test_code_table_target_outside_block_refused():
    with pytest.raises(ValueError, match="0900"):
        _trace(b"\x6F\x00\x09", tables=[(0x0401, 1)])


def test_overlapping_instruction_refused():
    with pytest.raises(ValueError, match="0401"):
        _trace(b"\x3F\x01\x04\x6F", entries=[BASE])


def test_falling_off_the_end_stops_quietly():
    m = _trace(b"\x00\x00")
    assert sorted(m.instrs) == [0x0400, 0x0401]


def test_truncated_final_instruction_refused():
    with pytest.raises(ValueError):
        _trace(b"\x00\xE5\x12")


def test_indirect_jmp_is_not_followed():
    m = _trace(b"\x1F\x04\x04\x6F", tables=[])
    assert sorted(m.instrs) == [0x0400]
    assert m.raw_branches == 0
