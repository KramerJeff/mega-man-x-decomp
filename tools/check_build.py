import hashlib
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def run_asar(main_asm, out):
    asar = os.path.join(ROOT, "tools", "bin", "asar.exe")
    result = subprocess.run(
        [asar, "--fix-checksum=off", str(main_asm), str(out)],
        capture_output=True,
        text=True,
    )
    if result.returncode != 0:
        raise RuntimeError(f"asar failed:\n{result.stdout}\n{result.stderr}")


def compare(built, original):
    if len(built) != len(original):
        return f"DIFF size built={len(built)} original={len(original)}"
    diffs = [i for i in range(len(built)) if built[i] != original[i]]
    if not diffs:
        return None
    from tools.rom import pc_to_snes

    return f"DIFF first=${pc_to_snes(diffs[0]) >> 16:02X}:{pc_to_snes(diffs[0]) & 0xFFFF:04X} count={len(diffs)}"


def check(no_emit=False):
    from tools.emit import emit
    from tools.rom import load_rom, rom_path, verify_rom
    from tools.symbols import load_symbols
    from tools.trace import trace_project

    rom = load_rom(rom_path())
    verify_rom(rom)
    asm_dir = os.path.join(ROOT, "asm")
    if not no_emit:
        result = emit(rom, trace_project(rom, ROOT), load_symbols(os.path.join(ROOT, "symbols")), asm_dir)
        print(f"skipped overlapping instructions: {result.skipped}")
        print(f"unplaced symbols: {result.unplaced}")
        print(f"raw jumps: {result.raw_jumps}")
        print(f"raw table words: {result.raw_table_words}")
        print(f"tables skipped: {result.tables_skipped}")
    out = os.path.join(ROOT, "build", "mmx.sfc")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    if os.path.exists(out):
        os.remove(out)
    run_asar(os.path.join(asm_dir, "main.asm"), out)
    with open(out, "rb") as f:
        built = f.read()
    message = compare(built, rom)
    if message is None:
        print(f"MATCH {hashlib.sha1(built).hexdigest()}")
        return 0
    print(message)
    return 1


if __name__ == "__main__":
    sys.path.insert(0, ROOT)
    sys.exit(check(no_emit="--no-emit" in sys.argv[1:]))
