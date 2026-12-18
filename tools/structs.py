import os
import re
from dataclasses import dataclass, field

import yaml

UPPER_SNAKE = re.compile(r"[A-Z][A-Z0-9]*(_[A-Z0-9]+)*$")
SNAKE_CASE = re.compile(r"[a-z][a-z0-9]*(_[a-z0-9]+)*$")
FIELD_KEYS = {"name", "offset", "size"}
STRUCT_KEYS = {"base", "fields"}
LIST_KEYS = {"base", "stride", "count"}


@dataclass
class Field:
    name: str
    offset: int
    size: int


@dataclass
class SlotList:
    base: int
    stride: int
    count: int

    def __post_init__(self):
        for key in ("base", "stride", "count"):
            if not _is_int(getattr(self, key)) or getattr(self, key) < 1:
                raise ValueError(f"slot list: {key} {getattr(self, key)!r} must be a positive integer")
        if self.base + self.stride * (self.count - 1) > 0xFFFF:
            raise ValueError(f"slot list at ${self.base:04X}: count {self.count} runs past the word range")


@dataclass
class Struct:
    name: str
    base: int | None
    fields: list = field(default_factory=list)
    lists: list = field(default_factory=list)
    _starts: object = field(default=None, init=False, repr=False, compare=False)
    _strides: object = field(default=None, init=False, repr=False, compare=False)

    def __post_init__(self):
        if not isinstance(self.name, str) or not SNAKE_CASE.match(self.name):
            raise ValueError(f"struct {self.name!r}: name must be snake_case")
        if self.base is not None and (not _is_int(self.base) or not 0 < self.base <= 0xFFFF):
            raise ValueError(f"struct {self.name}: base {self.base!r} must be a word above 0, or null")
        prefix = self.prefix
        taken = {}
        for f in self.fields:
            if not isinstance(f.name, str) or not UPPER_SNAKE.match(f.name):
                raise ValueError(f"struct {self.name}: field {f.name!r} must be UPPER_SNAKE")
            if not f.name.startswith(prefix):
                raise ValueError(f"struct {self.name}: field {f.name} must start with {prefix}")
            if not _is_int(f.offset) or not _is_int(f.size) or f.offset < 0 or f.size < 1 or f.offset + f.size > 0x100:
                raise ValueError(f"struct {self.name}: field {f.name} must fit in the direct page")
            for b in range(f.offset, f.offset + f.size):
                if b in taken:
                    raise ValueError(f"struct {self.name}: fields {taken[b]} and {f.name} overlap")
                taken[b] = f.name
        names = [f.name for f in self.fields]
        for name in names:
            if names.count(name) > 1:
                raise ValueError(f"struct {self.name}: field {name} is listed twice")

    @property
    def prefix(self):
        return self.name.upper() + "_"

    def slot_starts(self):
        if self._starts is None:
            self._starts = frozenset(l.base + k * l.stride for l in self.lists for k in range(l.count))
        return self._starts

    def strides(self):
        if self._strides is None:
            self._strides = frozenset(l.stride for l in self.lists)
        return self._strides

    def field_at(self, offset):
        for f in self.fields:
            if f.offset <= offset < f.offset + f.size:
                return f.name, offset - f.offset
        return None


def _is_int(value):
    return isinstance(value, int) and not isinstance(value, bool)


def _field(where, raw):
    if not isinstance(raw, dict) or set(raw) != FIELD_KEYS:
        raise ValueError(f"{where}: a field needs exactly name, offset and size")
    return Field(raw["name"], raw["offset"], raw["size"])


def _list(where, raw):
    if not isinstance(raw, dict) or set(raw) != LIST_KEYS:
        raise ValueError(f"{where}: a list needs exactly base, stride and count")
    return SlotList(raw["base"], raw["stride"], raw["count"])


def slot_struct(structs, value):
    for struct in structs.values():
        if struct.base == value or value in struct.slot_starts():
            return struct.name
    return None


def load_structs(path):
    if not os.path.exists(path):
        return {}
    with open(path, "r", encoding="utf-8") as f:
        raw = yaml.safe_load(f) or {}
    if not isinstance(raw, dict) or set(raw) - {"structs"}:
        raise ValueError("structs file must hold only a structs mapping")
    table = raw.get("structs") or {}
    if not isinstance(table, dict):
        raise ValueError("structs: expected a mapping")
    structs = {}
    bases = {}
    owners = {}
    for name, body in table.items():
        where = f"struct {name}"
        if not isinstance(body, dict) or not STRUCT_KEYS <= set(body) <= STRUCT_KEYS | {"lists"}:
            raise ValueError(f"{where}: needs base and fields, and may have lists")
        if not isinstance(body["fields"], list):
            raise ValueError(f"{where}: fields must be a list")
        if not isinstance(body.get("lists", []), list):
            raise ValueError(f"{where}: lists must be a list")
        struct = Struct(
            name,
            body["base"],
            [_field(where, f) for f in body["fields"]],
            [_list(where, l) for l in body.get("lists", [])],
        )
        if struct.base is not None:
            if struct.base in bases:
                raise ValueError(f"structs {bases[struct.base]} and {name} share base ${struct.base:04X}")
            bases[struct.base] = name
        for f in struct.fields:
            if f.name in owners:
                raise ValueError(f"field {f.name} is in structs {owners[f.name]} and {name}")
            owners[f.name] = name
        structs[name] = struct
    return structs


def load_project_structs(root):
    return load_structs(os.path.join(root, "config", "structs.yaml"))
