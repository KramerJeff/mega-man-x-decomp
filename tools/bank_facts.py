import os
from dataclasses import dataclass, field

import yaml

from tools.rom import fmt_addr, parse_snes_addr

PER_LINE = 8


@dataclass
class BankFacts:
    sha1: str
    banks: dict = field(default_factory=dict)
    seen: set = field(default_factory=set)


def load_bank_facts(path):
    if not os.path.exists(path):
        return None
    with open(path, encoding="utf-8") as file:
        data = yaml.safe_load(file)
    facts = BankFacts(data["sha1"])
    for section in ("seen", "follows"):
        for bank, addresses in (data.get(section) or {}).items():
            listed = [parse_snes_addr(address) for address in addresses]
            facts.banks.update(dict.fromkeys(listed, int(bank.lstrip("$"), 16)))
            if section == "seen":
                facts.seen.update(listed)
    return facts


def write_bank_facts(path, sha1, banks, seen):
    lines = [f"sha1: {sha1}"]
    for section, wanted in (("seen", True), ("follows", False)):
        lines.append(f"{section}:")
        chosen = sorted(address for address in banks if (address in seen) == wanted)
        for bank in sorted({banks[address] for address in chosen}):
            lines.append(f'  "${bank:02X}": [')
            names = [f'"{fmt_addr(address)}"' for address in chosen if banks[address] == bank]
            lines += ["    " + ", ".join(names[i:i + PER_LINE]) + "," for i in range(0, len(names), PER_LINE)]
            lines.append("  ]")
    with open(path, "w", encoding="utf-8", newline="\n") as file:
        file.write("\n".join(lines) + "\n")
