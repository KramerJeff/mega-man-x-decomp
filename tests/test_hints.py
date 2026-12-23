import pytest

import tools.hints as hints_module
import tools.rom as rom_module
import tools.suggest as suggest_module
import tools.trace as trace_module
from tests.helpers import make_rom
from tools.hints import CodeTable, JumpTable, load_hints
from tools.trace import Entry, Hints, Stop, trace


def test_trace_reexports_hint_types():
    for name in ("JumpTable", "CodePointer", "CodeTable", "Hints", "Entry", "parse_addr", "load_hints"):
        assert getattr(trace_module, name) is getattr(hints_module, name)


def test_trace_and_suggest_use_rom_helper():
    assert not hasattr(trace_module, "_pc_or_none")
    assert suggest_module.pc_or_none is rom_module.pc_or_none



def write(tmp_path, text):
    path = tmp_path / "hints.yaml"
    path.write_text(text, encoding="utf-8")
    return str(path)


def test_unknown_top_level_key_rejected(tmp_path):
    with pytest.raises(ValueError, match="jumptables"):
        load_hints(write(tmp_path, "jumptables: []\n"))


@pytest.mark.parametrize(
    "text,message",
    [
        ("jump_tables:\n- {at: 1, table: 2, count: 2}\n", r"jump_tables\[0\]: missing bank"),
        ("entries:\n- {addr: 0x8000, m8: true}\n", r"entries\[0\]: missing x8"),
        ("code_pointers:\n- {bank: 0, m8: true, x8: true}\n", r"code_pointers\[0\]: missing at"),
        ("code_tables:\n- {table: 1, count: 1, bank: 0, m8: true}\n", r"code_tables\[0\]: missing x8"),
    ],
)
def test_missing_key_message(tmp_path, text, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, text))


@pytest.mark.parametrize("count", ["0", "-1", "true", "'x'", "1.5"])
def test_count_must_be_positive_integer(tmp_path, count):
    text = f"jump_tables:\n- {{at: 0x8000, table: 0x8010, count: {count}, bank: 0}}\n"
    with pytest.raises(ValueError, match="count"):
        load_hints(write(tmp_path, text))
    text = f"code_tables:\n- {{table: 0x8010, count: {count}, bank: 0, m8: true, x8: true}}\n"
    with pytest.raises(ValueError, match="count"):
        load_hints(write(tmp_path, text))


@pytest.mark.parametrize("stride", ["0", "-2", "false", "'x'"])
def test_stride_must_be_positive_integer(tmp_path, stride):
    text = f"code_tables:\n- {{table: 0x8010, count: 2, bank: 0, m8: true, x8: true, stride: {stride}}}\n"
    with pytest.raises(ValueError, match="stride"):
        load_hints(write(tmp_path, text))


def test_returns_accepts_list_and_mapping(tmp_path):
    h = load_hints(write(tmp_path, "returns:\n  0x8010: [true, false]\n  0x8020: {m8: false, x8: true}\n"))
    assert h.returns == {0x8010: (True, False), 0x8020: (False, True)}


@pytest.mark.parametrize("value", ["[true]", "{m8: true}", "5", "[true, false, true]"])
def test_returns_rejects_malformed(tmp_path, value):
    with pytest.raises(ValueError, match="returns"):
        load_hints(write(tmp_path, f"returns:\n  0x8010: {value}\n"))


def test_long_code_table_defaults_to_stride_three():
    assert CodeTable(0x8100, 2, 0, True, True, long=True).stride == 3
    assert CodeTable(0x8100, 2, 0, True, True).stride == 2
    assert CodeTable(0x8100, 2, 0, True, True, stride=5, long=True).stride == 5


def test_out_of_rom_jump_table_is_bad_hint():
    rom = make_rom({0x8000: b"\x7C\x10\x80"}, size=0x10000)
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=100000, bank=0)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert Stop(0x8000, "bad_hint") in cm.stops
    assert all(s.reason != "non_rom_target" for s in cm.stops)


def test_out_of_rom_code_table_is_bad_hint():
    rom = make_rom({0x8000: b"\x60"}, size=0x10000)
    hints = Hints(code_tables=[CodeTable(0x8100, 100000, 0, True, True)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert Stop(0x8100, "bad_hint") in cm.stops


def test_zero_count_code_table_is_bad_hint():
    rom = make_rom({0x8000: b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints(code_tables=[CodeTable(0x8100, 0, 0, True, True)]))
    assert Stop(0x8100, "bad_hint") in cm.stops


@pytest.mark.parametrize(
    "text,message",
    [
        ("jump_tables:\n- {at: 1, table: 2, count: 2, bank: 0, strid: 3}\n", r"jump_tables\[0\].*strid"),
        ("entries:\n- {addr: 0x8000, m8: true, x8: true, extra: 1}\n", r"entries\[0\].*extra"),
        ("code_pointers:\n- {at: 1, bank: 0, m8: true, x8: true, nope: 1}\n", r"code_pointers\[0\].*nope"),
        ("code_tables:\n- {table: 1, count: 1, bank: 0, m8: true, x8: true, strid: 3}\n", r"code_tables\[0\].*strid"),
        ("returns:\n- 5\n", "returns.*mapping"),
        ("reject: 5\n", "reject.*list"),
        ("reject:\n- zzzz\n", r"reject\[0\].*zzzz"),
        ("entries:\n- {addr: 'zz', m8: true, x8: true}\n", r"entries\[0\].*addr.*zz"),
        ("returns:\n  zz: [true, true]\n", r"returns.*zz"),
        ("inline_args:\n  zz: 2\n", r"inline_args.*zz"),
        ("- 1\n", "mapping"),
        ("entries:\n- {addr: 0x8000, m8: 1, x8: true}\n", r"entries\[0\].*m8.*boolean"),
        ("code_pointers:\n- {at: 1, bank: 0, m8: true, x8: 'no'}\n", r"code_pointers\[0\].*x8.*boolean"),
        ("returns:\n  0x8010: [1, true]\n", r"returns \$00:8010.*boolean"),
        ("returns:\n  0x8010: {m8: true, x8: 2}\n", r"returns \$00:8010.*boolean"),
    ],
)
def test_loader_gives_clear_errors(tmp_path, text, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, text))


def test_malformed_jump_table_hint_is_not_used():
    rom = make_rom({0x8000: b"\x7C\x10\x80"}, size=0x10000)
    hints = Hints(jump_tables=[JumpTable(at=0x8000, table=0x8010, count=100000, bank=0)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    assert ("jump_table", "$00:8000") in cm.unused_hints


def test_returns_and_inline_args_keys_are_canonicalised():
    chunks = {0x8000: b"\x20\x10\x80\x34\x12\xA9\x01\x00\x60", 0x8010: b"\x60"}
    hints = Hints(returns={0x808010: (False, True)}, inline_args={0x808010: 2})
    cm = trace(make_rom(chunks), [Entry(0x8000, True, True)], hints)
    assert cm.instrs[0x8005].size == 3
    assert cm.unused_hints == []


def write_project(tmp_path, main, generated=None):
    (tmp_path / "config").mkdir(exist_ok=True)
    (tmp_path / "config" / "hints.yaml").write_text(main, encoding="utf-8")
    if generated is not None:
        (tmp_path / "config" / "hints_generated.yaml").write_text(generated, encoding="utf-8")


def test_merge_two_files(tmp_path):
    write_project(
        tmp_path,
        'jump_tables:\n- {at: "$00:8000", table: "$00:8010", count: 2, bank: "$00"}\n',
        'jump_tables:\n- {at: "$00:9000", table: "$00:9010", count: 2, bank: "$00"}\n',
    )
    assert len(hints_module.load_project_hints(str(tmp_path)).jump_tables) == 2


def test_missing_generated_file_is_fine(tmp_path):
    write_project(tmp_path, 'jump_tables:\n- {at: "$00:8000", table: "$00:8010", count: 2, bank: "$00"}\n')
    assert len(hints_module.load_project_hints(str(tmp_path)).jump_tables) == 1


def test_same_address_in_both_files_errors(tmp_path):
    line = 'jump_tables:\n- {at: "$00:8010", table: "$00:8020", count: 2, bank: "$00"}\n'
    write_project(tmp_path, line, line)
    with pytest.raises(ValueError, match=r"\$00:8010.*hints\.yaml.*hints_generated\.yaml"):
        hints_module.load_project_hints(str(tmp_path))


def test_trace_project_reads_generated_file(tmp_path):
    import tools.trace as tr

    write_project(
        tmp_path,
        "",
        "entries:\n- {addr: 0x9000, m8: true, x8: true}\n",
    )
    rom = make_rom({0xFFFC: b"\x00\x80", 0x8000: b"\x60", 0x9000: b"\x60"})
    assert 0x9000 in tr.trace_project(rom, str(tmp_path)).labels


def test_data_banks_hint_loads(tmp_path):
    hints = load_hints(write(tmp_path, 'data_banks:\n  "$01:8005": "$86"\n'))
    assert hints.data_banks == {0x018005: 0x86}


@pytest.mark.parametrize("text", ['data_banks:\n  "$01:8005": "$186"\n', 'data_banks:\n  zz: "$86"\n', 'data_banks:\n  "$01:8005": true\n', "data_banks: 5\n"])
def test_data_banks_hint_rejects_bad_values(tmp_path, text):
    with pytest.raises(ValueError):
        load_hints(write(tmp_path, text))


def test_data_banks_duplicate_across_files_errors(tmp_path):
    line = 'data_banks:\n  "$00:8010": "$05"\n'
    write_project(tmp_path, line, line)
    with pytest.raises(ValueError, match=r"\$00:8010.*hints\.yaml.*hints_generated\.yaml"):
        hints_module.load_project_hints(str(tmp_path))


@pytest.mark.parametrize(
    "text,section",
    [
        ("returns:\n  $00:8010: [true, true]\n  $00:8010: [false, true]\n", "returns"),
        ("inline_args:\n  $00:8010: 1\n  $00:8010: 2\n", "inline_args"),
        ("data_banks:\n  $00:8010: 1\n  $00:8010: 2\n", "data_banks"),
        ("returns:\n  $00:8010: [true, true]\n  $80:8010: [false, true]\n", "returns"),
        (
            "jump_tables:\n- {at: $00:8010, table: $00:9000, count: 1, bank: 0}\n"
            "- {at: $00:8010, table: $00:9100, count: 1, bank: 0}\n",
            "jump_tables",
        ),
        ("entries:\n- {addr: $00:8010, m8: true, x8: true}\n- {addr: $80:8010, m8: true, x8: true}\n", "entries"),
        (
            "code_pointers:\n- {at: $00:8010, bank: 0, m8: true, x8: true}\n"
            "- {at: $00:8010, bank: 0, m8: true, x8: true}\n",
            "code_pointers",
        ),
        (
            "code_tables:\n- {table: $00:8010, count: 1, bank: 0, m8: true, x8: true}\n"
            "- {table: $00:8010, count: 2, bank: 0, m8: true, x8: true}\n",
            "code_tables",
        ),
        ("reject:\n- $00:8010\n- $00:8010\n", "reject"),
    ],
)
def test_duplicate_key_in_one_file_errors(tmp_path, text, section):
    with pytest.raises(ValueError, match=rf"{section}.*\$00:8010"):
        load_hints(write(tmp_path, text))


@pytest.mark.parametrize(
    "text,section",
    [
        ("returns:\n  $00:8010: [true, true]\nreturns:\n  $00:8020: [true, true]\n", "returns"),
        ("reject:\n- $00:8010\nreject:\n- $00:8020\n", "reject"),
    ],
)
def test_duplicate_section_errors(tmp_path, text, section):
    with pytest.raises(ValueError, match=rf"{section}.*twice"):
        load_hints(write(tmp_path, text))


HALVES = "code_pointer_halves:\n- {hi: $00:8000, lo: $00:8003, bank: $00, m8: true, x8: true}\n"


def test_load_hints_reads_code_pointer_halves(tmp_path):
    h = load_hints(write(tmp_path, HALVES))
    assert h.code_pointer_halves == [hints_module.CodePointerHalves(0x8000, 0x8003, 0, True, True)]


@pytest.mark.parametrize(
    "text,message",
    [
        ("code_pointer_halves:\n- {hi: 1, bank: 0, m8: true, x8: true}\n", r"code_pointer_halves\[0\]: missing lo"),
        ("code_pointer_halves:\n- {hi: 1, lo: 2, bank: 0, m8: true, x8: true, nope: 1}\n", r"code_pointer_halves\[0\].*nope"),
        ("code_pointer_halves:\n- {hi: 1, lo: 2, bank: 0, m8: 1, x8: true}\n", r"code_pointer_halves\[0\].*m8.*boolean"),
        ("code_pointer_halves:\n- {hi: 'zz', lo: 2, bank: 0, m8: true, x8: true}\n", r"code_pointer_halves\[0\].*zz.*hi"),
    ],
)
def test_code_pointer_halves_errors(tmp_path, text, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, text))


@pytest.mark.parametrize(
    "text",
    [
        HALVES + "- {hi: $00:8000, lo: $00:8010, bank: 0, m8: true, x8: true}\n",
        HALVES + "- {hi: $00:8010, lo: $00:8003, bank: 0, m8: true, x8: true}\n",
        HALVES + "- {hi: $00:8010, lo: $00:8010, bank: 0, m8: true, x8: true}\n",
        HALVES + "code_pointers:\n- {at: $00:8003, bank: 0, m8: true, x8: true}\n",
        "code_pointers:\n- {at: $00:8000, bank: 0, m8: true, x8: true}\n" + HALVES,
    ],
)
def test_code_pointer_halves_duplicate_sites_error(tmp_path, text):
    with pytest.raises(ValueError, match=r"\$00:80"):
        load_hints(write(tmp_path, text))


def test_code_pointer_halves_clash_between_files(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(HALVES)
    (tmp_path / "config" / "hints_generated.yaml").write_text(HALVES)
    with pytest.raises(ValueError, match=r"code_pointer_halves \$00:8000.*hints\.yaml.*hints_generated\.yaml"):
        hints_module.load_project_hints(str(tmp_path))


DATA_TABLE = "data_tables:\n- {table: $04:B8B9, count: 96, bank: $04}\n"


def test_load_hints_reads_data_tables(tmp_path):
    h = load_hints(write(tmp_path, DATA_TABLE))
    assert h.data_tables == [hints_module.DataTable(0x04B8B9, 96, 4)]


@pytest.mark.parametrize(
    "text,message",
    [
        ("data_tables:\n- {table: 1, bank: 0}\n", r"data_tables\[0\]: missing count"),
        ("data_tables:\n- {table: 1, count: 1, bank: 0, stride: 2}\n", r"data_tables\[0\].*stride"),
        ("data_tables:\n- {table: 1, count: 0, bank: 0}\n", r"data_tables\[0\].*count.*positive"),
        ("data_tables:\n- {table: 'zz', count: 1, bank: 0}\n", r"data_tables\[0\].*zz.*table"),
    ],
)
def test_data_tables_errors(tmp_path, text, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, text))


def test_data_tables_duplicate_table_errors(tmp_path):
    with pytest.raises(ValueError, match=r"data_tables \$04:B8B9"):
        load_hints(write(tmp_path, DATA_TABLE + "- {table: $04:B8B9, count: 2, bank: $04}\n"))


def test_data_tables_clash_between_files(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(DATA_TABLE)
    (tmp_path / "config" / "hints_generated.yaml").write_text(DATA_TABLE)
    with pytest.raises(ValueError, match=r"data_tables \$04:B8B9.*hints\.yaml.*hints_generated\.yaml"):
        hints_module.load_project_hints(str(tmp_path))


LONG_TABLE = "long_data_tables:\n- {table: $06:8D24, count: 37}\n"


def test_long_data_tables_parse_and_reject_unknown_fields(tmp_path):
    assert load_hints(write(tmp_path, LONG_TABLE)).long_data_tables == [hints_module.LongDataTable(0x068D24, 37)]
    with pytest.raises(ValueError, match=r"long_data_tables\[0\].*bank"):
        load_hints(write(tmp_path, "long_data_tables:\n- {table: $06:8D24, count: 37, bank: 6}\n"))


def test_long_data_tables_duplicate_and_bad_count_error(tmp_path):
    with pytest.raises(ValueError, match=r"long_data_tables \$06:8D24"):
        load_hints(write(tmp_path, LONG_TABLE + "- {table: $06:8D24, count: 2}\n"))
    with pytest.raises(ValueError, match=r"long_data_tables\[0\].*count.*positive"):
        load_hints(write(tmp_path, "long_data_tables:\n- {table: $06:8D24, count: 0}\n"))


def test_long_data_tables_clash_between_files(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(LONG_TABLE)
    (tmp_path / "config" / "hints_generated.yaml").write_text(LONG_TABLE)
    with pytest.raises(ValueError, match=r"long_data_tables \$06:8D24.*hints\.yaml.*hints_generated\.yaml"):
        hints_module.load_project_hints(str(tmp_path))


DATA_POINTER = "data_pointers:\n- {at: $05:8000, bank: $05}\n"
DATA_PAIR = "data_pointer_pairs:\n- {lo: $05:8010, bank_at: $05:8013, bank: $05}\n"


def test_load_hints_reads_data_pointers_and_pairs(tmp_path):
    h = load_hints(write(tmp_path, DATA_POINTER + DATA_PAIR))
    assert h.data_pointers == [hints_module.DataPointer(0x058000, 5)]
    assert h.data_pointer_pairs == [hints_module.DataPointerPair(0x058010, 0x058013, 5)]


@pytest.mark.parametrize(
    "text,message",
    [
        ("data_pointers:\n- {at: 1}\n", r"data_pointers\[0\]: missing bank"),
        ("data_pointers:\n- {at: 1, bank: 0, nope: 1}\n", r"data_pointers\[0\].*nope"),
        ("data_pointers:\n- {at: 'zz', bank: 0}\n", r"data_pointers\[0\].*zz.*at"),
        ("data_pointer_pairs:\n- {lo: 1}\n", r"data_pointer_pairs\[0\]: missing bank_at"),
        ("data_pointer_pairs:\n- {lo: 1, bank_at: 2, bank: 5, nope: 1}\n", r"data_pointer_pairs\[0\].*nope"),
        ("data_pointer_pairs:\n- {lo: 1, bank_at: 'zz', bank: 5}\n", r"data_pointer_pairs\[0\].*zz.*bank_at"),
    ],
)
def test_data_pointer_errors(tmp_path, text, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, text))


@pytest.mark.parametrize(
    "text",
    [
        DATA_POINTER + "- {at: $05:8000, bank: $05}\n",
        DATA_POINTER + "data_pointer_pairs:\n- {lo: $05:8000, bank_at: $05:8003, bank: $05}\n",
        DATA_PAIR + "- {lo: $05:8020, bank_at: $05:8013, bank: $05}\n",
        "data_pointer_pairs:\n- {lo: $05:8010, bank_at: $05:8010, bank: $05}\n",
        DATA_POINTER + "code_pointers:\n- {at: $05:8000, bank: 5, m8: true, x8: true}\n",
        DATA_PAIR + "code_pointer_halves:\n- {hi: $05:8013, lo: $05:8030, bank: 5, m8: true, x8: true}\n",
    ],
)
def test_data_pointer_duplicate_sites_error(tmp_path, text):
    with pytest.raises(ValueError, match=r"\$05:80"):
        load_hints(write(tmp_path, text))


@pytest.mark.parametrize("text,section", [(DATA_POINTER, "data_pointers"), (DATA_PAIR, "data_pointer_pairs")])
def test_data_pointer_clash_between_files(tmp_path, text, section):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(text)
    (tmp_path / "config" / "hints_generated.yaml").write_text(text)
    with pytest.raises(ValueError, match=rf"{section} \$05:80.*hints\.yaml.*hints_generated\.yaml"):
        hints_module.load_project_hints(str(tmp_path))


RECORDS = "record_pointers:\n- {start: $05:8060, stride: 3, offset: 1, bank: $05, count: 4}\n"
RECORDS_END = "record_pointers:\n- {start: $05:8060, stride: 4, offset: 0, bank: $05, end: $FFFF}\n"
RECORDS_END_BYTE = "record_pointers:\n- {start: $05:8060, stride: 3, offset: 1, bank: $05, end_byte: $00}\n"


def test_load_hints_reads_record_pointers(tmp_path):
    h = load_hints(write(tmp_path, RECORDS))
    assert h.record_pointers == [hints_module.RecordPointers(0x058060, 3, 1, 5, count=4)]


def test_load_hints_reads_record_pointer_terminators(tmp_path):
    assert load_hints(write(tmp_path, RECORDS_END)).record_pointers[0].end == 0xFFFF
    assert load_hints(write(tmp_path, RECORDS_END_BYTE)).record_pointers[0].end_byte == 0


@pytest.mark.parametrize(
    "item,message",
    [
        ("{start: $05:8060, stride: 3, offset: 1, bank: $05}", r"record_pointers\[0\].*exactly one of count, end, end_byte"),
        ("{start: $05:8060, stride: 3, offset: 1, bank: $05, count: 1, end: $FFFF}", r"record_pointers\[0\].*exactly one"),
        ("{start: $05:8060, stride: 3, offset: 1, bank: $05, end: $FFFF, end_byte: $00}", r"record_pointers\[0\].*exactly one"),
        ("{start: $05:8060, stride: 3, offset: 1, bank: $05, count: 0}", r"record_pointers\[0\].*count.*positive"),
        ("{start: $05:8060, stride: 0, offset: 0, bank: $05, count: 1}", r"record_pointers\[0\].*stride.*positive"),
        ("{start: $05:8060, stride: 3, offset: -1, bank: $05, count: 1}", r"record_pointers\[0\].*offset"),
        ("{start: $05:8060, stride: 3, offset: 2, bank: $05, count: 1}", r"record_pointers\[0\].*offset.*stride"),
        ("{start: $05:8060, stride: 3, offset: 1, bank: $05, end: $10000}", r"record_pointers\[0\].*end"),
        ("{start: $05:8060, stride: 3, offset: 1, bank: $05, end_byte: $100}", r"record_pointers\[0\].*end_byte"),
        ("{start: $05:8060, stride: 3, offset: 1, count: 1}", r"record_pointers\[0\]: missing bank"),
        ("{start: $05:8060, stride: 3, offset: 1, bank: $05, count: 1, step: 2}", r"record_pointers\[0\].*step"),
        ("{start: 'zz', stride: 3, offset: 1, bank: $05, count: 1}", r"record_pointers\[0\].*zz.*start"),
    ],
)
def test_record_pointers_errors(tmp_path, item, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, f"record_pointers:\n- {item}\n"))


def test_record_pointers_duplicate_start_errors(tmp_path):
    with pytest.raises(ValueError, match=r"record_pointers \$05:8060"):
        load_hints(write(tmp_path, RECORDS + RECORDS.split("\n", 1)[1]))


def test_record_pointers_clash_between_files(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(RECORDS)
    (tmp_path / "config" / "hints_generated.yaml").write_text(RECORDS)
    with pytest.raises(ValueError, match=r"record_pointers \$05:8060.*hints\.yaml.*hints_generated\.yaml"):
        hints_module.load_project_hints(str(tmp_path))


def test_record_pointer_sites_count_form():
    rom = make_rom({0x058060: bytes(range(1, 20))})
    rp = hints_module.RecordPointers(0x058060, 3, 1, 5, count=3)
    assert hints_module.record_pointer_sites(rom, rp) == [0x058061, 0x058064, 0x058067]


def test_record_pointer_sites_end_form_stops_before_terminator():
    rom = make_rom({0x058060: b"\x01\x00\xAA\xBB\x02\x00\xCC\xDD\xFF\xFF\xEE\xEE"})
    rp = hints_module.RecordPointers(0x058060, 4, 2, 5, end=0xFFFF)
    assert hints_module.record_pointer_sites(rom, rp) == [0x058062, 0x058066]


def test_record_pointer_sites_end_byte_form_stops_before_terminator():
    rom = make_rom({0x058060: b"\x07\x00\x80\x07\x00\x81\x00\x00\x00"})
    rp = hints_module.RecordPointers(0x058060, 3, 1, 5, end_byte=0)
    assert hints_module.record_pointer_sites(rom, rp) == [0x058061, 0x058064]


def test_record_pointer_sites_without_terminator_refused():
    rom = make_rom({0x058000: b"\x01" * 0x8000}, fill=0x01)
    rp = hints_module.RecordPointers(0x058022, 3, 1, 5, end_byte=0)
    with pytest.raises(ValueError, match=r"\$05:8022.*no terminator"):
        hints_module.record_pointer_sites(rom, rp)


def test_record_pointer_sites_count_past_bank_refused():
    rom = make_rom({0x058000: b"\x01" * 0x8000}, fill=0x01)
    rp = hints_module.RecordPointers(0x05FFF0, 3, 1, 5, count=10)
    with pytest.raises(ValueError, match=r"\$05:FFF0.*bank"):
        hints_module.record_pointer_sites(rom, rp)


def test_record_pointers_cover_1103_words_on_real_rom(real_check):
    rom = real_check.rom
    sites = set()
    for rp in real_check.hints.record_pointers:
        sites.update(rom_module.canonical(s) for s in hints_module.record_pointer_sites(rom, rp))
    assert len(sites) == 1103
    cycle = set()
    for i in range(30):
        pc = rom_module.snes_to_pc(0x058022 + 2 * i)
        at = 0x050000 | (rom[pc] | rom[pc + 1] << 8)
        at += 1
        while rom[rom_module.snes_to_pc(at)] != 0:
            cycle.add(at + 1)
            at += 3
    palette = set()
    for i in range(255):
        pc = rom_module.snes_to_pc(0x068133 + 2 * i)
        at = 0x060000 | (rom[pc] | rom[pc + 1] << 8)
        while rom[rom_module.snes_to_pc(at)] != 0:
            palette.add(at + 1)
            at += 4
    weapon = set()
    base = rom_module.snes_to_pc(0x06A260)
    firsts = [rom[base + 2 * i] | rom[base + 2 * i + 1] << 8 for i in range(13)]
    at = base + min(firsts)
    seconds = set()
    while at < rom_module.snes_to_pc(0x06A2EA):
        seconds.add(rom[at] | rom[at + 1] << 8)
        at += 2
    for offset in seconds:
        rec = 0x06A260 + offset
        while rom[rom_module.snes_to_pc(rec)] | rom[rom_module.snes_to_pc(rec) + 1] << 8 != 0xFFFF:
            weapon.add(rec)
            rec += 3
    known = cycle | palette | weapon
    assert known <= sites
    assert len(sites - known) == 553
    assert (len(cycle), len(palette), len(weapon)) == (104, 274, 172)


def test_record_pointer_sites_start_outside_rom_refused():
    rom = make_rom({0x8000: b"\x01"})
    rp = hints_module.RecordPointers(0x058022, 3, 1, 5, end_byte=0)
    with pytest.raises(ValueError, match=r"\$05:8022.*start outside the ROM"):
        hints_module.record_pointer_sites(rom, rp)


DATA_HALVES = "data_pointer_halves:\n- {hi: $05:8040, lo: $05:8044, bank: $06}\n"


def test_load_hints_reads_data_pointer_halves(tmp_path):
    h = load_hints(write(tmp_path, DATA_HALVES))
    assert h.data_pointer_halves == [hints_module.DataPointerHalves(0x058040, 0x058044, 6)]


@pytest.mark.parametrize(
    "text,message",
    [
        ("data_pointer_halves:\n- {hi: 1, bank: 0}\n", r"data_pointer_halves\[0\]: missing lo"),
        ("data_pointer_halves:\n- {hi: 1, lo: 2, bank: 0, m8: true}\n", r"data_pointer_halves\[0\].*m8"),
        ("data_pointer_halves:\n- {hi: 'zz', lo: 2, bank: 0}\n", r"data_pointer_halves\[0\].*zz.*hi"),
    ],
)
def test_data_pointer_halves_errors(tmp_path, text, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, text))


@pytest.mark.parametrize(
    "text",
    [
        DATA_HALVES + "- {hi: $05:8044, lo: $05:8050, bank: $06}\n",
        "data_pointer_halves:\n- {hi: $05:8040, lo: $05:8040, bank: $06}\n",
        DATA_HALVES + "data_pointers:\n- {at: $05:8040, bank: $05}\n",
        DATA_HALVES + "data_pointer_pairs:\n- {lo: $05:8000, bank_at: $05:8044, bank: $05}\n",
        DATA_HALVES + "code_pointers:\n- {at: $05:8044, bank: 5, m8: true, x8: true}\n",
        DATA_HALVES + "code_pointer_halves:\n- {hi: $05:8040, lo: $05:8030, bank: 5, m8: true, x8: true}\n",
    ],
)
def test_data_pointer_halves_duplicate_sites_error(tmp_path, text):
    with pytest.raises(ValueError, match=r"\$05:80"):
        load_hints(write(tmp_path, text))


def test_data_pointer_halves_clash_between_files(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(DATA_HALVES)
    (tmp_path / "config" / "hints_generated.yaml").write_text(DATA_HALVES)
    with pytest.raises(ValueError, match=r"data_pointer_halves \$05:8040.*hints\.yaml.*hints_generated\.yaml"):
        hints_module.load_project_hints(str(tmp_path))


def test_data_pointer_halves_merge(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(DATA_HALVES)
    (tmp_path / "config" / "hints_generated.yaml").write_text("data_pointer_halves:\n- {hi: $05:8050, lo: $05:8054, bank: $06}\n")
    merged = hints_module.load_project_hints(str(tmp_path))
    assert [h.hi for h in merged.data_pointer_halves] == [0x058040, 0x058050]


OFFSETS = "offset_tables:\n- {base: $06:A260, end: $06:A551, note: weapon_palette_offsets}\n"


def test_load_hints_reads_offset_tables(tmp_path):
    h = load_hints(write(tmp_path, OFFSETS))
    assert h.offset_tables == [hints_module.OffsetTable(0x06A260, 0x06A551, "weapon_palette_offsets")]


@pytest.mark.parametrize(
    "text,message",
    [
        ("offset_tables:\n- {base: $06:A260, end: $06:A551}\n", r"offset_tables\[0\]: missing note"),
        ("offset_tables:\n- {end: $06:A551, note: a}\n", r"offset_tables\[0\]: missing base"),
        ("offset_tables:\n- {base: $06:A260, end: $06:A551, note: a, m8: true}\n", r"offset_tables\[0\].*m8"),
        ("offset_tables:\n- {base: $06:A551, end: $06:A260, note: a}\n", r"offset_tables\[0\].*base.*before end"),
        ("offset_tables:\n- {base: $06:A260, end: $06:A260, note: a}\n", r"offset_tables\[0\].*base.*before end"),
        ("offset_tables:\n- {base: $06:A260, end: $07:A551, note: a}\n", r"offset_tables\[0\].*same bank"),
        ("offset_tables:\n- {base: $06:A260, end: $06:A551, note: Bad Name}\n", r"offset_tables\[0\].*note.*snake_case"),
        ("offset_tables:\n- {base: $06:A260, end: $06:A551, note: 5}\n", r"offset_tables\[0\].*note.*snake_case"),
        ("offset_tables:\n- {base: 'zz', end: $06:A551, note: a}\n", r"offset_tables\[0\].*zz.*base"),
    ],
)
def test_offset_tables_errors(tmp_path, text, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, text))


def test_offset_tables_overlap_error(tmp_path):
    text = OFFSETS + "- {base: $06:A551, end: $06:A600, note: other}\n"
    with pytest.raises(ValueError, match=r"offset_tables.*weapon_palette_offsets.*other.*overlap"):
        load_hints(write(tmp_path, text))


def test_offset_tables_adjacent_ranges_are_allowed(tmp_path):
    text = OFFSETS + "- {base: $06:A552, end: $06:A600, note: other}\n"
    assert len(load_hints(write(tmp_path, text)).offset_tables) == 2


def test_offset_tables_mirror_bank_overlap_error(tmp_path):
    text = OFFSETS + "- {base: $86:A300, end: $86:A400, note: other}\n"
    with pytest.raises(ValueError, match="overlap"):
        load_hints(write(tmp_path, text))


def test_offset_tables_merge(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(OFFSETS)
    (tmp_path / "config" / "hints_generated.yaml").write_text("offset_tables:\n- {base: $06:B000, end: $06:B010, note: other}\n")
    merged = hints_module.load_project_hints(str(tmp_path))
    assert [t.note for t in merged.offset_tables] == ["weapon_palette_offsets", "other"]


def test_offset_tables_overlap_between_files_errors(tmp_path):
    (tmp_path / "config").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text(OFFSETS)
    (tmp_path / "config" / "hints_generated.yaml").write_text("offset_tables:\n- {base: $06:A300, end: $06:A310, note: other}\n")
    with pytest.raises(ValueError, match="overlap"):
        hints_module.load_project_hints(str(tmp_path))


def test_half_load_set_is_defined_once():
    import tools.validate_hints as validate_module

    assert trace_module.HALF_LOADS is hints_module.HALF_LOADS
    assert validate_module.HALF_LOADS is hints_module.HALF_LOADS
    assert not hasattr(trace_module, "DATA_HALF_LOADS")


LONG_RECORDS = "record_pointers:\n- {start: $06:8000, stride: 5, offset: 2, long: true, count: 2}\n"


def test_long_record_pointers_parse(tmp_path):
    h = load_hints(write(tmp_path, LONG_RECORDS))
    assert h.record_pointers == [hints_module.RecordPointers(0x068000, 5, 2, None, count=2, long=True)]


@pytest.mark.parametrize(
    "item, message",
    [
        ("{start: $06:8000, stride: 5, offset: 2, bank: $06, long: true, count: 2}", r"long record_pointers take no bank"),
        ("{start: $06:8000, stride: 5, offset: 3, long: true, count: 2}", r"record_pointers\[0\].*offset.*stride"),
        ("{start: $06:8000, stride: 5, offset: 2, long: 1, count: 2}", r"record_pointers\[0\].*long.*boolean"),
    ],
)
def test_long_record_pointers_errors(tmp_path, item, message):
    with pytest.raises(ValueError, match=message):
        load_hints(write(tmp_path, f"record_pointers:\n- {item}\n"))


def test_long_record_pointer_sites_need_three_bytes_inside_the_bank():
    rom = make_rom({0x058000: b"\x01" * 0x8000}, fill=0x01)
    rp = hints_module.RecordPointers(0x05FFF8, 5, 2, None, count=1, long=True)
    assert hints_module.record_pointer_sites(rom, rp) == [0x05FFFA]
    with pytest.raises(ValueError, match=r"\$05:FFF8.*bank"):
        hints_module.record_pointer_sites(rom, hints_module.RecordPointers(0x05FFF8, 5, 2, None, count=2, long=True))
    with pytest.raises(ValueError, match=r"\$05:FFFE.*bank"):
        hints_module.record_pointer_sites(rom, hints_module.RecordPointers(0x05FFFE, 5, 0, None, count=1, long=True))


def test_long_record_pointers_expand_to_long_tables_marked_as_records():
    rom = make_rom({0x068000: bytes(range(1, 20))})
    rp = hints_module.RecordPointers(0x068000, 5, 2, None, count=2, long=True)
    assert hints_module.expand_long_record_pointers(rom, hints_module.Hints(record_pointers=[rp])) == [
        hints_module.LongDataTable(0x068002, 1, record=True),
        hints_module.LongDataTable(0x068007, 1, record=True),
    ]
    assert hints_module.expand_record_pointers(rom, hints_module.Hints(record_pointers=[rp])) == []


def test_direct_pages_hint_loads(tmp_path):
    from tools.hints import DirectPage

    hints = load_hints(write(tmp_path, 'direct_pages:\n- {at: "$00:D53A", struct: obj}\n- {at: "$00:8000", value: "$0BA8"}\n'))
    assert hints.direct_pages == [DirectPage(0xD53A, None, "obj"), DirectPage(0x8000, 0x0BA8, None)]


@pytest.mark.parametrize(
    "text",
    [
        'direct_pages:\n- {at: "$00:8000", value: 0, struct: obj}\n',
        'direct_pages:\n- {at: "$00:8000"}\n',
        'direct_pages:\n- {at: "$00:8000", value: "$10000"}\n',
        'direct_pages:\n- {at: "$00:8000", struct: 5}\n',
        'direct_pages:\n- {at: "$00:8000", value: 1}\n- {at: "$00:8000", value: 2}\n',
    ],
)
def test_direct_pages_hint_rejects_bad_entries(tmp_path, text):
    with pytest.raises(ValueError):
        load_hints(write(tmp_path, text))


STRUCTS = "structs:\n  obj:\n    base: null\n    fields:\n    - {name: OBJ_STATE, offset: 1, size: 1}\n"


def test_direct_pages_unknown_struct_is_an_error(tmp_path):
    write_project(tmp_path, 'direct_pages:\n- {at: "$00:8000", struct: shot}\n')
    (tmp_path / "config" / "structs.yaml").write_text(STRUCTS, encoding="utf-8")
    with pytest.raises(ValueError, match="shot"):
        hints_module.load_project_hints(str(tmp_path))


def test_direct_pages_known_struct_loads_with_project(tmp_path):
    write_project(tmp_path, 'direct_pages:\n- {at: "$00:8000", struct: obj}\n')
    (tmp_path / "config" / "structs.yaml").write_text(STRUCTS, encoding="utf-8")
    assert hints_module.load_project_hints(str(tmp_path)).direct_pages[0].struct == "obj"


def test_direct_pages_duplicate_across_files_errors(tmp_path):
    line = 'direct_pages:\n- {at: "$00:8000", value: 1}\n'
    write_project(tmp_path, line, line)
    with pytest.raises(ValueError, match="direct_pages"):
        hints_module.load_project_hints(str(tmp_path))


def test_index_registers_hint_loads(tmp_path):
    from tools.hints import IndexRegister

    hints = load_hints(write(tmp_path, 'index_registers:\n- {at: "$00:D53A", reg: x, struct: obj}\n- {at: "$00:D53A", reg: y, struct: player}\n'))
    assert hints.index_registers == [IndexRegister(0xD53A, "x", "obj"), IndexRegister(0xD53A, "y", "player")]


@pytest.mark.parametrize(
    "text",
    [
        'index_registers:\n- {at: "$00:8000", reg: a, struct: obj}\n',
        'index_registers:\n- {at: "$00:8000", struct: obj}\n',
        'index_registers:\n- {at: "$00:8000", reg: x}\n',
        'index_registers:\n- {at: "$00:8000", reg: x, struct: 5}\n',
        'index_registers:\n- {at: "$00:8000", reg: x, struct: obj}\n- {at: "$00:8000", reg: x, struct: player}\n',
    ],
)
def test_index_registers_hint_rejects_bad_entries(tmp_path, text):
    with pytest.raises(ValueError):
        load_hints(write(tmp_path, text))


def test_index_registers_unknown_struct_is_an_error(tmp_path):
    write_project(tmp_path, 'index_registers:\n- {at: "$00:8000", reg: x, struct: shot}\n')
    (tmp_path / "config" / "structs.yaml").write_text(STRUCTS, encoding="utf-8")
    with pytest.raises(ValueError, match="shot"):
        hints_module.load_project_hints(str(tmp_path))


def test_index_registers_known_struct_loads_with_project(tmp_path):
    write_project(tmp_path, 'index_registers:\n- {at: "$00:8000", reg: y, struct: obj}\n')
    (tmp_path / "config" / "structs.yaml").write_text(STRUCTS, encoding="utf-8")
    assert hints_module.load_project_hints(str(tmp_path)).index_registers[0].reg == "y"


def test_index_registers_duplicate_across_files_errors(tmp_path):
    line = 'index_registers:\n- {at: "$00:8000", reg: x, struct: obj}\n'
    write_project(tmp_path, line, line)
    with pytest.raises(ValueError, match="index_registers"):
        hints_module.load_project_hints(str(tmp_path))


def test_index_registers_clash_names_the_register(tmp_path):
    line = 'index_registers:\n- {at: "$00:8000", reg: y, struct: obj}\n'
    write_project(tmp_path, line, line)
    with pytest.raises(ValueError, match=r"index_registers \$00:8000 y"):
        hints_module.load_project_hints(str(tmp_path))


def test_index_registers_x_and_y_across_files_merge(tmp_path):
    write_project(
        tmp_path,
        'index_registers:\n- {at: "$00:8000", reg: x, struct: obj}\n',
        'index_registers:\n- {at: "$00:8000", reg: y, struct: obj}\n',
    )
    (tmp_path / "config" / "structs.yaml").write_text(STRUCTS, encoding="utf-8")
    assert len(hints_module.load_project_hints(str(tmp_path)).index_registers) == 2


def test_indexed_bases_hint_loads(tmp_path):
    from tools.hints import IndexedBase

    hints = load_hints(write(tmp_path, 'indexed_bases:\n- {at: "$01:94E0", symbol: wram_weapon_energy}\n- {at: "$00:C947", symbol: sram_probe}\n'))
    assert hints.indexed_bases == [IndexedBase(0x0194E0, "wram_weapon_energy"), IndexedBase(0xC947, "sram_probe")]


@pytest.mark.parametrize(
    "text",
    [
        'indexed_bases:\n- {at: "$00:8000"}\n',
        'indexed_bases:\n- {symbol: wram_a}\n',
        'indexed_bases:\n- {at: "$00:8000", symbol: 5}\n',
        'indexed_bases:\n- {at: "$00:8000", symbol: Wram-A}\n',
        'indexed_bases:\n- {at: "$00:8000", symbol: wram_a, extra: 1}\n',
        'indexed_bases:\n- {at: "$00:8000", symbol: wram_a}\n- {at: "$00:8000", symbol: wram_b}\n',
    ],
)
def test_indexed_bases_hint_rejects_bad_entries(tmp_path, text):
    with pytest.raises(ValueError):
        load_hints(write(tmp_path, text))


def test_indexed_bases_duplicate_across_files_errors(tmp_path):
    line = 'indexed_bases:\n- {at: "$00:8000", symbol: wram_a}\n'
    write_project(tmp_path, line, line)
    with pytest.raises(ValueError, match="indexed_bases"):
        hints_module.load_project_hints(str(tmp_path))


def test_indexed_bases_across_files_merge(tmp_path):
    write_project(
        tmp_path,
        'indexed_bases:\n- {at: "$00:8000", symbol: wram_a}\n',
        'indexed_bases:\n- {at: "$00:8010", symbol: wram_b}\n',
    )
    assert [b.symbol for b in hints_module.load_project_hints(str(tmp_path)).indexed_bases] == ["wram_a", "wram_b"]


VARIANT_STRUCTS = STRUCTS + "  enemy_05:\n    extends: obj\n    fields: []\n"


def test_hints_accept_a_variant_name(tmp_path):
    write_project(
        tmp_path,
        'direct_pages:\n- {at: "$00:8000", struct: enemy_05}\nindex_registers:\n- {at: "$00:8000", reg: x, struct: enemy_05}\n',
    )
    (tmp_path / "config" / "structs.yaml").write_text(VARIANT_STRUCTS, encoding="utf-8")
    hints = hints_module.load_project_hints(str(tmp_path))
    assert hints.direct_pages[0].struct == "enemy_05"
    assert hints.index_registers[0].struct == "enemy_05"


def test_hints_reject_an_unknown_variant_name(tmp_path):
    write_project(tmp_path, 'direct_pages:\n- {at: "$00:8000", struct: enemy_06}\n')
    (tmp_path / "config" / "structs.yaml").write_text(VARIANT_STRUCTS, encoding="utf-8")
    with pytest.raises(ValueError, match="enemy_06"):
        hints_module.load_project_hints(str(tmp_path))


def test_load_hints_reads_not_routines_and_a_pair_bank(tmp_path):
    h = load_hints(write(tmp_path, "not_routines: [$01:9F8A]\ndata_pointer_pairs:\n- {lo: $05:8010, bank_at: $05:8013, bank: $05}\n"))
    assert h.not_routines == [0x019F8A]
    assert h.data_pointer_pairs == [hints_module.DataPointerPair(0x058010, 0x058013, 5)]
