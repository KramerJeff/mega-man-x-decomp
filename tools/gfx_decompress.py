from dataclasses import dataclass

from tools.rom import canonical, pc_to_snes, snes_to_pc


@dataclass(frozen=True)
class GfxHeader:
    index: int
    length: int
    start: int


def read_headers(rom, table, count):
    base = snes_to_pc(table)
    headers = []
    for index in range(count):
        at = base + 5 * index
        length = rom[at] | (rom[at + 1] << 8)
        offset = rom[at + 2] | (rom[at + 3] << 8)
        bank = rom[at + 4]
        headers.append(GfxHeader(index, length, canonical((bank << 16) | offset)))
    return headers


def decompress(rom, start, length):
    pos = snes_to_pc(start)
    out = bytearray()
    for _ in range((length + 7) >> 3):
        control = rom[pos]
        fill = rom[pos + 1]
        pos += 2
        for bit in range(7, -1, -1):
            if control >> bit & 1:
                out.append(rom[pos])
                pos += 1
            else:
                out.append(fill)
    return bytes(out), pc_to_snes(pos)


def stream_end(rom, start, length):
    pos = snes_to_pc(start)
    for _ in range((length + 7) >> 3):
        pos += 2 + rom[pos].bit_count()
    return pc_to_snes(pos)
