import pytest

from tests.helpers import make_rom
from tools.extract_assets import Asset, extract, load_assets


def _write(tmp_path, text):
    path = tmp_path / "assets.yaml"
    path.write_text(text)
    return str(path)


def test_load_assets_parses_fields(tmp_path):
    path = _write(tmp_path, '- {name: font, start: "$01:8010", length: 16, kind: graphics}\n')
    assert load_assets(path) == [Asset("font", 0x018010, 16, "graphics")]


def test_missing_file_is_empty(tmp_path):
    assert load_assets(str(tmp_path / "none.yaml")) == []


def test_crossing_bank_refused(tmp_path):
    path = _write(tmp_path, '- {name: font, start: "$01:FFF0", length: 32, kind: data}\n')
    with pytest.raises(ValueError, match="bank"):
        load_assets(path)


def test_duplicate_name_refused(tmp_path):
    path = _write(
        tmp_path,
        '- {name: font, start: "$01:8000", length: 4, kind: data}\n'
        '- {name: font, start: "$01:9000", length: 4, kind: data}\n',
    )
    with pytest.raises(ValueError, match="font"):
        load_assets(path)


def test_overlap_refused(tmp_path):
    path = _write(
        tmp_path,
        '- {name: a, start: "$01:8000", length: 8, kind: data}\n'
        '- {name: b, start: "$01:8004", length: 8, kind: data}\n',
    )
    with pytest.raises(ValueError, match="overlap"):
        load_assets(path)


def test_zero_length_refused(tmp_path):
    path = _write(tmp_path, '- {name: a, start: "$01:8000", length: 0, kind: data}\n')
    with pytest.raises(ValueError, match="length"):
        load_assets(path)


def test_bad_name_refused(tmp_path):
    path = _write(tmp_path, '- {name: Bad-Name, start: "$01:8000", length: 4, kind: data}\n')
    with pytest.raises(ValueError, match="name"):
        load_assets(path)


def test_extract_writes_bytes(tmp_path):
    rom = make_rom({0x018010: b"\x01\x02\x03\x04"})
    extract(rom, [Asset("font", 0x018010, 4, "graphics")], str(tmp_path / "out"))
    assert (tmp_path / "out" / "font.bin").read_bytes() == b"\x01\x02\x03\x04"


def test_uppercase_name_refused(tmp_path):
    path = _write(tmp_path, '- {name: Font, start: "$01:8000", length: 4, kind: gfx}\n')
    with pytest.raises(ValueError, match="Font"):
        load_assets(path)


def test_digit_leading_name_refused(tmp_path):
    path = _write(tmp_path, '- {name: 1font, start: "$01:8000", length: 4, kind: gfx}\n')
    with pytest.raises(ValueError, match="1font"):
        load_assets(path)


def test_mirror_bank_start_is_canonical(tmp_path):
    path = _write(tmp_path, '- {name: font, start: "$81:8000", length: 4, kind: gfx}\n')
    assert load_assets(path)[0].start == 0x018000


def test_bad_start_names_the_asset(tmp_path):
    path = _write(tmp_path, '- {name: font, start: "01:8000", length: 4, kind: gfx}\n')
    with pytest.raises(ValueError, match="font"):
        load_assets(path)


def test_real_assets_load():
    import os

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    assets = load_assets(os.path.join(root, "config", "assets.yaml"))
    assert [a.name for a in assets] == ["data_0a8000_blob"]
