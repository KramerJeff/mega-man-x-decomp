from tests.helpers import make_rom
from tools.suggest import Candidate, format_candidate, suggest
from tools.trace import Entry, Hints, trace

NOPS = b"\xEA" * 10 + b"\x60"


def build(chunks, m8=False):
    rom = make_rom(chunks, size=0x10000)
    return rom, trace(rom, [Entry(0x8000, m8, True)], Hints())


def test_immediate_to_real_code_outranks_short_code_and_zeros_are_dropped():
    chunks = {
        0x8000: b"\xA9\x00\x90\xA9\x00\xA0\xA9\x00\xB0\x60",
        0x9000: NOPS,
        0xA000: b"\xEA\xEA\xEA\x60",
    }
    rom, cm = build(chunks)
    found = suggest(rom, cm)
    assert found == [
        Candidate(0x8000, 0x9000, "immediate", 11),
        Candidate(0x8003, 0xA000, "immediate", 4),
    ]


def test_eight_bit_immediate_is_not_a_candidate():
    rom, cm = build({0x8000: b"\xA9\x00\x60", 0x9000: NOPS}, m8=True)
    assert suggest(rom, cm) == []


def test_immediate_below_8000_is_not_a_candidate():
    rom, cm = build({0x8000: b"\xA9\x00\x20\x60"})
    assert suggest(rom, cm) == []


def test_already_traced_target_is_not_a_candidate():
    rom, cm = build({0x8000: b"\xA9\x00\x90\x20\x00\x90\x60", 0x9000: NOPS})
    assert suggest(rom, cm) == []


def test_target_inside_traced_instruction_scores_zero():
    chunks = {0x8000: b"\xA9\x01\x80\x20\x00\x90\x60", 0x9000: b"\xAD\x00\x00" + NOPS}
    rom, cm = build(chunks)
    assert suggest(rom, cm) == []


def test_brk_in_target_scores_zero():
    rom, cm = build({0x8000: b"\xA9\x00\x90\x60", 0x9000: b"\xEA\xEA\x00" + NOPS})
    assert suggest(rom, cm) == []


def test_short_code_without_return_is_dropped():
    rom, cm = build({0x8000: b"\xA9\x00\x90\x60", 0x9000: b"\xEA" * 5 + b"\x00"})
    assert suggest(rom, cm) == []


def test_scan_stops_at_64_instructions():
    rom, cm = build({0x8000: b"\xA9\x00\x90\x60", 0x9000: b"\xEA" * 100})
    assert [c.score for c in suggest(rom, cm)] == [64]


def test_table_run_is_a_candidate():
    words = b"\x00\x90\x00\x91\x00\x92"
    chunks = {0x8000: b"\x60", 0xC000: words, 0x9000: NOPS, 0x9100: b"\xEA\xEA\xEA\x60", 0x9200: NOPS}
    rom, cm = build(chunks)
    assert suggest(rom, cm) == [Candidate(0xC000, 0x9000, "table", 4)]


def test_two_word_run_is_not_a_candidate():
    chunks = {0x8000: b"\x60", 0xC000: b"\x00\x90\x00\x91", 0x9000: NOPS, 0x9100: NOPS}
    rom, cm = build(chunks)
    assert suggest(rom, cm) == []


def test_table_in_traced_bytes_is_not_a_candidate():
    rom, cm = build({0x8000: b"\x90\x90\x90\x90\x90\x90\x60", 0x9090: NOPS}, m8=True)
    assert all(c.kind != "table" for c in suggest(rom, cm))


def test_table_weakest_target_sets_score():
    words = b"\x00\x90\x00\x91\x00\x92"
    chunks = {0x8000: b"\x60", 0xC000: words, 0x9000: NOPS, 0x9100: b"\x00", 0x9200: NOPS}
    rom, cm = build(chunks)
    assert suggest(rom, cm) == []


def test_sorted_by_score_then_address():
    chunks = {
        0x8000: b"\xA9\x00\xA0\xA9\x00\x90\xA9\x00\xB0\x60",
        0x9000: NOPS,
        0xA000: b"\xEA\xEA\xEA\x60",
        0xB000: NOPS,
    }
    rom, cm = build(chunks)
    assert [(c.target, c.score) for c in suggest(rom, cm)] == [(0x9000, 11), (0xB000, 11), (0xA000, 4)]


def test_format_candidate():
    assert format_candidate(Candidate(0x8000, 0x019000, "table", 12)) == "$00:8000 -> $01:9000 table 12"


def test_immediate_target_may_be_eight_bit_code():
    rom, cm = build({0x8000: b"\xA9\x00\x90\x60", 0x9000: b"\xA9\x01\xEA\xEA\xEA\xEA\xEA\xEA\xEA\xEA\x60"})
    assert [c.score for c in suggest(rom, cm)] == [10]


def test_fall_through_into_traced_code_is_kept():
    chunks = {0x8000: b"\xA9\x04\x90\x20\x08\x90\x60", 0x9004: b"\xEA" * 4, 0x9008: b"\xEA\x60"}
    rom, cm = build(chunks)
    assert [(c.target, c.score) for c in suggest(rom, cm)] == [(0x9004, 4)]


def test_table_targets_already_traced_are_skipped():
    words = b"\x00\x90\x00\x91\x00\x92"
    chunks = {0x8000: b"\x20\x00\x90\x60", 0xC000: words, 0x9000: NOPS, 0x9100: NOPS, 0x9200: NOPS}
    rom, cm = build(chunks)
    assert [(c.at, c.target) for c in suggest(rom, cm)] == [(0xC000, 0x9100)]


def test_table_run_is_capped_at_64_words():
    words = b"".join((0x9000 + 0x10 * i).to_bytes(2, "little") for i in range(70))
    chunks = {0x8000: b"\x60", 0x8100: words}
    for i in range(70):
        chunks[0x9000 + 0x10 * i] = NOPS
    rom, cm = build(chunks)
    assert [c.at for c in suggest(rom, cm) if c.kind == "table"] == [0x8100, 0x8180]


def test_immediates_listed_before_tables():
    words = b"\x00\x90\x00\x91\x00\x92"
    chunks = {0x8000: b"\xA9\x00\xA0\x60", 0xA000: b"\xEA\xEA\xEA\x60", 0xC000: words, 0x9000: NOPS, 0x9100: NOPS, 0x9200: NOPS}
    rom, cm = build(chunks)
    assert [c.kind for c in suggest(rom, cm)] == ["immediate", "table"]
