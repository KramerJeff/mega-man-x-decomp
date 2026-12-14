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


@pytest.fixture(scope="session")
def real_asm_lines(real_check):
    cache = {}

    def lines(bank):
        if bank not in cache:
            path = os.path.join(ROOT, "asm", f"bank_{bank:02X}.asm")
            with open(path, "r", encoding="utf-8") as f:
                cache[bank] = f.read().splitlines()
        return list(cache[bank])

    return lines


def pytest_collection_modifyitems(items):
    for item in items:
        if {"rom", "real_check"} & set(item.fixturenames):
            item.add_marker(pytest.mark.real_rom)
