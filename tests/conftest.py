import os

import pytest

from tools.rom import load_rom, rom_path


@pytest.fixture(scope="session")
def rom():
    path = rom_path()
    if not os.path.exists(path):
        pytest.skip("ROM not found")
    return load_rom(path)
