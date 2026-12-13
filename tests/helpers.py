from tools.rom import snes_to_pc


def make_rom(chunks, size=None, fill=0x00):
    if size is None:
        end = max((snes_to_pc(a) + len(b) for a, b in chunks.items()), default=0)
        size = max(0x8000, -(-end // 0x8000) * 0x8000)
    data = bytearray([fill]) * size
    for addr, blob in chunks.items():
        pc = snes_to_pc(addr)
        data[pc:pc + len(blob)] = blob
    return bytes(data)


def assemble(main_asm):
    import os
    import tempfile

    from tools.check_build import run_asar

    fd, out = tempfile.mkstemp(suffix=".sfc")
    os.close(fd)
    os.remove(out)
    try:
        run_asar(str(main_asm), out)
        with open(out, "rb") as f:
            return f.read()
    finally:
        if os.path.exists(out):
            os.remove(out)
