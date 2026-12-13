from tools.emit_spc import bias_overrides, plan_uploads


def test_emit_spc_module_exposes_planning():
    assert callable(plan_uploads) and callable(bias_overrides)
