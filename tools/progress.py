import glob
import os
import re
import sys

from tools.name_queue import routine_starts


def read_all(pattern):
    texts = []
    for path in glob.glob(pattern, recursive=True):
        with open(path, encoding="utf-8", errors="replace") as f:
            texts.append(f.read())
    return "\n".join(texts)


def has_word(text, name):
    return re.search(r"(?<![A-Za-z0-9_])" + re.escape(name) + r"(?![A-Za-z0-9_])", text) is not None


def progress(rom, cm, symbols, docs_dir):
    starts = routine_starts(cm)
    named_routines = [n for n in (symbols.name_for(a) for a in starts) if n is not None]
    named = [n for n in (symbols.name_for(a) for a in cm.labels) if n is not None]
    docs = read_all(os.path.join(docs_dir, "**", "*.md"))
    port_dir = os.path.join(os.path.dirname(os.path.abspath(docs_dir)), "port")
    port = read_all(os.path.join(port_dir, "**", "*.c")) if os.path.isdir(port_dir) else ""
    return {
        "rom_bytes": len(rom),
        "code_bytes": sum(i.size for i in cm.placed_instrs().values()),
        "labels": len(cm.labels),
        "named_labels": len(named),
        "documented": sum(1 for n in named if has_word(docs, n)),
        "ram_names": len(symbols.ram),
        "routines": len(starts),
        "named_routines": len(named_routines),
        "documented_routines": sum(1 for n in named_routines if has_word(docs, n)),
        "ported": sum(1 for n in named if has_word(port, n)) if port else 0,
    }


def table(result):
    total = result["rom_bytes"]
    rows = [
        ("ROM bytes", result["rom_bytes"], None),
        ("Traced as code (bytes)", result["code_bytes"], total),
        ("Labels", result["labels"], None),
        ("Named labels", result["named_labels"], result["labels"]),
        ("Documented labels", result["documented"], result["labels"]),
        ("RAM names", result["ram_names"], None),
        ("Routines", result["routines"], None),
        ("Named routines", result["named_routines"], result["routines"]),
        ("Documented routines", result["documented_routines"], result["routines"]),
        ("Ported to C", result["ported"], result["labels"]),
    ]
    lines = ["| Metric | Value | Percent |", "| --- | --- | --- |"]
    for name, value, base in rows:
        percent = f"{100 * value / base:.1f}%" if base else ""
        lines.append(f"| {name} | {value} | {percent} |")
    return "\n".join(lines)


def main():
    from tools.rom import load_rom, rom_path
    from tools.symbols import load_symbols
    from tools.trace import trace_project

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    rom = load_rom(rom_path())
    cm = trace_project(rom, root)
    symbols = load_symbols(os.path.join(root, "symbols"))
    print(table(progress(rom, cm, symbols, os.path.join(root, "docs"))))
    return 0


if __name__ == "__main__":
    sys.exit(main())
