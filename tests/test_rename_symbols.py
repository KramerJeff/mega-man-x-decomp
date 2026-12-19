import os

import pytest

from tools.rename_symbols import rename
from tools.symbols import SymbolError

ROM = "init_game = $00:8000 ; 0x20\nread_pad = $00:8100\n"
RAM = "wram_a = $7E:0010 ; 0x2\nwram_b = $7E:0020\n"
DOC = "init_game runs first. See init_game_extra and read_pad.\n"


def build(tmp_path):
    (tmp_path / "symbols").mkdir()
    (tmp_path / "docs" / "systems").mkdir(parents=True)
    (tmp_path / "asm").mkdir()
    (tmp_path / "symbols" / "rom.txt").write_text(ROM)
    (tmp_path / "symbols" / "ram.txt").write_text(RAM)
    (tmp_path / "docs" / "systems" / "boot.md").write_text(DOC)
    (tmp_path / "docs" / "notes.txt").write_text("init_game\n")
    (tmp_path / "asm" / "main.asm").write_text("init_game:\n")
    return str(tmp_path)


def snapshot(root):
    out = {}
    for base, _, names in os.walk(root):
        for n in names:
            p = os.path.join(base, n)
            with open(p, "rb") as f:
                out[p] = f.read()
    return out


def test_rename_updates_symbols_and_docs_only(tmp_path):
    root = build(tmp_path)
    changed = rename([("init_game", "game_boot")], root)
    assert (tmp_path / "symbols" / "rom.txt").read_text() == "game_boot = $00:8000 ; 0x20\nread_pad = $00:8100\n"
    assert (tmp_path / "docs" / "systems" / "boot.md").read_text() == "game_boot runs first. See init_game_extra and read_pad.\n"
    assert (tmp_path / "docs" / "notes.txt").read_text() == "init_game\n"
    assert (tmp_path / "asm" / "main.asm").read_text() == "init_game:\n"
    assert len(changed) == 2


def test_rename_ram_symbol(tmp_path):
    root = build(tmp_path)
    rename([("wram_b", "wram_c")], root)
    assert (tmp_path / "symbols" / "ram.txt").read_text() == "wram_a = $7E:0010 ; 0x2\nwram_c = $7E:0020\n"


def test_dry_run_writes_nothing(tmp_path):
    root = build(tmp_path)
    before = snapshot(root)
    changed = rename([("init_game", "game_boot")], root, dry_run=True)
    assert len(changed) == 2
    assert snapshot(root) == before


def test_code_name_adds_symbol(tmp_path):
    root = build(tmp_path)
    (tmp_path / "docs" / "x.md").write_text("see code_00A1B2 here\n")
    rename([("code_00A1B2", "player_update")], root)
    assert (tmp_path / "symbols" / "rom.txt").read_text() == ROM + "player_update = $00:A1B2\n"
    assert (tmp_path / "docs" / "x.md").read_text() == "see player_update here\n"


@pytest.mark.parametrize(
    "pairs",
    [
        [("init_game", "read_pad")],
        [("init_game", "wram_a")],
        [("init_game", "bad name")],
        [("init_game", "1abc")],
        [("init_game", "code_00AAAA")],
        [("init_game", "data_thing")],
        [("nope", "fine_name")],
        [("init_game", "same"), ("read_pad", "same")],
        [("code_00A1B2", "init_game")],
        [("init_game", "tmp_name"), ("read_pad", "init_game")],
        [("init_game", "a_name"), ("init_game", "b_name")],
        [("code_008000", "fresh_name")],
        [("code_7E0010", "fresh_name")],
    ],
)
def test_refused_rename_changes_nothing(tmp_path, pairs):
    root = build(tmp_path)
    before = snapshot(root)
    mtimes = {p: os.stat(p).st_mtime_ns for p in before}
    with pytest.raises(SymbolError):
        rename(pairs, root)
    assert snapshot(root) == before
    assert {p: os.stat(p).st_mtime_ns for p in before} == mtimes


def test_rename_preserves_non_ascii_docs(tmp_path):
    root = build(tmp_path)
    doc = tmp_path / "docs" / "systems" / "arrow.md"
    doc.write_bytes("init_game \u0141\u2192 read_pad\n".encode("utf-8"))
    rename([("init_game", "game_boot")], root)
    assert doc.read_bytes() == "game_boot \u0141\u2192 read_pad\n".encode("utf-8")


def test_rename_appended_line_uses_existing_ending(tmp_path):
    root = build(tmp_path)
    (tmp_path / "symbols" / "rom.txt").write_bytes(b"init_game = $00:8000\r\nread_pad = $00:8100\r\n")
    rename([("code_008200", "new_thing")], root)
    data = (tmp_path / "symbols" / "rom.txt").read_bytes()
    assert data == b"init_game = $00:8000\r\nread_pad = $00:8100\r\nnew_thing = $00:8200\r\n"


@pytest.mark.parametrize("old", ["code_000010", "code_308000"])
def test_code_name_outside_rom_refused(tmp_path, old):
    root = build(tmp_path)
    before = snapshot(root)
    with pytest.raises(SymbolError):
        rename([(old, "new_thing")], root)
    assert snapshot(root) == before


STRUCTS = (
    "structs:\n"
    "  obj:\n"
    "    base: null\n"
    "    fields:\n"
    "    - {name: OBJ_STATE, offset: 1, size: 1}\n"
    "    - {name: OBJ_STATE_B, offset: 2, size: 1}\n"
)


def build_structs(tmp_path):
    root = build(tmp_path)
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "structs.yaml").write_text(STRUCTS)
    (tmp_path / "docs" / "systems" / "objects.md").write_text("OBJ_STATE and OBJ_STATE_B.\n")
    return root


def test_rename_struct_field(tmp_path):
    root = build_structs(tmp_path)
    changed = rename([("OBJ_STATE", "OBJ_MODE")], root)
    assert (tmp_path / "config" / "structs.yaml").read_text() == STRUCTS.replace("OBJ_STATE,", "OBJ_MODE,")
    assert (tmp_path / "docs" / "systems" / "objects.md").read_text() == "OBJ_MODE and OBJ_STATE_B.\n"
    assert (tmp_path / "symbols" / "rom.txt").read_text() == ROM
    assert len(changed) == 2


@pytest.mark.parametrize("new", ["STATE", "OBJ_state", "OBJ_STATE_B", "obj_mode"])
def test_rename_struct_field_refuses_bad_names(tmp_path, new):
    root = build_structs(tmp_path)
    with pytest.raises(SymbolError):
        rename([("OBJ_STATE", new)], root)


def test_rename_updates_layout_bounds_only(tmp_path):
    from tools.layout import load_layout
    from tools.symbols import load_symbols

    root = build(tmp_path)
    (tmp_path / "config").mkdir()
    layout = tmp_path / "config" / "layout.yaml"
    layout.write_text(
        "files:\n"
        "  - {path: engine/init_game.asm, start: init_game, end: read_pad}\n"
        "  - {path: engine/rest.asm, start: read_pad, end: '$00:8200'}\n"
    )
    changed = rename([("init_game", "game_boot")], root)
    assert str(layout) in changed
    assert layout.read_text() == (
        "files:\n"
        "  - {path: engine/init_game.asm, start: game_boot, end: read_pad}\n"
        "  - {path: engine/rest.asm, start: read_pad, end: '$00:8200'}\n"
    )
    pieces = load_layout(str(layout), load_symbols(str(tmp_path / "symbols")))
    assert pieces[0].start_name == "game_boot"


def test_rename_updates_indexed_bases_symbols(tmp_path):
    root = build(tmp_path)
    (tmp_path / "config").mkdir()
    hints = tmp_path / "config" / "hints.yaml"
    hints.write_text(
        "indexed_bases:\n"
        '- {at: "$01:94E0", symbol: wram_b}\n'
        '- {at: "$01:94F7", symbol: "wram_b"}\n'
        '- {at: "$01:9507", symbol: wram_b_extra}\n'
        'returns:\n  "$00:8000": [true, true]\n'
        "# wram_b stays in notes\n"
    )
    dry = rename([("wram_b", "wram_c")], root, dry_run=True)
    assert str(hints) in dry
    changed = rename([("wram_b", "wram_c")], root)
    assert str(hints) in changed
    assert hints.read_text() == (
        "indexed_bases:\n"
        '- {at: "$01:94E0", symbol: wram_c}\n'
        '- {at: "$01:94F7", symbol: "wram_c"}\n'
        '- {at: "$01:9507", symbol: wram_b_extra}\n'
        'returns:\n  "$00:8000": [true, true]\n'
        "# wram_b stays in notes\n"
    )


def test_rename_without_indexed_bases_leaves_hints_alone(tmp_path):
    root = build(tmp_path)
    (tmp_path / "config").mkdir()
    hints = tmp_path / "config" / "hints.yaml"
    hints.write_text("indexed_bases:\n- {at: \"$01:94E0\", symbol: wram_a}\n")
    changed = rename([("wram_b", "wram_c")], root)
    assert str(hints) not in changed


def test_rename_parent_field_updates_drop_lists(tmp_path):
    root = build(tmp_path)
    (tmp_path / "config").mkdir()
    text = STRUCTS + (
        "  enemy_05:\n"
        "    extends: obj\n"
        "    drop: [OBJ_STATE_B]\n"
        "    fields:\n"
        "    - {name: ENEMY_05_TIMER, offset: 2, size: 1}\n"
    )
    (tmp_path / "config" / "structs.yaml").write_text(text)
    rename([("OBJ_STATE_B", "OBJ_MODE_B")], root)
    assert "drop: [OBJ_MODE_B]" in (tmp_path / "config" / "structs.yaml").read_text()
