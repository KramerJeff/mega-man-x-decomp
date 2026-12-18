import os
import pickle
import threading
import time
import traceback
from types import SimpleNamespace

import pytest

from tools.rom import load_rom, rom_path

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

SHARED_FIXTURES = ("real_check", "end_to_end_runs")
GROUPED_FIXTURES = ("shifted", "untyped_words", "mark_check", "sprite_set_starts")
SHARED_TIMEOUT = 900
SHARED = {}


def shared_dir(config):
    workerinput = getattr(config, "workerinput", None)
    basetemp = config.option.basetemp
    if workerinput is None or not basetemp:
        return None
    parent = os.path.dirname(os.path.abspath(str(basetemp)))
    return os.path.join(parent, f"mmx_shared_{workerinput['testrunuid']}")


def claim(directory):
    os.makedirs(directory, exist_ok=True)
    try:
        os.close(os.open(os.path.join(directory, "claim"), os.O_CREAT | os.O_EXCL | os.O_WRONLY))
    except FileExistsError:
        return False
    return True


def publish(directory, name, func, *args):
    target = os.path.join(directory, name)
    try:
        data = pickle.dumps(("ok", func(*args)), protocol=pickle.HIGHEST_PROTOCOL)
    except BaseException:
        data = pickle.dumps(("error", traceback.format_exc()))
    with open(target + ".tmp", "wb") as f:
        f.write(data)
    os.replace(target + ".tmp", target)


def wait_for(directory, name, timeout=SHARED_TIMEOUT):
    target = os.path.join(directory, name)
    deadline = time.monotonic() + timeout
    while not os.path.exists(target):
        if time.monotonic() > deadline:
            raise TimeoutError(f"{name} never appeared in {directory}")
        time.sleep(0.05)
    return target


def collect(directory, name, timeout=SHARED_TIMEOUT):
    with open(wait_for(directory, name, timeout), "rb") as f:
        status, value = pickle.load(f)
    if status != "ok":
        raise RuntimeError(f"{name} failed in the worker that built it:\n{value}")
    return value


def wanted(items):
    return {name for item in items for name in SHARED_FIXTURES if name in item.fixturenames}


def _shared_wants(name):
    return name in SHARED.get("want", ())


def _e2e_name(at):
    return f"e2e_{at:06X}"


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

    if _shared_wants("real_check"):
        result = collect(SHARED["dir"], "real_check")
    else:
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


@pytest.fixture
def repo_build_settled():
    if _shared_wants("real_check"):
        wait_for(SHARED["dir"], "real_check")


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


def _start_shared(session, directory):
    from concurrent.futures import ProcessPoolExecutor

    from tests.test_shift_build import E2E_ATS, _end_to_end_worker
    from tools.check_build import build

    SHARED["dir"] = directory
    SHARED["want"] = wanted(session.items)
    if not SHARED["want"] or not claim(directory):
        return
    pool = ProcessPoolExecutor()
    SHARED["pool"] = pool
    if "real_check" in SHARED["want"]:
        pool.submit(publish, directory, "real_check", build)
    if "end_to_end_runs" in SHARED["want"]:
        for at in E2E_ATS:
            pool.submit(publish, directory, _e2e_name(at), _end_to_end_worker, at)


def pytest_collection_finish(session):
    if session.config.option.collectonly:
        return
    if not os.path.exists(rom_path()):
        return
    directory = shared_dir(session.config)
    if directory is not None:
        _start_shared(session, directory)
        return
    if not any("end_to_end_runs" in item.fixturenames for item in session.items):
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
    pool = SHARED.pop("pool", None)
    if pool is not None:
        pool.shutdown(wait=True)


def _done(value):
    from concurrent.futures import Future

    future = Future()
    future.set_result(value)
    return future


@pytest.fixture(scope="session")
def early_end_to_end():
    from tests.test_shift_build import E2E_ATS, _end_to_end_worker

    if "runs" in EARLY:
        return EARLY["runs"]
    if _shared_wants("end_to_end_runs"):
        return {at: _done(collect(SHARED["dir"], _e2e_name(at))) for at in E2E_ATS}
    return {at: _done(_end_to_end_worker(at)) for at in E2E_ATS}


def _group(item):
    return next((name for name in GROUPED_FIXTURES if name in item.fixturenames), None)


def _shared_order(item):
    if "real_check" not in item.fixturenames:
        return 0
    group = _group(item)
    return 1 + (GROUPED_FIXTURES.index(group) if group else len(GROUPED_FIXTURES))


def pytest_collection_modifyitems(config, items):
    for item in items:
        if {"rom", "real_check"} & set(item.fixturenames):
            item.add_marker(pytest.mark.real_rom)
        group = _group(item)
        if group is not None:
            item.add_marker(pytest.mark.xdist_group(group))
    if shared_dir(config) is not None:
        items.sort(key=_shared_order)
