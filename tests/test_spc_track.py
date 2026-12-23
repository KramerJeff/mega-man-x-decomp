import pytest

from tests.helpers import make_rom
from tools.spc_track import walk_tracks


def test_walk_follows_a_loop_address_and_stops_at_the_end_byte():
    data = b"\x04\x20\x30\x0E\x02\x10\x02\x17"
    sizes, refs = walk_tracks(data, 0x1000, [0x1000])
    assert sizes == {0x1000: 2, 0x1002: 1, 0x1003: 4, 0x1007: 1}
    assert refs == {0x1005: 0x1002}


def test_walk_follows_a_jump_and_leaves_the_byte_after_it():
    data = b"\x30\x16\x10\x05\x17\x31\x17"
    sizes, refs = walk_tracks(data, 0x1000, [0x1000])
    assert sizes == {0x1000: 1, 0x1001: 3, 0x1005: 1, 0x1006: 1}
    assert refs == {0x1002: 0x1005}


@pytest.mark.parametrize("data,starts,why", [
    (b"\x30\x31", [0x1000], "runs past"),
    (b"\x16\x20\x00", [0x1000], "outside"),
    (b"\x04\x17\x17", [0x1000, 0x1001], "middle"),
])
def test_walk_refuses_a_track_that_does_not_fit(data, starts, why):
    with pytest.raises(ValueError, match=why):
        walk_tracks(data, 0x1000, starts)


TRACKS = b"\x30\x0E\x02\x0D\xB4\x17" + b"\x16\x0D\xB4\x17"
MUSIC = b"\x0D\xB4\x0D\xBA" + TRACKS
EFFECT_TRACK = b"\x30\x16\x1D\x15\x17"
EFFECTS = b"\x1D\x04\x00\x00" + b"\x7F" + b"\x1D\x15" * 8 + EFFECT_TRACK


def _plan(tmp_path, rom_at, aram, payload, kind, layout):
    from tools.spc_trace import load_spc_blocks, resolve_layouts

    path = tmp_path / "spc.yaml"
    path.write_text(f'- {{name: spc_t, rom: "${rom_at >> 16:02X}:{rom_at & 0xFFFF:04X}", aram: "${aram:04X}", length: {len(payload)}, kind: {kind}, layout: {layout}}}\n')
    blocks = load_spc_blocks(str(path))
    return blocks[0], resolve_layouts(make_rom({rom_at: payload}), blocks)["spc_t"]


MUSIC_LAYOUT = '[{at: "$0DB0", kind: pointers, count: 2, order: be}, {at: "$0DB4", kind: tracks}]'
EFFECT_LAYOUT = '[{at: "$1D00", kind: pointers, count: 2, order: be}, {at: "$1D04", kind: sequences}]'


def test_tracks_item_makes_labelled_pieces_and_no_assets(tmp_path):
    _, plan = _plan(tmp_path, 0x098020, 0x0DB0, MUSIC, "music", MUSIC_LAYOUT)
    assert [(p.label, p.length, p.asset) for p in plan.pieces] == [
        ("spc_t_pointers_0DB0", 4, None), ("spc_t_track_0DB4", 6, None), ("spc_t_track_0DBA", 4, None),
    ]
    assert plan.refs[0x0DB7][0].label == "spc_t_track_0DB4"
    assert plan.refs[0x0DBB][0].label == "spc_t_track_0DB4"


def test_sequences_item_types_the_eight_channel_pointers(tmp_path):
    _, plan = _plan(tmp_path, 0x098020, 0x1D00, EFFECTS, "data", EFFECT_LAYOUT)
    assert [p.label for p in plan.pieces] == ["spc_t_pointers_1D00", "spc_t_sequence_1D04", "spc_t_track_1D15"]
    assert [plan.refs[0x1D05 + 2 * i][0].label for i in range(8)] == ["spc_t_track_1D15"] * 8
    assert plan.refs[0x1D17][0].label == "spc_t_track_1D15"


def test_address_inside_a_track_gets_its_own_loop_label(tmp_path):
    payload = b"\x0D\xB2" + b"\x30\x31\x16\x0D\xB3"
    layout = '[{at: "$0DB0", kind: pointers, count: 1, order: be}, {at: "$0DB2", kind: tracks}]'
    _, plan = _plan(tmp_path, 0x098020, 0x0DB0, payload, "music", layout)
    assert [p.label for p in plan.pieces][1:] == ["spc_t_track_0DB2", "spc_t_loop_0DB3"]


def test_bytes_at_a_bank_edge_stay_an_asset_pair_between_addresses(tmp_path):
    payload = b"\x0D\xB2" + b"\x16\x0D\xB6\x17" + b"\x30" * 8 + b"\x16\x0D\xB6"
    layout = '[{at: "$0DB0", kind: pointers, count: 1, order: be}, {at: "$0DB2", kind: tracks}]'
    _, plan = _plan(tmp_path, 0x09FFF6, 0x0DB0, payload, "music", layout)
    assert [(p.label, p.length, p.asset) for p in plan.pieces][1:] == [
        ("spc_t_track_0DB2", 4, None),
        ("spc_t_loop_0DB6_a", 4, "spc_t_loop_0db6_a"),
        ("spc_t_loop_0DB6_b", 4, "spc_t_loop_0db6_b"),
        ("spc_t_part_0DBE", 3, None),
    ]
    assert plan.refs[0x0DBF][0].label == "spc_t_loop_0DB6_a"


def test_bank_edge_inside_an_address_is_refused(tmp_path):
    payload = b"\x0D\xB2" + b"\x30\x16\x0D\xB2"
    layout = '[{at: "$0DB0", kind: pointers, count: 1, order: be}, {at: "$0DB2", kind: tracks}]'
    with pytest.raises(ValueError, match="bank boundary"):
        _plan(tmp_path, 0x09FFFB, 0x0DB0, payload, "music", layout)
