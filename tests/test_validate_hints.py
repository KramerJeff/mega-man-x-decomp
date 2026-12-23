import os

import pytest

from tests.helpers import make_rom
from tools.hints import CodePointer, CodePointerHalves, CodeTable, DataPointer, DataPointerPair, DataTable, Entry, Hints, JumpTable, LongDataTable, RecordPointers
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


def _data_case(chunks, table=None, hints=None):
    rom = make_rom(chunks)
    table = table or DataTable(0x8010, 2, 0)
    hints = hints or Hints(data_tables=[table])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    return validate(rom, hints, cm)


DATA_CHUNKS = {0x8000: b"\x60", 0x8010: b"\x20\x80\x22\x80", 0x8020: b"\x01\x02\x03"}


def test_good_data_table_is_clean():
    assert _data_case(DATA_CHUNKS) == []


def test_data_table_target_in_code_flagged():
    chunks = {**DATA_CHUNKS, 0x8010: b"\x20\x80\x00\x80"}
    assert _data_case(chunks)[0].kind == "target_in_code"


def test_data_table_target_below_8000_flagged():
    chunks = {**DATA_CHUNKS, 0x8010: b"\x20\x80\x22\x10"}
    assert _data_case(chunks)[0].kind == "bad_target"


def test_data_table_target_inside_another_table_flagged():
    chunks = {**DATA_CHUNKS, 0x8010: b"\x20\x80\x41\x80", 0x8040: b"\x20\x80\x20\x80"}
    hints = Hints(data_tables=[DataTable(0x8010, 2, 0), DataTable(0x8040, 2, 0)])
    assert any(p.kind == "target_in_table" for p in _data_case(chunks, hints=hints))


def test_data_table_target_at_another_table_start_is_clean():
    chunks = {**DATA_CHUNKS, 0x8010: b"\x20\x80\x40\x80", 0x8040: b"\x20\x80\x20\x80"}
    hints = Hints(data_tables=[DataTable(0x8010, 2, 0), DataTable(0x8040, 2, 0)])
    assert _data_case(chunks, hints=hints) == []


def test_data_table_target_at_another_table_start_is_order_free():
    chunks = {**DATA_CHUNKS, 0x8010: b"\x20\x80\x40\x80", 0x8040: b"\x20\x80\x20\x80"}
    hints = Hints(data_tables=[DataTable(0x8040, 2, 0), DataTable(0x8010, 2, 0)])
    assert _data_case(chunks, hints=hints) == []


def test_data_table_target_in_the_middle_of_another_table_flagged():
    chunks = {**DATA_CHUNKS, 0x8010: b"\x20\x80\x42\x80", 0x8040: b"\x20\x80\x20\x80"}
    hints = Hints(data_tables=[DataTable(0x8010, 2, 0), DataTable(0x8040, 2, 0)])
    assert any(p.kind == "target_in_table" for p in _data_case(chunks, hints=hints))


def test_data_table_target_at_its_own_start_flagged():
    chunks = {**DATA_CHUNKS, 0x8010: b"\x20\x80\x10\x80"}
    assert any(p.kind == "target_in_table" for p in _data_case(chunks))


def test_data_table_over_code_flagged():
    chunks = {0x8000: b"\xEA\xEA\xEA\xEA\x60", **{k: v for k, v in DATA_CHUNKS.items() if k != 0x8000}}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    problems = validate(rom, Hints(data_tables=[DataTable(0x8002, 1, 0)]), cm)
    assert "table_in_code" in [p.kind for p in problems]


def test_data_table_outside_the_rom_flagged():
    assert _data_case(DATA_CHUNKS, DataTable(0x8010, 100000, 0))[0].kind == "bad_table"


def test_data_table_target_inside_its_own_table_flagged():
    chunks = {**DATA_CHUNKS, 0x8010: b"\x20\x80\x11\x80"}
    assert any(p.kind == "target_in_table" for p in _data_case(chunks))


def test_data_table_overlapping_another_table_flagged():
    hints = Hints(data_tables=[DataTable(0x8010, 2, 0), DataTable(0x8012, 2, 0)])
    chunks = {**DATA_CHUNKS, 0x8014: b"\x20\x80\x20\x80"}
    assert any(p.kind == "table_overlap" for p in _data_case(chunks, hints=hints))


def _pointer_case(chunks, hints, m8=True, x8=True):
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, m8, x8)], hints)
    return validate(rom, hints, cm)


def _dp(at=0x8000, bank=5):
    return Hints(data_pointers=[DataPointer(at, bank)])


LDA_WORD = {0x8000: b"\xA9\x23\x81\x60", 0x058123: b"\x01\x02"}


def test_good_data_pointer_is_clean():
    assert _pointer_case(LDA_WORD, _dp(), m8=False) == []


@pytest.mark.parametrize("opcode", [b"\xA9", b"\xA2", b"\xA0", b"\x69", b"\xC9", b"\xE0", b"\xC0", b"\xF4"])
def test_data_pointer_allowed_instructions_are_clean(opcode):
    chunks = {0x8000: opcode + b"\x23\x81\x60", 0x058123: b"\x01"}
    assert _pointer_case(chunks, _dp(), m8=False, x8=False) == []


def test_data_pointer_other_instruction_flagged():
    chunks = {0x8000: b"\xE9\x23\x81\x60", 0x058123: b"\x01"}
    assert _pointer_case(chunks, _dp(), m8=False)[0].kind == "data_pointer_mismatch"


def test_data_pointer_untraced_site_flagged():
    assert _pointer_case(LDA_WORD, _dp(0x9000), m8=False)[0].kind == "at_not_traced"


def test_data_pointer_eight_bit_immediate_flagged():
    chunks = {0x8000: b"\xA9\x23\x60", 0x058123: b"\x01"}
    assert _pointer_case(chunks, _dp())[0].kind == "data_pointer_mismatch"


def test_data_pointer_not_an_immediate_flagged():
    chunks = {0x8000: b"\xAD\x23\x81\x60", 0x058123: b"\x01"}
    assert _pointer_case(chunks, _dp())[0].kind == "data_pointer_mismatch"


def test_data_pointer_below_8000_flagged():
    chunks = {0x8000: b"\xA9\x23\x01\x60"}
    assert _pointer_case(chunks, _dp(), m8=False)[0].kind == "data_pointer_target"


def test_data_pointer_outside_rom_flagged():
    assert _pointer_case(LDA_WORD, _dp(bank=0x7E), m8=False)[0].kind == "data_pointer_target"
    assert _pointer_case(LDA_WORD, _dp(bank=0x30), m8=False)[0].kind == "data_pointer_target"


def test_data_pointer_into_an_instruction_flagged():
    chunks = {0x8000: b"\xA9\x04\x80\xA9\x01\x00\x60"}
    problems = _pointer_case(chunks, _dp(bank=0), m8=False)
    assert problems[0].kind == "data_pointer_target"


def test_data_pointer_at_an_instruction_start_is_clean():
    chunks = {0x8000: b"\xA9\x03\x80\xA9\x01\x00\x60"}
    assert _pointer_case(chunks, _dp(bank=0), m8=False) == []


PAIR_CHUNKS = {0x8000: b"\xA2\x00\x81\xA9\x85\x60", 0x058100: b"\x01\x02"}


def _pair(lo=0x8000, bank_at=0x8003):
    return Hints(data_pointer_pairs=[DataPointerPair(lo, bank_at)])


def test_good_data_pointer_pair_is_clean():
    assert _pointer_case(PAIR_CHUNKS, _pair(), x8=False) == []


def test_pair_bank_site_not_immediate_flagged():
    chunks = {**PAIR_CHUNKS, 0x8000: b"\xA2\x00\x81\xAD\x85\x00\x60"}
    assert _pointer_case(chunks, _pair(), x8=False)[0].kind == "data_pointer_mismatch"


def test_pair_lo_site_eight_bit_flagged():
    chunks = {**PAIR_CHUNKS, 0x8000: b"\xA9\x00\xA9\x85\x60"}
    assert _pointer_case(chunks, _pair(bank_at=0x8002))[0].kind == "data_pointer_mismatch"


def test_pair_bank_site_sixteen_bit_flagged():
    chunks = {**PAIR_CHUNKS, 0x8000: b"\xA2\x00\x81\xA2\x85\x00\x60"}
    assert _pointer_case(chunks, _pair(), x8=False)[0].kind == "data_pointer_mismatch"


def test_pair_untraced_site_flagged():
    assert _pointer_case(PAIR_CHUNKS, _pair(bank_at=0x9000), x8=False)[0].kind == "at_not_traced"


def test_pair_target_outside_rom_flagged():
    chunks = {**PAIR_CHUNKS, 0x8000: b"\xA2\x00\x81\xA9\x7E\x60"}
    assert _pointer_case(chunks, _pair(), x8=False)[0].kind == "data_pointer_target"


def test_pair_target_inside_an_instruction_flagged():
    chunks = {0x8000: b"\xA2\x04\x80\xA9\x80\x60"}
    problems = _pointer_case(chunks, _pair(), x8=False)
    assert problems[0].kind == "data_pointer_target"


def test_duplicate_sites_across_keys_flagged():
    hints = Hints(
        data_pointers=[DataPointer(0x8000, 5)],
        data_pointer_pairs=[DataPointerPair(0x8000, 0x8003)],
    )
    kinds = [p.kind for p in _pointer_case(PAIR_CHUNKS, hints, x8=False)]
    assert "duplicate_hint_site" in kinds


@pytest.mark.parametrize(
    "hints",
    [
        Hints(data_pointers=[DataPointer(0x8000, 5), DataPointer(0x8000, 5)]),
        Hints(data_pointers=[DataPointer(0x8000, 5)], code_pointers=[CodePointer(0x8000, 0, True, True)]),
        Hints(data_pointers=[DataPointer(0x8003, 5)], code_pointer_halves=[CodePointerHalves(0x8000, 0x8003, 0, True, True)]),
        Hints(data_pointer_pairs=[DataPointerPair(0x8000, 0x8000)]),
        Hints(data_pointer_pairs=[DataPointerPair(0x8000, 0x8003)], code_pointers=[CodePointer(0x8003, 0, True, True)]),
    ],
)
def test_duplicate_hint_site_kinds(hints):
    problems = _pointer_case(PAIR_CHUNKS, hints, x8=False)
    assert "duplicate_hint_site" in [p.kind for p in problems]


def _record_case(chunks, records):
    rom = make_rom(chunks)
    hints = Hints(record_pointers=records)
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    return validate(rom, hints, cm)


RECORD_CHUNKS = {0x8000: b"\x60", 0x8010: b"\x05\x20\x80\x05\x22\x80\x00", 0x8020: b"\x01\x02\x03\x04"}


def test_good_record_pointers_are_clean():
    assert _record_case(RECORD_CHUNKS, [RecordPointers(0x8010, 3, 1, 0, end_byte=0)]) == []


def test_overlapping_record_runs_flagged():
    records = [RecordPointers(0x8010, 3, 1, 0, end_byte=0), RecordPointers(0x8013, 3, 1, 0, end_byte=0)]
    assert "record_overlap" in [p.kind for p in _record_case(RECORD_CHUNKS, records)]


def test_record_pointer_below_8000_flagged():
    chunks = {**RECORD_CHUNKS, 0x8010: b"\x05\x20\x10\x00"}
    problems = _record_case(chunks, [RecordPointers(0x8010, 3, 1, 0, end_byte=0)])
    assert problems[0].kind == "bad_target"


def test_record_pointer_into_code_flagged():
    chunks = {**RECORD_CHUNKS, 0x8010: b"\x05\x00\x80\x00"}
    problems = _record_case(chunks, [RecordPointers(0x8010, 3, 1, 0, end_byte=0)])
    assert problems[0].kind == "target_in_code"


def test_record_pointer_into_instruction_flagged():
    chunks = {0x8000: b"\xA9\x00\x85\x10\x60", **{k: v for k, v in RECORD_CHUNKS.items() if k != 0x8000}}
    chunks[0x8010] = b"\x05\x03\x80\x00"
    problems = _record_case(chunks, [RecordPointers(0x8010, 3, 1, 0, end_byte=0)])
    assert problems[0].kind == "target_in_code"


def test_record_pointer_run_over_code_flagged():
    chunks = {0x8000: b"\xEA\xEA\xEA\xEA\x60", **{k: v for k, v in RECORD_CHUNKS.items() if k != 0x8000}}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    problems = validate(rom, Hints(record_pointers=[RecordPointers(0x8000, 3, 1, 0, count=1)]), cm)
    assert "table_in_code" in [p.kind for p in problems]


def test_record_pointer_run_without_terminator_reported():
    rom = make_rom({0x8000: b"\x60"}, fill=0x01)
    hints = Hints(record_pointers=[RecordPointers(0x8022, 3, 1, 0, end_byte=0)])
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    problems = validate(rom, hints, cm)
    assert problems[0].kind == "bad_record_run" and "no terminator" in problems[0].detail


HALF_CHUNKS = {0x8000: b"\xA9\x81\xA9\x23\x60", 0x068123: b"\x01\x02"}


def _dh(hi=0x8000, lo=0x8002, bank=6):
    from tools.hints import DataPointerHalves

    return Hints(data_pointer_halves=[DataPointerHalves(hi, lo, bank)])


def test_good_data_pointer_halves_are_clean():
    assert _pointer_case(HALF_CHUNKS, _dh()) == []


def test_data_pointer_halves_on_index_loads_are_clean():
    chunks = {**HALF_CHUNKS, 0x8000: b"\xA2\x81\xA0\x23\x60"}
    assert _pointer_case(chunks, _dh(), m8=False) == []


def test_data_pointer_halves_untraced_site_flagged():
    assert _pointer_case(HALF_CHUNKS, _dh(lo=0x9000))[0].kind == "at_not_traced"


def test_data_pointer_halves_sixteen_bit_flagged():
    chunks = {**HALF_CHUNKS, 0x8000: b"\xA9\x81\x00\xA9\x23\x00\x60"}
    assert _pointer_case(chunks, _dh(lo=0x8003), m8=False)[0].kind == "data_pointer_mismatch"


def test_data_pointer_halves_non_load_flagged():
    chunks = {**HALF_CHUNKS, 0x8000: b"\x69\x81\xA9\x23\x60"}
    assert _pointer_case(chunks, _dh())[0].kind == "data_pointer_mismatch"


def test_data_pointer_halves_below_8000_flagged():
    chunks = {0x8000: b"\xA9\x01\xA9\x23\x60"}
    assert _pointer_case(chunks, _dh())[0].kind == "data_pointer_target"


def test_data_pointer_halves_outside_rom_flagged():
    assert _pointer_case(HALF_CHUNKS, _dh(bank=0x7E))[0].kind == "data_pointer_target"


def test_data_pointer_halves_into_an_instruction_flagged():
    chunks = {0x8000: b"\xA9\x80\xA9\x03\x60"}
    assert _pointer_case(chunks, _dh(bank=0))[0].kind == "data_pointer_target"


@pytest.mark.parametrize(
    "extra",
    [
        {"data_pointers": [DataPointer(0x8000, 6)]},
        {"code_pointers": [CodePointer(0x8002, 0, True, True)]},
        {"code_pointer_halves": [CodePointerHalves(0x8000, 0x9000, 0, True, True)]},
    ],
)
def test_data_pointer_halves_duplicate_sites_flagged(extra):
    from dataclasses import replace

    hints = replace(_dh(), **extra)
    assert "duplicate_hint_site" in [p.kind for p in _pointer_case(HALF_CHUNKS, hints)]


def test_data_pointer_halves_same_site_twice_flagged():
    assert "duplicate_hint_site" in [p.kind for p in _pointer_case(HALF_CHUNKS, _dh(lo=0x8000))]


RECORD_RUN = RecordPointers(0x8010, 3, 1, 0, end_byte=0)


@pytest.mark.parametrize("count", [1, 2])
def test_data_table_at_a_record_site_flagged(count):
    hints = Hints(record_pointers=[RECORD_RUN], data_tables=[DataTable(0x8011, count, 0)])
    assert "table_overlap" in [p.kind for p in _data_case(RECORD_CHUNKS, hints=hints)]


def test_record_run_at_a_data_table_start_flagged():
    hints = Hints(data_tables=[DataTable(0x8010, 2, 0)], record_pointers=[RecordPointers(0x8010, 2, 0, 0, count=1)])
    assert "table_overlap" in [p.kind for p in _data_case(DATA_CHUNKS, hints=hints)]


def test_jump_table_at_a_data_table_start_flagged():
    chunks = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x20\x80\x22\x80", 0x8020: b"\x60\x60\x60"}
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8010, 2, 0)], data_tables=[DataTable(0x8010, 2, 0)])
    assert "table_overlap" in [p.kind for p in _data_case(chunks, hints=hints)]


def test_code_table_at_a_data_table_start_flagged():
    chunks = {0x8000: b"\x60", 0x8010: b"\x20\x80\x22\x80", 0x8020: b"\x60\x60\x60"}
    hints = Hints(code_tables=[CodeTable(0x8010, 2, 0, True, True)], data_tables=[DataTable(0x8010, 2, 0)])
    assert "table_overlap" in [p.kind for p in _data_case(chunks, hints=hints)]


def test_data_table_target_at_a_record_interior_pointer_word_flagged():
    chunks = {**RECORD_CHUNKS, 0x8030: b"\x14\x80"}
    hints = Hints(record_pointers=[RECORD_RUN], data_tables=[DataTable(0x8030, 1, 0)])
    assert "target_in_table" in [p.kind for p in _data_case(chunks, hints=hints)]


def test_data_table_target_at_a_record_run_start_is_clean():
    chunks = {**RECORD_CHUNKS, 0x8010: b"\x20\x80\x05\x22\x80\x00", 0x8030: b"\x10\x80"}
    hints = Hints(record_pointers=[RecordPointers(0x8010, 3, 0, 0, end_byte=0)], data_tables=[DataTable(0x8030, 1, 0)])
    assert _data_case(chunks, hints=hints) == []


def test_main_reports_an_unterminated_record_run(tmp_path, monkeypatch, capsys):
    import tools.validate_hints as vh
    from tools.hints import load_project_hints
    from tools.trace import trace_project

    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(
        'record_pointers:\n  - {start: "$00:8023", stride: 3, offset: 1, bank: "$00", end_byte: "$00"}\n'
    )
    rom = make_rom({0xFFFC: b"\x00\x80", 0x8000: b"\x60"}, fill=0x01)
    monkeypatch.setattr(vh, "load_rom", lambda path: rom)
    monkeypatch.setattr(vh, "load_project_hints", lambda root: load_project_hints(str(tmp_path)))
    monkeypatch.setattr(vh, "trace_project", lambda rom, root: trace_project(rom, str(tmp_path)))
    monkeypatch.setattr("sys.argv", ["validate_hints"])
    with pytest.raises(SystemExit) as exit_info:
        vh.main()
    assert exit_info.value.code == 1
    assert "bad_record_run $00:8023" in capsys.readouterr().out


@pytest.mark.parametrize("base,end", [(0x7000, 0x7004), (0x7FFE, 0x8004), (0x3F8000, 0x3F8004)])
def test_offset_table_outside_the_rom_flagged(base, end):
    from tools.hints import OffsetTable

    rom = make_rom({0x8000: b"\x60"})
    hints = Hints(offset_tables=[OffsetTable(base, end, "demo_offsets")])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert [p.kind for p in validate(rom, hints, cm)] == ["bad_offset_table"]


def test_offset_table_in_the_rom_is_clean():
    from tools.hints import OffsetTable

    rom = make_rom({0x8000: b"\x60"})
    hints = Hints(offset_tables=[OffsetTable(0x8010, 0x8014, "demo_offsets")])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert validate(rom, hints, cm) == []


def _overlap_case(hints, chunks=None):
    chunks = chunks or {0x8000: b"\x7C\x00\x81\x7C\x04\x81", 0x8100: b"\x20\x80" * 8, 0x8020: b"\x60"}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    return validate(rom, hints, cm)


def _overlaps(problems):
    return [p for p in problems if p.kind == "table_overlap"]


def test_jump_table_overlapping_a_code_table_is_reported():
    hints = Hints(
        jump_tables=[JumpTable(0x8000, 0x8100, 2, 0)],
        code_tables=[CodeTable(0x8102, 2, 0, True, True)],
    )
    found = _overlaps(_overlap_case(hints))
    assert len(found) == 1 and "code table at $00:8102" in found[0].detail


def test_two_jump_tables_with_different_starts_that_overlap_are_reported():
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8100, 3, 0), JumpTable(0x8003, 0x8104, 3, 0)])
    assert [p.at for p in _overlaps(_overlap_case(hints))] == [0x008104]


def test_two_code_tables_with_different_starts_that_overlap_are_reported():
    hints = Hints(
        code_tables=[CodeTable(0x8100, 3, 0, True, True), CodeTable(0x8104, 2, 0, True, True)]
    )
    found = _overlaps(_overlap_case(hints))
    assert [p.at for p in found] == [0x008104]


def test_two_jump_hints_sharing_one_table_are_not_an_overlap():
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8100, 2, 0), JumpTable(0x8003, 0x8100, 2, 0)])
    assert _overlaps(_overlap_case(hints)) == []


def test_data_table_overlap_is_reported_once():
    hints = Hints(data_tables=[DataTable(0x8100, 3, 0), DataTable(0x8102, 3, 0)])
    assert len(_overlaps(_overlap_case(hints))) == 1


def test_tables_that_only_touch_are_not_an_overlap():
    hints = Hints(
        jump_tables=[JumpTable(0x8000, 0x8100, 2, 0)],
        code_tables=[CodeTable(0x8104, 2, 0, True, True)],
    )
    assert _overlaps(_overlap_case(hints)) == []


def test_jump_table_overlapping_a_data_table_is_reported():
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8100, 2, 0)], data_tables=[DataTable(0x8102, 2, 0)])
    found = _overlaps(_overlap_case(hints))
    assert len(found) == 1 and "data table at $00:8102" in found[0].detail and "jump table at $00:8100" in found[0].detail


def test_code_table_overlapping_a_data_table_is_reported():
    hints = Hints(code_tables=[CodeTable(0x8100, 2, 0, True, True)], data_tables=[DataTable(0x8102, 2, 0)])
    found = _overlaps(_overlap_case(hints))
    assert len(found) == 1 and "code table at $00:8100" in found[0].detail


def test_record_expansion_overlapping_a_jump_table_is_reported():
    hints = Hints(
        jump_tables=[JumpTable(0x8000, 0x8100, 2, 0)],
        record_pointers=[RecordPointers(0x8100, 4, 2, 0, count=2)],
    )
    assert len(_overlaps(_overlap_case(hints))) >= 1


def test_two_jump_hints_at_one_address_with_different_counts_are_reported():
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8100, 2, 0), JumpTable(0x8003, 0x8100, 3, 0)])
    assert len(_overlaps(_overlap_case(hints))) == 1


def test_overlap_detail_names_both_starts():
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8100, 3, 0), JumpTable(0x8003, 0x8104, 3, 0)])
    assert "$00:8100" in _overlaps(_overlap_case(hints))[0].detail


LONG_CHUNKS = {0x8000: b"\x60", 0x8010: b"\x20\x80\x00\x22\x80\x80", 0x8020: b"\x01\x02\x03"}


def _long_case(chunks, table=None, hints=None):
    rom = make_rom(chunks)
    hints = hints or Hints(long_data_tables=[table or LongDataTable(0x8010, 2)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    return validate(rom, hints, cm)


def test_good_long_data_table_is_clean():
    assert _long_case(LONG_CHUNKS) == []


def test_long_table_target_in_code_is_reported():
    chunks = {**LONG_CHUNKS, 0x8010: b"\x00\x80\x00\x22\x80\x80"}
    assert [p.kind for p in _long_case(chunks)] == ["target_in_code"]


def test_long_table_target_below_8000_or_outside_the_rom_is_reported():
    below = {**LONG_CHUNKS, 0x8010: b"\x20\x10\x00\x22\x80\x80"}
    outside = {**LONG_CHUNKS, 0x8010: b"\x20\x80\x20\x22\x80\x80"}
    assert [p.kind for p in _long_case(below)] == ["bad_target"]
    assert [p.kind for p in _long_case(outside)] == ["bad_target"]


def test_long_table_outside_the_rom_is_reported():
    assert _long_case(LONG_CHUNKS, LongDataTable(0x8010, 100000))[0].kind == "bad_table"


def test_long_table_over_code_is_reported():
    rom = make_rom({0x8000: b"\xEA\xEA\xEA\xEA\x60", 0x8020: b"\x01"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    problems = validate(rom, Hints(long_data_tables=[LongDataTable(0x8002, 1)]), cm)
    assert "table_in_code" in {p.kind for p in problems}


def test_long_table_target_inside_a_data_table_is_reported_unless_at_its_start():
    inside = Hints(long_data_tables=[LongDataTable(0x8010, 2)], data_tables=[DataTable(0x8020, 2, 0)])
    base = {**LONG_CHUNKS, 0x8020: b"\x30\x80\x30\x80", 0x8030: b"\x01"}
    at_start = {**base, 0x8010: b"\x20\x80\x00\x20\x80\x00"}
    assert _long_case({**base, 0x8010: b"\x21\x80\x00\x20\x80\x00"}, hints=inside)[0].kind == "target_in_table"
    assert _long_case(at_start, hints=inside) == []


def test_long_table_target_at_another_long_table_start_is_clean():
    chunks = {**LONG_CHUNKS, 0x8010: b"\x20\x80\x00", 0x8020: b"\x30\x80\x00", 0x8030: b"\x01"}
    hints = Hints(long_data_tables=[LongDataTable(0x8010, 1), LongDataTable(0x8020, 1)])
    assert _long_case(chunks, hints=hints) == []


def test_long_table_overlapping_a_data_table_is_reported():
    hints = Hints(long_data_tables=[LongDataTable(0x8100, 2)], data_tables=[DataTable(0x8104, 2, 0)])
    found = _overlaps(_overlap_case(hints))
    assert len(found) == 1 and "long table at $00:8100" in found[0].detail and "data table at $00:8104" in found[0].detail


def test_long_table_overlapping_a_jump_table_is_reported():
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8100, 2, 0)], long_data_tables=[LongDataTable(0x8102, 2)])
    assert len(_overlaps(_overlap_case(hints))) == 1


def test_long_tables_that_only_touch_are_not_an_overlap():
    hints = Hints(long_data_tables=[LongDataTable(0x8100, 2), LongDataTable(0x8106, 2)])
    assert _overlaps(_overlap_case(hints)) == []


LR_CHUNKS = {0x8000: b"\x60", 0x8010: b"\x05\x20\x80\x00\x06\x30\x80\x00", 0x8020: b"\x01", 0x8030: b"\x02"}


def _long_record_case(chunks, records=None, extra=None):
    rom = make_rom(chunks)
    hints = Hints(record_pointers=records or [RecordPointers(0x8010, 4, 1, None, count=2, long=True)], **(extra or {}))
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    return validate(rom, hints, cm)


def test_good_long_record_pointers_are_clean():
    assert _long_record_case(LR_CHUNKS) == []


def test_long_record_pointer_into_code_is_reported():
    chunks = {**LR_CHUNKS, 0x8010: b"\x05\x00\x80\x00\x06\x30\x80\x00"}
    assert [p.kind for p in _long_record_case(chunks)] == ["target_in_code"]


def test_long_record_pointer_below_8000_is_a_bad_target():
    chunks = {**LR_CHUNKS, 0x8010: b"\x05\x20\x10\x00\x06\x30\x80\x00"}
    assert [p.kind for p in _long_record_case(chunks)] == ["bad_target"]


def test_long_record_pointer_inside_a_data_table_is_reported():
    chunks = {**LR_CHUNKS, 0x8010: b"\x05\x21\x80\x00\x06\x30\x80\x00", 0x8020: b"\x40\x80\x40\x80", 0x8040: b"\x01"}
    extra = {"data_tables": [DataTable(0x8020, 2, 0)]}
    assert [p.kind for p in _long_record_case(chunks, extra=extra)] == ["target_in_table"]


def test_long_record_overlapping_a_jump_table_is_reported_as_a_record():
    rom = make_rom({0x8000: b"\x7C\x00\x81\x7C\x04\x81", 0x8100: b"\x20\x80" * 8, 0x8020: b"\x60"})
    hints = Hints(
        jump_tables=[JumpTable(0x8000, 0x8100, 2, 0)],
        record_pointers=[RecordPointers(0x8100, 5, 2, None, count=1, long=True)],
    )
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    found = [p for p in validate(rom, hints, cm) if p.kind == "table_overlap"]
    assert len(found) == 1 and "record table at $00:8102" in found[0].detail


def test_direct_pages_on_non_instruction_flagged():
    from tools.hints import DirectPage

    rom = make_rom({0x8000: b"\xA5\x01\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    hints = Hints(direct_pages=[DirectPage(0x8001, 0x0BA8, None)])
    assert validate(rom, hints, cm)[0].kind == "at_not_traced"


def test_index_registers_on_non_instruction_flagged():
    from tools.hints import IndexRegister

    rom = make_rom({0x8000: b"\xA5\x01\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    hints = Hints(index_registers=[IndexRegister(0x8001, "x", "obj")])
    assert validate(rom, hints, cm)[0].kind == "at_not_traced"


def test_index_registers_at_x8_instruction_flagged():
    from tools.hints import IndexRegister

    rom = make_rom({0x8000: b"\xEA\xEA\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    hints = Hints(index_registers=[IndexRegister(0x8001, "x", "obj")])
    assert [p.kind for p in validate(rom, hints, cm)] == ["index_at_x8"]
    wide = trace(rom, [Entry(0x8000, True, False)], Hints())
    assert validate(rom, hints, wide) == []


def _indexed(code, symbol="wram_weapon_energy", at=0x8000, ram=None):
    from tools.hints import IndexedBase
    from tools.symbols import Symbols

    rom = make_rom({0x8000: code + b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    symbols = Symbols(ram={0x7E1F87: "wram_weapon_energy"} if ram is None else ram, rom={0x018000: "some_routine"})
    return validate(rom, Hints(indexed_bases=[IndexedBase(at, symbol)]), cm, symbols)


def test_indexed_bases_clean():
    assert _indexed(b"\xBD\x85\x1F") == []
    assert _indexed(b"\xB9\x86\x1F") == []
    assert _indexed(b"\xBF\x85\x1F\x7E") == []


def test_indexed_bases_on_non_instruction_flagged():
    assert [p.kind for p in _indexed(b"\xBD\x85\x1F", at=0x8001)] == ["at_not_traced"]


def test_indexed_bases_on_non_indexed_instruction_flagged():
    assert [p.kind for p in _indexed(b"\xAD\x85\x1F")] == ["indexed_base_not_indexed"]
    assert [p.kind for p in _indexed(b"\xA5\x85")] == ["indexed_base_not_indexed"]


def test_indexed_bases_unknown_symbol_flagged():
    assert [p.kind for p in _indexed(b"\xBD\x85\x1F", symbol="wram_missing")] == ["indexed_base_unknown_symbol"]
    assert [p.kind for p in _indexed(b"\xBD\x85\x1F", symbol="some_routine")] == ["indexed_base_unknown_symbol"]


def test_indexed_bases_distance_limit():
    assert _indexed(b"\xBD\x88\x1E") == []
    assert [p.kind for p in _indexed(b"\xBD\x87\x1E")] == ["indexed_base_out_of_range"]
    assert _indexed(b"\xBD\x86\x20") == []
    assert [p.kind for p in _indexed(b"\xBD\x87\x20")] == ["indexed_base_out_of_range"]


def test_indexed_bases_without_symbols_skips_the_symbol_checks():
    from tools.hints import IndexedBase

    rom = make_rom({0x8000: b"\xBD\x85\x1F\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert validate(rom, Hints(indexed_bases=[IndexedBase(0x8000, "wram_missing")]), cm) == []


def _redundant_structs():
    from tools.structs import Field, SlotList, Struct

    return {"obj": Struct("obj", None, [Field("OBJ_STATE", 1, 1)], [SlotList(0x1628, 0x30, 16)])}


def _redundant_case(chunks, hints, x8=True):
    from tools.validate_hints import redundant_hints

    structs = _redundant_structs()
    cm = trace(make_rom(chunks), [Entry(0x8000, True, x8)], hints, structs=structs)
    return redundant_hints(cm, hints, structs)


def test_redundant_lists_hint_tracker_already_proves():
    from tools.hints import DirectPage, IndexRegister

    chunks = {0x8000: bytes.fromhex("F4A80B" "2B" "EA" "A2" "2816" "EA" "60")}
    hints = Hints(
        direct_pages=[DirectPage(0x8004, 0x0BA8, None)],
        index_registers=[IndexRegister(0x8008, "x", "obj")],
    )
    found = _redundant_case(chunks, hints, x8=False)
    assert [(p.kind, p.at) for p in found] == [("redundant_direct_page", 0x8004), ("redundant_index_register", 0x8008)]


def test_redundant_keeps_hint_the_tracker_needs():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8000, 0x0BA8, None)])
    assert _redundant_case({0x8000: b"\xEA\xEA\x60"}, hints) == []


def test_redundant_keeps_hint_needed_after_another_is_removed():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8000, 0x0BA8, None), DirectPage(0x8001, 0x0BA8, None)])
    found = _redundant_case({0x8000: b"\xEA\xEA\x60"}, hints)
    assert [(p.kind, p.at) for p in found] == [("redundant_direct_page", 0x8001)]


def test_redundant_does_not_change_the_hints_it_was_given():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8000, 0x0BA8, None), DirectPage(0x8001, 0x0BA8, None)])
    _redundant_case({0x8000: b"\xEA\xEA\x60"}, hints)
    assert len(hints.direct_pages) == 2


def _main_project(tmp_path, monkeypatch):
    import tools.validate_hints as vh
    from tools.hints import load_project_hints
    from tools.trace import trace_project

    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(
        'direct_pages:\n  - {at: "$00:8004", value: 2984}\n  - {at: "$00:9000", value: 2984}\n'
    )
    rom = make_rom({0xFFFC: b"\x00\x80", 0x8000: bytes.fromhex("F4A80B" "2B" "EA" "60")}, fill=0x01)
    monkeypatch.setattr(vh, "load_rom", lambda path: rom)
    monkeypatch.setattr(vh, "load_project_hints", lambda root: load_project_hints(str(tmp_path)))
    monkeypatch.setattr(vh, "trace_project", lambda rom, root: trace_project(rom, str(tmp_path)))
    monkeypatch.setattr(vh, "load_project_structs", lambda root: {})
    return vh


def test_default_output_unchanged_without_flag(tmp_path, monkeypatch, capsys):
    vh = _main_project(tmp_path, monkeypatch)
    monkeypatch.setattr("sys.argv", ["validate_hints"])
    with pytest.raises(SystemExit) as exit_info:
        vh.main()
    assert exit_info.value.code == 1
    assert capsys.readouterr().out == "at_not_traced $00:9000: no traced instruction at the hint site\n"


def test_main_with_redundant_flag_lists_hints(tmp_path, monkeypatch, capsys):
    vh = _main_project(tmp_path, monkeypatch)
    monkeypatch.setattr("sys.argv", ["validate_hints", "--redundant"])
    with pytest.raises(SystemExit) as exit_info:
        vh.main()
    assert exit_info.value.code == 0
    assert capsys.readouterr().out == "redundant_direct_page $00:8004: the tracker already computes 2984 without it\n"


def test_data_pointer_pair_with_another_bank_than_expected_is_reported():
    good = Hints(data_pointer_pairs=[DataPointerPair(0x8000, 0x8003, 0x05)])
    bad = Hints(data_pointer_pairs=[DataPointerPair(0x8000, 0x8003, 0x06)])
    assert _pointer_case(PAIR_CHUNKS, good, x8=False) == []
    problems = _pointer_case(PAIR_CHUNKS, bad, x8=False)
    assert [p.kind for p in problems] == ["data_pointer_bank"]
    assert "$85" in problems[0].detail and "$06" in problems[0].detail
