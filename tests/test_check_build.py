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
    assert check(no_emit=True) == 0


def test_check_build_prints_raw_counts(real_check, capsys):
    assert check(result=real_check.build) == 0
    out = capsys.readouterr().out
    assert "raw data refs:" in out and "raw jumps:" in out and "raw table words:" in out and "tables skipped:" in out
    assert out.index("raw table words:") < out.index("MATCH")
    assert "spc code bytes: 2518" in out and "spc raw branches: 0" in out


def test_check_build_extracts_missing_assets(tmp_path):
    import shutil

    from tools.check_build import ROOT

    shutil.copytree(f"{ROOT}/config", tmp_path / "config")
    shutil.copytree(f"{ROOT}/symbols", tmp_path / "symbols")
    assert check(root=str(tmp_path)) == 0
    assert any((tmp_path / "assets").iterdir())
