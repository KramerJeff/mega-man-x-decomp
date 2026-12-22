import sys
from pathlib import Path

import pytest

from tools.build_port import build_and_run, compiler_args, configure_args, find_toolchain, find_vcvars, harness_commands, run_all


def test_find_toolchain():
    cmake, ninja, vcvars = find_toolchain()
    assert cmake


def test_find_vcvars_accepts_any_visual_studio_edition(tmp_path):
    x86 = tmp_path / "x86"
    x64 = tmp_path / "x64"
    assert find_vcvars([x86, x64]) is None
    community = x64 / "2022" / "Community" / "VC" / "Auxiliary" / "Build" / "vcvars64.bat"
    community.parent.mkdir(parents=True)
    community.touch()
    assert find_vcvars([x86, x64]) == str(community)
    tools = x86 / "2022" / "BuildTools" / "VC" / "Auxiliary" / "Build" / "vcvars64.bat"
    tools.parent.mkdir(parents=True)
    tools.touch()
    assert find_vcvars([x86, x64]) == str(tools)


def test_compiler_args_use_clang_cl_only_when_installed(tmp_path):
    clang = tmp_path / "clang-cl.exe"
    assert compiler_args(clang) == []
    clang.touch()
    assert compiler_args(clang) == [f'-DCMAKE_C_COMPILER="{clang.as_posix()}"']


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


@pytest.mark.xdist_group("port_build")
@pytest.mark.real_rom
def test_real_rom_port_routine_harness():
    assert build_and_run(run_tests=True) == 0


def test_build_is_optimised():
    assert configure_args(Path("no_clang.exe")) == ["-DCMAKE_BUILD_TYPE=RelWithDebInfo"]
