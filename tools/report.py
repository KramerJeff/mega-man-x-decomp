import os
import tempfile

from tools.suggest import suggest


def _fmt(addr):
    return f"${addr >> 16:02X}:{addr & 0xFFFF:04X}"


def _table_dict(table):
    if isinstance(table, dict):
        return dict(table)
    return dict(vars(table))


def report(rom, cm, symbols, emitted):
    by_bank = {}
    for addr, instr in cm.instrs.items():
        by_bank[addr >> 16] = by_bank.get(addr >> 16, 0) + instr.size
    reasons = {}
    for stop in cm.stops:
        reasons[stop.reason] = reasons.get(stop.reason, 0) + 1
    candidates = suggest(rom, cm)
    return {
        "code_bytes": sum(by_bank.values()),
        "code_bytes_by_bank": dict(sorted(by_bank.items())),
        "stops_by_reason": dict(sorted(reasons.items())),
        "stops": sorted((s.addr, s.reason) for s in cm.stops),
        "conflicts": len(cm.conflicts),
        "conflict_list": [(c.addr, c.first, c.second) for c in cm.conflicts],
        "inline_data_bytes": sum(getattr(cm, "inline_data", {}).values()),
        "skipped_overlaps": emitted.skipped,
        "unplaced_symbols": emitted.unplaced,
        "raw_branches": getattr(emitted, "raw_branches", 0),
        "auto_tables": [_table_dict(t) for t in getattr(cm, "auto_tables", [])],
        "immediate_candidates": [dict(vars(c)) for c in candidates if c.kind == "immediate"],
        "code_pointer_candidates": [dict(vars(c)) for c in candidates if c.kind == "table"][:50],
    }


def _flags(flags):
    return f"m{'8' if flags[0] else '16'} x{'8' if flags[1] else '16'}"


def render_markdown(r):
    lines = ["# Code coverage", "", "## Summary", "", "| Metric | Value |", "| --- | --- |"]
    lines.append(f"| Code bytes | {r['code_bytes']} |")
    lines.append(f"| Inline data bytes | {r['inline_data_bytes']} |")
    lines.append(f"| Stops | {len(r['stops'])} |")
    lines.append(f"| Conflicts | {r['conflicts']} |")
    lines.append(f"| Skipped overlapping instructions | {r['skipped_overlaps']} |")
    lines.append(f"| Unplaced symbols | {r['unplaced_symbols']} |")
    lines.append(f"| Raw branch operands | {r['raw_branches']} |")
    lines.append(f"| Auto jump tables | {len(r['auto_tables'])} |")
    lines.append(f"| Immediate candidates | {len(r['immediate_candidates'])} |")
    lines.append(f"| Table candidates | {len(r['code_pointer_candidates'])} |")
    lines += ["", "## Code bytes by bank", "", "| Bank | Bytes |", "| --- | --- |"]
    for bank, size in r["code_bytes_by_bank"].items():
        lines.append(f"| ${bank:02X} | {size} |")
    lines += ["", "## Stops by reason", "", "| Reason | Count |", "| --- | --- |"]
    for reason, count in r["stops_by_reason"].items():
        lines.append(f"| {reason} | {count} |")
    lines += ["", "## Stops", "", "| Address | Reason |", "| --- | --- |"]
    for addr, reason in r["stops"]:
        lines.append(f"| {_fmt(addr)} | {reason} |")
    lines += ["", "## Conflicts", "", "| Address | First | Second |", "| --- | --- | --- |"]
    for addr, first, second in r["conflict_list"]:
        lines.append(f"| {_fmt(addr)} | {_flags(first)} | {_flags(second)} |")
    lines += ["", "## Auto jump tables", "", "| Instruction | Table | Count |", "| --- | --- | --- |"]
    for t in r["auto_tables"]:
        lines.append(f"| {_fmt(t['at'])} | {_fmt(t['table'])} | {t['count']} |")
    lines += ["", "## Immediate candidates", "", "| At | Target | Kind | Score |", "| --- | --- | --- | --- |"]
    for c in r["immediate_candidates"]:
        lines.append(f"| {_fmt(c['at'])} | {_fmt(c['target'])} | {c['kind']} | {c['score']} |")
    lines += ["", "## Table candidates", "", "| At | Target | Kind | Score |", "| --- | --- | --- | --- |"]
    for c in r["code_pointer_candidates"]:
        lines.append(f"| {_fmt(c['at'])} | {_fmt(c['target'])} | {c['kind']} | {c['score']} |")
    return "\n".join(lines) + "\n"


def main():
    from tools.emit import emit
    from tools.rom import load_rom, rom_path
    from tools.symbols import load_symbols
    from tools.trace import trace_project

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    rom = load_rom(rom_path())
    cm = trace_project(rom, root)
    symbols = load_symbols(os.path.join(root, "symbols"))
    with tempfile.TemporaryDirectory() as tmp:
        emitted = emit(rom, cm, symbols, tmp)
    text = render_markdown(report(rom, cm, symbols, emitted))
    print(text)
    path = os.path.join(root, "docs", "COVERAGE.md")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


if __name__ == "__main__":
    main()
