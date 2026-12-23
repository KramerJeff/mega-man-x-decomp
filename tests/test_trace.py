import pytest

from tests.helpers import make_rom
from tools.trace import (
    CodeMap,
    CodePointer,
    CodePointerHalves,
    CodeTable,
    Conflict,
    DataPointer,
    DataPointerPair,
    DataTable,
    Entry,
    Hints,
    JumpTable,
    Stop,
    TableUse,
    load_hints,
    trace,
)


def run(chunks, hints=None, addr=0x8000, m8=True, x8=True):
    return trace(make_rom(chunks), [Entry(addr, m8, x8)], hints or Hints())


def test_rep_widens_following_immediate():
    cm = run({0x8000: b"\xC2\x20\xA9\x00\x10\x60"})
    assert cm.instrs[0x8002].size == 3


def test_sep_narrows_following_immediate():
    cm = run({0x8000: b"\xE2\x20\xA9\x01\x60"}, m8=False)
    assert cm.instrs[0x8002].size == 2


def test_jsr_target_becomes_label():
    cm = run({0x8000: b"\x20\x10\x80\x60", 0x8010: b"\x60"})
    assert 0x8010 in cm.labels
    assert 0x8010 in cm.instrs


def test_conflicting_widths_reported():
    cm = run({0x8000: b"\x20\x20\x80\xC2\x20\x20\x20\x80\x60", 0x8020: b"\xA9\x01\x00\x60"})
    assert cm.conflicts[0].addr == 0x8020


def test_conflict_not_retraced_and_deduped():
    cm = run({0x8000: b"\x20\x20\x80\x20\x20\x80\xC2\x20\x20\x20\x80\x60", 0x8020: b"\xEA\x60"})
    assert cm.conflicts == [Conflict(0x8020, (False, True), (True, True))]
    assert cm.flags[0x8020] == (False, True)


def test_jump_table_from_hints():
    chunks = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x20\x80\x30\x80", 0x8020: b"\x60", 0x8030: b"\x60"}
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=2, bank=0x00)])
    assert {0x8020, 0x8030} <= run(chunks, hints).labels


def test_unhinted_indirect_is_a_stop():
    cm = run({0x8000: b"\x7C\x10\x80"})
    assert cm.stops[0].reason == "indirect"


def test_unhinted_indirect_call_continues():
    cm = run({0x8000: b"\xFC\x10\x80\xEA\x60"})
    assert cm.stops[0].reason == "indirect"
    assert 0x8003 in cm.instrs


def test_bank_cross_stops():
    cm = run({0xFFFE: b"\xEA\xEA"}, addr=0xFFFE)
    assert cm.stops[0].reason == "bank_cross"
    assert 0xFFFF in cm.instrs


def test_bank_cross_on_long_operand():
    cm = run({0xFFFE: b"\xAD\x00\x80"}, addr=0xFFFE)
    assert cm.stops == [Stop(0xFFFE, "bank_cross")]
    assert 0xFFFE not in cm.instrs


def test_non_rom_jump_stops():
    cm = run({0x8000: b"\x22\x00\x00\x7E\x60"})
    assert cm.stops == [Stop(0x8000, "non_rom_target")]
    assert 0x7E0000 not in cm.labels


def test_non_rom_low_jsr_stops():
    cm = run({0x8000: b"\x20\x00\x20\x60"})
    assert cm.stops == [Stop(0x8000, "non_rom_target")]
    assert 0x8003 in cm.instrs


def test_brk_and_cop_end_path():
    for op in (0x00, 0x02):
        cm = run({0x8000: bytes([op, 0x00, 0xEA])})
        assert 0x8002 not in cm.instrs


def test_stp_ends_path():
    cm = run({0x8000: b"\xDB\xEA"})
    assert 0x8001 not in cm.instrs


def test_branch_continues_both_ways():
    cm = run({0x8000: b"\xD0\x02\xEA\xEA\x60"})
    assert {0x8002, 0x8004} <= set(cm.instrs)
    assert 0x8004 in cm.labels


def test_bra_ends_path():
    cm = run({0x8000: b"\x80\x02\xEA\xEA\x60"})
    assert 0x8002 not in cm.instrs
    assert 0x8004 in cm.instrs


def test_php_plp_restores_state():
    cm = run({0x8000: b"\x08\xC2\x30\x28\xA9\x01\x60"})
    assert cm.instrs[0x8004].size == 2
    assert cm.flags[0x8004] == (True, True)


def test_plp_with_empty_stack_is_stop_and_ends_path():
    cm = run({0x8000: b"\x28\xA9\x01\x60"})
    assert cm.stops == [Stop(0x8000, "plp_unknown")]
    assert 0x8001 not in cm.instrs


def test_xce_ignored():
    cm = run({0x8000: b"\xFB\xA9\x01\x60"})
    assert cm.instrs[0x8001].size == 2


def test_returns_hint_sets_state_after_call():
    chunks = {0x8000: b"\x20\x10\x80\xA9\x01\x00\x60", 0x8010: b"\x60"}
    hints = Hints(returns={0x8010: (False, True)})
    cm = run(chunks, hints)
    assert cm.instrs[0x8003].size == 3


def test_call_without_returns_hint_keeps_state():
    cm = run({0x8000: b"\x20\x10\x80\xA9\x01\x60", 0x8010: b"\x60"})
    assert cm.instrs[0x8003].size == 2


def test_hint_entries_are_traced():
    hints = Hints(entries=[Entry(0x9000, False, True)])
    cm = run({0x8000: b"\x60", 0x9000: b"\xA9\x01\x00\x60"}, hints)
    assert cm.instrs[0x9000].size == 3
    assert 0x9000 in cm.labels
    assert 0x8000 in cm.labels


def test_fastrom_mirror_is_same_address():
    cm = run({0x8000: b"\x22\x10\x80\x80\x60", 0x8010: b"\x60"})
    assert 0x8010 in cm.labels
    assert all(a < 0x800000 for a in cm.instrs)


def test_entry_canonicalised():
    cm = run({0x8000: b"\x60"}, addr=0x808000)
    assert 0x8000 in cm.instrs


def test_empty():
    cm = CodeMap.empty()
    assert cm.instrs == {} and cm.flags == {} and cm.labels == set()
    assert cm.conflicts == [] and cm.stops == []


def test_load_hints(tmp_path):
    p = tmp_path / "h.yaml"
    p.write_text(
        "jump_tables:\n  - {at: 0x8000, table: 0x8010, count: 2, bank: 0}\n"
        "returns:\n  0x8010: [false, true]\n"
        "entries:\n  - {addr: 0x9000, m8: true, x8: false}\n"
    )
    h = load_hints(str(p))
    assert h.jump_tables == [JumpTable(0x8000, 0x8010, 2, 0)]
    assert h.returns == {0x8010: (False, True)}
    assert h.entries == [Entry(0x9000, True, False)]


def test_load_hints_missing_keys(tmp_path):
    p = tmp_path / "h.yaml"
    p.write_text("{}\n")
    h = load_hints(str(p))
    assert h == Hints()


def test_committed_hints_file_loads():
    import os

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    assert isinstance(load_hints(os.path.join(root, "config", "hints.yaml")), Hints)


def test_branch_target_inherits_php_stack():
    cm = run({0x8000: b"\x08\xC2\x30\xD0\x01\xEA\x28\xA9\x01\x60"})
    assert cm.flags[0x8007] == (True, True)
    assert Stop(0x8006, "plp_unknown") not in cm.stops


def test_vector_entries_and_skipped():
    from tools.trace import vector_entries

    rom = make_rom({0xFFEA: b"\x00\x90", 0xFFEE: b"\x00\x01", 0xFFFC: b"\x00\x80", 0xFFE4: b"\x00\xA0", 0xFFE6: b"\x00\xB0"})
    entries, skipped = vector_entries(rom)
    assert {e.addr for e in entries} == {0x9000, 0x8000, 0xA000, 0xB000}
    assert all(e.m8 and e.x8 for e in entries)
    assert skipped == [("IRQ", 0x0100)]


def test_summarize_counts():
    from tools.trace import summarize

    cm = run({0x8000: b"\x20\x10\x80\x60", 0x8010: b"\x7C\x00\x80"})
    s = summarize(cm)
    assert s["instructions"] == 3
    assert s["code_bytes"] == 7
    assert s["labels"] == 2
    assert s["stops"] == {"indirect": 1}
    assert s["conflicts"] == 0


def test_load_hints_accepts_string_jump_table_and_returns(tmp_path):
    p = tmp_path / "hints.yaml"
    p.write_text(
        'jump_tables:\n- {at: "$80:83E8", table: "$80:8400", count: 2, bank: "$80"}\n'
        'returns:\n  "$80:9000": [false, true]\n'
    )
    h = load_hints(str(p))
    assert h.jump_tables == [JumpTable(0x8083E8, 0x808400, 2, 0x80)]
    assert h.returns == {0x009000: (False, True)}


def test_load_hints_jump_table_missing_key(tmp_path):
    p = tmp_path / "hints.yaml"
    p.write_text(
        "jump_tables:\n- {at: 0x8000, table: 0x8010, count: 2, bank: 0}\n"
        "- {at: 0x8000, table: 0x8010, count: 2}\n"
    )
    with pytest.raises(ValueError, match="bank.*1|1.*bank"):
        load_hints(str(p))


def test_trace_project_uses_vectors_and_hints_once(tmp_path, monkeypatch):
    import tools.trace as tr

    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text("entries:\n- {addr: 0x9000, m8: true, x8: true}\n")
    rom = make_rom({0xFFFC: b"\x00\x80", 0x8000: b"\x60", 0x9000: b"\x60"})
    seen = []
    real = tr.trace

    def spy(rom, entries, hints, **kwargs):
        seen.append([e.addr for e in entries])
        return real(rom, entries, hints, **kwargs)

    monkeypatch.setattr(tr, "trace", spy)
    cm = tr.trace_project(rom, str(tmp_path))
    assert seen == [[0x8000]]
    assert {0x8000, 0x9000} <= cm.labels


def test_entry_inside_instruction_is_one_overlap_stop():
    cm = run({0x8000: b"\x20\x02\x80\x60"})
    overlaps = [s for s in cm.stops if s.reason == "overlap"]
    assert overlaps == [Stop(0x8002, "overlap")]
    assert sorted(cm.instrs) == [0x8000, 0x8003]
    assert sum(i.size for i in cm.instrs.values()) == 4


def test_overlap_stop_deduped_per_address():
    cm = run({0x8000: b"\x20\x02\x80\x20\x02\x80\x60"})
    assert [s.addr for s in cm.stops if s.reason == "overlap"] == [0x8002]


def test_inline_table_stops_at_lowest_target():
    rom = make_rom({0x8000: b"\x7C\x03\x80" + b"\x09\x80\x0A\x80" + b"\x00" + b"\x60\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert [t.count for t in cm.auto_tables] == [2] and {0x8009, 0x800A} <= cm.labels


def test_rejected_guess_is_a_stop():
    rom = make_rom({0x8000: b"\x7C\x03\x80\x09\x80\x0A\x80\x00\x60\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(reject=[0x8000]))
    assert cm.auto_tables == [] and cm.stops[0].reason == "indirect"


def test_hint_beats_guess():
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8003, count=1, bank=0)])
    rom = make_rom({0x8000: b"\x7C\x03\x80\x09\x80\x0A\x80\x00\x60\x60"})
    assert trace(rom, [Entry(0x8000, True, True)], hints).auto_tables == []


def test_auto_table_is_marked_auto():
    rom = make_rom({0x8000: b"\x7C\x03\x80\x09\x80\x00\x60\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert cm.auto_tables[0].auto is True


def test_auto_tables_can_be_turned_off():
    rom = make_rom({0x8000: b"\x7C\x03\x80\x09\x80\x00\x60\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(), auto_tables=False)
    assert cm.auto_tables == [] and cm.stops[0].reason == "indirect"


def test_no_valid_word_means_no_table():
    rom = make_rom({0x8000: b"\x7C\x03\x80\x00\x00"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert cm.auto_tables == [] and cm.stops[0].reason == "indirect"


def test_jsr_indirect_x_guess():
    rom = make_rom({0x8000: b"\xFC\x03\x80\x09\x80\x00\x60\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert [t.count for t in cm.auto_tables] == [1]


def test_table_not_adjacent_is_not_guessed():
    rom = make_rom({0x8000: b"\x7C\x10\x80\x09\x80\x00\x60\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert cm.auto_tables == []


def test_table_capped_at_128_entries():
    words = b"".join((0xA000 + 2 * i).to_bytes(2, "little") for i in range(200))
    rom = make_rom({0x8000: b"\x7C\x03\x80" + words})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert cm.auto_tables[0].count == 128


def test_table_stops_at_bank_end():
    rom = make_rom({0xFFF8: b"\x7C\xFB\xFF" + b"\xFF\xFF\xFF\xFF\xFF\xFF"})
    cm = trace(rom, [Entry(0xFFF8, True, True)], Hints())
    assert cm.auto_tables[0].count == 2


def test_load_hints_reads_reject(tmp_path):
    path = tmp_path / "hints.yaml"
    path.write_text('reject:\n  - "$00:8000"\n  - 0x9000\n', encoding="utf-8")
    assert load_hints(str(path)).reject == [0x8000, 0x9000]


IMM16 = b"\xA9\x00\x90\x60"


def test_code_pointer_makes_target_entry_and_label():
    hints = Hints(code_pointers=[CodePointer(at=0x8000, bank=0x00, m8=True, x8=True)])
    cm = run({0x8000: IMM16, 0x9000: b"\xEA\x60"}, hints, m8=False)
    assert 0x9000 in cm.labels
    assert 0x9000 in cm.instrs


def test_immediate_without_hint_adds_nothing():
    cm = run({0x8000: IMM16, 0x9000: b"\xEA\x60"}, m8=False)
    assert 0x9000 not in cm.labels
    assert 0x9000 not in cm.instrs


def test_code_pointer_uses_hint_widths():
    hints = Hints(code_pointers=[CodePointer(at=0x8000, bank=0x00, m8=False, x8=True)])
    cm = run({0x8000: IMM16, 0x9000: b"\xA9\x01\x00\x60"}, hints, m8=False)
    assert cm.instrs[0x9000].size == 3
    assert cm.flags[0x9000] == (False, True)


def test_code_pointer_uses_hint_bank():
    hints = Hints(code_pointers=[CodePointer(at=0x8000, bank=0x01, m8=True, x8=True)])
    cm = run({0x8000: IMM16, 0x019000: b"\x60"}, hints, m8=False)
    assert 0x019000 in cm.instrs


def test_code_pointer_to_non_rom_is_a_stop():
    hints = Hints(code_pointers=[CodePointer(at=0x8000, bank=0x7E, m8=True, x8=True)])
    cm = run({0x8000: IMM16}, hints, m8=False)
    assert [(s.addr, s.reason) for s in cm.stops] == [(0x8000, "non_rom_target")]


def test_code_table_adds_entries():
    words = b"\x00\x90\x00\x91\x00\x92"
    chunks = {0x8000: b"\x60", 0x8100: words, 0x9000: b"\x60", 0x9100: b"\x60", 0x9200: b"\x60"}
    hints = Hints(code_tables=[CodeTable(table=0x8100, count=3, bank=0x00, m8=True, x8=True)])
    cm = run(chunks, hints)
    assert {0x9000, 0x9100, 0x9200} <= cm.labels
    assert {0x9000, 0x9100, 0x9200} <= set(cm.instrs)


def test_code_table_widths_and_stride():
    chunks = {0x8000: b"\x60", 0x8100: b"\x00\x90\xFF\xFF\x00\x91", 0x9000: b"\xA9\x01\x00\x60", 0x9100: b"\x60"}
    hints = Hints(code_tables=[CodeTable(0x8100, 2, 0x00, False, True, stride=4)])
    cm = run(chunks, hints)
    assert cm.flags[0x9000] == (False, True)
    assert 0x9100 in cm.instrs


def test_code_table_long_reads_three_byte_entries():
    chunks = {0x8000: b"\x60", 0x8100: b"\x00\x90\x01\x00\x91\x02", 0x019000: b"\x60", 0x029100: b"\x60"}
    hints = Hints(code_tables=[CodeTable(0x8100, 2, 0x00, True, True, stride=3, long=True)])
    cm = run(chunks, hints)
    assert {0x019000, 0x029100} <= set(cm.instrs)


def test_code_table_non_rom_entry_is_a_stop():
    chunks = {0x8000: b"\x60", 0x8100: b"\x00\x90\x7E"}
    hints = Hints(code_tables=[CodeTable(0x8100, 1, 0x00, True, True, long=True, stride=3)])
    cm = run(chunks, hints)
    assert any(s.reason == "non_rom_target" for s in cm.stops)


def test_load_hints_reads_code_pointers_and_tables(tmp_path):
    path = tmp_path / "hints.yaml"
    path.write_text(
        "code_pointers:\n  - {at: '$00:807F', bank: '$00', m8: true, x8: false}\n"
        "code_tables:\n  - {table: '$00:8100', count: 3, bank: '$01', m8: true, x8: true}\n"
        "  - {table: '$00:8200', count: 2, bank: '$00', m8: true, x8: true, long: true}\n"
        "  - {table: '$00:8300', count: 2, bank: '$00', m8: true, x8: true, stride: 4}\n",
        encoding="utf-8",
    )
    h = load_hints(str(path))
    assert h.code_pointers == [CodePointer(0x807F, 0, True, False)]
    assert h.code_tables[0] == CodeTable(0x8100, 3, 1, True, True)
    assert h.code_tables[1].long is True and h.code_tables[1].stride == 3
    assert h.code_tables[2].stride == 4


def test_load_hints_defaults_empty(tmp_path):
    path = tmp_path / "hints.yaml"
    path.write_text("entries: []\n", encoding="utf-8")
    h = load_hints(str(path))
    assert h.code_pointers == [] and h.code_tables == []


def test_load_hints_code_pointer_missing_key(tmp_path):
    path = tmp_path / "hints.yaml"
    path.write_text("code_pointers:\n  - {at: '$00:807F', bank: '$00', m8: true}\n", encoding="utf-8")
    with pytest.raises(ValueError, match=r"code_pointers\[0\].*x8"):
        load_hints(str(path))


def test_load_hints_code_table_missing_key(tmp_path):
    path = tmp_path / "hints.yaml"
    path.write_text(
        "code_tables:\n  - {table: '$00:8100', count: 3, bank: '$00', m8: true, x8: true}\n  - {table: '$00:8100', bank: '$00', m8: true, x8: true}\n",
        encoding="utf-8",
    )
    with pytest.raises(ValueError, match=r"code_tables\[1\].*count"):
        load_hints(str(path))


def test_auto_table_bound_by_lowest_target_alone():
    rom = make_rom({0x8000: b"\x7C\x03\x80\x00\x90\x07\x80\x00\x90\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert cm.auto_tables[0].count == 2


INLINE_CHUNKS = {0x8000: b"\x20\x10\x80\x34\x12\x60", 0x8010: b"\x60"}


def test_inline_args_resume_after_bytes():
    cm = run(INLINE_CHUNKS, Hints(inline_args={0x8010: 2}))
    assert 0x8003 not in cm.instrs
    assert cm.instrs[0x8005].mnemonic == "RTS"
    assert cm.inline_data == {0x8003: 2}


def test_inline_args_long_call():
    chunks = {0x8000: b"\x22\x10\x80\x00\x34\x12\x60", 0x8010: b"\x6B"}
    cm = run(chunks, Hints(inline_args={0x8010: 2}))
    assert cm.instrs[0x8006].mnemonic == "RTS"
    assert cm.inline_data == {0x8004: 2}


def test_no_inline_hint_decodes_bytes_as_code():
    cm = run(INLINE_CHUNKS)
    assert 0x8003 in cm.instrs
    assert cm.inline_data == {}


def test_inline_args_crossing_bank_end_stops():
    chunks = {0xFFFC: b"\x20\x10\x80", 0x8010: b"\x60"}
    cm = run(chunks, Hints(inline_args={0x8010: 4}), addr=0xFFFC)
    assert Stop(0xFFFC, "bank_cross") in cm.stops


def test_inline_args_with_returns_hint_applies_to_resumed_path():
    chunks = {0x8000: b"\x20\x10\x80\x34\x12\xA9\x01\x00\x60", 0x8010: b"\x60"}
    hints = Hints(inline_args={0x8010: 2}, returns={0x8010: (False, True)})
    cm = run(chunks, hints)
    assert cm.instrs[0x8005].size == 3


def test_path_landing_in_inline_bytes_overlaps():
    chunks = {0x8000: b"\x20\x10\x80\xEA\xEA\x60", 0x8010: b"\x60"}
    hints = Hints(inline_args={0x8010: 2})
    cm = trace(make_rom(chunks), [Entry(0x8004, True, True), Entry(0x8000, True, True)], hints)
    assert 0x8004 not in cm.instrs
    assert Stop(0x8004, "overlap") in cm.stops


def test_load_hints_inline_args(tmp_path):
    p = tmp_path / "h.yaml"
    p.write_text('inline_args:\n  "$80:8010": 2\n  0x9000: 1\n')
    assert load_hints(str(p)).inline_args == {0x8010: 2, 0x9000: 1}


def test_load_hints_inline_args_rejects_non_positive(tmp_path):
    p = tmp_path / "h.yaml"
    p.write_text('inline_args:\n  "$80:8010": 0\n')
    with pytest.raises(ValueError, match="8010"):
        load_hints(str(p))


def unused(chunks, hints, entries=None, **kw):
    rom = make_rom(chunks)
    return trace(rom, entries or [Entry(0x8000, True, True)], hints, **kw).unused_hints


def test_unused_hints_empty_by_default():
    assert CodeMap.empty().unused_hints == []
    assert run({0x8000: b"\x60"}).unused_hints == []


def test_unused_jump_table_hint():
    hints = Hints(jump_tables=[JumpTable(0x9000, 0x9010, 1, 0), JumpTable(0x8000, 0x8003, 1, 0)])
    chunks = {0x8000: b"\x7C\x03\x80\x10\x80", 0x8010: b"\x60"}
    assert unused(chunks, hints) == [("jump_table", "$00:9000")]


def test_unused_code_pointer_hint_for_eight_bit_immediate():
    hints = Hints(code_pointers=[CodePointer(0x8000, 0, True, True)])
    chunks = {0x8000: b"\xA9\x00\x60", 0x9000: b"\x60"}
    assert unused(chunks, hints) == [("code_pointer", "$00:8000")]


def test_used_code_pointer_hint_for_sixteen_bit_immediate():
    chunks = {0x8000: b"\xC2\x20\xA9\x00\x90\x60", 0x9000: b"\x60"}
    hints = Hints(code_pointers=[CodePointer(0x8002, 0, True, True)])
    assert unused(chunks, hints) == []


def test_code_pointer_ignores_absolute_operand():
    hints = Hints(code_pointers=[CodePointer(0x8000, 0, True, True)])
    chunks = {0x8000: b"\xAD\x00\x90\x60", 0x9000: b"\x60"}
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert 0x9000 not in cm.instrs
    assert cm.unused_hints == [("code_pointer", "$00:8000")]


def test_unused_code_pointer_never_reached():
    hints = Hints(code_pointers=[CodePointer(0x9000, 0, True, True)])
    assert unused({0x8000: b"\x60"}, hints) == [("code_pointer", "$00:9000")]


def test_unused_code_table_hint_when_bad():
    hints = Hints(code_tables=[CodeTable(0x8100, 0, 0, True, True)])
    assert unused({0x8000: b"\x60"}, hints) == [("code_table", "$00:8100")]


def test_used_code_table_hint():
    hints = Hints(code_tables=[CodeTable(0x8100, 1, 0, True, True)])
    assert unused({0x8000: b"\x60", 0x8100: b"\x00\x90", 0x9000: b"\x60"}, hints) == []


def test_unused_returns_hint_when_callee_not_called():
    hints = Hints(returns={0x8010: (False, True), 0x8020: (True, True), 0x8030: (True, True)})
    chunks = {0x8000: b"\x20\x10\x80\x22\x20\x80\x00\x4C\x30\x80", 0x8010: b"\x60", 0x8020: b"\x6B"}
    assert unused(chunks, hints) == [("returns", "$00:8030")]


def test_unused_inline_args_hint_when_callee_not_called():
    hints = Hints(inline_args={0x8010: 2, 0x8020: 1})
    chunks = {0x8000: b"\x20\x10\x80\x01\x02\x60", 0x8010: b"\x60"}
    assert unused(chunks, hints) == [("inline_args", "$00:8020")]


def test_unused_entry_hint_that_cannot_decode():
    hints = Hints(entries=[Entry(0x9000, True, True), Entry(0x7E8000, True, True)])
    chunks = {0x8000: b"\x20\x02\x80\x60", 0x9000: b"\x60"}
    assert unused(chunks, hints) == [("entry", "$7E:8000")]


def test_unused_hints_sorted_by_kind_then_address():
    hints = Hints(
        returns={0x9100: (True, True), 0x9000: (True, True)},
        jump_tables=[JumpTable(0xA000, 0xA010, 1, 0)],
    )
    assert unused({0x8000: b"\x60"}, hints) == [
        ("jump_table", "$00:A000"),
        ("returns", "$00:9000"),
        ("returns", "$00:9100"),
    ]


def test_backward_target_does_not_end_auto_table():
    rom = make_rom({0x8000: b"\x7C\x03\x80\x00\x80\x00\x90\x00\x00", 0x9000: b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert cm.auto_tables[0].count == 2
    assert 0x9000 in cm.instrs


def test_forward_target_still_ends_auto_table():
    rom = make_rom({0x8000: b"\x7C\x03\x80\x00\x90\x07\x80\x00\x90\x60"})
    assert trace(rom, [Entry(0x8000, True, True)], Hints()).auto_tables[0].count == 2


def test_fall_through_after_jsr_indexed_table_overlaps():
    rom = make_rom({0x8000: b"\xFC\x03\x80\x09\x80\x00\x60\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert 0x8003 not in cm.instrs
    assert Stop(0x8003, "overlap") in cm.stops


def test_path_into_hinted_jump_table_overlaps():
    hints = Hints(jump_tables=[JumpTable(0x8000, 0x8003, 1, 0)])
    rom = make_rom({0x8000: b"\xFC\x03\x80\xEA\xEA\x60", 0x80EA: b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert 0x8003 not in cm.instrs
    assert Stop(0x8003, "overlap") in cm.stops


def test_entry_into_code_table_overlaps():
    hints = Hints(code_tables=[CodeTable(0x8100, 1, 0, True, True)])
    rom = make_rom({0x8000: b"\x60", 0x8100: b"\xEA\x90", 0x90EA: b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x8100, True, True)], hints)
    assert 0x8100 not in cm.instrs
    assert Stop(0x8100, "overlap") in cm.stops


def test_instruction_straddling_table_overlaps():
    hints = Hints(code_tables=[CodeTable(0x8002, 1, 0, True, True)])
    rom = make_rom({0x8000: b"\xAD\x03\x90", 0x8002: b"\x00\x90", 0x9000: b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert 0x8000 not in cm.instrs
    assert Stop(0x8000, "overlap") in cm.stops


CONFLICT_CHUNKS = {
    0x8000: b"\x4C\x00\xA0",
    0x9000: b"\x4C\x00\xA0",
    0xA000: b"\xA9\x01\x00\x60",
    0xB000: b"\xC2\x20\x4C\x00\xA0",
}


def snapshot(cm):
    return (cm.conflicts, cm.flags, cm.labels, sorted(cm.instrs))


def test_entry_order_does_not_change_result():
    rom = make_rom(CONFLICT_CHUNKS)
    entries = [Entry(0x8000, True, True), Entry(0x9000, False, True), Entry(0xB000, True, True)]
    forward = trace(rom, entries, Hints())
    backward = trace(rom, list(reversed(entries)), Hints())
    assert forward.conflicts
    assert snapshot(forward) == snapshot(backward)


def test_hint_entry_order_does_not_change_result():
    rom = make_rom(CONFLICT_CHUNKS)
    entries = [Entry(0x8000, True, True), Entry(0x9000, False, True), Entry(0xB000, True, True)]
    forward = trace(rom, [], Hints(entries=entries))
    backward = trace(rom, [], Hints(entries=list(reversed(entries))))
    assert snapshot(forward) == snapshot(backward)


def test_earlier_decoded_instruction_is_kept_but_inline_recorded():
    chunks = {0x8000: b"\x20\x10\x80\x34\x12\x60", 0x8010: b"\x60", 0x9000: b"\x4C\x00\x80"}
    hints = Hints(inline_args={0x8010: 2})
    cm = trace(make_rom(chunks), [Entry(0x8003, True, True), Entry(0x9000, True, True)], hints)
    assert 0x8003 in cm.instrs
    assert cm.inline_data == {0x8003: 2}


def test_summarize_excludes_instructions_inside_inline_bytes():
    from tools.trace import summarize

    chunks = {0x8000: b"\x20\x10\x80\x34\x12\x60", 0x8010: b"\x60", 0x9000: b"\x4C\x00\x80"}
    hints = Hints(inline_args={0x8010: 2})
    cm = trace(make_rom(chunks), [Entry(0x8003, True, True), Entry(0x9000, True, True)], hints)
    assert summarize(cm)["code_bytes"] == 3 + 1 + 1 + 3


def test_tcs_clears_php_stack():
    cm = run({0x8000: b"\x08\xC2\x30\x1B\x28\xA9\x01\x60"})
    assert Stop(0x8004, "plp_unknown") in cm.stops
    assert 0x8005 not in cm.instrs


def test_txs_clears_php_stack():
    cm = run({0x8000: b"\x08\x9A\x28\x60"})
    assert Stop(0x8002, "plp_unknown") in cm.stops


def test_hinted_jump_table_recorded():
    chunks = {0x8000: b"\x7C\x10\x80", 0x8010: b"\x20\x80\x30\x80", 0x8020: b"\x60", 0x8030: b"\x60"}
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=2, bank=0x00)])
    cm = run(chunks, hints)
    assert cm.tables == {0x8010: TableUse(0x8010, 2, 2, False, 0x00, "jump")}


def test_auto_table_recorded_as_auto():
    rom = make_rom({0x8000: b"\x7C\x03\x80\x09\x80\x0A\x80\x00\x60\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert cm.tables == {0x8003: TableUse(0x8003, 2, 2, False, 0x00, "auto")}


def test_code_table_recorded():
    chunks = {0x8000: b"\x60", 0x8100: b"\x00\x90\x00\x91", 0x9000: b"\x60", 0x9100: b"\x60"}
    hints = Hints(code_tables=[CodeTable(table=0x8100, count=2, bank=0x00, m8=True, x8=True)])
    assert run(chunks, hints).tables == {0x8100: TableUse(0x8100, 2, 2, False, 0x00, "code")}


def test_code_table_long_recorded_with_stride_3():
    chunks = {0x8000: b"\x60", 0x8100: b"\x00\x90\x01\x00\x91\x02", 0x019000: b"\x60", 0x029100: b"\x60"}
    hints = Hints(code_tables=[CodeTable(0x8100, 2, 0x00, True, True, stride=3, long=True)])
    use = run(chunks, hints).tables[0x8100]
    assert use.stride == 3 and use.long and use.kind == "code"


def test_code_pointer_site_recorded():
    hints = Hints(code_pointers=[CodePointer(at=0x8000, bank=0x00, m8=True, x8=True)])
    cm = run({0x8000: b"\xA9\x2C\x85\x60", 0x852C: b"\x60"}, hints, m8=False)
    assert cm.code_pointer_sites == {0x8000: 0x852C}


def test_unapplied_hints_not_recorded():
    hints = Hints(
        jump_tables=[JumpTable(0x9000, 0x9010, 1, 0)],
        code_pointers=[CodePointer(0x9000, 0, True, True)],
        code_tables=[CodeTable(0x8100, 0, 0, True, True)],
    )
    cm = run({0x8000: b"\x60"}, hints)
    assert cm.tables == {} and cm.code_pointer_sites == {}


def test_empty_has_no_tables():
    cm = CodeMap.empty()
    assert cm.tables == {} and cm.code_pointer_sites == {}


def test_shared_table_keeps_larger_count():
    chunks = {0x8000: b"\x60", 0x8020: b"\x00\x90\x00\x90\x00\x90\x00\x90", 0x9000: b"\x60"}
    rom = make_rom(chunks)
    small = CodeTable(table=0x8020, count=2, bank=0x00, m8=True, x8=True)
    large = CodeTable(table=0x8020, count=4, bank=0x00, m8=True, x8=True)
    for order in ([small, large], [large, small]):
        cm = trace(rom, [Entry(0x8000, True, True)], Hints(code_tables=order))
        assert cm.tables[0x8020].count == 4


def test_phk_plb_sets_instruction_bank_with_mirror_bit():
    cm = run({0x018000: b"\x4B\xAB\xEA\x60"}, addr=0x018000)
    assert cm.data_bank[0x018002] == 0x81


def test_lda_pha_plb_sets_immediate():
    cm = run({0x8000: b"\xA9\x86\x48\xAB\xEA\x60"})
    assert cm.data_bank[0x8004] == 0x86


def test_pha_without_preceding_immediate_is_unknown():
    cm = run({0x8000: b"\xEA\x48\xAB\xEA\x60"})
    assert cm.data_bank[0x8003] is None


def test_pea_plb_takes_low_byte_first():
    cm = run({0x8000: b"\xF4\x86\x7E\xAB\xAB\xEA\x60"})
    assert cm.data_bank[0x8004] == 0x86 and cm.data_bank[0x8005] == 0x7E


def test_plb_on_empty_stack_is_unknown():
    cm = run({0x8000: b"\xAB\xEA\x60"})
    assert cm.data_bank[0x8001] is None


def test_tcs_clears_stack():
    cm = run({0x8000: b"\x4B\x1B\xAB\xEA\x60"})
    assert cm.data_bank[0x8003] is None


def test_php_plp_do_not_disturb_pushed_bank():
    cm = run({0x8000: b"\xA9\x05\x48\x08\x28\xAB\xEA\x60"})
    assert cm.data_bank[0x8006] == 0x05


def test_two_values_meet_unknown():
    chunks = {0x8000: b"\xF0\x06\xA9\x01\x48\xAB\x80\x04"}
    chunks[0x8008] = b"\xA9\x02\x48\xAB"
    chunks[0x800C] = b"\xEA\x60"
    cm = run(chunks)
    assert cm.data_bank[0x8006] == 0x01
    assert cm.data_bank[0x800C] is None


def test_mvn_sets_destination_bank():
    cm = run({0x8000: b"\xC2\x30\x54\x7F\x80\xEA\x60"})
    assert cm.data_bank[0x8005] == 0x7F


def test_call_passes_db_and_caller_keeps_it():
    chunks = {0x8000: b"\xA9\x01\x48\xAB\x20\x20\x80\xEA\x60", 0x8020: b"\xEA\x60"}
    cm = run(chunks)
    assert cm.data_bank[0x8020] == 0x01
    assert cm.data_bank[0x8007] == 0x01


def test_callee_pla_does_not_see_caller_stack():
    chunks = {0x8000: b"\xA9\x01\x48\x20\x20\x80\x60", 0x8020: b"\xAB\xEA\x60"}
    cm = run(chunks)
    assert cm.data_bank[0x8021] is None


def test_data_banks_hint_sets_value():
    cm = run({0x8000: b"\xEA\xEA\x60"}, Hints(data_banks={0x8001: 0x05}))
    assert cm.data_bank[0x8000] is None
    assert cm.data_bank[0x8001] == 0x05
    assert cm.data_bank[0x8002] == 0x05


def test_data_bank_tracking_does_not_change_trace_results(monkeypatch):
    import tools.trace as tr

    chunks = {0x8000: b"\xA9\x01\x48\xAB\x20\x20\x80\x60", 0x8020: b"\xEA\x60"}
    with_tracking = run(chunks)
    monkeypatch.setattr(tr, "track_data_bank", lambda cm, hints: {})
    without = run(chunks)
    assert set(with_tracking.data_bank) == set(with_tracking.instrs)
    for name in ("instrs", "flags", "labels", "stops", "conflicts"):
        assert getattr(with_tracking, name) == getattr(without, name)


def test_code_pointer_target_inherits_db_at_site():
    chunks = {0x8000: b"\xA9\x86\x48\xAB\xC2\x20\xA9\x20\x80\x60", 0x8020: b"\xEA\x60"}
    hints = Hints(code_pointers=[CodePointer(at=0x8006, bank=0, m8=True, x8=True)])
    cm = run(chunks, hints)
    assert cm.data_bank[0x8020] == 0x86


def test_code_table_target_inherits_db_from_user_instruction():
    chunks = {
        0x8000: b"\xA9\x86\x48\xAB\xBD\x30\x80\x60",
        0x068030: b"\x40\x80",
        0x068040: b"\xEA\x60",
    }
    hints = Hints(code_tables=[CodeTable(table=0x068030, count=1, bank=6, m8=True, x8=True)])
    cm = run(chunks, hints)
    assert cm.data_bank[0x068040] == 0x86


def test_code_table_target_without_user_is_unknown():
    chunks = {0x8000: b"\x60", 0x8030: b"\x40\x80", 0x8040: b"\xEA\x60"}
    hints = Hints(code_tables=[CodeTable(table=0x8030, count=1, bank=0, m8=True, x8=True)])
    assert run(chunks, hints).data_bank[0x8040] is None


def test_phx_phy_after_8bit_immediate_push_it():
    cm = run({0x8000: b"\xA2\x05\xDA\xAB\xA0\x06\x5A\xAB\xEA\x60"})
    assert cm.data_bank[0x8004] == 0x05 and cm.data_bank[0x8008] == 0x06


@pytest.mark.parametrize("load,push", [(0xA9, 0x48), (0xA2, 0xDA), (0xA0, 0x5A)])
def test_16bit_immediate_push_is_high_then_low(load, push):
    code = bytes([0xC2, 0x30, load, 0x34, 0x12, push, 0xAB, 0xAB, 0xEA, 0x60])
    cm = run({0x8000: code})
    assert cm.data_bank[0x8007] == 0x34 and cm.data_bank[0x8008] == 0x12


def test_data_banks_hint_marked_used_only_at_instruction_start():
    hints = Hints(data_banks={0x8001: 0x05, 0x9000: 0x05})
    cm = run({0x8000: b"\xEA\xEA\x60"}, hints)
    assert ("data_bank", "$00:9000") in cm.unused_hints
    assert ("data_bank", "$00:8001") not in cm.unused_hints


SET_DB_86 = b"\xA9\x86\x48\xAB"


def test_callee_sets_db_caller_takes_it():
    chunks = {0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60", 0x8020: b"\xA9\x7E\x48\xAB\x60"}
    assert run(chunks).data_bank[0x8007] == 0x7E


def test_callee_restores_db_caller_keeps():
    chunks = {0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60", 0x8020: b"\x8B\xA9\x7E\x48\xAB\xAB\x60"}
    assert run(chunks).data_bank[0x8007] == 0x86


DROP_DB = b"\x8B\xA9\x7E\x48\xAB\x20\x40\x80\xAB\x60"


def test_callee_that_returns_to_the_callers_caller_passes_its_db_on():
    chunks = {0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60", 0x8020: DROP_DB, 0x8040: b"\x68\x68\x68\x60"}
    cm = run(chunks)
    assert cm.dropping_callees == {0x8040}
    assert cm.data_bank[0x8007] is None


def test_callee_that_returns_to_the_callers_caller_passes_its_d_on():
    cm = run({
        0x8000: b"\xF4\xA8\x0B\x2B\x20\x00\x90\xA5\x01\x60",
        0x9000: b"\x0B\xF4\x00\x10\x2B\x20\x00\x91\x2B\x60",
        0x9100: b"\x68\x68\x68\x68\x60",
    })
    assert cm.dropping_callees == {0x9100}
    assert 0x8007 not in cm.direct_page


def test_callee_that_drops_two_return_addresses_makes_its_caller_drop_one():
    cm = run({
        0x8000: b"\x20\x00\x90\x60",
        0x9000: b"\x20\x00\x91\x60",
        0x9100: b"\x20\x00\x92\x60",
        0x9200: b"\x68\x68\x68\x68\x60",
    })
    assert cm.dropping_callees == {0x9200, 0x9100}


def test_callee_exits_disagree_caller_unknown():
    chunks = {
        0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60",
        0x8020: b"\xF0\x05\xA9\x7E\x48\xAB\x60\x60",
    }
    assert run(chunks).data_bank[0x8007] is None


def test_callee_without_exit_is_non_returning_caller_keeps():
    chunks = {0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60", 0x8020: b"\x80\xFE"}
    assert run(chunks).data_bank[0x8007] == 0x86


def test_callee_exit_after_plb_of_unknown_value_is_unknown():
    chunks = {0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60", 0x8020: b"\x48\xAB\x60"}
    assert run(chunks).data_bank[0x8007] is None


def test_callee_nested_call_summary_applies():
    chunks = {
        0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60",
        0x8020: b"\x20\x40\x80\x60",
        0x8040: b"\xA9\x7E\x48\xAB\x60",
    }
    assert run(chunks).data_bank[0x8007] == 0x7E


def test_recursive_callee_terminates_and_keeps():
    chunks = {0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60", 0x8020: b"\xF0\x03\x20\x20\x80\x60"}
    assert run(chunks).data_bank[0x8007] == 0x86


def test_recursive_callee_that_sets_db():
    chunks = {
        0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60",
        0x8020: b"\xA9\x7E\x48\xAB\xF0\x03\x20\x20\x80\x60",
    }
    assert run(chunks).data_bank[0x8007] == 0x7E


def test_mutually_recursive_callees_terminate():
    chunks = {
        0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60",
        0x8020: b"\xF0\x03\x20\x40\x80\x60",
        0x8040: b"\xA9\x7E\x48\xAB\x20\x20\x80\x60",
    }
    assert run(chunks).data_bank[0x8007] is None


def test_callee_db_exit_map_exposed():
    chunks = {0x8000: b"\x20\x20\x80\x60", 0x8020: b"\xA9\x7E\x48\xAB\x60"}
    cm = run(chunks)
    assert cm.callee_db_exit[0x8020] == 0x7E


def test_stack_switch_routine_keeps_caller_db():
    chunks = {
        0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60",
        0x8020: b"\x9A\xA9\x7E\x48\xAB\x60",
    }
    assert run(chunks).data_bank[0x8007] == 0x86


def test_mirror_banks_do_not_disagree():
    chunks = {
        0x8000: b"\x4B\xAB\x20\x20\x80\xEA\x60",
        0x8020: b"\xF0\x05\xA9\x00\x48\xAB\x60\x60",
    }
    assert run(chunks).data_bank[0x8005] == 0x80


def test_banks_above_3f_do_not_merge_with_their_mirror():
    chunks = {
        0x8000: b"\xA9\xFE\x48\xAB\x20\x20\x80\xEA\x60",
        0x8020: b"\xF0\x05\xA9\x7E\x48\xAB\x60\x60",
    }
    assert run(chunks).data_bank[0x8007] is None


def test_call_into_middle_of_instruction_is_non_returning():
    chunks = {0x8000: SET_DB_86 + b"\x20\x01\x80\xEA\x60"}
    assert run(chunks).data_bank[0x8007] == 0x86


def test_plb_on_empty_stack_path_is_dropped_not_unknown():
    chunks = {0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60", 0x8020: b"\xF0\x01\x60\xAB\x60"}
    assert run(chunks).data_bank[0x8007] == 0x86


def test_routine_with_no_exit_is_marked_never_returns():
    from tools.trace import NEVER_RETURNS

    chunks = {0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60", 0x8020: b"\x80\xFE"}
    cm = run(chunks)
    assert cm.callee_db_exit[0x8020] == NEVER_RETURNS
    assert cm.data_bank[0x8007] == 0x86


def _round_robin_summaries(cm, hints):
    from tools.trace import _call_targets, _routine_exit
    from tools.rom import canonical

    forced = {canonical(a): b for a, b in hints.data_banks.items()}
    callee_set = set()
    for instr in cm.instrs.values():
        if instr.mnemonic in ("JSR", "JSL"):
            callee_set.update(c for c in _call_targets(cm, instr) if c in cm.instrs)
    summaries = {c: set() for c in callee_set}
    changed = True
    while changed:
        changed = False
        for callee in sorted(callee_set):
            new = summaries[callee] | _routine_exit(cm, callee, forced, summaries, callee_set)
            if new != summaries[callee]:
                summaries[callee] = new
                changed = True
    return summaries


def _same_as_round_robin(chunks, hints=None):
    from tools.trace import summarize_callee_db

    hints = hints or Hints()
    cm = run(chunks, hints)
    reference = _round_robin_summaries(cm, hints)
    result = summarize_callee_db(cm, hints)
    assert cm.callee_db_exits == reference
    assert result == {c: _classify_for_test(v) for c, v in reference.items()}


def _classify_for_test(exits):
    from tools.trace import _classify

    return _classify(exits)


def test_callee_summary_worklist_same_result_chain():
    _same_as_round_robin(
        {
            0x8000: b"\x20\x20\x80\x60",
            0x8020: b"\x20\x40\x80\x60",
            0x8040: b"\x20\x60\x80\x60",
            0x8060: b"\xA9\x7E\x48\xAB\x60",
        }
    )


def test_callee_summary_worklist_same_result_mutual_recursion():
    _same_as_round_robin(
        {
            0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60",
            0x8020: b"\xF0\x03\x20\x40\x80\x60",
            0x8040: b"\xA9\x7E\x48\xAB\x20\x20\x80\x60",
        }
    )


def test_callee_summary_worklist_same_result_tail_jump_into_callee():
    _same_as_round_robin(
        {
            0x8000: b"\x20\x20\x80\x20\x40\x80\x60",
            0x8020: b"\x4C\x40\x80",
            0x8040: b"\xA9\x7E\x48\xAB\x60",
        }
    )


def test_callee_summary_worklist_same_result_never_returns():
    _same_as_round_robin({0x8000: b"\x20\x20\x80\x60", 0x8020: b"\x20\x40\x80\x60", 0x8040: b"\x80\xFE"})


def test_callee_summary_worklist_same_result_real_rom(real_check):
    cm = real_check.codemap
    reference = _round_robin_summaries(cm, real_check.hints)
    assert cm.callee_db_exits == reference
    assert cm.callee_db_exit == {c: _classify_for_test(v) for c, v in reference.items()}


YIELD_CHUNKS = {
    0x8000: SET_DB_86 + b"\x20\x20\x80" + SET_DB_86 + b"\xEA\xEA\x20\x40\x80\xEA\x60",
    0x8020: b"\xA9\x7E\x48\xAB\x20\x40\x80\x60",
    0x8040: b"\x9A\x60",
}


def test_yield_db_is_join_of_yield_sites():
    cm = run(YIELD_CHUNKS)
    assert cm.yield_db is None


def test_after_yield_caller_takes_yield_db():
    cm = run(YIELD_CHUNKS)
    assert cm.data_bank[0x008010] is None
    assert cm.data_bank[0x008007] is None


def test_yield_dependent_counted():
    cm = run(YIELD_CHUNKS)
    assert 0x008010 in cm.yield_dependent
    assert 0x008004 not in cm.yield_dependent


def test_data_banks_hint_restores_after_yield():
    cm = run(YIELD_CHUNKS, Hints(data_banks={0x008010: 0x86}))
    assert cm.data_bank[0x008010] == 0x86
    assert 0x008010 not in cm.yield_dependent


def test_single_yield_site_gives_its_db():
    chunks = {0x8000: SET_DB_86 + b"\x20\x40\x80\xEA\x60", 0x8040: b"\x9A\x60"}
    cm = run(chunks)
    assert cm.yield_db == 0x86
    assert cm.data_bank[0x8007] == 0x86


def test_yield_site_db_resolves_through_nested_call():
    chunks = {
        0x8000: SET_DB_86 + b"\x20\x20\x80\xEA\x60",
        0x8020: b"\x20\x40\x80\x60",
        0x8040: b"\x9A\x60",
    }
    cm = run(chunks)
    assert cm.yield_db == 0x86


def test_no_yield_leaves_yield_db_none_and_nothing_dependent():
    cm = run({0x8000: SET_DB_86 + b"\xEA\x60"})
    assert cm.yield_db is None and cm.yield_dependent == set()


def test_keep_rule_summaries_reuse_matches_full_run(real_check):
    from tools.trace import _summaries

    cm = real_check.codemap
    full = _summaries(cm, real_check.hints, False)
    assert _summaries(cm, real_check.hints, False, cm.callee_db_exits) == full


def test_jump_into_reset_path_never_returns():
    from tools.trace import NEVER_RETURNS

    chunks = {
        0x8000: b"\xEA\xEA\x9A\x60",
        0x9000: SET_DB_86 + b"\x20\x20\x90\xEA\x60",
        0x9020: b"\x4C\x01\x80",
        0xFFFC: b"\x00\x80",
    }
    rom = make_rom(chunks)
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x9000, True, True)], Hints())
    assert 0x8001 in cm.reset_path
    assert cm.callee_db_exit[0x9020] == NEVER_RETURNS
    assert cm.yield_db is None
    assert cm.data_bank[0x9007] == 0x86


def test_keep_bank_stored_where_it_differs_from_known_strict_bank():
    chunks = {
        0x8000: SET_DB_86 + b"\x20\x40\x80\xA9\x06\x48\xAB\x20\x40\x80\xEA\x60",
        0x8040: b"\x9A\x60",
    }
    cm = run(chunks)
    assert cm.yield_db == 0x86
    assert cm.data_bank[0x800E] == 0x86
    assert cm.keep_data_bank[0x800E] == 0x06
    assert 0x800E not in cm.yield_dependent
    assert 0x8007 not in cm.keep_data_bank


HALVES_AT_PAGE = b"\xA9\x80\xEB\xA9\xFF\x60"


def _halves(m8=True, x8=True, bank=0, lo=0x8003):
    return Hints(code_pointer_halves=[CodePointerHalves(0x8000, lo, bank, m8, x8)])


def test_code_pointer_halves_seed_the_target():
    cm = run({0x8000: HALVES_AT_PAGE, 0x80FF: b"\x60"}, _halves())
    assert 0x80FF in cm.instrs and 0x80FF in cm.labels
    assert cm.code_pointer_half_sites == {0x8000: (0x80FF, "hi"), 0x8003: (0x80FF, "lo")}
    assert cm.unused_hints == []


def test_code_pointer_halves_use_hint_widths_and_bank():
    chunks = {0x8000: HALVES_AT_PAGE, 0x0180FF: b"\xA9\x01\x00\x60"}
    cm = run(chunks, _halves(m8=False, bank=1))
    assert cm.instrs[0x0180FF].size == 3 and cm.flags[0x0180FF] == (False, True)


def test_code_pointer_halves_unused_when_a_site_is_not_eight_bit_immediate():
    cm = run({0x8000: b"\xAD\x80\x00\xA9\xFF\x60", 0x80FF: b"\x60"}, _halves())
    assert cm.unused_hints == [("code_pointer_halves", "$00:8000")]
    assert 0x80FF not in cm.instrs


def test_code_pointer_halves_unused_when_never_reached():
    cm = run({0x8000: b"\x60"}, _halves())
    assert cm.unused_hints == [("code_pointer_halves", "$00:8000")]


def test_code_pointer_halves_to_non_rom_is_a_stop():
    cm = run({0x8000: HALVES_AT_PAGE}, _halves(bank=0x7E))
    assert any(s.reason == "non_rom_target" for s in cm.stops)


def test_data_table_bytes_are_not_decoded_as_code():
    hints = Hints(data_tables=[DataTable(0x8001, 2, 0)])
    cm = run({0x8000: b"\xEA\xA9\x01\x60"}, hints)
    assert 0x8001 not in cm.instrs
    assert any(s.addr == 0x8001 and s.reason == "overlap" for s in cm.stops)
    assert cm.data_tables == [DataTable(0x8001, 2, 0)]
    assert cm.unused_hints == []


def test_data_table_outside_the_rom_is_a_bad_hint():
    hints = Hints(data_tables=[DataTable(0x8100, 100000, 0)])
    cm = run({0x8000: b"\x60"}, hints)
    assert Stop(0x8100, "bad_hint") in cm.stops
    assert cm.data_tables == []
    assert cm.unused_hints == [("data_table", "$00:8100")]


def test_label_db_prefers_the_keep_view_and_strict_db_does_not():
    cm = CodeMap.empty()
    cm.data_bank = {0x8000: 0x86, 0x8010: None}
    cm.keep_data_bank = {0x8000: 0x06, 0x8020: 0x05}
    assert cm.label_db(0x8000) == 0x06 and cm.strict_db(0x8000) == 0x86
    assert cm.label_db(0x8010) is None and cm.strict_db(0x8010) is None
    assert cm.label_db(0x8020) == 0x05 and cm.strict_db(0x8020) is None
    assert cm.label_db(0x9000) is None


TRACED_CHUNKS = {
    0x8000: SET_DB_86 + b"\x20\x40\x80\xAD\x00\x90\x20\x20\x80\xAD\x00\x90\x60",
    0x8020: b"\xA9\x92\x48\xAB\x20\x40\x80\x60",
    0x8040: b"\x9A\x60",
}


def _traced(sites):
    from tools.import_db_trace import DbTrace, TraceSite
    from tools.rom import ROM_SHA1

    out = {}
    for a, value in sites.items():
        dbs, kind = value[0], value[1]
        callers = value[2] if len(value) > 2 else set()
        out[(kind, a)] = TraceSite(set(dbs), 1, set(callers))
    return DbTrace(ROM_SHA1, out)


def run_traced(sites, chunks=TRACED_CHUNKS):
    return trace(make_rom(chunks), [Entry(0x8000, True, True)], Hints(), db_trace=_traced(sites))


def test_single_db_value_verifies_site():
    cm = run_traced({0x8007: ({0x86}, "resume")})
    assert cm.strict_db(0x8007) == 0x86
    assert cm.label_db(0x8007) == 0x86
    assert 0x8007 in cm.yield_dependent
    assert cm.data_bank[0x8007] is None


def test_unreached_site_stays_unverified():
    cm = run_traced({0x8007: ({0x86}, "resume")})
    assert 0x800D in cm.yield_dependent
    assert cm.strict_db(0x800D) is None


def test_traced_resume_inside_a_callee_resolves_a_caller_in_its_chain():
    cm = run_traced({0x8027: ({0x92}, "resume", {0x800D})})
    assert cm.strict_db(0x800D) == 0x92 == cm.label_db(0x800D)
    assert cm.strict_db(0x8007) is None


def test_traced_resume_inside_a_callee_leaves_a_caller_outside_its_chain():
    cm = run_traced({0x8027: ({0x92}, "resume")})
    assert cm.strict_db(0x800D) is None


TWO_CALLERS = {
    0x8000: SET_DB_86 + b"\x20\x30\x80\x20\x50\x80\xA9\x92\x48\xAB\x20\x40\x80\x60",
    0x8030: b"\x20\x60\x80\xAD\x00\x90\x60",
    0x8040: b"\x9A\x60",
    0x8050: b"\x20\x60\x80\xAD\x00\x90\x60",
    0x8060: b"\x20\x40\x80\x60",
}


def test_only_the_caller_in_a_logged_chain_is_verified():
    plain = run(TWO_CALLERS)
    assert {0x8033, 0x8053} <= plain.yield_dependent
    cm = run_traced({0x8063: ({0x86}, "resume", {0x8033})}, TWO_CALLERS)
    assert cm.strict_db(0x8033) == 0x86
    assert cm.strict_db(0x8053) is None


def test_a_garbage_word_in_a_chain_is_ignored():
    cm = run_traced({0x8063: ({0x86}, "resume", {0x8033, 0x8001, 0x9999, 0x8052})}, TWO_CALLERS)
    assert cm.strict_db(0x8033) == 0x86
    assert cm.strict_db(0x8053) is None


def test_db_trace_origins_name_the_sites_each_dependent_ref_reads_after():
    cm = run_traced({0x8063: ({0x86}, "resume", {0x8033}), 0x8011: ({0x92}, "resume")}, TWO_CALLERS)
    assert cm.db_trace_origins[0x8033] == frozenset({0x8063})
    assert 0x8053 not in cm.db_trace_origins


def test_two_traced_values_leave_the_site_unknown_and_listed():
    cm = run_traced({0x8007: ({0x86, 0x92}, "resume")})
    assert cm.strict_db(0x8007) is None
    assert cm.db_trace_split == {0x8007: frozenset({0x86, 0x92})}


def test_contradicting_trace_keeps_the_keep_view_label():
    cm = run_traced({0x8007: ({0x06}, "resume")})
    assert cm.strict_db(0x8007) == 0x06
    assert cm.label_db(0x8007) == 0x86


def test_start_sites_do_not_change_the_strict_view():
    cm = run_traced({0x8007: ({0x86}, "start")})
    assert cm.strict_db(0x8007) is None


def test_trace_leaves_the_untraced_views_alone():
    plain = run({**TRACED_CHUNKS})
    cm = run_traced({0x8007: ({0x86}, "resume"), 0x8027: ({0x92}, "resume", {0x800D})})
    assert cm.data_bank == plain.data_bank
    assert cm.keep_data_bank == plain.keep_data_bank
    assert cm.yield_dependent == plain.yield_dependent
    assert cm.callee_db_exits == plain.callee_db_exits
    assert plain.traced_data_bank == {} and plain.db_trace_split == {}


def test_trace_project_ignores_a_trace_for_another_rom(tmp_path):
    from tools.import_db_trace import DbTrace, TraceSite, write_db_trace
    from tools.trace import trace_project

    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text('entries:\n  - {addr: "$00:8000", m8: true, x8: true}\n')
    write_db_trace(str(tmp_path / "config" / "db_trace.yaml"), DbTrace("0" * 40, {("resume", 0x8007): TraceSite({0x86}, 1, set())}))
    cm = trace_project(make_rom(TRACED_CHUNKS), str(tmp_path))
    assert cm.strict_db(0x8007) is None


def test_trace_project_applies_a_trace_for_this_rom(tmp_path):
    import hashlib

    from tools.import_db_trace import DbTrace, TraceSite, write_db_trace
    from tools.trace import trace_project

    rom = make_rom(TRACED_CHUNKS)
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text('entries:\n  - {addr: "$00:8000", m8: true, x8: true}\n')
    write_db_trace(str(tmp_path / "config" / "db_trace.yaml"), DbTrace(hashlib.sha1(rom).hexdigest(), {("resume", 0x8007): TraceSite({0x86}, 1, set())}))
    assert trace_project(rom, str(tmp_path)).strict_db(0x8007) == 0x86


def _data_pointer(at=0x8000, bank=0x05):
    return Hints(data_pointers=[DataPointer(at, bank)])


def test_data_pointer_site_recorded_without_seeding_code():
    cm = run({0x8000: b"\xA9\x23\x81\x60", 0x058123: b"\x60"}, _data_pointer(), m8=False)
    assert cm.data_pointer_sites == {0x8000: 0x058123}
    assert 0x058123 not in cm.instrs and 0x058123 not in cm.labels
    assert cm.unused_hints == []


def test_data_pointer_ignores_the_mirror_bit():
    cm = run({0x8000: b"\xA9\x23\x81\x60"}, _data_pointer(bank=0x85), m8=False)
    assert cm.data_pointer_sites == {0x8000: 0x058123}


def test_data_pointer_unused_for_eight_bit_immediate():
    cm = run({0x8000: b"\xA9\x23\x60"}, _data_pointer())
    assert cm.data_pointer_sites == {}
    assert cm.unused_hints == [("data_pointer", "$00:8000")]


def test_data_pointer_unused_for_absolute_operand():
    cm = run({0x8000: b"\xAD\x23\x81\x60"}, _data_pointer())
    assert cm.data_pointer_sites == {}
    assert cm.unused_hints == [("data_pointer", "$00:8000")]


def test_data_pointer_on_pea_is_recorded():
    cm = run({0x8000: b"\xF4\x23\x81\x60"}, _data_pointer())
    assert cm.data_pointer_sites == {0x8000: 0x058123}


def test_data_pointer_unused_when_never_reached():
    assert unused({0x8000: b"\x60"}, _data_pointer(0x9000)) == [("data_pointer", "$00:9000")]


PAIR_CHUNKS = {0x8000: b"\xA2\x00\x81\xA9\x85\x60"}


def _pair(lo=0x8000, bank_at=0x8003):
    return Hints(data_pointer_pairs=[DataPointerPair(lo, bank_at)])


def test_data_pointer_pair_records_both_sites():
    cm = run(PAIR_CHUNKS, _pair(), x8=False)
    assert cm.data_pointer_pair_sites == {0x8000: (0x058100, "lo"), 0x8003: (0x058100, "bank")}
    assert cm.unused_hints == []


def test_data_pointer_pair_unused_when_bank_site_is_not_eight_bit_immediate():
    cm = run({0x8000: b"\xA2\x00\x81\xAD\x85\x00\x60"}, _pair(), x8=False)
    assert cm.data_pointer_pair_sites == {}
    assert cm.unused_hints == [("data_pointer_pairs", "$00:8000")]


def test_data_pointer_pair_unused_when_never_reached():
    assert unused({0x8000: b"\x60"}, _pair()) == [("data_pointer_pairs", "$00:8000")]


DATA_HALVES_CHUNKS = {0x8000: b"\xA9\x89\xA9\xB0\x60"}


def _data_halves(hi=0x8000, lo=0x8002, bank=0x06):
    from tools.hints import DataPointerHalves

    return Hints(data_pointer_halves=[DataPointerHalves(hi, lo, bank)])


def test_data_pointer_halves_record_both_sites():
    cm = run(DATA_HALVES_CHUNKS, _data_halves())
    assert cm.data_pointer_half_sites == {0x8000: (0x0689B0, "hi"), 0x8002: (0x0689B0, "lo")}
    assert 0x0689B0 not in cm.instrs and 0x0689B0 not in cm.labels
    assert cm.unused_hints == []


def test_data_pointer_halves_accept_index_loads_with_x8():
    cm = run({0x8000: b"\xA2\x89\xA0\xB0\x60"}, _data_halves(), m8=False)
    assert cm.data_pointer_half_sites == {0x8000: (0x0689B0, "hi"), 0x8002: (0x0689B0, "lo")}


def test_data_pointer_halves_ignore_the_mirror_bit():
    cm = run(DATA_HALVES_CHUNKS, _data_halves(bank=0x86))
    assert cm.data_pointer_half_sites[0x8000] == (0x0689B0, "hi")


def test_data_pointer_halves_unused_for_sixteen_bit_immediate():
    cm = run({0x8000: b"\xA9\x89\x00\xA9\xB0\x00\x60"}, _data_halves(lo=0x8003), m8=False)
    assert cm.data_pointer_half_sites == {}
    assert cm.unused_hints == [("data_pointer_halves", "$00:8000")]


def test_data_pointer_halves_unused_when_never_reached():
    assert unused({0x8000: b"\x60"}, _data_halves()) == [("data_pointer_halves", "$00:8000")]


UNTERMINATED_RUN = 'record_pointers:\n  - {start: "$00:8023", stride: 3, offset: 1, bank: "$00", end_byte: "$00"}\n'


def test_trace_project_stops_at_an_unterminated_record_run(tmp_path):
    import tools.trace as tr

    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(UNTERMINATED_RUN)
    rom = make_rom({0xFFFC: b"\x00\x80", 0x8000: b"\x60"}, fill=0x01)
    cm = tr.trace_project(rom, str(tmp_path))
    assert Stop(0x8023, "bad_hint") in cm.stops
    assert not cm.data_tables


def test_pea_pld_sets_direct_page():
    cm = run({0x8000: b"\xF4\xA8\x0B\x2B\xA5\x01\x60"})
    assert cm.direct_page[0x8004] == 0x0BA8
    assert 0x8000 not in cm.direct_page


def test_phd_pld_pair_restores_direct_page():
    cm = run({0x8000: b"\xF4\xA8\x0B\x2B\x0B\xF4\x00\x10\x2B\xA5\x01\x2B\xA5\x01\x60"})
    assert cm.direct_page[0x8009] == 0x1000
    assert cm.direct_page[0x800C] == 0x0BA8


def test_tcd_after_wide_immediate_load_sets_direct_page():
    cm = run({0x8000: b"\xC2\x20\xA9\xA8\x0B\x5B\xE2\x20\xA5\x01\x60"})
    assert cm.direct_page[0x8008] == 0x0BA8


def test_tcd_without_immediate_leaves_direct_page_unknown():
    cm = run({0x8000: b"\xF4\xA8\x0B\x2B\x7B\x5B\xA5\x01\x60"})
    assert cm.direct_page[0x8005] == 0x0BA8
    assert 0x8006 not in cm.direct_page


def test_callee_that_changes_d_leaves_it_unknown_after_call():
    cm = run({0x8000: b"\xF4\xA8\x0B\x2B\x20\x00\x90\xA5\x01\x60", 0x9000: b"\xF4\x00\x10\x2B\x60"})
    assert cm.direct_page[0x9000] == 0x0BA8
    assert 0x8007 not in cm.direct_page


def test_callee_that_restores_d_keeps_it_after_call():
    cm = run({0x8000: b"\xF4\xA8\x0B\x2B\x20\x00\x90\xA5\x01\x60", 0x9000: b"\x0B\xF4\x00\x10\x2B\x2B\x60"})
    assert cm.direct_page[0x8007] == 0x0BA8


def test_callee_that_yields_leaves_d_unknown_after_call():
    cm = run({0x8000: b"\xF4\xA8\x0B\x2B\x20\x00\x90\xA5\x01\x60", 0x9000: b"\x1B\x60"})
    assert 0x8007 not in cm.direct_page


def test_entry_d_is_meet_of_callers():
    cm = run({
        0x8000: b"\xF4\xA8\x0B\x2B\x20\x00\x90\xF4\x68\x0E\x2B\x20\x00\x90\x60",
        0x9000: b"\xA5\x01\x60",
    })
    assert 0x9000 not in cm.direct_page
    same = run({
        0x8000: b"\xF4\xA8\x0B\x2B\x20\x00\x90\x20\x00\x90\x60",
        0x9000: b"\xA5\x01\x60",
    })
    assert same.direct_page[0x9000] == 0x0BA8


def test_direct_pages_hint_forces_struct():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8001, None, "obj")])
    cm = run({0x8000: b"\xEA\xA5\x01\xA5\x02\x60"}, hints)
    assert 0x8000 not in cm.direct_page
    assert cm.direct_page[0x8001] == "obj"
    assert cm.direct_page[0x8003] == "obj"


def test_direct_pages_hint_value_forces_number():
    from tools.hints import DirectPage

    cm = run({0x8000: b"\xEA\xA5\x01\x60"}, Hints(direct_pages=[DirectPage(0x8001, 0x0E68, None)]))
    assert cm.direct_page[0x8001] == 0x0E68


def test_callee_whose_callee_changes_d_leaves_it_unknown_after_call():
    cm = run({
        0x8000: b"\xF4\xA8\x0B\x2B\x20\x00\x90\xA5\x01\x60",
        0x9000: b"\x20\x00\x91\x60",
        0x9100: b"\xF4\x00\x10\x2B\x60",
    })
    assert cm.direct_page[0x9000] == 0x0BA8
    assert 0x9003 not in cm.direct_page
    assert 0x8007 not in cm.direct_page


def test_tail_jump_into_callee_that_changes_d_leaves_it_unknown_after_call():
    cm = run({
        0x8000: b"\xF4\xA8\x0B\x2B\x20\x00\x90\xA5\x01\x20\x00\x91\x60",
        0x9000: b"\x4C\x00\x91",
        0x9100: b"\xF4\x00\x10\x2B\x60",
    })
    assert cm.direct_page[0x9000] == 0x0BA8
    assert 0x8007 not in cm.direct_page


def test_direct_pages_hint_stops_at_pea_pld():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8000, None, "obj")])
    cm = run({0x8000: b"\xEA\xA5\x01\xF4\x00\x10\x2B\xA5\x01\x60"}, hints)
    assert cm.direct_page[0x8001] == "obj"
    assert cm.direct_page[0x8006] == "obj"
    assert cm.direct_page[0x8007] == 0x1000


def test_direct_pages_hint_stops_at_tcd_with_unknown_a():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8000, None, "obj")])
    cm = run({0x8000: b"\xEA\xA5\x01\x7B\x5B\xA5\x01\x60"}, hints)
    assert cm.direct_page[0x8001] == "obj"
    assert cm.direct_page[0x8004] == "obj"
    assert 0x8005 not in cm.direct_page


def _index_structs():
    from tools.structs import Field, SlotList, Struct

    obj = Struct(
        "obj",
        None,
        [Field("OBJ_STATE", 1, 1)],
        [SlotList(0x0E68, 0x40, 15), SlotList(0x1228, 0x40, 8), SlotList(0x1628, 0x30, 16)],
    )
    return {"obj": obj, "player": Struct("player", 0x0BA8, [Field("PLAYER_STATE", 1, 1)])}


def run_index(chunks, hints=None, structs=None, m8=True, x8=True):
    structs = _index_structs() if structs is None else structs
    return trace(make_rom(chunks), [Entry(0x8000, m8, x8)], hints or Hints(), structs=structs)


def test_ldx_slot_start_sets_index_struct():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\xBD\x00\x00\x60"})
    assert cm.index_regs[0x8005] == {"x": "obj"}
    assert 0x8002 not in cm.index_regs


def test_ldy_slot_start_sets_index_struct():
    cm = run_index({0x8000: b"\xC2\x30\xA0\xA8\x0B\xB9\x00\x00\x60"})
    assert cm.index_regs[0x8005] == {"y": "player"}


def test_ldx_non_slot_start_is_unknown():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x29\x16\xBD\x00\x00\x60"})
    assert 0x8005 not in cm.index_regs


def test_ldx_8bit_is_not_a_slot():
    from tools.structs import SlotList, Struct

    structs = {"obj": Struct("obj", None, [], [SlotList(0x28, 0x10, 2)])}
    cm = run_index({0x8000: b"\xA2\x28\xBD\x02\x00\x60"}, structs=structs)
    assert 0x8002 not in cm.index_regs
    wide = run_index({0x8000: b"\xC2\x30\xA2\x28\x00\xBD\x02\x00\x60"}, structs=structs)
    assert wide.index_regs[0x8005] == {"x": "obj"}


def test_no_structs_tracks_nothing():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\xBD\x00\x00\x60"}, structs={})
    assert cm.index_regs == {}


SLOT_LOOP = bytes.fromhex("C230A2680E" "BD0000" "8A18" "694000" "AA" "E02812" "90F2" "60")


def test_slot_loop_keeps_struct():
    cm = run_index({0x8000: SLOT_LOOP})
    assert cm.index_regs[0x8005] == {"x": "obj"}
    assert cm.index_regs[0x8011] == {"x": "obj"}


def test_wrong_step_loses_struct():
    cm = run_index({0x8000: SLOT_LOOP.replace(b"\x69\x40\x00", b"\x69\x02\x00")})
    assert 0x8005 not in cm.index_regs


def test_step_without_clc_loses_struct():
    cm = run_index({0x8000: bytes.fromhex("C230A2680E" "BD0000" "8A" "694000" "AA" "BD0000" "60")})
    assert cm.index_regs[0x8005] == {"x": "obj"}
    assert 0x800F not in cm.index_regs


def test_step_in_8bit_accumulator_loses_struct():
    cm = run_index({0x8000: bytes.fromhex("C210A2680E" "8A18" "6940" "AA" "BD0000" "60")}, m8=True, x8=False)
    assert 0x800A not in cm.index_regs


def test_ldx_from_field_is_unknown():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8002, None, "obj")])
    hints.direct_pages[0].at = 0x8005
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\xA6\x20\xBD\x02\x00\x60"}, hints)
    assert cm.index_regs[0x8005] == {"x": "obj"}
    assert 0x8007 not in cm.index_regs


def test_inx_loses_struct():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\xE8\xBD\x00\x00\x60"})
    assert 0x8006 not in cm.index_regs


def test_txy_copies_struct():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\x9B\xB9\x00\x00\x60"})
    assert cm.index_regs[0x8006] == {"x": "obj", "y": "obj"}


def test_tyx_copies_struct():
    cm = run_index({0x8000: b"\xC2\x30\xA0\x28\x16\xBB\xBD\x00\x00\x60"})
    assert cm.index_regs[0x8006] == {"x": "obj", "y": "obj"}


def test_phx_plx_round_trip_keeps_struct():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\xDA\xA2\x00\x00\xFA\xBD\x00\x00\x60"})
    assert cm.index_regs[0x800A] == {"x": "obj"}


def test_phx_ply_moves_struct():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\xDA\x7A\xB9\x00\x00\x60"})
    assert cm.index_regs[0x8007] == {"x": "obj", "y": "obj"}


def test_plx_of_unknown_is_unknown():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\xFA\xBD\x00\x00\x60"})
    assert 0x8006 not in cm.index_regs


def test_tsx_loses_struct():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\xBA\xBD\x00\x00\x60"})
    assert 0x8006 not in cm.index_regs


def test_sep_x_flag_loses_struct():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\xE2\x10\xC2\x10\xBD\x00\x00\x60"})
    assert 0x800A not in cm.index_regs


def test_callee_that_writes_x_loses_it():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\x22\x00\x90\x00\xBD\x00\x00\x60", 0x9000: b"\xA2\x29\x16\x6B"})
    assert 0x8009 not in cm.index_regs


def test_callee_that_leaves_x_alone_keeps_it():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\x22\x00\x90\x00\xBD\x00\x00\x60", 0x9000: b"\xEA\x6B"})
    assert cm.index_regs[0x8009] == {"x": "obj"}


def test_callee_that_saves_x_keeps_it():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\x20\x00\x90\xBD\x00\x00\x60", 0x9000: b"\xDA\xA2\x00\x00\xFA\x60"})
    assert cm.index_regs[0x8008] == {"x": "obj"}


def test_callee_whose_callee_writes_y_loses_it():
    cm = run_index({
        0x8000: b"\xC2\x30\xA0\x28\x16\x20\x00\x90\xB9\x00\x00\x60",
        0x9000: b"\x20\x00\x91\x60",
        0x9100: b"\xC8\x60",
    })
    assert 0x8008 not in cm.index_regs


def test_callee_that_yields_loses_both():
    cm = run_index({0x8000: b"\xC2\x30\xA2\x28\x16\xA0\x28\x16\x20\x00\x90\xBD\x00\x00\x60", 0x9000: b"\x1B\x60"})
    assert 0x800B not in cm.index_regs


def test_tail_jump_into_callee_that_writes_x_loses_it():
    cm = run_index({
        0x8000: b"\xC2\x30\xA2\x28\x16\x20\x00\x90\xBD\x00\x00\x60",
        0x9000: b"\x4C\x00\x91",
        0x9100: b"\xE8\x60",
    })
    assert 0x8008 not in cm.index_regs


def test_tdc_tax_copies_struct_d():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8002, None, "obj")])
    cm = run_index({0x8000: b"\xC2\x30\x7B\xAA\xBD\x00\x00\x60"}, hints)
    assert cm.index_regs[0x8004] == {"x": "obj"}


def test_tdc_tay_copies_number_d_slot_start():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8002, 0x0EA8, None)])
    cm = run_index({0x8000: b"\xC2\x30\x7B\xA8\xB9\x00\x00\x60"}, hints)
    assert cm.index_regs[0x8004] == {"y": "obj"}


def test_tdc_tax_with_unknown_d_is_unknown():
    cm = run_index({0x8000: b"\xC2\x30\x7B\xAA\xBD\x00\x00\x60"})
    assert 0x8004 not in cm.index_regs


def test_lda_slot_start_tax_sets_struct():
    cm = run_index({0x8000: b"\xC2\x30\xA9\x28\x16\xAA\xBD\x00\x00\x60"})
    assert cm.index_regs[0x8006] == {"x": "obj"}


def test_index_registers_hint_forces_struct():
    from tools.hints import IndexRegister

    hints = Hints(index_registers=[IndexRegister(0x8002, "x", "obj")])
    cm = run_index({0x8000: b"\xC2\x30\xBD\x00\x00\xA6\x20\xBD\x00\x00\x60"}, hints)
    assert 0x8000 not in cm.index_regs
    assert cm.index_regs[0x8002] == {"x": "obj"}
    assert cm.index_regs[0x8005] == {"x": "obj"}
    assert 0x8007 not in cm.index_regs


def test_index_registers_hint_forces_y_beside_x():
    from tools.hints import IndexRegister

    hints = Hints(index_registers=[IndexRegister(0x8002, "x", "obj"), IndexRegister(0x8002, "y", "player")])
    cm = run_index({0x8000: b"\xC2\x30\xBD\x00\x00\x60"}, hints)
    assert cm.index_regs[0x8002] == {"x": "obj", "y": "player"}


def test_index_registers_hint_is_used():
    from tools.hints import IndexRegister

    hints = Hints(index_registers=[IndexRegister(0x8002, "x", "obj"), IndexRegister(0x9000, "x", "obj")])
    cm = run_index({0x8000: b"\xC2\x30\xBD\x00\x00\x60"}, hints)
    assert cm.unused_hints == [("index_register", "$00:9000")]


def test_entry_index_is_meet_of_callers():
    cm = run_index({
        0x8000: b"\xC2\x30\xA2\x28\x16\x20\x00\x90\xA6\x20\x20\x00\x90\x60",
        0x9000: b"\xBD\x00\x00\x60",
    })
    assert 0x9000 not in cm.index_regs
    same = run_index({
        0x8000: b"\xC2\x30\xA2\x28\x16\x20\x00\x90\x20\x00\x90\x60",
        0x9000: b"\xBD\x00\x00\x60",
    })
    assert same.index_regs[0x9000] == {"x": "obj"}


def test_trace_project_tracks_with_project_structs(tmp_path):
    import tools.trace as tr

    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text("")
    (tmp_path / "config" / "structs.yaml").write_text(
        "structs:\n  obj:\n    base: null\n    fields:\n    - {name: OBJ_STATE, offset: 1, size: 1}\n"
        "    lists:\n    - {base: 0x1628, stride: 0x30, count: 16}\n"
    )
    rom = make_rom({0xFFFC: b"\x00\x80", 0x8000: b"\xC2\x30\xA2\x28\x16\xBD\x00\x00\x60"})
    assert tr.trace_project(rom, str(tmp_path)).index_regs[0x8005] == {"x": "obj"}
    (tmp_path / "config" / "structs.yaml").unlink()
    assert tr.trace_project(rom, str(tmp_path)).index_regs == {}


def test_indexed_bases_reach_the_code_map():
    from tools.hints import IndexedBase

    hints = Hints(indexed_bases=[IndexedBase(0x8000, "wram_a"), IndexedBase(0x9000, "wram_b")])
    cm = run_index({0x8000: b"\xBD\x00\x00\x60"}, hints)
    assert cm.indexed_bases == {0x8000: "wram_a", 0x9000: "wram_b"}
    assert cm.unused_hints == [("indexed_base", "$00:9000")]


def test_direct_pages_hint_at_callee_entry_keeps_caller_d_after_call():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x9000, None, "obj")])
    cm = run({0x8000: b"\xF4\xA8\x0B\x2B\x20\x00\x90\xA5\x01\x60", 0x9000: b"\xA5\x01\x60"}, hints)
    assert cm.direct_page[0x9000] == "obj"
    assert cm.direct_page[0x8007] == 0x0BA8


def test_index_registers_hint_at_callee_entry_keeps_caller_x_after_call():
    from tools.hints import IndexRegister

    hints = Hints(index_registers=[IndexRegister(0x9000, "x", "obj")])
    cm = run_index({0x8000: b"\xC2\x30\xA2\xA8\x0B\x20\x00\x90\xBD\x00\x00\x60", 0x9000: b"\xEA\x60"}, hints)
    assert cm.index_regs[0x9000] == {"x": "obj"}
    assert cm.index_regs[0x8008] == {"x": "player"}


def test_callee_with_forced_d_hint_that_writes_d_leaves_it_unknown_after_call():
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x9000, 0x0BA8, None)])
    cm = run({
        0x8000: b"\xF4\xA8\x0B\x2B\x20\x00\x90\xA5\x01\x60",
        0x9000: b"\xC2\x20\xA9\x00\x10\x5B\x60",
    }, hints)
    assert cm.direct_page[0x9000] == 0x0BA8
    assert 0x8007 not in cm.direct_page


def test_callee_with_forced_x_hint_that_writes_x_loses_it_after_call():
    from tools.hints import IndexRegister

    hints = Hints(index_registers=[IndexRegister(0x9000, "x", "obj")])
    cm = run_index({
        0x8000: b"\xC2\x30\xA2\x28\x16\x20\x00\x90\xBD\x00\x00\x60",
        0x9000: b"\xA2\x00\x00\x60",
    }, hints)
    assert 0x8008 not in cm.index_regs


def _variant_structs():
    from tools.structs import Field, Struct, link_structs

    structs = {
        "obj": Struct("obj", None, [Field("OBJ_STATE", 1, 1)], [], None, ()),
        "enemy": Struct("enemy", None, [Field("ENEMY_HP", 0x20, 1)], [], "obj", ()),
        "enemy_05": Struct("enemy_05", None, [Field("ENEMY_05_TIMER", 0x21, 1)], [], "enemy", ()),
        "item": Struct("item", None, [], [], "obj", ()),
        "other": Struct("other", None, [Field("OTHER_A", 1, 1)], [], None, ()),
    }
    return link_structs(structs)


def _two_callers_d(first, second):
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8000, None, first), DirectPage(0x8004, None, second)])
    return trace(
        make_rom({0x8000: b"\xEA\x20\x00\x90\xEA\x20\x00\x90\x60", 0x9000: b"\xA5\x01\x60"}),
        [Entry(0x8000, True, True)],
        hints,
        structs=_variant_structs(),
    )


def test_entry_d_meets_variant_and_parent_to_parent():
    assert _two_callers_d("enemy_05", "enemy").direct_page[0x9000] == "enemy"
    assert _two_callers_d("enemy_05", "item").direct_page[0x9000] == "obj"


def test_entry_d_meets_unrelated_structs_to_unknown():
    assert 0x9000 not in _two_callers_d("enemy_05", "other").direct_page


def test_entry_d_meets_struct_and_slot_number_through_slot_struct():
    from tools.structs import Field, Struct, link_structs

    structs = link_structs({
        "obj": Struct("obj", 0x0E68, [Field("OBJ_STATE", 1, 1)], [], None, ()),
        "enemy": Struct("enemy", None, [Field("ENEMY_HP", 0x20, 1)], [], "obj", ()),
    })
    from tools.hints import DirectPage

    code = b"\xEA\x20\x00\x90\xF4\x68\x0E\x2B\x20\x00\x90\x60"
    hints = Hints(direct_pages=[DirectPage(0x8000, None, "enemy")])
    cm = trace(make_rom({0x8000: code, 0x9000: b"\xA5\x01\x60"}), [Entry(0x8000, True, True)], hints, structs=structs)
    assert cm.direct_page[0x9000] == "obj"
    far = code.replace(b"\x68\x0E", b"\x00\x05")
    cm = trace(make_rom({0x8000: far, 0x9000: b"\xA5\x01\x60"}), [Entry(0x8000, True, True)], hints, structs=structs)
    assert 0x9000 not in cm.direct_page


def _holding_structs():
    from tools.structs import Field, Struct, link_structs

    structs = _index_structs()
    structs["child"] = Struct("child", None, [Field("CHILD_PARENT", 0x0C, 2, "obj")], extends="obj")
    return link_structs(structs)


@pytest.mark.parametrize("load,use,reg", [(b"\xA6", b"\xBD", "x"), (b"\xA4", b"\xB9", "y")])
def test_load_of_a_field_that_holds_a_slot_sets_index_struct(load, use, reg):
    from tools.hints import DirectPage

    hints = Hints(direct_pages=[DirectPage(0x8000, None, "child")])
    cm = run_index({0x8000: b"\xC2\x30" + load + b"\x0C" + use + b"\x01\x00\x60"}, hints, structs=_holding_structs())
    assert cm.index_regs[0x8004] == {reg: "obj"}
    narrow = run_index({0x8000: load + b"\x0C" + use + b"\x01\x00\x60"}, hints, structs=_holding_structs())
    assert 0x8002 not in narrow.index_regs
    half = run_index({0x8000: b"\xC2\x30" + load + b"\x0D" + use + b"\x01\x00\x60"}, hints, structs=_holding_structs())
    assert 0x8004 not in half.index_regs


def test_callee_that_returns_a_slot_sets_the_callers_index():
    find = b"\xC2\x30\xA2\x28\x16\xBD\x00\x00\xF0\x05\xA2\x68\x0E\xE2\x20\x60"
    cm = run_index({0x8000: b"\x20\x00\x90\xBD\x01\x00\x60", 0x9000: find}, x8=False)
    assert cm.index_regs[0x8003] == {"x": "obj"}


def test_callee_that_may_return_its_callers_index_leaves_it_unknown():
    find = b"\xC2\x30\xF0\x03\xA2\x28\x16\x60"
    cm = run_index({0x8000: b"\x20\x00\x90\xBD\x01\x00\x60", 0x9000: find}, x8=False)
    assert 0x8003 not in cm.index_regs


def test_returned_slot_passes_through_a_wrapper_that_jumps_or_calls():
    find = b"\xC2\x30\xA2\x28\x16\x60"
    cm = run_index({
        0x8000: b"\x20\x00\x91\xBD\x01\x00\x20\x00\x92\xBD\x01\x00\x20\x00\x90\x60",
        0x9000: find, 0x9100: b"\x4C\x00\x90", 0x9200: b"\x20\x00\x90\x60",
    }, x8=False)
    assert cm.index_regs[0x8003] == {"x": "obj"}
    assert cm.index_regs[0x8009] == {"x": "obj"}


def test_index_meet_uses_common_struct():
    from tools.hints import IndexRegister

    hints = Hints(index_registers=[IndexRegister(0x8002, "x", "enemy_05"), IndexRegister(0x8006, "x", "enemy")])
    cm = run_index(
        {0x8000: b"\xC2\x30\xEA\x20\x00\x90\xEA\x20\x00\x90\x60", 0x9000: b"\xBD\x00\x00\x60"},
        hints,
        structs=_variant_structs(),
    )
    assert cm.index_regs[0x9000] == {"x": "enemy"}


def _x_and_d_caller():
    return bytes.fromhex("A22816" "F4A80B" "2B" "200090" "A501" "BD0000" "60")


def _run_probe(callee):
    return trace(make_rom({0x8000: _x_and_d_caller(), 0x9000: callee}), [Entry(0x8000, True, False)], Hints(), structs=_index_structs())


def test_shared_tail_plx_restores_wide_x():
    entry_a = bytes.fromhex("0B" "DA" "08" "E220" "C210" "4C0092")
    entry_b = bytes.fromhex("0B" "DA" "08" "C230" "E220" "4C0092")
    tail = bytes.fromhex("28" "FA" "2B" "60")
    chunks = {0x8000: _x_and_d_caller().replace(b"\x00\x90", b"\x00\x91"), 0x9000: entry_b, 0x9100: entry_a, 0x9200: tail}
    cm = trace(make_rom(chunks), [Entry(0x8000, True, False), Entry(0x9000, False, True)], Hints(), structs=_index_structs())
    assert cm.flags[0x9201] == (False, True)
    assert cm.direct_page[0x800A] == 0x0BA8
    assert cm.index_regs[0x800C] == {"x": "obj"}


def test_plx_without_matching_phx_loses_x():
    cm = _run_probe(bytes.fromhex("0B" "08" "28" "FA" "2B" "60"))
    assert 0x800C not in cm.index_regs
    assert 0x800A not in cm.direct_page


def test_plx_after_pha_loses_x():
    cm = _run_probe(bytes.fromhex("48" "FA" "60"))
    assert 0x800C not in cm.index_regs


def test_width_change_without_plp_loses_x():
    cm = _run_probe(bytes.fromhex("DA" "E210" "FA" "C210" "60"))
    assert 0x800C not in cm.index_regs


def test_nested_plp_restoring_other_width_loses_stamp():
    cm = _run_probe(bytes.fromhex("0B" "C210" "DA" "E210" "08" "C210" "08" "28" "28" "FA" "2B" "60"))
    assert 0x800A not in cm.direct_page
    assert 0x800C not in cm.index_regs


def test_sep_after_plp_clears_the_stamp():
    cm = _run_probe(bytes.fromhex("0B" "DA" "08" "28" "E210" "FA" "2B" "60"))
    assert 0x800A not in cm.direct_page


def test_one_byte_push_pulled_as_two_loses_d():
    cm = _run_probe(bytes.fromhex("0B" "E210" "DA" "C210" "FA" "2B" "60"))
    assert 0x800A not in cm.direct_page
    assert 0x800C not in cm.index_regs


def test_pla_pulls_the_stamped_width():
    from types import SimpleNamespace

    from tools.trace import _Pushed, _stack_step

    pla = SimpleNamespace(mnemonic="PLA", mode="implied", addr=0x8000)
    wide = (_Pushed(None, "A", 2, True), _Pushed(None, "A", 2, True))
    assert _stack_step(pla, True, True, wide, None)[0] == ()
    stale = (_Pushed(None, "A", 2), _Pushed(None, "A", 2))
    assert len(_stack_step(pla, True, True, stale, None)[0]) == 1
    other = (_Pushed(None, "X", 2, True), _Pushed(None, "X", 2, True))
    assert len(_stack_step(pla, True, True, other, None)[0]) == 1


def test_call_that_changes_x_width_clears_stamps():
    caller = bytes.fromhex("A22816" "DA" "08" "28" "200090" "FA" "BD0000" "60")
    callee = bytes.fromhex("E210" "60")
    cm = trace(make_rom({0x8000: caller, 0x9000: callee}), [Entry(0x8000, True, False)], Hints(returns={0x9000: (True, True)}), structs=_index_structs())
    assert 0x800A not in cm.index_regs


@pytest.mark.parametrize("code", [b"\x29", b"\x09", b"\x49", b"\xE9", b"\x89"])
def test_data_pointer_ignores_instructions_that_do_not_hold_a_pointer(code):
    cm = run({0x8000: code + b"\x23\x81\x60"}, _data_pointer(), m8=False)
    assert cm.data_pointer_sites == {}
    assert cm.unused_hints == [("data_pointer", "$00:8000")]


def test_data_pointer_pair_ignores_an_and_mask():
    cm = run({0x8000: b"\x29\x00\x81\xE2\x20\xA9\x85\x60"}, _pair(bank_at=0x8005), m8=False)
    assert cm.data_pointer_pair_sites == {}
    assert cm.unused_hints == [("data_pointer_pairs", "$00:8000")]
