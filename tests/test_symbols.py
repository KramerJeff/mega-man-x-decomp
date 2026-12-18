import pytest

from tools.symbols import (
    SymbolError,
    Symbols,
    export_mlb,
    export_sym,
    load_symbols,
)


def write(tmp_path, rom="", ram=""):
    (tmp_path / "rom.txt").write_text(rom)
    (tmp_path / "ram.txt").write_text(ram)
    return load_symbols(str(tmp_path))


def test_parse_rom_and_ram_lines(tmp_path):
    sym = write(
        tmp_path,
        "player_dash_update = $01:8917 ; 0x40\n",
        "wram_player_x_pos = $7E:00D8 ; 0x2\n",
    )
    assert sym.name_for(0x018917) == "player_dash_update"
    assert sym.addr_for("player_dash_update") == 0x018917
    assert sym.size_for("player_dash_update") == 0x40
    assert sym.name_for(0x7E00D8) == "wram_player_x_pos"
    assert sym.addr_for("wram_player_x_pos") == 0x7E00D8
    assert sym.size_for("wram_player_x_pos") == 2


def test_size_optional(tmp_path):
    sym = write(tmp_path, "foo = $01:8917\n")
    assert sym.size_for("foo") is None
    assert sym.size_for("missing") is None


def test_blank_and_hash_lines_ignored(tmp_path):
    sym = write(tmp_path, "\n# note\nfoo = $01:8917\n\n")
    assert sym.name_for(0x018917) == "foo"


def test_missing_files_are_empty(tmp_path):
    sym = load_symbols(str(tmp_path))
    assert sym.name_for(0x018917) is None


def test_mirror_resolves_to_same_symbol(tmp_path):
    sym = write(tmp_path, "foo = $01:8917\n")
    assert sym.name_for(0x818917) == "foo"


def test_rom_symbol_stored_with_mirror_bank(tmp_path):
    sym = write(tmp_path, "foo = $81:8917\n")
    assert sym.name_for(0x018917) == "foo"
    assert sym.addr_for("foo") == 0x018917


def test_duplicate_name_within_file(tmp_path):
    with pytest.raises(SymbolError):
        write(tmp_path, "foo = $01:8917\nfoo = $01:8920\n")


def test_duplicate_name_across_files(tmp_path):
    with pytest.raises(SymbolError):
        write(tmp_path, "foo = $01:8917\n", "foo = $7E:0010\n")


def test_two_names_same_address(tmp_path):
    with pytest.raises(SymbolError):
        write(tmp_path, "foo = $01:8917\nbar = $81:8917\n")


def test_malformed_line_reports_file_and_line(tmp_path):
    with pytest.raises(SymbolError) as info:
        write(tmp_path, "foo = $01:8917\nthis is wrong\n")
    assert "rom.txt" in str(info.value)
    assert "2" in str(info.value)


def test_invalid_label_name(tmp_path):
    with pytest.raises(SymbolError):
        write(tmp_path, "1bad = $01:8917\n")
    with pytest.raises(SymbolError):
        write(tmp_path, "has-dash = $01:8917\n")


def test_mlb_export(tmp_path):
    sym = Symbols(rom={0x018917: "player_dash_update"}, ram={0x7E00D8: "wram_x", 0x7F0010: "wram_y"})
    out = tmp_path / "out.mlb"
    export_mlb(sym, str(out))
    lines = out.read_text().splitlines()
    assert "SnesPrgRom:8917:player_dash_update" in lines
    assert "SnesWorkRam:D8:wram_x" in lines
    assert "SnesWorkRam:10010:wram_y" in lines


def test_sym_export_sorted(tmp_path):
    sym = Symbols(
        rom={0x80C000: "late", 0x018917: "player_dash_update"},
        ram={0x7E00D8: "wram_x"},
    )
    out = tmp_path / "out.sym"
    export_sym(sym, str(out))
    lines = out.read_text().splitlines()
    assert lines == [
        "[labels]",
        "00:C000 late",
        "01:8917 player_dash_update",
        "7E:00D8 wram_x",
    ]


def test_cli_export_writes_files():
    import os

    from tools.symbols import main

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    assert main(["export"]) == 0
    assert os.path.exists(os.path.join(root, "build", "mmx.mlb"))
    assert os.path.exists(os.path.join(root, "build", "mmx.sym"))
    assert main(["bogus"]) == 2


def test_exports_use_lf_only(tmp_path):
    sym = Symbols(rom={0x018917: "foo"}, ram={0x7E00D8: "bar"})
    export_mlb(sym, str(tmp_path / "a.mlb"))
    export_sym(sym, str(tmp_path / "a.sym"))
    assert b"\r" not in (tmp_path / "a.mlb").read_bytes()
    assert b"\r" not in (tmp_path / "a.sym").read_bytes()


@pytest.mark.parametrize("line", ["foo = $30:8000\n", "foo = $00:0010\n", "foo = $01:7FFF\n"])
def test_rom_file_rejects_non_rom_addresses(tmp_path, line):
    with pytest.raises(SymbolError):
        write(tmp_path, line)


def test_rom_file_accepts_last_rom_byte(tmp_path):
    sym = write(tmp_path, "foo = $2F:FFFF\n")
    assert sym.name_for(0x2FFFFF) == "foo"


def test_sram_line_loads(tmp_path):
    sym = write(tmp_path, "", "sram_probe = $70:0800 ; 0x1\nsram_last = $7D:7FFF\n")
    assert sym.name_for(0x700800) == "sram_probe"
    assert sym.addr_for("sram_probe") == 0x700800
    assert sym.name_for(0x7D7FFF) == "sram_last"
    assert sym.size_for("sram_probe") == 1


@pytest.mark.parametrize("line", ["sram_probe = $70:8000\n", "sram_probe = $7D:FFFF\n", "sram_probe = $6F:0000\n"])
def test_sram_names_outside_the_sram_window_are_refused(tmp_path, line):
    with pytest.raises(SymbolError):
        write(tmp_path, "", line)


def test_sram_name_does_not_shadow_rom_mirror(tmp_path):
    sym = write(tmp_path, "foo = $01:8917\n", "sram_probe = $70:0800\n")
    assert sym.name_for(0x700800) == "sram_probe"
    assert sym.name_for(0x018917) == "foo"
    assert sym.name_for(0x708800) is None


def test_mlb_export_names_sram(tmp_path):
    sym = Symbols(ram={0x700800: "sram_probe", 0x710004: "sram_far"})
    out = tmp_path / "out.mlb"
    export_mlb(sym, str(out))
    lines = out.read_text().splitlines()
    assert "SnesSaveRam:800:sram_probe" in lines
    assert "SnesSaveRam:8004:sram_far" in lines
