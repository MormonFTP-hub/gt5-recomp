#!/usr/bin/env python3
r"""A car that can wear a livery, made on the player's PC from the player's own disc.

    livery_car.py <model code> [--gt5 DIR] [--json]

The game has written the car's race file to liveries\.cars\<code>\race before (gt5_volread.cpp, GT5_CAR_FILES). This script reads it and writes
beside it:
  body    what the launcher's livery editor shows: the outside as triangles, and where each point lies in the livery's picture
  model   the same car file, able to wear a livery. The game takes it in place of its own once it lies in liveries\.worn (gt5_modfiles.cpp)
  car.txt the name of the livery's picture: textures\replace\<name>.dds

How a livery gets on: every car carries places for a picture of its dirt, a clean unwrap of the whole outside, and every program that shows the
outside reads that picture once: D. Its colour is added as light falls on it, its alpha says how much of the car stays to be seen. The livery is
a second picture at the same places, L: its colour (times how much), and in its alpha how much of the paint stays. Behind the program's own read
of D come three orders, and one place in it changes:
    R = L;  D.rgb = D.rgb + D.a * R.rgb;  R.a = R.a * D.a;      then further on: paint * R.a where paint * D.a was
So the clear coat, colour that shifts, dirt, water, damage and lamps go on working on top of a livery.

The picture in the file is a small one, black with nothing covered: without the livery's own picture the car looks as it always did. It is
different for each car, so that the port finds the right large one for it (libs/video/rsx_texpack.c names pictures by what is in them).

Nothing of the game is in this script.
"""
import argparse
import json
import os
import struct
import sys
import zlib

sys.path[:0] = [os.path.dirname(os.path.abspath(__file__))]
from car_model import Bad, Donor, Model  # noqa: E402
from open_roof import NEAR, SIZES, Writer, drawn, read_part, read_script  # noqa: E402

DIRT, RAMP, NAME = 'dirtLayerMapSampler', 'reflectColorShiftMapSampler', 'liveryMapSampler'
SKINS = ('decalMapSampler', 'diffuseMapSampler')        # a race car's own printed skin
TEX, MAD, MUL, MOV = 0x17, 4, 2, 1
AHEAD = 6                                               # the part of the car the driver sees too (bonnet, wings) is a model of its own
PLAIN = 'map12', (0, 1.0, 0.0), (1, 1.0, 0.0)
SIDE = 64                                               # of the small picture
UNITS = (3, 4, 5, 6, 7, 9, 10, 12, 2)                   # places for a picture, the ones no program of a car uses first
FORMS = {0x85: 4, 0x86: 8, 0x87: 16, 0x88: 16}          # bytes of a point, or of 4 x 4 points
MOST = 3507584, 959872                                  # bytes in main and in graphics memory: the largest of the game's own race files have these
PAINT, GLASS, OWN = 0, 1, 9                             # what a corner is made of (PaintBody.cs); OWN and up: this car's own


# ---------------------------------------------------------------------------------------------------------------------------
# A program for the points of a surface: orders of four words, the halves of each word swapped; a constant stands behind the order that uses it.

def word(d, a):
    v = struct.unpack_from('>I', d, a)[0]
    return (v << 16 | v >> 16) & 0xFFFFFFFF


def back(v):
    return struct.pack('>I', (v << 16 | v >> 16) & 0xFFFFFFFF)


ARGS = {0: 0, 1: 1, 2: 2, 3: 2, 4: 3, 5: 2, 6: 2, 8: 2, 9: 2, 10: 2, 11: 2, 12: 2, 13: 2, 14: 2, 15: 2, 16: 1, 17: 1, 0x12: 0, 0x15: 1, 0x16: 1, 0x17: 1,
        0x18: 1, 0x1A: 1, 0x1B: 1, 0x1C: 1, 0x1D: 1, 0x1F: 3, 0x26: 2, 0x2E: 3, 0x2F: 2, 0x31: 2, 0x36: 2, 0x38: 2, 0x39: 1, 0x3A: 2, 0x3B: 2, 0x3D: 0, 0x3E: 0}
# which parts of a value these read, whatever they write
FIXED = {5: (0, 1, 2), 0x38: (0, 1), 6: (0, 1, 2, 3), 0x39: (0, 1, 2), 0x17: (0, 1, 2), 0x18: (0, 1, 2, 3), 0x31: (0, 1, 2, 3), 0x2F: (0, 1, 2, 3), 0x1A: (0,), 0x1B: (0,),
         0x1C: (0,), 0x1D: (0,), 0x36: (0, 1, 2)}


class Order:
    def __init__(self, d, a, at):
        self.w = [word(d, a + 4 * k) for k in range(4)]
        w = self.w
        self.at, self.op = at, w[0] >> 24 & 63
        self.end, self.to, self.half, self.mask, self.unit, self.none = w[0] & 1, w[0] >> 1 & 63, w[0] >> 7 & 1, w[0] >> 9 & 15, w[0] >> 17 & 15, w[0] >> 30 & 1
        if w[2] >> 31 or self.op not in ARGS:
            raise ValueError('an order this script does not know')
        self.src = [(s & 3, s >> 2 & 63, s >> 8 & 1, tuple(s >> 9 + 2 * j & 3 for j in range(4))) for s in w[1:1 + ARGS[self.op]]]
        self.size = 2 if any(s[0] == 2 for s in self.src) else 1

    def reads(self):
        """[(number of the source, the register's places it reads)]"""
        parts = FIXED.get(self.op) or [c for c in range(4) if self.mask >> c & 1]
        for k, (kind, r, half, swizzle) in enumerate(self.src):
            if kind == 0:
                use = (0,) if self.op in (0x3A, 0x3B) and k == 1 else (0, 1, 2) if self.op == 0x3B else parts
                yield k, [swizzle[c] for c in use], places(r, half, [swizzle[c] for c in use])


def places(r, half, parts):
    """A register as its halves: a whole one covers two of the half ones."""
    if half:
        return {(r, c) for c in parts}
    return {(2 * r + (c >> 1), 2 * (c & 1) + i) for c in parts for i in (0, 1)}


def orders(code):
    out, at = [], 0
    while True:
        o = Order(code, 16 * at, at)
        out.append(o)
        at += o.size
        if o.end:
            return out, at


def carried(code):
    """What a program for corners hands on as it is, times and plus a fixed number: {output: [(which input, its part, times, plus) or None, for x y z w]}"""
    u = lambda a: struct.unpack_from('>I', code, a)[0]
    start, fixed = u(0x10), {}
    for i in range(min(u(0x14), 64)):
        at = 0x18 + 0x18 * i
        fixed[u(at)] = struct.unpack_from('>4f', code, at + 8)
    regs, outs = {}, {}
    for at in range(start, len(code) - 15, 16):
        a, b, c, d = struct.unpack_from('>4I', code, at)
        op, sca, mask = b >> 22 & 31, b >> 27, [d >> 16 - j & 1 for j in range(4)]

        def source(s, sign):
            kind, r, neg = s & 3, s >> 2 & 63, s >> 16 & 1
            out = []
            for j in range(4):
                q = s >> 14 - 2 * j & 3
                if sign:
                    x = None
                elif kind == 1:
                    x = regs.get(r, [None] * 4)[q]
                elif kind == 2:
                    x = b >> 8 & 15, q, 1.0, 0.0
                else:
                    k = fixed.get(b >> 12 & 1023) if not d >> 1 & 1 else None
                    x = None if k is None else (None, 0, 0.0, k[q])
                out.append(None if x is None else (x[0], x[1], -x[2], -x[3]) if neg else x)
            return out
        s0, s1, s2 = source((b & 0xFF) << 9 | c >> 23, a >> 21 & 1), source(c >> 6 & 0x1FFFF, a >> 22 & 1), source((c & 63) << 11 | d >> 21, a >> 23 & 1)

        def times(x, y):
            if x is None or y is None or x[0] is not None and y[0] is not None:
                return None
            x, y = (y, x) if x[0] is None else (x, y)
            return x[0], x[1], x[2] * y[3], x[3] * y[3]

        def plus(x, y):
            if x is None or y is None or x[0] is not None and y[0] is not None:
                return None
            x, y = (y, x) if x[0] is None else (x, y)
            return x[0], x[1], x[2], x[3] + y[3]
        made = {1: lambda j: s0[j], 2: lambda j: times(s0[j], s1[j]), 3: lambda j: plus(s0[j], s2[j]), 4: lambda j: plus(times(s0[j], s1[j]), s2[j])}.get(op, lambda j: None)
        new, sure = [made(j) for j in range(4)] if op else [None] * 4, a >> 10 & 7 == 7
        if op and a >> 30 & 1:
            to = outs.setdefault(d >> 2 & 31, [None] * 4)
            for j in range(4):
                if mask[j]:
                    to[j] = new[j] if sure else None
        if op and a >> 15 & 63 != 63:
            to = regs.setdefault(a >> 15 & 63, [None] * 4)
            for j in range(4):
                if mask[j]:
                    to[j] = new[j] if sure else None
        if sca:                                          # numbers worked out one at a time: nothing that is only handed on
            small = [d >> 20 - j & 1 for j in range(4)]
            to = regs.setdefault(d >> 7 & 63, [None] * 4) if d >> 7 & 63 != 63 else outs.setdefault(d >> 2 & 31, [None] * 4) if not a >> 30 & 1 else None
            for j in range(4):
                if small[j] and to is not None:
                    to[j] = None
        if d & 1:
            break
    return outs


def with_livery(code, unit, livery):
    """(the program with the livery in it, after which 16 bytes something was put in, how many registers it needs), None: not one that shows paint."""
    try:
        all_, size = orders(code)
    except (struct.error, ValueError):
        return None
    reads = [i for i, o in enumerate(all_) if o.op == TEX and o.unit == unit]
    if len(reads) != 1:
        return None
    first = reads[0]
    d = all_[first]
    if d.half or d.mask != 15 or d.none or d.end or any(o.unit == livery and o.op in (TEX, 0x18, 0x31, 0x2F) for o in all_):
        return None
    live = {c: places(d.to, 0, [c]) for c in range(4)}
    colour, weight = 0, None
    for i, o in enumerate(all_[first + 1:], first + 1):
        for k, parts, where in o.reads():
            if where & (live[0] | live[1] | live[2]):
                colour += 1
                if len(parts) < 3:
                    return None                       # its colour is used in some other way
            elif where & live[3] and weight is None and o.mask & 7 == 7 and set(parts[:3]) == {3} and o.op in (MUL, MAD):
                weight = (i, k)
        if not o.none:
            gone = places(o.to, o.half, [c for c in range(4) if o.mask >> c & 1])
            live = {c: v - gone for c, v in live.items()}
    if colour != 1 or weight is None:
        return None
    r = 1 + max([(o.to >> 1 if o.half else o.to) for o in all_ if not o.none] + [(s[1] >> 1 if s[2] else s[1]) for o in all_ for s in o.src if s[0] == 0])
    r = max(r, 5)                                     # below that some are also outputs of the program
    if r > 47:
        return None
    always = d.w[1] & 0xDFFC0000                      # no condition, no absolute value
    straight, alphas = 0xE4 << 9, 0xFF << 9           # xyzw, wwww
    D, R = d.to << 2, r << 2
    tex = [d.w[0] & ~(63 << 1 | 15 << 17) | r << 1 | livery << 17] + d.w[1:]
    add = [MAD << 24 | 7 << 9 | d.to << 1, always | D | alphas, R | straight, D | straight]
    keep = [MUL << 24 | 8 << 9 | r << 1, always | R | alphas, D | alphas, 0]
    i, k = weight
    o = all_[i]
    s = o.w[1 + k]
    new = list(o.w)
    new[1 + k] = s & ~0x1FC | R                       # the same w, of the new register
    cut = 16 * (d.at + d.size)
    out = bytearray(code[:cut])
    for q in (tex, add, keep):
        out += b''.join(back(v) for v in q)
    rest = bytearray(code[cut:16 * size])
    at = 16 * o.at - cut
    rest[at:at + 16] = b''.join(back(v) for v in new)
    return bytes(out + rest), d.at + d.size, r + 1


# ---------------------------------------------------------------------------------------------------------------------------
# What a car's materials are

class AnyModel(Model):
    KINDS = 8, 9                                        # 9: some later cars. What this script reads and changes is built up the same


class Car:
    def __init__(self, m):
        self.m = m
        h = m.u32(0x44)
        self.many, self.shaders, self.variants = m.u16(h), m.u16(h + 2), max(m.d[h + 4], 1)
        self.each = self.many // self.variants
        self.records, self.shader_at, self.samplers = m.u32(h + 8), m.u32(h + 12), m.u32(h + 0x14)
        self.head = h
        t = m.u32(0x4C)
        self.pixel, self.pixels, self.codes, self.code_count = m.u32(t + 0x2C), m.u16(t + 0x1A), m.u32(t + 0x40), m.u16(t + 0x34)
        self.entries = m.u32(m.u32(0x48) + 0x1C)
        self.code = {m.u32(self.codes + 0x20 * i): self.codes + 0x20 * i for i in range(self.code_count)}
        self.near = read_script(m, NEAR, True) + (read_script(m, AHEAD, True) if m.u16(0x12) > AHEAD else [])
        self.painted = self._paint()

    def record(self, k, variant=0):
        return self.records + 0x34 * (variant * self.each + k)

    def bindings(self, r):
        m = self.m
        return {m.text(m.u32(m.u32(r + 0xC) + 8 * i)): m.u32(m.u32(r + 0xC) + 8 * i + 4) for i in range(m.u16(r + 0xA))}

    def picture(self, s):
        """(width, height, kind, where, levels, which byte is alpha, red, green, blue) of what a sampler reads; None: the game gives it while it runs."""
        m = self.m
        if s & 0x8000 or s >= m.u16(self.head + 6):
            return None
        e = self.entries + 0x20 * m.u16(self.samplers + 0x44 * s + 0x3A)
        w, h, kind = m.u16(e + 0xC), m.u16(e + 0xE), m.d[e + 9]
        size = 4 * w * h if kind == 0x85 else max(1, (w + 3) // 4) * max(1, (h + 3) // 4) * FORMS.get(kind, 0)
        if not size or not w or not h or w > 4096 or h > 4096 or m.u32(e) + size > m.n:
            return None
        mix = m.u32(self.samplers + 0x44 * s + 0x14)
        return w, h, kind, m.u32(e), m.d[e + 0xA], tuple(mix >> 2 * i & 3 for i in range(4))

    def held(self, s):
        """1: beyond the left and right edge of the picture its edge goes on, 2: beyond the upper and lower one; else the picture starts again."""
        x = self.m.u32(self.samplers + 0x44 * s + 0xC)
        return (x & 15 not in (1, 2)) | (x >> 8 & 15 not in (1, 2)) << 1

    def look(self, k, v):
        r, m = self.record(k, v), self.m
        return m.d[r + 4:r + 10], m.d[r + 0x10:r + 0x34], {n: s if s & 0x8000 else m.u32(self.entries + 0x20 * m.u16(self.samplers + 0x44 * s + 0x3A))
                                                          for n, s in self.bindings(r).items()}

    def _paint(self):
        """The materials that are the car's paint: they wear dirt, and they change with the car's colour. A race car has one colour: there it is what
        has a paint's reflection or a printed skin."""
        a, b, m = set(), set(), self.m
        for k in range(self.each):
            names = self.bindings(self.record(k))
            if DIRT not in names:
                continue
            if any(self.look(k, v) != self.look(k, 0) for v in range(1, self.variants)):
                a.add(k)
            else:
                p = [self.picture(names[n]) for n in SKINS if n in names]
                if RAMP in names or any(q and max(q[:2]) >= 128 for q in p):
                    b.add(k)
        size = {}
        for p in drawn(self.near):
            r = m.u32(0x38) + 0x30 * p
            size[m.u16(r + 4)] = size.get(m.u16(r + 4), 0) + (m.u32(r + 0x24) & 0xFFFFFF)
        main = sum(size.get(k, 0) for k in a)
        return a if main > 600 and main > sum(size.get(k, 0) for k in b) else a | b

    def programs(self, s):
        """The records of the programs of a shader."""
        m = self.m
        a = self.shader_at + 0x28 * s
        out = [m.u32(m.u32(a + 0x24) + 0x20 * i + 0x10) for i in range(m.d[a + 9])]
        return [p for p in out if self.pixel <= p < self.pixel + 0x48 * self.pixels]           # some passes have none

    def reads(self, p, name=None):
        """{name: number of its place} of the pictures a program reads."""
        m, out = self.m, {}
        for at, n in ((m.u32(p + 0x14), m.d[p + 0xB]), (m.u32(p + 0x38), m.d[p + 0xA])):
            for i in range(n):
                out.setdefault(m.text(m.u32(at + 16 * i)), m.d[at + 16 * i + 7])
        return out

    def own_places(self, k, picture):
        """Where a corner of this material keeps its place in one of its pictures: (name of the numbers, (which, times, plus) across, the same down)."""
        m = self.m
        a = self.shader_at + 0x28 * m.u16(self.record(k) + 4)
        for i in range(m.d[a + 9]):
            v, p = m.u32(m.u32(a + 0x24) + 0x20 * i + 0xC), m.u32(m.u32(a + 0x24) + 0x20 * i + 0x10)
            if not self.pixel <= p < self.pixel + 0x48 * self.pixels:
                continue
            unit, c = self.reads(p).get(picture), self.code.get(m.u32(p))
            try:
                o = next(o for o in orders(m.d[m.u32(c + 4):m.u32(c + 4) + m.u32(c + 8)])[0] if o.op == TEX and o.unit == unit and o.src[0][0] == 1)
                put = carried(m.d[m.u32(v):m.u32(v) + m.u32(v + 4)])
                place = o.w[0] >> 13 & 15
                x, y = (put[7 + place - 4][c] for c in o.src[0][3][:2])
                names = {m.u32(m.u32(v + 0x14) + 16 * j + 4) & 0xFFFF: m.text(m.u32(m.u32(v + 0x14) + 16 * j)) for j in range(m.u16(v + 0xC) if 0 < m.u16(v + 0xC) < 17 else 0)}
                if place >= 4 and x and y and x[0] == y[0] and x[0] in names:
                    return names[x[0]], x[1:], y[1:]
            except (StopIteration, struct.error, ValueError, TypeError, KeyError, IndexError):
                pass
        return PLAIN


# ---------------------------------------------------------------------------------------------------------------------------
# The car's file with the livery's picture in it

def small_picture(code, w=SIDE):
    """Black, nothing covered; which of two equal colours a point takes spells the car's number. All its levels."""
    out = []
    while True:
        n = max(1, (w + 3) // 4) ** 2
        tail = struct.pack('<I', int(code, 16)) if w >= 8 else bytes(4)
        out.append(b''.join(b'\xff\xff' + bytes(6) + bytes(4) + (tail if i % 2 == 0 else struct.pack('<I', i * 0x9E3779B1 & 0xFFFFFFFF)) for i in range(n)))
        if w == 1:
            return out
        w //= 2


def picture_name(data, form, w, h):
    """The port's name for a picture (libs/video/rsx_texpack.c, rsx_texpack_hash)."""
    big = (1 << 64) - 1
    K = (0x9E3779B97F4A7C15, 0xC2B2AE3D27D4EB4F, 0x165667B19E3779F9, 0xD6E8FEB86659FD93)
    x = 0x5450585445583130 ^ (form & 0xBF) << 56 ^ w << 36 ^ h << 16
    lane = [x ^ K[0], x + K[1] & big, x ^ K[2], x - 0x27D4EB2F165667C5 & big]
    n = len(data) // 32 * 32
    for i in range(0, n, 32):
        for j, v in enumerate(struct.unpack_from('<4Q', data, i)):
            q = (lane[j] ^ v) * K[j] & big
            lane[j] = q ^ q >> 29
    if n != len(data):
        raise ValueError('size')
    a, b, c, d = lane
    q = a ^ b * 31 & big ^ c * 961 & big ^ d * 29791 & big ^ len(data)
    q ^= q >> 33
    q = q * 0xFF51AFD7ED558CCD & big
    q ^= q >> 33
    q = q * 0xC4CEB9FE1A85EC53 & big
    q ^= q >> 33
    return '%016X' % (q or 1)


def wearing(car, code):
    """The car's file, able to wear a livery."""
    m = car.m
    w = Writer(m)
    name = w.add(NAME.encode() + b'\0' + b'livery\0', 4)
    # the programs that show paint. Records may share one: each program is changed once, at a place that is free in all its records
    users, lists = {}, {}
    for i in range(car.pixels):
        p = car.pixel + 0x48 * i
        c = car.code.get(m.u32(p))
        if c is not None:
            users.setdefault(m.u32(c + 4), []).append((p, c))
        lists.setdefault(m.u32(p + 0x14), []).append(p)
    done = {}
    for s in sorted({m.u16(car.record(k, v) + 4) for k in car.painted for v in range(car.variants)}):
        for p in car.programs(s):
            c = car.code.get(m.u32(p))
            if p in done or c is None:
                continue
            at, size = m.u32(c + 4), m.u32(c + 8)
            same = users[at]
            read = [car.reads(q) for q, _ in same]
            unit = {r.get(DIRT) for r in read}
            taken = {u for r in read for u in r.values()}
            free = next((u for u in UNITS if u not in taken), None)
            made = with_livery(m.d[at:at + size], unit.pop(), free) if len(unit) == 1 and None not in unit and free is not None else None
            for q, _ in same:
                done[q] = made and free
            if made is None:
                continue
            data, cut, registers = made
            piece = w.add(data, 128, True)
            w.gone.append((at, at + size))
            for e in {e for _, e in same}:
                w.point(e + 4, (piece, 0))
                w.put32(e + 8, len(data))
                control = m.u32(e)
                w.d[control + 8] = max(m.d[control + 8], registers)
                for i in range(m.u32(control + 0x14)):            # where the game writes its numbers into the program
                    o = control + m.u32(control + 0x18 + 4 * i)
                    for j in range(m.u16(o)):
                        v = m.u16(o + 2 + 2 * j)
                        w.put16(o + 2 + 2 * j, v + 3 if v >= cut else v)
            for q, _ in same:
                old, n = m.u32(q + 0x14), m.d[q + 0xB]
                rows = [(m.text(m.u32(old + 16 * i)), m.d[old + 16 * i:old + 16 * i + 16], m.u32(old + 16 * i)) for i in range(n)]
                like = next(x for x in rows if x[0] == DIRT)[1]
                rows.append((NAME, bytes(4) + like[4:7] + bytes((free,)) + like[8:], (name, 0)))
                rows.sort(key=lambda x: x[0])
                lst = w.add(b''.join(bytes(4) + x[1][4:] for x in rows))
                lst.ptrs = {16 * i: x[2] for i, x in enumerate(rows)}
                w.point(q + 0x14, (lst, 0))
                w.d[q + 0xB] = n + 1
                if all(x in {y for y, _ in same} for x in lists[old]):
                    w.gone.append((old, old + 16 * n))
    needs = {s for s in range(car.shaders) if any(done.get(p) is not None for p in car.programs(s))}       # also what only shares a program
    if not needs:
        raise Bad('This car\'s paint can\'t take a livery.')
    # the picture, twice: once to be found and replaced, once for what shares a program with the paint and is none
    pair = [(small_picture(code), SIDE), (small_picture('0', 4)[:1], 4)]
    size, more = m.u16(m.u32(0x48) + 0x16), []
    for levels, side in pair:
        data = b''.join(levels)
        more.append((struct.pack('>IIBBBBHHI12x', 0, len(data), 0, 0x88, len(levels), 1, side, side, 0x10000), {0: (w.add(data, 128, True), 0)}))
    w.longer(car.entries, 0x20 * size, more)
    w.put16(m.u32(0x48) + 0x16, size + 2)
    # how it is read: as a skin is, its edges held
    count = m.u16(car.head + 6)
    like = None
    for k in range(car.many):
        for n, s in car.bindings(car.records + 0x34 * k).items():
            if n in SKINS and car.picture(s):
                like = s if like is None else like
    like = next(s for k in range(car.many) for n, s in car.bindings(car.records + 0x34 * k).items() if car.picture(s)) if like is None else like
    x = bytearray(m.d[car.samplers + 0x44 * like:car.samplers + 0x44 * like + 0x44])
    more = []
    for i, (levels, side) in enumerate(pair):
        struct.pack_into('>6I', x, 8, len(levels) << 16 | 0x88 << 8 | 0x29, 0x10730323, 0x80078020, 0xAAE4, 0x02062000, side << 16 | side)
        struct.pack_into('>H', x, 0x3A, size + i)
        more.append((bytes(x), {0x40: (name, len(NAME) + 1)}))
    w.longer(car.samplers, 0x44 * count, more)
    w.put16(car.head + 6, count + 2)
    # every material whose program reads it now names it
    start, n = m.u32(0x90), m.u16(0x8E)
    lists, more, at = {}, [], 8 * n
    points = []
    for k in range(car.many):
        r = car.records + 0x34 * k
        if m.u16(r + 4) not in needs:
            continue
        s = count if k % car.each in car.painted else count + 1
        key = m.u32(r + 0xC), m.u16(r + 0xA), s
        if key not in lists:
            rows = [(m.text(m.u32(key[0] + 8 * i)), m.u32(key[0] + 8 * i), m.u32(key[0] + 8 * i + 4)) for i in range(key[1])]
            rows.append((NAME, (name, 0), s))
            rows.sort(key=lambda q: q[0])              # the game looks a name up by halving: in the order of the letters
            lists[key] = at
            for q in rows:
                more.append((struct.pack('>II', 0, q[2]), {0: q[1]}))
                at += 8
        w.put16(r + 0xA, key[1] + 1)
        points.append((r + 0xC, lists[key]))
    w.longer(start, 8 * n, more)
    table = w.tables[-1][2]
    w.put16(0x8E, at // 8)
    for a, o in points:
        w.point(a, (table, o))
    out = w.finish()
    back_ = AnyModel(out, 'the finished file')
    if back_.split > MOST[0] or back_.n - back_.split > MOST[1]:
        raise Bad('This car\'s file has no room for a livery.')
    return out, picture_name(pair[0][0][0], 0x88, SIDE, SIDE), back_


# ---------------------------------------------------------------------------------------------------------------------------
# What the editor shows

def numbers(piece, rest, name):
    """The values of all corners of a piece: a list of tuples, None: it has none of that name."""
    q = piece.find(name)
    if q is None:
        return None
    o, n, kind = q
    if not rest or o + n * SIZES[kind] > len(rest[0]):       # a piece that keeps its places alone
        return None
    if kind == 6:                                        # a direction in 11, 11 and 10 bits
        out = []
        for c in rest:
            v = struct.unpack_from('>I', c, o)[0]
            x, y, z = v & 0x7FF, v >> 11 & 0x7FF, v >> 22
            out.append(((x - 2048 if x > 1023 else x) / 1023, (y - 2048 if y > 1023 else y) / 1023, (z - 1024 if z > 511 else z) / 511))
        return out
    s = struct.Struct('>%d%s' % (n, {1: 'h', 2: 'f', 3: 'e', 4: 'B'}[kind]))
    k = {1: 32767.0, 4: 255.0}.get(kind)
    return [tuple(v / k for v in s.unpack_from(c, o)) if k else s.unpack_from(c, o) for c in rest]


def level(d, pic, big):
    """The first level of a picture that isn't `big`: (width, height, kind, its bytes)"""
    w, h, kind, at, levels, mix = pic
    size = lambda: 4 * w * h if kind == 0x85 else max(1, (w + 3) // 4) * max(1, (h + 3) // 4) * FORMS[kind]
    while levels > 1 and big(w, h) and at + size() + size() // 4 <= len(d):
        at, w, h, levels = at + size(), max(w // 2, 1), max(h // 2, 1), levels - 1
    d = d[at:at + size()]
    if kind == 0x85 and mix != (0, 1, 2, 3):
        q = bytearray(len(d))
        for i in range(4):
            q[i::4] = d[mix[i]::4]
        d = bytes(q)
    return w, h, kind, d


def middle(d, pic):
    """The mean colour of a picture, roughly: from a small one of its levels. -> red, green, blue, alpha; 0 to 255"""
    w, h, kind, d = level(d, pic, lambda w, h: w * h > 256)
    at = 0
    if kind == 0x85:
        n = min(w * h, 4096)
        p = [struct.unpack_from('>4B', d, at + 4 * i) for i in range(n)]
        return tuple(sum(q[i] for q in p) // n for i in (1, 2, 3, 0))
    n, step, sums = max(1, (w + 3) // 4) * max(1, (h + 3) // 4), FORMS[kind], [0, 0, 0, 0]
    n = min(n, 1024)
    for i in range(n):
        q = d[at + step * i:at + step * i + step]
        a, b = struct.unpack_from('<2H', q, step - 8)
        for c in (a, b):
            sums[0] += (c >> 11) * 255 // 31
            sums[1] += (c >> 5 & 63) * 255 // 63
            sums[2] += (c & 31) * 255 // 31
        sums[3] += 510 if kind == 0x86 else q[0] + q[1] if kind == 0x88 else 2 * 17 * (sum(x & 15 for x in q[:8]) + sum(x >> 4 for x in q[:8])) // 16
    return tuple(v // (2 * n) for v in sums)


def ramp_colour(d, pic):
    """The paint's colour out of the picture that colours it by the angle: the row the paint takes, from the middle on."""
    if pic[:3] != (64, 4, 0x85):
        return middle(d, pic)[:3]
    d = level(d, pic, lambda w, h: False)[3]
    p = []
    for x in range(24, 64):
        q = ((x >> 2) * 16 + ((x & 1) | (x & 2) << 1) + 2) * 4
        p.append(d[q + 1:q + 4])
    return tuple(sum(q[i] for q in p) // len(p) for i in range(3))


def first(script):
    """The parts a car as it is delivered shows: of a choice (exhaust, wing, skirts) the first; and all the others."""
    out = []
    for x in script:
        if x[0] == 'draw':
            out.append((x[1], x[2]))
        elif x[0] == 'choice' and x[2] and x[1] not in (11, 12, 13, 14):          # those are the wheels
            out += first(x[2][0])
    return out


DARK = ('gom', 'rubber', 'black', 'kuro', 'soko', 'muf', 'net', 'mesh')


def body(car, donor):
    """The bytes of the editor's file."""
    m, d = car.m, car.m.d
    parts, shown = m.u32(0x38), [p for p, _ in first(car.near)]
    alls = [p for p in drawn(car.near) if p in shown or m.u16(parts + 0x30 * p + 4) in car.painted]
    mats, pics, seen, wheres, coat = [], [], {}, {}, None

    def of(k, part):
        """What this material looks like -> its number"""
        r = car.record(k)
        names = car.bindings(r)
        clear = m.d[parts + 0x30 * part] >> 4 & 7 == 3
        key = k, clear
        if key in seen:
            return seen[key]
        name = m.text(m.u32(r)).lower()
        alpha, glow, colour, pic, use = 0, 1, None, -1, None
        for n in ('colorMapSampler', 'diffuseMapSampler', 'decalMapSampler', 'emissionMapSampler'):
            q = car.picture(names[n]) if n in names else None
            if q:
                use, called = q, n
                break
        env = any('env' in x.lower() for p in car.programs(m.u16(r + 4)) for x in car.reads(p))
        if k in car.painted:
            skin = [car.picture(names[n]) for n in SKINS if n in names]
            skin = [q for q in skin if q and max(q[:2]) >= 128]
            if not skin:
                seen[key] = PAINT
                return PAINT
            use, glow = skin[0], 1
            called = next(n for n in SKINS if n in names and car.picture(names[n]) == use)
        elif clear and use is None:
            use = car.picture(names.get('alphaMapSampler', 0x8000))
            if use is None:
                seen[key] = GLASS
                return GLASS
            called, alpha, colour = 'alphaMapSampler', 2, (14, 14, 15)              # a net: its picture has only the holes
        elif RAMP in names and use is None:
            q = car.picture(names[RAMP])
            colour, glow = ramp_colour(d, q) if q else (200, 200, 200), 1
        elif use is None:
            colour, glow = (14, 14, 15), 1 if env and not any(x in name for x in DARK) else 0
        if use is not None:
            if not alpha:
                colour = middle(d, use)[:3]
                alpha = 1 if use[2] != 0x85 and (clear or 'alphaMapSampler' in names) else 0
            pic = len(pics)
            most = 1024 if k in car.painted else 256
            pics.append(level(d, use, lambda w, h: max(w, h) > most))
        if 'mekki' in name or 'mirror' in name:
            glow = 2
        if len(mats) >= 100:
            seen[key] = PAINT + 2
            return PAINT + 2
        mats.append((1 if k in car.painted else 0, glow if env or glow == 2 else 0, alpha, pic) + tuple(colour) + (car.held(names[called]) if use else 0,))
        seen[key] = OWN + len(mats) - 1
        if pic >= 0:
            wheres[seen[key]] = car.own_places(k, called)
        return seen[key]

    corners, tris, hidden = bytearray(), [], []
    ground = donor.ground
    front, rear = ((a + z) / 2 for a, z in donor.spots)
    read = {}
    for p in alls:
        try:
            read[p] = read_part(m, p)
        except (Bad, ValueError, IndexError, struct.error):
            pass
    high = max([y for p in read if m.u16(parts + 0x30 * p + 4) in car.painted for q in read[p] for _, y, _ in q.places] or [ground + 1.2]) - ground
    lamp = lambda y, z: y < 0.62 * high and (z < front or z > rear)
    row, count = struct.Struct('<3h3bB2H2f'), 0
    clamp = lambda v, a, z: a if v < a else z if v > z else v
    for p in read:
        k = m.u16(parts + 0x30 * p + 4)
        mat = of(k, p)
        paint = k in car.painted
        to = tris if p in shown else hidden
        name, across, down = wheres.get(mat) or PLAIN
        dirt, side, along = car.own_places(k, DIRT) if paint else PLAIN
        for q in read[p]:
            rest = q.rest()
            n, t, o = numbers(q, rest, 'normal'), numbers(q, rest, dirt) if paint else None, numbers(q, rest, name) if mat >= OWN else None
            if t and max(side[0], along[0]) >= len(t[0]):
                t = None
            if o and max(across[0], down[0]) >= len(o[0]):
                o = None
            where = {}
            for i in {i for x in q.tris for i in x}:
                x, y, z = q.places[i]
                if not (abs(x) < 4 and abs(z) < 4 and -0.5 < y - ground < 4):
                    continue
                nx, ny, nz = n[i] if n else (0, 1, 0)
                a, b = (t[i][side[0]] * side[1] + side[2], t[i][along[0]] * along[1] + along[2]) if t else (0, 0)
                u, v = (o[i][across[0]] * across[1] + across[2], o[i][down[0]] * down[1] + down[2]) if o else (0, 0)
                where[i] = count
                count += 1
                corners += row.pack(round(-8000 * x), round(8000 * (y - ground)), round(-8000 * z), clamp(round(-127 * nx), -127, 127), clamp(round(127 * ny), -127, 127),
                                    clamp(round(-127 * nz), -127, 127), mat, round(65535 * clamp(a, 0, 1)), round(65535 * clamp(b, 0, 1)), u, v)
            new = [t for t in q.tris if t[0] in where and t[1] in where and t[2] in where and len(set(t)) == 3]
            if mat == GLASS:                             # the cover of a lamp is left out, the lamp behind it isn't
                new = [t for t in new if not lamp(sum(q.places[i][1] for i in t) / 3 - ground, sum(q.places[i][2] for i in t) / 3)]
            to += [(where[a], where[b], where[c]) for a, b, c in new]
    for v in range(car.variants):
        for k in sorted(car.painted):
            q = car.picture(car.bindings(car.record(k, v)).get(RAMP, 0x8000))
            coat = ramp_colour(d, q) if q and coat is None else coat
    wide = [struct.unpack_from('>f', donor.tyres[2], 0x14 * i)[0] for i in range(donor.tyres[0])]
    wheel = donor.radius or (donor.spots[0][1] - donor.spots[0][0]) / 2
    half, inner = max(abs(x) for x in wide), min(abs(x) for x in wide)
    out = struct.pack('<8s5If6f4B', b'GT5BODY2', count, len(tris), len(hidden), len(mats), len(pics), 1 / 8000, -front, -rear, wheel, wheel, inner,
                      max(half - inner, 0.12), *(coat or (216, 218, 220)), 1 if coat else 0)
    for q in mats:
        out += struct.pack('<3Bb4B', *q)
    for w, h, kind, data in pics:
        out += struct.pack('<2H2I', w, h, kind, len(data)) + data
    out += bytes(corners)
    for q in (tris, hidden):
        out += struct.pack('<%dI' % (3 * len(q)), *[i for t in q for i in t])
    z = zlib.compressobj(6, zlib.DEFLATED, -15)
    return z.compress(out) + z.flush(), count, len(tris), len(hidden)


# ---------------------------------------------------------------------------------------------------------------------------

def put(path, data):
    with open(path + '.new', 'wb') as f:
        f.write(data)
    os.replace(path + '.new', path)


def make(gt5, code):
    if not (len(code) == 8 and code.isdigit()):
        raise Bad('"%s" is not a car.' % code)
    folder = os.path.join(gt5, 'liveries', '.cars', code)
    try:
        with open(os.path.join(folder, 'race'), 'rb') as f:
            data = f.read()
    except OSError:
        raise Bad('The game has not written this car yet.')
    m = AnyModel(data, 'This car')
    car = Car(m)
    if not car.painted:
        raise Bad('This car\'s paint can\'t take a livery.')
    donor = Donor(m, m)
    b, corners, tris, hidden = body(car, donor)
    put(os.path.join(folder, 'body'), b)
    text, out = 'version 1\n', {'ok': True, 'code': code, 'corners': corners, 'triangles': tris, 'wears': True}
    try:
        new, name, _ = wearing(car, code)
        put(os.path.join(folder, 'model'), new)
        text += 'picture ' + name + '\n'
        out.update({'picture': name, 'size': len(new), 'was': len(data)})
    except Bad as e:
        try:
            os.remove(os.path.join(folder, 'model'))
        except OSError:
            pass
        text += 'no ' + str(e) + '\n'
        out.update({'wears': False, 'text': str(e)})
    put(os.path.join(folder, 'car.txt'), text.encode())
    return out


def main(argv):
    p = argparse.ArgumentParser(description='A car that can wear a livery.')
    p.add_argument('code')
    p.add_argument('--gt5', default=os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    p.add_argument('--json', action='store_true')
    a = p.parse_args(argv)
    try:
        out = make(a.gt5, a.code)
        print(json.dumps(out) if a.json else ' '.join('%s %s' % q for q in out.items()))
        return 0
    except Bad as e:
        why, text = 'car', str(e)
    except Exception as e:                                # one plain line, the kind of the error behind it for the log
        t = e.__traceback__
        while t and t.tb_next:
            t = t.tb_next
        why, text = 'error', 'This car could not be read. (%s, line %d)' % (type(e).__name__, t.tb_lineno if t else 0)
    print(json.dumps({'ok': False, 'why': why, 'text': text}) if a.json else text)
    return 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
