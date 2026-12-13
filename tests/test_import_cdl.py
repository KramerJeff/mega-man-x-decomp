import pytest
import yaml

from tools.import_cdl import CdlByte, cdl_to_entries, merge_into_hints, read_cdl
from tools.trace import Entry, load_hints

CODE, DATA, JUMP, SUB, X8, M8 = 0x01, 0x02, 0x04, 0x08, 0x10, 0x20


def write_cdl(tmp_path, flags, header=b""):
    p = tmp_path / "t.cdl"
    p.write_bytes(header + bytes(flags))
    return str(p)


def test_read_cdl_decodes_flags(tmp_path):
    path = write_cdl(tmp_path, [CODE | SUB | M8, DATA, CODE | JUMP | X8, 0])
    cdl = read_cdl(path, 4)
    assert len(cdl) == 4
    assert cdl[0] == CdlByte(0, True, False, False, True, False, True)
    assert cdl[1] == CdlByte(1, False, True, False, False, False, False)
    assert cdl[2] == CdlByte(2, True, False, True, False, True, False)
    assert cdl[3] == CdlByte(3, False, False, False, False, False, False)


def test_read_cdl_ignores_header(tmp_path):
    path = write_cdl(tmp_path, [CODE, 0], header=b"CDLHEADER")
    cdl = read_cdl(path, 2)
    assert cdl[0].code and not cdl[1].code


def test_read_cdl_too_short(tmp_path):
    path = write_cdl(tmp_path, [CODE])
    with pytest.raises(ValueError):
        read_cdl(path, 4)


def test_sub_entry_with_m8_yields_entry(tmp_path):
    flags = [0] * 0x8001
    flags[0x10] = CODE | SUB | M8
    cdl = read_cdl(write_cdl(tmp_path, flags), len(flags))
    assert cdl_to_entries(cdl) == [Entry(0x8010, True, False)]


def test_data_only_yields_nothing(tmp_path):
    flags = [DATA | SUB | JUMP, DATA, 0, CODE]
    cdl = read_cdl(write_cdl(tmp_path, flags), 4)
    assert cdl_to_entries(cdl) == []


def test_entries_sorted_and_use_bank_offsets(tmp_path):
    flags = [0] * 0x10000
    flags[0x8005] = CODE | JUMP | X8 | M8
    flags[0x0003] = CODE | SUB
    cdl = read_cdl(write_cdl(tmp_path, flags), len(flags))
    assert cdl_to_entries(cdl) == [
        Entry(0x8003, False, False),
        Entry(0x018005, True, True),
    ]


def test_merge_adds_then_nothing(tmp_path):
    p = tmp_path / "hints.yaml"
    p.write_text("jump_tables: []\nreturns: {}\nentries: []\n")
    entries = [Entry(0x8010, True, False), Entry(0x018005, True, True)]
    assert merge_into_hints(str(p), entries) == 2
    assert merge_into_hints(str(p), entries) == 0
    assert load_hints(str(p)).entries == entries


def test_merge_preserves_existing(tmp_path):
    p = tmp_path / "hints.yaml"
    p.write_text(
        "jump_tables:\n- {at: 32768, table: 32784, count: 2, bank: 0}\n"
        "returns:\n  32800: [false, true]\n"
        "entries:\n- {addr: 0x9000, m8: false, x8: true}\n"
        "reject: ['$00:9100']\n"
    )
    new = [Entry(0x9000, True, True), Entry(0xA000, True, True)]
    assert merge_into_hints(str(p), new) == 1
    raw = yaml.safe_load(p.read_text())
    assert raw["reject"] == ["$00:9100"]
    assert raw["jump_tables"] == [{"at": "$00:8000", "table": "$00:8010", "count": 2, "bank": "$00"}]
    assert raw["returns"] == {"$00:8020": [False, True]}
    h = load_hints(str(p))
    assert h.entries[0] == Entry(0x9000, False, True)
    assert h.entries[1] == Entry(0xA000, True, True)


def test_merge_treats_mirrors_as_same(tmp_path):
    p = tmp_path / "hints.yaml"
    p.write_text("entries:\n- {addr: 0x808000, m8: true, x8: true}\n")
    assert merge_into_hints(str(p), [Entry(0x8000, True, True)]) == 0


def test_load_hints_accepts_string_addresses(tmp_path):
    p = tmp_path / "hints.yaml"
    p.write_text(
        'entries:\n- {addr: "$01:8005", m8: true, x8: false}\n'
        "- {addr: 0x8000, m8: false, x8: false}\n"
    )
    assert load_hints(str(p)).entries == [
        Entry(0x018005, True, False),
        Entry(0x8000, False, False),
    ]


def test_merge_round_trip_writes_dollar_strings(tmp_path):
    p = tmp_path / "hints.yaml"
    p.write_text(
        'jump_tables:\n- {at: "$80:83E8", table: "$80:8400", count: 2, bank: "$80"}\n'
        'returns:\n  "$80:9000": [false, true]\n'
    )
    before = load_hints(str(p))
    assert merge_into_hints(str(p), [Entry(0x018005, True, True)]) == 1
    after = load_hints(str(p))
    assert after.jump_tables == before.jump_tables
    assert after.returns == before.returns
    raw = yaml.safe_load(p.read_text())
    assert raw["jump_tables"][0] == {"at": "$80:83E8", "table": "$80:8400", "count": 2, "bank": "$80"}
    assert raw["returns"] == {"$80:9000": [False, True]}
    assert raw["entries"][0]["addr"] == "$01:8005"


def test_merge_rewrites_integer_addresses_as_strings(tmp_path):
    p = tmp_path / "hints.yaml"
    p.write_text(
        "jump_tables:\n- {at: 32768, table: 32784, count: 2, bank: 0}\n"
        "returns:\n  32800: [false, true]\n"
    )
    before = load_hints(str(p))
    merge_into_hints(str(p), [Entry(0xA000, True, True)])
    after = load_hints(str(p))
    assert after.jump_tables == before.jump_tables
    assert after.returns == before.returns
    raw = yaml.safe_load(p.read_text())
    assert raw["jump_tables"][0]["at"] == "$00:8000"
    assert list(raw["returns"]) == ["$00:8020"]


def test_merge_skips_entries_in_generated_file(tmp_path):
    p = tmp_path / "hints.yaml"
    p.write_text("entries: []\n")
    (tmp_path / "hints_generated.yaml").write_text("entries:\n- {addr: 0x9000, m8: true, x8: true}\n")
    assert merge_into_hints(str(p), [Entry(0x9000, True, True), Entry(0xA000, True, True)]) == 1
