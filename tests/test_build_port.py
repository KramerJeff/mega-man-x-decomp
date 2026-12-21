import sys

import pytest

from tools.build_port import build_and_run, find_toolchain, harness_commands, run_all


def test_find_toolchain():
    cmake, ninja, vcvars = find_toolchain()
    assert cmake


def test_harness_commands_cover_every_part_once():
    assert harness_commands("h", "rom", 3) == [
        ["h", "rom", "--part", "0/3"],
        ["h", "rom", "--part", "1/3"],
        ["h", "rom", "--part", "2/3"],
    ]


def test_run_all_fails_when_any_part_fails(tmp_path):
    good = [sys.executable, "-c", "print('good')"]
    bad = [sys.executable, "-c", "import sys; sys.exit(3)"]
    assert run_all([good, good], tmp_path) == 0
    assert run_all([good, bad, good], tmp_path) == 3


@pytest.mark.real_rom
def test_real_rom_port_routine_harness():
    assert build_and_run(run_tests=True) == 0
