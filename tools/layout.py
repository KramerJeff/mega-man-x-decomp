import os
import re
from dataclasses import dataclass

import yaml

from tools.rom import canonical, fmt_addr, parse_snes_addr
from tools.symbols import is_ram_address

PATH = re.compile(r"(?:[a-z][a-z0-9]*(?:_[a-z0-9]+)*/)+[a-z][a-z0-9]*(?:_[a-z0-9]+)*\.asm$")
RESERVED = re.compile(r"(?:bank_[0-9a-f]{2}|main)\.asm$")
KEYS = {"path", "start", "end"}
INCSRC = re.compile(r'incsrc "([^"]+)"$')
INCBIN = 'incbin "../assets/'
AUTO_PREFIXES = ("code", "data", "jtbl")


@dataclass(frozen=True)
class Piece:
    path: str
    bank: int
    start: int
    end: int
    start_name: str = None
    end_name: str = None


def _resolve(where, value, symbols):
    if isinstance(value, str) and value.startswith("$"):
        try:
            addr = canonical(parse_snes_addr(value))
        except ValueError as error:
            raise ValueError(f"{where}: {error}") from None
        return addr, symbols.name_for(addr)
    addr = symbols.by_name.get(value) if isinstance(value, str) else None
    if addr is not None and not is_ram_address(addr):
        return canonical(addr), value
    raise ValueError(f"{where}: unknown symbol {value!r}")


def _check_path(where, path):
    if not isinstance(path, str) or not PATH.match(path):
        raise ValueError(f"{where}: path {path!r} must be lower-case dir/name.asm with snake_case parts")
    if RESERVED.match(path.rsplit("/", 1)[-1]):
        raise ValueError(f"{where}: path {path!r} may not be named bank_XX.asm or main.asm")


def load_layout(path, symbols):
    if not os.path.exists(path):
        return []
    with open(path, "r", encoding="utf-8") as f:
        raw = yaml.safe_load(f) or {}
    if not isinstance(raw, dict) or set(raw) - {"files"}:
        raise ValueError("layout file must hold only a files list")
    entries = raw.get("files") or []
    if not isinstance(entries, list):
        raise ValueError("files: expected a list")
    pieces = []
    for index, entry in enumerate(entries):
        where = f"layout entry {index}"
        if not isinstance(entry, dict):
            raise ValueError(f"{where}: expected a mapping")
        unknown = set(entry) - KEYS
        if unknown:
            raise ValueError(f"{where}: unknown keys {', '.join(sorted(unknown))}")
        missing = KEYS - set(entry)
        if missing:
            raise ValueError(f"{where}: needs {', '.join(sorted(missing))}")
        _check_path(where, entry["path"])
        where = f"layout piece {entry['path']}"
        start, start_name = _resolve(where, entry["start"], symbols)
        end, end_name = _resolve(where, entry["end"], symbols)
        if start >> 16 != end >> 16:
            raise ValueError(f"{where}: start {fmt_addr(start)} and end {fmt_addr(end)} are in different banks")
        if end <= start:
            raise ValueError(f"{where}: end {fmt_addr(end)} is not after start {fmt_addr(start)}")
        pieces.append(Piece(entry["path"], start >> 16, start, end, start_name, end_name))
    seen = set()
    for piece in pieces:
        if piece.path in seen:
            raise ValueError(f"two layout pieces share the path {piece.path}")
        seen.add(piece.path)
    ordered = sorted(pieces, key=lambda p: p.start)
    for first, second in zip(ordered, ordered[1:]):
        if second.start < first.end:
            raise ValueError(f"layout pieces {first.path} and {second.path} overlap")
    return pieces


def _label_lines(addr, name):
    if name:
        return {f"{name}:"}
    return {f"{prefix}_{addr:06X}:" for prefix in AUTO_PREFIXES}


def _label_indexes(lines):
    indexes = {}
    for index, line in enumerate(lines):
        if line.endswith(":"):
            indexes.setdefault(line, index)
    return indexes


def _find(label_indexes, piece, addr, name):
    found = [label_indexes[label] for label in _label_lines(addr, name) if label in label_indexes]
    if found:
        return min(found)
    hint = "" if name else "; give the symbol name as the bound, or name the address in symbols/rom.txt"
    raise ValueError(f"layout piece {piece.path}: no label line for {fmt_addr(addr)}{hint}")


def _assets_prefix(path):
    return 'incbin "' + "../" * (path.count("/") + 1) + "assets/"


def _to_piece(path, line):
    return _assets_prefix(path) + line[len(INCBIN):] if line.startswith(INCBIN) else line


def _from_piece(path, line):
    prefix = _assets_prefix(path)
    return INCBIN + line[len(prefix):] if line.startswith(prefix) else line


def split_bank(bank, lines, pieces):
    spans = []
    label_indexes = _label_indexes(lines)
    for piece in pieces:
        if piece.bank != bank:
            continue
        first = _find(label_indexes, piece, piece.start, piece.start_name)
        last = _find(label_indexes, piece, piece.end, piece.end_name)
        if last <= first:
            raise ValueError(f"layout piece {piece.path}: end label {fmt_addr(piece.end)} is not after its start label")
        spans.append((first, last, piece))
    spans.sort(key=lambda s: s[0])
    for (_, last, one), (first, _, other) in zip(spans, spans[1:]):
        if first < last:
            raise ValueError(f"layout pieces {one.path} and {other.path} overlap")
    out = []
    files = {}
    cursor = 0
    for first, last, piece in spans:
        out.extend(lines[cursor:first])
        out.append(f'incsrc "{piece.path}"')
        files[piece.path] = [_to_piece(piece.path, line) for line in lines[first:last]]
        cursor = last
    out.extend(lines[cursor:])
    return out, files


def write_lines(path, lines):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def _read(path):
    with open(path, "r", encoding="utf-8") as f:
        return f.read().splitlines()


def bank_view(asm_dir, bank):
    lines = []
    for line in _read(os.path.join(asm_dir, f"bank_{bank:02X}.asm")):
        found = INCSRC.match(line)
        if found:
            path = found.group(1)
            lines.extend(_from_piece(path, inner) for inner in _read(os.path.join(asm_dir, path)))
        else:
            lines.append(line)
    return lines


def project_layout(root, symbols):
    return load_layout(os.path.join(root, "config", "layout.yaml"), symbols)
