import hashlib
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def run_asar(main_asm, out, fix_checksum=False):
    asar = os.path.join(ROOT, "tools", "bin", "asar.exe")
    result = subprocess.run(
        [asar, f"--fix-checksum={'on' if fix_checksum else 'off'}", str(main_asm), str(out)],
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


def format_banks(banks):
    return " ".join(f"${b:02X} {n}" for b, n in sorted(banks.items())) or "none"


def format_split(split):
    return " ".join(
        f"${a >> 16:02X}:{a & 0xFFFF:04X} ({' '.join(f'${d:02X}' for d in sorted(dbs))})" for a, dbs in sorted(split.items())
    )


class BuildResult:
    def __init__(self, rom, codemap, emitted, message, sha1):
        self.rom = rom
        self.codemap = codemap
        self.emitted = emitted
        self.message = message
        self.sha1 = sha1


def build(no_emit=False, rom=None, root=None):
    from tools.emit import emit
    from tools.rom import load_rom, rom_path, verify_rom
    from tools.structs import load_project_structs
    from tools.symbols import load_symbols
    from tools.trace import trace_project
    from tools.extract_assets import extract, load_assets
    from tools.spc_trace import load_spc_blocks

    root = root or ROOT
    if rom is None:
        rom = load_rom(rom_path())
    verify_rom(rom)
    asm_dir = os.path.join(root, "asm")
    assets = load_assets(os.path.join(root, "config", "assets.yaml"))
    extract(rom, assets, os.path.join(root, "assets"))
    codemap = None
    emitted = None
    if not no_emit:
        from tools.layout import project_layout

        codemap = trace_project(rom, root)
        symbols = load_symbols(os.path.join(root, "symbols"))
        emitted = emit(
            rom,
            codemap,
            symbols,
            asm_dir,
            assets,
            load_spc_blocks(os.path.join(root, "config", "spc.yaml")),
            structs=load_project_structs(root),
            layout=project_layout(root, symbols),
        )
    out = os.path.join(root, "build", "mmx.sfc")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    if os.path.exists(out):
        os.remove(out)
    run_asar(os.path.join(asm_dir, "main.asm"), out)
    with open(out, "rb") as f:
        built = f.read()
    return BuildResult(rom, codemap, emitted, compare(built, rom), hashlib.sha1(built).hexdigest())


def check(no_emit=False, result=None, root=None):
    if result is None:
        result = build(no_emit, root=root)
    if result.emitted is not None:
        print(f"skipped overlapping instructions: {result.emitted.skipped}")
        print(f"unplaced symbols: {result.emitted.unplaced}")
        print(f"raw data refs: {result.emitted.raw_data_refs}")
        print(f"yield-dependent refs: {result.emitted.yield_dependent_refs}")
        print(f"yield-dependent refs by bank: {format_banks(result.emitted.yield_dependent_ref_banks)}")
        print(f"yield-dependent refs verified: {result.emitted.yield_verified_refs}")
        print(f"yield-dependent refs unverified: {result.emitted.yield_unverified_refs}")
        if result.emitted.yield_contradicted_refs:
            print(f"yield-dependent refs contradicted: {result.emitted.yield_contradicted_refs}")
        if result.codemap is not None and result.codemap.db_trace_split:
            print(f"db trace sites with several data banks: {format_split(result.codemap.db_trace_split)}")
        print(f"raw indirect: {result.emitted.raw_indirect}")
        print(f"raw jumps: {result.emitted.raw_jumps}")
        print(f"raw table words: {result.emitted.raw_table_words}")
        print(f"data table words: {result.emitted.data_table_words}")
        print(f"long data table words: {result.emitted.long_data_table_words}")
        print(f"offset words: {result.emitted.offset_words}")
        print(f"ram operands named: {result.emitted.ram_operands}")
        print(f"hardware operands named: {result.emitted.hardware_operands}")
        print(f"ram operands yield-dependent: {result.emitted.ram_operands_yield}")
        print(f"hardware operands yield-dependent: {result.emitted.hardware_operands_yield}")
        print(f"struct operands named: {result.emitted.struct_operands}")
        print(f"index struct operands named: {result.emitted.index_struct_operands}")
        print(f"index struct operands yield-dependent: {result.emitted.index_struct_operands_yield}")
        print(f"data pointer immediates: {result.emitted.data_pointer_immediates}")
        print(f"tables skipped: {result.emitted.tables_skipped}")
        print(f"spc code bytes: {result.emitted.spc_code_bytes}")
        print(f"spc pointer words: {result.emitted.spc_pointer_words}")
        print(f"spc raw branches: {result.emitted.spc_raw_branches}")
        print(f"spc upload entries typed: {result.emitted.spc_upload_entries_typed}, numeric: {result.emitted.spc_upload_entries_numeric}")
        print(f"spc headers typed: {result.emitted.spc_headers_typed}")
    if result.message is None:
        print(f"MATCH {result.sha1}")
        return 0
    print(result.message)
    return 1


if __name__ == "__main__":
    sys.path.insert(0, ROOT)
    sys.exit(check(no_emit="--no-emit" in sys.argv[1:]))
