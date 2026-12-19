import pytest

from tools.build_port import build_and_run, find_toolchain


def test_find_toolchain():
    cmake, ninja, vcvars = find_toolchain()
    assert cmake


@pytest.mark.real_rom
def test_real_rom_port_routine_harness():
    assert build_and_run(run_tests=True) == 0
