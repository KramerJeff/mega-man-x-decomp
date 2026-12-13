import os

import pytest

from tests.helpers import make_rom
from tools.hints import CodePointer, CodePointerHalves, CodeTable, Entry, Hints, JumpTable
from tools.trace import trace
from tools.validate_hints import Problem, validate

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def traced(chunks, count, check_count=None):
    rom = make_rom(chunks)
    table = JumpTable(0x8000, 0x8010, count, 0)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(jump_tables=[table]))
    check = JumpTable(0x8000, 0x8010, check_count or count, 0)
    return rom, Hints(jump_tables=[check]), cm


GOOD = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x14\x80\x14\x80", 0x8014: b"\x60", 0x8060: b"\x60"}


def test_clean_table_has_no_problems():
    rom, hints, cm = traced(GOOD, 2)
    assert validate(rom, hints, cm) == []


def test_shorter_hand_set_count_is_fine():
    rom, hints, cm = traced(GOOD, 1)
    assert validate(rom, hints, cm) == []


def test_table_running_past_lowest_target_flagged():
    chunks = dict(GOOD)
    chunks[0x8014] = b"\x60\x80"
    rom, hints, cm = traced(chunks, 2, 3)
    problems = validate(rom, hints, cm)
    assert [p.kind for p in problems] == ["table_too_long"]
    assert problems[0].at == 0x8000


def test_operand_mismatch_flagged():
    chunks = dict(GOOD)
    chunks[0x8000] = b"\x7C\x20\x80"
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(jump_tables=[JumpTable(0x8000, 0x8010, 2, 0)]))
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8010, 2, 0)])
    assert "operand_mismatch" in [p.kind for p in validate(rom, hints, cm)]


def test_target_decoding_to_brk_flagged():
    chunks = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x14\x80", 0x8014: b"\x00\x00"}
    rom, hints, cm = traced(chunks, 1)
    assert validate(rom, hints, cm)[0].kind == "bad_target"


def test_target_inside_instruction_flagged():
    chunks = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x15\x80", 0x8014: b"\xA9\x01\x60"}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x8014, True, True)], Hints())
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8010, 1, 0)])
    assert "target_mid_instruction" in [p.kind for p in validate(rom, hints, cm)]


def test_table_in_other_bank_is_operand_mismatch():
    rom = make_rom(GOOD)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(jump_tables=[JumpTable(0x8000, 0x8010, 2, 0)]))
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x018010, 2, 0)])
    assert "operand_mismatch" in [p.kind for p in validate(rom, hints, cm)]


def test_non_indirect_instruction_is_operand_mismatch():
    chunks = {0x8000: b"\x4C\x10\x80", 0x8010: b"\x60"}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8010, 1, 0)])
    assert "operand_mismatch" in [p.kind for p in validate(rom, hints, cm)]


def test_untraced_site_flagged():
    rom = make_rom(GOOD)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(jump_tables=[JumpTable(0x8000, 0x8010, 2, 0)]))
    hints = Hints(jump_tables=[JumpTable(0x9000, 0x9010, 2, 0)])
    assert [p.kind for p in validate(rom, hints, cm)] == ["at_not_traced"]


def test_problem_fields():
    assert Problem("bad_target", 0x8000, "x").kind == "bad_target"


def test_real_hints_validate_clean(real_check):
    assert validate(real_check.rom, real_check.hints, real_check.codemap) == []


def test_code_pointer_site_not_immediate_flagged():
    chunks = {0x8000: b"\xAD\x10\x80\x60", 0x8010: b"\x60"}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    hints = Hints(code_pointers=[CodePointer(0x8000, 0, True, True)])
    assert validate(rom, hints, cm)[0].kind == "code_pointer_mismatch"


def test_code_pointer_target_not_a_start_flagged():
    chunks = {0x8000: b"\xA9\x10\x80\x60", 0x8010: b"\x60"}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, False, True)], Hints())
    hints = Hints(code_pointers=[CodePointer(0x8000, 0, True, True)])
    assert validate(rom, hints, cm)[0].kind == "code_pointer_mismatch"


def test_good_code_pointer_is_clean():
    chunks = {0x8000: b"\xA9\x10\x80\x60", 0x8010: b"\x60"}
    rom = make_rom(chunks)
    pointer = CodePointer(0x8000, 0, True, True)
    cm = trace(rom, [Entry(0x8000, False, True)], Hints(code_pointers=[pointer]))
    assert validate(rom, Hints(code_pointers=[pointer]), cm) == []


def test_code_pointer_untraced_site_flagged():
    rom = make_rom({0x8000: b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    hints = Hints(code_pointers=[CodePointer(0x9000, 0, True, True)])
    assert validate(rom, hints, cm)[0].kind == "at_not_traced"


def test_data_banks_on_non_instruction_flagged():
    rom = make_rom({0x8000: b"\xAD\x10\x90\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    hints = Hints(data_banks={0x8001: 0x01})
    assert validate(rom, hints, cm)[0].kind == "at_not_traced"


def test_data_banks_on_instruction_is_clean():
    rom = make_rom({0x8000: b"\xAD\x10\x90\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert validate(rom, Hints(data_banks={0x8000: 0x01}), cm) == []


def code_table_case(chunks, table):
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(code_tables=[table]))
    return rom, Hints(code_tables=[table]), cm


CODE_TABLE = {0x8000: b"\x60", 0x8010: b"\x20\x80\x30\x80", 0x8020: b"\x60", 0x8030: b"\x60"}


def test_clean_code_table_has_no_problems():
    rom, hints, cm = code_table_case(CODE_TABLE, CodeTable(0x8010, 2, 0, True, True))
    assert validate(rom, hints, cm) == []


def test_code_table_running_past_lowest_target_flagged():
    chunks = {0x8000: b"\x60", 0x8010: b"\x14\x80\x14\x80", 0x8014: b"\x60\x80", 0x8060: b"\x60"}
    rom, _, cm = code_table_case(chunks, CodeTable(0x8010, 2, 0, True, True))
    hints = Hints(code_tables=[CodeTable(0x8010, 3, 0, True, True)])
    assert [p.kind for p in validate(rom, hints, cm)] == ["table_too_long"]


def test_code_table_target_brk_flagged():
    chunks = {0x8000: b"\x60", 0x8010: b"\x20\x80", 0x8020: b"\x00\x00"}
    rom, hints, cm = code_table_case(chunks, CodeTable(0x8010, 1, 0, True, True))
    assert validate(rom, hints, cm)[0].kind == "bad_target"


def test_long_code_table_target_checked():
    chunks = {0x8000: b"\x60", 0x8010: b"\x00\xC0\x01", 0x01C000: b"\x00\x00"}
    rom, hints, cm = code_table_case(chunks, CodeTable(0x8010, 1, 0x01, True, True, long=True))
    assert validate(rom, hints, cm)[0].kind == "bad_target"


def test_code_table_target_mid_instruction_flagged():
    chunks = {0x8000: b"\x60", 0x8010: b"\x21\x80", 0x8020: b"\xA9\x01\x60"}
    rom = make_rom(chunks)
    table = CodeTable(0x8010, 1, 0, True, True)
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x8020, True, True)], Hints())
    assert "target_mid_instruction" in [p.kind for p in validate(rom, Hints(code_tables=[table]), cm)]


HALVES_ROM = {0x8000: b"\xA9\x80\xEB\xA9\xFF\x60", 0x80FF: b"\x60"}


def _halves_case(chunks=HALVES_ROM, hi=0x8000, lo=0x8003, m8=True):
    rom = make_rom(chunks)
    halves = CodePointerHalves(hi, lo, 0, m8, True)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(code_pointer_halves=[halves]))
    return validate(rom, Hints(code_pointer_halves=[halves]), cm)


def test_good_code_pointer_halves_are_clean():
    assert _halves_case() == []


def test_code_pointer_halves_untraced_site_flagged():
    assert _halves_case(lo=0x9000)[0].kind == "at_not_traced"


def test_code_pointer_halves_site_not_eight_bit_load_flagged():
    chunks = {0x8000: b"\xAD\x80\x00\xA9\xFF\x60", 0x80FF: b"\x60"}
    assert _halves_case(chunks)[0].kind == "code_pointer_mismatch"


def test_code_pointer_halves_wide_load_flagged():
    chunks = {0x8000: b"\xC2\x20\xA9\x80\x00\xA9\xFF\x00\x60", 0x80FF: b"\x60"}
    assert _halves_case(chunks, 0x8002, 0x8005)[0].kind == "code_pointer_mismatch"


def test_code_pointer_halves_non_load_flagged():
    chunks = {0x8000: b"\xC9\x80\xEB\xA9\xFF\x60", 0x80FF: b"\x60"}
    assert _halves_case(chunks)[0].kind == "code_pointer_mismatch"


def test_code_pointer_halves_target_not_a_start_flagged():
    chunks = {0x8000: b"\xA9\x80\xEB\xA9\xFF\x20\xFE\x80\x60", 0x80FE: b"\xA9\x60\x60"}
    assert _halves_case(chunks)[0].kind == "code_pointer_mismatch"
