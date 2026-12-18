import re

from tools.hardware import HARDWARE


def test_hardware_table_has_core_registers():
    assert HARDWARE[0x2100] == "INIDISP"
    assert HARDWARE[0x4200] == "NMITIMEN"
    assert HARDWARE[0x420B] == "MDMAEN"
    assert HARDWARE[0x4300] == "DMAP0"
    assert HARDWARE[0x4372] == "A1T7L"
    assert HARDWARE[0x4373] == "A1T7H"
    assert all(re.fullmatch(r"[A-Z][A-Z0-9_]*", name) for name in HARDWARE.values())


def test_hardware_names_are_unique_and_in_range():
    assert len(set(HARDWARE.values())) == len(HARDWARE)
    assert all(0x2100 <= a <= 0x21FF or 0x4200 <= a <= 0x43FF for a in HARDWARE)


def test_dma_channel_registers_cover_all_channels():
    for n in range(8):
        base = 0x4300 + n * 0x10
        assert [HARDWARE[base + i] for i in range(0x0B)] == [
            f"{p}{n}" for p in ("DMAP", "BBAD")
        ] + [f"A1T{n}L", f"A1T{n}H", f"A1B{n}", f"DAS{n}L", f"DAS{n}H", f"DASB{n}", f"A2A{n}L", f"A2A{n}H", f"NTRL{n}"]
