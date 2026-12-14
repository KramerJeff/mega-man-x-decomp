import argparse
import os
import sys
from dataclasses import dataclass, field

import yaml

from tools.rom import ROM_SHA1, canonical, fmt_addr, parse_snes_addr

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONFIG = os.path.join(ROOT, "config", "db_trace.yaml")
KINDS = ("resume", "start")


@dataclass
class TraceSite:
    dbs: set
    hits: int
    kind: str


@dataclass
class DbTrace:
    sha1: str
    sites: dict = field(default_factory=dict)

    def resume_values(self):
        return {a: frozenset(s.dbs) for a, s in self.sites.items() if s.kind == "resume"}


def _parse_line(number, line):
    parts = line.split(",")
    if len(parts) != 4 or parts[0] not in KINDS:
        raise ValueError(f"line {number}: expected kind,pc,slot,db, got {line!r}")
    kind, pc, slot, db = parts
    try:
        return kind, canonical(int(pc, 16)), int(slot), int(db, 16)
    except ValueError:
        raise ValueError(f"line {number}: expected hex pc, decimal slot and hex db, got {line!r}") from None


def import_log(path, rom_sha, existing=None):
    with open(path, encoding="utf-8") as f:
        lines = [line.strip() for line in f]
    lines = [line for line in lines if line]
    if not lines or not lines[0].startswith("sha1 "):
        raise ValueError("log has no sha1 line")
    log_sha = lines[0].split()[1].lower()
    if log_sha != rom_sha:
        raise ValueError(f"log sha1 {log_sha} does not match the ROM sha1 {rom_sha}")
    if existing is not None and existing.sha1 != rom_sha:
        raise ValueError(f"config sha1 {existing.sha1} does not match the ROM sha1 {rom_sha}")
    sites = {}
    if existing is not None:
        sites = {a: TraceSite(set(s.dbs), s.hits, s.kind) for a, s in existing.sites.items()}
    for number, line in enumerate(lines[1:], start=2):
        kind, pc, _, db = _parse_line(number, line)
        site = sites.setdefault(pc, TraceSite(set(), 0, kind))
        if site.kind != kind:
            raise ValueError(f"line {number}: {fmt_addr(pc)} is logged with two kinds, {site.kind} and {kind}")
        site.dbs.add(db)
        site.hits += 1
    return DbTrace(rom_sha, sites)


def load_db_trace(path):
    if not os.path.exists(path):
        return DbTrace(ROM_SHA1, {})
    with open(path, encoding="utf-8") as f:
        data = yaml.safe_load(f) or {}
    sites = {}
    for addr, entry in (data.get("sites") or {}).items():
        dbs = {int(str(d).lstrip("$"), 16) for d in entry["dbs"]}
        sites[parse_snes_addr(addr)] = TraceSite(dbs, int(entry["hits"]), entry["kind"])
    return DbTrace(str(data.get("sha1", ROM_SHA1)), sites)


def write_db_trace(path, trace):
    lines = [f"sha1: {trace.sha1}"]
    if not trace.sites:
        lines.append("sites: {}")
    else:
        lines.append("sites:")
        for addr in sorted(trace.sites):
            site = trace.sites[addr]
            dbs = ", ".join(f'"${d:02X}"' for d in sorted(site.dbs))
            lines.append(f'  "{fmt_addr(addr)}": {{dbs: [{dbs}], hits: {site.hits}, kind: {site.kind}}}')
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("log")
    parser.add_argument("--config", default=CONFIG)
    args = parser.parse_args(argv)
    try:
        trace = import_log(args.log, ROM_SHA1, load_db_trace(args.config))
    except ValueError as error:
        print(f"FAILED {error}")
        return 1
    write_db_trace(args.config, trace)
    split = sum(1 for s in trace.sites.values() if len(s.dbs) > 1)
    print(f"sites: {len(trace.sites)}, with several data banks: {split}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
