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
    names = [a.name for a in assets]
    assert len(assets) == 457 and sum(a.length for a in assets) == 958007
    assert "data_0a8000_blob" not in names
    assert names[0] == "spc_driver_volume_presets"
    assert {"spc_common_samples_brr_17_a", "spc_common_samples_brr_17_b", "spc_music_1a_part_0dc0_a", "spc_music_1a_part_0dc0_b", "spc_sample_set_45_brr_brr_00_a", "spc_sample_set_45_brr_brr_00_b"} <= set(names)


def _spc(tmp_path, text):
    path = tmp_path / "spc.yaml"
    path.write_text(text)
    return str(path)


SPC_TEXT = (
    '- {name: spc_driver, rom: "$09:8010", aram: "$02C0", length: 16, kind: driver, entry: "$02C0"}\n'
    '- {name: spc_Music_10, rom: "$09:8030", aram: "$0DB0", length: 8, kind: music}\n'
    '- {name: spc_wide, rom: "$09:FFF8", aram: "$0400", length: 12, kind: samples}\n'
)


def test_spc_assets_one_per_payload_and_split(tmp_path):
    from tools.extract_assets import spc_assets
    from tools.spc_trace import load_spc_blocks

    assets = spc_assets(load_spc_blocks(_spc(tmp_path, SPC_TEXT)))
    assert [a.name for a in assets] == ["spc_music_10", "spc_wide_a", "spc_wide_b"]
    assert assets[0] == Asset("spc_music_10", 0x098030, 8, "music")
    assert assets[1] == Asset("spc_wide_a", 0x09FFF8, 8, "samples")
    assert assets[2] == Asset("spc_wide_b", 0x0A8000, 4, "samples")


def test_from_spc_rewrites_file_keeping_unrelated_assets(tmp_path):
    from tools.extract_assets import rewrite_from_spc

    spc = _spc(tmp_path, SPC_TEXT)
    path = _write(
        tmp_path,
        '- {name: font, start: "$01:8010", length: 16, kind: graphics}\n'
        '- {name: blob, start: "$09:8000", length: 32768, kind: data}\n',
    )
    rewrite_from_spc(spc, path)
    names = [a.name for a in load_assets(path)]
    assert names == ["font", "spc_music_10", "spc_wide_a", "spc_wide_b"]
    assert rewrite_from_spc(spc, path) == 4
    assert [a.name for a in load_assets(path)] == names


BRR_PAYLOAD = (
    b"\xAA\xBB\xCC\xDD"
    + b"\x0C\x47\x27\x47\x30\x47\x30\x47"
    + (b"\x0C" + b"\x11" * 8) * 3 + b"\x01" + b"\x11" * 8
    + b"\x0C" + b"\x22" * 8 + b"\x03" + b"\x22" * 8
)
BRR_LAYOUT = '[{at: "$4700", kind: split}, {at: "$4704", kind: directory, count: 2}, {at: "$470C", kind: brr}]'


def _brr_blocks(tmp_path, layout=BRR_LAYOUT):
    from tools.spc_trace import load_spc_blocks

    text = f'- {{name: spc_x, rom: "$09:8020", aram: "$4700", length: {len(BRR_PAYLOAD)}, kind: samples, layout: {layout}}}\n'
    return load_spc_blocks(_spc(tmp_path, text))


def _brr_rom(payload=BRR_PAYLOAD):
    return make_rom({0x098020: payload})


def test_brr_item_splits_one_asset_per_sample(tmp_path):
    from tools.extract_assets import spc_assets

    assets = spc_assets(_brr_blocks(tmp_path), _brr_rom())
    assert [a.name for a in assets] == ["spc_x_part_4700", "spc_x_brr_00", "spc_x_brr_01"]
    assert [(a.start, a.length) for a in assets] == [(0x098020, 4), (0x09802C, 36), (0x098050, 18)]
    assert {a.kind for a in assets} == {"samples"}


def test_brr_sample_without_an_end_block_is_an_error(tmp_path):
    from tools.extract_assets import spc_assets

    payload = bytearray(BRR_PAYLOAD)
    payload[4 + 8 + 27] = 0x0C
    with pytest.raises(ValueError, match=r"BRR sample at \$470C has no end block before \$4730"):
        spc_assets(_brr_blocks(tmp_path), _brr_rom(bytes(payload)))


def test_split_item_is_cut_at_every_pointer_target(tmp_path):
    from tools.extract_assets import spc_assets

    layout = '[{at: "$0DB0", kind: pointers, count: 2, order: be}, {at: "$0DB4", kind: split}]'
    text = '- {name: spc_m, rom: "$09:8020", aram: "$0DB0", length: 32, kind: music, layout: ' + layout + "}\n"
    from tools.spc_trace import load_spc_blocks

    payload = b"\x0D\xC0\x0D\xC8" + bytes(range(28))
    assets = spc_assets(load_spc_blocks(_spc(tmp_path, text)), make_rom({0x098020: payload}))
    assert [a.name for a in assets] == ["spc_m_part_0db4", "spc_m_track_0dc0", "spc_m_track_0dc8"]
    assert [a.length for a in assets] == [12, 8, 8]


def test_zero_directory_entry_is_named_a_directory_entry(tmp_path):
    from tools.extract_assets import spc_assets

    payload = bytearray(BRR_PAYLOAD)
    payload[4:6] = b"\x00\x00"
    with pytest.raises(ValueError, match=r"directory entry at \$4704 names \$0000, which starts no item"):
        spc_assets(_brr_blocks(tmp_path), _brr_rom(bytes(payload)))
