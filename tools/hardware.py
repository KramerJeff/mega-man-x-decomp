PPU = {
    0x00: "INIDISP", 0x01: "OBSEL", 0x02: "OAMADDL", 0x03: "OAMADDH", 0x04: "OAMDATA",
    0x05: "BGMODE", 0x06: "MOSAIC", 0x07: "BG1SC", 0x08: "BG2SC", 0x09: "BG3SC", 0x0A: "BG4SC",
    0x0B: "BG12NBA", 0x0C: "BG34NBA", 0x0D: "BG1HOFS", 0x0E: "BG1VOFS", 0x0F: "BG2HOFS",
    0x10: "BG2VOFS", 0x11: "BG3HOFS", 0x12: "BG3VOFS", 0x13: "BG4HOFS", 0x14: "BG4VOFS",
    0x15: "VMAIN", 0x16: "VMADDL", 0x17: "VMADDH", 0x18: "VMDATAL", 0x19: "VMDATAH",
    0x1A: "M7SEL", 0x1B: "M7A", 0x1C: "M7B", 0x1D: "M7C", 0x1E: "M7D", 0x1F: "M7X", 0x20: "M7Y",
    0x21: "CGADD", 0x22: "CGDATA", 0x23: "W12SEL", 0x24: "W34SEL", 0x25: "WOBJSEL",
    0x26: "WH0", 0x27: "WH1", 0x28: "WH2", 0x29: "WH3", 0x2A: "WBGLOG", 0x2B: "WOBJLOG",
    0x2C: "TM", 0x2D: "TS", 0x2E: "TMW", 0x2F: "TSW", 0x30: "CGWSEL", 0x31: "CGADSUB",
    0x32: "COLDATA", 0x33: "SETINI", 0x34: "MPYL", 0x35: "MPYM", 0x36: "MPYH",
    0x37: "SLHV", 0x38: "OAMDATAREAD", 0x39: "VMDATALREAD", 0x3A: "VMDATAHREAD",
    0x3B: "CGDATAREAD", 0x3C: "OPHCT", 0x3D: "OPVCT", 0x3E: "STAT77", 0x3F: "STAT78",
    0x40: "APUIO0", 0x41: "APUIO1", 0x42: "APUIO2", 0x43: "APUIO3",
    0x80: "WMDATA", 0x81: "WMADDL", 0x82: "WMADDM", 0x83: "WMADDH",
}

CPU = {
    0x4200: "NMITIMEN", 0x4201: "WRIO", 0x4202: "WRMPYA", 0x4203: "WRMPYB",
    0x4204: "WRDIVL", 0x4205: "WRDIVH", 0x4206: "WRDIVB",
    0x4207: "HTIMEL", 0x4208: "HTIMEH", 0x4209: "VTIMEL", 0x420A: "VTIMEH",
    0x420B: "MDMAEN", 0x420C: "HDMAEN", 0x420D: "MEMSEL",
    0x4210: "RDNMI", 0x4211: "TIMEUP", 0x4212: "HVBJOY", 0x4213: "RDIO",
    0x4214: "RDDIVL", 0x4215: "RDDIVH", 0x4216: "RDMPYL", 0x4217: "RDMPYH",
    0x4218: "JOY1L", 0x4219: "JOY1H", 0x421A: "JOY2L", 0x421B: "JOY2H",
    0x421C: "JOY3L", 0x421D: "JOY3H", 0x421E: "JOY4L", 0x421F: "JOY4H",
}

DMA_FIELDS = ("DMAP{n}", "BBAD{n}", "A1T{n}L", "A1T{n}H", "A1B{n}", "DAS{n}L", "DAS{n}H", "DASB{n}", "A2A{n}L", "A2A{n}H", "NTRL{n}")


def _build():
    table = {0x2100 + offset: name for offset, name in PPU.items()}
    table.update(CPU)
    for n in range(8):
        for i, field in enumerate(DMA_FIELDS):
            table[0x4300 + n * 0x10 + i] = field.format(n=n)
    return table


HARDWARE = _build()
