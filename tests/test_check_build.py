from tools.check_build import check, compare


def test_compare_match():
    assert compare(b"abc", b"abc") is None


def test_compare_diff_reports_first_and_count():
    original = bytearray(0x10000)
    built = bytearray(original)
    built[0x10] = 1
    built[0x8005] = 1
    msg = compare(bytes(built), bytes(original))
    assert msg == "DIFF first=$00:8010 count=2"


def test_compare_size_mismatch():
    msg = compare(b"abcd", b"abc")
    assert msg.startswith("DIFF")
    assert "size" in msg


def test_check_build_on_real_rom(real_check):
    assert real_check.build.message is None
    assert real_check.build.sha1 == "c65216760ba99178100a10d98457cf11496c2097"


def test_check_build_prints_raw_counts(real_check, capsys):
    assert check(result=real_check.build) == 0
    out = capsys.readouterr().out
    assert "raw data refs:" in out and "raw jumps:" in out and "raw table words:" in out and "tables skipped:" in out
    assert out.index("raw table words:") < out.index("MATCH")
    assert out.index("data table words:") < out.index("long data table words:") < out.index("data pointer immediates:")
    assert "spc code bytes: 2518" in out and "spc raw branches: 0" in out
    assert "spc upload entries typed: 60, numeric: 13" in out and "spc headers typed: 139" in out
    assert f"yield-dependent refs: {real_check.emitted.yield_dependent_refs}" in out
    assert "yield-dependent refs by bank: $06 765" in out
    assert "yield-dependent refs verified: 765\n" in out and "yield-dependent refs unverified: 0\n" in out
    assert "contradicted" not in out
    assert "db trace sites with several data banks: $00:B58F ($95 $98 $99)\n" in out
    assert real_check.emitted.raw_data_refs == 0 and real_check.emitted.unplaced == 0
    for line in (
        "raw data refs: 0",
        "raw table words: 0",
        "raw jumps: 0",
        "raw indirect: 0",
        "tables skipped: 0",
        "data table words: 1523",
        "long data table words: 4666",
        "offset words: 3566",
        "data pointer immediates: 546",
    ):
        assert f"\n{line}\n" in out, line


def test_check_build_extracts_missing_assets(tmp_path, monkeypatch):
    from tests.helpers import make_rom
    from tools.check_build import build

    monkeypatch.setattr("tools.rom.verify_rom", lambda data: None)
    (tmp_path / "config").mkdir()
    (tmp_path / "symbols").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text("{}\n")
    (tmp_path / "config" / "assets.yaml").write_text('- {name: blob, start: "$01:8010", length: 16, kind: data}\n')
    rom = make_rom({0x8000: b"\xEA\x60", 0xFFFC: b"\x00\x80", 0x018010: bytes(range(1, 17))})
    result = build(rom=rom, root=str(tmp_path))
    assert result.message is None
    assert (tmp_path / "assets" / "blob.bin").read_bytes() == bytes(range(1, 17))
    assert 'incbin "../assets/blob.bin"' in (tmp_path / "asm" / "bank_01.asm").read_text()


def test_check_build_no_emit_reassembles_existing_asm(tmp_path, monkeypatch):
    from tests.helpers import make_rom
    from tools.check_build import build

    monkeypatch.setattr("tools.rom.verify_rom", lambda data: None)
    (tmp_path / "config").mkdir()
    (tmp_path / "symbols").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text("{}\n")
    rom = make_rom({0x8000: b"\xEA\x60", 0xFFFC: b"\x00\x80"})
    assert build(rom=rom, root=str(tmp_path)).message is None
    again = build(no_emit=True, rom=rom, root=str(tmp_path))
    assert again.message is None and again.emitted is None


def test_check_build_prints_contradicted_refs_and_split_sites(tmp_path, monkeypatch, capsys):
    import hashlib

    from tests.helpers import make_rom
    from tools.check_build import build
    from tools.import_db_trace import DbTrace, TraceSite, write_db_trace

    chunks = {
        0x8000: b"\xA9\x80\x48\xAB\x20\x40\x80\xAD\x00\xA0\x20\x20\x80\x20\x40\x80\xAD\x00\xA0\x60",
        0x8020: b"\xA9\x92\x48\xAB\x20\x40\x80\xA9\x80\x48\xAB\x60",
        0x8040: b"\x9A\x60",
        0xA000: b"\x11\x22",
        0xFFFC: b"\x00\x80",
    }
    rom = make_rom(chunks)
    monkeypatch.setattr("tools.rom.verify_rom", lambda data: None)
    (tmp_path / "config").mkdir()
    (tmp_path / "symbols").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text("{}\n")
    (tmp_path / "config" / "assets.yaml").write_text("[]\n")
    sites = {("resume", 0x8007): TraceSite({0x81}, 1, set()), ("resume", 0x8027): TraceSite({0x80, 0x92}, 2, set())}
    write_db_trace(str(tmp_path / "config" / "db_trace.yaml"), DbTrace(hashlib.sha1(rom).hexdigest(), sites))
    result = build(rom=rom, root=str(tmp_path))
    assert check(result=result) == 0
    out = capsys.readouterr().out
    assert "yield-dependent refs: 2\n" in out
    assert "yield-dependent refs verified: 0\n" in out
    assert "yield-dependent refs unverified: 1\n" in out
    assert "yield-dependent refs contradicted: 1\n" in out
    assert "db trace sites with several data banks: $00:8027 ($80 $92)\n" in out


def test_check_build_prints_spc_pointer_words(real_check, capsys):
    assert check(result=real_check.build) == 0
    out = capsys.readouterr().out
    assert out.index("spc code bytes:") < out.index("spc pointer words: 2997\n")


def test_check_build_prints_operand_counts(real_check, capsys):
    assert check(result=real_check.build) == 0
    out = capsys.readouterr().out
    assert "\nram operands named: 6044\n" in out
    assert "\nhardware operands named: 370\n" in out


def test_check_build_prints_yield_dependent_operand_counts(real_check, capsys):
    assert check(result=real_check.build) == 0
    out = capsys.readouterr().out
    assert "\nram operands yield-dependent: 4847\n" in out
    assert "\nhardware operands yield-dependent: 194\n" in out
    assert out.index("hardware operands named:") < out.index("ram operands yield-dependent:") < out.index("hardware operands yield-dependent:")


def test_check_build_prints_struct_operand_count(real_check, capsys):
    assert check(result=real_check.build) == 0
    out = capsys.readouterr().out
    assert "\nstruct operands named: 11357\n" in out
    assert out.index("hardware operands yield-dependent:") < out.index("struct operands named:")


def test_check_build_splits_files_by_the_layout_config(tmp_path, monkeypatch):
    from tests.helpers import make_rom
    from tools.check_build import build

    monkeypatch.setattr("tools.rom.verify_rom", lambda data: None)
    (tmp_path / "config").mkdir()
    (tmp_path / "symbols").mkdir()
    (tmp_path / "symbols" / "rom.txt").write_text("reset = $00:8000\nreset_end = $00:8001\n")
    (tmp_path / "config" / "hints.yaml").write_text("{}\n")
    (tmp_path / "config" / "layout.yaml").write_text("files:\n  - {path: boot/reset.asm, start: reset, end: reset_end}\n")
    rom = make_rom({0x8000: b"\xEA\x60", 0xFFFC: b"\x00\x80"})
    assert build(rom=rom, root=str(tmp_path)).message is None
    assert (tmp_path / "asm" / "boot" / "reset.asm").read_text() == "reset:\nnop\n"
    assert 'incsrc "boot/reset.asm"' in (tmp_path / "asm" / "bank_00.asm").read_text()


def test_check_build_prints_index_struct_operand_count(real_check, capsys):
    assert check(result=real_check.build) == 0
    out = capsys.readouterr().out
    assert "\nindex struct operands named: 2049\n" in out
    assert "\nindex struct operands yield-dependent: 1918\n" in out
    assert out.index("\nstruct operands named:") < out.index("\nindex struct operands named:")
