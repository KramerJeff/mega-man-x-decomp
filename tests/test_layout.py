import pytest

from tools.layout import Piece, bank_view, load_layout, split_bank
from tools.symbols import Symbols

LINES = [
    "org $008000",
    "reset:",
    "sei",
    "first:",
    "lda #$00",
    'incbin "../assets/blob.bin"',
    "between:",
    "nop",
    "code_008010:",
    "rts",
    "last:",
    "db $FF,$FF",
]

SYMBOLS = Symbols({0x008000: "reset", 0x008001: "first", 0x008008: "between", 0x008011: "last", 0x018000: "far"})


def _layout(tmp_path, body):
    path = tmp_path / "layout.yaml"
    path.write_text(body)
    return str(path)


def test_load_layout_resolves_symbols_and_addresses(tmp_path):
    path = _layout(tmp_path, 'files:\n  - {path: engine/first.asm, start: first, end: between}\n  - {path: engine/tail.asm, start: "$00:8010", end: last}\n')
    pieces = load_layout(path, SYMBOLS)
    assert [(p.path, p.bank, p.start, p.end) for p in pieces] == [
        ("engine/first.asm", 0, 0x008001, 0x008008),
        ("engine/tail.asm", 0, 0x008010, 0x008011),
    ]


def test_missing_layout_is_empty(tmp_path):
    assert load_layout(str(tmp_path / "none.yaml"), SYMBOLS) == []


def test_empty_files_is_empty(tmp_path):
    assert load_layout(_layout(tmp_path, "files: []\n"), SYMBOLS) == []


def test_split_bank_replaces_piece_with_incsrc():
    pieces = [Piece("engine/first.asm", 0, 0x008001, 0x008008, "first", "between")]
    bank, files = split_bank(0, LINES, pieces)
    assert bank == ["org $008000", "reset:", "sei", 'incsrc "engine/first.asm"'] + LINES[6:]
    assert files == {"engine/first.asm": ["first:", "lda #$00", 'incbin "../../assets/blob.bin"']}


def test_split_bank_finds_auto_labels_by_address():
    pieces = [Piece("engine/auto.asm", 0, 0x008010, 0x008011, None, "last")]
    bank, files = split_bank(0, LINES, pieces)
    assert files == {"engine/auto.asm": ["code_008010:", "rts"]}
    assert 'incsrc "engine/auto.asm"' in bank


def test_split_bank_ignores_pieces_of_other_banks():
    pieces = [Piece("engine/far.asm", 1, 0x018000, 0x018004, "far", None)]
    assert split_bank(0, LINES, pieces) == (LINES, {})


def test_bank_view_inverts_split(tmp_path):
    pieces = [
        Piece("engine/first.asm", 0, 0x008001, 0x008008, "first", "between"),
        Piece("menu/deep/tail.asm", 0, 0x008010, 0x008011, None, "last"),
    ]
    bank, files = split_bank(0, LINES, pieces)
    (tmp_path / "bank_00.asm").write_text("\n".join(bank) + "\n")
    for path, lines in files.items():
        target = tmp_path / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text("\n".join(lines) + "\n")
    assert files["menu/deep/tail.asm"] == ["code_008010:", "rts"]
    assert bank_view(str(tmp_path), 0) == LINES


def test_start_without_label_line_is_refused():
    pieces = [Piece("engine/x.asm", 0, 0x008004, 0x008008, None, "between")]
    with pytest.raises(ValueError, match=r"\$00:8004"):
        split_bank(0, LINES, pieces)


def test_end_without_label_line_is_refused():
    pieces = [Piece("engine/x.asm", 0, 0x008001, 0x008009, "first", None)]
    with pytest.raises(ValueError, match=r"\$00:8009"):
        split_bank(0, LINES, pieces)


def test_overlapping_pieces_are_refused(tmp_path):
    path = _layout(tmp_path, "files:\n  - {path: engine/a.asm, start: reset, end: between}\n  - {path: engine/b.asm, start: first, end: last}\n")
    with pytest.raises(ValueError, match="overlap"):
        load_layout(path, SYMBOLS)


def test_piece_across_banks_is_refused(tmp_path):
    path = _layout(tmp_path, "files:\n  - {path: engine/a.asm, start: reset, end: far}\n")
    with pytest.raises(ValueError, match="bank"):
        load_layout(path, SYMBOLS)


def test_piece_ending_before_its_start_is_refused(tmp_path):
    path = _layout(tmp_path, "files:\n  - {path: engine/a.asm, start: between, end: first}\n")
    with pytest.raises(ValueError, match="end"):
        load_layout(path, SYMBOLS)


@pytest.mark.parametrize("bad", ["Engine/X.asm", "bank_00.asm", "main.asm", "engine/x.txt", "engine/bank_00.asm", "engine/main.asm", "x.asm"])
def test_bad_path_is_refused(tmp_path, bad):
    path = _layout(tmp_path, f"files:\n  - {{path: {bad}, start: reset, end: first}}\n")
    with pytest.raises(ValueError, match="path"):
        load_layout(path, SYMBOLS)


def test_two_pieces_with_one_path_are_refused(tmp_path):
    path = _layout(tmp_path, "files:\n  - {path: engine/a.asm, start: reset, end: first}\n  - {path: engine/a.asm, start: between, end: last}\n")
    with pytest.raises(ValueError, match="engine/a.asm"):
        load_layout(path, SYMBOLS)


def test_unknown_symbol_is_refused(tmp_path):
    path = _layout(tmp_path, "files:\n  - {path: engine/a.asm, start: nowhere, end: first}\n")
    with pytest.raises(ValueError, match="nowhere"):
        load_layout(path, SYMBOLS)


def test_missing_end_is_refused(tmp_path):
    path = _layout(tmp_path, "files:\n  - {path: engine/a.asm, start: reset}\n")
    with pytest.raises(ValueError, match="end"):
        load_layout(path, SYMBOLS)


def test_unknown_key_is_refused(tmp_path):
    path = _layout(tmp_path, "files:\n  - {path: engine/a.asm, start: reset, end: first, size: 3}\n")
    with pytest.raises(ValueError, match="size"):
        load_layout(path, SYMBOLS)


def test_mirror_bank_address_is_canonical(tmp_path):
    path = _layout(tmp_path, 'files:\n  - {path: engine/a.asm, start: "$80:8000", end: "$80:8001"}\n')
    assert [(p.bank, p.start, p.end, p.start_name) for p in load_layout(path, SYMBOLS)] == [(0, 0x008000, 0x008001, "reset")]


def test_missing_unnamed_label_says_to_give_the_symbol_name():
    pieces = [Piece("engine/x.asm", 0, 0x008004, 0x008008, None, "between")]
    with pytest.raises(ValueError, match="symbol name"):
        split_bank(0, LINES, pieces)
