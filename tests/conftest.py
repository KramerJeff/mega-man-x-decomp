import os
from types import SimpleNamespace

import pytest

from tools.rom import load_rom, rom_path

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


@pytest.fixture(scope="session")
def rom():
    path = rom_path()
    if not os.path.exists(path):
        pytest.skip("ROM not found")
    return load_rom(path)


@pytest.fixture(scope="session")
def real_check(rom):
    from tools.check_build import build
    from tools.hints import load_project_hints
    from tools.symbols import load_symbols

    result = build(rom=rom)
    return SimpleNamespace(
        rom=rom,
        build=result,
        codemap=result.codemap,
        emitted=result.emitted,
        hints=load_project_hints(ROOT),
        symbols=load_symbols(os.path.join(ROOT, "symbols")),
    )


def pytest_collection_modifyitems(items):
    for item in items:
        if {"rom", "real_check"} & set(item.fixturenames):
            item.add_marker(pytest.mark.real_rom)
