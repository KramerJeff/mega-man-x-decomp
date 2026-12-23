import os
import re
from dataclasses import dataclass, field

import yaml

UPPER_SNAKE = re.compile(r"[A-Z][A-Z0-9]*(_[A-Z0-9]+)*$")
SNAKE_CASE = re.compile(r"[a-z][a-z0-9]*(_[a-z0-9]+)*$")
FIELD_KEYS = {"name", "offset", "size"}
ARRAY_SIZE = 3
STRUCT_KEYS = {"base", "fields"}
VARIANT_KEYS = {"extends", "drop", "fields", "base", "lists"}
LIST_KEYS = {"base", "stride", "count"}


@dataclass
class Field:
    name: str
    offset: int
    size: int
    holds: str | None = None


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
    extends: str | None = None
    drop: tuple = ()
    _parent: object = field(default=None, init=False, repr=False, compare=False)
    _all: object = field(default=None, init=False, repr=False, compare=False)
    _starts: object = field(default=None, init=False, repr=False, compare=False)
    _strides: object = field(default=None, init=False, repr=False, compare=False)

    def __post_init__(self):
        if not isinstance(self.name, str) or not SNAKE_CASE.match(self.name):
            raise ValueError(f"struct {self.name!r}: name must be snake_case")
        if self.base is not None and (not _is_int(self.base) or not 0 < self.base <= 0xFFFF):
            raise ValueError(f"struct {self.name}: base {self.base!r} must be a word above 0, or null")
        if self.extends is not None:
            if self.base is not None:
                raise ValueError(f"struct {self.name}: a variant has no base")
            if self.lists:
                raise ValueError(f"struct {self.name}: a variant has no lists")
        elif self.drop:
            raise ValueError(f"struct {self.name}: drop needs extends")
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

    def all_fields(self):
        if self._all is None:
            if self.extends is None:
                self._all = list(self.fields)
            else:
                if self._parent is None:
                    raise ValueError(f"struct {self.name}: parent {self.extends} is not linked")
                self._all = [f for f in self._parent.all_fields() if f.name not in self.drop] + list(self.fields)
        return self._all

    def ancestors(self):
        chain = [self.name]
        node = self
        while node._parent is not None:
            node = node._parent
            chain.append(node.name)
        return chain

    def held_at(self, offset):
        return next((f.holds for f in self.all_fields() if f.offset == offset), None)

    def array_at(self, offset):
        found = next((f for f in self.all_fields() if f.offset <= offset < f.offset + f.size), None)
        return found is not None and found.size >= ARRAY_SIZE

    def field_at(self, offset):
        for f in self.all_fields():
            if f.offset <= offset < f.offset + f.size:
                return f.name, offset - f.offset
        return None


def _is_int(value):
    return isinstance(value, int) and not isinstance(value, bool)


def _field(where, raw):
    if not isinstance(raw, dict) or set(raw) - {"holds"} != FIELD_KEYS:
        raise ValueError(f"{where}: a field needs exactly name, offset and size, and may have holds")
    return Field(raw["name"], raw["offset"], raw["size"], raw.get("holds"))


def _list(where, raw):
    if not isinstance(raw, dict) or set(raw) != LIST_KEYS:
        raise ValueError(f"{where}: a list needs exactly base, stride and count")
    return SlotList(raw["base"], raw["stride"], raw["count"])


def link_structs(structs):
    for struct in structs.values():
        for f in struct.fields:
            if f.holds is not None and (f.size != 2 or f.holds not in structs):
                raise ValueError(f"struct {struct.name}: field {f.name} holds {f.holds!r}, so it needs size 2 and a known struct")
    for struct in structs.values():
        if struct.extends is None:
            continue
        parent = structs.get(struct.extends)
        if parent is None:
            raise ValueError(f"struct {struct.name}: unknown parent {struct.extends}")
        struct._parent = parent
        struct._all = None
    for struct in structs.values():
        seen = {struct.name}
        node = struct
        while node.extends is not None:
            node = structs[node.extends]
            if node.name in seen:
                raise ValueError(f"struct {struct.name}: extends cycle through {node.name}")
            seen.add(node.name)
    for struct in structs.values():
        if struct.extends is None:
            continue
        inherited = {f.name: f for f in struct._parent.all_fields()}
        for name in struct.drop:
            if name not in inherited:
                raise ValueError(f"struct {struct.name}: drop {name} is not a field of {struct.extends}")
        taken = {}
        for f in struct.all_fields():
            for b in range(f.offset, f.offset + f.size):
                if b in taken:
                    raise ValueError(f"struct {struct.name}: fields {taken[b]} and {f.name} overlap")
                taken[b] = f.name
    return structs


def common_struct(structs, a, b):
    first = structs.get(a)
    second = structs.get(b)
    if first is None or second is None:
        return None
    theirs = set(second.ancestors())
    return next((name for name in first.ancestors() if name in theirs), None)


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
        variant = isinstance(body, dict) and "extends" in body
        if variant:
            if not {"extends", "fields"} <= set(body) <= VARIANT_KEYS:
                raise ValueError(f"{where}: a variant needs extends and fields, and may have drop")
        elif not isinstance(body, dict) or not STRUCT_KEYS <= set(body) <= STRUCT_KEYS | {"lists"}:
            raise ValueError(f"{where}: needs base and fields, and may have lists")
        if not isinstance(body.get("drop", []), list):
            raise ValueError(f"{where}: drop must be a list")
        if not all(isinstance(n, str) for n in body.get("drop", [])):
            raise ValueError(f"{where}: drop entries must be strings")
        if not isinstance(body["fields"], list):
            raise ValueError(f"{where}: fields must be a list")
        if not isinstance(body.get("lists", []), list):
            raise ValueError(f"{where}: lists must be a list")
        struct = Struct(
            name,
            body.get("base"),
            [_field(where, f) for f in body["fields"]],
            [_list(where, l) for l in body.get("lists", [])],
            body.get("extends"),
            tuple(body.get("drop", [])),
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
    return link_structs(structs)


def load_project_structs(root):
    return load_structs(os.path.join(root, "config", "structs.yaml"))
