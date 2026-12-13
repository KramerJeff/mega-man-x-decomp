import tools.hints as hints_module
import tools.trace as trace_module


def test_trace_reexports_hint_types():
    for name in ("JumpTable", "CodePointer", "CodeTable", "Hints", "Entry", "parse_addr", "load_hints"):
        assert getattr(trace_module, name) is getattr(hints_module, name)


def test_trace_and_suggest_use_rom_helper():
    import tools.rom as rom_module
    import tools.suggest as suggest_module

    assert not hasattr(trace_module, "_pc_or_none")
    assert suggest_module.pc_or_none is rom_module.pc_or_none
