import pytest

from tools.spc_trace import spc_trace

BASE = 0x0400


def _trace(data, entries=(BASE,), tables=()):
    return spc_trace(bytes(data), BASE, list(entries), tables)


def test_straight_line_stops_at_ret():
    m = _trace(b"\xE8\x05\x6F\xFF\xFF")
    assert sorted(m.instrs) == [0x0400, 0x0402]


def test_conditional_branch_follows_both_ways():
    m = _trace(b"\xD0\x01\x6F\x6F")
    assert sorted(m.instrs) == [0x0400, 0x0402, 0x0403]
    assert 0x0403 in m.labels


def test_bra_does_not_fall_through():
    m = _trace(b"\x2F\x01\xFF\x6F")
    assert sorted(m.instrs) == [0x0400, 0x0403]


def test_call_follows_target_and_falls_through():
    m = _trace(b"\x3F\x05\x04\x6F\xFF\x6F")
    assert sorted(m.instrs) == [0x0400, 0x0403, 0x0405]
    assert 0x0405 in m.labels


def test_jmp_absolute_follows_target_only():
    m = _trace(b"\x5F\x04\x04\xFF\x6F")
    assert sorted(m.instrs) == [0x0400, 0x0404]


def test_reti_and_brk_stop():
    assert sorted(_trace(b"\x7F\x6F").instrs) == [0x0400]
    assert sorted(_trace(b"\x0F\x6F").instrs) == [0x0400]


def test_branch_outside_block_counts_raw():
    m = _trace(b"\xD0\x7E\x6F")
    assert m.raw_branches == 1
    assert sorted(m.instrs) == [0x0400, 0x0402]
    assert m.labels == {0x0400}


def test_call_outside_block_counts_raw():
    m = _trace(b"\x3F\x00\x90\x6F")
    assert m.raw_branches == 1


def test_extra_entries_are_traced_and_labelled():
    m = _trace(b"\x6F\xFF\x6F", entries=[BASE, 0x0402])
    assert 0x0402 in m.instrs and 0x0402 in m.labels


def test_code_table_words_become_entries():
    m = _trace(b"\x6F\x05\x04\x06\x04\x6F\x6F", tables=[(0x0401, 2)])
    assert m.tables == {0x0401: [0x0405, 0x0406]}
    assert 0x0405 in m.instrs and 0x0406 in m.instrs
    assert {0x0405, 0x0406} <= m.labels


def test_code_table_target_outside_block_refused():
    with pytest.raises(ValueError, match="0900"):
        _trace(b"\x6F\x00\x09", tables=[(0x0401, 1)])


def test_overlapping_instruction_refused():
    with pytest.raises(ValueError, match="0401"):
        _trace(b"\x3F\x01\x04\x6F", entries=[BASE])


def test_falling_off_the_end_stops_quietly():
    m = _trace(b"\x00\x00")
    assert sorted(m.instrs) == [0x0400, 0x0401]


def test_truncated_final_instruction_refused():
    with pytest.raises(ValueError):
        _trace(b"\x00\xE5\x12")


def test_indirect_jmp_is_not_followed():
    m = _trace(b"\x1F\x04\x04\x6F", tables=[])
    assert sorted(m.instrs) == [0x0400]
    assert m.raw_branches == 0


def test_falling_off_the_end_counts_as_raw_branch():
    assert _trace(b"\x00\x00").raw_branches == 1


def test_stopping_instruction_at_the_end_is_not_raw():
    assert _trace(b"\x00\x6F").raw_branches == 0


def test_branch_to_block_end_counts_raw():
    assert _trace(b"\x2F\x00").raw_branches == 1


def _load(tmp_path, text):
    from tools.spc_trace import load_spc_blocks

    path = tmp_path / "spc.yaml"
    path.write_text(text)
    return load_spc_blocks(str(path))


def _block(**fields):
    base = {"name": "blk", "rom": '"$01:8000"', "aram": '"$0400"', "length": "16", "kind": "driver"}
    base.update({k: str(v) for k, v in fields.items()})
    return "- {" + ", ".join(f"{k}: {v}" for k, v in base.items()) + "}\n"


def test_spc_block_loads_all_fields(tmp_path):
    text = _block(entry='"$0400"', entries='["$0404"]', code_tables='[{table: "$0408", count: 2}]', data='["$040C"]')
    block = _load(tmp_path, text)[0]
    assert (block.name, block.rom, block.aram, block.length, block.kind) == ("blk", 0x018000, 0x0400, 16, "driver")
    assert block.entry == 0x0400 and block.entries == (0x0404,)
    assert block.code_tables == ((0x0408, 2),) and block.data == (0x040C,)


def test_spc_mirror_rom_address_is_canonical(tmp_path):
    assert _load(tmp_path, _block(rom='"$81:8000"'))[0].rom == 0x018000


def test_spc_missing_file_is_empty(tmp_path):
    from tools.spc_trace import load_spc_blocks

    assert load_spc_blocks(str(tmp_path / "none.yaml")) == []


def test_spc_unknown_key_errors(tmp_path):
    with pytest.raises(ValueError, match="entires"):
        _load(tmp_path, _block(entires='["$0404"]'))


def test_spc_unknown_kind_errors(tmp_path):
    with pytest.raises(ValueError, match="drvier"):
        _load(tmp_path, _block(kind="drvier"))


def test_spc_unknown_code_table_key_errors(tmp_path):
    with pytest.raises(ValueError, match="cnt"):
        _load(tmp_path, _block(code_tables='[{table: "$0408", cnt: 2}]'))


@pytest.mark.parametrize("length", ["'16'", "0", "-4", "true", "1.5"])
def test_spc_bad_length_errors_naming_block(tmp_path, length):
    with pytest.raises(ValueError, match="blk.*length"):
        _load(tmp_path, _block(length=length))


def test_spc_duplicate_names_error(tmp_path):
    text = _block() + _block(rom='"$01:9000"')
    with pytest.raises(ValueError, match="duplicate.*blk"):
        _load(tmp_path, text)


def test_spc_rom_below_8000_errors(tmp_path):
    with pytest.raises(ValueError, match="blk"):
        _load(tmp_path, _block(rom='"$01:7000"'))


def test_spc_aram_overflow_errors(tmp_path):
    with pytest.raises(ValueError, match="blk.*sound-RAM"):
        _load(tmp_path, _block(aram='"$FFF8"', length=16))


def test_spc_overlapping_rom_ranges_error(tmp_path):
    text = _block(name="one") + _block(name="two", rom='"$01:8008"')
    with pytest.raises(ValueError, match="one.*two"):
        _load(tmp_path, text)


def test_spc_same_aram_different_rom_is_fine(tmp_path):
    text = _block(name="one") + _block(name="two", rom='"$01:9000"')
    assert len(_load(tmp_path, text)) == 2


def test_spc_bad_aram_names_block(tmp_path):
    with pytest.raises(ValueError, match="blk"):
        _load(tmp_path, _block(aram='"$400"'))


def test_spc_missing_field_names_block(tmp_path):
    with pytest.raises(ValueError, match="blk.*kind"):
        _load(tmp_path, "- {name: blk, rom: \"$01:8000\", aram: \"$0400\", length: 4}\n")


def test_real_spc_config_loads():
    import os

    from tools.spc_trace import load_spc_blocks

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    blocks = load_spc_blocks(os.path.join(root, "config", "spc.yaml"))
    assert len(blocks) > 50
    assert blocks[1].name == "spc_driver" and blocks[1].kind == "driver"


def test_spc_overlap_across_bank_boundary_errors(tmp_path):
    text = _block(name="big", rom='"$01:FFF0"', length=64) + _block(name="inside", rom='"$02:8010"')
    with pytest.raises(ValueError, match="big.*inside"):
        _load(tmp_path, text)


def test_spc_adjacent_across_bank_boundary_is_fine(tmp_path):
    text = _block(name="big", rom='"$01:FFF0"', length=16) + _block(name="next", rom='"$02:8000"')
    assert len(_load(tmp_path, text)) == 2


def _upload_rom():
    from tests.helpers import make_rom

    return make_rom({
        0x098000: b"\x09\x00\x00\x00\x00\x00\x00\x00\x00",
        0x098009: b"\x00\x00\xC0\x02",
    })


def test_upload_table_size_comes_from_entry_zero():
    from tools.spc_trace import read_upload_table

    entries = read_upload_table(_upload_rom(), 0x098000)
    assert [e.index for e in entries] == [0, 1, 2]
    assert [e.used for e in entries] == [True, False, False]
    assert entries[0].header == 0x098009 and entries[0].mirror == 0x80


def test_upload_walk_ends_at_zero_length_header():
    from tools.spc_trace import walk_upload

    chain = walk_upload(_upload_rom(), [], 0x098009)
    assert chain.headers == () and chain.end_header == 0x098009 and chain.entry == 0x02C0


def test_upload_walk_refuses_unknown_payload():
    from tests.helpers import make_rom
    from tools.spc_trace import walk_upload

    rom = make_rom({0x098000: b"\x01\x00\x00\x04\xAA\x00\x00\x00\x00"})
    assert walk_upload(rom, [], 0x098000) is None


LAYOUT = '[{at: "$4700", kind: directory, count: 2}, {at: "$4708", kind: records, stride: 4, count: 2, name: inst}, {at: "$4710", kind: brr}]'


def _layout_block(layout, length=40):
    return _block(name="spc_x", aram='"$4700"', length=length, kind="samples", layout=layout)


def test_layout_items_parse_in_order(tmp_path):
    block = _load(tmp_path, _layout_block(LAYOUT))[0]
    assert [i.kind for i in block.layout] == ["directory", "records", "brr"]
    assert block.layout[1].stride == 4 and block.layout[1].name == "inst"
    assert [i.end for i in block.layout] == [0x4708, 0x4710, 0x4728]


def test_layout_item_outside_the_block_is_an_error(tmp_path):
    layout = '[{at: "$4700", kind: brr}, {at: "$4800", kind: directory, count: 1}]'
    with pytest.raises(ValueError, match=r"layout item at \$4800 is outside block spc_x"):
        _load(tmp_path, _layout_block(layout))


def test_layout_items_that_overlap_are_an_error(tmp_path):
    layout = '[{at: "$4700", kind: directory, count: 2}, {at: "$4704", kind: records, stride: 4, count: 2}, {at: "$4710", kind: brr}]'
    with pytest.raises(ValueError, match=r"layout items at \$4700 and \$4704 overlap"):
        _load(tmp_path, _layout_block(layout))


def test_layout_bytes_no_item_covers_are_an_error(tmp_path):
    layout = '[{at: "$4700", kind: directory, count: 1}, {at: "$4708", kind: brr}]'
    with pytest.raises(ValueError, match=r"leaves \$4704-\$4708 uncovered"):
        _load(tmp_path, _layout_block(layout))


def test_layout_on_a_driver_block_is_an_error(tmp_path):
    text = _block(layout='[{at: "$0400", kind: brr}]')
    with pytest.raises(ValueError, match="driver"):
        _load(tmp_path, text)


def _pointer_rom():
    from tests.helpers import make_rom

    payload = b"\x08\x47\x00\x00" + bytes(12)
    return make_rom({
        0x098000: b"\x09\x00\x00\x00\x00\x00\x1C\x00\x00",
        0x098009: b"\x00\x00\xC0\x02",
        0x09801C: b"\x10\x00\x00\x47" + payload + b"\x00\x00\xC0\x02",
    })


def test_pointer_to_no_item_names_the_upload(tmp_path):
    from tools.spc_trace import resolve_layouts

    layout = '[{at: "$4700", kind: pointers, count: 2}, {at: "$4704", kind: records, stride: 4, count: 3}]'
    blocks = _load(tmp_path, _block(name="spc_x", rom='"$09:8020"', aram='"$4700"', length=16, kind="data", layout=layout))
    with pytest.raises(ValueError, match=r"pointer at \$4700 names \$4708, which starts no item in upload 02"):
        resolve_layouts(_pointer_rom(), blocks, 0x098000)


def test_pointer_into_a_sample_needs_a_start_in_the_same_block(tmp_path):
    from tests.helpers import make_rom
    from tools.spc_trace import resolve_layouts

    block_a = b"\x06\x47\x06\x47" + b"\x15\x47" + (b"\x0C" + b"\x11" * 8) + b"\x01" + b"\x11" * 8
    block_b = b"\x15\x47\x15\x47" + bytes(17) + b"\x01" + b"\x22" * 8
    rom = make_rom({
        0x098020: block_a,
        0x098020 + len(block_a): b"\x1E\x00\x00\x47",
        0x098020 + len(block_a) + 4: block_b,
    })
    layout_a = '[{at: "$4700", kind: directory, count: 1}, {at: "$4704", kind: pointers, count: 1}, {at: "$4706", kind: brr}]'
    layout_b = '[{at: "$4700", kind: directory, count: 1}, {at: "$4704", kind: records, stride: 17, count: 1}, {at: "$4715", kind: brr}]'
    text = (
        _block(name="spc_a", rom='"$09:8020"', aram='"$4700"', length=len(block_a), kind="samples", layout=layout_a)
        + _block(name="spc_b", rom=f'"$09:{0x8020 + len(block_a) + 4:04X}"', aram='"$4700"', length=len(block_b), kind="samples", layout=layout_b)
    )
    with pytest.raises(ValueError, match=r"pointer at \$4704 names \$4715, which starts no item"):
        resolve_layouts(rom, _load(tmp_path, text), None)
