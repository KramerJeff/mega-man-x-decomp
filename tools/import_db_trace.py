import argparse
import hashlib
import os
import sys
from dataclasses import dataclass, field

import yaml

from tools.rom import ROM_SHA1, canonical, fmt_addr, parse_snes_addr

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONFIG = os.path.join(ROOT, "config", "db_trace.yaml")
FIELDS = {"resume": 5, "start": 4}
LINE_HASH_CHARS = 16


@dataclass
class TraceSite:
    dbs: set
    lines: int
    callers: set = field(default_factory=set)


@dataclass
class DbTrace:
    sha1: str
    sites: dict = field(default_factory=dict)
    seen: set = field(default_factory=set)

    def resume_values(self):
        return {pc: frozenset(s.dbs) for (kind, pc), s in self.sites.items() if kind == "resume"}

    def callers(self):
        out = {}
        for (kind, pc), site in self.sites.items():
            if kind == "resume":
                for caller in site.callers:
                    out.setdefault(caller, set()).add(pc)
        return out


def _parse_line(number, line):
    parts = line.split(",")
    if not parts or FIELDS.get(parts[0]) != len(parts):
        raise ValueError(f"line {number}: expected resume,pc,slot,db,chain or start,pc,slot,db, got {line!r}")
    try:
        pc = canonical(int(parts[1], 16))
        int(parts[2])
        db = int(parts[3], 16)
        chain = {canonical(int(w, 16)) for w in parts[4].split("+") if w} if len(parts) == 5 else set()
    except ValueError:
        raise ValueError(f"line {number}: expected hex pc, decimal slot, hex db and hex chain words, got {line!r}") from None
    return parts[0], pc, db, chain


def _line_hash(line):
    return hashlib.sha1(line.encode("utf-8")).hexdigest()[:LINE_HASH_CHARS]


def import_log(path, rom_sha, existing=None):
    with open(path, encoding="utf-8") as f:
        lines = [line.strip() for line in f]
    lines = [line for line in lines if line]
    if not lines or not lines[0].startswith("sha1 "):
        raise ValueError("log has no sha1 line; check the sha1 line at the top of the log")
    log_sha = lines[0].split()[1].lower()
    if log_sha != rom_sha:
        raise ValueError(
            f"log sha1 {log_sha} does not match the ROM sha1 {rom_sha}; check the sha1 line at the top of the log "
            "and that Mesen2 ran the target ROM"
        )
    if existing is not None and existing.sha1 != rom_sha:
        raise ValueError(f"config sha1 {existing.sha1} does not match the ROM sha1 {rom_sha}")
    sites = {}
    seen = set()
    if existing is not None:
        sites = {k: TraceSite(set(s.dbs), s.lines, set(s.callers)) for k, s in existing.sites.items()}
        seen = set(existing.seen)
    for number, line in enumerate(lines[1:], start=2):
        kind, pc, db, chain = _parse_line(number, line)
        key = _line_hash(line)
        if key in seen:
            continue
        seen.add(key)
        site = sites.setdefault((kind, pc), TraceSite(set(), 0, set()))
        site.dbs.add(db)
        site.lines += 1
        site.callers |= chain
    return DbTrace(rom_sha, sites, seen)


def _site_key(text):
    kind, addr = text.split(" ", 1)
    return kind, parse_snes_addr(addr)


def load_db_trace(path):
    if not os.path.exists(path):
        return DbTrace(ROM_SHA1, {})
    with open(path, encoding="utf-8") as f:
        data = yaml.safe_load(f) or {}
    sites = {}
    for text, entry in (data.get("sites") or {}).items():
        dbs = {int(str(d).lstrip("$"), 16) for d in entry["dbs"]}
        callers = {parse_snes_addr(c) for c in entry.get("callers") or ()}
        sites[_site_key(text)] = TraceSite(dbs, int(entry["lines"]), callers)
    return DbTrace(str(data.get("sha1", ROM_SHA1)), sites, set(data.get("seen") or ()))


def write_db_trace(path, trace):
    lines = [f"sha1: {trace.sha1}"]
    if not trace.sites:
        lines.append("sites: {}")
    else:
        lines.append("sites:")
        for kind, addr in sorted(trace.sites, key=lambda k: (k[1], k[0])):
            site = trace.sites[(kind, addr)]
            dbs = ", ".join(f'"${d:02X}"' for d in sorted(site.dbs))
            callers = ", ".join(f'"{fmt_addr(c)}"' for c in sorted(site.callers))
            lines.append(f'  "{kind} {fmt_addr(addr)}": {{dbs: [{dbs}], lines: {site.lines}, callers: [{callers}]}}')
    if not trace.seen:
        lines.append("seen: []")
    else:
        lines.append("seen:")
        lines.extend(f'  - "{h}"' for h in sorted(trace.seen))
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
