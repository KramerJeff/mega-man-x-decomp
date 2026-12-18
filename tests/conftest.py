import os
import threading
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
    checked = SimpleNamespace(
        rom=rom,
        build=result,
        codemap=result.codemap,
        emitted=result.emitted,
        hints=load_project_hints(ROOT),
        symbols=load_symbols(os.path.join(ROOT, "symbols")),
    )
    _prefetch(checked)
    return checked


ASM_CACHE = {}
ASM_LOCK = threading.Lock()


def asm_lines(bank):
    with ASM_LOCK:
        if bank not in ASM_CACHE:
            path = os.path.join(ROOT, "asm", f"bank_{bank:02X}.asm")
            with open(path, "r", encoding="utf-8") as f:
                ASM_CACHE[bank] = f.read().splitlines()
        return list(ASM_CACHE[bank])


@pytest.fixture(scope="session")
def real_asm_lines(real_check):
    return asm_lines


EARLY = {}


def _prefetch(checked):
    if "pool" not in EARLY:
        return
    from concurrent.futures import ThreadPoolExecutor

    from tests.test_shift_build import _untyped_words, build_shifted

    threads = ThreadPoolExecutor(max_workers=2)
    EARLY["threads"] = threads
    if "shifted" in EARLY["want"]:
        EARLY["shifted"] = threads.submit(build_shifted, checked, asm_lines)
    if "untyped_words" in EARLY["want"]:
        EARLY["untyped_words"] = threads.submit(_untyped_words, checked)


def pytest_collection_finish(session):
    if session.config.option.collectonly:
        return
    if not any("end_to_end_runs" in item.fixturenames for item in session.items):
        return
    if not os.path.exists(rom_path()):
        return
    from concurrent.futures import ProcessPoolExecutor

    from tests.test_shift_build import E2E_ATS, _end_to_end_worker

    EARLY["want"] = {name for item in session.items for name in ("shifted", "untyped_words") if name in item.fixturenames}
    pool = ProcessPoolExecutor()
    EARLY["pool"] = pool
    EARLY["runs"] = {at: pool.submit(_end_to_end_worker, at) for at in E2E_ATS}


def pytest_sessionfinish(session, exitstatus):
    threads = EARLY.pop("threads", None)
    if threads is not None:
        threads.shutdown(wait=True, cancel_futures=True)
    pool = EARLY.pop("pool", None)
    if pool is not None:
        pool.shutdown(wait=True, cancel_futures=True)


@pytest.fixture(scope="session")
def early_end_to_end():
    if "runs" in EARLY:
        return EARLY["runs"]
    from concurrent.futures import Future

    from tests.test_shift_build import E2E_ATS, _end_to_end_worker

    runs = {}
    for at in E2E_ATS:
        future = Future()
        future.set_result(_end_to_end_worker(at))
        runs[at] = future
    return runs


def pytest_collection_modifyitems(items):
    for item in items:
        if {"rom", "real_check"} & set(item.fixturenames):
            item.add_marker(pytest.mark.real_rom)
