import os
import re

from tests.helpers import make_rom
from tools.report import render_markdown, report
from tools.symbols import Symbols
from tools.trace import Entry, Hints, trace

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
    assert r["table_candidates"] == []
    assert r["immediate_candidates"] == []
    assert r["raw_branches"] == 0
    assert r["conflicts"] == 0


def test_markdown_has_row_per_stop_reason():
    r = build({0x8000: b"\xFC\x10\x80\x20\x04\x80\x60"})
    text = render_markdown(r)
    assert "| indirect | 1 |" in text
    assert "| overlap | 1 |" in text
    assert "$00:8004" in text


def test_real_rom_matches_check(real_check, capsys):
    from tools.check_build import check

    check(result=real_check.build)
    out = capsys.readouterr().out
    skipped = int(re.search(r"skipped overlapping instructions: (\d+)", out).group(1))
    unplaced = int(re.search(r"unplaced symbols: (\d+)", out).group(1))
    emitted = real_check.emitted
    r = report(real_check.rom, real_check.codemap, real_check.symbols, emitted, with_suggest=False)
    assert r["skipped_overlaps"] == skipped
    assert r["unplaced_symbols"] == unplaced
    assert r["raw_jumps"] == emitted.raw_jumps
    assert r["raw_indirect"] == emitted.raw_indirect == 0
    assert r["raw_table_words"] == emitted.raw_table_words
    assert r["raw_data_refs"] == emitted.raw_data_refs
    assert "| Raw data refs |" in render_markdown(r)
    assert r["yield_dependent_refs"] == emitted.yield_dependent_refs
    assert r["yield_dependent_ref_banks"] == emitted.yield_dependent_ref_banks == {0x06: 765}
    assert "| Yield-dependent refs by bank | $06 765 |" in render_markdown(r)
    assert f"| Yield-dependent refs | {emitted.yield_dependent_refs} |" in render_markdown(r)
    assert "| Raw jumps |" in render_markdown(r)
    assert "| Raw table words |" in render_markdown(r)
    assert "| Tables skipped |" in render_markdown(r)
    assert r["spc_code_bytes"] == emitted.spc_code_bytes == 2518
    assert r["spc_raw_branches"] == emitted.spc_raw_branches == 0
    assert "| SPC code bytes | 2518 |" in render_markdown(r)
    assert "| SPC raw branches | 0 |" in render_markdown(r)


def test_report_lists_candidates_and_auto_tables():
    chunks = {
        0x8000: b"\xC2\x20\xA9\x00\x90\x7C\x08\x80\x0B\x90\x60",
        0x9000: b"\xEA" * 10 + b"\x60",
    }
    r = build(chunks)
    assert r["immediate_candidates"][0] == {"at": 0x8002, "target": 0x9000, "kind": "immediate", "score": 11}
    assert r["table_candidates"] == []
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


def sample_report(monkeypatch=None, tmp_path=None, **kw):
    from tools.emit import emit
    from tools.trace import CodeMap, Conflict
    from tools.hints import JumpTable

    rom = make_rom({}, size=0x20000)
    cm = CodeMap.empty()
    cm.conflicts = [Conflict(0x9000, (True, True), (False, True)), Conflict(0x8100, (True, True), (False, True))]
    cm.auto_tables = [JumpTable(0x9000, 0x9003, 2, 0, True), JumpTable(0x8000, 0x8003, 1, 0, True)]
    return report(rom, cm, Symbols(), emit(rom, cm, Symbols(), tmp_path), **kw)


def test_report_sorts_conflicts_and_auto_tables(tmp_path):
    r = sample_report(tmp_path=tmp_path)
    assert [c[0] for c in r["conflict_list"]] == [0x8100, 0x9000]
    assert [t["at"] for t in r["auto_tables"]] == [0x8000, 0x9000]
    assert set(r["auto_tables"][0]) == {"at", "table", "count", "bank", "auto"}


def fake_suggest(monkeypatch, tables=60, immediates=3):
    import tools.report as report_module
    from tools.suggest import Candidate

    found = [Candidate(0x8000 + i, 0x9000 + i, "immediate", 9) for i in range(immediates)]
    found += [Candidate(0xA000 + 2 * i, 0xB000 + i, "table", 9) for i in range(tables)]
    monkeypatch.setattr(report_module, "suggest", lambda rom, cm: found)


def test_table_candidates_total_is_not_capped(tmp_path, monkeypatch):
    fake_suggest(monkeypatch)
    r = sample_report(tmp_path=tmp_path)
    assert len(r["table_candidates"]) == 50
    assert r["table_candidates_total"] == 60
    assert "code_pointer_candidates" not in r
    assert "| Table candidates | 60 |" in render_markdown(r)


def test_with_suggest_false_skips_suggest(tmp_path, monkeypatch):
    import tools.report as report_module

    def boom(rom, cm):
        raise AssertionError("suggest was called")

    monkeypatch.setattr(report_module, "suggest", boom)
    r = sample_report(tmp_path=tmp_path, with_suggest=False)
    assert r["immediate_candidates"] == []
    assert r["table_candidates"] == []
    assert r["table_candidates_total"] == 0


def test_report_code_bytes_exclude_inline_overlaps(tmp_path):
    from tools.emit import emit

    chunks = {0x8000: b"\x20\x10\x80\x34\x12\x60", 0x8010: b"\x60", 0x9000: b"\x4C\x00\x80"}
    rom = make_rom(chunks, size=0x20000)
    hints = Hints(inline_args={0x8010: 2})
    cm = trace(rom, [Entry(0x8003, True, True), Entry(0x9000, True, True)], hints)
    r = report(rom, cm, Symbols(), emit(rom, cm, Symbols(), tmp_path))
    assert r["code_bytes"] == 8
    assert r["code_bytes"] == sum(r["code_bytes_by_bank"].values())


def test_report_separates_waiting_for_callers(tmp_path):
    from tools.emit import emit

    rom = make_rom({0x8000: b"\x60", 0x8100: b"\x60"}, size=0x20000)
    hints = Hints(returns={0x8100: (True, True), 0x9000: (True, True)})
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x8100, True, True)], hints)
    r = report(rom, cm, Symbols(), emit(rom, cm, Symbols(), tmp_path))
    assert r["waiting_hints"] == [("returns", "$00:8100")]
    assert r["unused_hints"] == [("returns", "$00:9000")]
    text = render_markdown(r)
    assert "## Waiting for callers" in text
    assert "| returns | $00:8100 |" in text


def test_markdown_lists_the_file_layout():
    from tools.layout import Piece

    r = build({0x8000: b"\xEA\x60"})
    assert r["layout"] == []
    text = render_markdown(r)
    assert "## File layout\n\n| Path | Bank | Start | End | Bytes |\n| --- | --- | --- | --- | --- |\n| none | | | | |\n" in text
    r["layout"] = [Piece("engine/task_scheduler.asm", 0, 0x008099, 0x0080DA, "task_scheduler", "task_scheduler_start_task")]
    text = render_markdown(r)
    assert "| engine/task_scheduler.asm | $00 | task_scheduler ($00:8099) | task_scheduler_start_task ($00:80DA) | 65 |" in text


def test_report_takes_the_layout():
    from tools.layout import Piece

    import tempfile

    from tools.emit import emit

    rom = make_rom({0x8000: b"\xEA\x60"}, size=0x20000)
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    pieces = [Piece("engine/x.asm", 0, 0x008000, 0x008001, "first", "second")]
    with tempfile.TemporaryDirectory() as d:
        emitted = emit(rom, cm, Symbols(), d)
    result = report(rom, cm, Symbols(), emitted, layout=pieces)
    assert result["layout"] == pieces
    text = render_markdown(result)
    assert "| engine/x.asm | $00 | first ($00:8000) | second ($00:8001) | 1 |\n" in text
    assert "| none | | | | |" not in text
