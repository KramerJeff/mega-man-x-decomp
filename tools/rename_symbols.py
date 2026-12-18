import glob
import os
import re
import sys

from tools.rom import canonical, is_rom_address
from tools.structs import UPPER_SNAKE, load_project_structs
from tools.symbols import LABEL, SymbolError, load_symbols

CODE_NAME = re.compile(r"^code_([0-9A-F]{2})([0-9A-F]{4})$")
SYMBOL_LINE = re.compile(r"^(\s*)(\S+)(\s*=.*)$", re.S)


def read(path):
    with open(path, "r", encoding="utf-8", newline="") as f:
        return f.read()


def write(path, text):
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write(text)


def _field_owners(structs):
    return {f.name: s for s in structs.values() for f in s.fields}


def validate(pairs, sym, structs=None):
    olds = [o for o, _ in pairs]
    news = [n for _, n in pairs]
    owners = _field_owners(structs or {})
    additions = {}
    for old, new in pairs:
        if new in owners:
            raise SymbolError(f"{new} already exists")
        if old in owners:
            prefix = owners[old].prefix
            if not UPPER_SNAKE.match(new) or not new.startswith(prefix):
                raise SymbolError(f"{new} must be UPPER_SNAKE and start with {prefix}")
            if new in sym.by_name or news.count(new) > 1 or olds.count(old) > 1:
                raise SymbolError(f"{new} clashes with another name")
            continue
        if not LABEL.match(new):
            raise SymbolError(f"invalid label name {new}")
        if new.startswith(("code_", "data_")):
            raise SymbolError(f"{new} uses a reserved prefix")
        if new in sym.by_name:
            raise SymbolError(f"{new} already exists")
        if news.count(new) > 1:
            raise SymbolError(f"{new} appears twice in the batch")
        if olds.count(old) > 1:
            raise SymbolError(f"{old} appears twice in the batch")
        if old in sym.by_name:
            continue
        match = CODE_NAME.match(old)
        if not match:
            raise SymbolError(f"unknown symbol {old}")
        addr = (int(match.group(1), 16) << 16) | int(match.group(2), 16)
        if not is_rom_address(addr):
            raise SymbolError(f"{old} is not a ROM address")
        if sym.name_for(addr) is not None:
            raise SymbolError(f"{old} is already named {sym.name_for(addr)}")
        if canonical(addr) in {canonical(a) for a in additions.values()}:
            raise SymbolError(f"{old} duplicates another code_ name in the batch")
        additions[old] = addr
    return additions


def rename(pairs, root, dry_run=False):
    pairs = list(pairs)
    sym_dir = os.path.join(root, "symbols")
    sym = load_symbols(sym_dir)
    structs = load_project_structs(root)
    additions = validate(pairs, sym, structs)
    mapping = dict(pairs)
    new_texts = {}
    for name in ("rom.txt", "ram.txt"):
        path = os.path.join(sym_dir, name)
        if not os.path.exists(path):
            continue
        text = read(path)
        out = []
        for line in text.splitlines(keepends=True):
            body = line.rstrip("\r\n")
            ending = line[len(body):]
            match = SYMBOL_LINE.match(body)
            if match and match.group(2) in mapping:
                body = match.group(1) + mapping[match.group(2)] + match.group(3)
            out.append(body + ending)
        new_texts[path] = "".join(out)
    if additions:
        path = os.path.join(sym_dir, "rom.txt")
        text = new_texts.get(path, "")
        ending = "\r\n" if "\r\n" in text else "\n"
        if text and not text.endswith("\n"):
            text += ending
        for old, addr in additions.items():
            text += f"{mapping[old]} = ${addr >> 16:02X}:{addr & 0xFFFF:04X}{ending}"
        new_texts[path] = text
    word = re.compile(r"(?<![A-Za-z0-9_])(" + "|".join(re.escape(o) for o in mapping) + r")(?![A-Za-z0-9_])")
    fields = {o: n for o, n in mapping.items() if o in _field_owners(structs)}
    if fields:
        path = os.path.join(root, "config", "structs.yaml")
        field_word = re.compile(r"(?<![A-Za-z0-9_])(" + "|".join(re.escape(o) for o in fields) + r")(?![A-Za-z0-9_])")
        new_texts[path] = field_word.sub(lambda m: fields[m.group(1)], read(path))
    layout_path = os.path.join(root, "config", "layout.yaml")
    if os.path.exists(layout_path):
        bound = re.compile(
            r"((?:start|end):\s*)(" + "|".join(re.escape(o) for o in mapping) + r")(?![A-Za-z0-9_])"
        )
        text = read(layout_path)
        replaced = bound.sub(lambda m: m.group(1) + mapping[m.group(2)], text)
        if replaced != text:
            new_texts[layout_path] = replaced
    indexed = re.compile(
        r"(\bsymbol:\s*[\"']?)(" + "|".join(re.escape(o) for o in mapping) + r")(?![A-Za-z0-9_])"
    )
    for name in ("hints.yaml", "hints_generated.yaml"):
        path = os.path.join(root, "config", name)
        if os.path.exists(path):
            text = read(path)
            replaced = indexed.sub(lambda m: m.group(1) + mapping[m.group(2)], text)
            if replaced != text:
                new_texts[path] = replaced
    for path in sorted(glob.glob(os.path.join(root, "docs", "**", "*.md"), recursive=True)):
        text = read(path)
        replaced = word.sub(lambda m: mapping[m.group(1)], text)
        if replaced != text:
            new_texts[path] = replaced
    changed = []
    for path, text in new_texts.items():
        if os.path.exists(path) and read(path) == text:
            continue
        changed.append(path)
    if not dry_run:
        for path in changed:
            write(path, new_texts[path])
    return changed


def main(argv):
    dry_run = "--dry-run" in argv
    pairs = []
    for arg in argv:
        if arg == "--dry-run":
            continue
        if arg.count("=") != 1:
            print(f"bad argument {arg}; use old=new")
            return 2
        pairs.append(tuple(arg.split("=")))
    if not pairs:
        print("usage: python -m tools.rename_symbols old=new [old=new ...] [--dry-run]")
        return 2
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    try:
        changed = rename(pairs, root, dry_run)
    except SymbolError as error:
        print(f"refused: {error}")
        return 1
    for path in changed:
        print(os.path.relpath(path, root))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
