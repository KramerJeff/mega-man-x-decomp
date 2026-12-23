from dataclasses import dataclass

from tools.rom import snes_to_pc

PALETTE_CYCLE_TABLE = 0x058022
PALETTE_CYCLE_COUNT = 30
DAMAGE_TABLE_WORDS = 20
DAMAGE_ROW = 30


@dataclass
class OffsetWords:
    words: dict
    end: int
    safe: set


class _Walker:
    def __init__(self, rom, base):
        self.rom = rom
        self.base = base
        self.words = {}
        self.records = {}

    def byte(self, at):
        return self.rom[snes_to_pc(at)]

    def word(self, at):
        return self.byte(at) | self.byte(at + 1) << 8

    def add_word(self, at, origin):
        value = self.word(at)
        target = (origin & 0xFF0000) | (origin + value & 0xFFFF)
        self.words[at] = (target, origin)
        return target

    def offsets(self, at, count=None):
        targets = []
        while at < min((t for t in targets if t > self.base), default=0xFFFFFF) if count is None else len(targets) < count:
            targets.append(self.add_word(at, self.base))
            at += 2
        return targets

    def add_records(self, targets, last_byte):
        for target in targets:
            self.records[target] = last_byte(target)

    def finish(self):
        ends = max([*self.records.values(), *(at + 1 for at in self.words)])
        lists = {at + byte for at in self.words for byte in (0, 1)}
        spans = sorted(self.records.items())
        safe = {
            target for target in self.records
            if target not in lists and not any(start < target <= last for start, last in spans)
        }
        return OffsetWords(self.words, ends, safe)


def _two_levels(walker, last_byte):
    first = walker.offsets(walker.base)
    walker.add_records(walker.offsets(min(first)), last_byte)


def _vram_upload(walker):
    def last_byte(at):
        while walker.word(at):
            at += 9
        return at + 1

    _two_levels(walker, last_byte)


def _weapon_palette(walker):
    def last_byte(at):
        while walker.word(at) != 0xFFFF:
            at += 3
        return at + 1

    _two_levels(walker, last_byte)


def _stage_gfx(walker):
    def last_byte(at):
        while walker.byte(at) != 0xFF:
            at += 6
        return at

    _two_levels(walker, last_byte)


def _damage(walker):
    walker.add_records(walker.offsets(walker.base, DAMAGE_TABLE_WORDS), lambda at: at + DAMAGE_ROW - 1)


def _graphics_set(walker):
    def last_byte(at):
        while True:
            if walker.byte(at) == 0xFF:
                at += 1
            elif walker.byte(at) == 0 or walker.byte(at + 1) & 0x80:
                return at + (walker.byte(at) != 0)
            else:
                at += 2

    walker.add_records(walker.offsets(walker.base), last_byte)


def _sprite_set(walker):
    def last_byte(at):
        if walker.byte(at) == 0:
            return at
        while not walker.byte(at + 4) & 0x80:
            at += 5
        return at + 4

    walker.add_records(walker.offsets(walker.base), last_byte)


def _sprite_anim(walker):
    def last_byte(at):
        while not walker.byte(at + 1) & 0x80:
            at += 3
        walker.add_word(at + 3, at + 3)
        return at + 4

    walker.add_records(walker.offsets(walker.base), last_byte)


def _palette_cycle(walker):
    def last_byte(at):
        at += 1
        while walker.byte(at):
            at += 3
        walker.add_word(at + 1, at + 1)
        return at + 2

    bank = walker.base & 0xFF0000
    walker.add_records({bank | walker.word(PALETTE_CYCLE_TABLE + 2 * i) for i in range(PALETTE_CYCLE_COUNT)}, last_byte)


FORMS = {
    "vram_upload": _vram_upload,
    "weapon_palette": _weapon_palette,
    "stage_gfx": _stage_gfx,
    "damage": _damage,
    "graphics_set": _graphics_set,
    "sprite_set": _sprite_set,
    "sprite_anim": _sprite_anim,
    "palette_cycle": _palette_cycle,
}


def walk(rom, base, form):
    if form not in FORMS:
        raise ValueError(f"offset table form {form!r} is not one of {', '.join(sorted(FORMS))}")
    walker = _Walker(rom, base)
    FORMS[form](walker)
    return walker.finish()
