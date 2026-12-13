import os
import re

from tests.helpers import make_rom
from tools.report import render_markdown, report
from tools.symbols import Symbols, load_symbols
from tools.trace import Entry, Hints, trace, trace_project

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def build(chunks, entries=None):
    import tempfile

    from tools.emit import emit

    rom = make_rom(chunks, size=0x20000)
    cm = trace(rom, entries or [Entry(0x8000, True, True)], Hints())
    symbols = Symbols()
    with tempfile.TemporaryDirectory() as d:
        emitted = emit(rom, cm, symbols, d)
    return report(rom, cm, symbols, emitted)


def test_bank_bytes_sum_to_code_bytes():
    r = build({0x8000: b"\x22\x00\x81\x01\x60", 0x018100: b"\xEA\x60"})
    assert r["code_bytes"] == 7
    assert r["code_bytes"] == sum(r["code_bytes_by_bank"].values())
    assert r["code_bytes_by_bank"] == {0: 5, 1: 2}


def test_report_fields_and_sorted_stops():
    r = build({0x8000: b"\xFC\x10\x80\x20\x04\x80\x60"})
    assert r["stops"] == sorted(r["stops"])
    assert r["stops_by_reason"] == {"indirect": 1, "overlap": 1}
    assert r["auto_tables"] == []
    assert r["code_pointer_candidates"] == []
    assert r["immediate_candidates"] == []
    assert r["raw_branches"] == 0
    assert r["conflicts"] == 0


def test_markdown_has_row_per_stop_reason():
    r = build({0x8000: b"\xFC\x10\x80\x20\x04\x80\x60"})
    text = render_markdown(r)
    assert "| indirect | 1 |" in text
    assert "| overlap | 1 |" in text
    assert "$00:8004" in text


def test_real_rom_matches_check(rom, capsys):
    import tempfile

    from tools.check_build import check
    from tools.emit import emit

    check()
    out = capsys.readouterr().out
    skipped = int(re.search(r"skipped overlapping instructions: (\d+)", out).group(1))
    unplaced = int(re.search(r"unplaced symbols: (\d+)", out).group(1))
    cm = trace_project(rom, ROOT)
    symbols = load_symbols(os.path.join(ROOT, "symbols"))
    with tempfile.TemporaryDirectory() as d:
        emitted = emit(rom, cm, symbols, d)
    r = report(rom, cm, symbols, emitted)
    assert r["skipped_overlaps"] == skipped
    assert r["unplaced_symbols"] == unplaced


def test_report_lists_candidates_and_auto_tables():
    chunks = {
        0x8000: b"\xC2\x20\xA9\x00\x90\x7C\x08\x80\x0B\x90\x60",
        0x9000: b"\xEA" * 10 + b"\x60",
    }
    r = build(chunks)
    assert r["immediate_candidates"][0] == {"at": 0x8002, "target": 0x9000, "kind": "immediate", "score": 11}
    assert r["code_pointer_candidates"] == []
    assert r["auto_tables"][0]["table"] == 0x8008
    text = render_markdown(r)
    assert "## Auto jump tables" in text
    assert "| $00:8005 | $00:8008 | 1 |" in text
    assert "## Immediate candidates" in text
    assert "## Table candidates" in text
    assert "| $00:8002 | $00:9000 | immediate | 11 |" in text


def test_report_counts_inline_data_bytes(tmp_path):
    from tools.emit import emit
    from tools.trace import CodeMap

    rom = make_rom({})
    cm = CodeMap.empty()
    cm.inline_data = {0x8003: 2, 0x9000: 3}
    r = report(rom, cm, Symbols(), emit(rom, cm, Symbols(), tmp_path))
    assert r["inline_data_bytes"] == 5
    assert "| Inline data bytes | 5 |" in render_markdown(r)


def test_report_lists_unused_hints(tmp_path):
    from tools.emit import emit
    from tools.hints import JumpTable

    rom = make_rom({0x8000: b"\x60"}, size=0x20000)
    hints = Hints(jump_tables=[JumpTable(0x9000, 0x9010, 1, 0)], returns={0x9100: (True, True)})
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    r = report(rom, cm, Symbols(), emit(rom, cm, Symbols(), tmp_path))
    assert r["unused_hints"] == [("jump_table", "$00:9000"), ("returns", "$00:9100")]
    text = render_markdown(r)
    assert "## Unused hints" in text
    assert "| jump_table | $00:9000 |" in text
    assert "| Unused hints | 2 |" in text
