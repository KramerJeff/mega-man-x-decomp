import os
from types import SimpleNamespace

import pytest

from tests import conftest


def _config(basetemp=None, workerinput=None):
    config = SimpleNamespace(option=SimpleNamespace(basetemp=basetemp))
    if workerinput is not None:
        config.workerinput = workerinput
    return config


def _item(*names):
    item = SimpleNamespace(fixturenames=list(names), markers=[])
    item.add_marker = item.markers.append
    return item


def test_shared_dir_is_none_outside_an_xdist_worker(tmp_path):
    assert conftest.shared_dir(_config(str(tmp_path / "popen-gw0"))) is None


def test_shared_dir_is_none_without_a_basetemp():
    assert conftest.shared_dir(_config(None, {"testrunuid": "abc"})) is None


def test_shared_dir_sits_beside_the_worker_basetemp_and_names_the_run(tmp_path):
    config = _config(str(tmp_path / "popen-gw3"), {"testrunuid": "abc"})
    assert conftest.shared_dir(config) == os.path.join(str(tmp_path), "mmx_shared_abc")


def test_first_claim_wins(tmp_path):
    assert conftest.claim(str(tmp_path)) is True
    assert conftest.claim(str(tmp_path)) is False


def test_published_value_is_collected(tmp_path):
    conftest.publish(str(tmp_path), "answer", divmod, 7, 2)
    assert conftest.collect(str(tmp_path), "answer") == (3, 1)


def test_published_failure_is_raised_with_its_traceback(tmp_path):
    conftest.publish(str(tmp_path), "broken", divmod, 1, 0)
    with pytest.raises(RuntimeError, match="ZeroDivisionError"):
        conftest.collect(str(tmp_path), "broken")


def test_wait_gives_up_after_the_timeout(tmp_path):
    with pytest.raises(TimeoutError, match="missing"):
        conftest.wait_for(str(tmp_path), "missing", timeout=0.1)


def test_wanted_lists_the_shared_fixtures_the_items_use():
    items = [_item("rom"), _item("real_check", "end_to_end_runs"), _item("tmp_path")]
    assert conftest.wanted(items) == {"real_check", "end_to_end_runs"}


def test_items_using_a_costly_module_fixture_share_an_xdist_group():
    shifted, untyped, plain = _item("real_check", "shifted"), _item("real_check", "untyped_words"), _item("tmp_path")
    conftest.pytest_collection_modifyitems(_config(), [shifted, untyped, plain])
    groups = [[m.kwargs.get("name", m.args[0] if m.args else None) for m in i.markers if m.name == "xdist_group"] for i in (shifted, untyped, plain)]
    assert groups == [["shifted"], ["untyped_words"], []]


def test_xdist_workers_run_items_that_wait_for_the_shared_build_last(tmp_path):
    items = [
        _item("real_check", "sprite_set_starts"),
        _item("real_check"),
        _item("tmp_path"),
        _item("real_check", "shifted"),
        _item("rom"),
        _item("real_check", "mark_check"),
    ]
    names = [i.fixturenames[-1] for i in items]
    config = _config(str(tmp_path / "popen-gw0"), {"testrunuid": "abc"})
    conftest.pytest_collection_modifyitems(config, items)
    assert [i.fixturenames[-1] for i in items] == ["tmp_path", "rom", "shifted", "mark_check", "sprite_set_starts", "real_check"]
    assert sorted(names) == sorted(i.fixturenames[-1] for i in items)


def test_items_keep_their_order_without_xdist(tmp_path):
    items = [_item("real_check"), _item("tmp_path")]
    conftest.pytest_collection_modifyitems(_config(str(tmp_path)), items)
    assert [i.fixturenames[-1] for i in items] == ["real_check", "tmp_path"]
