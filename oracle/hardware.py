#!/usr/bin/env python3
"""Writes test cartridges of random programs that use the hardware in ways the
game does not: sprite memory and picture memory while drawing, samples, the
sound unit's status and interrupts, copies from registers. What they read ends
up in RAM, where smb_check_trace --any compares it.

  hardware.py DIR FIRST COUNT [FRAMES]   writes DIR/hN.nes and DIR/hN.inp
"""
import random
import struct
import sys

KINDS = ["mixed", "sprites", "samples", "interrupts", "picture", "pads", "stops"]


class Program:
    def __init__(self, seed):
        self.r = random.Random(seed)
        self.kind = KINDS[seed % len(KINDS)]
        self.code = bytearray()

    def org(self):
        return 0x8000 + len(self.code)

    def b(self, *values):
        self.code += bytes(v & 255 for v in values)

    def abs(self, op, address):
        self.b(op, address, address >> 8)

    def wait(self):
        r = self.r
        n = r.choice([r.randrange(1, 8), r.randrange(1, 60), r.randrange(1, 256)])
        self.b(0xA2, n, 0xCA, 0xD0, 0xFD)
        for _ in range(r.randrange(3)):
            self.b(r.choice([0xEA, 0x24, 0x18]))
            if self.code[-1] == 0x24:
                self.b(r.randrange(256))

    def long_wait(self):
        self.b(0xA0, self.r.randrange(1, 14), 0xA2, 0, 0xCA, 0xD0, 0xFD, 0x88, 0xD0, 0xF8)

    def keep(self):  # A goes to a buffer and into a sum
        self.b(0x08, 0xA4, 0x10, 0x99, 0x00, 0x03, 0xE6, 0x10, 0x65, 0x11, 0x2A, 0x85, 0x11, 0x28)

    def value(self, address):
        r = self.r
        v = r.randrange(256)
        if address == 0x2000:
            v = v & 0x3F | r.choice([0, 0x80, 0x80])
        elif address == 0x2001:
            v = v & 0xE7 | r.choice([0x18, 0x18, 0x18, 0x08, 0x10, 0])
        elif address == 0x2003:
            v = r.choice([0, 0, v, v & 0xF8, 1, 2, 3])
        elif address == 0x4014:
            v = r.choice([2, 2, 2, 2, 7, 0, 0x20, 0x3F, 0x40, 0x41, 0x50, 0x80, 0xC0, v])
        elif address == 0x4010:
            v = v & 0xC0 | r.choice([15, 15, 14, 13, v & 15])
        elif address == 0x4013:
            v = r.choice([0, 0, 1, 2, v])
        elif address == 0x4015:
            v = v & 15 | r.choice([0x10, 0x10, 0])
        elif address == 0x4017:
            v = r.choice([0, 0x40, 0x80, 0xC0])
        return v

    def write(self, address):
        self.b(self.r.choice([0xA9]), self.value(address))
        self.abs(0x8D, address)

    def read(self, address):
        r = self.r
        way = r.randrange(10)
        if way < 7:
            self.abs(r.choice([0xAD, 0xAD, 0xAD, 0x4D, 0x0D, 0x6D]), address)
        elif way == 7:
            self.abs(0x2C, address)
            self.b(0x08, 0x68)
        else:  # across a page: it reads twice, first somewhere else
            x = r.randrange(1, 256)
            self.b(0xA2, x)
            self.abs(0xBD, address - x)
        self.keep()

    def modify(self, address):
        self.abs(self.r.choice([0xEE, 0xCE, 0x0E, 0x4E, 0x2E, 0x6E, 0x0F, 0x2F, 0xCF, 0xEF]), address)
        self.keep()

    def piece(self):
        r = self.r
        k = self.kind if r.random() < 0.75 else "mixed"
        if self.kind == "stops":  # only a reset helps then
            if r.random() < 0.02:
                self.b(r.choice([0x02, 0x12, 0x22, 0x32, 0x42, 0x52, 0x62, 0x72, 0x92, 0xB2, 0xD2, 0xF2]))
            k = r.choice(KINDS[:-1])
        if k == "sprites":
            c = r.randrange(12)
            if c < 4:
                self.read(0x2004)
            elif c < 7:
                self.read(0x2002)
            elif c == 7:
                self.write(r.choice([0x2003, 0x2004]))
            elif c == 8:
                self.write(0x2001)
            elif c == 9:
                self.write(r.choice([0x2000, 0x4014]))
            else:
                self.wait()
        elif k == "samples":
            c = r.randrange(14)
            if c < 2:
                self.write(0x4015)
            elif c < 6:
                self.write(r.choice([0x4010, 0x4012, 0x4013]))
            elif c < 8:
                self.read(0x4015)
            elif c == 8:
                self.write(0x4014)
            elif c == 9:
                self.modify(r.choice([0x4015, 0x4010]))
            elif c == 10:
                self.read(r.choice([0x4016, 0x4017, 0x2007, 0x2002]))
            else:
                self.wait()
        elif k == "interrupts":
            c = r.randrange(16)
            if c < 2:
                self.b(0x58)
            elif c == 2:
                self.b(0x78)
            elif c == 3:
                self.b(0xA9, r.choice([0, 4, 0xFF, 0xFB]), 0x48, 0x28)
            elif c == 4:
                self.b(0x00, 0xEA)
            elif c < 7:
                self.write(0x4017)
            elif c < 9:
                self.read(0x4015)
            elif c == 9:
                self.write(r.choice([0x4015, 0x4010]))
            elif c == 10:
                self.modify(0x4017)
            elif c == 11:
                self.write(0x2000)
            elif c < 14:
                self.long_wait()
            else:
                self.wait()
        elif k == "picture":
            c = r.randrange(12)
            if c < 3:
                self.read(0x2007)
            elif c < 5:
                self.write(0x2007)
            elif c < 7:
                self.b(0xA9, r.choice([0x3F, r.randrange(64), 0x20 | r.randrange(16)]))
                self.abs(0x8D, 0x2006)
                self.write(0x2006)
            elif c == 7:
                self.write(0x2005)
            elif c == 8:
                self.write(r.choice([0x2000, 0x2001]))
            elif c == 9:
                self.modify(r.choice([0x2007, 0x2006, 0x2005]))
            else:
                self.wait()
        elif k == "pads":
            c = r.randrange(8)
            if c < 2:
                self.write(0x4016)
                self.b(0x4A)
                self.abs(0x8D, 0x4016)
            elif c == 2:
                self.modify(0x4016)
            elif c < 6:
                for _ in range(r.randrange(1, 9)):
                    self.read(r.choice([0x4016, 0x4016, 0x4017]))
            elif c == 6:
                self.write(r.choice([0x4015, 0x4010]))
            else:
                self.wait()
        else:
            c = r.randrange(12)
            if c < 3:
                self.write(r.choice([*range(0x2000, 0x2008), *range(0x4000, 0x4018), 0x4003, 0x4007, 0x400B, 0x400F]))
            elif c < 7:
                self.read(r.choice([*range(0x2000, 0x2008), 0x4015, 0x4015, 0x4016, 0x4017, 0x4014, 0x4018, 0x5000, 0x7FFF, 0x3FF2]))
            elif c == 7:
                self.modify(r.choice([*range(0x2000, 0x2008), 0x4003, 0x4015, 0x4016, 0x4014]))
            elif c == 8:
                self.long_wait()
            else:
                self.wait()

    def build(self):
        r = self.r
        handlers = {}
        for name in ("nmi", "irq"):  # both keep the registers
            handlers[name] = self.org()
            self.b(0x48, 0x8A, 0x48, 0x98, 0x48, 0xE6, 0x12 if name == "nmi" else 0x13)
            self.abs(0xAD, 0x4015) if name == "irq" and r.random() < 0.9 else None
            self.keep()
            for _ in range(r.randrange(5) if name == "nmi" else r.randrange(2)):
                save = self.kind
                if name == "irq" or self.kind == "interrupts":
                    self.kind = "sprites"
                self.piece()
                self.kind = save
            if name == "irq":  # a sample's end would ask for ever
                self.b(0xA9, r.choice([0, 0x0F]))
                self.abs(0x8D, 0x4015)
            self.b(0x68, 0xA8, 0x68, 0xAA, 0x68, 0x40)
        handlers["start"] = self.org()
        self.b(0xD8, 0xA2, 0xFF, 0x9A)
        rows = [r.randrange(240) for _ in range(4)]
        self.b(0xA2, 0)  # sprites, many of them on the same few lines
        table = self.org()
        self.abs(0xBD, 0xFC00)
        self.b(0x9D, 0, 2, 0xE8, 0xD0)
        self.b(table - self.org() - 1)
        self.write(0x4014)
        self.b(0xA9, 0x1E)
        self.abs(0x8D, 0x2001)
        self.b(0xA9, r.choice([0x80, 0x90, 0xA0, 0x08]))
        self.abs(0x8D, 0x2000)
        again = self.org()
        while len(self.code) < 0x7000 and r.random() > 0.004:
            self.piece()
        self.abs(0x4C, again)
        code = self.code + bytes(r.randrange(256) for _ in range(0x8000 - len(self.code)))
        for i in range(64):
            y = r.choice(rows) + r.randrange(8) if r.random() < 0.8 else r.randrange(256)
            code[0x7C00 + i * 4] = min(y, 255)
        struct.pack_into("<HHH", code, 0x7FFA, handlers["nmi"], handlers["start"], handlers["irq"])
        chr_ = bytes(r.randrange(256) | r.randrange(256) for _ in range(0x2000))
        return b"NES\x1a\x02\x01\x01\x00" + bytes(8) + bytes(code) + chr_


def main():
    out, first, count = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    frames = int(sys.argv[4]) if len(sys.argv) > 4 else 600
    for seed in range(first, first + count):
        p = Program(seed)
        with open(f"{out}/h{seed}.nes", "wb") as f:
            f.write(p.build())
        r = random.Random(seed ^ 0x5A5A)
        rows = bytearray()
        pad = [0, 0]
        resets = 0.05 if p.kind == "stops" else 0.004
        for i in range(frames):
            if r.random() < 0.2:
                pad = [r.randrange(256), r.randrange(256)]
            rows += bytes([1 if i > 5 and r.random() < resets else 0, *pad])
        with open(f"{out}/h{seed}.inp", "wb") as f:
            f.write(b"SMBI" + struct.pack("<I", frames) + rows)


main()
