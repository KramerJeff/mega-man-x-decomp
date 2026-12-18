import os
import tempfile

from tools.check_build import format_banks
from tools.rom import fmt_addr
from tools.suggest import suggest


def _auto_table(table):
    return {
        "at": table.at,
        "table": table.table,
        "count": table.count,
        "bank": table.bank,
        "auto": table.auto,
    }


def _candidate(c):
    return {"at": c.at, "target": c.target, "kind": c.kind, "score": c.score}


def _parse(text):
    return int(text[1:3] + text[4:], 16)


def _waiting(cm):
    return [
        (kind, text)
        for kind, text in cm.unused_hints
        if kind in ("returns", "inline_args") and _parse(text) in cm.instrs
    ]


def report(rom, cm, symbols, emitted, with_suggest=True, layout=()):
    by_bank = {}
    for addr, instr in cm.placed_instrs().items():
        by_bank[addr >> 16] = by_bank.get(addr >> 16, 0) + instr.size
    reasons = {}
    for stop in cm.stops:
        reasons[stop.reason] = reasons.get(stop.reason, 0) + 1
    candidates = suggest(rom, cm) if with_suggest else []
    waiting = _waiting(cm)
    tables = [_candidate(c) for c in candidates if c.kind == "table"]
    return {
        "code_bytes": sum(by_bank.values()),
        "code_bytes_by_bank": dict(sorted(by_bank.items())),
        "stops_by_reason": dict(sorted(reasons.items())),
        "stops": sorted((s.addr, s.reason) for s in cm.stops),
        "conflicts": len(cm.conflicts),
        "conflict_list": sorted((c.addr, c.first, c.second) for c in cm.conflicts),
        "inline_data_bytes": sum(cm.inline_data.values()),
        "skipped_overlaps": emitted.skipped,
        "unplaced_symbols": emitted.unplaced,
        "raw_branches": emitted.raw_branches,
        "raw_jumps": emitted.raw_jumps,
        "raw_indirect": emitted.raw_indirect,
        "raw_table_words": emitted.raw_table_words,
        "raw_data_refs": emitted.raw_data_refs,
        "yield_dependent_refs": emitted.yield_dependent_refs,
        "yield_dependent_ref_banks": dict(emitted.yield_dependent_ref_banks),
        "spc_code_bytes": emitted.spc_code_bytes,
        "spc_raw_branches": emitted.spc_raw_branches,
        "tables_skipped": emitted.tables_skipped,
        "waiting_hints": waiting,
        "unused_hints": [h for h in cm.unused_hints if h not in waiting],
        "auto_tables": sorted((_auto_table(t) for t in cm.auto_tables), key=lambda t: t["at"]),
        "immediate_candidates": [_candidate(c) for c in candidates if c.kind == "immediate"],
        "table_candidates": tables[:50],
        "table_candidates_total": len(tables),
        "layout": list(layout),
    }


def _flags(flags):
    return f"m{'8' if flags[0] else '16'} x{'8' if flags[1] else '16'}"


def _bound(addr, name):
    return f"{name} ({fmt_addr(addr)})" if name else fmt_addr(addr)


def render_markdown(r):
    lines = ["# Code coverage", "", "## Summary", "", "| Metric | Value |", "| --- | --- |"]
    lines.append(f"| Code bytes | {r['code_bytes']} |")
    lines.append(f"| Inline data bytes | {r['inline_data_bytes']} |")
    lines.append(f"| Stops | {len(r['stops'])} |")
    lines.append(f"| Conflicts | {r['conflicts']} |")
    lines.append(f"| Skipped overlapping instructions | {r['skipped_overlaps']} |")
    lines.append(f"| Unplaced symbols | {r['unplaced_symbols']} |")
    lines.append(f"| Raw branch operands | {r['raw_branches']} |")
    lines.append(f"| Raw jumps | {r['raw_jumps']} |")
    lines.append(f"| Raw indirect jumps | {r['raw_indirect']} |")
    lines.append(f"| Raw table words | {r['raw_table_words']} |")
    lines.append(f"| Raw data refs | {r['raw_data_refs']} |")
    lines.append(f"| Yield-dependent refs | {r['yield_dependent_refs']} |")
    lines.append(f"| Yield-dependent refs by bank | {format_banks(r['yield_dependent_ref_banks'])} |")
    lines.append(f"| Tables skipped | {r['tables_skipped']} |")
    lines.append(f"| SPC code bytes | {r['spc_code_bytes']} |")
    lines.append(f"| SPC raw branches | {r['spc_raw_branches']} |")
    lines.append(f"| Unused hints | {len(r['unused_hints'])} |")
    lines.append(f"| Waiting for callers | {len(r['waiting_hints'])} |")
    lines.append(f"| Auto jump tables | {len(r['auto_tables'])} |")
    lines.append(f"| Immediate candidates | {len(r['immediate_candidates'])} |")
    lines.append(f"| Table candidates | {r['table_candidates_total']} |")
    lines += ["", "## Code bytes by bank", "", "| Bank | Bytes |", "| --- | --- |"]
    for bank, size in r["code_bytes_by_bank"].items():
        lines.append(f"| ${bank:02X} | {size} |")
    lines += ["", "## Stops by reason", "", "| Reason | Count |", "| --- | --- |"]
    for reason, count in r["stops_by_reason"].items():
        lines.append(f"| {reason} | {count} |")
    lines += ["", "## Stops", "", "| Address | Reason |", "| --- | --- |"]
    for addr, reason in r["stops"]:
        lines.append(f"| {fmt_addr(addr)} | {reason} |")
    lines += ["", "## Conflicts", "", "| Address | First | Second |", "| --- | --- | --- |"]
    for addr, first, second in r["conflict_list"]:
        lines.append(f"| {fmt_addr(addr)} | {_flags(first)} | {_flags(second)} |")
    lines += ["", "## Unused hints", "", "| Kind | Address |", "| --- | --- |"]
    for kind, address in r["unused_hints"]:
        lines.append(f"| {kind} | {address} |")
    lines += ["", "## Waiting for callers", "", "| Kind | Address |", "| --- | --- |"]
    for kind, address in r["waiting_hints"]:
        lines.append(f"| {kind} | {address} |")
    lines += ["", "## Auto jump tables", "", "| Instruction | Table | Count |", "| --- | --- | --- |"]
    for t in r["auto_tables"]:
        lines.append(f"| {fmt_addr(t['at'])} | {fmt_addr(t['table'])} | {t['count']} |")
    lines += ["", "## Immediate candidates", "", "| At | Target | Kind | Score |", "| --- | --- | --- | --- |"]
    for c in r["immediate_candidates"]:
        lines.append(f"| {fmt_addr(c['at'])} | {fmt_addr(c['target'])} | {c['kind']} | {c['score']} |")
    lines += ["", "## Table candidates", "", "| At | Target | Kind | Score |", "| --- | --- | --- | --- |"]
    for c in r["table_candidates"]:
        lines.append(f"| {fmt_addr(c['at'])} | {fmt_addr(c['target'])} | {c['kind']} | {c['score']} |")
    lines += ["", "## File layout", "", "| Path | Bank | Start | End | Bytes |", "| --- | --- | --- | --- | --- |"]
    for p in r["layout"]:
        lines.append(f"| {p.path} | ${p.bank:02X} | {_bound(p.start, p.start_name)} | {_bound(p.end, p.end_name)} | {p.end - p.start} |")
    if not r["layout"]:
        lines.append("| none | | | | |")
    return "\n".join(lines) + "\n"


def main():
    from tools.emit import emit
    from tools.extract_assets import load_assets
    from tools.layout import project_layout
    from tools.rom import load_rom, rom_path
    from tools.spc_trace import load_spc_blocks
    from tools.structs import load_project_structs
    from tools.symbols import load_symbols
    from tools.trace import trace_project

    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    rom = load_rom(rom_path())
    cm = trace_project(rom, root)
    symbols = load_symbols(os.path.join(root, "symbols"))
    layout = project_layout(root, symbols)
    with tempfile.TemporaryDirectory() as tmp:
        emitted = emit(
            rom,
            cm,
            symbols,
            tmp,
            load_assets(os.path.join(root, "config", "assets.yaml")),
            load_spc_blocks(os.path.join(root, "config", "spc.yaml")),
            structs=load_project_structs(root),
            layout=layout,
        )
    text = render_markdown(report(rom, cm, symbols, emitted, layout=layout))
    print(text)
    path = os.path.join(root, "docs", "COVERAGE.md")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


if __name__ == "__main__":
    main()
