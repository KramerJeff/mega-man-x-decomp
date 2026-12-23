import pytest

from tests.helpers import assemble, make_rom
from tools.decode import decode
from tools.emit import emit
from tools.extract_assets import Asset, extract
from tools.opcodes import OPCODES
from tools.rom import pc_to_snes, snes_to_pc
from tools.symbols import Symbols
from tools.hints import CodePointer, CodePointerHalves, CodeTable, DataPointer, DataPointerPair, DataTable, JumpTable, LongDataTable, RecordPointers
from tools.trace import CodeMap, Entry, Hints, TableUse, trace


def _build(rom, cm, tmp_path):
    emit(rom, cm, Symbols(), tmp_path)
    return assemble(tmp_path / "main.asm")


def test_all_data_roundtrips(tmp_path):
    rom = make_rom({0x8000: b"\x01\x02\x03"})
    emit(rom, CodeMap.empty(), Symbols(), tmp_path)
    assert assemble(tmp_path / "main.asm") == rom


def test_code_roundtrips(tmp_path):
    rom = make_rom({0x8000: b"\xC2\x20\xA9\x00\x10\x60"})
    emit(rom, trace(rom, [Entry(0x8000, True, True)], Hints()), Symbols(), tmp_path)
    assert assemble(tmp_path / "main.asm") == rom


def test_code_is_text_not_db(tmp_path):
    rom = make_rom({0x8000: b"\x22\x56\x34\x12"})
    emit(rom, trace(rom, [Entry(0x8000, True, True)], Hints()), Symbols(), tmp_path)
    assert "jsl.l $123456" in (tmp_path / "bank_00.asm").read_text().lower()


def test_main_and_bank_files(tmp_path):
    rom = make_rom({}, size=0x180000)
    emit(rom, CodeMap.empty(), Symbols(), tmp_path)
    main = (tmp_path / "main.asm").read_text().splitlines()
    assert main[0] == "lorom"
    assert len([l for l in main if l.startswith("incsrc")]) == 48
    assert (tmp_path / "bank_2F.asm").read_text().splitlines()[0] == "org $2F8000"
    assert not (tmp_path / "bank_30.asm").exists()


def test_db_lines_hold_at_most_16_bytes(tmp_path):
    rom = make_rom({0x8000: bytes(range(40))})
    emit(rom, CodeMap.empty(), Symbols(), tmp_path)
    lines = [l for l in (tmp_path / "bank_00.asm").read_text().splitlines() if l.startswith("db")]
    assert all(len(l[3:].split(",")) <= 16 for l in lines)
    assert lines[0] == "db " + ",".join(f"${b:02X}" for b in range(16))


def test_label_breaks_db_and_uses_auto_name(tmp_path):
    rom = make_rom({0x8000: b"\xEA\xEA\x60"})
    cm = trace(rom, [Entry(0x8001, True, True)], Hints())
    emit(rom, cm, Symbols(), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "code_008001:" in text
    assert text.index("db $EA") < text.index("code_008001:")
    assert assemble(tmp_path / "main.asm") == rom


def test_label_inside_instruction_is_dropped_and_overlap_skipped(tmp_path):
    rom = make_rom({0x8000: b"\xA9\x00\x10\x60"})
    cm = trace(rom, [Entry(0x8000, False, True)], Hints())
    cm.labels.add(0x8001)
    cm.instrs[0x8001] = decode(rom, snes_to_pc(0x8001), 0x8001, True, True)
    cm.flags[0x8001] = (True, True)
    result = emit(rom, cm, Symbols(), tmp_path)
    assert "code_008001" not in (tmp_path / "bank_00.asm").read_text()
    assert result.skipped == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_symbol_name_is_used(tmp_path):
    class Named(Symbols):
        def name_for(self, addr):
            return "my_start" if addr == 0x8000 else None

    rom = make_rom({0x8000: b"\x60"})
    emit(rom, trace(rom, [Entry(0x8000, True, True)], Hints()), Named(), tmp_path)
    assert "my_start:" in (tmp_path / "bank_00.asm").read_text()


def test_every_opcode_roundtrips(tmp_path):
    cases = []
    for op in range(256):
        mode = OPCODES[op][1]
        if mode == "immediate_m":
            cases += [(op, True, True), (op, False, True)]
        elif mode == "immediate_x":
            cases += [(op, True, True), (op, True, False)]
        else:
            cases.append((op, True, True))
    chunks = {}
    placed = []
    for i, (op, m8, x8) in enumerate(cases):
        addr = 0x8000 + i * 8
        chunks[addr] = bytes([op, 0x12, 0x34, 0x56])
        placed.append((addr, m8, x8))
    rom = make_rom(chunks)
    cm = CodeMap.empty()
    for addr, m8, x8 in placed:
        cm.instrs[addr] = decode(rom, snes_to_pc(addr), addr, m8, x8)
        cm.flags[addr] = (m8, x8)
    result = emit(rom, cm, Symbols(), tmp_path)
    assert result.skipped == 0
    built = assemble(tmp_path / "main.asm")
    assert built == rom


def test_symbol_at_non_label_instruction_gets_label(tmp_path):
    rom = make_rom({0x8000: b"\xEA\xEA\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    sym = Symbols(rom={0x8001: "second_nop"})
    result = emit(rom, cm, sym, tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "second_nop:" in text
    assert result.unplaced == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_symbols_on_data_or_mid_instruction_are_unplaced(tmp_path):
    rom = make_rom({0x8000: b"\xAD\x34\x12\x60", 0x8010: b"\x01\x02"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    sym = Symbols(rom={0x8001: "mid", 0x8010: "on_data", 0x8000: "start"})
    result = emit(rom, cm, sym, tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "start:" in text
    assert "mid:" not in text and "on_data:" not in text
    assert result.unplaced == 2


def test_raw_branches_counts_branch_to_non_start(tmp_path):
    rom = make_rom({0x8000: b"\xF0\x01\xA9\x01\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    result = emit(rom, cm, Symbols(), tmp_path)
    assert result.raw_branches == 1


def test_inline_args_emit_as_db_and_roundtrip(tmp_path):
    rom = make_rom({0x8000: b"\x20\x10\x80\x34\x12\x60", 0x8010: b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(inline_args={0x8010: 2}))
    emit(rom, cm, Symbols(), tmp_path)
    assert "db $34,$12" in (tmp_path / "bank_00.asm").read_text().lower()
    assert assemble(tmp_path / "main.asm") == rom


def test_inline_range_overrides_decoded_instruction(tmp_path):
    rom = make_rom({0x8000: b"\x20\x10\x80\x34\x12\x60", 0x8010: b"\x60", 0x9000: b"\x4C\x00\x80"})
    cm = trace(rom, [Entry(0x8003, True, True), Entry(0x9000, True, True)], Hints(inline_args={0x8010: 2}))
    out = emit(rom, cm, Symbols(), tmp_path)
    assert out.skipped == 1
    assert "db $34,$12" in (tmp_path / "bank_00.asm").read_text().lower()
    assert assemble(tmp_path / "main.asm") == rom


def _jump_rom(chunks, entry=0x8000):
    rom = make_rom(chunks)
    return rom, trace(rom, [Entry(entry, True, True)], Hints())


def test_jsr_to_placed_start_uses_label(tmp_path):
    rom, cm = _jump_rom({0x8000: b"\x20\x10\x80\x60", 0x8010: b"\x60"})
    result = emit(rom, cm, Symbols(), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "jsr.w code_008010" in text
    assert "code_008010:" in text
    assert result.raw_jumps == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_jmp_to_placed_start_uses_label(tmp_path):
    rom, cm = _jump_rom({0x8000: b"\x4C\x10\x80", 0x8010: b"\x60"})
    emit(rom, cm, Symbols(), tmp_path)
    assert "jmp.w code_008010" in (tmp_path / "bank_00.asm").read_text()
    assert assemble(tmp_path / "main.asm") == rom


def test_jsl_mirror_bank_keeps_bit_23(tmp_path):
    rom, cm = _jump_rom({0x8000: b"\x22\x71\xB0\x80\x60", 0xB071: b"\x60"})
    emit(rom, cm, Symbols(), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "jsl.l code_00B071|$800000" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_jsl_to_low_bank_has_no_mirror_suffix(tmp_path):
    rom, cm = _jump_rom({0x8000: b"\x22\x00\xC0\x01\x60", 0x01C000: b"\x60"})
    emit(rom, cm, Symbols(), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "jsl.l code_01C000\n" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_jml_to_placed_start_uses_label(tmp_path):
    rom, cm = _jump_rom({0x8000: b"\x5C\x00\xC0\x01", 0x01C000: b"\x60"})
    emit(rom, cm, Symbols(), tmp_path)
    assert "jml.l code_01C000" in (tmp_path / "bank_00.asm").read_text()
    assert assemble(tmp_path / "main.asm") == rom


def _mid_rom():
    rom = make_rom({0x8000: b"\x20\x11\x80\x60", 0x8010: b"\xA9\x00\x10\x60"})
    cm = CodeMap.empty()
    for addr in (0x8000, 0x8010):
        cm.instrs[addr] = decode(rom, snes_to_pc(addr), addr, True, False)
        cm.flags[addr] = (True, False)
    return rom, cm


def test_jsr_into_mid_instruction_uses_label_offset(tmp_path):
    rom, cm = _mid_rom()
    result = emit(rom, cm, Symbols(), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "jsr.w code_008010+1" in text and "code_008010:" in text
    assert result.raw_jumps == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_jsl_into_mid_instruction_in_mirror_uses_label_offset(tmp_path):
    rom = make_rom({0x8000: b"\x22\x11\x80\x80\x60", 0x8010: b"\xA9\x00\x10\x60"})
    cm = CodeMap.empty()
    for addr in (0x8000, 0x8010):
        cm.instrs[addr] = decode(rom, snes_to_pc(addr), addr, True, False)
        cm.flags[addr] = (True, False)
    result = emit(rom, cm, Symbols(), tmp_path)
    assert "code_008010+1|$800000" in (tmp_path / "bank_00.asm").read_text()
    assert result.raw_jumps == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_jump_outside_any_instruction_stays_raw(tmp_path):
    rom = make_rom({0x8000: b"\x20\x00\x90\x60"})
    cm = CodeMap.empty()
    cm.instrs[0x8000] = decode(rom, snes_to_pc(0x8000), 0x8000, True, False)
    cm.flags[0x8000] = (True, False)
    result = emit(rom, cm, Symbols(), tmp_path)
    assert "jsr.w $9000" in (tmp_path / "bank_00.asm").read_text()
    assert result.raw_jumps == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_skipped_table_entries_count_as_raw(tmp_path):
    rom = make_rom({0x8000: b"\x60\x60\x60\x60"})
    cm = CodeMap.empty()
    for addr in (0x8000, 0x8001):
        cm.instrs[addr] = decode(rom, snes_to_pc(addr), addr, True, True)
        cm.flags[addr] = (True, True)
    cm.tables[0x8000] = TableUse(0x8000, 2, 2, False, 0, "code")
    result = emit(rom, cm, Symbols(), tmp_path)
    assert result.tables_skipped == 1
    assert result.raw_table_words == 2


def test_split_stages_agree_with_emit(tmp_path):
    from tools.emit import _place, _select_tables

    chunks = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x20\x80\x21\x80", 0x8020: b"\xA9\x00\x10\x60"}
    rom = make_rom(chunks)
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=2, bank=0x00)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    placed = _place(rom, cm, Symbols())
    tables = _select_tables(rom, cm, placed)
    result = emit(rom, cm, Symbols(), tmp_path)
    assert result.tables_written == 1 and len(tables.items) == 2
    assert assemble(tmp_path / "main.asm") == rom


def _table_text(tmp_path, chunks, hints):
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    result = emit(rom, cm, Symbols(), tmp_path)
    return rom, result, (tmp_path / "bank_00.asm").read_text()


def test_jump_table_written_as_dw_labels(tmp_path):
    chunks = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x20\x80\x30\x80", 0x8020: b"\x60", 0x8030: b"\x60"}
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=2, bank=0x00)])
    rom, result, text = _table_text(tmp_path, chunks, hints)
    assert "dw code_008020" in text and "dw code_008030" in text
    assert result.tables_written == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_long_code_table_written_as_dl(tmp_path):
    chunks = {0x8000: b"\x60", 0x8010: b"\x00\xC0\x01", 0x01C000: b"\x60"}
    hints = Hints(code_tables=[CodeTable(table=0x8010, count=1, bank=0x01, m8=True, x8=True, long=True)])
    rom, result, text = _table_text(tmp_path, chunks, hints)
    assert "dl code_01C000" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_table_word_into_other_bank_masked(tmp_path):
    chunks = {0x8000: b"\x60", 0x8010: b"\x00\x80", 0x018000: b"\x60"}
    hints = Hints(code_tables=[CodeTable(table=0x8010, count=1, bank=0x01, m8=True, x8=True)])
    rom, result, text = _table_text(tmp_path, chunks, hints)
    assert "dw code_018000&$FFFF" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_table_entry_not_a_start_stays_number(tmp_path):
    chunks = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x20\x80\x21\x80", 0x8020: b"\xA9\x00\x10\x60"}
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=2, bank=0x00)])
    rom, result, text = _table_text(tmp_path, chunks, hints)
    assert "dw $8021" in text and "dw code_008020" in text
    assert result.raw_table_words == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_strided_table_keeps_gap_bytes(tmp_path):
    chunks = {0x8000: b"\x60", 0x8010: b"\x00\x90\xAA\x00\xA0\xBB", 0x9000: b"\x60", 0xA000: b"\x60"}
    hints = Hints(code_tables=[CodeTable(table=0x8010, count=2, bank=0x00, m8=True, x8=True, stride=3)])
    rom, result, text = _table_text(tmp_path, chunks, hints)
    assert "dw code_009000" in text and "dw code_00A000" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_table_overlapping_placed_code_falls_back(tmp_path):
    rom = make_rom({0x8000: b"\x60\x60\x60\x60"})
    cm = CodeMap.empty()
    for addr in (0x8000, 0x8001):
        cm.instrs[addr] = decode(rom, snes_to_pc(addr), addr, True, True)
        cm.flags[addr] = (True, True)
    cm.tables[0x8000] = TableUse(0x8000, 2, 2, False, 0, "code")
    result = emit(rom, cm, Symbols(), tmp_path)
    assert result.tables_written == 0 and result.tables_skipped == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_code_pointer_immediate_uses_label(tmp_path):
    chunks = {0x8000: b"\xA9\x2C\x85\x60", 0x852C: b"\x60"}
    hints = Hints(code_pointers=[CodePointer(at=0x8000, bank=0x00, m8=True, x8=True)])
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, False, True)], hints)
    result = emit(rom, cm, Symbols(), tmp_path)
    assert "lda.w #code_00852C" in (tmp_path / "bank_00.asm").read_text()
    assert result.code_pointers_labelled == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_table_in_low_half_or_crossing_bank_is_skipped(tmp_path):
    rom = make_rom({0x8000: b"\x60", 0xFFFF: b"\x00\x80"}, size=0x10000)
    cm = CodeMap.empty()
    cm.tables[0xFFFF] = TableUse(0xFFFF, 1, 2, False, 0, "code")
    result = emit(rom, cm, Symbols(), tmp_path)
    assert result.tables_written == 0 and result.tables_skipped == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_misaligned_overlapping_table_is_skipped(tmp_path):
    rom = make_rom({0x8000: b"\x60", 0x8010: b"\x00\x90\x00\xA0", 0x9000: b"\x60", 0xA000: b"\x60"})
    cm = CodeMap.empty()
    cm.tables[0x8010] = TableUse(0x8010, 2, 2, False, 0, "code")
    cm.tables[0x8011] = TableUse(0x8011, 1, 2, False, 0, "code")
    result = emit(rom, cm, Symbols(), tmp_path)
    assert result.tables_skipped == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_same_alignment_duplicate_table_is_not_skipped(tmp_path):
    rom = make_rom({0x8000: b"\x60", 0x8010: b"\x00\x90", 0x9000: b"\x60"})
    cm = CodeMap.empty()
    cm.tables[0x8010] = TableUse(0x8010, 1, 2, False, 0, "code")
    cm.tables[0x8011] = TableUse(0x8010, 1, 2, False, 0, "jump")
    result = emit(rom, cm, Symbols(), tmp_path)
    assert result.tables_skipped == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_long_table_entry_with_bit_23_keeps_mirror(tmp_path):
    chunks = {0x8000: b"\x60", 0x8010: b"\x00\xC0\x81", 0x01C000: b"\x60"}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x01C000, True, True)], Hints())
    cm.tables[0x8010] = TableUse(0x8010, 1, 3, True, 0x01, "code")
    emit(rom, cm, Symbols(), tmp_path)
    assert "dl code_01C000|$800000" in (tmp_path / "bank_00.asm").read_text()
    assert assemble(tmp_path / "main.asm") == rom


def test_eight_bit_code_pointer_immediate_stays_numeric(tmp_path):
    chunks = {0x8000: b"\xA9\x2C\x85\x60", 0x852C: b"\x60"}
    hints = Hints(code_pointers=[CodePointer(at=0x8000, bank=0x00, m8=True, x8=True)])
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    result = emit(rom, cm, Symbols(), tmp_path)
    assert result.code_pointers_labelled == 0
    assert "lda.b #$2C" in (tmp_path / "bank_00.asm").read_text()
    assert assemble(tmp_path / "main.asm") == rom


def _data_build(tmp_path, chunks, db, entries=(0x8000,), bank_file="bank_00.asm", hints=None):
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(e, True, True) for e in entries], hints or Hints())
    cm.data_bank = {a: db for a in cm.instrs}
    result = emit(rom, cm, Symbols(), tmp_path)
    return rom, result, (tmp_path / bank_file).read_text()


def test_lda_abs_x_into_rom_data_labelled(tmp_path):
    rom, result, text = _data_build(
        tmp_path, {0x018000: b"\xBD\x00\xA0\x60", 0x01A000: b"\x11\x22\x33"}, 0x01, (0x018000,), "bank_01.asm"
    )
    assert "lda.w data_01A000,x" in text and "data_01A000:" in text
    assert result.raw_data_refs == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_long_read_mirror_bank(tmp_path):
    rom, result, text = _data_build(
        tmp_path, {0x018000: b"\xAF\x00\xA0\x81\x60", 0x01A000: b"\x11\x22"}, 0x01, (0x018000,), "bank_01.asm"
    )
    assert "lda.l data_01A000|$800000" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_data_label_splits_db_line(tmp_path):
    rom, result, text = _data_build(
        tmp_path,
        {0x018000: b"\xBD\x03\xA0\x60", 0x01A000: b"\x01\x02\x03\x04\x05\x06"},
        0x01,
        (0x018000,),
        "bank_01.asm",
    )
    assert "data_01A003:" in text
    lines = text.splitlines()
    at = lines.index("data_01A003:")
    assert lines[at - 1].endswith(",$01,$02,$03") and lines[at + 1].startswith("db $04,$05,$06")
    assert assemble(tmp_path / "main.asm") == rom


def test_data_ref_inside_instruction_uses_code_offset(tmp_path):
    rom, result, text = _data_build(
        tmp_path,
        {0x018000: b"\xAD\x11\x80\x60", 0x018010: b"\xA9\x55\x60"},
        0x01,
        (0x018000, 0x018010),
        "bank_01.asm",
    )
    assert "code_018010+1" in text and "data_018011" not in text
    assert assemble(tmp_path / "main.asm") == rom


def test_unknown_db_stays_number(tmp_path):
    rom, result, text = _data_build(tmp_path, {0x8000: b"\xBD\x00\xA0\x60"}, None)
    assert "lda.w $A000,x" in text and result.raw_data_refs == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_wram_operand_untouched(tmp_path):
    rom, result, text = _data_build(tmp_path, {0x8000: b"\xAD\x80\x1F\x60"}, 0x00)
    assert "lda.w $1F80" in text
    assert result.raw_data_refs == 0
    rom2, result2, text2 = _data_build(tmp_path / "w", {0x8000: b"\xAD\x00\x90\x60"}, 0x7E)
    assert "lda.w $9000" in text2 and result2.raw_data_refs == 0


def test_cross_bank_word_reference_masked(tmp_path):
    rom, result, text = _data_build(
        tmp_path, {0x8000: b"\xAD\x00\x80\x60", 0x018000: b"\x11\x22"}, 0x01
    )
    assert "lda.w data_018000&$FFFF" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_read_inside_a_jump_table_entry_is_the_table_plus_an_offset(tmp_path):
    chunks = {
        0x8000: b"\x7C\x10\x80\xAD\x11\x80\x60",
        0x8010: b"\x20\x80\x30\x80",
        0x8020: b"\x60",
        0x8030: b"\x60",
    }
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=2, bank=0x00)])
    rom, result, text = _data_build(tmp_path, chunks, 0x00, (0x8000, 0x8003), hints=hints)
    assert "lda.w jtbl_008010+1" in text and result.raw_data_refs == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_jsr_and_pea_are_not_data_refs(tmp_path):
    rom, result, text = _data_build(tmp_path, {0x8000: b"\xF4\x00\xA0\x60"}, 0x00)
    assert "pea.w $A000" in text and result.raw_data_refs == 0


def _indirect_rom(chunks, entries=(0x8000,), tables=()):
    rom = make_rom(chunks)
    cm = CodeMap.empty()
    for addr in entries:
        cm.instrs[addr] = decode(rom, snes_to_pc(addr), addr, True, True)
        cm.flags[addr] = (True, True)
    for use in tables:
        cm.tables[use.table] = use
    return rom, cm


def test_indirect_jump_operand_labelled(tmp_path):
    chunks = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x20\x80\x30\x80", 0x8020: b"\x60", 0x8030: b"\x60"}
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=2, bank=0x00)])
    rom, result, text = _table_text(tmp_path, chunks, hints)
    assert "jmp.w (jtbl_008010,x)" in text
    assert text.index("jtbl_008010:") < text.index("dw code_008020")
    assert result.raw_indirect == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_indirect_jsr_in_bank_one_labelled(tmp_path):
    rom, cm = _indirect_rom(
        {0x018000: b"\xFC\x10\x80", 0x018010: b"\x20\x80\x30\x80", 0x018020: b"\x60", 0x018030: b"\x60"},
        (0x018000, 0x018020, 0x018030),
        [TableUse(0x018010, 2, 2, False, 0x01, "jump")],
    )
    result = emit(rom, cm, Symbols(), tmp_path)
    text = (tmp_path / "bank_01.asm").read_text()
    assert "jsr.w (jtbl_018010,x)" in text
    assert result.raw_indirect == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_indirect_jump_uses_existing_symbol_name(tmp_path):
    class Named(Symbols):
        def name_for(self, addr):
            return "my_table" if addr == 0x8010 else None

    rom, cm = _indirect_rom(
        {0x8000: b"\x7C\x10\x80", 0x8010: b"\x20\x80", 0x8020: b"\x60"},
        (0x8000, 0x8020),
        [TableUse(0x8010, 1, 2, False, 0, "jump")],
    )
    emit(rom, cm, Named(), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "jmp.w (my_table,x)" in text and "data_008010" not in text
    assert assemble(tmp_path / "main.asm") == rom


def test_indirect_jump_table_inside_code_uses_offset(tmp_path):
    rom, cm = _indirect_rom(
        {0x8000: b"\x7C\x11\x80", 0x8010: b"\xA9\x00\x90\x60", 0x9000: b"\x60"},
        (0x8000, 0x8010),
        [TableUse(0x8011, 1, 2, False, 0, "jump")],
    )
    result = emit(rom, cm, Symbols(), tmp_path)
    assert "jmp.w (code_008010+1,x)" in (tmp_path / "bank_00.asm").read_text()
    assert result.raw_indirect == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_unrecorded_direct_page_indirect_stays_number(tmp_path):
    rom, cm = _indirect_rom({0x8000: b"\x7C\x32\x00\x60"})
    result = emit(rom, cm, Symbols(), tmp_path)
    assert "jmp.w ($0032,x)" in (tmp_path / "bank_00.asm").read_text()
    assert result.raw_indirect == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_unrecorded_rom_range_indirect_counts_raw(tmp_path):
    rom, cm = _indirect_rom({0x8000: b"\x7C\x00\x90\x60"})
    result = emit(rom, cm, Symbols(), tmp_path)
    assert "jmp.w ($9000,x)" in (tmp_path / "bank_00.asm").read_text()
    assert result.raw_indirect == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_check_build_prints_raw_indirect(real_check, capsys):
    from tools.check_build import check

    check(result=real_check.build)
    assert "raw indirect:" in capsys.readouterr().out


def test_data_bank_fe_is_rom_not_wram(tmp_path):
    rom, result, text = _data_build(tmp_path, {0x8000: b"\xAD\x00\x90\x60"}, 0xFE)
    assert "lda.w $9000" in text and result.raw_data_refs == 1
    rom2, result2, text2 = _data_build(tmp_path / "f", {0x8000: b"\xAD\x00\x90\x60"}, 0x7F)
    assert result2.raw_data_refs == 0


def test_data_target_with_symbol_name_uses_it(tmp_path):
    class Named(Symbols):
        def name_for(self, addr):
            return "my_data" if addr == 0x01A000 else None

    rom = make_rom({0x018000: b"\xBD\x00\xA0\x60", 0x01A000: b"\x11\x22"})
    cm = trace(rom, [Entry(0x018000, True, True)], Hints())
    cm.data_bank = {a: 0x01 for a in cm.instrs}
    emit(rom, cm, Named(), tmp_path)
    text = (tmp_path / "bank_01.asm").read_text()
    assert "lda.w my_data,x" in text and "my_data:" in text and "data_01A000" not in text
    assert assemble(tmp_path / "main.asm") == rom


def test_jump_table_label_named_jtbl(tmp_path):
    chunks = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x20\x80\x30\x80", 0x8020: b"\x60", 0x8030: b"\x60"}
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=2, bank=0x00)])
    rom, result, text = _table_text(tmp_path, chunks, hints)
    assert "jmp.w (jtbl_008010,x)" in text and "jtbl_008010:" in text and "data_008010" not in text
    assert assemble(tmp_path / "main.asm") == rom


def test_jump_table_also_data_target_keeps_data_name(tmp_path):
    chunks = {
        0x8000: b"\xFC\x10\x80\xBD\x10\x80\x60",
        0x8010: b"\x20\x80\x30\x80",
        0x8020: b"\x60",
        0x8030: b"\x60",
    }
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(jump_tables=[JumpTable(0x8000, 0x8010, 2, 0)]))
    cm.data_bank = {a: 0x00 for a in cm.instrs}
    emit(rom, cm, Symbols(), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "data_008010:" in text and "jtbl_008010" not in text
    assert assemble(tmp_path / "main.asm") == rom


def _asset_rom():
    return make_rom({0x8000: b"\xEA\x60", 0x018010: bytes(range(1, 33)), 0x018040: b"\xEA\x60"})


def test_asset_written_as_incbin(tmp_path):
    rom = _asset_rom()
    assets = [Asset("font", 0x018010, 32, "graphics")]
    out = tmp_path / "asm"
    extract(rom, assets, str(tmp_path / "assets"))
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x018040, True, True)], Hints())
    emit(rom, cm, Symbols(), out, assets)
    text = (out / "bank_01.asm").read_text()
    assert 'incbin "../assets/font.bin"' in text
    assert "$01,$02" not in text
    assert assemble(out / "main.asm") == rom


def test_asset_over_code_refused(tmp_path):
    rom = _asset_rom()
    cm = trace(rom, [Entry(0x018018, True, True)], Hints())
    with pytest.raises(ValueError, match="font"):
        emit(rom, cm, Symbols(), tmp_path, [Asset("font", 0x018010, 32, "graphics")])


def test_asset_over_label_refused(tmp_path):
    rom = _asset_rom()
    cm = trace(rom, [Entry(0x018040, True, True)], Hints())
    symbols = Symbols({0x018040: "tail_code"}, {}, {})
    with pytest.raises(ValueError, match="font"):
        emit(rom, cm, symbols, tmp_path, [Asset("font", 0x018030, 0x20, "graphics")])


def test_asset_starting_on_label_refused(tmp_path):
    rom = _asset_rom()
    cm = trace(rom, [Entry(0x018010, True, True)], Hints())
    with pytest.raises(ValueError, match="font"):
        emit(rom, cm, Symbols(), tmp_path, [Asset("font", 0x018010, 4, "graphics")])


def test_asset_over_table_entry_refused(tmp_path):
    rom = make_rom({0x8000: b"\x7C\x20\x80", 0x8020: b"\x30\x80", 0x8030: b"\x60"})
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8020, count=1, bank=0x00)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    with pytest.raises(ValueError, match="font"):
        emit(rom, cm, Symbols(), tmp_path, [Asset("font", 0x8020, 2, "graphics")])


DRIVER_PAYLOAD = (
    b"\xE8\x05"
    b"\xD0\x0C"
    b"\x3F\x10\x04"
    b"\x6F"
    b"\xAA\xBB\xCC\xDD\xEE\xFF\x11\x22"
    b"\x00\x6F"
)


def _driver_rom(payload=DRIVER_PAYLOAD, extra=None):
    chunks = {0x018008: b"\x00\x00\x00\x00", 0x01800C: b"\x10\x00\x00\x04", 0x018010: payload}
    chunks.update(extra or {})
    return make_rom(chunks)


def _driver(length=None, **fields):
    from tools.spc_trace import SpcBlock

    base = dict(name="driver", rom=0x018010, aram=0x0400, length=len(DRIVER_PAYLOAD), kind="driver", entry=0x0400)
    base.update(fields)
    if length is not None:
        base["length"] = length
    return SpcBlock(**base)


def _emit_spc(rom, tmp_path, blocks, cm=None, symbols=None, assets=()):
    cm = cm or CodeMap.empty()
    emitted = emit(rom, cm, symbols or Symbols(), tmp_path, assets, blocks)
    return emitted, (tmp_path / "bank_01.asm").read_text()


def test_driver_block_written_as_spc700(tmp_path):
    rom = _driver_rom()
    emitted, text = _emit_spc(rom, tmp_path, [_driver()])
    assert "arch spc700" in text and "base $0400" in text and "base off" in text
    assert text.index("arch spc700") < text.index("base $0400") < text.index("base off") < text.rindex("arch 65816")
    assert "mov a,#$05" in text
    assert emitted.spc_code_bytes == 10
    assert assemble(tmp_path / "main.asm") == rom


def test_spc_branch_inside_block_uses_label(tmp_path):
    rom = _driver_rom()
    _, text = _emit_spc(rom, tmp_path, [_driver()])
    assert "bne spc_0410" in text and "spc_0410:" in text and "call spc_0410" in text
    assert "spc_0400:" in text


def test_spc_branch_outside_block_stays_raw(tmp_path):
    payload = b"\xD0\x7E\x6F"
    rom = _driver_rom(payload)
    emitted, text = _emit_spc(rom, tmp_path, [_driver(length=3)])
    assert emitted.spc_raw_branches == 1
    assert "bne $0480" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_block_header_bytes_stay_db(tmp_path):
    rom = _driver_rom()
    _, text = _emit_spc(rom, tmp_path, [_driver()])
    assert "$10,$00,$00,$04\narch spc700" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_code_after_driver_block_assembles_in_place(tmp_path):
    rom = _driver_rom(extra={0x018040: b"\xEA\x60"})
    cm = trace(rom, [Entry(0x018040, True, True)], Hints())
    _, text = _emit_spc(rom, tmp_path, [_driver()], cm)
    assert assemble(tmp_path / "main.asm") == rom


def test_data_bytes_stay_db_inside_block(tmp_path):
    rom = _driver_rom()
    _, text = _emit_spc(rom, tmp_path, [_driver()])
    assert "db $AA,$BB,$CC,$DD,$EE,$FF,$11,$22" in text


def test_data_address_gets_label(tmp_path):
    rom = _driver_rom()
    _, text = _emit_spc(rom, tmp_path, [_driver(data=(0x0408,))])
    assert "spc_0408:" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_code_table_written_as_dw_labels(tmp_path):
    payload = b"\x6F\x05\x04\x06\x04\x6F\x6F"
    rom = _driver_rom(payload)
    emitted, text = _emit_spc(rom, tmp_path, [_driver(length=7, code_tables=((0x0401, 2),))])
    assert "spc_0401:" in text
    assert "dw spc_0405" in text and "dw spc_0406" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_non_driver_block_stays_db(tmp_path):
    rom = _driver_rom()
    _, text = _emit_spc(rom, tmp_path, [_driver(kind="data")])
    assert "arch spc700" not in text


def test_instruction_inside_driver_block_refused(tmp_path):
    rom = _driver_rom()
    cm = trace(rom, [Entry(0x018014, True, True)], Hints())
    with pytest.raises(ValueError, match="driver"):
        _emit_spc(rom, tmp_path, [_driver()], cm)


def test_asset_overlapping_driver_refused(tmp_path):
    rom = _driver_rom()
    with pytest.raises(ValueError, match="driver"):
        _emit_spc(rom, tmp_path, [_driver()], assets=[Asset("font", 0x018018, 4, "graphics")])


def test_two_drivers_with_same_labels_refused(tmp_path):
    rom = _driver_rom(extra={0x018040: DRIVER_PAYLOAD})
    other = _driver(name="driver_two", rom=0x018040)
    with pytest.raises(ValueError, match="spc_0400"):
        _emit_spc(rom, tmp_path, [_driver(), other])


def test_driver_crossing_bank_refused(tmp_path):
    rom = _driver_rom()
    with pytest.raises(ValueError, match="bank"):
        _emit_spc(rom, tmp_path, [_driver(rom=0x01FFFE, length=8)])


def _vector_rom():
    return make_rom({0x8000: b"\xEA\x60", 0xFFFC: b"\x00\x80", 0xFFFE: b"\xFF\xFF", 0xFFC0: b"HEADER"})


def test_reset_vector_written_as_label(tmp_path):
    rom = _vector_rom()
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    emit(rom, cm, Symbols({0x8000: "reset"}, {}, {}), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "dw reset" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_unused_vector_stays_number(tmp_path):
    rom = _vector_rom()
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    emit(rom, cm, Symbols({0x8000: "reset"}, {}, {}), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "db $FF,$FF" in text and "dw $FFFF" not in text
    assert "rom_header:" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_vector_not_pointing_at_code_stays_number(tmp_path):
    rom = _vector_rom()
    emit(rom, CodeMap.empty(), Symbols(), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "dw code_" not in text and "dw reset" not in text
    assert assemble(tmp_path / "main.asm") == rom


def test_mirror_40_long_read_labelled(tmp_path):
    rom = make_rom({0x8000: b"\xEA\x60", 0x018000: b"\xDF\x00\x80\x40\x60"})
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x018000, True, True)], Hints())
    written = emit(rom, cm, Symbols({0x8000: "reset"}, {}, {}), tmp_path)
    text = (tmp_path / "bank_01.asm").read_text()
    assert "cmp.l reset|$400000,x" in text and written.raw_data_refs == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_mirror_40_long_read_into_data_gets_data_label(tmp_path):
    rom = make_rom({0x8000: b"\xEA\x60\x11\x22", 0x018000: b"\xCF\x02\x80\x40\x60"})
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x018000, True, True)], Hints())
    written = emit(rom, cm, Symbols(), tmp_path)
    text = (tmp_path / "bank_01.asm").read_text()
    assert "data_008002|$400000" in text and written.raw_data_refs == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_asset_over_unplaced_symbol_refused(tmp_path):
    rom = _asset_rom()
    symbols = Symbols({0x018020: "lost_name"}, {}, {})
    with pytest.raises(ValueError, match="lost_name"):
        emit(rom, CodeMap.empty(), symbols, tmp_path, [Asset("font", 0x018010, 32, "graphics")])


def test_driver_over_unplaced_symbol_refused(tmp_path):
    rom = _driver_rom()
    symbols = Symbols({0x018014: "lost_name"}, {}, {})
    with pytest.raises(ValueError, match="lost_name"):
        _emit_spc(rom, tmp_path, [_driver()], symbols=symbols)


def test_data_address_outside_block_refused(tmp_path):
    with pytest.raises(ValueError, match="0900"):
        _emit_spc(_driver_rom(), tmp_path, [_driver(data=(0x0900,))])


def test_data_address_inside_instruction_refused(tmp_path):
    with pytest.raises(ValueError, match="0405"):
        _emit_spc(_driver_rom(), tmp_path, [_driver(data=(0x0405,))])


def test_data_address_inside_code_table_refused(tmp_path):
    payload = b"\x6F\x05\x04\x06\x04\x6F\x6F"
    with pytest.raises(ValueError, match="0402"):
        _emit_spc(_driver_rom(payload), tmp_path, [_driver(length=7, code_tables=((0x0401, 2),), data=(0x0402,))])


def test_emitted_data_name_not_counted_unplaced(tmp_path):
    symbols = Symbols(rom={0x8010: "my_data"})
    rom = make_rom({0x8000: b"\xBD\x10\x80\x60", 0x8010: b"\x11\x22"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.data_bank = {a: 0x00 for a in cm.instrs}
    written = emit(rom, cm, symbols, tmp_path)
    assert "my_data:" in (tmp_path / "bank_00.asm").read_text()
    assert written.unplaced == 0


def test_unreferenced_data_symbol_still_unplaced(tmp_path):
    rom = make_rom({0x8000: b"\x60", 0x8010: b"\x11\x22"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    written = emit(rom, cm, Symbols(rom={0x8010: "lonely"}), tmp_path)
    assert written.unplaced == 1


def _mirror_40_rom(opcode):
    chunks = {0x8000: bytes([opcode]) + b"\x10\x80\x40\x60", 0x8010: b"\x60"}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x8010, True, True)], Hints())
    return rom, cm


def test_jsl_mirror_40_renders_suffix(tmp_path):
    rom, cm = _mirror_40_rom(0x22)
    written = emit(rom, cm, Symbols(), tmp_path)
    assert "jsl.l code_008010|$400000" in (tmp_path / "bank_00.asm").read_text()
    assert written.raw_jumps == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_jml_mirror_40_renders_suffix(tmp_path):
    rom, cm = _mirror_40_rom(0x5C)
    emit(rom, cm, Symbols(), tmp_path)
    assert "jml.l code_008010|$400000" in (tmp_path / "bank_00.asm").read_text()
    assert assemble(tmp_path / "main.asm") == rom


def test_long_table_entry_mirror_40_renders_suffix(tmp_path):
    chunks = {0x8000: b"\x60", 0x8010: b"\x00\xC0\x41", 0x01C000: b"\x60"}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x01C000, True, True)], Hints())
    cm.tables[0x8010] = TableUse(0x8010, 1, 3, True, 0x01, "code")
    emit(rom, cm, Symbols(), tmp_path)
    assert "dl code_01C000|$400000" in (tmp_path / "bank_00.asm").read_text()
    assert assemble(tmp_path / "main.asm") == rom


def test_long_table_entry_mirror_c0_renders_suffix(tmp_path):
    chunks = {0x8000: b"\x60", 0x8010: b"\x00\xC0\xC1", 0x01C000: b"\x60"}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x01C000, True, True)], Hints())
    cm.tables[0x8010] = TableUse(0x8010, 1, 3, True, 0x01, "code")
    emit(rom, cm, Symbols(), tmp_path)
    assert "dl code_01C000|$C00000" in (tmp_path / "bank_00.asm").read_text()
    assert assemble(tmp_path / "main.asm") == rom


SET_DB_80 = b"\xA9\x80\x48\xAB"


def test_yield_dependent_read_labelled_from_keep_view_and_counted(tmp_path):
    chunks = {
        0x8000: SET_DB_80 + b"\x20\x20\x80" + SET_DB_80 + b"\x20\x40\x80\xAD\x00\xA0\xAD\x00\x10\x60",
        0x8020: b"\xA9\x7E\x48\xAB\x20\x40\x80\x60",
        0x8040: b"\x9A\x60",
        0xA000: b"\x11\x22",
    }
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert cm.data_bank[0x8011] is None
    result = emit(rom, cm, Symbols(), tmp_path)
    assert "lda.w data_00A000" in (tmp_path / "bank_00.asm").read_text()
    assert result.raw_data_refs == 0
    assert result.yield_dependent_refs == 1
    assert result.yield_dependent_ref_banks == {0x00: 1}
    assert assemble(tmp_path / "main.asm") == rom


def test_yield_dependent_refs_zero_without_yield(tmp_path):
    chunks = {0x8000: SET_DB_80 + b"\xAD\x00\xA0\x60", 0xA000: b"\x11"}
    rom = make_rom(chunks)
    result = emit(rom, trace(rom, [Entry(0x8000, True, True)], Hints()), Symbols(), tmp_path)
    assert result.yield_dependent_refs == 0 and result.yield_dependent_ref_banks == {}


UPLOAD_TABLE = b"\x09\x00\x00" + b"\x00\x00\x00" + b"\x16\x00\x00"
BIAS_CODE = b"\xE2\x20\xBF\x02\x80\x89\x18\x69\x89\x60"


def _upload_blocks():
    from tools.spc_trace import SpcBlock

    return [
        SpcBlock("drv", 0x09800D, 0x0400, 4, "data"),
        SpcBlock("pad", 0x09801A, 0x0500, 2, "data"),
    ]


def _upload_rom(extra=None):
    chunks = {
        0x8000: BIAS_CODE,
        0x098000: UPLOAD_TABLE,
        0x098009: b"\x04\x00\x00\x04\x01\x02\x03\x04\x00\x00\xC0\x02\x7D",
        0x098016: b"\x02\x00\x00\x05\xAA\xBB\x00\x00\x00\x00",
    }
    chunks.update(extra or {})
    return make_rom(chunks)


def _upload_symbols():
    return Symbols({0x098000: "spc_upload_table", 0x098002: "spc_upload_table_bank"}, {}, {})


def _emit_upload(rom, tmp_path, blocks, assets=(), cm=None):
    cm = cm or trace(rom, [Entry(0x8000, False, False)], Hints())
    emitted = emit(rom, cm, _upload_symbols(), tmp_path, assets, blocks)
    return emitted, (tmp_path / "bank_09.asm").read_text()


def test_upload_table_entry_is_label_expression(tmp_path):
    rom = _upload_rom()
    emitted, text = _emit_upload(rom, tmp_path, _upload_blocks())
    assert "dw spc_upload_00&$7FFF" in text and "spc_upload_00:" in text
    assert "db ((spc_upload_00|$800000)>>16)-!SPC_UPLOAD_BANK_BIAS" in text
    assert "dw spc_upload_02&$7FFF" in text
    assert "!SPC_UPLOAD_BANK_BIAS = $89" in (tmp_path / "main.asm").read_text()
    assert emitted.spc_upload_entries_typed == 2
    assert emitted.spc_upload_entries_numeric == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_block_header_length_is_expression(tmp_path):
    rom = _upload_rom()
    emitted, text = _emit_upload(rom, tmp_path, _upload_blocks())
    assert "dw spc_block_drv_end-spc_block_drv, $0400" in text
    assert "dw spc_block_pad_end-spc_block_pad, $0500" in text
    assert "dw 0, $02C0" in text and "dw 0, $0000" in text
    assert "spc_block_drv:" in text and "spc_block_drv_end:" in text
    assert emitted.spc_headers_typed == 4


def test_moving_a_block_updates_its_table_entry(tmp_path):
    rom = _upload_rom()
    _emit_upload(rom, tmp_path, _upload_blocks())
    path = tmp_path / "bank_09.asm"
    text = path.read_text()
    assert "db $7D\n" in text
    path.write_text(text.replace("db $7D\n", ""))
    shifted = assemble(tmp_path / "main.asm")
    base = snes_to_pc(0x098000)
    assert shifted[base + 6:base + 8] == b"\x15\x00"
    assert shifted[base + 0x15:base + 0x19] == b"\x02\x00\x00\x05"


def test_bank_crossing_block_length_is_expression(tmp_path):
    from tools.spc_trace import SpcBlock

    rom = make_rom({
        0x8000: BIAS_CODE,
        0x098000: b"\x09\x00\x00\x00\x00\x00\xF4\x7F\x00",
        0x098009: b"\x00\x00\xC0\x02",
        0x09FFF4: b"\x0C\x00\x00\x04" + bytes(range(1, 13)) + b"\x00\x00\x00\x00",
    })
    blocks = [SpcBlock("wide", 0x09FFF8, 0x0400, 12, "data")]
    _, text = _emit_upload(rom, tmp_path, blocks)
    assert "dw spc_block_wide_end-spc_block_wide-$8000*((spc_block_wide_end>>16)-(spc_block_wide>>16)), $0400" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_upload_headers_inside_asset_stay_numeric(tmp_path):
    rom = _upload_rom()
    emitted, text = _emit_upload(rom, tmp_path, _upload_blocks(), [Asset("blob", 0x098009, 4, "data")])
    assert "spc_upload_00" not in text and "spc_block_drv" not in text
    assert "dw spc_upload_02&$7FFF" in text
    assert emitted.spc_upload_entries_typed == 1


def test_upload_with_unknown_block_stays_numeric(tmp_path):
    rom = _upload_rom()
    emitted, text = _emit_upload(rom, tmp_path, _upload_blocks()[:1])
    assert "spc_upload_02" not in text and "dw spc_upload_00&$7FFF" in text
    assert emitted.spc_upload_entries_typed == 1


def test_apu_upload_bank_bias_uses_define(tmp_path):
    rom = _upload_rom()
    _emit_upload(rom, tmp_path, _upload_blocks())
    text = (tmp_path / "bank_00.asm").read_text()
    assert "adc.b #!SPC_UPLOAD_BANK_BIAS" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_missing_bias_pattern_refused(tmp_path):
    rom = _upload_rom({0x8000: b"\x60"})
    with pytest.raises(ValueError, match="bias"):
        _emit_upload(rom, tmp_path, _upload_blocks())


def test_missing_bias_pattern_refused_even_with_halves_overrides(tmp_path):
    rom = _upload_rom({0x8000: b"\xA9\x80\xEB\xA9\xFF\x60", 0x80FF: b"\x60"})
    hints = Hints(code_pointer_halves=[CodePointerHalves(0x8000, 0x8003, 0x00, True, True)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    with pytest.raises(ValueError, match="bias"):
        _emit_upload(rom, tmp_path, _upload_blocks(), cm=cm)


def _payload_assets():
    return [Asset("drv", 0x09800D, 4, "data"), Asset("pad", 0x09801A, 2, "data")]


def test_payload_asset_lines_up(tmp_path):
    rom = _upload_rom()
    assets = _payload_assets()
    extract(rom, assets, str(tmp_path / "assets"))
    emitted, text = _emit_upload(rom, tmp_path / "asm", _upload_blocks(), assets)
    assert 'incbin "../assets/drv.bin"' in text and 'incbin "../assets/pad.bin"' in text
    assert text.index("spc_block_drv:") < text.index('incbin "../assets/drv.bin"') < text.index("spc_block_drv_end:")
    assert "dw spc_block_drv_end-spc_block_drv, $0400" in text
    assert emitted.spc_upload_entries_typed == 2
    assert emitted.spc_headers_typed == 4
    assert assemble(tmp_path / "asm" / "main.asm") == rom


def test_bank_crossing_payload_assets_split(tmp_path):
    from tools.spc_trace import SpcBlock

    rom = make_rom({
        0x8000: BIAS_CODE,
        0x098000: b"\x09\x00\x00\x00\x00\x00\xF4\x7F\x00",
        0x098009: b"\x00\x00\xC0\x02",
        0x09FFF4: b"\x0C\x00\x00\x04" + bytes(range(1, 13)) + b"\x00\x00\x00\x00",
    })
    blocks = [SpcBlock("wide", 0x09FFF8, 0x0400, 12, "data")]
    assets = [Asset("wide_a", 0x09FFF8, 8, "data"), Asset("wide_b", 0x0A8000, 4, "data")]
    extract(rom, assets, str(tmp_path / "assets"))
    emitted, text = _emit_upload(rom, tmp_path / "asm", blocks, assets)
    assert 'incbin "../assets/wide_a.bin"' in text
    assert "dw spc_block_wide_end-spc_block_wide-$8000*((spc_block_wide_end>>16)-(spc_block_wide>>16)), $0400" in text
    assert emitted.spc_upload_entries_typed == 2
    assert assemble(tmp_path / "asm" / "main.asm") == rom


@pytest.mark.parametrize("asset", [
    Asset("early", 0x09800E, 3, "data"),
    Asset("early", 0x09800D, 3, "data"),
    Asset("early", 0x09800D, 5, "data"),
])
def test_misaligned_payload_asset_refused(tmp_path, asset):
    rom = _upload_rom()
    with pytest.raises(ValueError, match="early.*drv"):
        _emit_upload(rom, tmp_path, _upload_blocks(), [asset])


def _header_asset_rom():
    return make_rom({0xFFC0: bytes(range(1, 17))})


def test_asset_start_on_emitted_label_allowed(tmp_path):
    rom = _header_asset_rom()
    symbols = Symbols({0xFFC0: "header_name"}, {}, {})
    emit(rom, CodeMap.empty(), symbols, tmp_path, [Asset("hdr", 0xFFC0, 16, "data")])
    text = (tmp_path / "bank_00.asm").read_text()
    assert text.index("rom_header:") < text.index('incbin "../assets/hdr.bin"')


def test_asset_end_on_symbol_allowed(tmp_path):
    rom = _header_asset_rom()
    symbols = Symbols({0xFFD0: "after_name"}, {}, {})
    emit(rom, CodeMap.empty(), symbols, tmp_path, [Asset("hdr", 0xFFC0, 16, "data")])


def test_asset_start_on_unplaced_symbol_refused(tmp_path):
    rom = _asset_rom()
    symbols = Symbols({0x018010: "lost_start"}, {}, {})
    with pytest.raises(ValueError, match="lost_start"):
        emit(rom, CodeMap.empty(), symbols, tmp_path, [Asset("font", 0x018010, 32, "graphics")])


def test_asset_over_symbol_inside_refused(tmp_path):
    rom = _header_asset_rom()
    symbols = Symbols({0xFFC8: "inside_name"}, {}, {})
    with pytest.raises(ValueError, match="inside_name"):
        emit(rom, CodeMap.empty(), symbols, tmp_path, [Asset("hdr", 0xFFC0, 16, "data")])


HALVES_CHUNKS = {0x8000: b"\xA9\x80\xEB\xA9\xFF\x60", 0x80FF: b"\x60"}


def _halves_emit(tmp_path):
    rom = make_rom(HALVES_CHUNKS)
    hints = Hints(code_pointer_halves=[CodePointerHalves(0x8000, 0x8003, 0x00, True, True)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    result = emit(rom, cm, Symbols(), tmp_path)
    return rom, result


def test_code_pointer_halves_use_labels(tmp_path):
    rom, result = _halves_emit(tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "lda.b #(code_0080FF>>8)&$FF" in text
    assert "lda.b #code_0080FF&$FF" in text
    assert result.code_pointer_halves_labelled == 2
    assert assemble(tmp_path / "main.asm") == rom


def test_code_pointer_halves_follow_the_target_across_a_page(tmp_path):
    rom, _ = _halves_emit(tmp_path)
    path = tmp_path / "bank_00.asm"
    lines = path.read_text().splitlines()
    lines.insert(lines.index("code_0080FF:"), "nop")
    last = lines[-1]
    lines[-1] = last[: last.rindex(",")]
    path.write_text("\n".join(lines) + "\n")
    built = assemble(tmp_path / "main.asm")
    assert built[1] == 0x81 and built[4] == 0x00


DT_CHUNKS = {
    0x8000: b"\x60",
    0x8010: b"\x20\x80\x22\x80\x20\x80",
    0x8020: b"\x01\x02\x03\x04",
}


def _data_table_emit(tmp_path, chunks=None, symbols=None, table=None):
    rom = make_rom(chunks or DT_CHUNKS)
    hints = Hints(data_tables=[table or DataTable(0x8010, 3, 0x00)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    result = emit(rom, cm, symbols or Symbols(), tmp_path)
    return rom, result


def test_data_table_words_become_labels(tmp_path):
    rom, result = _data_table_emit(tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert text.count("dw data_008020") == 2
    assert "dw data_008022" in text
    assert text.count("data_008020:") == 1
    assert "data_008010:" in text
    assert result.data_table_words == 3
    assert result.raw_table_words == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_data_table_target_reuses_symbol_name(tmp_path):
    rom, _ = _data_table_emit(tmp_path, symbols=Symbols({0x8022: "my_data", 0x8010: "my_table"}))
    text = (tmp_path / "bank_00.asm").read_text()
    assert "dw my_data" in text and "my_table:" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_data_table_words_follow_a_shifted_target(tmp_path):
    rom, _ = _data_table_emit(tmp_path)
    path = tmp_path / "bank_00.asm"
    lines = path.read_text().splitlines()
    lines.insert(lines.index("data_008020:"), "nop")
    last = lines[-1]
    lines[-1] = last[: last.rindex(",")]
    path.write_text("\n".join(lines) + "\n")
    built = assemble(tmp_path / "main.asm")
    assert built[0x10:0x16] == b"\x21\x80\x23\x80\x21\x80"


def test_data_table_with_a_code_target_stays_numeric(tmp_path):
    chunks = {**DT_CHUNKS, 0x8010: b"\x20\x80\x00\x80\x20\x80"}
    rom, result = _data_table_emit(tmp_path, chunks)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "dw data_" not in text
    assert result.data_table_words == 0
    assert result.raw_table_words == 3 and result.tables_skipped == 1
    assert assemble(tmp_path / "main.asm") == rom


TOT_CHUNKS = {
    0x8000: b"\x60",
    0x8010: b"\x40\x80\x40\x80",
    0x8040: b"\x20\x80\x22\x80",
    0x8020: b"\x01\x02\x03\x04",
}


def _table_of_tables_emit(tmp_path, order, chunks=None):
    rom = make_rom(chunks or TOT_CHUNKS)
    tables = {0x8010: DataTable(0x8010, 2, 0), 0x8040: DataTable(0x8040, 2, 0)}
    hints = Hints(data_tables=[tables[a] for a in order])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    result = emit(rom, cm, Symbols(), tmp_path)
    return rom, result


@pytest.mark.parametrize("order", [(0x8010, 0x8040), (0x8040, 0x8010)])
def test_data_table_word_names_another_table(tmp_path, order):
    rom, result = _table_of_tables_emit(tmp_path, order)
    text = (tmp_path / "bank_00.asm").read_text()
    assert text.count("dw data_008040") == 2
    assert result.data_table_words == 4
    assert result.tables_skipped == 0
    assert assemble(tmp_path / "main.asm") == rom


@pytest.mark.parametrize("order", [(0x8010, 0x8040), (0x8040, 0x8010)])
def test_data_table_word_inside_another_table_stays_numeric(tmp_path, order):
    chunks = {**TOT_CHUNKS, 0x8010: b"\x42\x80\x42\x80"}
    rom, result = _table_of_tables_emit(tmp_path, order, chunks)
    assert result.tables_skipped == 1
    assert assemble(tmp_path / "main.asm") == rom


YIELD_READ_CHUNKS = {
    0x8000: SET_DB_80 + b"\x20\x20\x80" + SET_DB_80 + b"\x20\x40\x80\xAD\x00\xA0\xAD\x00\x10\x60",
    0x8020: b"\xA9\x7E\x48\xAB\x20\x40\x80\x60",
    0x8040: b"\x9A\x60",
    0xA000: b"\x11\x22",
}


def _emit_traced(tmp_path, dbs):
    from tools.import_db_trace import DbTrace, TraceSite
    from tools.rom import ROM_SHA1

    rom = make_rom(YIELD_READ_CHUNKS)
    db_trace = DbTrace(ROM_SHA1, {("resume", 0x800E): TraceSite(set(dbs), 1, set())} if dbs else {})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(), db_trace=db_trace)
    return rom, emit(rom, cm, Symbols(), tmp_path)


def test_untraced_yield_dependent_read_is_unverified(tmp_path):
    _, result = _emit_traced(tmp_path, None)
    assert result.yield_verified_refs == 0 and result.yield_contradicted_refs == 0
    assert result.yield_unverified_refs == 1 and result.yield_unverified_ref_banks == {0x00: 1}


def test_traced_yield_dependent_read_is_verified(tmp_path):
    _, result = _emit_traced(tmp_path, {0x80})
    assert result.yield_verified_refs == 1 and result.yield_verified_ref_banks == {0x00: 1}
    assert result.yield_unverified_refs == 0 and result.yield_unverified_ref_banks == {}
    assert result.yield_dependent_refs == 1
    assert result.yield_ref_sites == {0x800E}


def test_untraced_read_feeds_no_traced_site(tmp_path):
    _, result = _emit_traced(tmp_path, None)
    assert result.yield_ref_sites == set()


def test_contradicted_yield_read_keeps_its_keep_view_label(tmp_path):
    rom, result = _emit_traced(tmp_path, {0x81})
    assert result.yield_contradicted_refs == 1 and result.yield_contradicted_ref_banks == {0x00: 1}
    assert result.yield_verified_refs == 0 and result.yield_unverified_refs == 0
    assert "lda.w data_00A000" in (tmp_path / "bank_00.asm").read_text()
    assert assemble(tmp_path / "main.asm") == rom


def test_keep_strict_mismatch_outside_yield_dependent_is_not_contradicted():
    from types import SimpleNamespace

    from tools.emit_data import yield_class

    cm = SimpleNamespace(keep_data_bank={0x8000: 0x80}, strict_db=lambda a: 0x7E, yield_dependent=set())
    assert yield_class(cm, 0x8000) != "contradicted"
    cm.yield_dependent = {0x8000}
    assert yield_class(cm, 0x8000) == "contradicted"


def test_split_trace_leaves_the_read_unverified(tmp_path):
    _, result = _emit_traced(tmp_path, {0x80, 0x81})
    assert result.yield_unverified_refs == 1


DP_CHUNKS = {0x018000: b"\xA9\x23\x81\x60", 0x018123: b"\x01\x02\x03"}


def _data_pointer_emit(tmp_path, chunks=None, hints=None, symbols=None, assets=(), entry=(0x018000, False, True)):
    rom = make_rom(chunks or DP_CHUNKS)
    hints = hints or Hints(data_pointers=[DataPointer(0x018000, 1)])
    cm = trace(rom, [Entry(*entry)], hints)
    if assets:
        extract(rom, list(assets), str(tmp_path / "assets"))
    result = emit(rom, cm, symbols or Symbols(), tmp_path / "asm", list(assets))
    return rom, result, tmp_path / "asm"


def test_data_pointer_immediate_labelled(tmp_path):
    rom, result, out = _data_pointer_emit(tmp_path)
    text = (out / "bank_01.asm").read_text()
    assert "lda.w #data_018123&$FFFF" in text
    assert "data_018123:" in text
    assert result.data_pointer_immediates == 1
    assert assemble(out / "main.asm") == rom


def test_data_pointer_reuses_symbol_name(tmp_path):
    rom, _, out = _data_pointer_emit(tmp_path, symbols=Symbols({0x018123: "my_blob"}))
    text = (out / "bank_01.asm").read_text()
    assert "lda.w #my_blob&$FFFF" in text and "my_blob:" in text
    assert assemble(out / "main.asm") == rom


def test_data_pointer_follows_a_shifted_target(tmp_path):
    rom, _, out = _data_pointer_emit(tmp_path)
    path = out / "bank_01.asm"
    lines = path.read_text().splitlines()
    lines.insert(lines.index("data_018123:"), "nop")
    last = lines[-1]
    lines[-1] = last[: last.rindex(",")]
    path.write_text("\n".join(lines) + "\n")
    built = assemble(out / "main.asm")
    assert built[0x08001:0x08003] == b"\x24\x81"


def test_data_pointer_to_code_uses_the_code_label(tmp_path):
    chunks = {0x018000: b"\xA9\x23\x81\x60", 0x018123: b"\x60"}
    hints = Hints(data_pointers=[DataPointer(0x018000, 1)], entries=[Entry(0x018123, True, True)])
    rom, _, out = _data_pointer_emit(tmp_path, chunks, hints)
    text = (out / "bank_01.asm").read_text()
    assert "lda.w #code_018123&$FFFF" in text
    assert "data_018123" not in text
    assert assemble(out / "main.asm") == rom


def test_data_pointer_into_an_asset_uses_an_offset(tmp_path):
    chunks = {0x018000: b"\xA9\x02\x81\x60", 0x018100: bytes(range(1, 9))}
    assets = [Asset("blob", 0x018100, 8, "graphics")]
    rom, _, out = _data_pointer_emit(tmp_path, chunks, assets=assets)
    text = (out / "bank_01.asm").read_text()
    assert "lda.w #data_018100+2&$FFFF" in text
    assert "data_018102" not in text
    assert assemble(out / "main.asm") == rom


def test_data_pointer_into_a_table_uses_an_offset(tmp_path):
    chunks = {
        0x008000: b"\xA9\x11\x80\x60",
        0x008010: b"\x20\x80\x22\x80\x20\x80",
        0x008020: b"\x01\x02\x03\x04",
    }
    hints = Hints(data_pointers=[DataPointer(0x8000, 0)], data_tables=[DataTable(0x8010, 3, 0)])
    rom, _, out = _data_pointer_emit(tmp_path, chunks, hints, entry=(0x8000, False, True))
    text = (out / "bank_00.asm").read_text()
    assert "lda.w #data_008010+1&$FFFF" in text
    assert assemble(out / "main.asm") == rom


def test_data_pointer_into_an_instruction_raises(tmp_path):
    chunks = {0x018000: b"\xA9\x04\x80\xA9\x01\x00\x60"}
    with pytest.raises(ValueError, match="inside an instruction"):
        _data_pointer_emit(tmp_path, chunks, Hints(data_pointers=[DataPointer(0x018000, 1)]))


def test_data_pointer_outside_the_rom_raises(tmp_path):
    chunks = {0x018000: b"\xA9\x23\x01\x60"}
    with pytest.raises(ValueError, match="not in the ROM"):
        _data_pointer_emit(tmp_path, chunks)


def test_pea_data_pointer(tmp_path):
    chunks = {0x018000: b"\xF4\x23\x81\x60", 0x018123: b"\x01"}
    rom, _, out = _data_pointer_emit(tmp_path, chunks)
    assert "pea.w data_018123&$FFFF" in (out / "bank_01.asm").read_text()
    assert assemble(out / "main.asm") == rom


@pytest.mark.parametrize("mnemonic,code", [("ldx", b"\xA2"), ("ldy", b"\xA0"), ("adc", b"\x69"), ("cmp", b"\xC9"), ("cpx", b"\xE0"), ("cpy", b"\xC0")])
def test_data_pointer_other_mnemonics(tmp_path, mnemonic, code):
    chunks = {0x018000: code + b"\x23\x81\x60", 0x018123: b"\x01"}
    rom, _, out = _data_pointer_emit(tmp_path, chunks, entry=(0x018000, False, False))
    assert f"{mnemonic}.w #data_018123&$FFFF" in (out / "bank_01.asm").read_text()
    assert assemble(out / "main.asm") == rom


PAIR_EMIT = {0x018000: b"\xA2\x00\x81\xA9\x81\x60", 0x018100: b"\x01\x02"}


def _pair_emit(tmp_path, chunks=PAIR_EMIT):
    hints = Hints(data_pointer_pairs=[DataPointerPair(0x018000, 0x018003)])
    return _data_pointer_emit(tmp_path, chunks, hints, entry=(0x018000, True, False))


def test_data_pointer_pair_keeps_mirror_bit(tmp_path):
    rom, result, out = _pair_emit(tmp_path)
    text = (out / "bank_01.asm").read_text()
    assert "ldx.w #data_018100&$FFFF" in text
    assert "lda.b #(data_018100>>16)|$80" in text
    assert result.data_pointer_immediates == 2
    assert assemble(out / "main.asm") == rom


def test_data_pointer_pair_without_mirror_bit(tmp_path):
    chunks = {**PAIR_EMIT, 0x018000: b"\xA2\x00\x81\xA9\x01\x60"}
    rom, _, out = _pair_emit(tmp_path, chunks)
    text = (out / "bank_01.asm").read_text()
    assert "lda.b #data_018100>>16" in text and "|$80" not in text
    assert assemble(out / "main.asm") == rom


def test_data_pointer_pair_follows_a_shifted_target(tmp_path):
    rom, _, out = _pair_emit(tmp_path)
    path = out / "bank_01.asm"
    lines = path.read_text().splitlines()
    lines.insert(lines.index("data_018100:"), "nop")
    last = lines[-1]
    lines[-1] = last[: last.rindex(",")]
    path.write_text("\n".join(lines) + "\n")
    built = assemble(out / "main.asm")
    assert built[0x08001:0x08003] == b"\x01\x81" and built[0x08004] == 0x81


RP_CHUNKS = {
    0x8000: b"\x60",
    0x8010: b"\x05\x20\x80\x05\x22\x80\x00\x00\x00",
    0x8020: b"\x01\x02\x03\x04",
}


def test_record_pointers_emit_dw_inside_records(tmp_path):
    rom = make_rom(RP_CHUNKS)
    hints = Hints(record_pointers=[RecordPointers(0x8010, 3, 1, 0, end_byte=0)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    result = emit(rom, cm, Symbols(), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "dw data_008020" in text
    assert "dw data_008022" in text
    assert "db $05" in text
    assert result.data_table_words == 2
    assert assemble(tmp_path / "main.asm") == rom


def test_record_pointers_without_terminator_in_bank_is_a_bad_hint_stop():
    from tools.trace import Stop

    rom = make_rom({0x058000: b"\x01" * 0x8000}, fill=0x01)
    hints = Hints(record_pointers=[RecordPointers(0x058022, 3, 1, 5, end_byte=0)])
    cm = trace(rom, [Entry(0x058000, True, True)], hints)
    assert Stop(0x058022, "bad_hint") in cm.stops and not cm.data_tables


DH_CHUNKS = {0x018000: b"\xA9\x80\xA9\xFF\x60", 0x0180FF: b"\x01\x02"}


def _data_halves_emit(tmp_path, chunks=DH_CHUNKS, entry=(0x018000, True, True)):
    from tools.hints import DataPointerHalves

    hints = Hints(data_pointer_halves=[DataPointerHalves(0x018000, 0x018002, 0x01)])
    return _data_pointer_emit(tmp_path, chunks, hints, entry=entry)


def test_data_pointer_halves_use_labels(tmp_path):
    rom, result, out = _data_halves_emit(tmp_path)
    text = (out / "bank_01.asm").read_text()
    assert "lda.b #(data_0180FF>>8)&$FF" in text
    assert "lda.b #data_0180FF&$FF" in text
    assert "data_0180FF:" in text
    assert result.data_pointer_immediates == 2
    assert assemble(out / "main.asm") == rom


def test_data_pointer_halves_on_index_loads(tmp_path):
    chunks = {**DH_CHUNKS, 0x018000: b"\xA2\x80\xA0\xFF\x60"}
    rom, _, out = _data_halves_emit(tmp_path, chunks, entry=(0x018000, False, True))
    text = (out / "bank_01.asm").read_text()
    assert "ldx.b #(data_0180FF>>8)&$FF" in text and "ldy.b #data_0180FF&$FF" in text
    assert assemble(out / "main.asm") == rom


def test_data_pointer_halves_follow_the_target_across_a_page(tmp_path):
    rom, _, out = _data_halves_emit(tmp_path)
    path = out / "bank_01.asm"
    lines = path.read_text().splitlines()
    lines.insert(lines.index("data_0180FF:"), "nop")
    last = lines.pop()
    if "," in last:
        lines.append(last[: last.rindex(",")])
    path.write_text("\n".join(lines) + "\n")
    built = assemble(out / "main.asm")
    assert built[0x08001] == 0x81 and built[0x08003] == 0x00


def test_data_pointer_halves_into_a_table_use_an_offset(tmp_path):
    from tools.hints import DataPointerHalves

    chunks = {
        0x008000: b"\xA9\x80\xA9\x11\x60",
        0x008010: b"\x20\x80\x22\x80\x20\x80",
        0x008020: b"\x01\x02\x03\x04",
    }
    hints = Hints(data_pointer_halves=[DataPointerHalves(0x8000, 0x8002, 0)], data_tables=[DataTable(0x8010, 3, 0)])
    rom, _, out = _data_pointer_emit(tmp_path, chunks, hints, entry=(0x8000, True, True))
    text = (out / "bank_00.asm").read_text()
    assert "lda.b #((data_008010+1)>>8)&$FF" in text and "lda.b #(data_008010+1)&$FF" in text
    assert assemble(out / "main.asm") == rom


INTERIOR_CHUNKS = {
    0x8000: b"\xB9\x10\x80\xB9\x11\x80\x60",
    0x8010: b"\x20\x80\x22\x80\x20\x80",
    0x8020: b"\x01\x02\x03\x04",
}


def _interior_build(tmp_path, db=0x00, chunks=INTERIOR_CHUNKS):
    return _data_build(tmp_path, chunks, db, hints=Hints(data_tables=[DataTable(0x8010, 3, 0)]))


def test_read_inside_a_data_table_entry_uses_the_table_label(tmp_path):
    rom, result, text = _interior_build(tmp_path)
    assert "lda.w data_008010,y" in text
    assert "lda.w data_008010+1,y" in text
    assert "data_008011" not in text
    assert result.raw_data_refs == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_read_inside_a_later_data_table_entry_uses_the_table_offset(tmp_path):
    chunks = {**INTERIOR_CHUNKS, 0x8000: b"\xB9\x13\x80\x60"}
    rom, result, text = _interior_build(tmp_path, chunks=chunks)
    assert "lda.w data_008010+3,y" in text and result.raw_data_refs == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_read_inside_a_data_table_follows_a_shifted_table(tmp_path):
    rom, _, text = _interior_build(tmp_path)
    path = tmp_path / "bank_00.asm"
    lines = text.splitlines()
    lines.insert(lines.index("data_008010:"), "nop")
    last = lines.pop()
    if "," in last:
        lines.append(last[: last.rindex(",")])
    path.write_text("\n".join(lines) + "\n")
    built = assemble(tmp_path / "main.asm")
    assert built[1:3] == b"\x11\x80" and built[4:6] == b"\x12\x80"


def test_read_inside_a_data_table_with_unknown_bank_stays_numeric(tmp_path):
    rom, result, text = _interior_build(tmp_path, db=None)
    assert "lda.w $8011,y" in text and result.raw_data_refs == 2
    assert assemble(tmp_path / "main.asm") == rom


def test_read_inside_an_untyped_region_gets_no_table_offset(tmp_path):
    chunks = {**INTERIOR_CHUNKS, 0x8000: b"\xB9\x21\x80\x60"}
    rom, result, text = _interior_build(tmp_path, chunks=chunks)
    assert "lda.w data_008021,y" in text and "+" not in text.split("data_008021", 1)[0].splitlines()[-1]
    assert assemble(tmp_path / "main.asm") == rom


def test_read_inside_a_data_table_from_another_bank_is_masked(tmp_path):
    chunks = {
        0x8000: b"\xB9\x11\x80\x60",
        0x018010: b"\x20\x80\x22\x80",
        0x018020: b"\x01\x02\x03\x04",
    }
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(data_tables=[DataTable(0x018010, 2, 1)]))
    cm.data_bank = {a: 0x81 for a in cm.instrs}
    result = emit(rom, cm, Symbols(), tmp_path)
    assert "lda.w data_018010+1&$FFFF,y" in (tmp_path / "bank_00.asm").read_text()
    assert result.raw_data_refs == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_long_read_inside_a_data_table_entry_uses_the_table_offset(tmp_path):
    chunks = {
        0x8000: b"\xAF\x11\x80\x81\x60",
        0x018010: b"\x20\x80\x22\x80",
        0x018020: b"\x01\x02\x03\x04",
    }
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(data_tables=[DataTable(0x018010, 2, 1)]))
    result = emit(rom, cm, Symbols(), tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "lda.l data_018010+1|$800000" in text
    assert result.raw_data_refs == 0
    assert assemble(tmp_path / "main.asm") == rom


def _mark_case():
    rom = make_rom({0x8000: b"\xA9\x00\x10\x60", 0x8010: b"\x01\x02"})
    return rom, trace(rom, [Entry(0x8000, True, True)], Hints())


@pytest.mark.parametrize("at", [0x8000, 0x8001, 0x8004, 0x8011])
def test_mark_problem_matches_the_emitted_mark_error(tmp_path, at):
    from tools.emit import mark_problem

    rom, cm = _mark_case()
    expected = emit(rom, cm, Symbols(), tmp_path, (), (), (at, "m")).mark_error
    assert mark_problem(rom, cm, Symbols(), (), (), at) == expected


def test_mark_problem_names_an_instruction_and_writes_nothing(tmp_path):
    from tools.emit import mark_problem

    rom, cm = _mark_case()
    assert mark_problem(rom, cm, Symbols(), (), (), 0x8001) == "inside instruction at $00:8000"
    assert list(tmp_path.iterdir()) == []


def test_mark_checker_answers_many_addresses_from_one_plan():
    from tools.emit import mark_checker, mark_problem

    rom, cm = _mark_case()
    check = mark_checker(rom, cm, Symbols(), (), ())
    for at in (0x8000, 0x8001, 0x8004, 0x8011):
        assert check(at) == mark_problem(rom, cm, Symbols(), (), (), at)


def test_emit_with_a_plan_takes_the_mark_from_the_plan(tmp_path):
    from tools.emit import plan_mark

    rom, cm = _mark_case()
    plan = plan_mark(rom, cm, Symbols(), (), (), 0x8010)
    emit(rom, cm, Symbols(), tmp_path, (), (), None, plan)
    assert "m:" in (tmp_path / "bank_00.asm").read_text().splitlines()


LONG_CHUNKS = {
    0x8000: b"\xB9\x12\x80\x60",
    0x018010: b"\x00\x80\x92\x00\x80\x12\x00\x80\x92",
    0x128000: b"\x01\x02\x03",
}


def _long_build(tmp_path, chunks=LONG_CHUNKS, db=0x81, table=None):
    rom = make_rom(chunks)
    hints = Hints(long_data_tables=[table or LongDataTable(0x018010, 3)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    cm.data_bank = {a: db for a in cm.instrs}
    result = emit(rom, cm, Symbols(), tmp_path)
    return rom, result, (tmp_path / "bank_01.asm").read_text()


@pytest.fixture(scope="module")
def long_built(tmp_path_factory):
    out = tmp_path_factory.mktemp("long_built")
    rom, result, text = _long_build(out)
    return rom, result, text, out, assemble(out / "main.asm")


def test_long_data_table_emits_dl_with_mirror_bit(long_built):
    rom, result, text, _, built = long_built
    lines = text.splitlines()
    assert lines.count("dl data_128000|$800000") == 2
    assert lines.count("dl data_128000") == 1
    assert "data_018010:" in lines and lines.count("data_128000:") == 0
    assert result.long_data_table_words == 3 and result.data_table_words == 0
    assert result.raw_table_words == 0 and result.tables_skipped == 0
    assert built == rom


def test_read_of_the_bank_byte_inside_a_long_entry_uses_table_offset(long_built):
    rom, result, _, out, built = long_built
    assert "lda.w data_018010+2&$FFFF,y" in (out / "bank_00.asm").read_text()
    assert result.raw_data_refs == 0
    assert built == rom


def test_long_data_table_with_a_code_target_stays_numeric(tmp_path):
    chunks = {**LONG_CHUNKS, 0x018010: b"\x00\x80\x80\x00\x80\x12\x00\x80\x92"}
    rom, result, text = _long_build(tmp_path, chunks)
    assert "dl data_" not in text
    assert result.long_data_table_words == 0 and result.tables_skipped == 1
    assert assemble(tmp_path / "main.asm") == rom


LR_CHUNKS = {
    0x8000: b"\x60",
    0x8010: b"\x05\x00\x80\x02\x92\x06\x00\x80\x82\x12",
    0x028000: b"\x01\x02\x03\x04",
}


def _long_record_build(tmp_path, chunks=LR_CHUNKS):
    rom = make_rom(chunks)
    hints = Hints(record_pointers=[RecordPointers(0x8010, 5, 1, None, count=2, long=True)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    return rom, emit(rom, cm, Symbols(), tmp_path)


def test_long_record_pointer_emits_dl_and_keeps_the_mirror_bit(tmp_path):
    rom, result = _long_record_build(tmp_path)
    text = (tmp_path / "bank_00.asm").read_text()
    assert "dl data_028000|$800000" in text and "dl data_028000\n" in text
    assert "$05\ndata_008011:\ndl" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_long_record_words_count_as_long_data_table_words(tmp_path):
    _, result = _long_record_build(tmp_path)
    assert result.long_data_table_words == 2 and result.data_table_words == 0


def test_interior_read_of_a_long_record_pointer_uses_its_label_offset(tmp_path):
    rom = make_rom({**LR_CHUNKS, 0x8000: b"\xB9\x12\x80\x60"})
    hints = Hints(record_pointers=[RecordPointers(0x8010, 5, 1, None, count=2, long=True)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    cm.data_bank = {a: 0x80 for a in cm.instrs}
    result = emit(rom, cm, Symbols(), tmp_path)
    assert "lda.w data_008011+1,y" in (tmp_path / "bank_00.asm").read_text()
    assert result.raw_data_refs == 0
    assert assemble(tmp_path / "main.asm") == rom


def _fake_check(assets, covered=None, names=None, data_names=None, table_lines=None, rom_symbols=None):
    from types import SimpleNamespace
    from tools.emit import _check_assets
    placed = SimpleNamespace(covered=covered or {})
    symbols = SimpleNamespace(rom=rom_symbols or {})
    try:
        _check_assets(assets, placed, names or {}, data_names or {}, table_lines or {}, symbols)
    except ValueError as error:
        return str(error)
    return None


def _fake_asset(name, start, end):
    from types import SimpleNamespace
    return SimpleNamespace(name=name, start=start, end=end)


def test_check_assets_reports_interior_label():
    asset = _fake_asset("gfx", 0x018100, 0x018200)
    assert _fake_check([asset], names={0x018150: "loc"}) == "asset gfx: label loc at $018150 inside it"


def test_check_assets_reports_symbol_at_start_only():
    asset = _fake_asset("gfx", 0x018100, 0x018200)
    assert _fake_check([asset], rom_symbols={0x018100: "sym"}) == "asset gfx: label sym at $018100 inside it"
    assert _fake_check([asset], names={0x018100: "loc"}, rom_symbols={0x018100: "sym"}) is None
    assert _fake_check([asset], data_names={0x018100: "d"}) is None
    assert _fake_check([asset], names={0x018200: "loc"}) is None


def test_check_assets_reports_overlapping_table_span():
    asset = _fake_asset("gfx", 0x018100, 0x018200)
    assert _fake_check([asset], table_lines={0x0180FE: (4, "dw 1")}) == "asset gfx: table entry at $0180FE inside it"
    assert _fake_check([asset], table_lines={0x0180FC: (4, "dw 1")}) is None
    assert _fake_check([asset], table_lines={0x018200: (4, "dw 1")}) is None


def test_check_assets_label_error_precedes_table_error():
    asset = _fake_asset("gfx", 0x018100, 0x018200)
    message = _fake_check([asset], names={0x018150: "loc"}, table_lines={0x0180FE: (4, "dw 1")})
    assert message == "asset gfx: label loc at $018150 inside it"


def test_check_assets_lowest_label_reported_first():
    asset = _fake_asset("gfx", 0x018100, 0x018200)
    message = _fake_check([asset], names={0x018180: "b", 0x018150: "a"})
    assert message == "asset gfx: label a at $018150 inside it"


def test_check_assets_overlapping_spans_report_first_inserted():
    asset = _fake_asset("gfx", 0x018100, 0x018200)
    message = _fake_check([asset], table_lines={0x018180: (4, "dw 1"), 0x0180FE: (4, "dw 2")})
    assert message == "asset gfx: table entry at $018180 inside it"


def test_check_assets_long_earlier_span_behind_short_later_one():
    asset = _fake_asset("gfx", 0x018100, 0x018200)
    message = _fake_check([asset], table_lines={0x0180F0: (0x20, "dw 1"), 0x018050: (4, "dw 2")})
    assert message == "asset gfx: table entry at $0180F0 inside it"


def test_check_assets_long_span_sorted_before_short_one_is_found():
    asset = _fake_asset("gfx", 0x018100, 0x018200)
    message = _fake_check([asset], table_lines={0x018050: (0xC0, "dw 1"), 0x0180F0: (4, "dw 2")})
    assert message == "asset gfx: table entry at $018050 inside it"


SAMPLE_PAYLOAD = (
    b"\xAA\xBB\xCC\xDD"
    + b"\x0C\x47\x27\x47\x30\x47\x30\x47"
    + (b"\x0C" + b"\x11" * 8) * 3 + b"\x01" + b"\x11" * 8
    + b"\x0C" + b"\x22" * 8 + b"\x03" + b"\x22" * 8
)
SAMPLE_LAYOUT = '[{at: "$4700", kind: split}, {at: "$4704", kind: directory, count: 2}, {at: "$470C", kind: brr}]'
MUSIC_PAYLOAD = b"\x0D\xC0\x0D\xC8" + bytes(range(1, 29))
MUSIC_LAYOUT = '[{at: "$0DB0", kind: pointers, count: 2, order: be}, {at: "$0DB4", kind: split}]'
CROSS_PAYLOAD = (
    b"\x0D\xB8\x0D\xE5"
    + b"\xB8\x0D\xD3\x0D"
    + (b"\x0C" + b"\x33" * 8) * 4 + b"\x01" + b"\x33" * 8
    + b"\x44" * 4
)
CROSS_LAYOUT = '[{at: "$0DB0", kind: pointers, count: 2, order: be}, {at: "$0DB4", kind: directory, count: 1}, {at: "$0DB8", kind: brr}, {at: "$0DE5", kind: split}]'
RECORD_PAYLOAD = bytes(range(1, 9)) + b"\x0C" + b"\x01" * 8
RECORD_LAYOUT = '[{at: "$4700", kind: records, stride: 4, count: 2, name: inst}, {at: "$4708", kind: split}]'
TRACK_PAYLOAD = b"\x0D\xB4\x0D\xBA" + b"\x30\x0E\x02\x0D\xB4\x17" + b"\x16\x0D\xB4\x17"
TRACK_LAYOUT = '[{at: "$0DB0", kind: pointers, count: 2, order: be}, {at: "$0DB4", kind: tracks}]'
LAYOUT_CHAINS = [
    ("spc_x", 0x098020, 0x4700, SAMPLE_PAYLOAD, "samples", SAMPLE_LAYOUT),
    ("spc_m", 0x098074, 0x0DB0, MUSIC_PAYLOAD, "music", MUSIC_LAYOUT),
    ("spc_c", 0x09FFF4, 0x0DB0, CROSS_PAYLOAD, "music", CROSS_LAYOUT),
    ("spc_r", 0x0980A4, 0x4700, RECORD_PAYLOAD, "data", RECORD_LAYOUT),
    ("spc_t", 0x0980C8, 0x0DB0, TRACK_PAYLOAD, "music", TRACK_LAYOUT),
]


def _layout_rom():
    table = b"\x15\x00\x00\x00\x00\x00"
    chunks = {0x8000: BIAS_CODE, 0x098015: b"\x00\x00\xC0\x02"}
    for _, rom_at, aram, payload, _, _ in LAYOUT_CHAINS:
        header = rom_at - 4
        table += (header & 0xFFFF).to_bytes(2, "little") + b"\x00"
        chunks[header] = len(payload).to_bytes(2, "little") + aram.to_bytes(2, "little") + payload
        chunks[pc_to_snes(snes_to_pc(rom_at) + len(payload))] = b"\x00\x00\xC0\x02"
    chunks[0x098000] = table
    return make_rom(chunks)


@pytest.fixture(scope="module")
def layout_build(tmp_path_factory):
    from tools.extract_assets import spc_assets
    from tools.spc_trace import load_spc_blocks

    tmp_path = tmp_path_factory.mktemp("layout")
    path = tmp_path / "spc.yaml"
    path.write_text("".join(
        f'- {{name: {name}, rom: "${rom_at >> 16:02X}:{rom_at & 0xFFFF:04X}", aram: "${aram:04X}", length: {len(payload)}, kind: {kind}, layout: {layout}}}\n'
        for name, rom_at, aram, payload, kind, layout in LAYOUT_CHAINS
    ))
    rom = _layout_rom()
    blocks = load_spc_blocks(str(path))
    assets = spc_assets(blocks, rom)
    extract(rom, assets, str(tmp_path / "assets"))
    emitted = emit(rom, trace(rom, [Entry(0x8000, False, False)], Hints()), _upload_symbols(), tmp_path / "asm", assets, blocks)
    text = (tmp_path / "asm" / "bank_09.asm").read_text()
    return rom, emitted, text, assemble(tmp_path / "asm" / "main.asm"), tmp_path, blocks


def test_directory_word_emits_a_sound_ram_expression(layout_build):
    rom, emitted, text, built, _, _ = layout_build
    assert "dw $4700+spc_x_brr_00-spc_block_spc_x, " in text
    assert "dw $4700+spc_x_brr_01-spc_block_spc_x, $4700+spc_x_brr_01-spc_block_spc_x" in text
    assert 'incbin "../assets/spc_x_brr_00.bin"' in text and "spc_x_brr_00:" in text
    assert emitted.spc_pointer_words == 14
    assert built == rom


def test_loop_word_inside_a_sample_uses_label_plus_offset(layout_build):
    rom, _, text, built, _, _ = layout_build
    loop_line = next(line for line in text.splitlines() if "+$1B" in line)
    assert loop_line.endswith("$4700+spc_x_brr_00+$1B-spc_block_spc_x")
    assert built == rom


def test_big_endian_pointer_emits_the_high_byte_first(layout_build):
    rom, _, text, built, _, _ = layout_build
    assert "db ($0DB0+spc_m_track_0DC0-spc_block_spc_m)>>8&$FF,($0DB0+spc_m_track_0DC0-spc_block_spc_m)&$FF" in text
    assert "spc_m_track_0DC8:" in text
    assert built == rom


def test_track_address_is_written_as_a_label_high_byte_first(layout_build):
    rom, _, text, built, _, _ = layout_build
    where = "$0DB0+spc_t_track_0DB4-spc_block_spc_t"
    assert f"spc_t_track_0DB4:\ndb $30,$0E,$02\ndb ({where})>>8&$FF,({where})&$FF\ndb $17\nspc_t_track_0DBA:" in text
    assert "spc_t_track" not in "".join(line for line in text.splitlines() if line.startswith("incbin"))
    assert built == rom


def test_pointer_to_a_target_across_a_bank_subtracts_8000_per_bank(layout_build):
    rom, _, text, built, _, _ = layout_build
    line = next(line for line in text.splitlines() if "spc_c_track_0DE5" in line and line.startswith("db"))
    assert "-$8000*((spc_c_track_0DE5>>16)-(spc_block_spc_c>>16))" in line
    assert 'incbin "../assets/spc_c_brr_00_a.bin"' in text
    assert built == rom


def test_loop_word_inside_the_second_bank_part_is_written_from_the_first_part_label(layout_build):
    rom, _, text, built, _, _ = layout_build
    line = next(line for line in text.splitlines() if line.startswith("dw") and "spc_c_brr_00_a" in line and "+$1B" in line)
    assert "spc_c_brr_00_b" not in line and ">>16" not in line
    assert built == rom


def test_crossing_asset_reads_real_emit_output_with_label_lines(layout_build):
    from tools.shift_build import crossing_asset

    _, _, text, _, tmp_path, blocks = layout_build
    lines = text.splitlines()
    next_lines = (tmp_path / "asm" / "bank_0A.asm").read_text().splitlines()
    assert next_lines[1] == "spc_c_brr_00_b:"
    assert crossing_asset(lines, next_lines, blocks, []) == ("spc_c_brr_00_a", "spc_c_brr_00_b")


def test_cascade_keeps_a_pointer_into_the_second_part_correct(layout_build):
    import shutil

    from tools.shift_build import cascade_chain, crossing_asset

    rom, _, text, _, tmp_path, blocks = layout_build
    work = tmp_path.parent / (tmp_path.name + "_cascade")
    shutil.copytree(tmp_path, work)
    lines = text.splitlines()
    next_lines = (work / "asm" / "bank_0A.asm").read_text().splitlines()
    names = crossing_asset(lines, next_lines, blocks, [])
    payloads = [(work / "assets" / f"{n}.bin").read_bytes() for n in names]
    cascade = cascade_chain([lines, next_lines], 1, [tuple(payloads)])
    assert cascade is not None
    for name, content in cascade.files.items():
        (work / "asm" / name).write_text("\n".join(content) + "\n")
    for name, content in cascade.assets.items():
        (work / "assets" / f"{name}.bin").write_bytes(content)
    shifted = assemble(work / "asm" / "main.asm")
    assert b"\x0D\xB8\x0D\xE5\xB8\x0D\xD3\x0D" in shifted
    assert shifted != rom


def test_records_are_one_db_line_per_record_under_a_label(layout_build):
    rom, _, text, built, _, _ = layout_build
    assert "spc_r_inst:\ndb $01,$02,$03,$04\ndb $05,$06,$07,$08\n" in text
    assert built == rom


def test_assets_that_merge_planned_samples_do_not_line_up(layout_build):
    from tools.emit_spc import check_payload_alignment

    rom, _, _, _, _, blocks = layout_build
    merged = [Asset("merged", 0x09802C, 54, "samples")]
    with pytest.raises(ValueError, match="merged: does not line up"):
        check_payload_alignment(merged, blocks, rom, 0x098000)
    planned = [Asset("spc_x_brr_00", 0x09802C, 36, "samples"), Asset("spc_x_brr_01", 0x098050, 18, "samples")]
    check_payload_alignment(planned, blocks, rom, 0x098000)


def test_layout_block_outside_a_typed_chain_is_an_error(layout_build):
    from tools.emit import Emitted
    from tools.emit_spc import plan_layouts

    rom, _, _, _, _, blocks = layout_build
    with pytest.raises(ValueError, match="spc_x is not in a typed upload chain"):
        plan_layouts(rom, blocks, _upload_symbols(), {}, {}, Emitted(), {})


def _operand_build(tmp_path, code, db, ram=None, sizes=None):
    rom = make_rom({0x8000: code + b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.data_bank = {a: db for a in cm.instrs}
    result = emit(rom, cm, Symbols(ram=ram or {}, sizes=sizes or {}), tmp_path)
    return rom, result, (tmp_path / "bank_00.asm").read_text().splitlines()


def test_absolute_low_ram_operand_uses_ram_name(tmp_path):
    rom, result, lines = _operand_build(tmp_path, b"\xAD\x0C\x1F", 0x00, {0x7E1F0C: "wram_test"})
    assert "lda.w wram_test" in lines
    assert result.ram_operands == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_absolute_operand_inside_sized_symbol_uses_offset(tmp_path):
    rom, _, lines = _operand_build(tmp_path, b"\x8D\x32\x00", 0x00, {0x7E0030: "wram_test"}, {"wram_test": 4})
    assert "sta.w wram_test+2" in lines
    assert assemble(tmp_path / "main.asm") == rom


def test_operand_past_sized_symbol_stays_numeric(tmp_path):
    _, _, lines = _operand_build(tmp_path, b"\x8D\x34\x00", 0x00, {0x7E0030: "wram_test"}, {"wram_test": 4})
    assert "sta.w $0034" in lines


def test_unsized_symbol_covers_only_its_start(tmp_path):
    _, _, lines = _operand_build(tmp_path, b"\x8D\x31\x00", 0x00, {0x7E0030: "wram_test"})
    assert "sta.w $0031" in lines


def test_db_7f_reads_bank_7f_names(tmp_path):
    rom, _, lines = _operand_build(
        tmp_path, b"\xAD\x0C\x1F", 0x7F, {0x7E1F0C: "wram_low", 0x7F1F0C: "wram_high"}
    )
    assert "lda.w wram_high" in lines
    assert assemble(tmp_path / "main.asm") == rom


def test_unknown_db_leaves_low_ram_operand_numeric(tmp_path):
    _, result, lines = _operand_build(tmp_path, b"\xAD\x0C\x1F", None, {0x7E1F0C: "wram_test"})
    assert "lda.w $1F0C" in lines
    assert result.ram_operands == 0


def test_indexed_operand_below_0100_is_not_named(tmp_path):
    _, _, lines = _operand_build(tmp_path, b"\xBD\x0A\x00", 0x00, {0x7E0000: "wram_scratch"}, {"wram_scratch": 16})
    assert "lda.w $000A,x" in lines


def test_indexed_operand_above_0100_is_named(tmp_path):
    rom, _, lines = _operand_build(tmp_path, b"\xBD\x0C\x1F", 0x00, {0x7E1F0C: "wram_test"})
    assert "lda.w wram_test,x" in lines
    assert assemble(tmp_path / "main.asm") == rom


def test_long_ram_operand_uses_name(tmp_path):
    rom, _, lines = _operand_build(tmp_path, b"\xAF\x0C\x1F\x7E", None, {0x7E1F0C: "wram_test"})
    assert "lda.l wram_test" in lines
    assert assemble(tmp_path / "main.asm") == rom


def test_absolute_operand_above_2000_needs_wram_db(tmp_path):
    rom, _, lines = _operand_build(tmp_path, b"\xAD\x34\x22", 0x7E, {0x7E2234: "wram_test"})
    assert "lda.w wram_test" in lines
    assert assemble(tmp_path / "main.asm") == rom
    _, _, lines = _operand_build(tmp_path, b"\xAD\x34\x22", 0x00, {0x7E2234: "wram_test"})
    assert "lda.w $2234" in lines


def test_hardware_operand_named_in_system_bank(tmp_path):
    rom, result, lines = _operand_build(tmp_path, b"\x8D\x00\x21", 0x80)
    assert "sta.w INIDISP" in lines
    assert result.hardware_operands == 1
    assert (tmp_path / "hardware.asm").read_text().splitlines()[0] == "INIDISP = $002100"
    assert assemble(tmp_path / "main.asm") == rom


def test_hardware_operand_not_named_when_db_is_7e(tmp_path):
    _, result, lines = _operand_build(tmp_path, b"\x8D\x00\x21", 0x7E)
    assert "sta.w $2100" in lines
    assert result.hardware_operands == 0


def test_hardware_operand_uses_ram_name_when_db_is_7e(tmp_path):
    _, _, lines = _operand_build(tmp_path, b"\x8D\x00\x21", 0x7E, {0x7E2100: "wram_test"})
    assert "sta.w wram_test" in lines


def test_long_hardware_operand_keeps_bank_bits(tmp_path):
    rom, _, lines = _operand_build(tmp_path, b"\x8F\x00\x21\x80\x8F\x0B\x42\x00", None)
    assert "sta.l INIDISP|$800000" in lines
    assert "sta.l MDMAEN" in lines
    assert assemble(tmp_path / "main.asm") == rom


def test_unnamed_hardware_address_stays_numeric(tmp_path):
    _, _, lines = _operand_build(tmp_path, b"\x8D\xFF\x21", 0x00)
    assert "sta.w $21FF" in lines


def test_jumps_are_not_named_as_operands(tmp_path):
    _, _, lines = _operand_build(tmp_path, b"\x4C\x00\x00", 0x00, {0x7E0000: "wram_test"})
    assert not any("wram_test" in l for l in lines)


def test_named_operands_assemble_to_same_bytes(tmp_path):
    code = (
        b"\xAD\x0C\x1F\x8D\x32\x00\xBD\x0A\x00\xBD\x0C\x1F\xAF\x0C\x1F\x7E"
        b"\x8D\x00\x21\x8D\x0B\x42\x8D\x72\x43\x8F\x00\x21\x80\xAD\x34\x22"
    )
    rom, result, lines = _operand_build(
        tmp_path, code, 0x80, {0x7E1F0C: "wram_test", 0x7E0030: "wram_pair"}, {"wram_pair": 4}
    )
    assert result.ram_operands >= 4 and result.hardware_operands >= 4
    main = (tmp_path / "main.asm").read_text().splitlines()
    assert main.index('incsrc "hardware.asm"') < main.index('incsrc "bank_00.asm"')
    assert "wram_test = $7E1F0C" in main and "wram_pair = $7E0030" in main
    assert assemble(tmp_path / "main.asm") == rom


def _keep_build(tmp_path, strict, keep, code=b"\xAD\x0C\x1F"):
    rom = make_rom({0x8000: code + b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.data_bank = {a: strict for a in cm.instrs}
    cm.keep_data_bank = {a: keep for a in cm.instrs} if keep is not None else {}
    result = emit(rom, cm, Symbols(ram={0x7E1F0C: "wram_test"}), tmp_path)
    return result, (tmp_path / "bank_00.asm").read_text().splitlines()


def test_keep_only_db_names_operand_and_counts_yield_dependent(tmp_path):
    result, lines = _keep_build(tmp_path, None, 0x86)
    assert "lda.w wram_test" in lines
    assert result.ram_operands == 1 and result.ram_operands_yield == 1


def test_strict_db_names_operand_without_yield_count(tmp_path):
    result, lines = _keep_build(tmp_path, 0x86, 0x86)
    assert "lda.w wram_test" in lines
    assert result.ram_operands == 1 and result.ram_operands_yield == 0


def test_unknown_db_in_both_views_stays_numeric(tmp_path):
    result, lines = _keep_build(tmp_path, None, None)
    assert "lda.w $1F0C" in lines
    assert result.ram_operands == 0


def test_traced_db_names_operand_and_is_not_yield_dependent(tmp_path):
    rom = make_rom({0x8000: b"\xAD\x0C\x1F\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.data_bank = {a: None for a in cm.instrs}
    cm.keep_data_bank = {a: 0x7F for a in cm.instrs}
    cm.traced_data_bank = {a: 0x7E for a in cm.instrs}
    result = emit(rom, cm, Symbols(ram={0x7E1F0C: "wram_test"}), tmp_path)
    assert "lda.w wram_test" in (tmp_path / "bank_00.asm").read_text().splitlines()
    assert result.ram_operands == 1 and result.ram_operands_yield == 0


def test_hardware_operand_from_keep_view_counts_yield_dependent(tmp_path):
    result, lines = _keep_build(tmp_path, None, 0x86, b"\x8D\x00\x21")
    assert "sta.w INIDISP" in lines
    assert result.hardware_operands_yield == 1


def _obj_structs(base=None):
    from tools.structs import Field, Struct

    fields = [Field("OBJ_ACTIVE", 0, 1), Field("OBJ_STATE", 1, 1), Field("OBJ_X_POS", 5, 2)]
    return {"obj": Struct("obj", base, fields)}


def _direct_build(tmp_path, code, d, structs=None, ram=None, db=None):
    rom = make_rom({0x8000: code + b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.data_bank = {a: db for a in cm.instrs}
    cm.direct_page = {a: d for a in cm.instrs} if d is not None else {}
    result = emit(rom, cm, Symbols(ram=ram or {}), tmp_path, structs=structs if structs is not None else _obj_structs())
    return rom, result, (tmp_path / "bank_00.asm").read_text().splitlines()


def test_direct_operand_uses_struct_field(tmp_path):
    rom, result, lines = _direct_build(tmp_path, b"\xA5\x01", "obj")
    assert "lda.b OBJ_STATE" in lines
    assert result.struct_operands == 1
    assert (tmp_path / "structs.asm").read_text().splitlines() == ["OBJ_STATE = $01"]
    assert assemble(tmp_path / "main.asm") == rom


def test_direct_operand_modes_use_field_and_offset(tmp_path):
    rom, result, lines = _direct_build(tmp_path, b"\xB5\x06\xB1\x05\xA7\x00\xD4\x05", "obj")
    assert "lda.b $06,x" in lines
    assert "lda.b (OBJ_X_POS),y" in lines
    assert "lda.b [OBJ_ACTIVE]" in lines
    assert "pei.b (OBJ_X_POS)" in lines
    assert result.struct_operands == 3
    assert assemble(tmp_path / "main.asm") == rom


def test_direct_operand_outside_fields_stays_numeric(tmp_path):
    _, result, lines = _direct_build(tmp_path, b"\xA5\x03", "obj")
    assert "lda.b $03" in lines
    assert result.struct_operands == 0
    assert not (tmp_path / "structs.asm").exists()


def test_direct_operand_unknown_d_stays_numeric(tmp_path):
    _, result, lines = _direct_build(tmp_path, b"\xA5\x01", None)
    assert "lda.b $01" in lines
    assert result.struct_operands == 0


def test_direct_operand_unmatched_number_stays_numeric(tmp_path):
    _, result, lines = _direct_build(tmp_path, b"\xA5\x01", 0x0E68)
    assert "lda.b $01" in lines
    assert result.struct_operands == 0


def test_direct_operand_number_matching_struct_base_uses_field(tmp_path):
    rom, result, lines = _direct_build(tmp_path, b"\xA5\x01", 0x0E68, _obj_structs(0x0E68))
    assert "lda.b OBJ_STATE" in lines
    assert result.struct_operands == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_direct_operand_d_zero_uses_ram_name(tmp_path):
    rom, result, lines = _direct_build(tmp_path, b"\xA5\x01\x95\x12", 0, ram={0x7E0001: "wram_test", 0x7E0010: "wram_pair"})
    assert "lda.b wram_test" in lines
    assert "sta.b $12,x" in lines
    assert result.ram_operands == 1 and result.struct_operands == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_direct_operand_d_zero_inside_sized_ram_symbol(tmp_path):
    rom = make_rom({0x8000: b"\x95\x12\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.direct_page = {a: 0 for a in cm.instrs}
    emit(rom, cm, Symbols(ram={0x7E0010: "wram_pair"}, sizes={"wram_pair": 4}), tmp_path)
    assert "sta.b $12,x" in (tmp_path / "bank_00.asm").read_text().splitlines()
    assert assemble(tmp_path / "main.asm") == rom


def test_direct_operand_d_zero_indexed_modes_stay_numeric(tmp_path):
    rom, result, lines = _direct_build(tmp_path, b"\xB5\x01\x96\x01\xA5\x01", 0, ram={0x7E0001: "wram_test"})
    assert lines.count("lda.b wram_test") == 1
    assert "lda.b $01,x" in lines and "stx.b $01,y" in lines
    assert result.ram_operands == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_structs_file_included_after_hardware(tmp_path):
    rom, _, _ = _direct_build(tmp_path, b"\xA5\x01\x8D\x00\x21", "obj", db=0x80)
    main = (tmp_path / "main.asm").read_text().splitlines()
    assert main.index('incsrc "hardware.asm"') < main.index('incsrc "structs.asm"') < main.index('incsrc "bank_00.asm"')


def _split_rom():
    rom = make_rom({0x8000: b"\x20\x08\x80\x20\x10\x80\x80\xFE\xA9\x01\x20\x0E\x80\x60\xEA\x60\x60", 0xFFFC: b"\x00\x80"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    symbols = Symbols({0x008008: "first_routine", 0x00800E: "second_routine", 0x008010: "after"})
    return rom, cm, symbols


def test_split_layout_assembles_to_same_bytes(tmp_path):
    from tools.layout import Piece, bank_view

    rom, cm, symbols = _split_rom()
    whole = tmp_path / "whole"
    emit(rom, cm, symbols, whole)
    layout = [
        Piece("engine/first.asm", 0, 0x008008, 0x00800E, "first_routine", "second_routine"),
        Piece("engine/second.asm", 0, 0x00800E, 0x008010, "second_routine", "after"),
    ]
    split = tmp_path / "split"
    written = emit(rom, cm, symbols, split, layout=layout)
    bank = (split / "bank_00.asm").read_text().splitlines()
    assert 'incsrc "engine/first.asm"' in bank and 'incsrc "engine/second.asm"' in bank
    assert (split / "engine" / "first.asm").read_text().splitlines()[0] == "first_routine:"
    assert (split / "engine" / "second.asm").read_text().splitlines() == ["second_routine:", "nop", "rts"]
    assert str(split / "engine" / "first.asm") in written
    assert bank_view(str(split), 0) == (whole / "bank_00.asm").read_text().splitlines()
    assert assemble(split / "main.asm") == assemble(whole / "main.asm") == rom


def test_emit_removes_stale_layout_pieces(tmp_path):
    from tools.layout import Piece

    rom, cm, symbols = _split_rom()
    emit(rom, cm, symbols, tmp_path, layout=[Piece("engine/first.asm", 0, 0x008008, 0x00800E, "first_routine", "second_routine")])
    (tmp_path / "notes.asm").write_text("keep\n")
    emit(rom, cm, symbols, tmp_path, layout=[Piece("menu/second.asm", 0, 0x00800E, 0x008010, "second_routine", "after")])
    assert not (tmp_path / "engine").exists()
    assert (tmp_path / "menu" / "second.asm").exists()
    assert (tmp_path / "notes.asm").exists()
    assert assemble(tmp_path / "main.asm") == rom


def test_layout_piece_past_the_rom_is_refused(tmp_path):
    from tools.layout import Piece

    rom, cm, symbols = _split_rom()
    with pytest.raises(ValueError, match=r"bank \$05, past the end of the ROM"):
        emit(rom, cm, symbols, tmp_path, layout=[Piece("engine/far.asm", 5, 0x058000, 0x058010, None, None)])


def _slot_structs():
    from tools.structs import Field, Struct

    fields = [Field("OBJ_ACTIVE", 0, 1), Field("OBJ_STATE", 1, 1), Field("OBJ_TYPE", 0x0A, 1)]
    return {"obj": Struct("obj", None, fields)}


def _index_build(tmp_path, code, regs, db=0, d=None):
    rom = make_rom({0x8000: code + b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.data_bank = {a: db for a in cm.instrs} if db is not None else {}
    cm.direct_page = {a: d for a in cm.instrs} if d is not None else {}
    cm.index_regs = {a: dict(regs) for a in cm.instrs} if regs else {}
    result = emit(rom, cm, Symbols(ram={}), tmp_path, structs=_slot_structs())
    return rom, result, (tmp_path / "bank_00.asm").read_text().splitlines()


def test_absolute_x_slot_field_is_named(tmp_path):
    rom, result, lines = _index_build(tmp_path, b"\xBD\x0A\x00", {"x": "obj"})
    assert "lda.w OBJ_TYPE,x" in lines
    assert result.index_struct_operands == 1
    assert result.struct_operands == 0
    assert (tmp_path / "structs.asm").read_text().splitlines() == ["OBJ_TYPE = $0A"]
    assert assemble(tmp_path / "main.asm") == rom


def test_absolute_y_uses_the_y_register(tmp_path):
    rom, result, lines = _index_build(tmp_path, b"\xB9\x01\x00\xBD\x01\x00", {"y": "obj"})
    assert "lda.w OBJ_STATE,y" in lines
    assert "lda.w $0001,x" in lines
    assert result.index_struct_operands == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_absolute_x_inner_offset_is_named_with_plus(tmp_path):
    from tools.structs import Field, Struct

    rom = make_rom({0x8000: b"\xBD\x06\x00\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.data_bank = {a: 0 for a in cm.instrs}
    cm.index_regs = {a: {"x": "obj"} for a in cm.instrs}
    emit(rom, cm, Symbols(ram={}), tmp_path, structs={"obj": Struct("obj", None, [Field("OBJ_X_POS", 5, 2)])})
    assert "lda.w OBJ_X_POS+1,x" in (tmp_path / "bank_00.asm").read_text().splitlines()
    assert assemble(tmp_path / "main.asm") == rom


def test_absolute_x_no_field_stays_numeric(tmp_path):
    _, result, lines = _index_build(tmp_path, b"\xBD\x03\x00", {"x": "obj"})
    assert "lda.w $0003,x" in lines
    assert result.index_struct_operands == 0


def test_absolute_x_unknown_stays_numeric(tmp_path):
    _, result, lines = _index_build(tmp_path, b"\xBD\x0A\x00", {})
    assert "lda.w $000A,x" in lines
    assert result.index_struct_operands == 0


def test_absolute_x_db_7f_stays_numeric(tmp_path):
    _, result, lines = _index_build(tmp_path, b"\xBD\x0A\x00", {"x": "obj"}, db=0x7F)
    assert "lda.w $000A,x" in lines
    assert result.index_struct_operands == 0


def test_absolute_x_db_unknown_stays_numeric(tmp_path):
    _, result, lines = _index_build(tmp_path, b"\xBD\x0A\x00", {"x": "obj"}, db=None)
    assert "lda.w $000A,x" in lines
    assert result.index_struct_operands == 0


def test_absolute_x_db_mirror_is_named(tmp_path):
    rom, result, lines = _index_build(tmp_path, b"\xBD\x0A\x00", {"x": "obj"}, db=0x80)
    assert "lda.w OBJ_TYPE,x" in lines
    assert assemble(tmp_path / "main.asm") == rom


def test_absolute_x_db_7e_is_named(tmp_path):
    _, result, lines = _index_build(tmp_path, b"\xBD\x0A\x00", {"x": "obj"}, db=0x7E)
    assert "lda.w OBJ_TYPE,x" in lines


def test_absolute_x_above_page_zero_is_not_a_slot_field(tmp_path):
    _, result, lines = _index_build(tmp_path, b"\xBD\x0A\x01", {"x": "obj"})
    assert "lda.w $010A,x" in lines
    assert result.index_struct_operands == 0


def test_direct_x_d_zero_slot_field_is_named(tmp_path):
    rom, result, lines = _index_build(tmp_path, b"\xB5\x01\x96\x00", {"x": "obj", "y": "obj"}, d=0)
    assert "lda.b OBJ_STATE,x" in lines
    assert "stx.b OBJ_ACTIVE,y" in lines
    assert result.index_struct_operands == 2
    assert assemble(tmp_path / "main.asm") == rom


def test_direct_x_d_zero_without_index_stays_numeric(tmp_path):
    _, result, lines = _index_build(tmp_path, b"\xB5\x01", {}, d=0)
    assert "lda.b $01,x" in lines
    assert result.index_struct_operands == 0


def test_direct_x_struct_d_stays_numeric(tmp_path):
    rom, result, lines = _index_build(tmp_path, b"\xD5\x00\xB5\x01", {"x": "obj"}, d="obj")
    assert "cmp.b $00,x" in lines
    assert "lda.b $01,x" in lines
    assert result.struct_operands == 0
    assert result.index_struct_operands == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_direct_x_into_an_array_field_is_named(tmp_path):
    from tools.emit import direct_operand
    from tools.structs import Field, Struct

    structs = {"part": Struct("part", None, [Field("PART_LINKS", 0x31, 6), Field("PART_X", 5, 2)])}
    ram = None
    assert direct_operand(ram, structs, 0x31, "part", "direct_y") == ("struct", "PART_LINKS", "PART_LINKS")
    assert direct_operand(ram, structs, 0x33, "part", "direct_x") == ("struct", "PART_LINKS", "PART_LINKS+2")
    assert direct_operand(ram, structs, 5, "part", "direct_x") is None


def test_direct_x_indirect_struct_d_stays_numeric(tmp_path):
    rom, result, lines = _index_build(tmp_path, b"\xA1\x01", {"x": "obj"}, d="obj")
    assert "lda.b ($01,x)" in lines
    assert result.struct_operands == 0
    assert assemble(tmp_path / "main.asm") == rom


def test_direct_plain_with_struct_d_is_still_named(tmp_path):
    _, result, lines = _index_build(tmp_path, b"\xA5\x01\xB1\x00", {"x": "obj"}, d="obj")
    assert "lda.b OBJ_STATE" in lines
    assert "lda.b (OBJ_ACTIVE),y" in lines
    assert result.struct_operands == 2


def test_index_named_operands_assemble_to_same_bytes(tmp_path):
    code = b"\xBD\x0A\x00\xB9\x01\x00\x9D\x00\x00\xBF\x0A\x00\x7E\xB5\x01\x95\x00"
    rom, result, lines = _index_build(tmp_path, code, {"x": "obj", "y": "obj"}, d=0)
    assert result.index_struct_operands == 5
    assert "lda.l $7E000A,x" in lines
    assert assemble(tmp_path / "main.asm") == rom


WEAPON_RAM = {0x7E1F83: "wram_sub_tanks", 0x7E1F87: "wram_weapon_energy"}
WEAPON_SIZES = {"wram_sub_tanks": 4, "wram_weapon_energy": 16}


def _indexed_build(tmp_path, code, bases, db=0x00, ram=None, sizes=None):
    from tools.hints import IndexedBase

    rom = make_rom({0x8000: code + b"\x60"})
    hints = Hints(indexed_bases=[IndexedBase(at, symbol) for at, symbol in bases])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    cm.data_bank = {a: db for a in cm.instrs} if db is not None else {}
    result = emit(rom, cm, Symbols(ram=WEAPON_RAM if ram is None else ram, sizes=WEAPON_SIZES if sizes is None else sizes), tmp_path)
    return rom, result, (tmp_path / "bank_00.asm").read_text().splitlines()


def test_indexed_bases_writes_relative_name(tmp_path):
    rom, result, lines = _indexed_build(tmp_path, b"\xBD\x85\x1F", [(0x8000, "wram_weapon_energy")])
    assert "lda.w wram_weapon_energy-2,x" in lines
    assert result.ram_operands == 1
    assert assemble(tmp_path / "main.asm") == rom


def test_indexed_bases_default_name_without_hint(tmp_path):
    _, _, lines = _indexed_build(tmp_path, b"\xBD\x85\x1F", [])
    assert "lda.w wram_sub_tanks+2,x" in lines


def test_indexed_bases_uses_plus_and_the_y_register(tmp_path):
    code = b"\xB9\x86\x1F\x99\x88\x1F\xB9\x87\x1F"
    rom, _, lines = _indexed_build(tmp_path, code, [(0x8000, "wram_weapon_energy"), (0x8003, "wram_weapon_energy"), (0x8006, "wram_weapon_energy")])
    assert "lda.w wram_weapon_energy-1,y" in lines
    assert "sta.w wram_weapon_energy+1,y" in lines
    assert "lda.w wram_weapon_energy,y" in lines
    assert assemble(tmp_path / "main.asm") == rom


def test_indexed_bases_assemble_to_same_bytes(tmp_path):
    code = b"\xBD\x85\x1F\xB9\x86\x1F\x9D\x85\x1F\xBF\x85\x1F\x7E"
    bases = [(0x8000, "wram_weapon_energy"), (0x8003, "wram_weapon_energy"), (0x8006, "wram_weapon_energy"), (0x8009, "wram_weapon_energy")]
    rom, result, lines = _indexed_build(tmp_path, code, bases)
    assert "lda.l wram_weapon_energy-2,x" in lines
    assert result.ram_operands == 4
    assert assemble(tmp_path / "main.asm") == rom


def test_indexed_bases_needs_a_known_data_bank(tmp_path):
    _, result, lines = _indexed_build(tmp_path, b"\xBD\x85\x1F", [(0x8000, "wram_weapon_energy")], db=None)
    assert "lda.w $1F85,x" in lines
    assert result.ram_operands == 0


def test_indexed_bases_ignores_a_non_indexed_instruction(tmp_path):
    _, _, lines = _indexed_build(tmp_path, b"\xAD\x85\x1F", [(0x8000, "wram_weapon_energy")])
    assert "lda.w wram_sub_tanks+2" in lines


def test_indexed_bases_ignores_a_far_symbol(tmp_path):
    ram = {0x7E1F87: "wram_weapon_energy", 0x7E1E00: "wram_far"}
    _, _, lines = _indexed_build(tmp_path, b"\xBD\x87\x1E\xBD\x87\x1F", [(0x8000, "wram_weapon_energy")], ram=ram, sizes={"wram_far": 1})
    assert "lda.w $1E87,x" in lines


def test_indexed_bases_ignores_a_symbol_that_is_not_ram(tmp_path):
    _, _, lines = _indexed_build(tmp_path, b"\xBD\x85\x1F", [(0x8000, "missing_symbol")])
    assert "lda.w wram_sub_tanks+2,x" in lines


SRAM = {0x700800: "sram_test"}


def test_long_sram_operand_named(tmp_path):
    rom, result, lines = _operand_build(tmp_path, b"\x8F\x00\x08\x70\xAF\x00\x08\x70", None, SRAM)
    assert "sta.l sram_test" in lines
    assert "lda.l sram_test" in lines
    assert result.ram_operands == 2
    assert assemble(tmp_path / "main.asm") == rom


def test_long_sram_operand_inside_sized_symbol_uses_offset(tmp_path):
    rom, _, lines = _operand_build(tmp_path, b"\xAF\x02\x08\x70", None, SRAM, {"sram_test": 4})
    assert "lda.l sram_test+2" in lines
    assert assemble(tmp_path / "main.asm") == rom


def test_long_sram_operand_above_the_sram_window_not_named(tmp_path):
    _, _, lines = _operand_build(tmp_path, b"\xAF\x00\x88\x70", None, SRAM)
    assert "lda.l $708800" in lines


def test_absolute_sram_operand_needs_an_sram_data_bank(tmp_path):
    rom, result, lines = _operand_build(tmp_path, b"\xAD\x00\x08", 0x70, SRAM)
    assert "lda.w sram_test" in lines
    assert result.ram_operands == 1
    assert assemble(tmp_path / "main.asm") == rom
    _, _, lines = _operand_build(tmp_path, b"\xAD\x00\x08", 0x00, SRAM)
    assert "lda.w $0800" in lines
    _, _, lines = _operand_build(tmp_path, b"\xAD\x00\x08", None, SRAM)
    assert "lda.w $0800" in lines


VARIANT_YAML = (
    "structs:\n"
    "  obj:\n"
    "    base: null\n"
    "    fields:\n"
    "    - {name: OBJ_STATE, offset: 1, size: 1}\n"
    "    - {name: OBJ_X_POS, offset: 5, size: 2}\n"
    "    - {name: OBJ_ANIM_FLAGS, offset: 0x0F, size: 1}\n"
    "  enemy_05:\n"
    "    extends: obj\n"
    "    drop: [OBJ_ANIM_FLAGS]\n"
    "    fields:\n"
    "    - {name: ENEMY_05_TIMER_HI, offset: 0x0F, size: 1}\n"
    "    - {name: ENEMY_05_HP, offset: 0x20, size: 1}\n"
)


def _variant_structs(tmp_path):
    from tools.structs import load_structs

    path = tmp_path / "structs_in.yaml"
    path.write_text(VARIANT_YAML)
    return load_structs(str(path))


def _variant_build(tmp_path, code, d="enemy_05"):
    out = tmp_path / "out"
    out.mkdir(exist_ok=True)
    rom = make_rom({0x8000: code + b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.data_bank = {a: None for a in cm.instrs}
    cm.direct_page = {a: d for a in cm.instrs}
    result = emit(rom, cm, Symbols(ram={}), out, structs=_variant_structs(tmp_path))
    return rom, result, (out / "bank_00.asm").read_text().splitlines(), out


def test_variant_field_named_by_inherited_name(tmp_path):
    _, result, lines, _ = _variant_build(tmp_path, b"\xA5\x05")
    assert "lda.b OBJ_X_POS" in lines
    assert result.struct_operands == 1


def test_variant_dropped_field_stays_numeric(tmp_path):
    _, result, lines, _ = _variant_build(tmp_path, b"\xA5\x0F", d="enemy_05")
    assert "lda.b ENEMY_05_TIMER_HI" in lines
    from tools.structs import load_structs

    text = VARIANT_YAML.replace("    - {name: ENEMY_05_TIMER_HI, offset: 0x0F, size: 1}\n", "")
    path = tmp_path / "dropped.yaml"
    path.write_text(text)
    out = tmp_path / "out2"
    out.mkdir()
    rom = make_rom({0x8000: b"\xA5\x0F\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.data_bank = {a: None for a in cm.instrs}
    cm.direct_page = {a: "enemy_05" for a in cm.instrs}
    emit(rom, cm, Symbols(ram={}), out, structs=load_structs(str(path)))
    assert "lda.b $0F" in (out / "bank_00.asm").read_text().splitlines()


def test_variant_own_field_named(tmp_path):
    _, result, lines, _ = _variant_build(tmp_path, b"\xA5\x20")
    assert "lda.b ENEMY_05_HP" in lines


def test_structs_asm_defines_each_field_once(tmp_path):
    _, _, _, out = _variant_build(tmp_path, b"\xA5\x05")
    rom = make_rom({0x8000: b"\xA5\x05\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    cm.data_bank = {a: None for a in cm.instrs}
    cm.direct_page = {a: "obj" for a in cm.instrs}
    out2 = tmp_path / "both"
    out2.mkdir()
    emit(rom, cm, Symbols(ram={}), out2, structs=_variant_structs(tmp_path))
    assert (out2 / "structs.asm").read_text().splitlines() == ["OBJ_X_POS = $05"]
    cm.direct_page = {a: "enemy_05" for a in cm.instrs}
    out3 = tmp_path / "variant_only"
    out3.mkdir()
    emit(rom, cm, Symbols(ram={}), out3, structs=_variant_structs(tmp_path))
    assert (out3 / "structs.asm").read_text().splitlines() == ["OBJ_X_POS = $05"]


def test_variant_names_assemble_to_same_bytes(tmp_path):
    rom, _, _, out = _variant_build(tmp_path, b"\xA5\x05\xA5\x0F\xA5\x20")
    assert assemble(out / "main.asm") == rom


def test_data_pointer_pair_into_an_asset_uses_an_offset(tmp_path):
    chunks = {0x018000: b"\xA2\x02\x81\xA9\x81\x60", 0x018100: bytes(range(1, 9))}
    hints = Hints(data_pointer_pairs=[DataPointerPair(0x018000, 0x018003)])
    assets = [Asset("blob", 0x018100, 8, "graphics")]
    rom, _, out = _data_pointer_emit(tmp_path, chunks, hints, assets=assets, entry=(0x018000, True, False))
    text = (out / "bank_01.asm").read_text()
    assert "ldx.w #data_018100+2&$FFFF" in text
    assert "lda.b #((data_018100+2)>>16)|$80" in text or "lda.b #(data_018100+2>>16)|$80" in text
    assert assemble(out / "main.asm") == rom
