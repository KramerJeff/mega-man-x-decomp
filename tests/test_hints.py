import tools.hints as hints_module
import tools.trace as trace_module


def test_trace_reexports_hint_types():
    for name in ("JumpTable", "CodePointer", "CodeTable", "Hints", "Entry", "parse_addr", "load_hints"):
        assert getattr(trace_module, name) is getattr(hints_module, name)


def test_trace_and_suggest_use_rom_helper():
    import tools.rom as rom_module
    import tools.suggest as suggest_module

    assert not hasattr(trace_module, "_pc_or_none")
    assert suggest_module.pc_or_none is rom_module.pc_or_none


import pytest

from tests.helpers import make_rom
from tools.hints import CodeTable, JumpTable, load_hints
from tools.trace import Entry, Hints, Stop, trace


def write(tmp_path, text):
    path = tmp_path / "hints.yaml"
    path.write_text(text, encoding="utf-8")
    return str(path)


def test_unknown_top_level_key_rejected(tmp_path):
    with pytest.raises(ValueError, match="jumptables"):
        load_hints(write(tmp_path, "jumptables: []\n"))


@pytest.mark.parametrize(
    "text,message",
    [
        ("jump_tables:\n- {at: 1, table: 2, count: 2}\n", r"jump_tables\[0\]: missing bank"),
        ("entries:\n- {addr: 0x8000, m8: true}\n", r"entries\[0\]: missing x8"),
        ("code_pointers:\n- {bank: 0, m8: true, x8: true}\n", r"code_pointers\[0\]: missing at"),
        ("code_tables:\n- {table: 1, count: 1, bank: 0, m8: true}\n", r"code_tables\[0\]: missing x8"),
    ],
)
def test_missing_key_message(tmp_path, text, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, text))


@pytest.mark.parametrize("count", ["0", "-1", "true", "'x'", "1.5"])
def test_count_must_be_positive_integer(tmp_path, count):
    text = f"jump_tables:\n- {{at: 0x8000, table: 0x8010, count: {count}, bank: 0}}\n"
    with pytest.raises(ValueError, match="count"):
        load_hints(write(tmp_path, text))
    text = f"code_tables:\n- {{table: 0x8010, count: {count}, bank: 0, m8: true, x8: true}}\n"
    with pytest.raises(ValueError, match="count"):
        load_hints(write(tmp_path, text))


@pytest.mark.parametrize("stride", ["0", "-2", "false", "'x'"])
def test_stride_must_be_positive_integer(tmp_path, stride):
    text = f"code_tables:\n- {{table: 0x8010, count: 2, bank: 0, m8: true, x8: true, stride: {stride}}}\n"
    with pytest.raises(ValueError, match="stride"):
        load_hints(write(tmp_path, text))


def test_returns_accepts_list_and_mapping(tmp_path):
    h = load_hints(write(tmp_path, "returns:\n  0x8010: [true, false]\n  0x8020: {m8: false, x8: true}\n"))
    assert h.returns == {0x8010: (True, False), 0x8020: (False, True)}


@pytest.mark.parametrize("value", ["[true]", "{m8: true}", "5", "[true, false, true]"])
def test_returns_rejects_malformed(tmp_path, value):
    with pytest.raises(ValueError, match="returns"):
        load_hints(write(tmp_path, f"returns:\n  0x8010: {value}\n"))


def test_long_code_table_defaults_to_stride_three():
    assert CodeTable(0x8100, 2, 0, True, True, long=True).stride == 3
    assert CodeTable(0x8100, 2, 0, True, True).stride == 2
    assert CodeTable(0x8100, 2, 0, True, True, stride=5, long=True).stride == 5


def test_out_of_rom_jump_table_is_bad_hint():
    rom = make_rom({0x8000: b"\x7C\x10\x80"}, size=0x10000)
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=100000, bank=0)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert Stop(0x8000, "bad_hint") in cm.stops
    assert all(s.reason != "non_rom_target" for s in cm.stops)


def test_out_of_rom_code_table_is_bad_hint():
    rom = make_rom({0x8000: b"\x60"}, size=0x10000)
    hints = Hints(code_tables=[CodeTable(0x8100, 100000, 0, True, True)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert Stop(0x8100, "bad_hint") in cm.stops


def test_zero_count_code_table_is_bad_hint():
    rom = make_rom({0x8000: b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(code_tables=[CodeTable(0x8100, 0, 0, True, True)]))
    assert Stop(0x8100, "bad_hint") in cm.stops
