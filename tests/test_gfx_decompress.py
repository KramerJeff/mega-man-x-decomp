import pytest

from tools.gfx_decompress import GfxHeader, decompress, read_headers, stream_end
from tools.rom import snes_to_pc


def _rom(data, at=0):
    return bytes(at) + data + bytes(64)


def _two_banks_with_stream_at(addr):
    rom = bytearray(0x10000)
    pc = snes_to_pc(addr)
    rom[pc] = 0x00
    rom[pc + 1] = 0xAA
    return bytes(rom)


def test_clear_control_bits_repeat_the_fill_byte():
    assert decompress(_rom(b"\x00\xAA"), 0x008000, 8) == (b"\xAA" * 8, 0x008002)


def test_set_control_bits_take_literals_high_bit_first():
    assert decompress(_rom(b"\xA0\x00\x11\x22"), 0x008000, 8)[0] == bytes([0x11, 0, 0x22, 0, 0, 0, 0, 0])


def test_length_rounds_up_to_whole_groups():
    assert decompress(_rom(b"\x00\x01\x00\x02"), 0x008000, 9) == (b"\x01" * 8 + b"\x02" * 8, 0x008004)


def test_stream_reads_across_a_bank_at_ffff():
    assert decompress(_two_banks_with_stream_at(0x00FFFF), 0x00FFFF, 8)[1] == 0x018001


def test_stream_end_matches_decompress():
    rom = _rom(b"\xA0\x00\x11\x22\xFF\x01" + bytes(range(2, 10)) + b"\x00\x05")
    assert stream_end(rom, 0x008000, 24) == decompress(rom, 0x008000, 24)[1] == 0x008010


def test_stream_end_crosses_a_bank():
    rom = _two_banks_with_stream_at(0x00FFFF)
    assert stream_end(rom, 0x00FFFF, 8) == 0x018001


def test_read_headers_clears_the_mirror_bit():
    assert read_headers(_rom(b"\x40\x0D\x00\x80\x9A"), 0x008000, 1) == [GfxHeader(0, 0x0D40, 0x1A8000)]


def test_real_rom_streams_tile_banks_1a_to_2a(rom):
    headers = read_headers(rom, 0x86F6F7, 169)
    spans = [(h.start, stream_end(rom, h.start, h.length)) for h in headers]
    crossing = [s for s in spans if s[0] >> 16 != s[1] >> 16]
    assert spans[0][0] == 0x1A8000 and all(a[1] == b[0] for a, b in zip(spans, spans[1:]))
    assert spans[-1][1] == 0x2AF909 and len(spans) == 169 and len(crossing) == 16
    assert rom[snes_to_pc(0x2AF909):snes_to_pc(0x2AFFFF) + 1] == b"\xFF" * 1783


def test_control_at_fffe_puts_the_fill_at_ffff_and_the_literal_in_the_next_bank():
    rom = bytearray(0x10000)
    pc = snes_to_pc(0x00FFFE)
    rom[pc] = 0x80
    rom[pc + 1] = 0xBB
    rom[pc + 2] = 0x55
    assert decompress(bytes(rom), 0x00FFFE, 8) == (b"\x55" + b"\xBB" * 7, 0x018001)


def test_a_zero_or_oversized_header_length_is_refused():
    rom = _rom(b"\x00\xAA")
    for length in (0, 0xFFF9, 0xFFFF):
        with pytest.raises(ValueError, match="header length"):
            decompress(rom, 0x008000, length)
        with pytest.raises(ValueError, match="header length"):
            stream_end(rom, 0x008000, length)
