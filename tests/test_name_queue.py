from tests.helpers import make_rom
from tools import name_queue
from tools.name_queue import queue, routines
from tools.symbols import Symbols
from tools.trace import Entry, Hints, trace


def build(chunks, hints=None):
    rom = make_rom(chunks, size=0x10000)
    return trace(rom, [Entry(0x8000, True, True)], hints or Hints())


def many_calls():
    calls = b"\x20\x00\x81" * 5 + b"\x20\x00\x82" * 5 + b"\x20\x00\x83" * 2 + b"\x60"
    return {
        0x8000: calls,
        0x8100: b"\xEA" * 9 + b"\x60",
        0x8200: b"\xEA" * 3 + b"\x60",
        0x8300: b"\x60",
    }


def test_routine_size_stops_at_return_and_does_not_follow_calls():
    cm = build({0x8000: b"\xEA\x20\x00\x90\xEA\x60\xEA\xEA", 0x9000: b"\xEA\xEA\x60"})
    found = routines(cm)
    assert found[0x8000].size == 6
    assert found[0x8000].callees == {0x9000}
    assert found[0x9000].size == 3
    assert found[0x9000].callers == 1
    assert found[0x8000].callers == 0


def test_queue_orders_most_called_first_then_smallest():
    cm = build(many_calls())
    order = queue(cm, Symbols())
    assert [r.size for r in order[:3]] == [4, 10, 1]
    assert order[3].addr == 0x8000


def test_queue_skips_named_routines():
    cm = build(many_calls())
    order = queue(cm, Symbols(rom={0x8200: "named_one"}))
    assert 0x8200 not in [r.addr for r in order]
    assert [r.size for r in order[:2]] == [10, 1]


def test_bank_filter():
    cm = build({0x8000: b"\x22\x00\x80\x01\x60", 0x018000: b"\x60"})
    assert {r.addr for r in queue(cm, Symbols())} == {0x8000, 0x018000}
    assert [r.addr for r in queue(cm, Symbols(), bank=1)] == [0x018000]


def test_table_targets_are_routines_with_no_callers():
    from tools.hints import CodeTable

    cm = build(
        {0x8000: b"\x60", 0x9000: b"\x00\xA0\x00\xA1", 0xA000: b"\x60", 0xA100: b"\xEA\x60"},
        Hints(code_tables=[CodeTable(0x9000, 2, 0, True, True, 2, False)]),
    )
    found = routines(cm)
    assert found[0xA000].callers == 0
    assert found[0xA100].size == 2


def test_tail_call_stops_and_branch_inside_continues():
    cm = build(
        {0x8000: b"\xEA\x80\x01\xEA\x4C\x00\x90", 0x9000: b"\x60"},
        Hints(entries=[Entry(0x9000, True, True)]),
    )
    found = routines(cm)
    assert found[0x8000].size == 6
    assert 0x9000 in found[0x8000].callees


def test_cli_prints_limit_lines(monkeypatch, capsys):
    cm = build(many_calls())
    sym = Symbols(rom={0x8300: "named_one"})
    monkeypatch.setattr(name_queue, "_load", lambda: (cm, sym))
    assert name_queue.main(["--limit", "2"]) == 0
    lines = capsys.readouterr().out.splitlines()
    assert len(lines) == 2
    assert lines[0].split() == ["code_008200", "4", "5", "0/0"]


def test_cli_bank_accepts_dollar_hex_and_plain(monkeypatch, capsys):
    cm = build({0x8000: b"\x22\x00\x80\x01\x60", 0x018000: b"\x60"})
    monkeypatch.setattr(name_queue, "_load", lambda: (cm, Symbols()))
    for text in ("$01", "0x01", "01"):
        name_queue.main(["--bank", text])
        assert capsys.readouterr().out.split() == ["code_018000", "1", "1", "0/0"]


def test_conditional_branch_to_another_routine_does_not_merge_its_size():
    cm = build(
        {0x8000: b"\xEA\xF0\x04\x60\xEA\xEA\xEA\xEA\xEA\x60"},
        Hints(entries=[Entry(0x8007, True, True)]),
    )
    found = routines(cm)
    assert found[0x8000].size == 4
    assert found[0x8007].size == 3


def test_conditional_branch_to_another_routine_adds_it_as_a_callee():
    cm = build(
        {0x8000: b"\xEA\xF0\x04\x60\xEA\xEA\xEA\xEA\xEA\x60"},
        Hints(entries=[Entry(0x8007, True, True)]),
    )
    assert routines(cm)[0x8000].callees == {0x8007}


def test_fall_through_into_a_routine_start_still_merges():
    cm = build(
        {0x8000: b"\xEA\xD0\x01\xEA\x60"},
        Hints(entries=[Entry(0x8003, True, True)]),
    )
    found = routines(cm)
    assert found[0x8000].size == 5
    assert found[0x8000].callees == set()


def test_queue_skips_starts_listed_as_not_routines():
    cm = build(many_calls(), Hints(not_routines=[0x8200]))
    assert 0x8200 not in [r.addr for r in queue(cm, Symbols())]
    assert 0x8100 in [r.addr for r in queue(cm, Symbols())]


def test_not_routines_entry_that_is_no_start_is_unused():
    cm = build(many_calls(), Hints(not_routines=[0x8200, 0x8301]))
    assert ("not_routine", "$00:8301") in cm.unused_hints
    assert ("not_routine", "$00:8200") not in cm.unused_hints
