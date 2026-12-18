import os
import re

import pytest
import yaml

from tools.check_build import ROOT
from tools.import_db_trace import (
    DbTrace,
    TraceSite,
    decode_frames,
    import_log,
    load_db_trace,
    main,
    write_db_trace,
)
from tools.rom import ROM_SHA1

OTHER_SHA = "0" * 40
SCRIPT = os.path.join(ROOT, "tools", "mesen", "db_trace.lua")


def _log(tmp_path, lines, sha=ROM_SHA1, name="db.log"):
    path = tmp_path / name
    path.write_text("\n".join([f"sha1 {sha}"] + lines) + "\n")
    return str(path)


def test_import_rejects_wrong_rom_sha(tmp_path):
    log = _log(tmp_path, ["resume,008123,0,86,"], sha=OTHER_SHA)
    with pytest.raises(ValueError, match="sha1"):
        import_log(log, ROM_SHA1)


def test_wrong_sha_message_points_at_the_sha1_line(tmp_path):
    log = _log(tmp_path, ["resume,008123,0,86,"], sha=OTHER_SHA)
    with pytest.raises(ValueError, match="check the sha1 line"):
        import_log(log, ROM_SHA1)


def test_import_rejects_log_without_sha_line(tmp_path):
    path = tmp_path / "db.log"
    path.write_text("resume,008123,0,86,\n")
    with pytest.raises(ValueError, match="sha1"):
        import_log(str(path), ROM_SHA1)


def test_import_collects_dbs_lines_and_callers_per_site(tmp_path):
    log = _log(
        tmp_path,
        [f"resume,00A123,0,86,{STACK8}", "resume,00A123,3,92,30112222A1", f"resume,00A123,0,86,{SHORT}", "start,00852C,0,86"],
    )
    trace = import_log(log, ROM_SHA1, rom=_frame_rom())
    assert trace.sha1 == ROM_SHA1
    assert trace.sites[("resume", 0x00A123)] == TraceSite({0x86, 0x92}, 3, {0x02B456, 0x02C003})
    assert trace.sites[("start", 0x00852C)] == TraceSite({0x86}, 1, set())


def test_import_folds_the_fast_rom_mirror_into_bank_zero(tmp_path):
    log = _log(tmp_path, [f"resume,80A123,0,86,{STACK8}", "resume,00A123,1,86,30112222A1"])
    assert import_log(log, ROM_SHA1, rom=_frame_rom()).sites == {("resume", 0x00A123): TraceSite({0x86}, 2, {0x02B456, 0x02C003})}


def test_import_merges_into_existing_trace(tmp_path):
    existing = DbTrace(ROM_SHA1, {("resume", 0x00A123): TraceSite({0x86}, 5, {0x00857B})}, {"x"})
    log = _log(tmp_path, [f"resume,00A123,1,06,{STACK8}", "resume,008200,1,86,"])
    trace = import_log(log, ROM_SHA1, existing, rom=_frame_rom())
    assert trace.sites[("resume", 0x00A123)] == TraceSite({0x86, 0x06}, 6, {0x00857B, 0x02B456, 0x02C003})
    assert trace.sites[("resume", 0x008200)] == TraceSite({0x86}, 1, set())
    assert "x" in trace.seen and len(trace.seen) == 3


def test_reimporting_the_same_log_changes_nothing(tmp_path):
    log = _log(tmp_path, [f"resume,00A123,1,86,{STACK8}", "start,00852C,0,86"])
    once = import_log(log, ROM_SHA1, rom=_frame_rom())
    assert import_log(log, ROM_SHA1, once, rom=_frame_rom()) == once


def test_import_refuses_existing_trace_for_another_rom(tmp_path):
    log = _log(tmp_path, ["resume,008123,1,86,"])
    with pytest.raises(ValueError, match="sha1"):
        import_log(log, ROM_SHA1, DbTrace(OTHER_SHA, {}))


def test_a_pc_logged_as_start_and_resume_keeps_both(tmp_path):
    log = _log(tmp_path, ["resume,008123,1,86,", "start,008123,1,92"])
    trace = import_log(log, ROM_SHA1)
    assert trace.sites[("resume", 0x008123)].dbs == {0x86}
    assert trace.sites[("start", 0x008123)].dbs == {0x92}


def test_import_refuses_a_malformed_line(tmp_path):
    log = _log(tmp_path, ["resume,008123,86"])
    with pytest.raises(ValueError, match="line 2"):
        import_log(log, ROM_SHA1)


def test_import_refuses_an_unknown_sha1_log(tmp_path):
    log = _log(tmp_path, ["resume,008123,0,86,"], sha="unknown")
    with pytest.raises(ValueError, match="sha1"):
        import_log(log, ROM_SHA1)


@pytest.mark.parametrize(
    "line",
    ["resume,8123,0,86,", "resume,0008123,0,86,", "resume,008123,0,086,", "resume,008123,0,6,", "start,008123,0,8", "resume,008123,0,86,857", "resume,008123,0,86,00857B+8", "resume,008123,0,86," + "00" * 65],
)
def test_import_refuses_wrong_width_hex(tmp_path, line):
    log = _log(tmp_path, [line])
    with pytest.raises(ValueError, match="line 2"):
        import_log(log, ROM_SHA1)


def test_import_drops_a_final_line_without_a_newline(tmp_path):
    path = tmp_path / "cut.log"
    path.write_text(f"sha1 {ROM_SHA1}\nresume,008123,0,86,\nstart,008456,0,8")
    trace = import_log(str(path), ROM_SHA1)
    assert set(trace.sites) == {("resume", 0x008123)}


def test_import_drops_a_truncated_start_line(tmp_path):
    path = tmp_path / "cut.log"
    path.write_text(f"sha1 {ROM_SHA1}\nresume,008123,0,86,\nstart,008456,0,86")
    trace = import_log(str(path), ROM_SHA1)
    assert set(trace.sites) == {("resume", 0x008123)}


def test_import_refuses_a_malformed_chain(tmp_path):
    log = _log(tmp_path, ["resume,008123,0,86,00857B+zz"])
    with pytest.raises(ValueError, match="line 2"):
        import_log(log, ROM_SHA1)


def test_write_then_load_round_trips(tmp_path):
    path = tmp_path / "db_trace.yaml"
    sites = {
        ("resume", 0x008123): TraceSite({0x92, 0x86}, 4, {0x00857B}),
        ("start", 0x00852C): TraceSite({0x86}, 1, set()),
    }
    trace = DbTrace(ROM_SHA1, sites, {"ab12", "cd34"})
    write_db_trace(str(path), trace)
    data = yaml.safe_load(path.read_text())
    assert data["sites"]["resume $00:8123"] == {"dbs": ["$86", "$92"], "lines": 4, "callers": ["$00:857B"]}
    assert data["sites"]["start $00:852C"] == {"dbs": ["$86"], "lines": 1, "callers": []}
    assert load_db_trace(str(path)) == trace


def test_empty_trace_writes_empty_sites(tmp_path):
    path = tmp_path / "db_trace.yaml"
    write_db_trace(str(path), DbTrace(ROM_SHA1, {}))
    assert path.read_text() == f"sha1: {ROM_SHA1}\nsites: {{}}\nseen: []\n"


def test_missing_config_loads_as_empty_trace(tmp_path):
    assert load_db_trace(str(tmp_path / "none.yaml")) == DbTrace(ROM_SHA1, {})


def test_resume_values_and_callers():
    trace = DbTrace(
        ROM_SHA1,
        {
            ("resume", 0x8123): TraceSite({0x86}, 1, {0x857B}),
            ("resume", 0x8200): TraceSite({0x86, 0x92}, 1, {0x857B, 0x9000}),
            ("start", 0x8300): TraceSite({0x07}, 1, set()),
        },
    )
    assert trace.resume_values() == {0x8123: frozenset({0x86}), 0x8200: frozenset({0x86, 0x92})}
    assert trace.callers() == {0x857B: {0x8123, 0x8200}, 0x9000: {0x8200}}


STACK8 = "30112222A155B40202C0"
STACK16 = "2011112222" + "22A155B40202C0"
SHORT = "30112222A155"


def _frame_rom():
    from tests.helpers import make_rom

    return make_rom({0xA120: b"\x20\x00\x81", 0xC000: b"\x20\x00\x81", 0x02B452: b"\x22\x00\x81\x00", 0x02C000: b"\xFC\x00\x90", 0x02D000: b"\x20\x00\x81"})


def test_decode_frames_walks_jsr_then_jsl():
    assert decode_frames(bytes.fromhex(STACK8), _frame_rom(), 0x00A123) == [0x00A123, 0x02B456, 0x02C003]


def test_decode_frames_skips_16_bit_index_registers():
    assert decode_frames(bytes.fromhex(STACK16), _frame_rom(), 0x00A123) == [0x00A123, 0x02B456, 0x02C003]


@pytest.mark.parametrize("stack", [SHORT, "30112222A155B4", "30112222A1"])
def test_decode_stops_at_short_or_inconsistent_frame(stack):
    assert decode_frames(bytes.fromhex(stack), _frame_rom(), 0x00A123) == [0x00A123]


def test_decode_frames_seeds_the_bank_from_a_bank_80_pc():
    assert decode_frames(bytes.fromhex(STACK8), _frame_rom(), 0x80A123) == [0x00A123, 0x02B456, 0x02C003]


def test_decode_frames_seeds_the_bank_from_the_pc_bank():
    assert decode_frames(bytes.fromhex("30112202D0"), _frame_rom(), 0x82D003) == [0x02D003]


def test_decode_stops_at_a_word_that_is_not_a_return_site_without_sliding():
    assert decode_frames(bytes.fromhex("30112222A1FF02C0"), _frame_rom(), 0x00A123) == [0x00A123]


def test_decode_of_a_stack_too_short_for_the_innermost_frame_is_empty():
    assert decode_frames(bytes.fromhex("201111222222"), _frame_rom(), 0x00A123) == []
    assert decode_frames(b"", _frame_rom(), 0x00A123) == []


def test_import_rejects_a_line_whose_innermost_frame_is_not_the_pc(tmp_path):
    log = _log(tmp_path, [f"resume,00A124,0,86,{STACK8}", "resume,00A123,0,86,3011223412A1"])
    trace = import_log(log, ROM_SHA1, rom=_frame_rom())
    assert trace.sites == {} and trace.seen == set() and trace.rejected == 2


def test_import_needs_the_rom_for_a_stack_line(tmp_path):
    log = _log(tmp_path, [f"resume,00A123,0,86,{STACK8}"])
    with pytest.raises(ValueError, match="line 2"):
        import_log(log, ROM_SHA1)


def test_old_format_log_keeps_innermost_site_only(tmp_path):
    log = _log(tmp_path, ["resume,0080F3,0,86,00857B+008C5B", "resume,0080F3,1,86,00857B"])
    trace = import_log(log, ROM_SHA1, rom=_frame_rom())
    sites = set(trace.sites)
    callers = trace.sites[("resume", 0x0080F3)].callers
    assert sites == {("resume", 0x0080F3)} and callers == set()
    assert trace.old_format == 2


def test_main_writes_merged_config(tmp_path, capsys):
    rom = tmp_path / "rom.sfc"
    rom.write_bytes(_frame_rom())
    config = tmp_path / "db_trace.yaml"
    write_db_trace(str(config), DbTrace(ROM_SHA1, {}))
    log = _log(tmp_path, [f"resume,00A123,0,86,{STACK8}", "resume,0080F3,0,86,00857B", f"resume,00A124,0,86,{STACK8}"])
    assert main([log, "--config", str(config), "--rom", str(rom)]) == 0
    assert load_db_trace(str(config)).sites == {
        ("resume", 0x00A123): TraceSite({0x86}, 1, {0x02B456, 0x02C003}),
        ("resume", 0x0080F3): TraceSite({0x86}, 1, set()),
    }
    out = capsys.readouterr().out
    assert "old-format lines: 1 (callers dropped)" in out
    assert "rejected lines: 1 (innermost frame is not the pc)" in out


def test_main_refuses_wrong_sha_and_leaves_config(tmp_path, capsys):
    config = tmp_path / "db_trace.yaml"
    write_db_trace(str(config), DbTrace(ROM_SHA1, {}))
    before = config.read_text()
    log = _log(tmp_path, ["resume,008123,0,86,"], sha=OTHER_SHA)
    rom = tmp_path / "rom.sfc"
    rom.write_bytes(_frame_rom())
    assert main([log, "--config", str(config), "--rom", str(rom)]) == 1
    assert "sha1" in capsys.readouterr().out
    assert config.read_text() == before


def test_committed_config_loads_for_the_target_rom():
    path = os.path.join(ROOT, "config", "db_trace.yaml")
    assert load_db_trace(path).sha1 == ROM_SHA1


def _symbol(name):
    with open(os.path.join(ROOT, "symbols", "rom.txt"), encoding="utf-8") as f:
        for line in f:
            left = line.split(";")[0].strip()
            if left.startswith(name + " "):
                bank, addr = left.split("=")[1].strip().lstrip("$").split(":")
                return int(bank, 16) << 16 | int(addr, 16)
    raise KeyError(name)


def _script():
    with open(SCRIPT, encoding="utf-8") as f:
        return f.read()


@pytest.mark.parametrize("name", ["task_scheduler_start_task", "task_scheduler_resume_task"])
def test_lua_script_hooks_the_scheduler_symbols(name):
    text = _script()
    found = re.search(rf"^local {name.upper()} = 0x([0-9A-Fa-f]{{6}})$", text, re.M)
    assert found and int(found.group(1), 16) == _symbol(name)
    hook = rf"{name.upper()} \| bank"
    assert re.search(rf"addMemoryCallback\(\w+, emu\.callbackType\.exec, {hook}, {hook},", text)
    assert "local BANKS = { 0x000000, 0x800000 }" in text


@pytest.mark.parametrize("name", ["wram_task_start_addr", "wram_task_saved_sp", "wram_task_stack_top"])
def test_lua_script_reads_the_task_slot_fields(name):
    with open(os.path.join(ROOT, "symbols", "ram.txt"), encoding="utf-8") as f:
        addr = next(int(l.split("=")[1].split(";")[0].strip()[-4:], 16) for l in f if l.startswith(name + " "))
    found = re.search(rf"^local {name.upper()} = 0x([0-9A-Fa-f]{{4}})$", _script(), re.M)
    assert found and int(found.group(1), 16) == addr


def test_lua_script_writes_the_sha1_line_first():
    text = _script()
    assert f'local TARGET_SHA1 = "{ROM_SHA1}"' in text
    assert '"sha1 " ..' in text
    assert text.index('"sha1 " ..') < text.index('"resume,%06X') and text.index('"sha1 " ..') < text.index('"start,%06X')


def test_lua_script_never_falls_back_to_the_target_sha1():
    text = open(SCRIPT, encoding="utf-8").read()
    assert "return TARGET_SHA1" not in text
    assert "sha1 unknown" in text or '"unknown"' in text


def test_lua_script_has_no_comments():
    assert "--" not in _script()


def test_lua_script_logs_the_raw_stack():
    text = _script()
    assert "local STACK_BYTES = 64" in text
    assert '"%02X"' in text
    assert re.search(r'"resume,%06X,%d,%02X,%s"', text)
    assert "INDEX_8BIT_FLAG" in text


@pytest.mark.parametrize("gone", ["JSR_OPCODES", "JSL_OPCODE", "CHAIN_BYTES", "opcode_before", "local function chain(", "0x20", "0x22", "0xFC", '"+"'])
def test_lua_script_no_longer_guesses_frames(gone):
    assert gone not in _script()
