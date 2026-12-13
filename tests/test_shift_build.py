import os

import pytest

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


def test_does_not_touch_repo_asm(tmp_path):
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


def test_address_in_unreached_data_reports_reason(tmp_path):
    rom, result, out = _run(tmp_path, at=0x018002)
    assert not result.ok and "instruction" in result.reason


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


def test_parse_address_canonicalises_mirror_banks():
    from tools.shift_build import parse_address

    assert parse_address("$01:8000") == 0x018000
    assert parse_address("$81:8000") == 0x018000
    with pytest.raises(ValueError):
        parse_address("01:8000")


def _bank_five_root(tmp_path):
    config = tmp_path / "root" / "config"
    config.mkdir(parents=True)
    (config / "hints.yaml").write_text('entries:\n  - {addr: "$05:8000", m8: true, x8: true}\n')
    return str(tmp_path / "root")


def _bank_five_rom():
    return make_rom({0x058000: b"\xEA\x60", 0x058010: b"\xFF" * 0x7FF0, 0xFFFC: b"\x00\x80"})


@pytest.mark.parametrize("bank", [5, 6])
def test_banks_five_and_six_are_refused_without_force(tmp_path, bank):
    out = tmp_path / "out.sfc"
    result = shift_build(_bank_five_rom(), _bank_five_root(tmp_path), bank << 16 | 0x8000, str(out))
    assert not result.ok and f"bank ${bank:02X}" in result.reason and "--force" in result.reason
    assert not out.exists()


def test_force_builds_a_refused_bank(tmp_path):
    out = tmp_path / "out.sfc"
    result = shift_build(_bank_five_rom(), _bank_five_root(tmp_path), 0x058000, str(out), force=True)
    assert result.ok, result.reason
    assert out.read_bytes()[0x28000] == 0xEA


def test_bank_with_yield_dependent_refs_is_refused(tmp_path, monkeypatch):
    from tools.emit import emit as real_emit

    def emit_with_yield_refs(*args, **kwargs):
        written = real_emit(*args, **kwargs)
        written.yield_dependent_ref_banks = {1: 3}
        return written

    monkeypatch.setattr("tools.shift_build.emit", emit_with_yield_refs)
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
    assert module.main(["--at", "$05:8000", "--out", str(tmp_path / "x.sfc"), "--force"]) == 0
    assert seen["force"] is True


JUMP_OPCODES = {0x4C, 0x20, 0x7C, 0xFC}
LONG_MODES = {"long", "long_x"}
ABSOLUTE_MODES = {"absolute", "absolute_x", "absolute_y", "absolute_x_indirect"}
SHIFTABLE_BANKS = [0x00, 0x01, 0x02, 0x03, 0x04, 0x07, 0x08]
CHECKSUM = range(0x7FDC, 0x7FE0)
NOP = 0xEA


def _fold(bank):
    bank &= 0x7F
    return bank - 0x40 if 0x40 <= bank < 0x70 else bank


def _word_items(real_check):
    cm = real_check.codemap
    items = []
    for addr, instr in cm.placed_instrs().items():
        pc = snes_to_pc(addr)
        if instr.mode in LONG_MODES:
            items.append(("operand", pc + 1, 3, None))
        elif instr.mode in ABSOLUTE_MODES and instr.size == 3 and instr.opcode != 0xF4:
            if instr.opcode in JUMP_OPCODES:
                bank = addr >> 16
            else:
                db = cm.keep_data_bank.get(addr, cm.data_bank.get(addr))
                bank = None if db is None else db & 0x7F
            items.append(("operand", pc + 1, 2, bank))
        elif instr.mode in ("immediate_m", "immediate_x") and instr.size == 3:
            dest = cm.code_pointer_sites.get(addr)
            items.append(("operand", pc + 1, 2, None if dest is None else dest >> 16))
    for use in cm.tables.values():
        for i in range(use.count):
            at = use.table + i * use.stride
            items.append(("table", snes_to_pc(at), 3 if use.long else 2, None if use.long else use.bank & 0x7F))
    for table in cm.data_tables:
        for i in range(table.count):
            items.append(("data_table", snes_to_pc(table.table + 2 * i), 2, table.bank & 0x7F))
    for at in range(0xFFE4, 0x10000, 2):
        items.append(("vector", snes_to_pc(at), 2, 0))
    return items


def _half_items(real_check):
    return [
        (snes_to_pc(h.hi) + 1, snes_to_pc(h.lo) + 1, h.bank & 0x7F)
        for h in real_check.hints.code_pointer_halves
    ]


def _run_end(real_check, bank):
    stub = next((a for a, n in real_check.symbols.rom.items() if n == "nmi_vector_stub"), None)
    if bank == 0 and stub is not None:
        return snes_to_pc(stub)
    return snes_to_pc(bank << 16 | 0x8000) + 0x8000


def _classify(real_check, rom, built, at):
    bank = at >> 16
    pc = snes_to_pc(at)
    end = _run_end(real_check, bank)
    expected = rom[:pc] + bytes([NOP]) + rom[pc:end - 1] + rom[end:]
    low, high = 0x8000, 0x8000 + (end - pc) - 1

    def moved(q):
        return q + 1 if pc <= q < end - 1 else q

    def inside(bank_of_target, low16):
        return bank_of_target == bank and low <= low16 < high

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
            if new == old + 1 and hit:
                explained.update(range(moved(q), moved(q) + size))
                grown[kind] = grown.get(kind, 0) + 1
            else:
                bad.append((kind, q))
        elif hit:
            missed.append((kind, q))
    for hi, lo, half_bank in _half_items(real_check):
        old = rom[hi] << 8 | rom[lo]
        new = built[moved(hi)] << 8 | built[moved(lo)]
        hit = inside(half_bank, old)
        if new != old:
            if new == old + 1 and hit:
                explained.update((moved(hi), moved(lo)))
                grown["halves"] = grown.get("halves", 0) + 1
            else:
                bad.append(("halves", hi))
        elif hit:
            missed.append(("halves", hi))
    unexplained = [
        p
        for p in range(len(built))
        if built[p] != expected[p] and p not in explained and p not in CHECKSUM
    ]
    return grown, bad, unexplained, missed


@pytest.fixture(scope="module")
def first_placed(real_check):
    first = {}
    for addr in sorted(real_check.codemap.placed_instrs()):
        first.setdefault(addr >> 16, addr)
    return first


@pytest.fixture(scope="module")
def shifted(real_check, tmp_path_factory):
    import shutil

    from tools.check_build import ROOT, run_asar
    from tools.shift_build import _trim_padding

    cache = {}

    def build(bank):
        if bank in cache:
            return cache[bank]
        parent = tmp_path_factory.mktemp(f"shift_{bank:02X}")
        shutil.copytree(os.path.join(ROOT, "asm"), parent / "asm")
        shutil.copytree(os.path.join(ROOT, "assets"), parent / "assets")
        path = parent / "asm" / f"bank_{bank:02X}.asm"
        lines = path.read_text(encoding="utf-8").splitlines()
        lines.insert(1, "nop")
        trimmed = _trim_padding(lines)
        assert trimmed is not None
        path.write_text("\n".join(trimmed) + "\n", encoding="utf-8", newline="\n")
        out = parent / "shifted.sfc"
        run_asar(str(parent / "asm" / "main.asm"), str(out), fix_checksum=True)
        cache[bank] = out.read_bytes()
        return cache[bank]

    return build


@pytest.mark.parametrize("bank", SHIFTABLE_BANKS)
def test_real_rom_shift_each_bank(rom, real_check, first_placed, shifted, bank):
    at = first_placed[bank]
    assert at == (bank << 16 | 0x8000)
    built = shifted(bank)
    assert len(built) == 1572864 == len(rom)
    assert built[snes_to_pc(at)] == NOP
    grown, bad, unexplained, missed = _classify(real_check, rom, built, at)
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


def test_real_rom_fast_shift_matches_shift_build(tmp_path, rom, real_check, shifted, monkeypatch):
    from tools.check_build import ROOT

    monkeypatch.setattr("tools.shift_build.trace_project", lambda *_: real_check.codemap)
    out = tmp_path / "zero.sfc"
    assert shift_build(rom, ROOT, 0x008000, str(out)).ok
    assert out.read_bytes() == shifted(0)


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


def test_classifier_flags_a_word_that_grew_toward_another_bank(rom, real_check, shifted, first_placed):
    built = bytearray(shifted(2))
    item = next(
        i for i in _word_items(real_check)
        if i[0] == "operand" and i[2] == 2 and i[3] == 3 and not 0x10000 <= i[1] < 0x18000
    )
    built[item[1]] += 1
    _, bad, _, _ = _classify(real_check, rom, bytes(built), first_placed[2])
    assert ("operand", item[1]) in bad


@pytest.mark.parametrize("at", [0x058000, 0x06E3A0])
def test_real_rom_banks_five_and_six_are_refused_without_force(tmp_path, rom, at):
    from tools.check_build import ROOT

    out = tmp_path / "refused.sfc"
    result = shift_build(rom, ROOT, at, str(out))
    assert not result.ok and "--force" in result.reason and f"bank ${at >> 16:02X}" in result.reason
    assert not out.exists()


def test_bank_zero_tail_holding_its_own_padding_is_refused(tmp_path):
    rom = _bank_zero()
    rom = rom[:0x7FA8] + b"\xFF" * 20 + rom[0x7FA8 + 20:]
    rom, result, out = _run_bank_zero(tmp_path, rom)
    assert not result.ok and "free space" in result.reason and "tail" in result.reason
    assert not out.exists()
