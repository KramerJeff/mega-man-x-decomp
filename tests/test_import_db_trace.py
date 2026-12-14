import os
import re

import pytest
import yaml

from tools.check_build import ROOT
from tools.import_db_trace import (
    DbTrace,
    TraceSite,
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
        ["resume,008123,0,86,00857B+008C5B", "resume,008123,3,92,", "resume,008123,0,86,00857B", "start,00852C,0,86"],
    )
    trace = import_log(log, ROM_SHA1)
    assert trace.sha1 == ROM_SHA1
    assert trace.sites[("resume", 0x008123)] == TraceSite({0x86, 0x92}, 3, {0x00857B, 0x008C5B})
    assert trace.sites[("start", 0x00852C)] == TraceSite({0x86}, 1, set())


def test_import_folds_the_fast_rom_mirror_into_bank_zero(tmp_path):
    log = _log(tmp_path, ["resume,808123,0,86,80857B", "resume,008123,1,86,"])
    assert import_log(log, ROM_SHA1).sites == {("resume", 0x008123): TraceSite({0x86}, 2, {0x00857B})}


def test_import_merges_into_existing_trace(tmp_path):
    existing = DbTrace(ROM_SHA1, {("resume", 0x008123): TraceSite({0x86}, 5, {0x00857B})}, {"x"})
    log = _log(tmp_path, ["resume,008123,1,06,008C5B", "resume,008200,1,86,"])
    trace = import_log(log, ROM_SHA1, existing)
    assert trace.sites[("resume", 0x008123)] == TraceSite({0x86, 0x06}, 6, {0x00857B, 0x008C5B})
    assert trace.sites[("resume", 0x008200)] == TraceSite({0x86}, 1, set())
    assert "x" in trace.seen and len(trace.seen) == 3


def test_reimporting_the_same_log_changes_nothing(tmp_path):
    log = _log(tmp_path, ["resume,008123,1,86,00857B", "start,00852C,0,86"])
    once = import_log(log, ROM_SHA1)
    assert import_log(log, ROM_SHA1, once) == once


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
    ["resume,8123,0,86,", "resume,0008123,0,86,", "resume,008123,0,086,", "resume,008123,0,6,", "start,008123,0,8", "resume,008123,0,86,857B", "resume,008123,0,86,00857B+8"],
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


def _call_rom():
    from tests.helpers import make_rom

    return make_rom({0x8578: b"\x20\x95\x89", 0x8C58: b"\xFC\x60\x8C", 0x018000: b"\x22\x00\x90\x00", 0x9000: b"\xEA"})


def test_import_keeps_only_chain_words_after_a_call_in_the_rom(tmp_path):
    log = _log(tmp_path, ["resume,008123,0,86,00857B+008C5B+018004+008001+00857C+019999"])
    trace = import_log(log, ROM_SHA1, rom=_call_rom())
    assert trace.sites[("resume", 0x008123)].callers == {0x00857B, 0x008C5B, 0x018004}


def test_main_writes_merged_config(tmp_path):
    rom = tmp_path / "rom.sfc"
    rom.write_bytes(_call_rom())
    config = tmp_path / "db_trace.yaml"
    write_db_trace(str(config), DbTrace(ROM_SHA1, {}))
    log = _log(tmp_path, ["resume,008123,0,86,00857B+008001"])
    assert main([log, "--config", str(config), "--rom", str(rom)]) == 0
    assert load_db_trace(str(config)).sites == {("resume", 0x008123): TraceSite({0x86}, 1, {0x00857B})}


def test_main_refuses_wrong_sha_and_leaves_config(tmp_path, capsys):
    config = tmp_path / "db_trace.yaml"
    write_db_trace(str(config), DbTrace(ROM_SHA1, {}))
    before = config.read_text()
    log = _log(tmp_path, ["resume,008123,0,86,"], sha=OTHER_SHA)
    rom = tmp_path / "rom.sfc"
    rom.write_bytes(_call_rom())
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


def test_lua_script_logs_the_stack_chain():
    text = _script()
    assert "local CHAIN_BYTES = 64" in text
    assert 'table.concat(found, "+")' in text
    assert re.search(r'"resume,%06X,%d,%02X,%s', text)


def test_lua_chain_scan_tries_jsr_before_jsl():
    text = _script()
    body = text[text.index("local function chain("):text.index("local function on_start(")]
    assert body.index("JSR_OPCODES[") < body.index("JSL_OPCODE")
