import os
import re

import pytest

from tests.conftest import EARLY, asm_lines
from tests.helpers import make_rom
from tools.check_build import ROOT
from tools.rom import canonical, snes_to_pc
from tools.shift_build import ShiftResult, offset_table_refusal, shift_build, shift_lines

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


def test_assemble_lines_overlays_a_bank_and_matches_asar_on_disk(tmp_path):
    from tools.check_build import run_asar
    from tools.shift_build import assemble_lines

    asm = tmp_path / "asm"
    asm.mkdir()
    (tmp_path / "assets").mkdir()
    (asm / "main.asm").write_text('lorom\nincsrc "bank_00.asm"\n')
    (asm / "bank_00.asm").write_text("org $008000\ndb $01\n")
    built = assemble_lines({"bank_00.asm": ["org $008000", "db $01", "db $02"]}, str(asm))
    (asm / "bank_00.asm").write_text("org $008000\ndb $01\ndb $02\n")
    run_asar(str(asm / "main.asm"), str(tmp_path / "disk.sfc"))
    assert built == (tmp_path / "disk.sfc").read_bytes()
    assert (asm / "bank_00.asm").read_text() == "org $008000\ndb $01\ndb $02\n"


def test_per_bank_shift_assembles_only_one_bank(tmp_path, monkeypatch):
    from tools import shift_build as module

    seen = []
    real = module.assemble_lines

    def spy(files, asm_dir, assets=None):
        seen.append(set(files))
        return real(files, asm_dir, assets)

    monkeypatch.setattr(module, "assemble_lines", spy)
    rom, result, out = _run(tmp_path)
    assert result.ok, result.reason
    assert seen == [{"bank_01.asm"}]


def test_shift_moves_following_code_by_one(tmp_path):
    rom, result, out = _run(tmp_path)
    assert result.ok, result.reason
    built = out.read_bytes()
    pc = snes_to_pc(AT)
    assert len(built) == len(rom)
    assert built[pc] == 0xEA
    assert built[pc + 1:pc + 3] == rom[pc:pc + 2]
    assert built[:0x7FDC] == rom[:0x7FDC] and built[0x7FE0:0x8000] == rom[0x7FE0:0x8000]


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
    rom, result, out = _run(tmp_path, _chunks({0x01FFFD: b"\x01\x00\x00"}))
    assert not result.ok and "free space" in result.reason
    assert not out.exists()


def test_asar_error_reports_reason(tmp_path, monkeypatch):
    def boom(main, out, fix_checksum=False):
        raise RuntimeError("asar failed: boom")

    monkeypatch.setattr("tools.shift_build.run_asar", boom)
    rom, result, out = _run(tmp_path)
    assert not result.ok and "boom" in result.reason


def test_address_not_an_instruction_reports_reason(tmp_path):
    rom, result, out = _run(tmp_path, at=0x018005)
    assert not result.ok and "instruction" in result.reason


def test_result_is_a_dataclass_with_ok_and_reason():
    assert ShiftResult(True, "").ok is True


def test_does_not_touch_repo_asm(tmp_path, repo_build_settled):
    import os

    from tools.check_build import ROOT

    before = os.path.getmtime(os.path.join(ROOT, "asm", "main.asm")) if os.path.exists(os.path.join(ROOT, "asm", "main.asm")) else None
    _run(tmp_path)
    after = os.path.getmtime(os.path.join(ROOT, "asm", "main.asm")) if os.path.exists(os.path.join(ROOT, "asm", "main.asm")) else None
    assert before == after


def test_short_zero_run_after_data_is_not_free_space(tmp_path):
    rom, result, out = _run(tmp_path, _chunks({0x01FFF0: b"\x01" * 13 + b"\x00" * 3}))
    assert not result.ok and "free space" in result.reason


def test_non_ff_non_zero_padding_is_not_free_space(tmp_path):
    rom, result, out = _run(tmp_path, _chunks({0x01FFE0: b"\x55" * 32}))
    assert not result.ok and "free space" in result.reason


def _bank_zero(padding=b"\xFF" * 0x7FA2):
    return make_rom(
        {
            0x8000: b"\xEA\x60",
            0x8002: padding,
            0xFFA4: b"\x40",
            0xFFEA: b"\xA4\xFF",
            0xFFFC: b"\x00\x80",
            0xFFFE: b"\xA4\xFF",
        }
    )


def _run_bank_zero(tmp_path, rom):
    out = tmp_path / "zero.sfc"
    return rom, shift_build(rom, _root(tmp_path), 0x008000, str(out)), out


def test_bank_zero_trims_padding_before_the_vector_stubs(tmp_path):
    rom, result, out = _run_bank_zero(tmp_path, _bank_zero())
    assert result.ok, result.reason
    built = out.read_bytes()
    assert len(built) == len(rom)
    assert built[0x0000] == 0xEA and built[0x0001:0x0003] == rom[0x0000:0x0002]
    assert built[0x7FA4] == 0x40
    assert built[0x7FEA:0x7FEC] == b"\xA4\xFF"
    assert built[0x7FA3] == 0xFF


def test_bank_zero_without_padding_before_the_tail_is_refused(tmp_path):
    padding = b"\xFF" * 8 + b"\x01" * 0x7F9A
    rom, result, out = _run_bank_zero(tmp_path, _bank_zero(padding))
    assert not result.ok and "free space" in result.reason and "$00" in result.reason
    assert not out.exists()


def test_address_in_unreached_data_inserts_a_data_byte(tmp_path):
    rom, result, out = _run(tmp_path, at=0x018002)
    assert result.ok, result.reason
    built = out.read_bytes()
    pc = snes_to_pc(0x018002)
    assert built[pc] == 0x00 and built[pc + 1:pc + 3] == rom[pc:pc + 2]


DATA_AT = 0x018050


def _data_chunks(extra=None):
    chunks = _chunks({0x018020: b"\xAF\x50\x80\x01\x60", DATA_AT: bytes([1, 2, 3, 4, 5, 6])})
    chunks.update(extra or {})
    return chunks


def _run_data(tmp_path, at=DATA_AT, assets=None, spc=None, extra=None):
    root = _root(tmp_path)
    if assets:
        (tmp_path / "root" / "config" / "assets.yaml").write_text(assets)
    if spc:
        (tmp_path / "root" / "config" / "spc.yaml").write_text(spc)
    rom = make_rom(_data_chunks(extra))
    out = tmp_path / "out.sfc"
    return rom, shift_build(rom, root, at, str(out)), out


def test_data_insert_before_data_label_moves_reference(tmp_path):
    rom, result, out = _run_data(tmp_path)
    assert result.ok, result.reason
    built = out.read_bytes()
    site = snes_to_pc(0x018021)
    assert rom[site:site + 2] == b"\x50\x80" and built[site:site + 2] == b"\x51\x80"
    pc = snes_to_pc(DATA_AT)
    assert built[pc] == 0x00 and built[pc + 1:pc + 7] == rom[pc:pc + 6]
    assert len(built) == len(rom)


def test_data_insert_inside_untyped_data_splits_the_line(tmp_path):
    rom, result, out = _run_data(tmp_path, at=DATA_AT + 2)
    assert result.ok, result.reason
    built = out.read_bytes()
    pc = snes_to_pc(DATA_AT)
    assert built[pc:pc + 7] == b"\x01\x02\x00\x03\x04\x05\x06"
    site = snes_to_pc(0x018021)
    assert built[site:site + 2] == b"\x50\x80"


def test_data_insert_inside_table_refused(tmp_path):
    rom, result, out = _run_data(tmp_path, at=0x018042)
    assert not result.ok and "inside table" in result.reason
    assert not out.exists()


def test_data_insert_inside_instruction_names_the_instruction(tmp_path):
    rom, result, out = _run_data(tmp_path, at=0x018022)
    assert not result.ok and "inside instruction at $01:8020" in result.reason


def test_data_insert_inside_asset_refused(tmp_path):
    assets = '- {name: blob, start: "$01:8060", length: 32, kind: data}\n'
    rom, result, out = _run_data(tmp_path, at=0x018070, assets=assets, extra={0x018060: bytes(range(1, 33))})
    assert not result.ok and "inside asset blob" in result.reason


def test_data_insert_before_asset_start_is_allowed(tmp_path):
    assets = '- {name: blob, start: "$01:8060", length: 32, kind: data}\n'
    rom, result, out = _run_data(tmp_path, at=0x018060, assets=assets, extra={0x018060: bytes(range(1, 33))})
    assert result.ok, result.reason
    built = out.read_bytes()
    pc = snes_to_pc(0x018060)
    assert built[pc] == 0x00 and built[pc + 1:pc + 33] == bytes(range(1, 33))


def test_data_insert_inside_spc_driver_refused(tmp_path):
    spc = '- {name: drv, rom: "$01:8060", aram: "$0200", length: 8, kind: driver, entry: "$0200"}\n'
    rom, result, out = _run_data(tmp_path, at=0x018063, spc=spc, extra={0x018060: b"\x00" * 7 + b"\x6F"})
    assert not result.ok and "inside spc driver drv" in result.reason


def test_free_space_only_inside_asset_refused(tmp_path):
    assets = '- {name: tailpad, start: "$01:FF00", length: 256, kind: data}\n'
    rom, result, out = _run_data(tmp_path, assets=assets)
    assert not result.ok and "free space" in result.reason
    assert not out.exists()


def test_shifted_rom_checksum_is_consistent(tmp_path):
    rom, result, out = _run(tmp_path)
    built = out.read_bytes()
    complement = int.from_bytes(built[0x7FDC:0x7FDE], "little")
    checksum = int.from_bytes(built[0x7FDE:0x7FE0], "little")
    assert complement ^ checksum == 0xFFFF
    body = sum(built) - sum(built[0x7FDC:0x7FE0])
    assert checksum == (body + 0x1FE) & 0xFFFF


def test_shift_keeps_assets_intact(tmp_path):
    root = _root(tmp_path)
    (tmp_path / "root" / "config" / "assets.yaml").write_text(
        '- {name: blob, start: "$02:8000", length: 64, kind: data}\n'
    )
    rom = make_rom({**_chunks(), 0x028000: bytes(range(1, 65))})
    out = tmp_path / "out.sfc"
    result = shift_build(rom, root, AT, str(out))
    assert result.ok, result.reason
    assert out.read_bytes()[0x10000:] == rom[0x10000:]


CROSS_HEADER = 0x01FF06
CROSS_FILLER = 0x028014


def _cascade_chunks(filler=True):
    second = 0x028015 if filler else 0x028014
    payload = bytes(i % 250 + 1 for i in range(262))
    bank_two = payload[246:] + b"\x00\x00\x00\x00" + (b"\xFF" if filler else b"")
    bank_two += b"\x04\x00\xB0\x0D" + b"\x11\x22\x33\x44" + b"\x00\x00\x00\x00"
    bank_two += b"\x55" * (0x8000 - len(bank_two))
    return {
        0x018030: b"\xAF\x02\xFF\x01\x18\x69\x89\x60",
        0x01FF00: b"\x06\x7F\x78" + (second & 0xFFFF & 0x7FFF).to_bytes(2, "little") + b"\x79",
        CROSS_HEADER: b"\x06\x01\xB0\x0D" + payload[:246],
        0x028000: bank_two,
    }, second


def _run_cascade(tmp_path, filler=True, at=DATA_AT, force=False):
    root = _root(tmp_path)
    chunks, second = _cascade_chunks(filler)
    (tmp_path / "root" / "symbols").mkdir()
    (tmp_path / "root" / "symbols" / "rom.txt").write_text("spc_upload_table = $01:FF00\n")
    (tmp_path / "root" / "config" / "spc.yaml").write_text(
        '- {name: x, rom: "$01:FF0A", aram: "$0DB0", length: 262, kind: music}\n'
        f'- {{name: y, rom: "$02:{(second + 4) & 0xFFFF:04X}", aram: "$0DB0", length: 4, kind: music}}\n'
    )
    (tmp_path / "root" / "config" / "assets.yaml").write_text(
        '- {name: x_a, start: "$01:FF0A", length: 246, kind: music}\n'
        '- {name: x_b, start: "$02:8000", length: 16, kind: music}\n'
        f'- {{name: y, start: "$02:{(second + 4) & 0xFFFF:04X}", length: 4, kind: music}}\n'
    )
    rom = make_rom(_data_chunks(chunks))
    out = tmp_path / "out.sfc"
    return rom, shift_build(rom, root, at, str(out), force), out


def test_cascade_moves_the_last_payload_byte_into_the_next_bank(tmp_path):
    rom, result, out = _run_cascade(tmp_path)
    assert result.ok, result.reason
    built = out.read_bytes()
    pc = snes_to_pc(DATA_AT)
    filler = snes_to_pc(CROSS_FILLER)
    expected = bytearray(rom[:pc] + b"\x00" + rom[pc:filler] + rom[filler + 1:])
    expected[snes_to_pc(0x018021)] = 0x51
    expected[snes_to_pc(0x018031)] = 0x03
    table = snes_to_pc(0x01FF00) + 1
    expected[table:table + 2] = b"\x07\x7F"
    expected[table + 3:table + 5] = b"\x15\x00"
    assert len(built) == len(rom)
    assert built[0x8000:] == bytes(expected[0x8000:])
    next_bank_start = snes_to_pc(0x028000)
    assert built[next_bank_start] == rom[next_bank_start - 1]


def test_cascade_keeps_the_crossing_block_length(tmp_path):
    rom, result, out = _run_cascade(tmp_path)
    assert result.ok, result.reason
    built = out.read_bytes()
    header = snes_to_pc(CROSS_HEADER)
    assert built[header + 1:header + 3] == rom[header:header + 2] == b"\x06\x01"


def test_cascade_refused_when_the_bank_ends_in_plain_data(tmp_path):
    rom, result, out = _run_data(tmp_path, extra={0x01FFE0: b"\x55" * 32})
    assert not result.ok and "not a bank-crossing asset that crosses into bank $02" in result.reason
    assert "bank $01 has no free byte" in result.reason
    assert not out.exists()


def test_cascade_refused_when_the_next_bank_has_no_free_byte(tmp_path):
    rom, result, out = _run_cascade(tmp_path, filler=False)
    assert not result.ok and "cascade from bank $01 found no free byte by bank $02" in result.reason
    assert not out.exists()


def test_cascade_refused_when_the_next_bank_is_wholly_payload():
    from tools.shift_build import cascade_chain, crossing_asset
    from tools.spc_trace import SpcBlock

    lines = ["org $018000", "db $01", 'incbin "../assets/x_a.bin"']
    next_lines = ["org $028000", 'incbin "../assets/x_b.bin"']
    blocks = [SpcBlock("x", 0x01FFFE, 0x0DB0, 0x8002, "music")]
    assert crossing_asset(lines, next_lines, blocks, []) == ("x_a", "x_b")
    assert cascade_chain([lines, next_lines], 1, [(b"\x0A\x0B", b"\x0C" * 0x8000)]) is None


def test_cascade_chain_refuses_to_empty_the_first_part():
    from tools.shift_build import cascade_chain

    lines = ["org $018000", "db $01", 'incbin "../assets/x_a.bin"']
    next_lines = ["org $028000", 'incbin "../assets/x_b.bin"', "dw 0, $0000", "db $FF", "spc_upload_01:", "db $02"]
    assert cascade_chain([lines, next_lines], 1, [(b"\x0A", b"\x0C\x0D")]) is None
    assert cascade_chain([lines, next_lines], 1, [(b"", b"\x0C\x0D")]) is None


def test_cascade_refused_when_the_next_bank_is_refused(tmp_path, monkeypatch):
    from tools import shift_build as module

    monkeypatch.setattr(module, "UNTYPED_POINTER_BANKS", {0x02: "demo pointers"})
    rom, result, out = _run_cascade(tmp_path)
    assert not result.ok and "bank $02 refused: demo pointers" in result.reason and "--force" in result.reason
    assert not out.exists()


def test_cascade_into_a_refused_bank_builds_with_force(tmp_path, monkeypatch):
    from tools import shift_build as module

    monkeypatch.setattr(module, "UNTYPED_POINTER_BANKS", {0x02: "demo pointers"})
    root = tmp_path / "forced"
    root.mkdir()
    rom, result, out = _run_cascade(root, force=True)
    assert result.ok, result.reason


def test_cascade_refused_when_the_next_bank_start_is_inside_an_offset_table(tmp_path, monkeypatch):
    from tools import shift_build as module

    seen = []

    def inside(hints, at):
        seen.append(at)
        return "inside offset table demo" if at == 0x028000 else None

    monkeypatch.setattr(module, "offset_table_refusal", inside)
    rom, result, out = _run_cascade(tmp_path)
    assert 0x028000 in seen
    assert not result.ok and "bank $02 refused: inside offset table demo" in result.reason
    assert not out.exists()


def _snapshot(directory):
    return {p.name: p.read_bytes() for p in sorted(directory.iterdir())}


def test_cascade_leaves_repo_assets_untouched(tmp_path):
    from tools.shift_build import assemble_lines

    asm = tmp_path / "asm"
    asm.mkdir()
    assets = tmp_path / "assets"
    assets.mkdir()
    (assets / "x_a.bin").write_bytes(b"\x01\x02")
    (assets / "x_b.bin").write_bytes(b"\x03")
    (asm / "main.asm").write_text('lorom\nincsrc "bank_00.asm"\n')
    lines = ["org $008000", 'incbin "../assets/x_a.bin"', 'incbin "../assets/x_b.bin"', "db $04"]
    (asm / "bank_00.asm").write_text("\n".join(lines) + "\n")
    before = _snapshot(assets)
    built = assemble_lines({"bank_00.asm": lines}, str(asm), {"x_a": b"\x09", "x_b": b"\x08\x07"})
    assert built[:4] == b"\x09\x08\x07\x04"
    assert before == _snapshot(assets)


def test_cascade_chain_moves_the_last_payload_byte_and_trims_the_next_bank():
    from tools.shift_build import cascade_chain, crossing_asset
    from tools.spc_trace import SpcBlock

    lines = ["org $018000", "db $01", 'incbin "../assets/x_a.bin"']
    next_lines = ["org $028000", 'incbin "../assets/x_b.bin"', "dw 0, $0000", "db $FF", "spc_upload_01:", "db $02"]
    blocks = [SpcBlock("x", 0x01FFFE, 0x0DB0, 4, "music")]
    assert crossing_asset(lines, next_lines, blocks, []) == ("x_a", "x_b")
    assert crossing_asset(lines, next_lines, [], []) is None
    cascade = cascade_chain([lines, next_lines], 1, [(b"\x0A\x0B", b"\x0C\x0D")])
    assert cascade.files == {
        "bank_01.asm": ["org $018000", "db $00", "db $01", 'incbin "../assets/x_a.bin"'],
        "bank_02.asm": ["org $028000", 'incbin "../assets/x_b.bin"', "dw 0, $0000", "spc_upload_01:", "db $02"],
    }
    assert cascade.assets == {"x_a": b"\x0A", "x_b": b"\x0B\x0C\x0D"}
    assert cascade_chain([lines, next_lines[:3] + next_lines[4:]], 1, [(b"\x0A\x0B", b"\x0C\x0D")]) is None


def test_parse_address_canonicalises_mirror_banks():
    from tools.shift_build import parse_address

    assert parse_address("$01:8000") == 0x018000
    assert parse_address("$81:8000") == 0x018000
    with pytest.raises(ValueError):
        parse_address("01:8000")


def _bank_five_root(tmp_path):
    config = tmp_path / "root" / "config"
    config.mkdir(parents=True)
    (config / "hints.yaml").write_text(
        'entries:\n  - {addr: "$05:8000", m8: true, x8: true}\n  - {addr: "$06:8000", m8: true, x8: true}\n'
    )
    return str(tmp_path / "root")


def _bank_five_rom():
    return make_rom({0x058000: b"\xEA\x60", 0x058010: b"\xFF" * 0x7FF0, 0x068000: b"\xEA\x60", 0x068010: b"\xFF" * 0x7FF0, 0xFFFC: b"\x00\x80"})


def test_bank_five_is_not_refused(tmp_path):
    out = tmp_path / "out.sfc"
    result = shift_build(_bank_five_rom(), _bank_five_root(tmp_path), 0x058000, str(out))
    assert result.ok, result.reason
    assert out.read_bytes()[0x28000] == 0xEA


def test_bank_six_is_refused_before_tracing(tmp_path, monkeypatch):
    monkeypatch.setattr("tools.shift_build.trace_project", lambda *a: (_ for _ in ()).throw(AssertionError("traced")))
    out = tmp_path / "out.sfc"
    result = shift_build(_bank_five_rom(), _bank_five_root(tmp_path), 0x068000, str(out))
    assert not result.ok and "bank $06" in result.reason and "untyped data pointers (Phase 2g)" in result.reason


def _emitted(unverified=None, contradicted=None, verified=None, sites=None):
    from types import SimpleNamespace

    return SimpleNamespace(
        yield_unverified_ref_banks=unverified or {},
        yield_contradicted_ref_banks=contradicted or {},
        yield_verified_ref_banks=verified or {},
        yield_ref_sites=set(sites or ()),
    )


def _db_trace(sites):
    from tools.import_db_trace import DbTrace, TraceSite
    from tools.rom import ROM_SHA1

    return DbTrace(ROM_SHA1, {(kind, a): TraceSite(set(dbs), 1, set()) for a, (dbs, kind) in sites.items()})


def test_traced_other_bank_is_refused_for_shift():
    from tools.shift_build import refused_banks

    trace = _db_trace({0x008123: ({0x86, 0x92}, "resume"), 0x00852C: ({0x07}, "start")})
    refused = refused_banks(_emitted(sites={0x008123}), trace)
    assert 0x12 in refused and "$00:8123" in refused[0x12]
    assert 0x07 not in refused


def test_traced_bank_at_a_site_without_refs_is_not_refused():
    from tools.shift_build import refused_banks

    trace = _db_trace({0x008123: ({0x80}, "resume"), 0x008200: ({0x06, 0x86}, "resume")})
    refused = refused_banks(_emitted(sites={0x008200}), trace)
    assert 0x00 not in refused
    assert set(refused) == {0x06}


def test_empty_trace_refuses_bank_six_and_the_unverified_yield_banks():
    from tools.shift_build import refused_banks

    refused = refused_banks(_emitted(unverified={0x06: 767, 0x03: 1}), _db_trace({}))
    assert set(refused) == {0x03, 0x06}
    assert refused[0x06] == "untyped data pointers (Phase 2g)"
    assert "yield" in refused[0x03] and "not verified" in refused[0x03]


def test_contradicted_yield_bank_is_refused_and_verified_is_not():
    from tools.shift_build import refused_banks

    refused = refused_banks(_emitted(contradicted={0x03: 1}, verified={0x07: 2}), _db_trace({}))
    assert "contradict" in refused[0x03]
    assert 0x07 not in refused


def test_bank_six_stays_refused_when_the_trace_verifies_everything():
    from tools.shift_build import refused_banks

    trace = _db_trace({0x008123: ({0x86}, "resume")})
    refused = refused_banks(_emitted(verified={0x06: 767}, sites={0x008123}), trace)
    assert refused[0x06] == "untyped data pointers (Phase 2g)"


def test_force_builds_a_refused_bank(tmp_path):
    out = tmp_path / "out.sfc"
    result = shift_build(_bank_five_rom(), _bank_five_root(tmp_path), 0x068000, str(out), force=True)
    assert result.ok, result.reason
    assert out.read_bytes()[0x30000] == 0xEA


def test_bank_with_yield_dependent_refs_is_refused(tmp_path, monkeypatch):
    from tools.emit import plan_mark as real_plan

    def plan_with_yield_refs(*args, **kwargs):
        plan = real_plan(*args, **kwargs)
        plan[0].yield_dependent_ref_banks = {1: 3}
        plan[0].yield_unverified_ref_banks = {1: 3}
        return plan

    monkeypatch.setattr("tools.shift_build.plan_mark", plan_with_yield_refs)
    rom, result, out = _run(tmp_path)
    assert not result.ok and "bank $01" in result.reason and "yield" in result.reason
    assert shift_build(rom, str(tmp_path / "root"), AT, str(out), force=True).ok


def test_main_passes_force(tmp_path, monkeypatch):
    from tools import shift_build as module

    seen = {}

    def fake(rom, root, at, out, force=False):
        seen["force"] = force
        return module.ShiftResult(True, "")

    monkeypatch.setattr(module, "shift_build", fake)
    monkeypatch.setattr(module, "load_rom", lambda path: b"")
    assert module.main(["--at", "$06:8000", "--out", str(tmp_path / "x.sfc"), "--force"]) == 0
    assert seen["force"] is True


JUMP_OPCODES = {0x4C, 0x20, 0x7C, 0xFC}
LONG_MODES = {"long", "long_x"}
ABSOLUTE_MODES = {"absolute", "absolute_x", "absolute_y", "absolute_x_indirect"}
SHIFTABLE_BANKS = [0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x07, 0x08, 0x09, 0x0B, 0x0C]
FORCED_BANKS = [0x06]
BANK_SIX_START_AT = 0x068000
CHAIN_BANKS = (0x09, 0x0A, 0x0B, 0x0C)
CASCADE_BANKS = [0x0A]
STAGE_BANKS = [0x12, 0x15, 0x16, 0x17, 0x18, 0x19]
REFUSED_STAGE_BANKS = [0x13, 0x14]
LONG_WORDS_INTO = {0x12: 74, 0x15: 78, 0x16: 61, 0x17: 13, 0x18: 38, 0x19: 31}
BANK_12_ZEROS = (0x12FFCF, 0x12FFFF)
GRAPHICS_BANKS = [0x0D, 0x0E, 0x0F, 0x10, 0x11] + list(range(0x1A, 0x2B)) + [0x2C, 0x2F]
SAMPLE_GRAPHICS_BANKS = [0x0D, 0x29, 0x2A, 0x2F]
BLOCKED_GRAPHICS_BANKS = [0x2D, 0x2E]
BUILT_GRAPHICS_BANKS = GRAPHICS_BANKS if os.environ.get("MMX_SHIFT_ALL") == "1" else SAMPLE_GRAPHICS_BANKS
GRAPHICS_CHAIN_END = 0x2A
GROWN_INTO = {
    0x0D: {"operand": 2, "long_data_table": 840},
    0x0E: {"long_data_table": 763},
    0x0F: {"long_data_table": 733},
    0x10: {"long_data_table": 703},
    0x11: {"long_data_table": 574},
    0x1A: {"long_record_pointer": 169},
    0x1B: {"long_record_pointer": 156},
    0x1C: {"long_record_pointer": 155},
    0x1D: {"long_record_pointer": 152},
    0x1E: {"long_record_pointer": 149},
    0x1F: {"long_record_pointer": 140},
    0x20: {"long_record_pointer": 129},
    0x21: {"long_record_pointer": 119},
    0x22: {"long_record_pointer": 113},
    0x23: {"long_record_pointer": 100},
    0x24: {"long_record_pointer": 87},
    0x25: {"long_record_pointer": 72},
    0x26: {"long_record_pointer": 62},
    0x27: {"long_record_pointer": 47},
    0x28: {"long_record_pointer": 30},
    0x29: {"long_record_pointer": 23},
    0x2A: {"long_record_pointer": 14},
    0x2C: {"long_record_pointer": 29},
    0x2F: {"operand": 2, "long_data_table": 176, "long_record_pointer": 1},
}
CHECKSUM = range(0x7FDC, 0x7FE0)
NOP = 0xEA


def _per_check(func):
    cache = {}

    def wrapper(real_check):
        key = id(real_check)
        if key not in cache:
            cache[key] = (real_check, func(real_check))
        return cache[key][1]

    wrapper.__name__ = func.__name__
    return wrapper


def _fold(bank):
    bank &= 0x7F
    return bank - 0x40 if 0x40 <= bank < 0x70 else bank


@_per_check
def _word_items(real_check):
    cm = real_check.codemap
    items = []
    for addr, instr in cm.placed_instrs().items():
        pc = snes_to_pc(addr)
        if instr.mode in LONG_MODES:
            items.append(("operand", pc + 1, 3, None))
        elif instr.opcode == 0xF4:
            dest = cm.data_pointer_sites.get(addr)
            if dest is not None:
                items.append(("operand", pc + 1, 2, dest >> 16))
        elif instr.mode in ABSOLUTE_MODES and instr.size == 3:
            if instr.opcode in JUMP_OPCODES:
                bank = addr >> 16
            else:
                db = cm.label_db(addr)
                bank = None if db is None else db & 0x7F
            items.append(("operand", pc + 1, 2, bank))
        elif instr.mode in ("immediate_m", "immediate_x") and instr.size == 3 and addr not in cm.data_pointer_pair_sites:
            dest = cm.code_pointer_sites.get(addr)
            if dest is None:
                dest = cm.data_pointer_sites.get(addr)
            items.append(("operand", pc + 1, 2, None if dest is None else dest >> 16))
    for use in cm.tables.values():
        for i in range(use.count):
            at = use.table + i * use.stride
            items.append(("table", snes_to_pc(at), 3 if use.long else 2, None if use.long else use.bank & 0x7F))
    for table in cm.data_tables:
        for i in range(table.count):
            items.append(("data_table", snes_to_pc(table.table + 2 * i), 2, table.bank & 0x7F))
    for table in cm.long_data_tables:
        for i in range(table.count):
            items.append(("long_record_pointer" if table.record else "long_data_table", snes_to_pc(table.table + 3 * i), 3, None))
    for at in range(0xFFE4, 0x10000, 2):
        items.append(("vector", snes_to_pc(at), 2, 0))
    return items


@_per_check
def _half_items(real_check):
    placed = real_check.codemap.placed_instrs()
    items = [
        ("halves", snes_to_pc(h.hi) + 1, snes_to_pc(h.lo) + 1, h.bank & 0x7F)
        for h in real_check.hints.code_pointer_halves
    ]
    items += [
        ("data_pointer_halves", snes_to_pc(h.hi) + 1, snes_to_pc(h.lo) + 1, h.bank & 0x7F)
        for h in real_check.hints.data_pointer_halves
        if canonical(h.hi) in placed and canonical(h.lo) in placed
    ]
    return items


@_per_check
def _pair_items(real_check):
    return [
        (snes_to_pc(p.lo) + 1, snes_to_pc(p.bank_at) + 1)
        for p in real_check.hints.data_pointer_pairs
        if canonical(p.lo) in real_check.codemap.placed_instrs()
    ]


def _pair_outcome(old_lo, old_bank, new_lo, new_bank, hit):
    if new_lo == old_lo and new_bank == old_bank:
        return "missed" if hit else "clean"
    if not hit:
        return "bad"
    if new_lo == old_lo + 1 and new_bank == old_bank:
        return "explained"
    carries = old_lo == 0xFFFF and new_lo == 0x8000 and new_bank == old_bank + 1
    return "explained" if carries else "bad"


def _run_end(real_check, bank):
    stub = next((a for a, n in real_check.symbols.rom.items() if n == "nmi_vector_stub"), None)
    if bank == 0 and stub is not None:
        return snes_to_pc(stub)
    return snes_to_pc(bank << 16 | 0x8000) + 0x8000


@_per_check
def _upload_entries(real_check):
    from tools.spc_trace import read_upload_table

    table = next(a for a, n in real_check.symbols.rom.items() if n == "spc_upload_table")
    return read_upload_table(real_check.rom, table)


def _chain_heads(real_check, bank):
    return sorted({e.header for e in _upload_entries(real_check) if e.used and e.header >> 16 & 0x7F == bank})


def _stage_removed_byte_end(real_check, bank):
    if bank != 0x12:
        end = _run_end(real_check, bank)
        assert real_check.rom[end - 1] == 0xFF
        return end
    from tools.extract_assets import load_assets

    assets = load_assets(os.path.join(ROOT, "config", "assets.yaml"))
    screens = min(snes_to_pc(a.start) for a in assets if a.start >> 16 == 0x12 and "screens" in a.name)
    assert real_check.rom[screens - 1] == 0xFF
    return screens


def _graphics_site(real_check, bank):
    from tools.extract_assets import load_assets

    if bank == 0x2F:
        return 0x2FA000, _run_end(real_check, bank), 0x00
    if bank in (0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x1A):
        at = bank << 16 | 0x8000
    else:
        assets = load_assets(os.path.join(ROOT, "config", "assets.yaml"))
        starts = sorted(a.start for a in assets if a.start >> 16 == bank)
        at = starts[0] if bank == 0x2C else next(start for start in starts if start & 0xFFFF != 0x8000)
    end = _run_end(real_check, GRAPHICS_CHAIN_END if 0x1A <= bank <= GRAPHICS_CHAIN_END else bank)
    assert real_check.rom[end - 1] == 0xFF
    return at, end, 0x00


def _site(real_check, first_placed, bank):
    if bank in GRAPHICS_BANKS:
        return _graphics_site(real_check, bank)
    if bank in STAGE_BANKS:
        return bank << 16 | 0x8000, _stage_removed_byte_end(real_check, bank), 0x00
    if bank == 5:
        return 0x058000, _run_end(real_check, bank), 0x00
    if bank not in CHAIN_BANKS:
        at = first_placed[bank]
        return at, _run_end(real_check, bank), NOP
    if bank in CASCADE_BANKS:
        return _chain_heads(real_check, bank)[0], _site(real_check, first_placed, bank + 1)[1], 0x00
    entries = _upload_entries(real_check)
    if bank == 9:
        at = next(a for a, n in real_check.symbols.rom.items() if n == "spc_upload_table")
        end = snes_to_pc(entries[2].header)
    else:
        heads = _chain_heads(real_check, bank)
        at = heads[0]
        end = max(
            snes_to_pc(h) for h in heads[1:]
            if real_check.rom[snes_to_pc(h) - 1] == 0xFF and real_check.rom[snes_to_pc(h) - 5:snes_to_pc(h) - 3] == b"\x00\x00"
        )
    assert real_check.rom[end - 1] == 0xFF
    return at, end, 0x00


def _differing(left, right, block=4096):
    found = []
    for start in range(0, len(left), block):
        if left[start:start + block] != right[start:start + block]:
            stop = min(start + block, len(left))
            found.extend(p for p in range(start, stop) if left[p] != right[p])
    return found


def _grown_across_banks(old, new):
    if (old ^ new) & 0x800000:
        return False
    try:
        return snes_to_pc(new & 0x7FFFFF) == snes_to_pc(old & 0x7FFFFF) + 1
    except ValueError:
        return False


def _classify(real_check, rom, built, at, end=None, insert=NOP):
    bank = at >> 16
    pc = snes_to_pc(at)
    end = _run_end(real_check, bank) if end is None else end
    expected = rom[:pc] + bytes([insert]) + rom[pc:end - 1] + rom[end:]

    def moved(q):
        return q + 1 if pc <= q < end - 1 else q

    def inside(bank_of_target, low16):
        if bank_of_target is None or bank_of_target >= 0x40:
            return False
        try:
            return pc <= snes_to_pc(bank_of_target << 16 | low16) < end - 1
        except ValueError:
            return False

    explained = set()
    grown = {}
    bad = []
    missed = []
    for kind, q, size, target_bank in _word_items(real_check):
        old = int.from_bytes(rom[q:q + size], "little")
        new = int.from_bytes(built[moved(q):moved(q) + size], "little")
        known = _fold(old >> 16) if size == 3 else target_bank
        hit = known is not None and inside(known, old & 0xFFFF)
        if new != old:
            if hit and (_grown_across_banks(old, new) if size == 3 else new == old + 1):
                explained.update(range(moved(q), moved(q) + size))
                grown[kind] = grown.get(kind, 0) + 1
            else:
                bad.append((kind, q))
        elif hit:
            missed.append((kind, q))
    for kind, hi, lo, half_bank in _half_items(real_check):
        old = rom[hi] << 8 | rom[lo]
        new = built[moved(hi)] << 8 | built[moved(lo)]
        hit = inside(half_bank, old)
        if new != old:
            if new == old + 1 and hit:
                explained.update((moved(hi), moved(lo)))
                grown[kind] = grown.get(kind, 0) + 1
            else:
                bad.append((kind, hi))
        elif hit:
            missed.append((kind, hi))
    for lo, bank_q in _pair_items(real_check):
        old_lo = int.from_bytes(rom[lo:lo + 2], "little")
        new_lo = int.from_bytes(built[moved(lo):moved(lo) + 2], "little")
        hit = inside(rom[bank_q] & 0x7F, old_lo)
        outcome = _pair_outcome(old_lo, rom[bank_q], new_lo, built[moved(bank_q)], hit)
        if outcome == "explained":
            explained.update((moved(lo), moved(lo) + 1, moved(bank_q)))
            grown["data_pointer_pair"] = grown.get("data_pointer_pair", 0) + 1
        elif outcome == "bad":
            bad.append(("data_pointer_pair", lo))
        elif outcome == "missed":
            missed.append(("data_pointer_pair", lo))
    if bank in CHAIN_BANKS:
        from tools.spc_trace import load_spc_blocks, walk_upload

        for entry in _upload_entries(real_check):
            if not entry.used:
                continue
            q = snes_to_pc(entry.at)
            old = int.from_bytes(rom[q:q + 2], "little")
            new = int.from_bytes(built[moved(q):moved(q) + 2], "little")
            hit = inside(entry.header >> 16 & 0x7F, entry.header & 0xFFFF)
            if new != old:
                if new == old + 1 and hit:
                    explained.update(range(moved(q), moved(q) + 2))
                    grown["upload_offset"] = grown.get("upload_offset", 0) + 1
                else:
                    bad.append(("upload_offset", q))
            elif hit:
                missed.append(("upload_offset", q))
            if built[moved(q) + 2] != rom[q + 2]:
                bad.append(("upload_bank", q + 2))
        blocks = load_spc_blocks(os.path.join(ROOT, "config", "spc.yaml"))
        for entry in _upload_entries(real_check):
            chain = walk_upload(rom, blocks, entry.header) if entry.used else None
            for header, block in (chain.headers if chain else ()):
                q = snes_to_pc(header)
                start = q + 4
                old = int.from_bytes(rom[q:q + 2], "little")
                new = int.from_bytes(built[moved(q):moved(q) + 2], "little")
                spans = pc < start + block.length and start <= end - 1 and pc > start
                if new != old:
                    if new == old + 1 and spans:
                        explained.update(range(moved(q), moved(q) + 2))
                        grown["header_length"] = grown.get("header_length", 0) + 1
                    else:
                        bad.append(("header_length", q))
                elif spans:
                    missed.append(("header_length", q))
    unexplained = [p for p in _differing(built, expected) if p not in explained and p not in CHECKSUM]
    return grown, bad, unexplained, missed


@pytest.fixture(scope="module")
def first_placed(real_check):
    first = {}
    for addr in sorted(real_check.codemap.placed_instrs()):
        first.setdefault(addr >> 16, addr)
    return first


def _line_index(real_check, lines, at, assets):
    asset = next((a for a in assets if a.start == at), None)
    name = real_check.symbols.rom.get(at, f"data_{at:06X}")
    target = f'incbin "../assets/{asset.name}.bin"' if asset else f"{name}:"
    index = lines.index(target)
    while LABEL_LINE.match(lines[index - 1]):
        index -= 1
    return index


def build_shifted(real_check, real_asm_lines):
    from concurrent.futures import ThreadPoolExecutor

    from tools.check_build import ROOT
    from tools.extract_assets import load_assets
    from tools.shift_build import assemble_lines, cascade_chain, crossing_asset, shift_lines
    from tools.spc_trace import load_spc_blocks

    def head_index(bank, lines):
        first = _chain_heads(real_check, bank)[0]
        name = next(i for i, e in enumerate(_upload_entries(real_check)) if e.used and e.header == first)
        return lines.index(f"spc_upload_{name:02x}:")

    def cascade(bank):
        lines, next_lines = real_asm_lines(bank), real_asm_lines(bank + 1)
        blocks = load_spc_blocks(os.path.join(ROOT, "config", "spc.yaml"))
        names = crossing_asset(lines, next_lines, blocks, load_assets(os.path.join(ROOT, "config", "assets.yaml")))
        assert names is not None
        payloads = []
        for name in names:
            with open(os.path.join(ROOT, "assets", f"{name}.bin"), "rb") as f:
                payloads.append(f.read())
        found = cascade_chain([lines, next_lines], head_index(bank, lines), [tuple(payloads)])
        assert found is not None
        return found

    def site(key):
        bank = key >> 16 if key > 0xFF else key
        lines = real_asm_lines(bank)
        if key == BANK_SIX_START_AT:
            index = 1
        elif bank == 6:
            index = lines.index("obj_1928_type_35:")
        elif bank == 9:
            index = lines.index("spc_upload_table:")
        elif bank in CHAIN_BANKS:
            index = head_index(bank, lines)
        else:
            index = 1
        trimmed = shift_lines(lines, index, bank == 5 or bank in CHAIN_BANKS or bank in STAGE_BANKS or key == BANK_SIX_START_AT)
        assert trimmed is not None
        return trimmed

    def graphics(bank):
        from tools.shift_build import _trim_free, protected_ranges

        assets = load_assets(os.path.join(ROOT, "config", "assets.yaml"))
        protected = protected_ranges(real_check.rom, real_check.hints, assets)
        lines = real_asm_lines(bank)
        index = _line_index(real_check, lines, _site(real_check, None, bank)[0], assets)
        if not 0x1A <= bank < GRAPHICS_CHAIN_END:
            trimmed = shift_lines(lines, index, True, protected)
            assert trimmed is not None
            return assemble_lines({f"bank_{bank:02X}.asm": trimmed}, os.path.join(ROOT, "asm"))
        blocks = load_spc_blocks(os.path.join(ROOT, "config", "spc.yaml"))
        chain = [lines]
        parts = []
        while True:
            following = real_asm_lines(bank + len(chain))
            names = crossing_asset(chain[-1], following, blocks, assets)
            assert names is not None
            payloads = []
            for name in names:
                with open(os.path.join(ROOT, "assets", f"{name}.bin"), "rb") as f:
                    payloads.append(f.read())
            parts.append(tuple(payloads))
            chain.append(following)
            if _trim_free(following, protected) is not None:
                break
        found = cascade_chain(chain, index, parts, protected)
        assert found is not None
        return assemble_lines(found.files, os.path.join(ROOT, "asm"), found.assets)

    def layout_shift():
        import tempfile

        from tools.layout import Piece, bank_view, split_bank

        symbols = real_check.symbols
        pieces = [Piece(path, 0, symbols.addr_for(start), symbols.addr_for(end), start, end) for path, start, end in LAYOUT_PIECES]
        lines = real_asm_lines(0)
        bank, files = split_bank(0, lines, pieces)
        with tempfile.TemporaryDirectory(prefix="mmx_layout_") as d:
            for name, content in {"bank_00.asm": bank, **files}.items():
                os.makedirs(os.path.dirname(os.path.join(d, name)), exist_ok=True)
                with open(os.path.join(d, name), "w", encoding="utf-8", newline="\n") as f:
                    f.write("\n".join(content) + "\n")
            view = bank_view(d, 0)
        assert view == lines
        trimmed = shift_lines(view, 1, False)
        assert trimmed is not None
        bank, files = split_bank(0, trimmed, pieces)
        assert set(files) == {path for path, _, _ in LAYOUT_PIECES}
        return assemble_lines({"bank_00.asm": bank, **files}, os.path.join(ROOT, "asm"))

    def build(key):
        if key == "layout":
            return layout_shift()
        bank = key >> 16 if key > 0xFF else key
        if key in GRAPHICS_BANKS:
            return graphics(key)
        if key in CASCADE_BANKS:
            found = cascade(key)
            return assemble_lines(found.files, os.path.join(ROOT, "asm"), found.assets)
        return assemble_lines({f"bank_{bank:02X}.asm": site(key)}, os.path.join(ROOT, "asm"))

    with ThreadPoolExecutor() as pool:
        keys = SHIFTABLE_BANKS + CASCADE_BANKS + FORCED_BANKS + STAGE_BANKS + BUILT_GRAPHICS_BANKS + [BANK_SIX_START_AT, "layout"]
        built = dict(zip(keys, pool.map(build, keys)))
    return built.__getitem__


LAYOUT_PIECES = [
    ("engine/task_scheduler.asm", "task_scheduler", "task_scheduler_start_task"),
    ("engine/nmi_handler.asm", "nmi_handler", "nmi_upload_oam_palette_and_registers"),
]


@pytest.fixture(scope="module")
def shifted(real_check, real_asm_lines):
    future = EARLY.get("shifted")
    return future.result() if future else build_shifted(real_check, real_asm_lines)


@pytest.mark.parametrize("bank", SHIFTABLE_BANKS)
def test_real_rom_shift_each_bank(rom, real_check, first_placed, shifted, bank):
    at, end, insert = _site(real_check, first_placed, bank)
    if bank not in CHAIN_BANKS:
        assert at == (bank << 16 | 0x8000)
    built = shifted(bank)
    assert len(built) == 1572864 == len(rom)
    assert built[snes_to_pc(at)] == insert
    grown, bad, unexplained, missed = _classify(real_check, rom, built, at, end, insert)
    assert not bad, bad[:10]
    assert not unexplained, [hex(p) for p in unexplained[:20]]
    assert not missed, [(k, hex(q)) for k, q in missed[:10]]
    assert grown
    if bank == 0:
        for site in (0x0089C4, 0x0089D6):
            q = snes_to_pc(site) + 1
            assert built[q + 1] == rom[q] + 1
        assert grown["halves"] == 2
    if bank == 4:
        assert grown["data_table"] == 131
    if bank == 5:
        assert grown["operand"] == 36
        assert grown["data_table"] == 600
        assert grown["data_pointer_pair"] == 2
        assert grown["data_pointer_halves"] == 6
    if bank == 9:
        assert grown["upload_offset"] == 2
        assert grown["operand"] >= 2
        q = snes_to_pc(_upload_entries(real_check)[2].at) + 1
        assert built[q:q + 3] == rom[q - 1:q + 2]


@pytest.mark.parametrize("bank", STAGE_BANKS)
def test_real_rom_shift_each_stage_bank(rom, real_check, first_placed, shifted, bank):
    at, end, insert = _site(real_check, first_placed, bank)
    built = shifted(bank)
    assert len(built) == len(rom)
    assert built[snes_to_pc(at)] == insert == 0
    grown, bad, unexplained, missed = _classify(real_check, rom, built, at, end, insert)
    assert not bad, bad[:10]
    assert not unexplained, [hex(p) for p in unexplained[:20]]
    assert not missed, [(k, hex(q)) for k, q in missed[:10]]
    assert grown == {"long_data_table": LONG_WORDS_INTO[bank]}


def test_shift_with_layout_keeps_sha1(shifted):
    import hashlib

    assert hashlib.sha1(shifted("layout")).hexdigest() == "afdcece72957dde85f6ba7cd0723d7eda00cc150"
    assert shifted("layout") == shifted(0)


def test_real_rom_bank_12_end_zeros_are_not_padding(rom, shifted):
    low, high = (snes_to_pc(a) for a in BANK_12_ZEROS)
    assert rom[low:high + 1] == bytes(high + 1 - low)
    assert shifted(0x12)[low:high + 1] == rom[low:high + 1]


def _end_to_end_worker(at):
    import tempfile

    from tools.check_build import ROOT
    from tools.rom import load_rom, rom_path

    with tempfile.TemporaryDirectory(prefix="mmx_e2e_") as d:
        out = os.path.join(d, "out.sfc")
        result = shift_build(load_rom(rom_path()), ROOT, at, out)
        data = None
        if os.path.exists(out):
            with open(out, "rb") as f:
                data = f.read()
    return result.ok, result.reason, data


CHAIN_REFUSAL_ATS = [0x0980DF, 0x0980F7, 0x098BBC, 0x0980DC]
E2E_BANKS = [0, 5, 0x0A, 0x0B, 0x12]


E2E_ATS = [0x008000, 0x058000, 0x0AB185, 0x0B8467, 0x128000, CHAIN_REFUSAL_ATS[0]]


@pytest.fixture(scope="module")
def end_to_end_runs(real_check, first_placed, early_end_to_end):
    ats = [_site(real_check, first_placed, b)[0] for b in E2E_BANKS]
    assert ats + CHAIN_REFUSAL_ATS[:1] == E2E_ATS
    return early_end_to_end


@pytest.fixture(scope="module")
def end_to_end(end_to_end_runs):
    return lambda at: end_to_end_runs[at].result()


@pytest.mark.parametrize("bank", E2E_BANKS)
def test_real_rom_fast_shift_matches_shift_build(real_check, first_placed, shifted, end_to_end, bank):
    ok, reason, data = end_to_end(_site(real_check, first_placed, bank)[0])
    assert ok, reason
    assert data == shifted(bank)


def test_classifier_flags_a_missed_word(rom, real_check, shifted, first_placed):
    built = bytearray(shifted(2))
    item = next(
        i for i in _word_items(real_check)
        if i[0] == "operand" and i[2] == 2 and i[3] == 2 and 0x10000 <= i[1] < 0x17000
        and int.from_bytes(rom[i[1]:i[1] + 2], "little") > 0x8100
    )
    built[item[1] + 1:item[1] + 3] = rom[item[1]:item[1] + 2]
    _, bad, _, missed = _classify(real_check, rom, bytes(built), first_placed[2])
    assert ("operand", item[1]) in missed and not bad


def test_classifier_flags_an_upload_entry_that_did_not_follow_the_insert(rom, real_check, shifted, first_placed):
    at, end, insert = _site(real_check, first_placed, 9)
    built = bytearray(shifted(9))
    q = snes_to_pc(_upload_entries(real_check)[0].at)
    built[q + 1:q + 3] = rom[q:q + 2]
    _, bad, _, missed = _classify(real_check, rom, bytes(built), at, end, insert)
    assert ("upload_offset", q) in missed and not bad


def test_classifier_flags_a_word_that_grew_toward_another_bank(rom, real_check, shifted, first_placed):
    built = bytearray(shifted(2))
    item = next(
        i for i in _word_items(real_check)
        if i[0] == "operand" and i[2] == 2 and i[3] == 3 and not 0x10000 <= i[1] < 0x18000
    )
    built[item[1]] += 1
    _, bad, _, _ = _classify(real_check, rom, bytes(built), first_placed[2])
    assert ("operand", item[1]) in bad


@pytest.mark.parametrize("bank", REFUSED_STAGE_BANKS)
def test_real_rom_stage_bank_without_free_space_is_refused(real_check, real_asm_lines, bank):
    assert shift_lines(real_asm_lines(bank), 1, True) is None


def test_real_rom_bank_six_is_refused_without_force(tmp_path, rom):
    from tools.check_build import ROOT

    out = tmp_path / "refused.sfc"
    result = shift_build(rom, ROOT, 0x06E3A0, str(out))
    assert not result.ok and "--force" in result.reason and "bank $06" in result.reason
    assert not out.exists()


def test_real_rom_shift_bank_0a_cascades_into_0b(rom, real_check, first_placed, shifted):
    at, end, insert = _site(real_check, first_placed, 0x0A)
    assert (at, end, insert) == (0x0AB185, snes_to_pc(0x0BFB71) + 1, 0x00)
    built = shifted(0x0A)
    assert len(built) == len(rom) and built[snes_to_pc(at)] == 0x00
    grown, bad, unexplained, missed = _classify(real_check, rom, built, at, end, insert)
    assert grown == {"upload_offset": 53} and not bad and not unexplained and not missed
    assert built[snes_to_pc(0x0B8000)] == rom[snes_to_pc(0x0AFFFF)]
    from tools.extract_assets import load_assets

    names = [a.name for a in load_assets(os.path.join(ROOT, "config", "assets.yaml"))]
    assert "spc_music_1a_part_0dc0_a" in names
    with open(os.path.join(ROOT, "assets", "spc_music_1a_part_0dc0_a.bin"), "rb") as f:
        assert f.read() == rom[snes_to_pc(0x0AFF19):snes_to_pc(0x0AFF19) + 231]


def test_bank_zero_tail_holding_its_own_padding_is_refused(tmp_path):
    rom = _bank_zero()
    rom = rom[:0x7FA8] + b"\xFF" * 20 + rom[0x7FA8 + 20:]
    rom, result, out = _run_bank_zero(tmp_path, rom)
    assert not result.ok and "free space" in result.reason and "tail" in result.reason
    assert not out.exists()


@pytest.fixture(scope="module")
def mark_check(real_check):
    from tools.emit import mark_checker
    from tools.extract_assets import load_assets
    from tools.spc_trace import load_spc_blocks

    return mark_checker(
        real_check.rom,
        real_check.codemap,
        real_check.symbols,
        load_assets(os.path.join(ROOT, "config", "assets.yaml")),
        load_spc_blocks(os.path.join(ROOT, "config", "spc.yaml")),
    )


def test_real_rom_upload_chain_refusal_goes_through_shift_build(end_to_end):
    ok, reason, data = end_to_end(CHAIN_REFUSAL_ATS[0])
    assert not ok and "inside spc upload chain spc_upload_00" in reason
    assert data is None


CHAIN_REFUSALS = [(at, "spc_upload_00") for at in CHAIN_REFUSAL_ATS] + [(0x0AFF06, "spc_upload_1a")]


@pytest.mark.parametrize("at,chain", CHAIN_REFUSALS)
def test_real_rom_insert_inside_an_upload_chain_is_refused(mark_check, at, chain):
    problem = mark_check(at)
    assert problem is not None and f"inside spc upload chain {chain}" in problem


def _synthetic(code, sites, pairs=(), m8=False, x8=False):
    from types import SimpleNamespace

    from tools.decode import decode
    from tools.hints import DataPointerPair

    rom = bytearray(0x30000)
    base = snes_to_pc(0x058000)
    rom[base:base + len(code)] = code
    instrs = {}
    offset = 0
    flags = [(m8, x8), (True, True), (True, True)]
    for index, size in enumerate(sizes_of(code)):
        addr = 0x058000 + offset
        instrs[addr] = decode(bytes(rom), base + offset, addr, *flags[min(index, 2)])
        offset += size
    codemap = SimpleNamespace(
        placed_instrs=lambda: instrs,
        tables={},
        data_tables=[],
        long_data_tables=[],
        code_pointer_sites={},
        data_pointer_sites=dict(sites),
        data_pointer_pair_sites={a: (0, "pair") for pair in pairs for a in pair},
        label_db=lambda addr: None,
    )
    hints = SimpleNamespace(
        code_pointer_halves=[],
        data_pointer_pairs=[DataPointerPair(lo, bank_at) for lo, bank_at in pairs],
        data_pointer_halves=[],
    )
    return SimpleNamespace(codemap=codemap, hints=hints, symbols=SimpleNamespace(rom={})), bytes(rom)


def sizes_of(code):
    return [3] if len(code) == 3 else [3, 2]


def _shifted_bytes(rom, at, end, patch):
    pc = snes_to_pc(at)
    built = bytearray(rom[:pc] + bytes([NOP]) + rom[pc:end - 1] + rom[end:])
    for q, value in patch.items():
        built[q] = value
    return bytes(built)


SITE_AT = 0x058010
SITE_PC = snes_to_pc(SITE_AT)
SITE_END = SITE_PC + 0x30


def test_classifier_explains_a_grown_data_pointer_immediate():
    fake, rom = _synthetic(b"\xA9\x20\x80", {0x058000: 0x058020})
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {snes_to_pc(0x058001): 0x21})
    grown, bad, unexplained, missed = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert grown == {"operand": 1} and not bad and not unexplained and not missed


def _long_table_fake(raw, record=False, size=0x30000):
    from types import SimpleNamespace

    from tools.hints import LongDataTable

    rom = bytearray(size)
    base = snes_to_pc(0x058000)
    rom[base:base + len(raw)] = raw
    codemap = SimpleNamespace(
        placed_instrs=lambda: {},
        tables={},
        data_tables=[],
        long_data_tables=[LongDataTable(0x058000, len(raw) // 3, record=record)],
        code_pointer_sites={},
        data_pointer_sites={},
        data_pointer_pair_sites={},
        label_db=lambda addr: None,
    )
    hints = SimpleNamespace(code_pointer_halves=[], data_pointer_pairs=[], data_pointer_halves=[])
    return SimpleNamespace(codemap=codemap, hints=hints, symbols=SimpleNamespace(rom={})), bytes(rom)


def test_classifier_explains_a_grown_long_table_word():
    fake, rom = _long_table_fake(b"\x20\x80\x85\x00\x90\x05")
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {snes_to_pc(0x058000): 0x21})
    grown, bad, unexplained, missed = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert grown == {"long_data_table": 1} and not bad and not unexplained and not missed


def test_classifier_flags_a_long_table_word_that_did_not_follow():
    fake, rom = _long_table_fake(b"\x20\x80\x85")
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {})
    _, bad, _, missed = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert ("long_data_table", snes_to_pc(0x058000)) in missed and not bad


def test_classifier_flags_a_long_table_word_that_grew_too_much():
    fake, rom = _long_table_fake(b"\x20\x80\x85")
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {snes_to_pc(0x058000): 0x22})
    _, bad, _, _ = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert ("long_data_table", snes_to_pc(0x058000)) in bad


def test_classifier_explains_a_long_record_word_that_crossed_a_bank():
    fake, rom = _long_table_fake(b"\xFF\xFF\x85", record=True, size=0x40000)
    built = _shifted_bytes(rom, SITE_AT, SITE_PC + 0x9000, {snes_to_pc(0x058000): 0x00, snes_to_pc(0x058001): 0x80, snes_to_pc(0x058002): 0x86})
    grown, bad, unexplained, missed = _classify(fake, rom, built, SITE_AT, SITE_PC + 0x9000)
    assert grown == {"long_record_pointer": 1} and not bad and not missed


def test_classifier_flags_a_long_record_word_that_did_not_follow():
    fake, rom = _long_table_fake(b"\x20\x80\x85", record=True)
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {})
    _, bad, _, missed = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert ("long_record_pointer", snes_to_pc(0x058000)) in missed and not bad


def test_classifier_flags_a_data_pointer_that_did_not_follow_the_insert():
    fake, rom = _synthetic(b"\xA9\x20\x80", {0x058000: 0x058020})
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {})
    _, bad, _, missed = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert ("operand", snes_to_pc(0x058001)) in missed and not bad


def test_classifier_flags_a_data_pointer_that_grew_too_much():
    fake, rom = _synthetic(b"\xA9\x20\x80", {0x058000: 0x058020})
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {snes_to_pc(0x058001): 0x22})
    _, bad, _, _ = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert ("operand", snes_to_pc(0x058001)) in bad


def test_classifier_leaves_a_data_pointer_outside_the_moved_range_alone():
    fake, rom = _synthetic(b"\xA9\x00\x81", {0x058000: 0x058100})
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {})
    grown, bad, unexplained, missed = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert not grown and not bad and not unexplained and not missed


def test_classifier_explains_a_grown_pea_data_pointer():
    fake, rom = _synthetic(b"\xF4\x20\x80", {0x058000: 0x058020})
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {snes_to_pc(0x058001): 0x21})
    grown, bad, unexplained, _ = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert grown == {"operand": 1} and not bad and not unexplained


PAIR_CODE = b"\xA2\x20\x80\xA9\x85"


def _pair_fake():
    return _synthetic(PAIR_CODE, {}, [(0x058000, 0x058003)], x8=False, m8=True)


def test_classifier_explains_a_pair_whose_lo_grew_and_bank_stayed():
    fake, rom = _pair_fake()
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {snes_to_pc(0x058001): 0x21})
    grown, bad, unexplained, missed = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert grown == {"data_pointer_pair": 1} and not bad and not unexplained and not missed


def test_classifier_flags_a_pair_that_did_not_follow_the_insert():
    fake, rom = _pair_fake()
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {})
    _, bad, _, missed = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert ("data_pointer_pair", snes_to_pc(0x058001)) in missed and not bad


def test_classifier_flags_a_pair_whose_bank_byte_changed():
    fake, rom = _pair_fake()
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {snes_to_pc(0x058001): 0x21, snes_to_pc(0x058004): 0x86})
    _, bad, _, _ = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert ("data_pointer_pair", snes_to_pc(0x058001)) in bad


def test_pair_outcome_covers_the_carry_at_a_bank_boundary():
    assert _pair_outcome(0xFFFF, 0x85, 0x8000, 0x86, True) == "explained"
    assert _pair_outcome(0xFFFF, 0x05, 0x8000, 0x06, True) == "explained"
    assert _pair_outcome(0xFFFF, 0x85, 0x8000, 0x06, True) == "bad"
    assert _pair_outcome(0xFFFF, 0x85, 0x8000, 0x85, True) == "bad"
    assert _pair_outcome(0x8020, 0x85, 0x8021, 0x85, True) == "explained"
    assert _pair_outcome(0x8020, 0x85, 0x8021, 0x86, True) == "bad"
    assert _pair_outcome(0x8020, 0x85, 0x8020, 0x85, True) == "missed"
    assert _pair_outcome(0x8020, 0x85, 0x8020, 0x85, False) == "clean"
    assert _pair_outcome(0x8020, 0x85, 0x8021, 0x85, False) == "bad"


UNREFERENCED_SET_STARTS = (0xA929, 0xAAC7, 0xAD65, 0xAF18, 0xB020, 0xB075)
ALLOWED_SET_START_COINCIDENCES = frozenset(
    ("db", a)
    for a in (
        0x0484B6, 0x048A50, 0x05A671, 0x05A819, 0x05AB2F, 0x05AB34, 0x05ACDB, 0x05ACE0, 0x05ACE5,
        0x05ACEA, 0x05AD2B, 0x05AD30, 0x05AD35, 0x05AD3A, 0x05C0A5, 0x05C35F, 0x05C43F, 0x05CC25,
        0x05D8B3, 0x05EEC9, 0x0682EC, 0x06992E, 0x06BBFE, 0x0DC935, 0x0DC9CE, 0x0EB206, 0x0EB20A, 0x0FAD2D, 0x0FADF6,
    )
)
DB_BYTES = re.compile(r"\$([0-9A-Fa-f]{2})")
DB_TOKEN = re.compile(r"\$[0-9A-Fa-f]{2}")
LABEL_LINE = re.compile(r"^[A-Za-z_]\w*:$")


def _untyped_db_runs(real_check, bank):
    from tools.spc_trace import load_spc_blocks

    lengths = {
        "spc_block_" + b.name: b.length
        for b in load_spc_blocks(os.path.join(ROOT, "config", "spc.yaml"))
    }
    placed = real_check.codemap.placed_instrs()
    instrs = sorted(a for a in placed if a >> 16 == bank)
    lines = asm_lines(bank)
    pos = bank << 16 | 0x8000
    runs = []
    index = 0
    in_spc = False
    last = None
    for line in lines:
        if line.startswith("org "):
            continue
        if LABEL_LINE.match(line):
            last = line[:-1]
            continue
        if line.startswith("arch spc700"):
            in_spc = True
            pos += lengths[last]
            continue
        if line.startswith("arch 65816"):
            in_spc = False
            continue
        if in_spc or line.startswith(("base ", "pushpc", "pullpc")):
            continue
        if line.startswith("db "):
            tokens = [t.strip() for t in line[3:].split(",")]
            if all(DB_TOKEN.fullmatch(t) for t in tokens):
                runs.append((pos, [int(t[1:], 16) for t in tokens]))
            pos += len(tokens)
        elif line.startswith("dw "):
            pos += 2 * (line.count(",") + 1)
        elif line.startswith("dl "):
            pos += 3 * (line.count(",") + 1)
        elif line.startswith("incbin"):
            name = re.search(r'"(.*)"', line).group(1)
            pos += os.path.getsize(os.path.join(ROOT, "asm", name))
        else:
            assert instrs[index] == pos, (hex(pos), line)
            pos += placed[instrs[index]].size
            index += 1
    assert pos == (bank << 16) + 0x10000
    return runs


def _payload_ranges():
    from tools.spc_trace import load_spc_blocks

    blocks = load_spc_blocks(os.path.join(ROOT, "config", "spc.yaml"))
    return [(snes_to_pc(b.start), snes_to_pc(b.start) + b.length) for b in blocks if b.kind != "driver"]


def _db_bytes(runs, ranges):
    byte = {}
    for start, values in runs:
        for i, value in enumerate(values):
            pc = snes_to_pc(start + i)
            if any(lo <= pc < hi for lo, hi in ranges):
                continue
            byte[start + i] = value
    return byte


def test_db_bytes_skips_spc_payload_ranges():
    runs = [(0x018000, [0x12, 0x34, 0x56, 0x78])]
    pc = snes_to_pc(0x018002)
    assert _db_bytes(runs, [(pc, pc + 2)]) == {0x018000: 0x12, 0x018001: 0x34}
    assert _db_bytes(runs, []) == {0x018000 + i: v for i, v in enumerate([0x12, 0x34, 0x56, 0x78])}


def _untyped_words(real_check):
    cm = real_check.codemap
    words = []
    ranges = _payload_ranges()
    for bank in range(0x10):
        byte = _db_bytes(_untyped_db_runs(real_check, bank), ranges)
        for a in byte:
            if a + 1 in byte:
                words.append(("db", a, byte[a] | byte[a + 1] << 8))
    typed = set(cm.code_pointer_sites) | set(cm.data_pointer_sites) | set(cm.data_pointer_pair_sites)
    for a, instr in cm.placed_instrs().items():
        if a >> 16 > 0x0F or a in typed:
            continue
        if instr.size == 3 and (instr.mode in ("immediate_m", "immediate_x") or instr.opcode == 0xF4):
            words.append(("imm", a, instr.operand))
    return words


def _sprite_set_starts(real_check):
    starts = set(UNREFERENCED_SET_STARTS)
    starts.update(a & 0xFFFF for a, n in real_check.symbols.rom.items() if n.startswith("sprite_set_") and a >> 16 == 5)
    for site in real_check.hints.data_pointers:
        if site.bank & 0x7F != 5:
            continue
        pc = snes_to_pc(site.at)
        starts.add(real_check.rom[pc + 1] | real_check.rom[pc + 2] << 8)
    for half in real_check.hints.data_pointer_halves:
        if half.bank & 0x7F == 5:
            starts.add(real_check.rom[snes_to_pc(half.hi) + 1] << 8 | real_check.rom[snes_to_pc(half.lo) + 1])
    return starts


@pytest.fixture(scope="module")
def untyped_words(real_check):
    future = EARLY.get("untyped_words")
    return future.result() if future else _untyped_words(real_check)


@pytest.fixture(scope="module")
def sprite_set_starts(real_check):
    return _sprite_set_starts(real_check)


def test_real_rom_no_untyped_word_equals_a_bank_five_sprite_set_start(sprite_set_starts, untyped_words):
    starts = sprite_set_starts
    assert len(starts) == 33
    found = {(kind, a) for kind, a, value in untyped_words if value in starts}
    assert found - ALLOWED_SET_START_COINCIDENCES == set()
    assert ALLOWED_SET_START_COINCIDENCES - found == set()


HALF_LOADS = {"LDA": "A", "LDX": "X", "LDY": "Y"}
HALF_STORES = {"STA": "A", "STX": "X", "STY": "Y"}
HALF_LOOKAHEAD = 6
HALF_SPAN = 40


def _immediate_half_stores(placed, bank_instrs):
    stores = []
    for k, a in enumerate(bank_instrs):
        instr = placed[a]
        register = HALF_LOADS.get(instr.mnemonic)
        if register is None or instr.size != 2 or not instr.mode.startswith("immediate"):
            continue
        for b in bank_instrs[k + 1:k + 1 + HALF_LOOKAHEAD]:
            nxt = placed[b]
            if HALF_STORES.get(nxt.mnemonic) == register and nxt.operand is not None and "immediate" not in nxt.mode:
                stores.append((a, instr.operand, nxt.mode, nxt.operand))
                break
            if HALF_LOADS.get(nxt.mnemonic) == register or nxt.mnemonic in ("JSR", "JSL", "RTS", "RTL", "JMP", "BRA"):
                break
    return stores


def _xba_halves(placed, bank_instrs):
    pairs = []
    for k in range(len(bank_instrs) - 2):
        first, mid, second = (placed[a] for a in bank_instrs[k:k + 3])
        if (
            first.mnemonic == "LDA" and first.size == 2 and first.mode.startswith("immediate")
            and mid.mnemonic == "XBA"
            and second.mnemonic == "LDA" and second.size == 2 and second.mode.startswith("immediate")
        ):
            pairs.append((bank_instrs[k], bank_instrs[k + 2], first.operand << 8 | second.operand))
    return pairs


def _half_pairs(real_check, starts):
    placed = real_check.codemap.placed_instrs()
    by_bank = {}
    for a in sorted(placed):
        by_bank.setdefault(a >> 16, []).append(a)
    found = set()
    for bank, instrs in by_bank.items():
        stores = _immediate_half_stores(placed, instrs)
        for lo, lo_value, mode, dst in stores:
            for hi, hi_value, mode2, dst2 in stores:
                if hi != lo and abs(hi - lo) < HALF_SPAN and mode2 == mode and dst2 == dst + 1:
                    if (hi_value << 8 | lo_value) in starts:
                        found.add((hi, lo))
        for hi, lo, value in _xba_halves(placed, instrs):
            if value in starts:
                found.add((hi, lo))
    return found


def _offset_table_set_starts(real_check):
    return {
        canonical(t.base) & 0xFFFF
        for t in real_check.hints.offset_tables
        if t.note.startswith("sprite_set_") and canonical(t.base) >> 16 == 5
    }


def test_real_rom_every_bank_five_sprite_set_half_pair_is_typed(real_check, sprite_set_starts):
    typed = {(canonical(h.hi), canonical(h.lo)) for h in real_check.hints.data_pointer_halves if h.bank & 0x7F == 5}
    table_starts = _offset_table_set_starts(real_check)
    assert len(table_starts) == 32
    found = _half_pairs(real_check, table_starts | sprite_set_starts)
    assert len(found) == 6
    assert found == typed, sorted(f"{hi:06X}/{lo:06X}" for hi, lo in found ^ typed)


BANK_SIX_AT = 0x06E3A0
BANK_SIX_STALE = (0x00B171, 0x00B175, 0x00B275, 0x00B284, 0x00B289, 0x00B395)
BANK_SIX_BASE_IMMEDIATE = 0x00B175
RAW_REF_TARGET_BANKS = {
    site: 0x06
    for site in (
        0x00B0AE, 0x00B0B5, 0x00B0BB, 0x00B0CE, 0x00B0D3, 0x00B0DB, 0x00B0DF, 0x00B0E4, 0x00B171, 0x00B275, 0x00B284,
        0x00B289, 0x00B395, 0x00B44D, 0x00B454, 0x00B458, 0x00B498, 0x00B49E, 0x00B4B1, 0x00B4C8, 0x028021, 0x028026,
    )
}


def _stale_references(real_check, rom, built, at, banks=RAW_REF_TARGET_BANKS):
    pc = snes_to_pc(at)
    end = _run_end(real_check, at >> 16)
    low = at & 0xFFFF
    placed = real_check.codemap.placed_instrs()

    def moved(q):
        return q + 1 if pc <= q < end - 1 else q

    stale = set()
    for site in real_check.emitted.raw_data_ref_sites:
        q = snes_to_pc(site) + 1
        value = int.from_bytes(rom[q:q + 2], "little")
        if banks.get(site) == at >> 16 and value >= low and built[moved(q):moved(q) + 2] == rom[q:q + 2]:
            stale.add(site)
    q = snes_to_pc(BANK_SIX_BASE_IMMEDIATE) + 1
    assert placed[BANK_SIX_BASE_IMMEDIATE].mode == "immediate_m"
    assert int.from_bytes(rom[q:q + 2], "little") == 0xF1B7
    assert built[moved(q):moved(q) + 2] == rom[q:q + 2]
    stale.add(BANK_SIX_BASE_IMMEDIATE)
    return stale


def test_real_rom_forced_shift_bank_six(rom, real_check, shifted):
    built = shifted(6)
    assert len(built) == len(rom)
    assert built[snes_to_pc(BANK_SIX_AT)] == NOP
    grown, bad, unexplained, missed = _classify(real_check, rom, built, BANK_SIX_AT)
    assert not bad, bad[:10]
    assert not unexplained, [hex(p) for p in unexplained[:20]]
    assert not missed, [(k, hex(q)) for k, q in missed[:10]]
    assert grown == {"operand": 157, "data_table": 238}
    assert set(real_check.emitted.raw_data_ref_sites) == set(RAW_REF_TARGET_BANKS)
    stale = _stale_references(real_check, rom, built, BANK_SIX_AT)
    assert sorted(stale) == list(BANK_SIX_STALE)


def test_real_rom_forced_shift_bank_six_at_its_start(rom, real_check, shifted):
    built = shifted(BANK_SIX_START_AT)
    assert len(built) == len(rom)
    assert built[snes_to_pc(BANK_SIX_START_AT)] == 0x00
    grown, bad, unexplained, missed = _classify(real_check, rom, built, BANK_SIX_START_AT, insert=0x00)
    assert not bad, bad[:10]
    assert not unexplained, [hex(p) for p in unexplained[:20]]
    assert grown == {"operand": 817, "data_table": 369, "data_pointer_halves": 1}
    assert missed == []
    stale = _stale_references(real_check, rom, built, BANK_SIX_START_AT)
    assert stale == set(RAW_REF_TARGET_BANKS) | {BANK_SIX_BASE_IMMEDIATE}


def test_stale_references_notice_a_raw_ref_that_followed_the_insert(real_check, rom, shifted):
    built = bytearray(shifted(6))
    site = snes_to_pc(0x00B395) + 1
    built[site:site + 2] = (int.from_bytes(rom[site:site + 2], "little") + 1).to_bytes(2, "little")
    stale = _stale_references(real_check, rom, bytes(built), BANK_SIX_AT)
    assert 0x00B395 not in stale


def test_stale_references_skip_a_raw_ref_into_another_bank(real_check, rom, shifted):
    banks = dict(RAW_REF_TARGET_BANKS)
    banks[0x00B395] = 0x07
    stale = _stale_references(real_check, rom, shifted(6), BANK_SIX_AT, banks)
    assert 0x00B395 not in stale and 0x00B171 in stale


BANK_SIX_LOW = 0xE3A0
BANK_SIX_LAST_START = 0xF6FB
BANK_SIX_EXTRA_STARTS = (0xF1B7, 0xF6F7, 0xF6F9, 0xF6FB)
BANK_SIX_REFERENCE = re.compile(r"(?:data|code)_06([0-9A-F]{4})")
BANK_SIX_ALLOWED_RANGES = (
    ("sprite builder banks", 0x0D0000, 0x100000, None),
    ("sample bank", 0x0C0000, 0x0D0000, None),
    ("bank 5 palettes", 0x05B700, 0x05FFA0, None),
    ("bank 5 frame bank and last bytes", 0x05A597, 0x05B382, 0xE47F),
    ("unreached fragment $00:E2CB", 0x00E2CB, 0x00E3A8, None),
    ("dead code $02:FCED", 0x02FCED, 0x02FD09, None),
    ("dead code $02:FD92", 0x02FD92, 0x02FD9F, None),
    ("unreached block $04:833D", 0x04833D, 0x048EEA, None),
)
BANK_SIX_ALLOWED_WORDS = frozenset(
    ("db", a) for a in (0x068ADF, 0x068B5D, 0x06CCD2, 0x06CD5B, 0x06CFCC)
)
BANK_SIX_OPEN_BLOCKERS = frozenset({("imm", 0x00B175)})


def _bank_six_starts(real_check, real_asm_lines):
    found = set()
    for bank in range(0x10):
        for line in real_asm_lines(bank):
            if line.startswith(("dw ", "dl ", "db ")) or line.endswith(":"):
                continue
            for match in BANK_SIX_REFERENCE.finditer(line):
                found.add(int(match.group(1), 16))
    found.update(a & 0xFFFF for a, n in real_check.symbols.rom.items() if a >> 16 == 6)
    q = snes_to_pc(0x06E4E2)
    found.update(real_check.rom[q + 2 * i] | real_check.rom[q + 2 * i + 1] << 8 for i in range(13))
    found.update(BANK_SIX_EXTRA_STARTS)
    return {a for a in found if BANK_SIX_LOW <= a <= BANK_SIX_LAST_START}


def _bank_six_allowed(kind, a, value):
    for name, lo, hi, only in BANK_SIX_ALLOWED_RANGES:
        if lo <= a < hi and (only is None or value == only):
            return name
    return "word" if (kind, a) in BANK_SIX_ALLOWED_WORDS else None


def test_real_rom_no_untyped_word_equals_a_bank_six_structure_start(real_check, real_asm_lines, untyped_words):
    starts = _bank_six_starts(real_check, real_asm_lines)
    assert len(starts) == 59
    found = {(kind, a, value) for kind, a, value in untyped_words if value in starts}
    assert len(found) == 151
    used = {name: 0 for name, *_ in BANK_SIX_ALLOWED_RANGES}
    used["word"] = 0
    open_words = set()
    for kind, a, value in found:
        name = _bank_six_allowed(kind, a, value)
        if name is None:
            open_words.add((kind, a))
        else:
            used[name] += 1
    assert open_words == BANK_SIX_OPEN_BLOCKERS
    assert all(used.values()), used
    assert used["word"] == len(BANK_SIX_ALLOWED_WORDS)


def _data_halves_fake(hi, lo):
    from types import SimpleNamespace

    from tools.decode import decode
    from tools.hints import DataPointerHalves

    rom = bytearray(0x30000)
    base = snes_to_pc(0x058000)
    rom[base:base + 4] = bytes([0xA9, hi, 0xA9, lo])
    instrs = {a: decode(bytes(rom), snes_to_pc(a), a, True, True) for a in (0x058000, 0x058002)}
    codemap = SimpleNamespace(
        placed_instrs=lambda: instrs,
        tables={},
        data_tables=[],
        long_data_tables=[],
        code_pointer_sites={},
        data_pointer_sites={},
        data_pointer_pair_sites={},
        label_db=lambda addr: None,
    )
    hints = SimpleNamespace(
        code_pointer_halves=[],
        data_pointer_pairs=[],
        data_pointer_halves=[DataPointerHalves(0x058000, 0x058002, 0x85)],
    )
    return SimpleNamespace(codemap=codemap, hints=hints, symbols=SimpleNamespace(rom={})), bytes(rom)


def test_classifier_explains_grown_data_pointer_halves():
    fake, rom = _data_halves_fake(0x80, 0x2F)
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {snes_to_pc(0x058003): 0x30})
    grown, bad, unexplained, missed = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert grown == {"data_pointer_halves": 1} and not bad and not unexplained and not missed


def test_classifier_explains_data_pointer_halves_with_a_carry():
    fake, rom = _data_halves_fake(0x80, 0xFF)
    at, end = 0x0580F0, snes_to_pc(0x0580F0) + 0x30
    built = _shifted_bytes(rom, at, end, {snes_to_pc(0x058001): 0x81, snes_to_pc(0x058003): 0x00})
    grown, bad, unexplained, missed = _classify(fake, rom, built, at, end)
    assert grown == {"data_pointer_halves": 1} and not bad and not unexplained and not missed


def test_classifier_flags_data_pointer_halves_that_did_not_follow():
    fake, rom = _data_halves_fake(0x80, 0x2F)
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {})
    _, bad, _, missed = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert ("data_pointer_halves", snes_to_pc(0x058001)) in missed and not bad


def test_classifier_flags_data_pointer_halves_that_grew_too_much():
    fake, rom = _data_halves_fake(0x80, 0x2F)
    built = _shifted_bytes(rom, SITE_AT, SITE_END, {snes_to_pc(0x058003): 0x31})
    _, bad, unexplained, _ = _classify(fake, rom, built, SITE_AT, SITE_END)
    assert ("data_pointer_halves", snes_to_pc(0x058001)) in bad


def _offset_root(tmp_path, offsets):
    root = tmp_path / "root"
    _root(tmp_path)
    with open(root / "config" / "hints.yaml", "a", encoding="utf-8") as f:
        f.write(offsets)
    return str(root)


OFFSET_RANGE = 'offset_tables:\n  - {base: "$01:8000", end: "$01:8004", note: demo_offsets}\n'


def _run_offsets(tmp_path, at, force=False):
    rom = make_rom(_chunks())
    out = tmp_path / "out.sfc"
    root = _offset_root(tmp_path, OFFSET_RANGE)
    return shift_build(rom, root, at, str(out), force), out


def test_insert_inside_offset_table_is_refused(tmp_path):
    result, out = _run_offsets(tmp_path, 0x018004)
    assert not result.ok and "inside offset table demo_offsets ($01:8000-$01:8004)" in result.reason
    assert "--force" in result.reason and not out.exists()


def test_insert_just_after_base_is_refused(tmp_path):
    result, out = _run_offsets(tmp_path, 0x018001)
    assert not result.ok and "inside offset table demo_offsets" in result.reason


def test_insert_at_base_is_allowed(tmp_path):
    result, out = _run_offsets(tmp_path, 0x018000)
    assert result.ok, result.reason


def test_insert_after_end_is_allowed(tmp_path):
    result, out = _run_offsets(tmp_path, 0x018006)
    assert result.ok, result.reason


def test_insert_inside_offset_table_before_tracing(tmp_path, monkeypatch):
    monkeypatch.setattr("tools.shift_build.trace_project", lambda *a: (_ for _ in ()).throw(AssertionError("traced")))
    result, out = _run_offsets(tmp_path, 0x018004)
    assert not result.ok and "offset table" in result.reason


def test_force_overrides_offset_table_refusal(tmp_path):
    result, out = _run_offsets(tmp_path, 0x018004, force=True)
    assert result.ok, result.reason


def test_mirror_bank_address_is_refused_inside_offset_table(tmp_path):
    result, out = _run_offsets(tmp_path, 0x818004)
    assert not result.ok and "offset table" in result.reason


BANK_SIX_OFFSET_NOTES = {
    "stage_vram_upload_offsets",
    "weapon_palette_offsets",
    "stage_gfx_load_offsets",
    "damage_table_offsets",
    "graphics_set_offsets",
}
PALETTE_CYCLE_TABLE = 0x058022
PALETTE_CYCLE_COUNT = 30
DAMAGE_TABLE_WORDS = 20
DAMAGE_ROW = 30


def test_real_rom_every_offset_table_refuses_an_insert_after_its_base(tmp_path, rom, sprite_set_starts):
    from tools.hints import load_project_hints

    hints = load_project_hints(ROOT)
    tables = hints.offset_tables
    bank_five = set(_bank_five_offset_ends(rom, sprite_set_starts))
    animation = set(_sprite_animation_offset_ends(rom))
    assert {t.note for t in tables} == BANK_SIX_OFFSET_NOTES | bank_five | animation
    for table in tables:
        assert f"inside offset table {table.note} " in offset_table_refusal(hints, canonical(table.base) + 1)
        assert offset_table_refusal(hints, canonical(table.base)) is None
        assert offset_table_refusal(hints, canonical(table.end) + 1) is None
    first = next(t for t in tables if t.note in BANK_SIX_OFFSET_NOTES)
    out = tmp_path / f"{first.note}.sfc"
    result = shift_build(rom, ROOT, canonical(first.base) + 1, str(out))
    assert not result.ok and f"inside offset table {first.note}" in result.reason
    assert not out.exists()


def test_real_rom_bank_five_refuses_an_insert_inside_a_sprite_set(tmp_path, rom):
    out = tmp_path / "a600.sfc"
    result = shift_build(rom, ROOT, 0x05A600, str(out))
    assert not result.ok and "inside offset table sprite_set_a597" in result.reason
    assert not out.exists()


def _walker(rom):
    def byte(a):
        return rom[snes_to_pc(a)]

    def word(a):
        return byte(a) | byte(a + 1) << 8

    def offsets(base, at, count=None):
        values = []
        limit = None
        while (len(values) < count) if count else (limit is None or at + 2 * len(values) < limit):
            values.append(word(at + 2 * len(values)))
            limit = base + min(values)
        return values

    return byte, word, offsets


def _bank_six_offset_ends(rom):
    byte, word, offsets = _walker(rom)

    def zero_size_word(a):
        while word(a):
            a += 9
        return a + 1

    def ffff_end(a):
        while word(a) != 0xFFFF:
            a += 3
        return a + 1

    def ff_end(a):
        while byte(a) != 0xFF:
            a += 6
        return a

    def graphics_set(a):
        while True:
            if byte(a) == 0xFF:
                a += 1
            elif byte(a) == 0 or byte(a + 1) & 0x80:
                return a + (byte(a) != 0)
            else:
                a += 2

    def two_levels(base, record):
        first = offsets(base, base)
        second = offsets(base, base + min(first))
        return base, max(record(base + v) for v in second)

    damage = 0x06EF37
    return {
        "stage_vram_upload_offsets": two_levels(0x06A1D5, zero_size_word),
        "weapon_palette_offsets": two_levels(0x06A260, ffff_end),
        "stage_gfx_load_offsets": two_levels(0x06ACEE, ff_end),
        "damage_table_offsets": (damage, damage + max(offsets(damage, damage, DAMAGE_TABLE_WORDS)) + DAMAGE_ROW - 1),
        "graphics_set_offsets": (0x06F1B7, max(graphics_set(0x06F1B7 + v) for v in offsets(0x06F1B7, 0x06F1B7))),
    }


def _bank_five_offset_ends(rom, starts):
    byte, word, offsets = _walker(rom)

    def frame(a):
        if byte(a) == 0:
            return a
        while not byte(a + 4) & 0x80:
            a += 5
            if a > 0x05FFFA:
                return None
        return a + 4

    def sprite_set(base):
        frames = [base + v for v in offsets(base, base)]
        if max(frames) > 0x05FFFF:
            return None
        lasts = [frame(f) for f in frames]
        return None if None in lasts else max(lasts)

    ends = {}
    referenced = starts - set(UNREFERENCED_SET_STARTS)
    ordered = sorted(starts)
    last = None
    for low, high in zip(ordered, ordered[1:] + [None]):
        base = 0x050000 | low
        end = sprite_set(base)
        if low in referenced:
            following = min(
                (v for v in starts if v > low and (v in referenced or sprite_set(0x050000 | v) is not None)),
                default=None,
            )
            assert end is not None and end < (0x050000 | following if following else 0x05B382)
        else:
            end = max(end or 0, (0x050000 | high) - 1)
        if last and base <= ends[last][1]:
            ends[last] = (ends[last][0], max(ends[last][1], end))
            continue
        last = f"sprite_set_{low:04x}"
        ends[last] = (base, end)
    records = {0x050000 | word(PALETTE_CYCLE_TABLE + 2 * i) for i in range(PALETTE_CYCLE_COUNT)}
    lasts = []
    for record in records:
        a = record + 1
        while byte(a):
            a += 3
        assert record < 0x050000 | (a + 1 + word(a + 1)) & 0xFFFF <= a
        lasts.append(a + 2)
    ends["palette_cycle_records"] = (min(records), max(lasts))
    return ends


SPRITE_ANIM_TABLE = 0x2FA000
SPRITE_ANIM_COUNT = 176
SPRITE_ANIM_UNREFERENCED = 0x2FAEE3


def _sprite_animation_offset_ends(rom):
    byte, word, offsets = _walker(rom)

    def last_byte(a):
        while not byte(a + 1) & 0x80:
            a += 3
        return a + 4

    starts = {0x2F0000 | word(SPRITE_ANIM_TABLE + 3 * i) for i in range(SPRITE_ANIM_COUNT)}
    starts.add(SPRITE_ANIM_UNREFERENCED)
    ends = {}
    for base in starts:
        targets = [base + v for v in offsets(base, base)]
        ends[f"sprite_anim_{base & 0xFFFF:04x}"] = (base, max(last_byte(t) for t in targets))
    return ends


def test_real_rom_offset_table_ends_are_walked_from_the_rom(rom, real_check, sprite_set_starts):
    from tools.hints import load_project_hints

    hinted = {t.note: (canonical(t.base), canonical(t.end)) for t in load_project_hints(ROOT).offset_tables}
    walked = (
        _bank_six_offset_ends(rom)
        | _bank_five_offset_ends(rom, sprite_set_starts)
        | _sprite_animation_offset_ends(rom)
    )
    assert len(walked) == 196
    assert hinted == walked


def test_refused_mark_skips_bank_emission(tmp_path, monkeypatch):
    import tools.shift_build as sb

    emitted_banks = []
    real = sb.emit

    def spy(*args, **kwargs):
        emitted_banks.append(args)
        return real(*args, **kwargs)

    monkeypatch.setattr(sb, "emit", spy)
    rom, result, out = _run_data(tmp_path, at=0x018042)
    assert not result.ok and "inside table" in result.reason
    assert emitted_banks == []


def test_real_rom_insert_after_the_removed_padding_byte_is_refused(real_check, real_asm_lines):
    lines = real_asm_lines(0x12)
    index = lines.index("stage_02_layer2_screens:")
    assert shift_lines(lines, index, True) is None


def test_classifier_refuses_a_three_byte_word_that_would_wrap_into_a_bank_start_at_zero():
    fake, rom = _long_table_fake(b"\xFF\xFF\x05", record=True, size=0x40000)
    new = {snes_to_pc(0x058000): 0x00, snes_to_pc(0x058001): 0x00, snes_to_pc(0x058002): 0x06}
    built = _shifted_bytes(rom, SITE_AT, SITE_PC + 0x9000, new)
    _, bad, _, _ = _classify(fake, rom, built, SITE_AT, SITE_PC + 0x9000)
    assert ("long_record_pointer", snes_to_pc(0x058000)) in bad


def test_crossing_asset_accepts_a_layout_part():
    from tools.shift_build import crossing_asset
    from tools.spc_trace import SpcBlock

    lines = ["org $0A8000", "db $01", 'incbin "../assets/spc_m_track_0E10_a.bin"']
    next_lines = ["org $0B8000", 'incbin "../assets/spc_m_track_0E10_b.bin"']
    blocks = [SpcBlock("spc_m", 0x0AFF09, 0x0DB0, 0x600, "music")]
    assert crossing_asset(lines, next_lines, blocks, []) == ("spc_m_track_0E10_a", "spc_m_track_0E10_b")
    assert crossing_asset(lines, next_lines, [SpcBlock("spc_q", 0x0AFF09, 0x0DB0, 0x600, "music")], []) is None
    assert crossing_asset(lines, next_lines, [SpcBlock("spc_m", 0x0AFF09, 0x0DB0, 0x600, "driver")], []) is None


def test_crossing_asset_refuses_a_name_that_is_not_a_planned_asset():
    from tools.shift_build import crossing_asset
    from tools.spc_trace import SpcBlock

    blocks = [SpcBlock("spc_m", 0x0AFF09, 0x0DB0, 0x600, "music")]
    lines = ["org $0A8000", 'incbin "../assets/spc_m_extra_a.bin"']
    next_lines = ["org $0B8000", 'incbin "../assets/spc_m_extra_b.bin"']
    assert crossing_asset(lines, next_lines, blocks, []) is None


CHAIN_AT = DATA_AT + 2
CHAIN_ASSETS = (
    ("gfx_0c_a", 0x01FF00, 256),
    ("gfx_0c_b", 0x028000, 16),
    ("gfx_0d_a", 0x02FF00, 256),
    ("gfx_0d_b", 0x038000, 16),
)


def _chain_chunks(second=True, padding=True):
    stream = bytes(i % 250 + 1 for i in range(272))
    bank_two = stream[256:] + b"\x55" * (0x7F00 - 16) + (stream[:256] if second else b"\x55" * 256)
    tail = b"\xFF" * 32 if padding else b"\x55" * 32
    bank_three = (stream[256:] if second else b"\x55" * 16) + b"\x55" * (0x8000 - 48) + tail
    return {0x01FF00: stream[:256], 0x028000: bank_two, 0x038000: bank_three}


def _run_chain(tmp_path, second=True, padding=True, at=CHAIN_AT, force=False, tables=()):
    root = _root(tmp_path)
    if tables:
        with open(os.path.join(root, "config", "hints.yaml"), "a") as f:
            f.write("offset_tables:\n" + "".join(f'  - {{base: "{b}", end: "{e}", note: demo_offsets}}\n' for b, e in tables))
    names = CHAIN_ASSETS if second else CHAIN_ASSETS[:2]
    (tmp_path / "root" / "config" / "assets.yaml").write_text(
        "".join(f'- {{name: {n}, start: "${s >> 16:02X}:{s & 0xFFFF:04X}", length: {size}, kind: gfx_compressed}}\n' for n, s, size in names)
    )
    rom = make_rom(_data_chunks(_chain_chunks(second, padding)))
    out = tmp_path / "out.sfc"
    return rom, shift_build(rom, root, at, str(out), force), out


def test_cascade_passes_through_a_bank_that_ends_in_a_crossing_stream(tmp_path):
    rom, result, out = _run_chain(tmp_path)
    assert result.ok, result.reason
    built = out.read_bytes()
    pc = snes_to_pc(CHAIN_AT)
    pad = snes_to_pc(0x03FFFF)
    assert len(built) == len(rom)
    assert built[0x8000:] == (rom[:pc] + b"\x00" + rom[pc:pad] + rom[pad + 1:])[0x8000:]
    assert built[snes_to_pc(0x028000)] == rom[snes_to_pc(0x028000) - 1]
    assert built[snes_to_pc(0x038000)] == rom[snes_to_pc(0x038000) - 1]


def test_cascade_refused_when_a_middle_bank_ends_in_plain_data(tmp_path):
    rom, result, out = _run_chain(tmp_path, second=False)
    assert not result.ok and "stops at bank $02" in result.reason
    assert "cascade from bank $01 stops at bank $02: its last bytes are not a bank-crossing asset" in result.reason
    assert not out.exists()


def test_cascade_refused_when_no_bank_in_the_chain_has_a_free_byte(tmp_path):
    rom, result, out = _run_chain(tmp_path, padding=False)
    assert not result.ok and "found no free byte by bank $03" in result.reason
    assert "cascade from bank $01 found no free byte by bank $03" in result.reason
    assert not out.exists()


def test_crossing_asset_accepts_only_upload_parts_and_compressed_streams():
    from tools.extract_assets import Asset
    from tools.shift_build import crossing_asset
    from tools.spc_trace import SpcBlock

    def pair(stem):
        lines = ["org $018000", "db $01", f"{stem}:", f'incbin "../assets/{stem}_a.bin"']
        next_lines = ["org $028000", f"{stem}_b:", f'incbin "../assets/{stem}_b.bin"', "db $02"]
        return lines, next_lines

    assets = [
        Asset("gfx_0d_a", 0x01FFFE, 2, "gfx_compressed"),
        Asset("gfx_0d_b", 0x028000, 2, "gfx_compressed"),
        Asset("tiles_a", 0x01FFFE, 2, "gfx_tiles"),
        Asset("tiles_b", 0x028000, 2, "gfx_tiles"),
    ]
    blocks = [SpcBlock("x", 0x01FFFE, 0x0DB0, 4, "music"), SpcBlock("drv", 0x01FFFE, 0x0200, 4, "driver")]
    lines_gfx, next_gfx = pair("gfx_0d")
    lines_tiles, next_lines = pair("tiles")
    lines_x, next_x = pair("x")
    lines_drv, next_drv = pair("drv")
    assert crossing_asset(lines_gfx, next_gfx, blocks, assets) == ("gfx_0d_a", "gfx_0d_b")
    assert crossing_asset(lines_x, next_x, blocks, assets) == ("x_a", "x_b")
    assert crossing_asset(lines_drv, next_drv, blocks, assets) is None
    assert crossing_asset(lines_gfx, next_gfx, blocks, assets[:1]) is None
    assert crossing_asset(lines_tiles, next_lines, blocks, assets) is None


def test_cascade_chain_moves_one_byte_per_hop_and_stops_at_the_first_free_bank():
    from tools.shift_build import cascade_chain

    one = ["org $018000", "db $01", 'incbin "../assets/p_a.bin"']
    two = ["org $028000", 'incbin "../assets/p_b.bin"', 'incbin "../assets/q_a.bin"']
    three = ["org $038000", 'incbin "../assets/q_b.bin"'] + ["db " + ",".join(["$FF"] * 16)] * 2
    four = ["org $048000"] + ["db " + ",".join(["$FF"] * 16)] * 2
    parts = [(b"\x0A\x0B", b"\x0C"), (b"\x1A\x1B", b"\x1C"), (b"\x2A\x2B", b"\x2C")]
    chain = cascade_chain([one, two, three, four], 1, parts)
    assert chain.files == {
        "bank_01.asm": ["org $018000", "db $00", "db $01", 'incbin "../assets/p_a.bin"'],
        "bank_02.asm": two,
        "bank_03.asm": three[:3] + ["db " + ",".join(["$FF"] * 15)],
    }
    assert chain.assets == {"p_a": b"\x0A", "p_b": b"\x0B\x0C", "q_a": b"\x1A", "q_b": b"\x1B\x1C"}
    assert cascade_chain([one, two], 1, parts[:1]) is None
    assert cascade_chain([one, two, three], 1, [parts[0], (b"\x1A", b"\x1C")]) is None


def test_insert_at_the_start_of_a_b_part_is_refused(tmp_path):
    rom, result, out = _run_chain(tmp_path, at=0x038000)
    assert not result.ok and "inside bank-crossing asset gfx_0d" in result.reason
    assert not out.exists()


def test_real_rom_insert_at_the_start_of_a_gfx_b_part_is_refused(mark_check):
    assert mark_check(0x2A8000) == "inside bank-crossing asset gfx_9a"
    assert mark_check(0x1B8000) == "inside bank-crossing asset gfx_0c"


def test_cascade_into_a_refused_middle_bank_needs_force(tmp_path, monkeypatch):
    from tools import shift_build as module

    monkeypatch.setattr(module, "UNTYPED_POINTER_BANKS", {0x02: "demo pointers"})
    rom, result, out = _run_chain(tmp_path)
    assert "bank $02 refused: demo pointers" in result.reason
    forced_root = tmp_path / "forced"
    forced_root.mkdir()
    rom, forced, out = _run_chain(forced_root, force=True)
    assert not result.ok and forced.ok


def test_cascade_into_a_refused_last_bank_needs_force(tmp_path, monkeypatch):
    from tools import shift_build as module

    monkeypatch.setattr(module, "UNTYPED_POINTER_BANKS", {0x03: "demo pointers"})
    rom, result, out = _run_chain(tmp_path)
    assert not result.ok and "bank $03 refused: demo pointers" in result.reason


HITBOX_HALF_PAIRS = {
    0x01A770: 0xC036, 0x02C3F9: 0xCCC2, 0x02D978: 0xCDA4, 0x03934C: 0xBF0C, 0x039358: 0xBF02, 0x039CAD: 0xBFB2,
    0x039CDB: 0xBFAE, 0x039E12: 0xBFCA, 0x03AA46: 0xC307, 0x03CB98: 0xCF3B, 0x07C3DA: 0xD2F1, 0x07C3F4: 0xD2E8,
    0x07C618: 0xD2ED, 0x07C63D: 0xD2E8, 0x07C954: 0xD2FD, 0x07C96A: 0xD2F9, 0x07CBC7: 0xD336, 0x07CC90: 0xD33A,
    0x088012: 0xC3C5, 0x089867: 0xCE4D, 0x089873: 0xCE51, 0x08987F: 0xCE43, 0x08AE2A: 0xD537, 0x08B235: 0xD55B,
    0x08B474: 0xD575, 0x08B6B4: 0xD59D, 0x08BE10: 0xD5A7, 0x08BE9D: 0xD5AB, 0x08BEC5: 0xD5AF,
}
FIELD_STORE_MODES = ("direct", "absolute_x")


def _field_half_pairs(real_check, low_field):
    placed = real_check.codemap.placed_instrs()
    by_bank = {}
    for a in sorted(placed):
        by_bank.setdefault(a >> 16, []).append(a)
    found = {}
    his = []
    for instrs in by_bank.values():
        stores = [s for s in _immediate_half_stores(placed, instrs) if s[2] in FIELD_STORE_MODES]
        for lo, lo_value, mode, dst in stores:
            if dst != low_field:
                continue
            following = [s for s in stores if lo < s[0] < lo + HALF_SPAN and s[2] == mode and s[3] == low_field + 1]
            if not following:
                continue
            nearest = min(following, key=lambda s: s[0])
            assert [s[0] for s in following].count(nearest[0]) == 1
            found[lo] = nearest[1] << 8 | lo_value
            his.append(nearest[0])
    assert len(his) == len(set(his)) == len(found)
    return found


def test_real_rom_bank_six_hitbox_half_pairs_are_the_listed_29(real_check):
    assert len(HITBOX_HALF_PAIRS) == 29
    assert _field_half_pairs(real_check, 0x20) == HITBOX_HALF_PAIRS


UNTYPED_SPRITE_SET_AT = [0x2D8000, 0x2EFFFF, 0x2F8400, 0x2F9FFF]


@pytest.mark.parametrize("at", UNTYPED_SPRITE_SET_AT)
def test_real_rom_untyped_sprite_set_banks_are_refused_without_force(tmp_path, rom, at):
    out = tmp_path / "refused.sfc"
    result = shift_build(rom, ROOT, at, str(out))
    assert not result.ok and "untyped bank $05 sprite set entries" in result.reason and "--force" in result.reason
    assert not out.exists()


def test_range_refusal_covers_banks_2d_and_2e_and_the_low_half_of_2f():
    from tools.shift_build import range_refusal

    assert range_refusal(0x2D8000) and range_refusal(0x2DFFFF) and range_refusal(0x2E8000) and range_refusal(0x2EFFFF)
    assert range_refusal(0x2F8000) and range_refusal(0x2F9FFF) and range_refusal(0xAF9FFF)
    assert range_refusal(0x2FA000) is None and range_refusal(0x2FE990) is None
    assert range_refusal(0x2C8000) is None and range_refusal(0x2B8000) is None and range_refusal(0x2A8000) is None


def test_range_refusal_is_skipped_by_force(tmp_path, monkeypatch):
    from tools import shift_build as module

    monkeypatch.setattr(module, "REFUSED_RANGES", {1: (0x8000, 0x8005, "demo ranges")})
    rom = make_rom(_chunks())
    root = _root(tmp_path)
    refused = shift_build(rom, root, AT, str(tmp_path / "a.sfc"))
    forced = shift_build(rom, root, AT, str(tmp_path / "b.sfc"), force=True)
    assert not refused.ok and "bank $01 refused: demo ranges" in refused.reason
    assert forced.ok, forced.reason


def test_range_refusal_leaves_an_address_past_the_range_alone(tmp_path, monkeypatch):
    from tools import shift_build as module

    monkeypatch.setattr(module, "REFUSED_RANGES", {1: (0x8000, 0x8003, "demo ranges")})
    rom, result, out = _run(tmp_path)
    assert result.ok, result.reason


def test_real_rom_bank_2b_has_no_usable_free_byte(real_asm_lines):
    lines = real_asm_lines(0x2B)
    first = next(i for i, line in enumerate(lines) if line.startswith("incbin"))
    while LABEL_LINE.match(lines[first - 1]):
        first -= 1
    assert shift_lines(lines, first, True) is None


METASPRITE_PADDING = {0x0D: 0x0DFFCA, 0x0E: 0x0EFFE0, 0x0F: 0x0FFFE4, 0x10: 0x10FFE3, 0x11: 0x11EF59}


def _frame_starts(real_asm_lines, bank):
    found = []
    for line in real_asm_lines(bank):
        label = re.match(rf"data_{bank:02X}([0-9A-F]{{4}}):$", line)
        if label:
            found.append(bank << 16 | int(label.group(1), 16))
    return found


@pytest.mark.parametrize("bank", [0x0D, 0x0E, 0x0F, 0x10, 0x11])
def test_real_rom_insert_inside_a_metasprite_frame_is_refused(mark_check, real_asm_lines, rom, bank):
    starts = _frame_starts(real_asm_lines, bank)
    assert len(starts) > 100
    for first, nxt in list(zip(starts, starts[1:]))[::37]:
        assert mark_check(first) is None
        size = 1 + 4 * rom[snes_to_pc(first)]
        assert nxt == first + size
        for inside in (first + 1, first + size - 1):
            problem = mark_check(inside)
            assert problem is not None and "inside metasprite frame" in problem


@pytest.mark.parametrize("bank", [0x0D, 0x0E, 0x0F, 0x10, 0x11])
def test_real_rom_insert_at_a_list_start_or_in_the_end_padding_is_allowed(mark_check, rom, real_asm_lines, bank):
    last = _frame_starts(real_asm_lines, bank)[-1]
    end = last + 1 + 4 * rom[snes_to_pc(last)]
    assert end == METASPRITE_PADDING[bank]
    assert mark_check(last) is None
    assert "inside metasprite frame" in mark_check(last + 1)
    assert mark_check(end) is None and mark_check(end + 1) is None and mark_check(bank << 16 | 0xFFFF) is None


def test_real_rom_metasprite_list_starts_are_allowed(mark_check):
    for at in (0x0D8000, 0x0D8210, 0x0DAA57):
        assert mark_check(at) is None
    assert "inside table" in mark_check(0x0D8211)


def test_insert_at_a_b_part_that_does_not_start_a_bank_is_allowed(tmp_path):
    assets = (
        '- {name: blob_a, start: "$01:8060", length: 16, kind: data}\n'
        '- {name: blob_b, start: "$01:8070", length: 16, kind: data}\n'
    )
    rom, result, out = _run_data(tmp_path, at=0x018070, assets=assets, extra={0x018060: bytes(range(1, 33))})
    assert result.ok, result.reason
    pc = snes_to_pc(0x018070)
    assert out.read_bytes()[pc] == 0x00 and out.read_bytes()[pc + 1] == rom[pc]


def test_cascade_allows_an_offset_table_that_starts_at_a_middle_bank_start(tmp_path):
    rom, result, out = _run_chain(tmp_path, tables=[("$02:8000", "$02:8004")])
    assert result.ok, result.reason


def test_cascade_refused_when_an_offset_table_spans_the_trimmed_tail_byte(tmp_path):
    rom, result, out = _run_chain(tmp_path, tables=[("$03:FF00", "$03:FFFF")])
    assert not result.ok
    assert "bank $03 refused" in result.reason and "demo_offsets" in result.reason and "$03:FFFF" in result.reason
    assert not out.exists()


def test_cascade_allows_an_offset_table_that_stops_before_the_trimmed_tail_byte(tmp_path):
    rom, result, out = _run_chain(tmp_path, tables=[("$03:FF00", "$03:FFFE")])
    assert result.ok, result.reason


def test_cascade_offset_table_over_the_trimmed_tail_byte_needs_force(tmp_path):
    rom, result, out = _run_chain(tmp_path, tables=[("$03:FF00", "$03:FFFF")], force=True)
    assert result.ok, result.reason


def test_cascade_refused_when_a_tail_table_sits_in_a_bank_whose_trimmed_byte_is_unknown(tmp_path):
    from tools.shift_build import tail_table_refusal

    lines = ["org $038000", 'incbin "../assets/q_b.bin"', "db $FF", "spc_upload_01:"]
    trimmed = lines[:2] + lines[3:]
    from tools.hints import OffsetTable

    class Hints:
        offset_tables = [OffsetTable(0x03A000, 0x03A010, "demo_offsets")]

    assert "demo_offsets" in tail_table_refusal(Hints, 3, lines, trimmed)
    Hints.offset_tables = [OffsetTable(0x02A000, 0x02A010, "demo_offsets")]
    assert tail_table_refusal(Hints, 3, lines, trimmed) is None


ZERO_TAIL = ["org $2E8000", 'incbin "../assets/x.bin"'] + ["db " + ",".join(["$00"] * 16)] * 2


def test_trimming_the_bank_end_byte_is_refused_inside_a_protected_range():
    assert shift_lines(ZERO_TAIL, 1, True) is not None
    assert shift_lines(ZERO_TAIL, 1, True, ((0x2EFF00, 0x2F0000),)) is None
    assert shift_lines(ZERO_TAIL, 1, True, ((0x2EFFFF, 0x2F0000),)) is None
    assert shift_lines(ZERO_TAIL, 1, True, ((0x2E8000, 0x2EFFFF),)) is not None
    assert shift_lines(ZERO_TAIL, 1, True, ((0x2D0000, 0x2E0000),)) is not None


def test_real_rom_forced_shift_in_bank_2e_does_not_trim_tile_data(real_check, real_asm_lines):
    from tools.extract_assets import load_assets
    from tools.shift_build import protected_ranges

    lines = real_asm_lines(0x2E)
    assert shift_lines(lines, 1, True) is not None
    protected = protected_ranges(real_check.rom, real_check.hints, load_assets(os.path.join(ROOT, "config", "assets.yaml")))
    assert shift_lines(lines, 1, True, protected) is None


def test_real_rom_dma_record_ranges_cover_the_record_sources(real_check):
    from tools.shift_build import dma_record_ranges

    ranges = dma_record_ranges(real_check.rom, real_check.hints)
    assert (0x2BF8E0, 0x2C0000) in ranges
    assert (0x2EFA80, 0x2EFB40) in ranges
    assert all(low < high and low >> 16 < 0x40 for low, high in ranges)


@pytest.mark.parametrize("bank", GRAPHICS_BANKS)
def test_real_rom_shift_each_graphics_bank(rom, real_check, first_placed, shifted, bank):
    if bank not in BUILT_GRAPHICS_BANKS:
        pytest.skip("set MMX_SHIFT_ALL=1 to build every graphics bank")
    at, end, insert = _site(real_check, first_placed, bank)
    built = shifted(bank)
    assert len(built) == len(rom)
    assert built[snes_to_pc(at)] == insert == 0
    grown, bad, unexplained, missed = _classify(real_check, rom, built, at, end, insert)
    assert not bad, bad[:10]
    assert not unexplained, [hex(p) for p in unexplained[:20]]
    assert not missed, [(k, hex(q)) for k, q in missed[:10]]
    assert grown == GROWN_INTO[bank], grown


def test_real_rom_bank_29_cascade_moves_one_byte_into_bank_2a(rom, shifted):
    if 0x29 not in BUILT_GRAPHICS_BANKS:
        pytest.skip("bank $29 is not built")
    built = shifted(0x29)
    assert built[snes_to_pc(0x2A8000)] == rom[snes_to_pc(0x2A8000) - 1]
    assert built[snes_to_pc(0x2AFFFF)] == 0xFF and built[snes_to_pc(0x2B8000):] == rom[snes_to_pc(0x2B8000):]


def test_real_rom_bank_1a_cascade_moves_one_byte_into_every_bank_to_2a(rom, shifted):
    if 0x1A not in BUILT_GRAPHICS_BANKS:
        pytest.skip("bank $1A is not built")
    built = shifted(0x1A)
    assert all(built[snes_to_pc(b << 16 | 0x8000)] == rom[snes_to_pc(b << 16 | 0x8000) - 1] for b in range(0x1B, 0x2B))
    assert built[snes_to_pc(0x2AFFFF)] == 0xFF and built[snes_to_pc(0x2B8000):] == rom[snes_to_pc(0x2B8000):]


def _moved_list_words(real_check, rom, built, bank):
    found = []
    for kind, q, size, target_bank in _word_items(real_check):
        if kind != "long_data_table" or size != 3 or rom[q + 2] & 0x7F not in range(0x0D, 0x12):
            continue
        found.append((int.from_bytes(rom[q:q + 3], "little"), int.from_bytes(built[q + (q >= snes_to_pc(bank << 16 | 0x8000)):][:3], "little")))
    return found


def test_real_rom_sprite_bank_frames_keep_their_bank(rom, real_check, shifted):
    if 0x0D not in BUILT_GRAPHICS_BANKS:
        pytest.skip("bank $0D is not built")
    words = _moved_list_words(real_check, rom, shifted(0x0D), 0x0D)
    assert len(words) > 3000 and any(new != old for old, new in words)
    assert all(new >> 16 == old >> 16 for old, new in words)


@pytest.mark.parametrize("bank", BLOCKED_GRAPHICS_BANKS)
def test_real_rom_blocked_graphics_bank_is_refused_without_force(tmp_path, rom, bank):
    result = shift_build(rom, ROOT, bank << 16 | 0x8000, str(tmp_path / "refused.sfc"))
    assert not result.ok and "untyped" in result.reason


def test_protected_ranges_hold_the_refused_banks_as_full_ranges(real_check):
    from tools.shift_build import protected_ranges

    ranges = protected_ranges(real_check.rom, real_check.hints, ())
    assert (0x2D8000, 0x2E0000) in ranges and (0x2E8000, 0x2F0000) in ranges and (0x2F8000, 0x2FA000) in ranges


TAIL_PADDED = ["org $2F8000", "nop"] + ["db " + ",".join(["$FF"] * 16)] * 2 + ["tail_2FFFA4:", "rti"]
FILLER_CHAIN = ["org $2D8000", "nop", "dw 0, $0DB0", "db $FF", "spc_upload_01:", "db $01"]


def test_trimming_tail_padding_is_refused_inside_a_protected_range():
    assert shift_lines(TAIL_PADDED, 1, False) is not None
    assert shift_lines(TAIL_PADDED, 1, False, ((0x2FFF00, 0x2FFFA4),)) is None
    assert shift_lines(TAIL_PADDED, 1, False, ((0x2FFFA3, 0x2FFFA4),)) is None
    assert shift_lines(TAIL_PADDED, 1, False, ((0x2FFFA4, 0x2FFFFF),)) is not None
    assert shift_lines(TAIL_PADDED, 1, False, ((0x2F0000, 0x2FFF00),)) is not None


def test_trimming_tail_padding_with_an_unlabelled_address_is_refused_over_a_whole_bank():
    lines = TAIL_PADDED[:-2] + ["tail:", "rti"]
    assert shift_lines(lines, 1, False) is not None
    assert shift_lines(lines, 1, False, ((0x2F8000, 0x300000),)) is None
    assert shift_lines(lines, 1, False, ((0x2F8000, 0x2FA000),)) is not None


def test_trimming_chain_filler_is_refused_inside_a_protected_range():
    assert shift_lines(FILLER_CHAIN, 1, True) is not None
    assert shift_lines(FILLER_CHAIN, 1, True, ((0x2D8000, 0x2E0000),)) is None
    assert shift_lines(FILLER_CHAIN, 1, True, ((0x2E8000, 0x2F0000),)) is not None


def test_cascade_through_a_bank_with_a_refused_range_needs_force(tmp_path, monkeypatch):
    from tools import shift_build as module

    monkeypatch.setattr(module, "REFUSED_RANGES", {0x02: (0x8000, 0xFFFF, "demo range")})
    rom, result, out = _run_chain(tmp_path)
    assert not result.ok and "bank $02 refused: demo range" in result.reason and "--force" in result.reason
    assert not out.exists()
    forced_root = tmp_path / "forced"
    forced_root.mkdir()
    rom, forced, out = _run_chain(forced_root, force=True)
    assert forced.ok, forced.reason


def _mark_sample():
    sites = []
    for bank in range(0x0D, 0x12):
        sites.extend(bank << 16 | low for low in range(0x8000, 0x10000, 61))
    sites.extend([0x0DAA57, 0x0D8210, 0x0D8211, 0x0DFFCA, 0x0DFFCB, 0x1A8000, 0x2A8000, 0x1B8000, 0x0AFF06])
    return sites


def test_real_rom_mark_checker_answers_a_fixed_sample_of_sites_unchanged(mark_check):
    import hashlib

    results = [(at, mark_check(at)) for at in _mark_sample()]
    refused = sum(1 for _, problem in results if problem)
    digest = hashlib.sha1(repr(results).encode()).hexdigest()
    assert (len(results), refused, digest) == (2699, 2568, "40d03569861f1747c2cdc9ba6fbd3c0f046dc638")


def test_assemble_lines_copies_only_the_assets_named_by_incbin_lines(tmp_path, monkeypatch):
    import shutil

    from tools import shift_build as module

    asm = tmp_path / "asm"
    asm.mkdir()
    assets = tmp_path / "assets"
    assets.mkdir()
    (assets / "used.bin").write_bytes(b"\x01\x02")
    (assets / "other.bin").write_bytes(b"\x03")
    (assets / "beside.bin").write_bytes(b"\x06")
    (assets / "payload_a.bin").write_bytes(b"\x04")
    (asm / "main.asm").write_text('lorom\nincsrc "bank_00.asm"\nincsrc "bank_01.asm"\n')
    lines = ["org $008000", 'incbin "../assets/used.bin"', 'incbin "../assets/payload_a.bin"', "db $05"]
    (asm / "bank_00.asm").write_text("\n".join(lines) + "\n")
    (asm / "bank_01.asm").write_text('org $018000\nincbin "../assets/beside.bin"\n')
    copied = []
    real = shutil.rmtree

    def spy(path, *args, **kwargs):
        if os.path.isdir(os.path.join(path, "assets")):
            copied.append(sorted(os.listdir(os.path.join(path, "assets"))))
        real(path, *args, **kwargs)

    monkeypatch.setattr(module.shutil, "rmtree", spy)
    built = module.assemble_lines({"bank_00.asm": lines}, str(asm), {"payload_a": b"\x09"})
    assert built[:4] == b"\x01\x02\x09\x05"
    assert copied == [["payload_a.bin", "used.bin"]]


def test_assemble_lines_copies_the_asm_tree_with_subfolders(tmp_path):
    from tools.shift_build import assemble_lines

    asm = tmp_path / "asm"
    (asm / "engine").mkdir(parents=True)
    assets = tmp_path / "assets"
    assets.mkdir()
    (assets / "deep.bin").write_bytes(b"\x07")
    (asm / "main.asm").write_text('lorom\nincsrc "consts.asm"\nincsrc "bank_00.asm"\nincsrc "bank_01.asm"\n')
    (asm / "consts.asm").write_text("value = $33\n")
    (asm / "bank_00.asm").write_text('org $008000\nincsrc "engine/part.asm"\ndb $01\n')
    (asm / "engine" / "part.asm").write_text('incbin "../../assets/deep.bin"\n')
    (asm / "bank_01.asm").write_text('org $018000\nincsrc "engine/other.asm"\n')
    (asm / "engine" / "other.asm").write_text("db value\n")
    built = assemble_lines({"bank_00.asm": ["org $008000", 'incsrc "engine/part.asm"', "db $02"]}, str(asm))
    assert built[:2] == b"\x07\x02"
    assert built[0x8000] == 0x33
    built = assemble_lines({"bank_00.asm": ["org $008000", 'incsrc "engine/new.asm"'], "engine/new.asm": ["db $05"]}, str(asm))
    assert built[:1] == b"\x05"
    assert not (asm / "engine" / "new.asm").exists()


def test_shift_build_reads_banks_through_the_layout(tmp_path):
    rom, plain, out = _run(tmp_path)
    assert plain.ok, plain.reason
    expected = out.read_bytes()
    root = tmp_path / "root"
    (root / "config" / "layout.yaml").write_text('files:\n  - {path: engine/part.asm, start: "$01:8004", end: "$01:8020"}\n')
    out2 = tmp_path / "out2.sfc"
    result = shift_build(rom, str(root), AT, str(out2))
    assert result.ok, result.reason
    assert out2.read_bytes() == expected


def test_assemble_lines_never_reads_assets_outside_the_tree(tmp_path):
    from tools.shift_build import assemble_lines

    project = tmp_path / "project"
    asm = project / "asm"
    (asm / "engine").mkdir(parents=True)
    (project / "assets").mkdir()
    (project / "assets" / "deep.bin").write_bytes(b"\x07")
    (project / "assets" / "top.bin").write_bytes(b"\x08")
    (project / "assets" / "payload_a.bin").write_bytes(b"\x01")
    (tmp_path / "assets").mkdir()
    (tmp_path / "assets" / "deep.bin").write_bytes(b"\xEE")
    (asm / "assets").mkdir()
    (asm / "assets" / "top.bin").write_bytes(b"\xEE")
    (asm / "main.asm").write_text('lorom\nincsrc "bank_00.asm"\nincsrc "bank_01.asm"\n')
    (asm / "bank_00.asm").write_text('org $008000\nincsrc "engine/part.asm"\ndb $01\n')
    (asm / "engine" / "part.asm").write_text('incbin "../../assets/deep.bin"\nincbin "../../assets/payload_a.bin"\n')
    (asm / "bank_01.asm").write_text('org $018000\nincbin "../assets/top.bin"\n')
    built = assemble_lines({"bank_00.asm": ["org $008000", 'incsrc "engine/part.asm"', "db $02"]}, str(asm), {"payload_a": b"\x09"})
    assert built[:3] == b"\x07\x09\x02"
    assert built[0x8000] == 0x08


def test_incbin_pinning_accepts_extra_whitespace(tmp_path):
    from tools.shift_build import _copy_tree

    asm = tmp_path / "asm"
    asm.mkdir()
    (asm / "bank_00.asm").write_text('org $008000\n  incbin   "../assets/x.bin"  \nincbin "../assets/y.bin"\n')
    work = tmp_path / "work"
    _copy_tree(str(asm), str(work), set(), "/src", {"y": b""})
    assert (work / "bank_00.asm").read_text().splitlines() == ['org $008000', '  incbin "/src/x.bin"', 'incbin "../assets/y.bin"']


def test_incbin_pinning_rewrites_a_file_with_only_loose_incbin_lines(tmp_path):
    from tools.shift_build import _copy_tree, _incbin_names

    asm = tmp_path / "asm"
    asm.mkdir()
    (asm / "bank_00.asm").write_text('org $008000\n  incbin   "../assets/x.bin"  \n')
    work = tmp_path / "work"
    _copy_tree(str(asm), str(work), set(), "/src", {})
    assert (work / "bank_00.asm").read_text().splitlines()[1] == '  incbin "/src/x.bin"'
    assert _incbin_names({"bank_00.asm": ['  incbin   "../assets/x.bin"  ']}) == {"x"}
