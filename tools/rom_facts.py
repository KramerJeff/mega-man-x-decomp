import argparse
import hashlib
import os
import pickle
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

from tools.bank_facts import write_bank_facts
from tools.build_port import build_and_run
from tools.emit_data import ABSOLUTE_DATA_MODES
from tools.rom import load_rom, rom_path
from tools.trace import ENTRY_DB, _call_targets as call_targets, successors, trace_project
from tools.verify_port import MMX, ROOT, movies

FOLDER = ROOT / "build" / "facts"
SAVED = FOLDER / "all.pickle"
STOPS = {"PLB", "MVN", "MVP", "RTS", "RTL", "RTI"}
CALLS = {"JSR", "JSL"}


@dataclass
class Op:
    m8: set
    x8: set
    dbs: set
    dps: set
    x_min: int
    x_max: int
    y_min: int
    y_max: int

    def add(self, other):
        self.m8 |= other.m8
        self.x8 |= other.x8
        self.dbs |= other.dbs
        self.dps |= other.dps
        self.x_min = min(self.x_min, other.x_min)
        self.x_max = max(self.x_max, other.x_max)
        self.y_min = min(self.y_min, other.y_min)
        self.y_max = max(self.y_max, other.y_max)


@dataclass
class Facts:
    ops: dict = field(default_factory=dict)
    reads: dict = field(default_factory=dict)
    dma: dict = field(default_factory=dict)
    tasks: set = field(default_factory=set)

    def add(self, other):
        for address, op in other.ops.items():
            if address in self.ops:
                self.ops[address].add(op)
            else:
                self.ops[address] = op
        for address, readers in other.reads.items():
            self.reads.setdefault(address, set()).update(readers)
        for address, size in other.dma.items():
            self.dma[address] = max(size, self.dma.get(address, 0))
        self.tasks |= other.tasks


def _values(text):
    return {int(value, 16) for value in text.split(";")}


def read_facts(path):
    facts = Facts()
    with open(path, encoding="ascii") as file:
        for line in file:
            kind, rest = line.rstrip("\n").split(" ", 1)
            if kind == "task":
                facts.tasks.add(rest)
                continue
            parts = rest.split(" ")
            address = int(parts[0], 16)
            if kind == "op":
                ends = [int(value, 16) for value in parts[5:9]]
                facts.ops[address] = Op(_values(parts[1]), _values(parts[2]), _values(parts[3]), _values(parts[4]), *ends)
            elif kind == "read":
                reader = int(parts[2], 16)
                for at in range(address, address + int(parts[1])):
                    facts.reads.setdefault(at, set()).add(reader)
            elif kind == "dma":
                facts.dma[address] = max(int(parts[1]), facts.dma.get(address, 0))
            else:
                raise ValueError(f"unknown line {line!r}")
    return facts


def run_original(folder, name, lines, facts=None, against=None, rom=None):
    path = Path(folder) / f"{name}.txt"
    if path.exists():
        path = path.with_suffix(".movie")
    path.write_text("\n".join(lines) + "\n", newline="\n")
    command = [str(MMX), str(rom or rom_path()), "--movie", str(path)]
    if facts:
        command += ["--facts", str(facts)]
    if against:
        command += ["--against", str(against)]
    if not facts and not against:
        command.append("--original")
    return subprocess.run(command, capture_output=True, text=True)


def carried_banks(cm, facts):
    banks = {}
    for address, op in facts.ops.items():
        if address in cm.instrs:
            banks[address] = next(iter(op.dbs)) if len(op.dbs) == 1 else None
    work = [address for address, bank in banks.items() if bank is not None]
    fixed = set(banks)

    def reach(address, bank):
        if address not in cm.instrs or address in fixed:
            return
        merged = bank if banks.get(address, bank) == bank else None
        if address not in banks or banks[address] != merged:
            banks[address] = merged
            work.append(address)

    while work:
        address = work.pop()
        instr = cm.instrs[address]
        if instr.mnemonic in STOPS:
            continue
        if instr.mnemonic in CALLS:
            callees = call_targets(cm, instr)
            for callee in callees:
                reach(callee, banks[address])
            if not callees or any(set(cm.callee_db_exits.get(callee, ())) != {ENTRY_DB} for callee in callees):
                continue
        for following, _ in successors(cm, instr):
            reach(following, banks[address])
    return {address: bank for address, bank in banks.items() if bank is not None}


def save_bank_facts(facts):
    rom = load_rom(rom_path())
    cm = trace_project(rom, ROOT)
    banks = carried_banks(cm, facts)
    wanted = {
        address for address, instr in cm.instrs.items()
        if instr.mode in ABSOLUTE_DATA_MODES and instr.operand >= 0x8000 and cm.data_bank.get(address) is None
    }
    kept = {address: banks[address] for address in wanted if address in banks}
    write_bank_facts(ROOT / "config" / "db_facts.yaml", hashlib.sha1(rom).hexdigest(), kept, set(facts.ops))
    print(f"data bank facts: {len(kept)} of {len(wanted)}")


def load_facts():
    with open(SAVED, "rb") as file:
        return pickle.load(file)


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("--frames", type=int, default=3000)
    parser.add_argument("--seeds", type=int, default=2)
    parser.add_argument("--only", default="")
    parser.add_argument("--add", action="store_true")
    parser.add_argument("--save", action="store_true")
    options = parser.parse_args(argv)
    if options.save:
        save_bank_facts(load_facts())
        return 0
    if build_and_run(run_tests=False) != 0:
        return 1
    FOLDER.mkdir(parents=True, exist_ok=True)
    chosen = [movie for movie in movies(options.frames, options.seeds) if movie[0].startswith(options.only)]
    facts = load_facts() if options.add else Facts()
    failed = 0

    def run(movie):
        log = FOLDER / f"{movie[0]}.log"
        return movie[0], log, run_original(FOLDER, *movie, facts=log)

    with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) - 1)) as pool:
        for name, log, done in pool.map(run, chosen):
            print(f"{name}: {done.stdout.splitlines()[-1] if done.stdout else done.stderr[-300:]}", flush=True)
            failed += done.returncode != 0
            if done.returncode == 0:
                facts.add(read_facts(log))
                log.unlink()
    with open(SAVED, "wb") as file:
        pickle.dump(facts, file)
    print(f"instructions seen: {len(facts.ops)}, ROM bytes read: {len(facts.reads)}, DMA sources: {len(facts.dma)}, task lines: {len(facts.tasks)}")
    return 1 if failed else 0


if __name__ == "__main__":
    from tools.rom_facts import main as run

    sys.exit(run())
