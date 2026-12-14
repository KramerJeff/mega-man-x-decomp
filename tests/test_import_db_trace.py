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
    log = _log(tmp_path, ["resume,008123,0,86"], sha=OTHER_SHA)
    with pytest.raises(ValueError, match="sha1"):
        import_log(log, ROM_SHA1)


def test_import_rejects_log_without_sha_line(tmp_path):
    path = tmp_path / "db.log"
    path.write_text("resume,008123,0,86\n")
    with pytest.raises(ValueError, match="sha1"):
        import_log(str(path), ROM_SHA1)


def test_import_collects_dbs_hits_and_kind_per_site(tmp_path):
    log = _log(tmp_path, ["resume,008123,0,86", "resume,008123,3,92", "resume,008123,0,86", "start,00852C,0,86"])
    trace = import_log(log, ROM_SHA1)
    assert trace.sha1 == ROM_SHA1
    assert trace.sites[0x008123] == TraceSite({0x86, 0x92}, 3, "resume")
    assert trace.sites[0x00852C] == TraceSite({0x86}, 1, "start")


def test_import_folds_the_fast_rom_mirror_into_bank_zero(tmp_path):
    log = _log(tmp_path, ["resume,808123,0,86", "resume,008123,1,86"])
    assert import_log(log, ROM_SHA1).sites == {0x008123: TraceSite({0x86}, 2, "resume")}


def test_import_merges_into_existing_trace(tmp_path):
    existing = DbTrace(ROM_SHA1, {0x008123: TraceSite({0x86}, 5, "resume")})
    log = _log(tmp_path, ["resume,008123,1,06", "resume,008200,1,86"])
    trace = import_log(log, ROM_SHA1, existing)
    assert trace.sites[0x008123] == TraceSite({0x86, 0x06}, 6, "resume")
    assert trace.sites[0x008200] == TraceSite({0x86}, 1, "resume")


def test_import_refuses_existing_trace_for_another_rom(tmp_path):
    log = _log(tmp_path, ["resume,008123,1,86"])
    with pytest.raises(ValueError, match="sha1"):
        import_log(log, ROM_SHA1, DbTrace(OTHER_SHA, {}))


def test_import_refuses_a_site_seen_as_both_kinds(tmp_path):
    log = _log(tmp_path, ["resume,008123,1,86", "start,008123,1,86"])
    with pytest.raises(ValueError, match="kind"):
        import_log(log, ROM_SHA1)


def test_import_refuses_a_malformed_line(tmp_path):
    log = _log(tmp_path, ["resume,008123,86"])
    with pytest.raises(ValueError, match="line 2"):
        import_log(log, ROM_SHA1)


def test_write_then_load_round_trips(tmp_path):
    path = tmp_path / "db_trace.yaml"
    trace = DbTrace(ROM_SHA1, {0x008123: TraceSite({0x92, 0x86}, 4, "resume"), 0x00852C: TraceSite({0x86}, 1, "start")})
    write_db_trace(str(path), trace)
    data = yaml.safe_load(path.read_text())
    assert data["sites"]["$00:8123"] == {"dbs": ["$86", "$92"], "hits": 4, "kind": "resume"}
    assert load_db_trace(str(path)) == trace


def test_empty_trace_writes_empty_sites(tmp_path):
    path = tmp_path / "db_trace.yaml"
    write_db_trace(str(path), DbTrace(ROM_SHA1, {}))
    assert path.read_text() == f"sha1: {ROM_SHA1}\nsites: {{}}\n"


def test_missing_config_loads_as_empty_trace(tmp_path):
    assert load_db_trace(str(tmp_path / "none.yaml")) == DbTrace(ROM_SHA1, {})


def test_main_writes_merged_config(tmp_path):
    config = tmp_path / "db_trace.yaml"
    write_db_trace(str(config), DbTrace(ROM_SHA1, {}))
    log = _log(tmp_path, ["resume,008123,0,86"])
    assert main([log, "--config", str(config)]) == 0
    assert load_db_trace(str(config)).sites == {0x008123: TraceSite({0x86}, 1, "resume")}


def test_main_refuses_wrong_sha_and_leaves_config(tmp_path, capsys):
    config = tmp_path / "db_trace.yaml"
    write_db_trace(str(config), DbTrace(ROM_SHA1, {}))
    before = config.read_text()
    log = _log(tmp_path, ["resume,008123,0,86"], sha=OTHER_SHA)
    assert main([log, "--config", str(config)]) == 1
    assert "sha1" in capsys.readouterr().out
    assert config.read_text() == before


def test_committed_config_is_empty_for_the_target_rom():
    path = os.path.join(ROOT, "config", "db_trace.yaml")
    assert load_db_trace(path) == DbTrace(ROM_SHA1, {})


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


@pytest.mark.parametrize("name", ["wram_task_start_addr", "wram_task_saved_sp"])
def test_lua_script_reads_the_task_slot_fields(name):
    with open(os.path.join(ROOT, "symbols", "ram.txt"), encoding="utf-8") as f:
        addr = next(int(l.split("=")[1].split(";")[0].strip()[-4:], 16) for l in f if l.startswith(name + " "))
    found = re.search(rf"^local {name.upper()} = 0x([0-9A-Fa-f]{{4}})$", _script(), re.M)
    assert found and int(found.group(1), 16) == addr


def test_lua_script_writes_the_sha1_line_first():
    text = _script()
    assert f'local TARGET_SHA1 = "{ROM_SHA1}"' in text
    assert '"sha1 " ..' in text
    assert text.index('"sha1 " ..') < text.index('"resume,"') and text.index('"sha1 " ..') < text.index('"start,"')


def test_lua_script_has_no_comments():
    assert "--" not in _script()
