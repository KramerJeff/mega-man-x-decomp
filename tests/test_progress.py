import os

from tools.progress import load_merged, progress, table
from tools.symbols import Symbols, load_symbols
from tools.trace import CodeMap
from types import SimpleNamespace


def make_cm():
    cm = CodeMap()
    cm.instrs = {a: SimpleNamespace(addr=a, size=n, mnemonic="NOP", mode="implied", operand=None) for a, n in ((0x8000, 3), (0x8003, 1), (0x8004, 2))}
    cm.labels = {0x8000, 0x8004, 0x9000}
    return cm


def test_progress_counts(tmp_path):
    docs = tmp_path / "docs" / "systems"
    docs.mkdir(parents=True)
    (docs / "a.md").write_text("The boot_entry routine. Not boot_entry_two.\n")
    sym = Symbols(rom={0x8000: "boot_entry", 0x8004: "boot_two"}, ram={0x7E0010: "wram_a", 0x7E0020: "wram_b"})
    result = progress(bytearray(1000), make_cm(), sym, str(tmp_path / "docs"))
    assert result == {
        "rom_bytes": 1000,
        "code_bytes": 6,
        "labels": 3,
        "ram_names": 2,
        "ported": 0,
        "routines": 0,
        "named_routines": 0,
        "documented_routines": 0,
    }


def make_port(tmp_path, names, merged=None):
    (tmp_path / "docs").mkdir()
    port = tmp_path / "port" / "src"
    port.mkdir(parents=True)
    (port / "a.c").write_text("".join(f"void {n}(void) {{}}\n" for n in names))
    if merged is not None:
        (tmp_path / "config").mkdir()
        (tmp_path / "config" / "port_merged.yaml").write_text(merged)
    cm = CodeMap()
    cm.instrs = {a: SimpleNamespace(addr=a, size=1, mnemonic="RTS", mode="implied", operand=None) for a in range(0x8000, 0x8004)}
    cm.labels = {0x8000, 0x8001, 0x8002, 0x8003, 0x9000}
    cm.seeds = {0x8000, 0x8001, 0x8002, 0x8003}
    return cm


def test_progress_ported_counts_routines_only(tmp_path):
    cm = make_port(tmp_path, ["routine_a", "inner_label"])
    sym = Symbols(rom={0x8000: "routine_a", 0x8001: "routine_b", 0x9000: "inner_label"})
    assert progress(bytearray(10), cm, sym, str(tmp_path / "docs"))["ported"] == 1


def test_progress_ported_counts_stubs_of_ported_routines(tmp_path):
    cm = make_port(tmp_path, ["routine_a"])
    sym = Symbols(rom={0x8000: "routine_a", 0x8001: "routine_a_stub", 0x8002: "routine_b", 0x8003: "routine_b_stub"})
    assert progress(bytearray(10), cm, sym, str(tmp_path / "docs"))["ported"] == 2


def test_progress_ported_counts_merged_routines(tmp_path):
    cm = make_port(tmp_path, ["routine_a"], "merged:\n- routine_b\n")
    sym = Symbols(rom={0x8000: "routine_a", 0x8001: "routine_b", 0x8002: "routine_c"})
    assert progress(bytearray(10), cm, sym, str(tmp_path / "docs"))["ported"] == 2


def test_merged_names_exist_in_symbols():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    names = load_merged(root)
    assert len(names) == len(set(names)) > 0
    assert set(names) <= set(load_symbols(os.path.join(root, "symbols")).rom.values())


def test_table_shows_ported_as_share_of_routines():
    result = dict.fromkeys(("rom_bytes", "code_bytes", "labels", "ram_names", "named_routines", "documented_routines"), 100)
    assert "| Ported to C | 3 | 75.0% |" in table(dict(result, routines=4, ported=3))


def test_table_labels_code_share_and_has_no_label_percentages():
    result = dict.fromkeys(("rom_bytes", "code_bytes", "labels", "ram_names", "routines", "named_routines", "documented_routines", "ported"), 100)
    text = table(result)
    assert "| Share of ROM that is code (bytes) | 100 | 100.0% |" in text
    assert "Named labels" not in text
    assert "Documented labels" not in text


def test_progress_counts_routines(tmp_path):
    docs = tmp_path / "docs" / "systems"
    docs.mkdir(parents=True)
    (docs / "a.md").write_text("The routine_a does things.\n")
    cm = CodeMap()
    cm.instrs = {a: SimpleNamespace(addr=a, size=1, mnemonic="RTS", mode="implied", operand=None) for a in (0x8000, 0x8001, 0x8002)}
    cm.labels = {0x8000, 0x8001, 0x8002}
    cm.seeds = {0x8000, 0x8001, 0x8002}
    sym = Symbols(rom={0x8000: "routine_a"})
    result = progress(bytearray(10), cm, sym, str(tmp_path / "docs"))
    assert (result["routines"], result["named_routines"], result["documented_routines"]) == (3, 1, 1)
