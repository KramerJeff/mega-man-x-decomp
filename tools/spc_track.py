PLAIN_LIMIT = 0x20
SEQUENCE_BYTES = 17
JUMP = 0x16
END = 0x17
ARGUMENTS = (0, 0, 0, 0, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 2, 0, 1, 1, 2, 2, 1, 1, 1, 1)
ADDRESS_AT = {**{op: 2 for op in range(0x0E, 0x16)}, JUMP: 1}


def _check_overlap(sizes, base):
    end = base
    for at in sorted(sizes):
        if at < end:
            raise ValueError(f"track address ${at:04X} is in the middle of an opcode")
        end = at + sizes[at]


def walk_tracks(data, base, starts):
    limit = base + len(data)
    sizes = {}
    refs = {}
    work = list(starts)
    while work:
        at = work.pop()
        if not base <= at < limit:
            raise ValueError(f"track address ${at:04X} is outside ${base:04X}-${limit:04X}")
        while at not in sizes:
            op = data[at - base] if at < limit else END
            size = 1 + (ARGUMENTS[op] if op < PLAIN_LIMIT else 0)
            if at + size > limit:
                raise ValueError(f"track runs past ${limit:04X}")
            sizes[at] = size
            if op in ADDRESS_AT:
                word_at = at + ADDRESS_AT[op]
                target = int.from_bytes(data[word_at - base:word_at - base + 2], "big")
                refs[word_at] = target
                work.append(target)
            if op in (JUMP, END):
                break
            at += size
    _check_overlap(sizes, base)
    return sizes, refs
