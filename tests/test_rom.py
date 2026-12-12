import pytest

from tools.rom import RomMismatch, verify_rom


def test_verify_accepts_target(rom):
    verify_rom(rom)


def test_verify_rejects_one_flipped_byte(rom):
    bad = bytearray(rom)
    bad[0x1234] ^= 1
    with pytest.raises(RomMismatch):
        verify_rom(bytes(bad))


def test_header_checksum_and_complement_sum(rom):
    assert int.from_bytes(rom[0x7FDC:0x7FDE], "little") ^ int.from_bytes(rom[0x7FDE:0x7FE0], "little") == 0xFFFF
