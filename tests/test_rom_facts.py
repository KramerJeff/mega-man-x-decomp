import pytest

from tools.build_port import build_and_run
from tools.rom import load_rom, rom_path
from tests.helpers import make_rom
from tools.bank_facts import load_bank_facts, write_bank_facts
from tools.hints import Entry, Hints
from tools.rom_facts import Facts, Op, carried_banks, read_facts, run_original
from tools.trace import trace


LOG = """op 008010 1 1 86;00 0000;0E68 0003 0005 0000 0002
read 068000 3 008010
dma 0D8000 32
task resume,808534,1,86,30
"""


def test_read_facts_parses_every_kind_of_line(tmp_path):
    path = tmp_path / "facts.txt"
    path.write_text(LOG)
    facts = read_facts(path)
    op = facts.ops[0x008010]
    assert op.dbs == {0x86, 0x00} and op.dps == {0x0000, 0x0E68}
    assert (op.x_min, op.x_max, op.y_min, op.y_max) == (3, 5, 0, 2)
    assert facts.reads[0x068002] == {0x008010}
    assert 0x068003 not in facts.reads
    assert facts.dma[0x0D8000] == 32
    assert facts.tasks == {"resume,808534,1,86,30"}


def test_facts_of_several_movies_are_joined(tmp_path):
    first = tmp_path / "a.txt"
    second = tmp_path / "b.txt"
    first.write_text(LOG)
    second.write_text("op 008010 1 1 95 0010 0001 0002 0009 0009\nread 068002 2 008020\ndma 0D8000 64\n")
    facts = Facts()
    facts.add(read_facts(first))
    facts.add(read_facts(second))
    op = facts.ops[0x008010]
    assert op.dbs == {0x86, 0x00, 0x95} and op.dps == {0, 0x0E68, 0x10}
    assert (op.x_min, op.x_max, op.y_min, op.y_max) == (1, 5, 0, 9)
    assert facts.reads[0x068002] == {0x008010, 0x008020}
    assert facts.dma[0x0D8000] == 64


@pytest.mark.xdist_group("port_build")
@pytest.mark.real_rom
def test_original_rom_logs_facts_and_matches_itself(tmp_path):
    assert build_and_run(run_tests=False) == 0
    log = tmp_path / "facts.txt"
    done = run_original(tmp_path, "boot", ["wait 400"], facts=log, against=rom_path())
    assert done.returncode == 0, done.stderr
    assert "MATCHED 400 frames" in done.stdout
    facts = read_facts(log)
    assert facts.ops[0x0080A1].dbs
    assert any(line.startswith("start,") for line in facts.tasks)
    assert facts.dma


@pytest.mark.xdist_group("port_build")
@pytest.mark.real_rom
def test_a_broken_rom_does_not_match(tmp_path):
    assert build_and_run(run_tests=False) == 0
    rom = bytearray(load_rom(rom_path()))
    rom[0x1A * 0x8000:0x2B * 0x8000] = bytes(0x11 * 0x8000)
    broken = tmp_path / "broken.sfc"
    broken.write_bytes(rom)
    done = run_original(tmp_path, "boot", ["wait 1200"], against=broken)
    assert done.returncode == 1
    assert "DIFFERENT at frame" in done.stderr


def _yielding(chunks, entry=0x8000):
    return trace(make_rom(chunks), [Entry(entry, True, True)], Hints())


def test_carried_banks_follow_an_observed_instruction():
    cm = _yielding({0x8000: b"\xEA\xAD\x00\x90\x20\x00\x81\xAD\x02\x90\x60", 0x8100: b"\xEA\x60"})
    facts = Facts({0x8000: Op({1}, {1}, {0x86}, {0}, 0, 0, 0, 0)})
    banks = carried_banks(cm, facts)
    assert banks[0x8001] == 0x86 and banks[0x8100] == 0x86 and banks[0x8007] == 0x86


def test_carried_banks_stop_at_a_bank_change_and_at_a_clash():
    cm = _yielding({0x8000: b"\xEA\x48\xAB\xAD\x00\x90\x60"})
    seen = {0x8000: Op({1}, {1}, {0x86}, {0}, 0, 0, 0, 0)}
    assert 0x8003 not in carried_banks(cm, Facts(seen))
    seen[0x8003] = Op({1}, {1}, {0x86, 0x95}, {0}, 0, 0, 0, 0)
    assert 0x8003 not in carried_banks(cm, Facts(seen))
    cm = _yielding({0x8000: b"\xF0\x02\xEA\xEA\xAD\x00\x90\x60"})
    split = {0x8002: Op({1}, {1}, {0x86}, {0}, 0, 0, 0, 0), 0x8000: Op({1}, {1}, {0x95}, {0}, 0, 0, 0, 0)}
    assert 0x8004 not in carried_banks(cm, Facts(split))


def test_bank_facts_round_trip_and_reach_the_tracer(tmp_path):
    path = tmp_path / "db_facts.yaml"
    write_bank_facts(path, "ab" * 20, {0x8001: 0x86, 0x018004: 0x86, 0x8007: 0x95}, {0x8001})
    facts = load_bank_facts(path)
    assert facts.sha1 == "ab" * 20 and facts.banks == {0x8001: 0x86, 0x018004: 0x86, 0x8007: 0x95} and facts.seen == {0x8001}
    rom = make_rom({0x8000: b"\xEA\xAD\x00\x90\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(), bank_facts={0x8001: 0x86})
    assert cm.data_bank.get(0x8001) is None
    assert cm.label_db(0x8001) == 0x86 and cm.strict_db(0x8001) == 0x86


def test_play_shifted_reports_the_movies_that_differ(monkeypatch, capsys, tmp_path):
    from types import SimpleNamespace

    from tools import play_shifted

    def fake(folder, name, lines, against):
        assert against.endswith("other.sfc")
        failed = name == "ending"
        return SimpleNamespace(returncode=int(failed), stdout="STOPPED" if failed else "MATCHED", stderr="DIFFERENT at frame 5")

    monkeypatch.setattr(play_shifted, "build_and_run", lambda run_tests: 0)
    monkeypatch.setattr(play_shifted, "ROOT", tmp_path)
    monkeypatch.setattr(play_shifted, "run_original", fake)
    monkeypatch.setattr(play_shifted, "movies", lambda frames, seeds: [("attract", []), ("ending", [])])
    assert play_shifted.main(["other.sfc"]) == 1
    text = capsys.readouterr().out
    assert "ending: DIFFERENT at frame 5 STOPPED" in text and "1 of 2 movies match, failed: ending" in text
