from tools.rom import snes_to_pc


def make_rom(chunks, size=0x180000, fill=0x00):
    data = bytearray([fill]) * size
    for addr, blob in chunks.items():
        pc = snes_to_pc(addr)
        data[pc:pc + len(blob)] = blob
    return bytes(data)
