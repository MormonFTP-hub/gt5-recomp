#!/usr/bin/env python3
"""Open roofs: lets a convertible drive with its roof down.

    open_roof.py make <mod folder> [--code 00110019] [--files mods_dump]      makes the open cars, all or one
    open_roof.py list                                                         the cars it knows

The disc holds two models of these cars: the one for races has the roof closed, the one for the garage has it open. This script makes a file for
races out of the garage's model, on the player's PC, from the player's own disc:
  - the picture of the car from inside keeps its bonnet: the garage's model has none for that view, so the triangles that lie where the race
    model has them are taken from the open body;
  - the simple body and the simple shadow for far away lose their roof as well;
  - what is finer than a race needs (seats, seams, dials) is thinned out and the pictures are halved, until the file is no bigger than the
    largest race file of the game.
The two files are read from <files>/car/race/<code> and <files>/car/hq/<code>; the new one goes to <mod folder>/files/car/race/<code>.
Nothing of the game is in this script."""
import copy
import os
import struct
import sys

sys.path[:0] = [os.path.dirname(os.path.abspath(__file__))]
from car_model import LIMITS, Bad, Model, New, box_points, check_pieces, draws, dxt, join, model_of, run, switch  # noqa: E402

# model code: how the car is called in our own words. The California (02250010) has an open model as well, but it only fits with a thinning
# that shows from outside.
CARS = {
    '00110019': 'Copen Active Top', '00060022': 'Cappuccino (EA11R)', '00060019': 'Cappuccino (EA21R)', '00050096': 'S2000',
    '00250015': '307 CC', '00010104': 'Eunos Roadster', '00010108': 'Eunos Roadster J-Limited',
    '00010098': 'Roadster RS', '00530026': 'SL 55 AMG', '00150007': 'Tamora', '00070021': 'Z4', '02360001': 'Tesla Roadster',
    '00090015': 'Elise', '00090019': 'Elise 111R',
}
HOOPS = {'00090015': 0.3}                      # the bar behind the seats hangs together with the roof in the far body: behind this place (z) it stays where most of it is there
MOST = LIMITS['race']                         # bytes of the largest race file on the disc: in main memory, in graphics memory
NEAR, COCKPIT, FAR, FAR_SHADOW = 0, 6, 5, 8   # the models inside a file
KITS = 0x64, 0x65, 0x66, 0x67, 0x68           # the choices that are tuning parts


# ---------------------------------------------------------------------------------------------------------------------------
# Packed parts. A part's shape is one or more pieces; a piece has a head (0x70 bytes and, where its corners hang on matrices of
# their own, a list of these), its points in two streams (the position in as few bits as it needs; everything else as in the corners' layout) and
# a list of triangles: indexes of n bits, then two bits for each triangle (0 and 1: one new corner and an edge of the triangle before; 2 and 3:
# three new corners. The game's own lists have no 2, and so have those written here).

def pieces_of(m, part):
    """The heads of a part's pieces; None for a part that isn't packed."""
    r = m.u32(0x38) + 0x30 * part
    if m.u32(r + 0xC) or not m.u32(r + 0x2C):
        return None
    levels = m.u32(m.u32(m.u32(m.u32(r + 0x2C) + 0x30) + 4) + 4)
    return list(m.u32(m.u32(levels + 8), m.d[levels + 7]))


def bits_of(data, width, count):
    s = bin(int.from_bytes(b'\1' + data, 'big'))[3:]
    return [int(s[i:i + width], 2) for i in range(0, width * count, width)]


def read_list(d, at, tris):
    """A packed list of triangles."""
    n, count = struct.unpack_from('>2H', d, at)
    size = (n * count + 15) // 16 * 2
    index = iter(bits_of(d[at + 8:at + 8 + size], n, count))
    codes = d[at + 8 + size:at + 8 + size + (2 * tris + 7) // 8]
    out, a, b, c = [], 0, 0, 0
    for i in range(tris):
        code = codes[i >> 2] >> (6 - 2 * (i & 3)) & 3
        if code > 1:
            a, b = next(index), next(index)
        elif code == 0:
            b = c
        else:
            a = c
        c = next(index)
        out.append((a, b, c))
    return out


def write_list(tris, points):
    """The same, the other way round: neighbours follow each other wherever that is possible. (Not across the edge a triangle shares with the one
    before it: the game has no code for that. A 2 in its place made it take two corners too many, and all that followed hung on wrong ones.)"""
    if max(map(max, tris)) >= points:
        raise Bad('A triangle hangs on a corner that isn\'t there.')
    edge = {}
    for i, (a, b, c) in enumerate(tris):
        for e in ((a, b), (b, c), (c, a)):
            edge.setdefault(e, []).append(i)
    used, index, codes = bytearray(len(tris)), [], []

    def free(e):
        for i in edge.get(e, ()):
            if not used[i]:
                return i
        return None
    todo = 0
    now = None
    while True:
        best = None
        if now:
            a, b, c = now
            for code, e in ((0, (a, c)), (1, (c, b))):
                i = free(e)
                if i is not None:
                    t = tris[i]
                    k = next(k for k in range(3) if (t[k], t[(k + 1) % 3]) == e)
                    best = code, i, (e[0], e[1], t[(k + 2) % 3])
                    break
        if best:
            code, i, now = best
            index.append(now[2])
        else:
            while todo < len(tris) and used[todo]:
                todo += 1
            if todo == len(tris):
                break
            code, i, now = 3, todo, tris[todo]
            # turned so that the next one can follow
            for k in range(3):
                t = now[k:] + now[:k]
                used[i] = 1
                if free((t[0], t[2])) is not None or free((t[2], t[1])) is not None:
                    now = t
                    break
            index.extend(now)
        used[i] = 1
        codes.append(code)
    n = max(points - 1, 1).bit_length()
    s = ''.join(format(v, '0%db' % n) for v in index)
    s += '0' * (-len(s) % 16)
    q = ''.join(format(c, '02b') for c in codes)
    q += '0' * (-len(q) % 8)
    out = struct.pack('>4H', n, len(index), len(index), 0) + int(s, 2).to_bytes(len(s) // 8, 'big') + int(q, 2).to_bytes(len(q) // 8, 'big')
    return out + bytes(9 + (n * len(index) + 15) // 8 + len(q) // 8 - len(out))       # one or two bytes more, as in the game's files


SIZES = {1: 2, 2: 4, 3: 2, 4: 1, 6: 4}      # bytes of one number of a corner, by its kind


def scale_of(m):
    """What turns the packed positions into metres: the same three numbers and starts in the whole file."""
    if not hasattr(m, 'scale'):
        m.scale = None
        for p in range(m.u16(0x14)):
            for at in pieces_of(m, p) or ():
                h = m.u32(at + 0x28)
                if h and m.d[h + 0xB] == 0x10:
                    m.scale = m.floats(h + 0x10, 3), m.floats(h + 0x1C, 3)
                    return m.scale
    return m.scale


def layout(m, part):
    """What a corner of this part holds: [(name, place in a corner, how many numbers, their kind)], and the bytes of a corner."""
    f = m.u32(0x40) + 0x78 * m.u16(m.u32(0x38) + 0x30 * part + 2)
    e = m.u32(f + 8)
    out = []
    for i in range(m.d[f + 0x18]):
        w = m.u32(e + 8 * i + 4)
        out.append((m.text(m.u32(e + 8 * i)), w >> 24, w >> 16 & 255, w >> 8 & 255))
    return out, m.d[f + 0x19]


class Piece:
    """A piece, or the corners and triangles of a part that isn't packed: positions, the rest of each corner, triangles."""
    def __init__(self, m, part, at=None):
        d = m.d
        self.m, self.part, self.at = m, part, at
        self.items, self.step = layout(m, part)
        r = m.u32(0x38) + 0x30 * part
        self.where_at = self.bits = self.raw = None
        self.runs = False
        if at is None:
            v, self.points = m.u32(r + 0xC), m.u32(r + 8)
            i, n = m.u32(r + 0x18), m.u32(r + 0x14)
            if m.u32(r) >> 20 & 0x40 or not i:
                raise Bad('%s has a part this script can\'t read.' % m.name)
            x = struct.unpack_from('>%dH' % n, d, i)
            self.tris = list(zip(x[::3], x[1::3], x[2::3]))
            self.rest_at, o = v, next(q[1] for q in self.items if q[0] == 'position')
            self.places = [m.floats(v + self.step * k + o, 3) for k in range(self.points)]
            return
        streams, one = m.u32(at), m.u32(at + 4)
        # lists about its corners, or several lists (one for each distance): such a piece keeps its corners
        self.runs = m.u32(at + 0xC) != 0 or d[at + 0x22] != 1
        self.points = m.u16(at + 0x30) + m.u16(at + 0x32)
        self.tris_at, self.bytes = m.u32(one + 8), m.u16(one + 4)
        self.tris = read_list(d, self.tris_at, m.u16(one))
        head, self.rest_at = m.u32(at + 0x28), m.u32(streams)
        if d[at + 0x20] == 2:
            self.where_at, self.step = m.u32(streams + 8), self.step - 12
        elif head:                             # positions alone
            self.where_at, self.rest_at, self.step = self.rest_at, 0, 0
        if self.where_at is None:              # one stream, the numbers in the order of their names
            o = 0
            for name, _, n, kind in self.items:
                if name == 'position':
                    break
                o += n * SIZES[kind]
            self.places = [m.floats(self.rest_at + self.step * k + o, 3) for k in range(self.points)]
            return
        own = d[head + 0xB] == 0x10
        self.bits = tuple(d[head + 0xC:head + 0xF])
        start = m.u32(head + 0x28, 3) if own else (0, 0, 0)
        total = sum(self.bits)
        self.raw = bits_of(d[self.where_at:self.where_at + (total * self.points + 7) // 8], total, self.points)
        size, low = scale_of(m)
        sx, sy, sz = (v / 2097152 for v in size)
        ox, oy, oz = (a + b + a / 2097152 * f / 4 for a, b, f in zip(size, low, start))
        zy, zx = self.bits[2], self.bits[2] + self.bits[1]
        my, mz = (1 << self.bits[1]) - 1, (1 << self.bits[2]) - 1
        self.places = [(ox + sx * (v >> zx), oy + sy * (v >> zy & my), oz + sz * (v & mz)) for v in self.raw]

    def rest(self):
        """The corners without the position (packed), or whole."""
        return [self.m.d[self.rest_at + self.step * k:self.rest_at + self.step * (k + 1)] for k in range(self.points)]

    def find(self, name):
        """(place of a value in a corner of rest(), how many numbers, their kind)"""
        if self.at is None:
            return next((q[1:] for q in self.items if q[0] == name), None)
        o = 0
        for q in self.items:
            if q[0] == name:
                return o, q[2], q[3]
            if q[0] != 'position' or self.where_at is None:
                o += q[2] * SIZES[q[3]]
        return None


def read_part(m, part):
    heads = pieces_of(m, part)
    return [Piece(m, part)] if heads is None else [Piece(m, part, at) for at in heads]


# ---------------------------------------------------------------------------------------------------------------------------
# The draw scripts, as far as this script needs them: "draw part n", and a choice by one of the car's numbers.

LENGTHS = {0x0E: 0, 0x0F: 0, 0x46: 0, 0x47: 0, 0x2C: 0, 0x0D: 0, 6: 1, 0x10: 1, 0x41: 2, 7: 2, 0x33: 2, 0x35: 2, 0x34: 2, 0x36: 2, 0x3E: 2,
           0x28: 2, 0x2B: 4, 0x31: 2, 0x32: 2, 0x11: 64, 0x12: 12, 0x25: 8, 8: 16}


def read_script(m, model, far=False):
    """[('draw', part, group), ('choice', number, [cases]), ('other', order)]. far: also a choice by how far away the car is, as number 'far'"""
    r = m.u32(0x30) + 0x30 * model
    base, d = m.u32(r + 0x18), m.d
    end = base + m.u32(r + 0x1C)

    def block(at, stop):
        out = []
        while at < stop:
            o = d[at]
            if o == 0:
                break
            if o == 0x3B:
                out.append(('draw', d[at + 1], d[at + 2]))
                at += 3
            elif o == 0x3C:
                out.append(('draw', m.u16(at + 1), m.u16(at + 3)))
                at += 5
            elif o == 0x4A:
                n = d[at + 1]
                out += [('draw', m.u16(at + 2 + 2 * i), m.u16(at + 2 + 2 * n)) for i in range(n)]
                at += 4 + 2 * n
            elif o == 5:
                n = d[at + 3]
                starts = [at + 6 + 2 * i + struct.unpack_from('>h', d, at + 4 + 2 * i)[0] for i in range(n)]
                k = at + 4 + 2 * n             # what happens when none of the cases fits: nothing is drawn
                while d[k] not in (9, 0x0A) and d[k] in LENGTHS:
                    k += 1 + LENGTHS[d[k]]
                after = jump(k)
                if after is None or after <= at:
                    raise Bad('%s has a draw script this script can\'t read.' % m.name)
                out.append(('choice', m.u16(at + 1), [block(s, after) for s in starts]))
                at = after
            elif far and o in (2, 3, 4):       # near, less near, ...; what follows the list ends it
                starts = [at + 3 + 2 * i + struct.unpack_from('>h', d, at + 1 + 2 * i)[0] for i in range(o)]
                k = at + 1 + 2 * o
                while d[k] in LENGTHS and k < stop:
                    k += 1 + LENGTHS[d[k]]
                after = jump(k)
                if after is None or after <= at:
                    raise Bad('%s has a draw script this script can\'t read.' % m.name)
                out.append(('choice', 'far', [block(s, after) for s in starts]))
                at = after
            elif far and o == 0x82:            # the distances of the next such choice
                at += 9
            elif o in (9, 0x0A):
                if jump(at) >= stop:
                    break
                if jump(at) <= at:
                    raise Bad('%s has a draw script this script can\'t read.' % m.name)
                at = jump(at)
            elif o in LENGTHS:
                out.append(('other', o))
                at += 1 + LENGTHS[o]
            else:
                raise Bad('%s has a draw script this script can\'t read.' % m.name)
        return out

    def jump(at):
        if d[at] == 9:
            return at + 2 + d[at + 1]
        if d[at] == 0x0A:
            return at + 3 + struct.unpack_from('>h', d, at + 1)[0]
        return None
    return block(base, end)


def drawn(script, group=None, always=False):
    out = []
    for x in script:
        if x[0] == 'draw' and group in (None, x[2]):
            out.append(x[1])
        elif x[0] == 'choice' and not always:
            for c in x[2]:
                out += drawn(c, group)
    return list(dict.fromkeys(out))


def as_it_comes(script):
    """What is drawn of a car without tuning parts: the first of every choice."""
    out = []
    for x in script:
        if x[0] == 'draw':
            out.append(x[1])
        elif x[0] == 'choice' and x[2]:
            out += as_it_comes(x[2][0])
    return list(dict.fromkeys(out))


def groups(script):
    out = set()
    for x in script:
        if x[0] == 'draw':
            out.add(x[2])
        elif x[0] == 'choice':
            for c in x[2]:
                out |= groups(c)
    return out


def write_script(script, group, other):
    """A script again, every part replaced by other[part] (a list; empty: not drawn)."""
    s = b''
    for x in script:
        if x[0] == 'draw':
            s += draws(other.get(x[1], []), group)
        elif x[0] == 'choice':
            cases = [write_script(c, group, other) for c in x[2]]
            if any(cases):
                s += switch(x[1], cases)
    return s


def most_pieces(script, count):
    """How many packed pieces one run of a script can draw: (solid, see-through)."""
    n = [0, 0]
    for x in script:
        if x[0] == 'draw':
            k = count.get(x[1], (0, 0))
        elif x[0] == 'choice':
            c = [most_pieces(c, count) for c in x[2]]
            k = [max(v) for v in zip(*c)] if c else (0, 0)
        else:
            continue
        n = [a + b for a, b in zip(n, k)]
    return n


# ---------------------------------------------------------------------------------------------------------------------------
# What is done to the triangles.

def thin(piece, grid):
    """Corners closer together than `grid` metres become one, where they face the same way and take their colour from the same place.
    -> (the corners that stay, the triangles with their new numbers, for each corner the one that stands for it)"""
    rest, places = piece.rest(), piece.places
    n, u = piece.find('normal'), piece.find('map12') or piece.find('map1')
    open_edge = {}
    for a, b, c in piece.tris:
        for e in ((a, b), (b, c), (c, a)):
            open_edge[e] = open_edge.get(e, 0) + 1
    rim = {i for e, k in open_edge.items() if open_edge.get((e[1], e[0]), 0) != k for i in e}
    cells, of = {}, []
    for i, p in enumerate(places):
        side = where = 0
        if n:
            w = struct.unpack_from('>I', rest[i], n[0])[0]
            v = [(w & 2047) - (w >> 10 & 1) * 2048, (w >> 11 & 2047) - (w >> 21 & 1) * 2048, 2 * (w >> 22) - (w >> 31) * 2048]
            k = max(range(3), key=lambda k: abs(v[k]))
            side = 2 * k + (v[k] < 0)
        if u and u[2] == 1:
            where = tuple(c >> 12 for c in struct.unpack_from('>2h', rest[i], u[0]))
        key = (int(p[0] // grid), int(p[1] // grid), int(p[2] // grid), side, where)
        cells.setdefault(key, []).append(i)
        of.append(key)
    # a corner on the piece's rim goes first: the piece beside it finds the same one
    stay = {key: min(v, key=lambda i: (i not in rim, places[i], i)) for key, v in cells.items()}
    def turn(a, b, c):
        return min((a, b, c), (b, c, a), (c, a, b))
    tris, seen, old = [], set(), {turn(*t) for t in piece.tris}
    for t in piece.tris:
        a, b, c = (stay[of[i]] for i in t)
        if a == b or b == c or c == a:
            continue
        k = turn(a, b, c)
        if k not in seen:
            seen.add(k)
            tris.append((a, b, c))
    # two that lie back to back on the same three corners are what a narrow rim leaves behind: a fin that is lit wrong from one side
    if not any(turn(a, c, b) in old for a, b, c in old):
        tris = [(a, b, c) for a, b, c in tris if turn(a, c, b) not in seen]
    if not tris:
        tris = [piece.tris[0]]
    used = sorted({i for t in tris for i in t})
    number = {v: i for i, v in enumerate(used)}
    return used, [tuple(number[i] for i in t) for t in tris], [number.get(stay[k]) for k in of]


def samples(p, tri, step):
    """Points on a triangle, no further apart than about `step`."""
    a, b, c = p[tri[0]], p[tri[1]], p[tri[2]]
    (ax, ay, az), (bx, by, bz), (cx, cy, cz) = a, b, c
    long = max((ax - bx) ** 2 + (ay - by) ** 2 + (az - bz) ** 2, (bx - cx) ** 2 + (by - cy) ** 2 + (bz - cz) ** 2, (cx - ax) ** 2 + (cy - ay) ** 2 + (cz - az) ** 2)
    if long < step * step:
        return a, b, c
    n = int(long ** 0.5 / step) + 1
    return [((i * ax + j * bx + k * cx) / n, (i * ay + j * by + k * cy) / n, (i * az + j * bz + k * cz) / n)
            for i in range(n + 1) for j in range(n + 1 - i) for k in (n - i - j,)]


class Near:
    """Is a point near a surface? In a grid of cubes, every cube the surface touches and those around it count."""
    def __init__(self, size):
        self.size, self.cells = size, set()
        self.round = [(x, y, z) for x in (-1, 0, 1) for y in (-1, 0, 1) for z in (-1, 0, 1)]

    def add(self, pieces):
        s, cells = self.size, set()
        for q in pieces:
            for t in q.tris:
                for p in samples(q.places, t, s):
                    cells.add((int(p[0] // s), int(p[1] // s), int(p[2] // s)))
        for x, y, z in cells:
            for a, b, c in self.round:
                self.cells.add((x + a, y + b, z + c))
        return self

    def share(self, p, tri):
        """How much of a triangle lies near: 0..1."""
        s, cells = self.size, self.cells
        v = [(int(q[0] // s), int(q[1] // s), int(q[2] // s)) in cells for q in samples(p, tri, 2 * s)]
        return sum(v) / len(v)


class Along(Near):
    """The same, but only a surface that faces the same way counts: a seat beside a side window is not that window. `back`: so does its back."""
    def __init__(self, size, above, back=True):
        Near.__init__(self, size)
        self.ways, self.above, self.back = {}, above, back

    def add(self, pieces):
        s = self.size
        for q in pieces:
            for t in q.tris:
                if max(q.places[i][1] for i in t) > self.above:
                    way = tuple(round(2 * x) for x in facing(q.places, t))
                    for p in samples(q.places, t, s):
                        self.ways.setdefault((int(p[0] // s), int(p[1] // s), int(p[2] // s)), set()).add(way)
        self.cells = {(x + a, y + b, z + c) for x, y, z in self.ways for a, b, c in self.round}
        return self

    def share(self, p, tri):
        s, n = self.size, facing(p, tri)
        side = abs if self.back else float
        v = [(int(q[0] // s), int(q[1] // s), int(q[2] // s)) in self.cells and any(side(sum(a * b for a, b in zip(w, n))) > 0.75 * sum(a * a for a in w) ** 0.5
                 for a, b, c in self.round for w in self.ways.get((int(q[0] // s) + a, int(q[1] // s) + b, int(q[2] // s) + c), ()) if any(w))
             for q in samples(p, tri, 2 * s)]
        return sum(v) / len(v)


def cross(p, tri):
    (ax, ay, az), (bx, by, bz), (cx, cy, cz) = p[tri[0]], p[tri[1]], p[tri[2]]
    ux, uy, uz, vx, vy, vz = bx - ax, by - ay, bz - az, cx - ax, cy - ay, cz - az
    return uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx


def facing(p, tri):
    x, y, z = cross(p, tri)
    size = (x * x + y * y + z * z) ** 0.5 or 1
    return [x / size, y / size, z / size]


def area(p, tri):
    x, y, z = cross(p, tri)
    return (x * x + y * y + z * z) ** 0.5 / 2


def joined(key, lists):
    """What hangs together, corner to corner: a function that names the panel of a corner."""
    up = {}

    def top(x):
        while up.setdefault(x, x) != x:
            up[x] = up[up[x]]
            x = up[x]
        return x
    for k, tris in zip(key, lists):
        for a, b, c in tris:
            one = top(k[a])
            up[top(k[b])] = one
            up[top(k[c])] = one
    return top


def panels(parts, model):
    """What the view from inside shows, `model`, out of the open car's parts {part: pieces}: {part: [the corners of each piece]}.
    What hangs together is a panel, and it is taken as a whole: so it ends where it ends and not in the middle of a triangle. A small one has
    to face the same way too: a mirror's glass is not its housing. Where that leaves a gap, the large panels give the part that lies there,
    without crumbs: a mirror's frame that is one piece with its front."""
    near, along, got = Near(0.01).add(model), Along(0.01, -1e9, False).add(model), Near(0.01)
    out, rest = {}, []
    for p, pieces in parts.items():
        key = [[tuple(round(c, 4) for c in v) for v in q.places] for q in pieces]
        top = joined(key, [q.tris for q in pieces])
        whole, inside, same = {}, {}, {}
        for q, k in zip(pieces, key):
            for t in q.tris:
                one, size = top(k[t[0]]), area(q.places, t)
                whole[one] = whole.get(one, 0) + size
                n = near.share(q.places, t)
                if n:
                    inside[one] = inside.get(one, 0) + size * n
                    same[one] = same.get(one, 0) + size * along.share(q.places, t)
        take = {k for k, v in inside.items() if v > 0.6 * whole[k] and (whole[k] > 0.05 or same[k] > 0.8 * whole[k])}
        out[p] = [{i for t in q.tris if top(k[t[0]]) in take for i in t} for q, k in zip(pieces, key)]
        for q, k in zip(pieces, key):
            for t in q.tris:
                if top(k[t[0]]) in take:
                    got.cells.update((int(x // 0.01), int(y // 0.01), int(z // 0.01)) for x, y, z in samples(q.places, t, 0.01))
        rest.append((p, pieces, key, [[t for t in q.tris if top(k[t[0]]) in inside and top(k[t[0]]) not in take and whole[top(k[t[0]])] > 0.05] for q, k in zip(pieces, key)]))
    got.cells = {(x + a, y + b, z + c) for x, y, z in got.cells for a, b, c in got.round}
    gaps = [copy.copy(q) for q in model]
    for q in gaps:
        q.tris = [t for t in q.tris if got.share(q.places, t) < 0.5]
    near, along = Near(0.01).add(gaps), Along(0.01, -1e9, False).add(gaps)
    for p, pieces, key, lists in rest:
        lists = [[t for t in tris if near.share(q.places, t) > 0.6 and along.share(q.places, t) > 0.8] for q, tris in zip(pieces, lists)]
        top, size = joined(key, lists), {}
        for q, k, tris in zip(pieces, key, lists):
            for t in tris:
                size[top(k[t[0]])] = size.get(top(k[t[0]]), 0) + area(q.places, t)
        for k, tris, on in zip(key, lists, out[p]):
            on.update(i for t in tris if size[top(k[t[0]])] > 0.002 for i in t)
    return out


def is_paint(m, part):
    h = m.u32(0x44)
    r = m.u32(h + 8) + 0x34 * m.u16(m.u32(0x38) + 0x30 * part + 4)
    return any(m.text(m.u32(m.u32(r + 0xC) + 8 * i)) == 'reflectColorShiftMapSampler' for i in range(m.u16(r + 0xA)))


# ---------------------------------------------------------------------------------------------------------------------------

class Writer:
    """Changes to a file: new pieces, lists that grow, pieces that go."""
    def __init__(self, m):
        self.m, self.d = m, bytearray(m.d)
        self.new, self.moved, self.gone, self.tables = [], {}, [], []
        self.parts, self.formats = [], []      # records to add
        self.heap = self.add(align=128)

    def put16(self, a, v):
        struct.pack_into('>H', self.d, a, v)

    def put32(self, a, v):
        struct.pack_into('>I', self.d, a, v)

    def add(self, data=b'', align=16, graphics=False):
        p = New(data, align, graphics)
        self.new.append(p)
        return p

    def store(self, data, align=16):
        """Bytes without addresses, all in one piece."""
        self.heap.data += bytes(-len(self.heap.data) % align)
        at = len(self.heap.data)
        self.heap.data += data
        return self.heap, at

    def longer(self, start, size, more):
        """A list with records added: `more` holds (bytes, addresses in them). The last step: later changes to the old list are lost."""
        p = self.add(self.d[start:start + size])
        for a, v in self.m.ptrs.items():
            if start <= a < start + size:
                p.ptrs[a - start] = self.moved.pop(a, v)
        for data, ptrs in more:
            at = len(p.data)
            p.data += data
            p.ptrs.update({at + o: v for o, v in ptrs.items()})
        self.tables.append((start, start + size, p))
        self.gone.append((start, start + size))

    def point(self, a, to):
        """An address of the old file goes somewhere else; also one that was empty."""
        self.m.ptrs[a] = self.m.ptrs.get(a, 0)
        self.moved[a] = to

    def finish(self):
        m = self.m

        def now(v):
            if isinstance(v, int):
                for a, z, p in self.tables:
                    if a <= v < z:
                        return p, v - a
            return v
        for a, v in m.ptrs.items():
            if a not in self.moved and now(v) is not v:
                self.moved[a] = now(v)
        for p in self.new:
            p.ptrs = {o: now(v) for o, v in p.ptrs.items()}
        keep, at = [], 0
        for a, z in sorted(self.gone):
            if a > at:
                keep.append((at, a))
            at = max(at, z)
        if at < m.n:
            keep.append((at, m.n))
        keep = [q for a, z in keep for q in ([(a, m.split), (m.split, z)] if a < m.split < z else [(a, z)])]
        old, m.d = m.d, bytes(self.d)
        try:
            return join(m, keep, self.new, self.moved)
        finally:
            m.d = old


def half(data, w, h, form):
    """A packed picture (DXT1 0x86, DXT5 0x88) at half its width and height; None if it has see-through points DXT1 has no room for."""
    size, out = 8 if form == 0x86 else 16, bytearray(w * h)
    full = [((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31) for v in range(65536)] if w * h >= 1 << 20 else None
    for n in range(w * h // 16):
        at = n * size
        c0, c1, bits = struct.unpack_from('<HHI', data, at + size - 8)
        a, b = (full[v] if full else ((v >> 11) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31) for v in (c0, c1))
        if c0 > c1 or form != 0x86:
            four = a, b, tuple((2 * x + y) // 3 for x, y in zip(a, b)), tuple((x + 2 * y) // 3 for x, y in zip(a, b))
        elif bits & bits >> 1 & 0x55555555:
            return None
        else:
            four = a, b, tuple((x + y) // 2 for x, y in zip(a, b)), b
        clear = None
        if form == 0x88:
            e, f = data[at], data[at + 1]
            clear = [e, f] + ([((7 - k) * e + k * f) // 7 for k in range(1, 7)] if e > f else [((5 - k) * e + k * f) // 5 for k in range(1, 5)] + [0, 255])
            deep = int.from_bytes(data[at + 2:at + 8], 'little')
        x, y = n % (w // 4) * 2, n // (w // 4) * 2
        for k, i in enumerate((0, 2, 8, 10)):
            q = [four[bits >> 2 * j & 3] for j in (i, i + 1, i + 4, i + 5)]
            o = 4 * ((y + k // 2) * (w // 2) + x + k % 2)
            out[o:o + 3] = bytes((sum(c[2 - j] for c in q) + 2) // 4 for j in range(3))
            out[o + 3] = 255 if clear is None else (sum(clear[deep >> 3 * j & 7] for j in (i, i + 1, i + 4, i + 5)) + 2) // 4
    return dxt(w // 2, h // 2, bytes(out), None if form == 0x86 else -1)


def halve_pictures(w, most):
    """The biggest pictures lose their finest level until the graphics part is small enough; one that has only one level is made again at half its size."""
    m, d = w.m, w.d
    t = m.u32(0x48)
    entries, many = m.u32(t + 0x1C), m.u16(t + 0x16)
    size = {}
    for i in range(many):
        e = entries + 0x20 * i
        if m.u32(e):
            size.setdefault(m.u32(e), [0, []])[1].append(i)
            size[m.u32(e)][0] = m.u32(e + 4)
    total, cut, single, never = m.n - m.split, {}, {}, set()
    while total > most:
        best = None
        for at, (_, users) in size.items():
            e = entries + 0x20 * users[0]
            k, f = cut.get(at, 0), m.d[e + 9]
            x, y = m.u16(e + 0xC) >> k, m.u16(e + 0xE) >> k
            if at in never or m.d[e + 0xB] != 1 or max(x, y) <= 64 or min(x, y) <= 32 or f not in (0x85, 0x86, 0x87, 0x88):
                continue
            if m.d[e + 0xA] > k + 1 or m.d[e + 0xA] == 1 and f in (0x86, 0x88):
                z = x * y * 4 if f == 0x85 else x * y // (2 if f == 0x86 else 1)
                if best is None or z > best[0]:
                    best = z, at, f, x, y, m.d[e + 0xA] == 1
        if not best:
            break
        z, at, f, x, y, one = best
        if one:
            data = half(single.get(at) or m.d[at:at + size[at][0]], x, y, f)
            if data is None:
                never.add(at)
                continue
            single[at] = data
            z = z * 3 // 4
        cut[at] = cut.get(at, 0) + 1
        total -= z
    small = {}
    for at, k in cut.items():
        bytes_, users = size[at]
        e = entries + 0x20 * users[0]
        x, y, unit, skip = m.u16(e + 0xC), m.u16(e + 0xE), 8 if m.d[e + 9] == 0x86 else 16, 0
        less = 0 if at in single else k
        for i in range(less):
            skip += (x >> i) * (y >> i) * 4 if m.d[e + 9] == 0x85 else ((x >> i) + 3) // 4 * (((y >> i) + 3) // 4) * unit
        data = w.add(single.get(at) or m.d[at + skip:at + bytes_], 128, True)
        w.gone.append((at, at + bytes_))
        for i in users:
            e = entries + 0x20 * i
            w.put32(e + 4, len(data.data))
            d[e + 0xA] -= less
            w.put16(e + 0xC, x >> k)
            w.put16(e + 0xE, y >> k)
            w.point(e, (data, 0))
            small[i] = k, less
    for head, count in ((m.u32(0x44) + 0x14, m.u16(m.u32(0x44) + 6)), (t + 0x18, m.u16(t + 0x14))):
        for s in range(m.u32(head), m.u32(head) + 0x44 * count, 0x44):
            k, less = small.get(m.u16(s + 0x3A), (0, 0))
            if k:
                w.put32(s + 8, m.u32(s + 8) - (less << 16))
                w.put16(s + 0x1C, m.u16(s + 0x1C) >> k)
                w.put16(s + 0x1E, m.u16(s + 0x1E) >> k)
    return len(cut)


def head_of(m, at, points):
    """The head of a piece with one list of triangles, for the corners of the piece at `at` (of its lists, one for each distance, the nearest).
    `points`: how many corners it has by now, some may have been left out. What stands behind the streams belongs to it as well: the bits of a
    packed position, and the matrices that corners hang on. The game's jobs read both without a question, see check_pieces. A piece with one
    list and all its corners gives the very bytes it has."""
    u16, u32, d = m.u16, m.u32, m.d
    streams, block, end = d[at + 0x20], u32(at + 0xC), at + 0x20 + u32(at + 0x1C)
    h = bytearray(0x50)
    h[0x20:0x23] = d[at + 0x20], d[at + 0x21], 1
    struct.pack_into('>H', h, 0x2C, u16(at + 0x2C))
    struct.pack_into('>HHI', h, 0x30, 0, points, 1)
    one = u32(at + 4)
    h[0x40:0x50] = d[one:one + 8] + bytes(4) + d[one + 12:one + 16]
    here = New(h)
    here.ptrs = {0: (here, 0x50), 4: (here, 0x40), 0x24: (here, 0x30), 0x48: u32(one + 8)}
    for i in range(streams):
        q = u32(at) + 8 * i
        here.ptrs[len(h)] = u32(q)
        h += bytes(4) + d[q + 4:q + 8]
    h += bytes(-len(h) % 16)
    if u32(at + 0x28):
        here.ptrs[0x28] = u32(at + 0x28)
        tail = (block or end) - 16
        h += d[tail:tail + 16]
    if block:
        n, b = 4 * u16(block + 8), len(h)
        h += d[block:block + 0x30] + d[end - n:end]
        struct.pack_into('>H', h, b + 0xA, 0xC)                 # how many words behind the block its list of matrices begins
        here.ptrs.update({b + o: u32(block + o) for o in range(0xC, 0x20, 4) if u32(block + o)})
        here.ptrs.update({0xC: (here, b), b + 0x20: (here, b + 0x30)})
    struct.pack_into('>I', h, 0x1C, len(h) - 0x20)
    h += bytes(-len(h) % 16)
    struct.pack_into('>H', h, 0x2E, (len(h) - 0x20) // 16)
    here.data = h
    return here


def part_of(w, m, part, own, streams, first):
    """A part that shows some triangles of another one: its corners, its material, a list of its own. -> its number"""
    r = m.u32(0x38) + 0x30 * part
    rec = bytearray(m.d[r:r + 0x30])
    box = (w.store(m.d[m.u32(r + 0x28):m.u32(r + 0x28) + 96]))
    total = sum(len(t) for _, t in own)
    struct.pack_into('>I', rec, 0x24, rec[0x24] << 24 | total)
    q, t = own[0]
    if q.at is None:
        struct.pack_into('>I', rec, 0x14, 3 * total)
        w.parts.append((rec, {0xC: m.u32(r + 0xC), 0x18: w.store(struct.pack('>%dH' % (3 * total), *[i for x in t for i in x]), 128), 0x28: box}))
        return m.u16(0x14) + len(w.parts) - 1
    n = len(own)
    old = m.u32(m.u32(r + 0x2C) + 0x30)
    level = m.u32(m.u32(old + 4) + 4)
    size = 0x31 + 4 * n
    block = w.add(bytearray(size))
    struct.pack_into('>3xx4x4xHH', block.data, 0, n, size)
    block.data[0x10:0x14] = b'\0\1\1\1'
    struct.pack_into('>4H', block.data, 0x20, 1, m.u16(level + 2), first, n)
    block.ptrs = {4: (block, 0x10), 0x14: (block, 0x20), 0x18: (block, size - 1), 0x28: (block, 0x30)}
    for i, (q, t) in enumerate(own):
        a, here = q.at, head_of(m, q.at, q.points)
        w.new.append(here)
        new = write_list(t, q.points)
        struct.pack_into('>HHHH', here.data, 0x40, len(t), 0, len(new), 0)
        rest, where = streams.get(a, (None, None))
        both = m.d[a + 0x20] == 2
        here.ptrs[0x48] = w.store(new, 128)
        here.ptrs[0x50] = (rest if both or not q.bits else where) or m.u32(m.u32(a))
        if both:
            here.ptrs[0x58] = where or m.u32(m.u32(a) + 8)
        block.ptrs[0x30 + 4 * i] = (here, 0)
    shape = w.add(bytes(0x40))
    shape.ptrs = {0x30: (block, 0)}
    w.parts.append((rec, {0x28: box, 0x2C: (shape, 0)}))
    return m.u16(0x14) + len(w.parts) - 1


def put_roof(w, m, cuts, off, fixed, kits, group):
    """Some tuning parts are a hard top: with one of them the far body has its roof as before. -> how many there are"""
    gone = [(p, cuts[p][k], t) for (p, k), t in off.items() if p in fixed and cuts[p][k].at is None]
    whole = sum(area(q.places, x) for _, q, t in gone for x in t)
    tops = [kit for kit, near in kits.items() if sum(area(q.places, x) * near.share(q.places, x) for _, q, t in gone for x in t) > 0.5 * whole]
    if not tops:
        return 0
    parts = [part_of(w, m, p, [(q, t)], {}, 0) for p, q, t in gone]
    s = m.u32(0x30) + 0x30 * FAR
    heap, at = w.moved[s + 0x18]
    script = bytes(heap.data[at:at + struct.unpack_from('>I', w.d, s + 0x1C)[0]])
    for what in sorted({v for v, _ in tops}):
        script = switch(what, [draws(parts, group) if (what, k) in tops else b'' for k in range(1 + max(k for v, k in tops if v == what))]) + script
    w.point(s + 0x18, w.store(script))
    w.put32(s + 0x1C, len(script))
    return len(tops)


def put_lid(w, m, cuts, off, fixed, high, roof, group):
    """The far body's hole gets a dark lid: the roof's own triangles pressed flat, in the colour of the dark windows; and what still stands
    above it (the windscreen) gets a back."""
    where = {}
    for (p, k), gone in off.items():
        if p in fixed and not is_paint(m, p):
            for t in gone:
                a, b, c = (cuts[p][k].places[i] for i in t)
                u, v = [y - x for x, y in zip(a, b)], [y - x for x, y in zip(a, c)]
                size = sum((u[i - 2] * v[i - 1] - u[i - 1] * v[i - 2]) ** 2 for i in range(3))
                where[(p, k, t)] = size
    if not where:
        return
    p, k, t = max(where, key=where.get)        # the largest window: its middle is the colour
    q = cuts[p][k]
    items, step = layout(m, p)
    rest, corner = q.rest(), bytearray(step)
    for name, o, n, kind in items:
        if name in ('position', 'normal'):
            continue
        a = q.find(name)[0]
        form = '>%d%s' % (n, {1: 'h', 2: 'f', 3: 'e', 4: 'B'}[kind])
        v = [struct.unpack_from(form, rest[i], a) for i in t]
        v = v[0] if kind == 4 else [sum(x) / 3 if kind != 1 else sum(x) // 3 for x in zip(*v)]
        struct.pack_into(form, corner, o, *v)
    at, turned = next(x[1] for x in items if x[0] == 'position'), next((x[1] for x in items if x[0] == 'normal'), None)
    if turned is not None:
        struct.pack_into('>I', corner, turned, 1023 << 11)          # straight up
    data, tris, number = bytearray(), [], {}

    def put(v):
        v = tuple(round(x, 4) for x in v)
        if v not in number:
            number[v] = len(number)
            corner[at:at + 12] = struct.pack('>3f', *v)
            data.extend(corner)
        return number[v]
    # the windscreen and its frame stand above the lid, down to where they end; every other corner that stays is the body's, and there the lid meets it
    up, low, tops = set(), [], set()
    for n in fixed:
        for j, q in enumerate(cuts[n]):
            for t in set(q.tris) - set(off.get((n, j), ())):
                v = tuple(q.places[i] for i in t)
                if min(x[1] for x in v) > high - 0.2 and max(x[1] for x in v) > min(roof, high + 0.1):
                    if max(x[1] for x in v) > roof:
                        up.add(v)
                        tops.update(tuple(round(c, 3) for c in x) for x in v)
                    elif facing(q.places, t)[2] < -0.3:
                        low.append(v)
    more, glass = low, set()                   # glass: corners in the middle of the windscreen, where the lid has nothing to meet
    while more:
        more = [v for v in low if v not in up and sum(tuple(round(c, 3) for c in x) in tops for x in v) > 1]
        up.update(more)
        tops.update(tuple(round(c, 3) for c in x) for v in more for x in v)
        glass.update(tuple(x) for v in more for x in v if x[1] > min(y[1] for y in v) + 0.03)
    stands = lambda v: tuple(v) in up
    edge, skin, plate, tied, loose = {}, Near(0.015), [], set(), set()
    for n in fixed:
        for j, q in enumerate(cuts[n]):
            for t in set(q.tris) - set(off.get((n, j), ())):
                v = [q.places[i] for i in t]
                if not stands(v):
                    skin.cells.update(tuple(int(c // 0.015) for c in x) for x in samples(q.places, t, 0.015))
                for x in v:
                    if x[1] < high + 0.12 and tuple(x) not in glass:       # the lowest corners of the windscreen too; further up it is a wall
                        edge.setdefault(tuple(int(c // 0.015) for c in x), set()).add(tuple(x))

    def flat(v):
        """Where a corner of the roof goes: to the body's corner beside it (two pieces of one body differ by a hair), or nowhere when it lies
        on the body anyway; else down to the lid."""
        c = [int(x // 0.015) for x in v]
        near = [(sum((x - y) ** 2 for x, y in zip(v, e)), e) for i in (-1, 0, 1) for j in (-1, 0, 1) for k in (-1, 0, 1)
                for e in edge.get((c[0] + i, c[1] + j, c[2] + k), ())]
        if near and min(near)[0] < 0.015 ** 2:
            tied.add(put(min(near)[1]))
            return min(near)[1]
        if v[1] < high or v[1] < high + 0.12 and any((c[0] + i, c[1] + j, c[2] + k) in skin.cells for i, j, k in skin.round):
            return v
        loose.add(put((v[0], high, v[2])))
        return v[0], high, v[2]
    for n in fixed:
        for j, q in enumerate(cuts[n]):
            gone = set(off.get((n, j), ()))
            for t in q.tris:
                a, b, c = (q.places[i] for i in t)
                above = stands((a, b, c))
                if above and t not in gone:
                    tris.append((put(a), put(c), put(b)))
                if above or t in gone:
                    a, b, c = flat(a), flat(b), flat(c)
                    size = (b[2] - a[2]) * (c[0] - a[0]) - (b[0] - a[0]) * (c[2] - a[2])
                    if size < 0:
                        b, c = c, b
                    if abs(size) > 1e-4:
                        plate.append((put(a), put(b), put(c)))
    # where the lid ends in the air a wall goes on to the nearest edge of the body, which stands a little higher or further out: the roof stood
    # inside it. Without such an edge the lid goes on for 4 cm
    place = {i: v for v, i in number.items()}

    def ends(tris):
        e = {e for a, b, c in tris for e in ((a, b), (b, c), (c, a))}
        return sorted((a, b) for a, b in e if (b, a) not in e)
    rim = {}
    for n in fixed:
        for j, q in enumerate(cuts[n]):
            v = [tuple(round(x, 4) for x in y) for y in q.places]
            left = [(tuple(v[i] for i in t), stands([q.places[i] for i in t]) and (facing(q.places, t)[2] > 0.2) + 1) for t in set(q.tris) - set(off.get((n, j), ()))]
            wall = [e for e in ends([t for t, up in left if up == 2]) if max(e[0][1], e[1][1]) < high + 0.12]      # behind the seats, below a bar
            for (a, b), far in [(e, 0.12) for e in ends([t for t, up in left if not up])] + [(e, 0.2) for e in wall]:
                for x in samples((a, b), (0, 1, 1), 0.01):
                    rim.setdefault((int(x[0] // 0.2), int(x[2] // 0.2)), []).append((x, far))
    edges, way, lip = ends(plate), {}, {}
    for a, b in edges:
        x, z = place[b][0] - place[a][0], place[b][2] - place[a][2]
        size = (x * x + z * z) ** 0.5 or 1
        for i in (a, b):
            way[i] = [k + y / size for k, y in zip(way.get(i, (0, 0)), (-z, x))]
    for i, (x, z) in way.items():
        v, size = place[i], (x * x + z * z) ** 0.5
        if i in tied or size < 0.2:
            continue
        c = int(v[0] // 0.2), int(v[2] // 0.2)
        near = [(sum((x - y) ** 2 for x, y in zip(v, e)), e, far) for k in (-1, 0, 1) for n in (-1, 0, 1) for e, far in rim.get((c[0] + k, c[1] + n), ())]
        near = [x for x in near if x[0] < x[2] ** 2]
        if near:
            lip[i] = put(min(near)[1])
        elif i in loose:
            lip[i] = put((v[0] + 0.04 * x / size, v[1] - 0.01, v[2] + 0.04 * z / size))
    for a, b in edges:
        if a in lip:
            plate.append((b, a, lip[a]))
        if b in lip:
            plate.append((b, lip.get(a, a), lip[b]))
    tris += [t for t in plate if len(set(t)) == 3]
    r = m.u32(0x38) + 0x30 * p
    rec = bytearray(m.d[r:r + 0x30])
    f = m.u16(r + 2)
    a = m.u32(0x40) + 0x78 * f
    if m.u32(a + 0x14):                        # the packed layout's twin for plain corners, with lists of its own
        note, names = m.u32(a + 0x74), m.u32(a + 8)
        own = w.add(m.d[names:names + 8 * m.d[a + 0x18]])
        own.ptrs = {o - names: v for o, v in m.ptrs.items() if names <= o < names + len(own.data)}
        x = bytearray(m.d[a:a + 0x78])
        x[0x14:0x18] = bytes(4)
        ptrs = {o - a: v for o, v in m.ptrs.items() if a <= o < a + 0x78 and o - a not in (8, 0x14, 0x74)}
        ptrs.update({8: (own, 0), 0x74: (w.add(m.d[note:note + 0x10]), 0)})
        w.formats.append((x, ptrs))
        f = m.u16(0x18) + len(w.formats) - 1
    v = list(number)
    lo, hi = [min(x[i] for x in v) for i in range(3)], [max(x[i] for x in v) for i in range(3)]
    struct.pack_into('>HH', rec, 0, m.u16(r) & 0xFF7F, f)
    struct.pack_into('>4I', rec, 8, len(v), 0, 0, 3 * len(tris))
    struct.pack_into('>4I', rec, 0x18, 0, 0, 0xFFFF, len(tris))
    rec[0x28:0x30] = bytes(8)
    w.parts.append((rec, {0xC: w.store(data, 128), 0x18: w.store(struct.pack('>%dH' % (3 * len(tris)), *[i for t in tris for i in t]), 128),
                          0x28: w.store(box_points(lo, hi))}))
    s = m.u32(0x30) + 0x30 * FAR
    script = draws([m.u16(0x14) + len(w.parts) - 1], group) + m.d[m.u32(s + 0x18):m.u32(s + 0x18) + m.u32(s + 0x1C)]
    w.point(s + 0x18, w.store(script))
    w.put32(s + 0x1C, len(script))


class Study:
    """What the two files say before anything is changed: what one sees of the car from outside, what goes with the roof, what the view from
    inside shows. Once for a car; every way to thin it uses the same."""


def study(race, m):
    o = Study()
    o.near = near = read_script(m, NEAR)
    group = next(x[2] for x in near if x[0] == 'draw')
    o.body = drawn(near, group)                # the wheels' brakes have groups of their own and stay as they are
    pieces = {p: read_part(m, p) for p in drawn(near)}

    # Outside is what lies along the simple body for far away
    hull = Along(0.035, -1e9, False).add(q for p in drawn(read_script(m, FAR)) for q in read_part(m, p))

    def outside(q):
        t = [(q.places, t) for t in q.tris[::max(len(q.tris) // 60, 1)]]
        return sum(area(*x) * hull.share(*x) for x in t) > 0.4 * sum(area(*x) for x in t)
    o.outside = {(p, k) for p in o.body for k, q in enumerate(pieces[p]) if q.at is not None and not q.runs and outside(q)}

    # the far body and the far shadow without the roof
    far = drawn(read_script(m, FAR))
    cuts = {p: read_part(m, p) for p in far}
    fixed = set(drawn(read_script(m, FAR), always=True))
    high = max(v[1] for p in fixed for q in cuts[p] for v in q.places)
    open_body = Along(0.04, 0.45 * high).add(q for p in as_it_comes(near) if p in pieces for q in pieces[p])
    kits = {(x[1], k): Along(0.04, 0.45 * high).add(q for p in drawn(c, group) for q in pieces[p])
            for x in near if x[0] == 'choice' and x[1] in KITS for k, c in enumerate(x[2]) if k and drawn(c, group)}
    skin = Near(0.02).add(q for p in as_it_comes(near) if p in pieces for q in pieces[p])

    hoop = HOOPS.get(m.name[-8:], 9)

    def leaves(q, t, p, low, top):
        """Is this triangle of the far body roof? What the open car has too stays. So does the windscreen where most of it is there; anything else
        only with every corner on the open car: one corner in the air is a tooth on the edge."""
        n, v = facing(q.places, t), [q.places[i] for i in t]
        if sum(x[1] for x in v) <= 3 * low or max(x[1] for x in v) <= top:
            return False
        there = open_body.share(q.places, t)
        if min(x[2] for x in v) > hoop:
            return there < 0.55
        if there >= 0.95 and all(x[1] <= min(0.7 * high, top) or tuple(int(c // 0.02) for c in x) in skin.cells for x in v):
            return False
        return n[2] > -0.35 or there < 0.85 or min(x[1] for x in v) > 0.85 * high and p in fixed and n[1] > 0.9
    kit_of = {p: (x[1], k) for x in read_script(m, FAR) if x[0] == 'choice' for k, c in enumerate(x[2]) if k for p in drawn(c)}

    def cut(low, top):
        off = {}
        for p, qs in cuts.items():
            kit = kits.get(kit_of.get(p))
            for k, q in enumerate(qs):
                gone = [t for t in q.tris if leaves(q, t, p, low, top) and not (kit and kit.share(q.places, t) > 0.5)]
                if gone:
                    off[(p, k)] = gone
        return off

    # first only what reaches high up; it says where the roof is. Then everything above the doors, whose tops the open car shows
    off = cut(0.5 * high, 0.8 * high)
    if sum(area(cuts[p][k].places, t) for (p, k), gone in off.items() if p in fixed for t in gone) < 0.5:
        off = {}                               # open already
    lid = None
    if off:
        z = sorted(cuts[p][k].places[i][2] for (p, k), gone in off.items() if p in fixed for t in gone for i in t)
        z = z[len(z) // 3], z[-1 - len(z) // 3]
        z = (z[0] + z[1]) / 2
        body_of = [v for p in as_it_comes(near) if p in pieces for q in pieces[p] for t in q.tris for v in (q.places[i] for i in t)]
        wide = 0.65 * max(abs(v[0]) for v in body_of)
        lid = max(v[1] for v in body_of if abs(v[0]) > wide and abs(v[2] - z) < 0.15) - 0.02
        off = cut(lid - 0.05, lid + 0.05)
    o.fixed, o.high, o.kits, o.off, o.lid = fixed, high, kits, off, lid

    # what the view from inside shows of the car: the open body where the race model has something for it
    model = [q for p in drawn(read_script(race, COCKPIT)) for q in read_part(race, p)]
    o.inner = panels({p: pieces[p] for p in drawn(near)}, model)             # a car with lamps that pop up has its bonnet outside the body's group
    o.model = sum(area(q.places, t) for q in model for t in q.tris)
    return o


def open_car(race, hq, car, grid, say=None):
    """One file for races out of the garage's open model."""
    m, w = hq, Writer(hq)
    u16, u32 = m.u16, m.u32
    parts_at = u32(0x38)
    record = lambda p: parts_at + 0x30 * p
    near, body = car.near, car.body
    pieces = {p: read_part(m, p) for p in drawn(near)}

    # thinner: what is inside (seats, seams, dials); what one sees from outside only when it has to be, and never more than 4 mm
    seen_from_outside = 0
    before = after = 0
    streams, stands = {}, {}                   # head -> where its corners are now; which corner stands for which
    for p in body:
        total = 0
        for k, q in enumerate(pieces[p]):
            before += len(q.tris)
            total += len(q.tris) if q.at is not None and q.runs else 0
            if q.at is None:
                after += len(q.tris)
            if q.at is None or q.runs:
                continue
            rest = where = None
            out = (p, k) in car.outside
            seen_from_outside += len(q.tris) if out else 0
            fine = grid[1] if out else grid[0]
            if fine:
                used, tris, stands[p, k] = thin(q, fine)
                r, step = q.rest(), sum(q.bits) if q.bits else 0
                if q.step:
                    rest = w.store(b''.join(r[i] for i in used))
                    w.gone.append((q.rest_at, q.rest_at + q.step * q.points))
                    w.moved[u32(q.at)] = rest
                if q.bits:
                    s = ''.join(format(q.raw[i], '0%db' % step) for i in used)
                    s += '0' * (-len(s) % 8)
                    where = w.store(int(s, 2).to_bytes(len(s) // 8, 'big'))
                    w.gone.append((q.where_at, q.where_at + (step * q.points + 7) // 8))
                    w.moved[u32(q.at) + (8 if q.step else 0)] = where
                q.places, q.points, q.tris = [q.places[i] for i in used], len(used), tris
                w.put16(q.at + 0x32, len(used))
                w.put32(u32(q.at + 0x24), len(used))
            new = write_list(q.tris, q.points)
            one = u32(q.at + 4)
            w.put16(one, len(q.tris))
            w.put16(one + 4, len(new))
            w.moved[one + 8] = w.store(new, 128)
            w.gone.append((q.tris_at, q.tris_at + q.bytes))
            streams[q.at] = rest, where
            total += len(q.tris)
        after += total
        if total:
            w.put32(record(p) + 0x24, u32(record(p) + 0x24) & 0xFF000000 | total)

    # the far body and the far shadow without the roof
    far_group = max(groups(read_script(m, FAR)))
    cuts = {p: read_part(m, p) for p in drawn(read_script(m, FAR))}
    off, lid = car.off, car.lid
    closed = 0
    if off:
        put_lid(w, m, cuts, off, car.fixed, lid, 0.8 * car.high, far_group)
        closed = put_roof(w, m, cuts, off, car.fixed, car.kits, far_group)
    for (p, k), gone in off.items():
        q = cuts[p][k]
        left = set(q.tris) - set(gone)
        left = [t for t in q.tris if t in left] or [(0, 0, 0)]
        r = record(p)
        if q.at is None:
            w.point(r + 0x18, w.store(struct.pack('>%dH' % (3 * len(left)), *[i for t in left for i in t]), 128))
            w.gone.append((u32(r + 0x18), u32(r + 0x18) + 2 * u32(r + 0x14)))
            w.put32(r + 0x14, 3 * len(left))
        else:
            new, one = write_list(left, q.points), u32(q.at + 4)
            w.put16(one, len(left))
            w.put16(one + 4, len(new))
            w.moved[one + 8] = w.store(new, 128)
            w.gone.append((q.tris_at, q.tris_at + q.bytes))
        w.put32(r + 0x24, struct.unpack_from('>I', w.d, r + 0x24)[0] - len(gone) + (len(left) if left == [(0, 0, 0)] else 0))
    if lid is not None:
        for p in drawn(read_script(m, FAR_SHADOW)):
            for q in read_part(m, p):
                o = next(x[1] for x in q.items if x[0] == 'position')
                for i, v in enumerate(q.places):
                    if q.at is None and v[1] > lid:
                        struct.pack_into('>f', w.d, q.rest_at + q.step * i + o + 4, lid)

    # what the view from inside shows of the car
    other, count, mats, sizes = {}, {}, set(), 0
    params = u32(0x94)
    sizes_at, first = u32(params + 0x28), u16(params + 0xC)
    seen = size = 0
    for p, inner in car.inner.items():
        own = []
        for k, q in enumerate(pieces[p]):
            on = inner[k]
            if (p, k) in stands:
                on = {stands[p, k][i] for i in on}
            t = [t for t in q.tris if t[0] in on and t[1] in on and t[2] in on]
            if t:
                own.append((q, t))
        if not own:
            continue
        n = part_of(w, m, p, own, streams, first + sizes)
        if own[0][0].at is not None:
            sizes += 2 * len(own)
            count[p] = (0, len(own)) if u32(record(p)) >> 28 & 2 else (len(own), 0)
        other[p] = [n]
        mats.add(u16(record(p) + 4))
        seen += sum(len(t) for _, t in own)
        size += sum(area(q.places, x) for q, t in own for x in t)
    if not other:
        raise Bad('%s has nothing where the race model has its bonnet.' % m.name)
    number = far_group + 1
    script = write_script(near, number, other) + b'\0'
    r, s = u32(0x30) + 0x30 * COCKPIT, race.u32(0x30) + 0x30 * COCKPIT
    w.d[r:r + 0x10] = race.d[s:s + 0x10]
    w.put32(r + 0x10, 8)
    w.point(r + 0x14, w.store(race.d[race.u32(s + 0x14):race.u32(s + 0x14) + 96]))
    w.point(r + 0x18, w.store(script))
    w.put32(r + 0x1C, len(script))
    w.d[r + 0x20:r + 0x30] = race.d[s + 0x20:s + 0x30]
    # the materials of every model, one list behind the other: as in all of the game's files
    lists, all_of_them, starts = u32(0xB0), b'', {}
    for i in range(u16(0x10)):
        q = lists + 0x40 * i
        if i == COCKPIT or u32(q):
            starts[q] = len(all_of_them)
            all_of_them += struct.pack('>%dH' % len(mats), *sorted(mats)) if i == COCKPIT else m.d[u32(q):u32(q) + 2 * u16(q + 0x30)]
    place = w.store(all_of_them)
    for q, o in starts.items():
        w.point(q, (place[0], place[1] + o))
    b = lists + 0x40 * COCKPIT
    solid, clear = most_pieces(near, count)
    w.d[b + 0x28:b + 0x40] = struct.pack('>4HH14x', solid, clear, 0, 0, len(mats))
    # the game notes a size for every packed piece, two for each: the new ones get places of their own
    w.point(params + 0x28, w.store(bytes(4 * (first + sizes))))
    w.gone.append((sizes_at, sizes_at + 4 * first))
    w.put16(params + 0xC, first + sizes)

    w.pictures = halve_pictures(w, MOST[1])
    w.put16(0x14, u16(0x14) + len(w.parts))
    w.put16(0x18, u16(0x18) + len(w.formats))
    w.longer(parts_at, 0x30 * u16(0x14), w.parts)
    w.longer(u32(0x40), 0x78 * u16(0x18), w.formats)
    out = w.finish()
    if say is not None:
        say.update(before=before, after=after, outside=seen_from_outside, lid=lid, tops=closed, roof=sum(map(len, off.values())), inside=seen, part=round(size / car.model, 2), pictures=w.pictures, grid=grid)
    return out


# how close corners may be, in metres: inside, outside
GRIDS = ((0, 0), (0.002, 0), (0.003, 0), (0.004, 0), (0.005, 0), (0.006, 0), (0.008, 0), (0.008, 0.002), (0.01, 0.002), (0.012, 0.002),
         (0.012, 0.003), (0.015, 0.003), (0.015, 0.004), (0.02, 0.004), (0.025, 0.004), (0.03, 0.004))


def make(code, files, say=None):
    """The finished file of one car, as fine as it fits."""
    race, hq = model_of(files, 'race', code), model_of(files, 'hq', code)
    low, high, best, car = 0, len(GRIDS) - 1, None, None
    while low <= high:
        k = (low + high) // 2
        note = {}
        try:
            car = car or study(race, hq)
            data = open_car(race, Model(hq.d, hq.name), car, GRIDS[k], note)
        except (struct.error, ArithmeticError, LookupError, TypeError, ValueError, StopIteration, RecursionError):
            raise Bad('The files of the %s are not what this script expects.' % CARS.get(code, 'car'))
        split = struct.unpack_from('>I', data, 0x6C)[0]
        if split <= MOST[0] and len(data) - split <= MOST[1]:
            best, high = (data, note), k - 1
        else:
            low = k + 1
    if not best:
        raise Bad('The open %s does not fit.' % CARS.get(code, 'car'))
    check_pieces(Model(best[0], 'the finished file'))        # it must read again
    if say is not None:
        say.update(best[1])
    return best[0]


def main(argv):
    opts, rest = {}, []
    it = iter(argv)
    for a in it:
        if a.startswith('--'):
            opts[a[2:]] = next(it, '')
        else:
            rest.append(a)
    if rest == ['list']:
        for code, name in CARS.items():
            print(code, name)
        return 0
    if len(rest) == 2 and rest[0] == 'make':
        codes = [opts['code']] if opts.get('code') else list(CARS)
        bad = 0
        for code in codes:
            try:
                if code not in CARS:
                    raise Bad('There is no open model of the car %s on the disc, or this script doesn\'t know it.' % code)
                note = {}
                data = make(code, opts.get('files') or 'mods_dump', note)
                folder = os.path.join(rest[1], 'files', 'car', 'race')
                os.makedirs(folder, exist_ok=True)
                path = os.path.join(folder, code)
                with open(path + '.new', 'wb') as f:
                    f.write(data)
                os.replace(path + '.new', path)
                print('%s: %.1f MB, %s of %s triangles' % (CARS[code], len(data) / 1e6, format(note['after'], ','), format(note['before'], ',')))
            except Bad as e:
                print('%s: %s' % (CARS.get(code, code), e))
                bad += 1
        return 1 if bad else 0
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(run(sys.argv[1:], main, 'The open roof could not be made.'))
