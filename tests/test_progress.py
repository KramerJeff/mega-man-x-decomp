from tools.progress import progress
from tools.symbols import Symbols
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
        "named_labels": 2,
        "documented": 1,
        "ram_names": 2,
        "ported": 0,
        "routines": 0,
        "named_routines": 0,
        "documented_routines": 0,
    }


def test_progress_ported(tmp_path):
    (tmp_path / "docs").mkdir()
    port = tmp_path / "port" / "src"
    port.mkdir(parents=True)
    (port / "a.c").write_text("void boot_entry(void) {}\n")
    sym = Symbols(rom={0x8000: "boot_entry", 0x8004: "boot_two"})
    result = progress(bytearray(10), make_cm(), sym, str(tmp_path / "docs"))
    assert result["ported"] == 1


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
