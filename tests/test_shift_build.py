from tests.helpers import make_rom
from tools.rom import snes_to_pc
from tools.shift_build import ShiftResult, shift_build

AT = 0x018004


def _chunks(extra=None):
    chunks = {
        0x8000: b"\x22\x00\x80\x01\x60",
        0xFFFC: b"\x00\x80",
        0x018000: b"\x80\x02",
        0x018004: b"\xA9\x12",
        0x018006: b"\x20\x20\x80",
        0x018009: b"\x7C\x40\x80",
        0x018020: b"\x60",
        0x018030: b"\x60",
        0x018040: b"\x20\x80\x30\x80",
    }
    chunks.update(extra or {})
    return chunks


def _root(tmp_path):
    config = tmp_path / "root" / "config"
    config.mkdir(parents=True)
    (config / "hints.yaml").write_text(
        'jump_tables:\n  - {at: "$01:8009", table: "$01:8040", count: 2, bank: "$01"}\n'
    )
    return str(tmp_path / "root")


def _run(tmp_path, chunks=None, at=AT):
    rom = make_rom(chunks or _chunks())
    out = tmp_path / "out.sfc"
    result = shift_build(rom, _root(tmp_path), at, str(out))
    return rom, result, out


def test_shift_moves_following_code_by_one(tmp_path):
    rom, result, out = _run(tmp_path)
    assert result.ok, result.reason
    built = out.read_bytes()
    pc = snes_to_pc(AT)
    assert len(built) == len(rom)
    assert built[pc] == 0xEA
    assert built[pc + 1:pc + 3] == rom[pc:pc + 2]
    assert built[:0x8000] == rom[:0x8000]


def test_shift_updates_label_references(tmp_path):
    rom, result, out = _run(tmp_path)
    built = out.read_bytes()
    assert built[snes_to_pc(0x018007):snes_to_pc(0x018007) + 3] == b"\x20\x21\x80"
    assert built[snes_to_pc(0x01800A):snes_to_pc(0x01800A) + 3] == b"\x7C\x41\x80"
    table = snes_to_pc(0x018041)
    assert built[table:table + 4] == b"\x21\x80\x31\x80"


def test_branch_across_insert_still_lands_on_instruction(tmp_path):
    rom, result, out = _run(tmp_path)
    built = out.read_bytes()
    pc = snes_to_pc(0x018000)
    assert built[pc:pc + 2] == b"\x80\x03"


def test_shift_removes_one_padding_byte_from_bank_end(tmp_path):
    rom, result, out = _run(tmp_path)
    assert out.read_bytes()[snes_to_pc(0x01FFFF)] == 0
    assert out.read_bytes()[0x10000:] == rom[0x10000:]


def test_no_free_space_reports_reason(tmp_path):
    rom, result, out = _run(tmp_path, _chunks({0x01FFFE: b"\x01\x02"}))
    assert not result.ok and "free space" in result.reason
    assert not out.exists()


def test_asar_error_reports_reason(tmp_path, monkeypatch):
    def boom(main, out):
        raise RuntimeError("asar failed: boom")

    monkeypatch.setattr("tools.shift_build.run_asar", boom)
    rom, result, out = _run(tmp_path)
    assert not result.ok and "boom" in result.reason


def test_address_not_an_instruction_reports_reason(tmp_path):
    rom, result, out = _run(tmp_path, at=0x018005)
    assert not result.ok and "instruction" in result.reason


def test_result_is_a_dataclass_with_ok_and_reason():
    assert ShiftResult(True, "").ok is True


def test_does_not_touch_repo_asm(tmp_path):
    import os

    from tools.check_build import ROOT

    before = os.path.getmtime(os.path.join(ROOT, "asm", "main.asm")) if os.path.exists(os.path.join(ROOT, "asm", "main.asm")) else None
    _run(tmp_path)
    after = os.path.getmtime(os.path.join(ROOT, "asm", "main.asm")) if os.path.exists(os.path.join(ROOT, "asm", "main.asm")) else None
    assert before == after
