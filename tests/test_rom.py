import pytest

from tools.rom import RomMismatch, canonical, parse_aram_addr, parse_snes_addr, pc_to_snes, snes_to_pc, verify_rom


def test_verify_accepts_target(rom):
    verify_rom(rom)


def test_verify_rejects_one_flipped_byte(rom):
    bad = bytearray(rom)
    bad[0x1234] ^= 1
    with pytest.raises(RomMismatch):
        verify_rom(bytes(bad))


def test_header_checksum_and_complement_sum(rom):
    assert int.from_bytes(rom[0x7FDC:0x7FDE], "little") ^ int.from_bytes(rom[0x7FDE:0x7FE0], "little") == 0xFFFF


@pytest.mark.parametrize("snes,pc", [(0x008000, 0x0), (0x018000, 0x8000), (0x02FFFF, 0x17FFF), (0x808000, 0x0), (0x2FFFFF, 0x17FFFF)])
def test_snes_to_pc(snes, pc):
    assert snes_to_pc(snes) == pc


def test_pc_to_snes_roundtrip():
    for pc in (0, 0x7FFF, 0x8000, 0x17FFFF):
        assert snes_to_pc(pc_to_snes(pc)) == pc


def test_pc_to_snes_fast_sets_high_bank_bit():
    assert pc_to_snes(0x8000) == 0x018000
    assert pc_to_snes(0x8000, fast=True) == 0x818000
    assert snes_to_pc(pc_to_snes(0x17FFF0, fast=True)) == 0x17FFF0


def test_wram_is_not_rom():
    with pytest.raises(ValueError):
        snes_to_pc(0x7E0000)


@pytest.mark.parametrize("addr", [0x7E8000, 0x7F8000, 0xFE8000, 0x000000, 0x007FFF, 0x7F7FFF])
def test_non_rom_addresses_raise(addr):
    with pytest.raises(ValueError):
        snes_to_pc(addr)


def test_canonical_folds_mirror():
    assert canonical(0x818917) == 0x018917
    assert canonical(0x018917) == 0x018917


def test_pc_or_none_maps_rom_addresses():
    from tools.rom import pc_or_none

    rom = bytes(0x10000)
    assert pc_or_none(rom, 0x8000) == 0
    assert pc_or_none(rom, 0x808000) == 0


def test_pc_or_none_rejects_non_rom_and_past_end():
    from tools.rom import pc_or_none

    rom = bytes(0x10000)
    assert pc_or_none(rom, 0x7E8000) is None
    assert pc_or_none(rom, 0x0000) is None
    assert pc_or_none(rom, 0x028000) is None


def test_fmt_addr():
    from tools.rom import fmt_addr

    assert fmt_addr(0x0283D2) == "$02:83D2"
    assert fmt_addr(0x808000) == "$80:8000"
    assert fmt_addr(0x7) == "$00:0007"


def test_parse_snes_addr_canonical():
    assert parse_snes_addr("$81:8000") == 0x018000
    assert parse_snes_addr("$01:8000") == 0x018000
    assert parse_snes_addr("$0a:ffff") == 0x0AFFFF


@pytest.mark.parametrize("text", ["81:8000", "$1:8000", "$01:80000", "$01-8000", "$018000", "", "$01:80G0", 5, None])
def test_parse_snes_addr_rejects_other_shapes(text):
    with pytest.raises(ValueError):
        parse_snes_addr(text)


def test_parse_aram_addr_needs_four_digits():
    assert parse_aram_addr("$02C0") == 0x02C0
    for text in ("$2C0", "$002C0", "02C0", "$01:8000", 0x2C0):
        with pytest.raises(ValueError):
            parse_aram_addr(text)
