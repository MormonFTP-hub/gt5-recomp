"""A car model of the player's own, made into the game's car model files.

    car_model.py build <mod folder> --code <model code> --donor <label or model code> --out <folder> [--files <folder>] [--wheels <axles,front track,rear track>]
    car_model.py check <a car model file of the game>      reads it, writes it again and says whether it is the same
    car_model.py info <body.glb>                           what the converter sees in a model

`build` reads <mod folder>\\body.glb and writes <out>\\car\\race\\<code> and <out>\\car\\hq\\<code>. It ends with 0, or with 1 and one plain
line that says what is wrong. The same input gives the same output. <out>\\body.txt gets the body's sizes for the game's list of cars.

--files is a folder with files of the player's own disc as the game itself wrote them (GT5_MODS_DUMP=1, GT5_MODS_FETCH, gt5_modfiles.cpp):
car/race/00180001, car/hq/00180001 (the base: its materials and programs are used) and car/race/<donor> (where the wheels stand).
Nothing of the game is in this script: it knows where things lie, the rest comes from the player's disc.
--wheels, in metres, - for not given: car.txt's distance between the axles and tracks. Without it, those of the wheels in body.glb, else the donor's.

How the files are built up: wip_v0102/deck1221/sixty/own3d/DESIGN.md of the development tree.
"""
import errno, json, os, struct, sys, zlib


class Bad(Exception):
    """One plain line for the player."""


# ---------------------------------------------------------------------------------------------------------------------------
# The game's car model file ("MDL3"): two parts in one file. The first (up to the number at 0x6C) stays in main memory, the second goes to
# graphics memory. Every address in it is an offset from the start of the file; the game's loader (2.11: 0x8C8534) adds the place of the
# part to each. The class below knows every one of these addresses, so a file can be taken apart and put together again.

class Model:
    KINDS = 8,

    def __init__(self, data, name='the file'):
        self.d = data
        self.n = len(data)
        self.name = name
        self.ptrs = {}                       # where an address stands -> what it points to
        self.blocks = []                     # (start, size, what it is), only pieces whose size is known
        self.seen = set()
        if self.n < 0x100 or data[:4] != b'MDL3' or self.u16(0xC) not in self.KINDS:
            raise Bad('%s is not a car model of this game.' % name)
        if self.u32(4) != self.n:
            raise Bad('%s is not complete.' % name)
        self.split = self.u32(0x6C)
        try:
            self._walk()
        except (struct.error, IndexError, ValueError):
            raise Bad('%s is damaged.' % name)
        for a, v in self.ptrs.items():
            if v > self.n:
                raise Bad('%s is damaged.' % name)

    # numbers
    def u32(self, a, n=None):
        if n is None:
            return struct.unpack_from('>I', self.d, a)[0]
        return struct.unpack_from('>%dI' % n, self.d, a)

    def u16(self, a):
        return struct.unpack_from('>H', self.d, a)[0]

    def floats(self, a, n):
        return struct.unpack_from('>%df' % n, self.d, a)

    def text(self, a):
        return self.d[a:self.d.index(b'\0', a)].decode('latin1')

    # addresses
    def _p(self, a):
        v = self.u32(a)
        if v:
            self.ptrs[a] = v
        return v

    def _block(self, a, size, name):
        if size > 0:
            if a + size > self.n:
                raise ValueError(name)
            self.blocks.append((a, size, name))

    def _text(self, a):
        v = self._p(a)
        if v:
            self._block(v, self.d.index(b'\0', v) + 1 - v, 'text')

    def _list(self, a, count, size, name, each=None):
        """An address of a list of `count` records of `size` bytes."""
        v = self._p(a)
        if v and (v, name) not in self.seen:
            self.seen.add((v, name))
            self._block(v, count * size, name)
            if each:
                for i in range(count):
                    each(v + i * size)
        return v

    def _names(self, a, count, name):
        self._list(a, count, 8, name, self._text)

    def _walk(self):
        u16, u32, p = self.u16, self.u32, self._p
        self._block(0, 0xD0, 'header')
        self.ptrs[8] = u32(8)
        self.ptrs[0x6C] = self.split

        def model(m):
            v = p(m + 0x14)
            if v:
                self._block(v, 12 * u32(m + 0x10), 'model box')
            v = p(m + 0x18)
            if v:
                self._block(v, u32(m + 0x1C), 'draw script')
        self._list(0x30, u16(0x10), 0x30, 'models', model)
        self._names(0x34, u16(0x12), 'model names')
        self._list(0x40, u16(0x18), 0x78, 'vertex formats', self._vertex_format)
        self._list(0x38, u16(0x14), 0x30, 'parts', self._part)
        self._names(0x3C, u16(0x16), 'part names')
        self._list(0x44, 1, 0x18, 'materials head', self._materials)
        v = p(0x48)
        if v:
            self._textures(v)
        v = p(0x4C)
        if v:
            self._programs(v)
        self._list(0x50, u16(0x1A), 0x48, 'list 50', lambda a: self._text(a + 0x40))
        self._list(0x54, u16(0x2A), 4, 'list 54', lambda a: (p(a), self._block(u32(a), 8, 'list 54 entry'), self._text(u32(a))))
        self._names(0x58, u16(0x1E), 'list 58')
        self._names(0x5C, u16(0x22), 'list 5c')
        p(0x64)
        p(0x68)
        self._list(0x78, u16(0x26), 0x14, 'list 78', lambda a: p(a + 0x10))
        v = p(0x84)
        if v:
            self._block(v, 8, 'list 84')
            p(v)
        self._list(0x88, u16(0x2C), 0x28, 'list 88', self._list88)
        self._names(0x90, u16(0x8E), 'list 90')
        v = p(0x94)
        if v:
            self._params(v)
        self._list(0x9C, u16(0x98), 0x80, 'joints')
        self._names(0xA0, u16(0x9A), 'joint names')
        self._list(0xA4, u16(0x28), 4, 'list a4', p)
        v = p(0xA8)
        if v:
            self._block(v, 0x10, 'list a8')

        def ac(a):
            self._list(a + 4, u32(a), 0x20, 'list ac 1', lambda b: p(b + 0xC))
            self._list(a + 0xC, u16(a + 0x1C), 0x10, 'list ac 2', p)
        self._list(0xAC, 1, 0x20, 'list ac', ac)
        self._list(0xB0, u16(0x10), 0x40, 'list b0', p)

        def b8(v):
            self._list(v + 4, u16(v), 0x10, 'list b8 a', lambda a: (self._text(a), p(a + 8)))
            self._list(v + 8, u16(v + 2), 8, 'list b8 b', lambda a: p(a + 4))
            self._list(v + 0x14, u16(v + 0x18), 0x10, 'list b8 c', self._text)
        self._list(0xB8, 1, 0x1C, 'list b8', b8)
        self._list(0xBC, 1, 0x20, 'list bc', lambda a: self._list(a + 0xC, u16(a + 8), 8, 'list bc e', lambda b: p(b + 4)))

        def region(a):
            v = p(a)
            if v:
                self._block(v, 0x40, 'region')
                self.ptrs[v + 0x3C] = u32(v + 0x3C)
                for o in range(0x14, 0x2C, 4):
                    p(v + o)
        self._list(0xC0, u16(0xC4), 4, 'regions', region)

    def _vertex_format(self, a):
        self._text(a)
        self._names(a + 8, self.d[a + 0x18], 'format elements')
        p = self._p
        p(a + 0x14)
        p(a + 0x74)

    def _part(self, a):
        u16, u32, p = self.u16, self.u32, self._p
        v, kind = p(a + 0xC), u32(a)
        if v:
            fmt = u32(0x40) + 0x78 * (kind & 0xFFFF)
            self._block(v, self.d[fmt + 0x19] * u32(a + 8), 'vertices')
        v = p(a + 0x18)
        if v:
            self._block(v, u32(a + 0x14) * (4 if kind >> 20 & 0x40 else 2), 'indices')
        v = p(a + 0x28)
        if v:
            self._block(v, 96, 'part box')
        v = p(a + 0x2C)
        if v:
            self._block(v, 0x40, 'shape')
            p(v + 0x2C)
            self._list(v + 0x30, 1, 0x10, 'packed', self._packed)

    def _packed(self, e):
        """Triangles in the packed form that the console's side processors unpack."""
        u16, p = self.u16, self._p

        def geometry(q):
            p(q + 8)
            self._list(q + 0xC, u16(q), 8, 'geometry c', p)
            p(q + 0x10)
            self._list(q + 0x18, 1, 0x30, 'geometry 18', self._six)
            self._list(q + 0x1C, 1, 0xC, 'geometry 1c', p)

        def a_side(a):
            self._list(a + 4, u16(a + 2), 4, 'packed a4', lambda b: self._list(b, 1, 0x20, 'geometry', geometry))
            self._list(a + 8, u16(a + 2), 0xC, 'packed a8', self._twelve)

        def b_side(a):
            self._list(a + 4, u16(a), 0x10, 'detail level', self._level)
            p(a + 8)
        self._list(e, 1, 0x10, 'packed a', a_side)
        self._list(e + 4, 1, 0x10, 'packed b', b_side)

    def _twelve(self, b):
        self._p(b + 4)
        self._list(b + 8, self.u16(b), 0x18, 'twelve e', lambda q: [self._p(q + o) for o in (4, 8, 12, 16, 20)])

    def _level(self, a):
        n = self.d[a + 7]
        self._list(a + 8, n, 4, 'segments', lambda b: self._list(b, 1, 0x30, 'segment', self._segment))
        self._list(a + 0xC, n, 0xC, 'twelve', self._twelve)

    def _six(self, q):
        for o in (0xC, 0x10, 0x14, 0x18, 0x1C, 0x20):
            self._p(q + o)

    def _segment(self, g):
        d, p = self.d, self._p
        self._list(g, d[g + 0x20], 8, 'segment 0', p)
        self._list(g + 4, d[g + 0x22], 0x10, 'segment 4', lambda b: p(b + 8))
        self._list(g + 8, d[g + 0x23], 4, 'segment 8', p)
        self._list(g + 0xC, d[g + 0x22], 0x30, 'segment c', self._six)
        p(g + 0x10)
        p(g + 0x24)
        p(g + 0x28)

    def _materials(self, m):
        u16, p, d = self.u16, self._p, self.d

        def record(a):
            self._text(a)
            self._names(a + 0xC, u16(a + 0xA), 'bindings')

        def shader(a):
            self._text(a)
            p(a + 0xC)
            passes = d[a + 9]
            if passes > 1:
                p(a + 0x10)
                p(a + 0x14)
                self._list(a + 0x18, u16(a + 0x22), 8, 'shader 18', lambda b: p(b + 4))
                p(a + 0x1C)
                p(a + 0x24)
            elif passes == 1:
                self._names(a + 0x10, u16(a + 0xA), 'shader names')
                self._list(a + 0x24, 1, 0x20, 'pass', lambda b: [p(b + o) for o in (4, 8, 12, 16)])
            else:
                self._names(a + 0x10, u16(a + 0xA), 'shader names')
                for o in (0x18, 0x1C, 0x20, 0x24):
                    p(a + o)
        self._list(m + 8, u16(m), 0x34, 'materials', record)
        self._list(m + 0xC, u16(m + 2), 0x28, 'shaders', shader)
        self._list(m + 0x10, d[m + 5], 0xA0, 'states')
        self._list(m + 0x14, u16(m + 6), 0x44, 'samplers', lambda a: self._text(a + 0x40))

    def _textures(self, t):
        u16, u32, p = self.u16, self.u32, self._p
        self._block(t, 0x40, 'TXS3')
        self.ptrs[t + 8] = u32(t + 8)
        self.ptrs[t + 0x20] = u32(t + 0x20)
        p(t + 0xC)
        self._list(t + 0x18, u16(t + 0x14), 0x44, 'samplers 2', lambda a: self._text(a + 0x40))

        def entry(a):
            v = p(a)
            if v:
                self._block(v, u32(a + 4), 'texture')
            p(a + 0x18)
        self._list(t + 0x1C, u16(t + 0x16), 0x20, 'texture table', entry)
        self._list(t + 0x28, u16(t + 0x24), 8, 'textures 28', lambda a: p(a + 4))
        self._list(t + 0x2C, u16(t + 0x26), 0xC, 'textures 2c', lambda a: p(a + 4))
        p(t + 0x30)
        self._list(t + 0x38, u16(t + 0x34), 0x1C, 'textures 38',
                   lambda a: self._list(a + 8, u16(a + 4), 8, 'textures 38 e', lambda b: p(b + 4)))
        p(t + 0x3C)

    def _programs(self, t):
        u16, u32, p, d = self.u16, self.u32, self._p, self.d

        def values(a, count, name):
            self._list(a, count, 0x10, name, self._text)
        self._block(t, 0x44, 'SHDS')
        self.ptrs[t + 8] = u32(t + 8)
        self.ptrs[t + 0x28] = u32(t + 0x28)
        p(t + 0x10)
        self._list(t + 0x1C, u16(t + 0x16), 0xC, 'programs 1c', self._text)

        def vertex(a):
            self._text(a)
            for o, c in ((0x10, 8), (0x14, 0xA), (0x18, 0xC)):
                values(a + o, u16(a + c), 'vertex values %x' % o)
            p(a + 0x1C)
        self._list(t + 0x20, u16(t + 0x18), 0x28, 'vertex programs', vertex)

        def pixel(a):
            self._text(a)
            for o, c in ((0x10, u16(a + 8)), (0x14, d[a + 0xB]), (0x18, u16(a + 0xC)), (0x38, d[a + 0xA])):
                values(a + o, c, 'pixel values %x' % o)
            for o in (0x1C, 0x20, 0x44):
                p(a + o)
        self._list(t + 0x2C, u16(t + 0x1A), 0x48, 'pixel programs', pixel)

        def pixel2(a):
            self._text(a)
            for o, c in ((0x10, 8), (0x14, 0xA), (0x18, 0xC)):
                values(a + o, u16(a + c), 'pixel2 values %x' % o)
            p(a + 0x20)
        self._list(t + 0x24, u16(t + 0x1A), 0x28, 'pixel programs 2', pixel2)

        def s38(a):
            self._list(a + 4, u16(a + 2), 4, 'programs 38 a', p)
            self._list(a + 8, u16(a), 0x10, 'programs 38 b', lambda b: (p(b + 4), p(b + 8)))
        self._list(t + 0x38, u16(t + 0x30), 0x10, 'programs 38', s38)

        def s3c(a):
            v = p(a)
            self._block(v, 0x10, 'programs 3c e')
            self._text(v)
            p(v + 0xC)
        self._list(t + 0x3C, u16(t + 0x32), 4, 'programs 3c', s3c)

        def code(a):
            p(a)
            v = p(a + 4)
            if v:
                self._block(v, u32(a + 8), 'pixel code')
        self._list(t + 0x40, u16(t + 0x34), 0x20, 'pixel code table', code)

    def _params(self, v):
        u16, p = self.u16, self._p
        self._block(v, 0x2C, 'params')
        p(v + 0x10)
        self._list(v + 0x14, u16(v + 2), 4, 'params 14', p)
        self._list(v + 0x18, u16(v + 4), 0x20, 'params 18', lambda a: p(a + 8))
        self._list(v + 0x1C, u16(v + 6), 8, 'params 1c', lambda a: p(a + 4))
        self._list(v + 0x20, u16(v + 8), 8, 'params 20', lambda a: p(a + 4))
        p(v + 0x24)
        p(v + 0x28)

    def _list88(self, a):
        u16, p = self.u16, self._p
        self._text(a)
        p(a + 8)
        self._list(a + 0xC, u16(a + 0x10), 0x20, 'list 88 c', lambda b: [p(b + o) for o in (4, 8, 12, 16)])
        self._list(a + 0x14, u16(a + 0x12), 4, 'list 88 14', p)
        p(a + 0x1C)


class New:
    """A new piece of a file: bytes, and the addresses in it. An address is (piece, offset) or an offset of the old file."""
    def __init__(self, data=b'', align=16, graphics=False):
        self.data = bytearray(data)
        self.align = align
        self.graphics = graphics
        self.ptrs = {}
        self.at = None


def join(model, keep, new=(), moved=None, drop=None):
    """Writes a file again. `keep`: pieces (start, end) of the old file in their order; `new`: New pieces, put at the end of their part;
    `moved`: {where an address stands in the old file: its new target, (piece, offset) or an old offset}; `drop`: addresses of the old file
    that may point to what was left out (they become 0). Every other address must point to a piece that was kept."""
    moved, drop = moved or {}, drop or set()
    split, out, places = model.split, bytearray(), []

    def fill(align):
        out.extend(bytes(-len(out) % align))

    def old(part):
        for a, b in keep:
            if (a >= split) == part:
                # an old piece keeps its place inside 128 bytes: nothing in it can lose its alignment
                out.extend(bytes((a - len(out)) % 128))
                places.append((a, b, len(out)))
                out.extend(model.d[a:b])

    def fresh(part):
        for piece in new:
            if piece.graphics == part:
                fill(piece.align)
                piece.at = len(out)
                out.extend(piece.data)
    old(False)
    fresh(False)
    fill(128)
    new_split = len(out)
    old(True)
    fresh(True)
    fill(64)

    def where(v):
        if isinstance(v, tuple):
            return v[0].at + v[1]
        if v == split:
            return new_split
        for a, b, at in places:
            if a <= v < b:
                return at + v - a
        for a, b, at in places:              # an address right behind a list
            if v == b:
                return at + v - a
        return None
    for a, v in model.ptrs.items():
        at = where(a)
        if at is None or (a == split and a not in moved):
            continue
        t = where(moved.get(a, v))
        if t is None:
            if a not in drop:
                raise ValueError('address %x to %x, which is not in the new file' % (a, v))
            t = 0
        struct.pack_into('>I', out, at, t)
    for piece in new:
        for o, v in piece.ptrs.items():
            t = where(v)
            if t is None:
                raise ValueError('a new address to %r, which is not in the new file' % (v,))
            struct.pack_into('>I', out, piece.at + o, t)
    struct.pack_into('>I', out, 4, len(out))
    struct.pack_into('>I', out, 0x6C, new_split)
    return bytes(out)


# The most of each that one packed piece has in the game's own files for races and for the garage.
PIECE = {'lists': 6, 'corners': 1300, 'triangles': 2400, 'matrices': 110}
JOB_ROOM = 0x8000                            # bytes the job that draws a piece has for everything it is given; the game's largest takes 0x6909


def check_pieces(m):
    """Is every packed part of a finished file (a Model) whole? The jobs on the game's side processors believe what a piece's head says and have
    nothing that stops them: a head without its last bytes makes one write past its buffer, over the addresses it goes back to, and the game
    stands still at the start of the race; a list of triangles in another form than theirs gives walls and splinters in the picture. So a file like
    that is refused here. All car files of the game pass. -> how many pieces there are"""
    try:
        return _pieces(m)
    except (struct.error, IndexError, ValueError):
        raise Bad('%s is damaged.' % m.name)


def _list_fits(d, at, tris, corners):
    """Does a packed list of triangles name as many corners as the game will take from it, and only some that are there? See open_roof.read_list."""
    if not tris:
        return True
    bits, count, again = struct.unpack_from('>3H', d, at)
    at, size = at + 8, (bits * count + 15) // 16 * 2
    codes = int.from_bytes(d[at + size:at + size + (2 * tris + 7) // 8], 'big') >> -2 * tris % 8
    low = (1 << 2 * tris) // 3                                # a one for each triangle
    new = codes >> 1 & low
    if new & ~codes or not count == again == tris + 2 * bin(new).count('1') or not 0 < bits <= 16:
        return False
    s = bin(int.from_bytes(b'\1' + d[at:at + size], 'big'))[3:]
    return max(s[i:i + bits] for i in range(0, bits * count, bits)) < format(corners, '0%db' % bits) or corners >> bits > 0


def _pieces(m):
    u16, u32, d = m.u16, m.u32, m.d
    count = 0

    def must(good, what):
        if not good:
            raise Bad('The finished car can\'t be used: part %d %s.' % (part, what))
    for part in range(u16(0x14)):
        r = u32(0x38) + 0x30 * part
        moves = d[r + 1] & 0x80 != 0             # corners that hang on matrices of their own (what bends in a crash)
        if u32(r + 0xC) or not u32(r + 0x2C):
            must(not moves, 'has no list of matrices')
            continue
        f = u32(0x40) + 0x78 * u16(r + 2)
        levels = u32(u32(u32(r + 0x2C) + 0x30) + 4)
        for level in range(u32(levels + 4), u32(levels + 4) + 0x10 * u16(levels), 0x10):
            for h in u32(u32(level + 8), d[level + 7]):
                count += 1
                streams, lists, size, block, packing = d[h + 0x20], d[h + 0x22], u32(h + 0x1C), u32(h + 0xC), u32(h + 0x28)
                end = tail = h + 0x20 + size
                must(1 <= lists <= PIECE['lists'] and streams in (1, 2) and 16 * u16(h + 0x2E) == (size + 15 & ~15), 'is not complete')
                must(moves == (block != 0), 'has no list of matrices')
                matrices = 0
                if block:
                    matrices, tail = u16(block + 8), block
                    must(h < block < end and matrices <= PIECE['matrices'] and u32(block + 0x20) == block + 0x30 * lists
                         and block + 0x30 * lists + 4 * matrices == end, 'has a wrong list of matrices')
                    matrices = sum(u16(block + 0x30 * lists + 4 * i + 2) for i in range(matrices))
                bits, step = 0, d[f + 0x19]
                if packing:
                    bits, step = sum(d[packing + 0xC:packing + 0xF]), step - 12
                    tail -= 16
                    must(d[tail] == bits and not any(d[tail + 1:tail + 16]), 'doesn\'t say how its corners are packed')
                must(tail >= h + 0x30 + (8 * lists + 15 & ~15) + 16 * lists + (8 * streams + 15 & ~15), 'is not complete')
                for i in range(lists):
                    one = u32(h + 4) + 0x10 * i
                    corners = u16(h + 0x30 + 8 * i) + u16(h + 0x32 + 8 * i)
                    room = 0x500 + 48 * matrices + corners * step + corners * bits // 8 + u16(one + 4)
                    must(corners <= PIECE['corners'] and u16(one) <= PIECE['triangles'] and room <= JOB_ROOM, 'has too much in one piece')
                    must(_list_fits(d, u32(one + 8), u16(one), corners), 'has a list of triangles the game reads in another way')
    return count


# ---------------------------------------------------------------------------------------------------------------------------
# The player's model: one .glb file (glTF 2.0, binary). Only what a car needs is read; everything is checked before it is used.

LIMITS = {
    'file': 64 << 20,          # bytes of body.glb
    'triangles': 30000,        # of the body, wheels not counted
    'wheels': 5000000,         # triangles of the wheels in the file; they are counted and not read, so detailed ones cost nothing
    'nodes': 20000,            # nodes and pieces looked at, and nodes waiting
    'list': 4 << 20,           # bytes of the file's own list of its parts (the JSON)
    'wheel points': 500000,    # of them, read to see where the wheels stand
    'points': 300000,          # of one piece; several may share one list of points
    'all points': 2000000,     # read in all
    'painted': 64,             # materials with a picture
    'two sided': 40000,        # up to here sheets that show both sides get a second side
    'pictures': 12,            # different pictures used by the body
    'picture': 4096,           # width and height of a picture in the file
    'texture': 1024,           # width and height of a picture in the game
    'race': (3502720, 785856),  # bytes of the finished file for a race: in main memory, in graphics memory. The game's largest race file
                               # has these, and both have to be kept: room left in one is no room in the other
    'hq': 9400000,             # ... for the garage and the dealership (up to 9.6 million)
}
KINDS = ('paint', 'glass', 'headlight', 'taillight', 'brakelight', 'mirror', 'smooth', 'matt')


def words(name):
    """FrontLeft_Wheel.001 -> ['front', 'left', 'wheel', '001']"""
    out, word, last = [], '', ''
    for c in name:
        if not (c.isascii() and c.isalnum()) or (c.isupper() and last.islower()) or (c.isdigit() != last.isdigit() and last.isalnum()):
            if word:
                out.append(word.lower())
            word = ''
        if c.isascii() and c.isalnum():
            word += c
        last = c
    if word:
        out.append(word.lower())
    return out


def is_wheel(name):
    w = words(name)
    if any(x in w for x in ('arch', 'arches', 'well', 'wells', 'steering', 'steer', 'house', 'housing', 'spare')):
        return False
    return any(x in ('wheel', 'wheels', 'tyre', 'tyres', 'tire', 'tires', 'rim', 'rims') for x in w)


def kind_of(name, see_through, metal, rough):
    s = ''.join(words(name))
    if 'glass' in s or 'window' in s or 'windscreen' in s or 'windshield' in s:
        return 'glass'
    if 'paint' in s:
        return 'paint'
    if 'headlight' in s or 'headlamp' in s:
        return 'headlight'
    if 'brakelight' in s or 'brakelamp' in s or 'stoplight' in s:
        return 'brakelight'
    if 'taillight' in s or 'taillamp' in s or 'rearlight' in s:
        return 'taillight'
    if see_through:
        return 'glass'
    if 'chrome' in s or metal >= 0.5:
        return 'mirror'
    return 'smooth' if rough < 0.5 else 'matt'


def number(v, least, most, default):
    """A number of the file, or the default when it is none."""
    if isinstance(v, bool) or not isinstance(v, (int, float)) or v != v:
        return default
    return min(max(float(v), least), most)


class Glb:
    SIZE = {5120: (1, 'b', 127.0), 5121: (1, 'B', 255.0), 5122: (2, 'h', 32767.0), 5123: (2, 'H', 65535.0), 5125: (4, 'I', 0), 5126: (4, 'f', 0)}
    PARTS = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}

    def __init__(self, data):
        if len(data) > LIMITS['file']:
            raise Bad('body.glb is %d MB. The most is %d MB.' % (len(data) >> 20, LIMITS['file'] >> 20))
        if len(data) < 20 or data[:4] != b'glTF' or struct.unpack_from('<I', data, 4)[0] != 2:
            raise Bad('body.glb is not a glTF 2.0 file (.glb).')
        at, js, self.bin = 12, None, b''
        end = min(len(data), struct.unpack_from('<I', data, 8)[0])
        while at + 8 <= end:
            size, what = struct.unpack_from('<I4s', data, at)
            if at + 8 + size > end:
                raise Bad('body.glb is not complete.')
            if what == b'JSON' and js is None:
                if size > LIMITS['list']:
                    raise Bad('body.glb has too many separate parts. Join them, or use a simpler model.')
                js = data[at + 8:at + 8 + size]
            elif what == b'BIN\0' and not self.bin:
                self.bin = data[at + 8:at + 8 + size]
            at += 8 + size
        try:
            self.j = json.loads(js.decode('utf-8'))
            if not isinstance(self.j, dict):
                raise ValueError
        except (ValueError, AttributeError, RecursionError):
            raise Bad('body.glb is damaged.')
        for x in self.items('extensionsRequired', str):
            if 'draco' in x or 'meshopt' in x:
                raise Bad('body.glb is saved compressed. Save it again without compression.')
            if 'basisu' in x or 'webp' in x or 'avif' in x:
                raise Bad('The pictures in body.glb have a format that can\'t be read. Save it again with PNG or JPEG pictures.')
        for x in self.items('buffers', dict):
            if 'uri' in x:
                raise Bad('body.glb keeps a part of itself in other files. Save it as one .glb file.')

    def items(self, name, kind, of=None):
        v = (self.j if of is None else of).get(name)
        return [x for x in v if isinstance(x, kind)] if isinstance(v, list) else []

    def item(self, name, i):
        v = self.j.get(name)
        if isinstance(i, bool) or not isinstance(i, int) or not isinstance(v, list) or not 0 <= i < len(v) or not isinstance(v[i], dict):
            raise ValueError(name)
        return v[i]

    def view(self, i):
        v = self.item('bufferViews', i)
        at, size, step = v.get('byteOffset', 0), v.get('byteLength'), v.get('byteStride', 0)
        if v.get('buffer', 0) != 0 or min(at, size, step) < 0 or at + size > len(self.bin):
            raise ValueError('bufferViews')
        return at, size, step

    def count(self, i):
        """How many entries an accessor says it has; nothing is read."""
        n = self.item('accessors', i).get('count')
        if isinstance(n, bool) or not isinstance(n, int) or n < 0:
            raise ValueError('accessors')
        return n

    def read(self, i, parts):
        """An accessor as a flat list of numbers and how many entries it has."""
        a = self.item('accessors', i)
        n, kind = a.get('count'), a.get('componentType')
        if 'sparse' in a or 'bufferView' not in a:
            raise Bad('body.glb holds points in a form that can\'t be read (sparse). Save it again without shape keys.')
        if self.PARTS.get(a.get('type')) != parts or kind not in self.SIZE or not isinstance(n, int) or n < 0:
            raise ValueError('accessors')
        size, code, full = self.SIZE[kind]
        at, room, step = self.view(a['bufferView'])
        first, step = a.get('byteOffset', 0), step or size * parts
        if first < 0 or (n and first + step * (n - 1) + size * parts > room):
            raise ValueError('accessors')
        if n > 4000000:
            raise Bad('body.glb has too many points.')
        at += first
        if step == size * parts:
            out = struct.unpack_from('<%d%s' % (n * parts, code), self.bin, at)
        else:
            one = struct.Struct('<%d%s' % (parts, code))
            out = [x for k in range(n) for x in one.unpack_from(self.bin, at + step * k)]
        if a.get('normalized') and full:
            out = [max(x / full, -1.0) for x in out]
        return out, n


def wheel_boxes(g, i, at, left):
    """Where a piece with wheels is, in the game's axes: [(lowest corner, highest corner)], one for each wheel in it. Nothing: it can't be told.
    left: how many points may still be read for this, in all."""
    a = g.item('accessors', i)
    lo, hi = a.get('min'), a.get('max')
    if not (isinstance(lo, list) and isinstance(hi, list) and len(lo) == len(hi) == 3 and all(isinstance(v, (int, float)) and abs(v) < 1e4 for v in lo + hi)):
        return []
    m, n, o, _, d, e, f, _, h, q, j, _, tx, ty, tz, _ = at
    turn = lambda x, y, z: (-(m * x + d * y + h * z + tx), n * x + e * y + q * z + ty, -(o * x + f * y + j * z + tz))
    b = box_of([turn(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])])
    straight = sum(abs(v) > 1e-4 for v in (m, n, o, d, e, f, h, q, j)) <= 3      # else the box of the turned box is bigger than what is in it
    if straight and b[1][0] - b[0][0] < 0.8 and b[1][2] - b[0][2] < 1.4:
        return [b]
    if g.count(i) > left[0]:
        return []
    left[0] -= g.count(i)
    v, _ = g.read(i, 3)
    P = [turn(x, y, z) for x, y, z in zip(v[0::3], v[1::3], v[2::3])]
    if not P:
        return []
    b = box_of(P)
    across, along = b[1][0] - b[0][0] >= 0.8, b[1][2] - b[0][2] >= 1.4
    x0, z0, corners = (b[0][0] + b[1][0]) / 2, (b[0][2] + b[1][2]) / 2, {}
    for p in P:                                      # several wheels in one piece: by the corner of the car they are in
        corners.setdefault((across and p[0] < x0, along and p[2] < z0), []).append(p)
    return [box_of(c) for c in corners.values()]


def box_of(P):
    return tuple(min(p[k] for p in P) for k in range(3)), tuple(max(p[k] for p in P) for k in range(3))


def stand_of(boxes):
    """How a model stands on its own four wheels, from the boxes of all their pieces: the distance between the axles, the front and the rear track, and the
    place on the ground in the middle between them. None: these are no four wheels of a car, and then they count for nothing."""
    if not boxes:
        return None
    lo, hi = box_of([p for b in boxes for p in b])
    x0, z0, at = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2, {}
    for b in boxes:
        k = b[0][0] + b[1][0] > 2 * x0, b[0][2] + b[1][2] > 2 * z0
        at[k] = box_of(b + at.get(k, b))
    if len(at) != 4:
        return None
    mid = {k: [(a + b) / 2 for a, b in zip(*v)] for k, v in at.items()}
    size = {k: [b - a for a, b in zip(*v)] for k, v in at.items()}
    axles = []
    for rear in (False, True):
        l, r = (False, rear), (True, rear)
        if max(abs(size[l][k] - size[r][k]) for k in range(3)) > 0.06 or max(abs(mid[l][k] - mid[r][k]) for k in (1, 2)) > 0.05:
            return None
        if any(not 0.35 <= size[k][1] <= 1.3 or abs(size[k][1] - size[k][2]) > 0.12 * size[k][1] or not 0.08 <= size[k][0] <= 0.6 for k in (l, r)):
            return None
        axles.append((mid[r][0] - mid[l][0], (mid[l][2] + mid[r][2]) / 2, min(at[l][0][1], at[r][0][1])))
    (front, zf, yf), (rear, zr, yr) = axles
    if not 1.0 <= zr - zf <= 5.0 or not 0.7 <= front <= 2.4 or not 0.7 <= rear <= 2.4 or abs(yf - yr) > 0.05:
        return None
    return {'place': (zr - zf, front, rear), 'middle': (x0, min(yf, yr), (zf + zr) / 2)}


def times(a, b):
    """Two 4 x 4 matrices, a's rows by b's columns, both kept by columns as in the file."""
    return [sum(a[k * 4 + r] * b[c * 4 + k] for k in range(4)) for c in range(4) for r in range(4)]


def place_of(node):
    m = node.get('matrix')
    if isinstance(m, list) and len(m) == 16:
        return [float(x) for x in m]
    t, q, s = node.get('translation', [0, 0, 0]), node.get('rotation', [0, 0, 0, 1]), node.get('scale', [1, 1, 1])
    (x, y, z, w), (sx, sy, sz) = [float(v) for v in q], [float(v) for v in s]
    return [(1 - 2 * (y * y + z * z)) * sx, 2 * (x * y + z * w) * sx, 2 * (x * z - y * w) * sx, 0.0,
            2 * (x * y - z * w) * sy, (1 - 2 * (x * x + z * z)) * sy, 2 * (y * z + x * w) * sy, 0.0,
            2 * (x * z + y * w) * sz, 2 * (y * z - x * w) * sz, (1 - 2 * (x * x + y * y)) * sz, 0.0,
            float(t[0]), float(t[1]), float(t[2]), 1.0]


class Material:
    def __init__(self, name='', kind='matt'):
        self.name, self.kind, self.colour, self.rough = name, kind, (1.0, 1.0, 1.0, 1.0), 1.0
        self.picture, self.texcoord, self.shift, self.two_sided = None, 0, None, False
        self.points, self.triangles = [], 0      # nine numbers of the three corners each: position, normal, texture place

    def shown(self):
        return self.name or 'without a name'


def read_body(data):
    """The triangles of a body, by material, in the game's axes (front = -z), the pictures (bytes of the PNG or JPEG files), the number of triangles, that
    of the wheels, and how it stands on those (stand_of). A body with its wheels is moved: they stand on the ground, the middle between them at zero."""
    try:
        return _read_body(Glb(data))
    except (ValueError, TypeError, KeyError, IndexError, struct.error, OverflowError, AttributeError, ZeroDivisionError):
        raise Bad('body.glb is damaged.')


def _read_body(g):
    mats = []
    for i, m in enumerate(g.items('materials', dict)):
        p = m.get('pbrMetallicRoughness')
        p = p if isinstance(p, dict) else {}
        name = m.get('name') if isinstance(m.get('name'), str) else ''
        c = p.get('baseColorFactor')
        c = tuple(number(x, 0, 1, 1.0) for x in c) if isinstance(c, list) and len(c) == 4 else (1.0,) * 4
        rough, metal = number(p.get('roughnessFactor'), 0, 1, 1.0), number(p.get('metallicFactor'), 0, 1, 1.0)
        if 'metallicRoughnessTexture' in p:          # its picture is not used, and the numbers beside it say nothing then
            rough, metal = 0.6, 0.0
        q = Material(name, kind_of(name, m.get('alphaMode') == 'BLEND', metal, rough))
        q.colour, q.rough, q.two_sided = c, rough, m.get('doubleSided') is True
        t = p.get('baseColorTexture')
        if isinstance(t, dict):
            x = t.get('extensions', {}).get('KHR_texture_transform', {})
            q.picture = g.item('textures', t.get('index')).get('source')
            q.texcoord = x.get('texCoord', t.get('texCoord', 0))
            if x:
                q.shift = (x.get('offset', [0, 0]), x.get('scale', [1, 1]), float(x.get('rotation', 0)))
        mats.append(q)
    plain = Material()
    # First only the file's own numbers: what is too much is refused before any of it is read. Every node and every piece counts as a step, so
    # that a small file which names the same things over and over ends here too.
    crowd = 'body.glb has too many separate parts. Join them, or use a simpler model.'
    named = lambda x: x['name'][:200] if isinstance(x.get('name'), str) else ''
    wheel_of = [is_wheel(m.name[:200]) for m in mats]
    wheels = lists = strips = points = 0
    boxes, left = [], [LIMITS['wheel points']]
    scenes = g.items('scenes', dict)
    s = g.j.get('scene', 0)
    roots = scenes[s].get('nodes', []) if isinstance(s, int) and 0 <= s < len(scenes) else range(len(g.items('nodes', dict)))
    if len(roots) > LIMITS['nodes']:
        raise Bad(crowd)
    one = [1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0, 0, 0, 0, 0, 1.0]
    todo, steps, pieces = [(i, one, False, ()) for i in reversed(roots)], 0, []
    while todo:
        i, above, skip, over = todo.pop()
        steps += 1
        node = g.item('nodes', i)
        if i in over or len(over) > 60:
            raise ValueError('nodes')                    # a node inside itself
        at = times(above, place_of(node))
        skip = skip or is_wheel(named(node))
        below = node.get('children', [])
        if len(todo) + len(below) > LIMITS['nodes'] or steps > LIMITS['nodes']:
            raise Bad(crowd)
        todo.extend((k, at, skip, over + (i,)) for k in reversed(below))
        if 'mesh' not in node:
            continue
        mesh = g.item('meshes', node['mesh'])
        skip = skip or is_wheel(named(mesh))
        steps += len(mesh.get('primitives', []))
        if steps > LIMITS['nodes']:
            raise Bad(crowd)
        for p in g.items('primitives', dict, mesh):
            mode = p.get('mode', 4)
            if mode not in (4, 5, 6):
                continue
            if 'KHR_draco_mesh_compression' in p.get('extensions', {}):
                raise Bad('body.glb is saved compressed. Save it again without compression.')
            k = p.get('material')
            k = k if isinstance(k, int) and 0 <= k < len(mats) else None
            att = p.get('attributes', {})
            n = g.count(att['POSITION'])
            many = g.count(p['indices']) if 'indices' in p else n
            many = many // 3 if mode == 4 else max(many - 2, 0)
            if skip or k is not None and wheel_of[k]:
                wheels += many
                if many and boxes is not None and wheels <= LIMITS['wheels']:
                    some = wheel_boxes(g, att['POSITION'], at, left)
                    boxes.extend(some)
                    if not some or len(boxes) > 4000:
                        boxes = None
                continue
            if any(g.count(att[x]) != n for x in ('NORMAL',) + tuple(x for x in att if x.startswith('TEXCOORD_')) if x in att):
                raise ValueError('accessors')
            if mode == 4:
                lists += many
            else:
                strips += many
            points += n
            if n > LIMITS['points']:
                points = LIMITS['all points'] + 1
            pieces.append((p, mode, at, plain if k is None else mats[k]))
    # strips have triangles without an area at their seams, which don't count; how many shows only when they are read
    if lists > LIMITS['triangles'] or lists + strips > LIMITS['triangles'] * 4:
        raise Bad('The model has %s triangles. The most is %s, wheels not counted.' % (format(lists + strips, ','), format(LIMITS['triangles'], ',')))
    if wheels > LIMITS['wheels']:
        raise Bad('The wheels have %s triangles. The most is %s. They are not used: leave them out of body.glb.' % (format(wheels, ','), format(LIMITS['wheels'], ',')))
    if points > LIMITS['all points']:
        raise Bad('body.glb has too many points.')
    total = 0
    for p, mode, at, mat in pieces:
        tri = triangles_of(g, p, mode, at, mat)
        total += len(tri)
        if total > LIMITS['triangles']:
            raise Bad('The model has more than %s triangles, wheels not counted. That is the most.' % format(LIMITS['triangles'], ','))
        mat.points.extend(tri)
    if not total:
        raise Bad('There is no body in body.glb%s.' % (', only wheels' if wheels else ''))
    used = [m for m in mats + [plain] if m.points]
    stand = stand_of(boxes)
    if stand and any(abs(v) > 0.001 for v in stand['middle']):
        x, y, z = stand['middle']
        for m in used:
            m.points = [tuple(((p[0] - x, p[1] - y, p[2] - z), n, t) for p, n, t in tri) for tri in m.points]
    if total + sum(len(m.points) for m in used if m.two_sided and m.kind != 'glass') <= LIMITS['two sided']:
        for m in used:
            if m.two_sided and m.kind != 'glass':
                m.points += [tuple((x, tuple(-v for v in n), t) for x, n, t in (c, b, a)) for a, b, c in m.points]
    if sum(m.picture is not None for m in used) > LIMITS['painted']:
        raise Bad('The body uses more than %d materials with a picture. Let some of them share one.' % LIMITS['painted'])
    pictures = {}
    for m in used:
        if m.picture is not None and m.picture not in pictures:
            if len(pictures) == LIMITS['pictures']:
                raise Bad('The body uses more than %d pictures. Put some of them together into one.' % LIMITS['pictures'])
            im = g.item('images', m.picture)
            if 'bufferView' not in im:
                raise Bad('body.glb keeps its pictures in other files. Save it as one .glb file.')
            at, size, _ = g.view(im['bufferView'])
            pictures[m.picture] = g.bin[at:at + size]
    return used, pictures, total, wheels, stand


def triangles_of(g, p, mode, at, mat):
    att = p.get('attributes', {})
    xyz, n = g.read(att['POSITION'], 3)
    a, b, c, _, d, e, f, _, h, i, j, _, tx, ty, tz, _ = at
    # to the world of the model, then to the game's axes: half a turn round the upright axis
    pos = [(-(a * x + d * y + h * z + tx), b * x + e * y + i * z + ty, -(c * x + f * y + j * z + tz))
           for x, y, z in zip(xyz[0::3], xyz[1::3], xyz[2::3])]
    if any(not -1e4 < v < 1e4 for q in pos for v in q):
        raise ValueError('positions')
    flip = a * (e * j - i * f) - d * (b * j - i * c) + h * (b * f - e * c) < 0
    nor = None
    if 'NORMAL' in att:
        v, k = g.read(att['NORMAL'], 3)
        if k != n:
            raise ValueError('normals')
        # normals turn with the matrix of the cofactors, which is right for uneven scales too
        k = ((e * j - i * f), (h * f - d * j), (d * i - h * e), (i * c - b * j), (a * j - h * c), (h * b - a * i),
             (b * f - e * c), (d * c - a * f), (a * e - d * b))
        s = -1.0 if flip else 1.0
        nor = [unit((-s * (k[0] * x + k[3] * y + k[6] * z), s * (k[1] * x + k[4] * y + k[7] * z), -s * (k[2] * x + k[5] * y + k[8] * z)))
               for x, y, z in zip(v[0::3], v[1::3], v[2::3])]
    tex = None
    name = 'TEXCOORD_%d' % mat.texcoord if isinstance(mat.texcoord, int) else ''
    if mat.picture is not None and name in att:
        v, k = g.read(att[name], 2)
        if k != n:
            raise ValueError('texture places')
        tex = list(zip(v[0::2], v[1::2]))
        if mat.shift:
            import math
            (ox, oy), (sx, sy), r = mat.shift
            co, si = math.cos(r), math.sin(r)
            tex = [(co * sx * u + si * sy * w + ox, -si * sx * u + co * sy * w + oy) for u, w in tex]
        if any(not -1e5 < x < 1e5 for q in tex for x in q):
            raise ValueError('texture places')
    if 'indices' in p:
        idx, k = g.read(p['indices'], 1)
        if k and not (isinstance(idx[0], int) and max(idx) < n):
            raise ValueError('indices')
    else:
        idx, k = range(n), n
    if mode == 4:
        three = list(zip(idx[0::3], idx[1::3], idx[2::3]))
    elif mode == 5:
        three = [(idx[q], idx[q + 1], idx[q + 2]) if q % 2 == 0 else (idx[q + 1], idx[q], idx[q + 2]) for q in range(k - 2)]
    else:
        three = [(idx[0], idx[q + 1], idx[q + 2]) for q in range(k - 2)]
    out, nowhere = [], (0.0, 0.0)
    for x, y, z in three:
        if flip:
            y, z = z, y
        A, B, C = pos[x], pos[y], pos[z]
        ux, uy, uz, vx, vy, vz = B[0] - A[0], B[1] - A[1], B[2] - A[2], C[0] - A[0], C[1] - A[1], C[2] - A[2]
        face = (uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx)
        if face[0] ** 2 + face[1] ** 2 + face[2] ** 2 < 1e-16:       # no area
            continue
        face = unit(face)
        N = [nor[q] or face for q in (x, y, z)] if nor else (face,) * 3
        T = [tex[q] for q in (x, y, z)] if tex else (nowhere,) * 3
        out.append(((A, N[0], T[0]), (B, N[1], T[1]), (C, N[2], T[2])))
    return out


def unit(v):
    s = (v[0] * v[0] + v[1] * v[1] + v[2] * v[2]) ** 0.5
    return (v[0] / s, v[1] / s, v[2] / s) if s > 1e-12 else None


def check_size(mats):
    """Is it as big as a car, does it stand where a car stands? The model's own axes in the words: front +Z, ground y = 0."""
    P = [q[0] for m in mats for t in m.points for q in t]
    lo, hi = [min(p[i] for p in P) for i in range(3)], [max(p[i] for p in P) for i in range(3)]
    wide, high, long = (hi[i] - lo[i] for i in range(3))
    if not 1.5 <= max(wide, long) <= 9:
        raise Bad('The model is %.4g m long. A car is 1.5 to 9 m: save the model in metres.' % max(wide, long))
    if wide > long:
        raise Bad('The model lies across. The front has to look along +Z.')
    ends = {k: [q[0][2] for m in mats if m.kind == k for t in m.points for q in t] for k in LAMPS}
    ahead, behind = ends['headlight'], ends['taillight'] + ends['brakelight']
    if ahead and sum(ahead) > 0 and (not behind or sum(behind) < 0):          # the game's own axis: the front is at -z
        raise Bad('The model stands the wrong way round. The front has to look along +Z.')
    if not 0.5 <= wide <= 3.5 or not 0.3 <= high <= 4:
        raise Bad('The model is %.2f m wide and %.2f m high. That is not the size of a car.' % (wide, high))
    if not -0.05 <= lo[1] <= 0.6:
        raise Bad('The lowest point of the body is at a height of %.2f m. The ground has to be at y = 0.' % lo[1])
    if abs(hi[0] + lo[0]) > 0.3:
        raise Bad('The body is %.2f m beside the middle. The middle of the car has to be at x = 0.' % abs((hi[0] + lo[0]) / 2))
    if abs(hi[2] + lo[2]) / 2 > 1.0:
        raise Bad('The body is %.2f m away from the zero point. The middle between the axles has to be at z = 0.' % abs((hi[2] + lo[2]) / 2))
    return lo, hi


# ---------------------------------------------------------------------------------------------------------------------------
# Pictures: read (Windows' own GDI+, or Pillow, or the PNG reader below), brought to a size the game can use, packed as DXT1 / DXT5.
# A picture here is (width, height, bytes B G R A).

class Picture:
    def __init__(self, data, name):
        self.name = name
        try:
            self.size, is_png = self._size(data), data[:4] == b'\x89PNG'
        except (struct.error, IndexError):
            self.size = None
        if self.size is None:
            raise Bad('The picture %s is neither PNG nor JPEG, or it is damaged.' % name)
        w, h = self.size
        if not (0 < w <= LIMITS['picture'] and 0 < h <= LIMITS['picture']):
            raise Bad('The picture %s is %d x %d. The most is %d x %d.' % (name, w, h, LIMITS['picture'], LIMITS['picture']))
        self.data = self._plain_png(data) if is_png else data
        self.is_png = is_png

    @staticmethod
    def _size(d):
        if d[:8] == b'\x89PNG\r\n\x1a\n':
            return struct.unpack_from('>II', d, 16)
        if d[:2] == b'\xff\xd8':
            at = 2
            while at + 9 < len(d):
                if d[at] != 0xFF:
                    return None
                k = d[at + 1]
                if k in (0xFF, 0x01) or 0xD0 <= k <= 0xD8:
                    at += 1 if k == 0xFF else 2
                    continue
                if 0xC0 <= k <= 0xCF and k not in (0xC4, 0xC8, 0xCC):
                    h, w = struct.unpack_from('>HH', d, at + 5)
                    return w, h
                at += 2 + struct.unpack_from('>H', d, at + 2)[0]
        return None

    @staticmethod
    def _plain_png(d):
        """Only the parts that make the picture: colour notes would change the colours, and only in some readers."""
        out, at = [d[:8]], 8
        while at + 12 <= len(d):
            n = struct.unpack_from('>I', d, at)[0]
            if at + 12 + n > len(d):
                break
            if d[at + 4:at + 8] in (b'IHDR', b'PLTE', b'tRNS', b'IDAT', b'IEND'):
                out.append(d[at:at + 12 + n])
            at += 12 + n
        return b''.join(out)

    def levels(self, w, h):
        """The picture w x h large and each half of it down to 1 x 1, the largest first."""
        sizes = [(w, h)]
        while sizes[-1] != (1, 1):
            sizes.append((max(sizes[-1][0] // 2, 1), max(sizes[-1][1] // 2, 1)))
        for way in (self._gdi, self._pillow, self._own):
            got = way(sizes)
            if got:
                return got
        raise Bad('The picture %s can\'t be read%s.' % (self.name, '' if self.is_png else ' here. Save the model with PNG pictures'))

    def _gdi(self, sizes):
        if os.name != 'nt':
            return None
        import ctypes as C
        from ctypes import byref, c_void_p, c_int, c_uint, c_float
        try:
            gdi, shl = C.WinDLL('gdiplus'), C.WinDLL('shlwapi')
        except OSError:
            return None

        class Start(C.Structure):
            _fields_ = [('v', c_uint), ('a', c_void_p), ('b', c_int), ('c', c_int)]

        class Bits(C.Structure):
            _fields_ = [('w', c_uint), ('h', c_uint), ('step', c_int), ('fmt', c_int), ('at', c_void_p), ('x', c_void_p)]
        token, stream, image, attr = C.c_size_t(), c_void_p(), c_void_p(), c_void_p()
        if gdi.GdiplusStartup(byref(token), byref(Start(1, None, 0, 0)), None):
            return None
        W, H = self.size
        BGRA, BGRX = 0x26200A, 0x22009

        def draw(px, w, h):
            """The pixels of the file's size drawn w x h large; what see-through means there is not asked."""
            src, bmp, gfx, room = c_void_p(), c_void_p(), c_void_p(), C.create_string_buffer(w * h * 4)
            bad = gdi.GdipCreateBitmapFromScan0(W, H, W * 4, BGRX, px, byref(src))
            bad = bad or gdi.GdipCreateBitmapFromScan0(w, h, w * 4, BGRX, room, byref(bmp))
            bad = bad or gdi.GdipGetImageGraphicsContext(bmp, byref(gfx))
            if not bad:
                gdi.GdipSetInterpolationMode(gfx, 7)
                gdi.GdipSetPixelOffsetMode(gfx, 4)
                bad = gdi.GdipDrawImageRectRectI(gfx, src, 0, 0, w, h, 0, 0, W, H, 2, attr, None, None)
                gdi.GdipFlush(gfx, 1)
            if gfx:
                gdi.GdipDeleteGraphics(gfx)
            for x in (bmp, src):
                if x:
                    gdi.GdipDisposeImage(x)
            return None if bad else room.raw[:w * h * 4]
        try:
            shl.SHCreateMemStream.restype = c_void_p
            stream = c_void_p(shl.SHCreateMemStream(self.data, len(self.data)))
            if not stream or gdi.GdipCreateBitmapFromStream(stream, byref(image)):
                return None
            lock, area = Bits(), (c_int * 4)(0, 0, W, H)
            if gdi.GdipBitmapLockBits(image, area, 1, BGRA, byref(lock)):
                return None
            px = b''.join(C.string_at(lock.at + y * lock.step, W * 4) for y in range(H))
            gdi.GdipBitmapUnlockBits(image, byref(lock))
            clear = px[3::4]
            solid = clear.count(255) == len(clear)
            if not solid:
                veil = bytearray(len(px))
                veil[0::4] = veil[1::4] = veil[2::4] = clear
                veil = bytes(veil)
            gdi.GdipCreateImageAttributes(byref(attr))
            gdi.GdipSetImageAttributesWrapMode(attr, 3, 0, 0)       # the edge mirrors: no border blended in
            out = []
            for w, h in sizes:
                q = bytearray(px if (w, h) == self.size else draw(px, w, h) or b'')
                v = None if solid else veil if (w, h) == self.size else draw(veil, w, h)
                if len(q) != w * h * 4 or (not solid and not v):
                    return None
                q[3::4] = b'\xff' * (w * h) if solid else v[0::4]
                out.append((w, h, bytes(q)))
            return out
        finally:
            if attr:
                gdi.GdipDisposeImageAttributes(attr)
            if image:
                gdi.GdipDisposeImage(image)
            if stream:
                C.WINFUNCTYPE(C.c_ulong)(2, 'Release')(stream)
            gdi.GdiplusShutdown(token)

    def _pillow(self, sizes):
        try:
            from PIL import Image
            import io
            im = Image.open(io.BytesIO(self.data)).convert('RGBA')
            r, g, b, a = im.split()              # one by one: what see-through means there is not asked
            fine = [[x.resize(s, Image.BOX if s[0] * s[1] < im.width * im.height else Image.BICUBIC) for x in (b, g, r, a)] for s in sizes]
            return [(w, h, Image.merge('RGBA', x).tobytes()) for (w, h), x in zip(sizes, fine)]
        except Exception:
            return None

    def _own(self, sizes):
        if not self.is_png:
            return None
        try:
            w, h, px = read_png(self.data)
        except (struct.error, IndexError, zlib.error, ValueError):
            return None
        W, H = sizes[0]
        cols = [(2 * x + 1) * w // (2 * W) * 4 for x in range(W)]
        rows = []
        for y in range(H):
            r = (2 * y + 1) * h // (2 * H) * w * 4
            rows.append(px[r:r + w * 4] if W == w else b''.join([px[r + c:r + c + 4] for c in cols]))
        out = [(W, H, b''.join(rows))]
        for _ in sizes[1:]:
            out.append(half(*out[-1]))
        return out


def half(w, h, px):
    W, H, out = max(w // 2, 1), max(h // 2, 1), bytearray(max(w // 2, 1) * max(h // 2, 1) * 4)
    for y in range(H):
        a = px[y * 2 * w * 4:(y * 2 + 1) * w * 4] if h > 1 else px
        b = px[(y * 2 + 1) * w * 4:(y * 2 + 2) * w * 4] if h > 1 else px
        for c in range(4):
            if w > 1:
                row = bytes([(p + q + r + s + 2) >> 2 for p, q, r, s in zip(a[c::8], a[c + 4::8], b[c::8], b[c + 4::8])])
            else:
                row = bytes([(p + q + 1) >> 1 for p, q in zip(a[c::4], b[c::4])])
            out[y * W * 4 + c:(y + 1) * W * 4:4] = row
    return W, H, bytes(out)


def read_png(d):
    w, h, depth, kind, _, _, lace = struct.unpack_from('>IIBBBBB', d, 16)
    many = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}[kind]
    if lace or depth not in ((8, 16) if kind != 3 and kind else (1, 2, 4, 8, 16)):
        raise ValueError('png')
    at, body, plte, trns = 8, [], b'', b''
    while at + 12 <= len(d):
        n, what = struct.unpack_from('>I4s', d, at)
        part = d[at + 8:at + 8 + n]
        if what == b'IDAT':
            body.append(part)
        elif what == b'PLTE':
            plte = part
        elif what == b'tRNS':
            trns = part
        at += 12 + n
    line, bpp = (w * depth * many + 7) // 8, max(depth * many // 8, 1)
    z = zlib.decompressobj()
    raw = z.decompress(b''.join(body), (line + 1) * h)
    if len(raw) < (line + 1) * h:
        raise ValueError('png')
    out, last = [], bytearray(line)
    for y in range(h):
        f = raw[y * (line + 1)]
        row = bytearray(raw[y * (line + 1) + 1:(y + 1) * (line + 1)])
        if f == 1:
            for i in range(bpp, line):
                row[i] = (row[i] + row[i - bpp]) & 255
        elif f == 2:
            row = bytearray([(a + b) & 255 for a, b in zip(row, last)])
        elif f == 3:
            for i in range(line):
                row[i] = (row[i] + ((row[i - bpp] if i >= bpp else 0) + last[i]) // 2) & 255
        elif f == 4:
            for i in range(line):
                a, b, c = (row[i - bpp], last[i], last[i - bpp]) if i >= bpp else (0, last[i], 0)
                p = a + b - c
                x, y2, q = abs(p - a), abs(p - b), abs(p - c)
                row[i] = (row[i] + (a if x <= y2 and x <= q else b if y2 <= q else c)) & 255
        elif f:
            raise ValueError('png')
        last = row
        if depth == 16:
            row = row[0::2]
        elif depth < 8:
            top = (1 << depth) - 1
            row = bytes([row[x * depth // 8] >> (8 - depth - x * depth % 8) & top for x in range(w)])
            if kind == 0:
                row = bytes([v * 255 // top for v in row])
        px = bytearray(b'\xff' * (w * 4))
        if kind in (0, 4):
            px[0::4] = px[1::4] = px[2::4] = row[0::many]
        elif kind == 3:
            pal = [plte[i * 3 + c] if i * 3 + c < len(plte) else 0 for c in range(3) for i in range(256)]
            row = bytes(row[:w])
            px[2::4], px[1::4], px[0::4] = (row.translate(bytes(pal[c * 256:c * 256 + 256])) for c in range(3))
            if trns:
                px[3::4] = row.translate((trns + b'\xff' * 256)[:256])
        else:
            px[2::4], px[1::4], px[0::4] = (row[c::many] for c in range(3))
        if kind in (4, 6):
            px[3::4] = row[many - 1::many]
        out.append(bytes(px))
    return w, h, b''.join(out)


def dxt(w, h, px, alpha=None):
    """DXT1, or DXT5 with one strength for the whole picture (alpha 0-255) or the picture's own (alpha = -1)."""
    from operator import mul
    if w < 4 or h < 4:                # the smallest levels: the picture repeated up to one block
        W, H = max(w, 4), max(h, 4)
        px = b''.join(px[(y % h * w + x % w) * 4:(y % h * w + x % w) * 4 + 4] for y in range(H) for x in range(W))
        w, h = W, H
    out, pack, step = [], struct.Struct('<HHI').pack, w * 4
    head = b'' if alpha is None or alpha < 0 else bytes((alpha, alpha, 0, 0, 0, 0, 0, 0))
    for y in range(0, h, 4):
        r0, r1, r2, r3 = (px[(y + k) * step:(y + k + 1) * step] for k in range(4))
        for x in range(0, step, 16):
            q = r0[x:x + 16] + r1[x:x + 16] + r2[x:x + 16] + r3[x:x + 16]
            if alpha == -1:
                head = alpha_block(q[3::4])
            if head:
                out.append(head)
            if q == q[:4] * 16:
                v = (q[2] * 31 + 127) // 255 << 11 | (q[1] * 63 + 127) // 255 << 5 | (q[0] * 31 + 127) // 255
                out.append(pack(v, v, 0))
                continue
            b, g, r = q[0::4], q[1::4], q[2::4]
            b0, b1, g0, g1, r0_, r1_ = min(b), max(b), min(g), max(g), min(r), max(r)
            sg = sum(g)
            if r1_ > r0_ and g1 > g0 and 16 * sum(map(mul, r, g)) < sum(r) * sg:
                r0_, r1_ = r1_, r0_
            if b1 > b0 and g1 > g0 and 16 * sum(map(mul, b, g)) < sum(b) * sg:
                b0, b1 = b1, b0
            elif g1 == g0 and b1 > b0 and r1_ > r0_ and 16 * sum(map(mul, b, r)) < sum(b) * sum(r):
                b0, b1 = b1, b0
            # the ends a little inside, where most of the block lies
            i = (r1_ - r0_) // 16, (g1 - g0) // 16, (b1 - b0) // 16
            hi = ((r1_ - i[0]) * 31 + 127) // 255 << 11 | ((g1 - i[1]) * 63 + 127) // 255 << 5 | ((b1 - i[2]) * 31 + 127) // 255
            lo = ((r0_ + i[0]) * 31 + 127) // 255 << 11 | ((g0 + i[1]) * 63 + 127) // 255 << 5 | ((b0 + i[2]) * 31 + 127) // 255
            if hi == lo:
                out.append(pack(hi, lo, 0))
                continue
            dr, dg, db = r1_ - r0_, g1 - g0, b1 - b0
            base = r0_ * dr + g0 * dg + b0 * db
            full = dr * dr + dg * dg + db * db
            t1, t2, t3 = base + full / 6, base + full / 2, base + full * 5 / 6
            bits = 0
            if hi > lo:
                for v in [0 if t >= t3 else 2 if t >= t2 else 3 if t >= t1 else 1
                          for t in [rr * dr + gg * dg + bb * db for rr, gg, bb in zip(r, g, b)]][::-1]:
                    bits = bits << 2 | v
                out.append(pack(hi, lo, bits))
            else:
                for v in [1 if t >= t3 else 3 if t >= t2 else 2 if t >= t1 else 0
                          for t in [rr * dr + gg * dg + bb * db for rr, gg, bb in zip(r, g, b)]][::-1]:
                    bits = bits << 2 | v
                out.append(pack(lo, hi, bits))
    return b''.join(out)


def alpha_block(a):
    lo, hi = min(a), max(a)
    if lo == hi:
        return bytes((hi, hi, 0, 0, 0, 0, 0, 0))
    bits, span = 0, hi - lo
    for v in reversed(a):
        k = ((hi - v) * 7 + span // 2) // span      # 0 = hi ... 7 = lo
        bits = bits << 3 | (0 if k == 0 else 1 if k == 7 else k + 1)
    return bytes((hi, lo)) + bits.to_bytes(6, 'little')


def to_screen(v):
    """Light (0-1) as the number a picture holds."""
    v = min(max(v, 0.0), 1.0)
    return int(255 * (12.92 * v if v <= 0.0031308 else 1.055 * v ** (1 / 2.4) - 0.055) + 0.5)


def tinted(px, colour):
    """The picture times a colour (in light, as glTF says)."""
    if all(c > 0.995 for c in colour[:3]):
        return px
    out = bytearray(px)
    for k, c in ((0, colour[2]), (1, colour[1]), (2, colour[0])):
        light = [(v / 255 / 12.92 if v <= 10 else ((v / 255 + 0.055) / 1.055) ** 2.4) * c for v in range(256)]
        out[k::4] = px[k::4].translate(bytes([to_screen(v) for v in light]))
    return bytes(out)


# ---------------------------------------------------------------------------------------------------------------------------
# The game's file for an own body: a base car of the player's disc (its programs, wheels' brakes, lists), the new body, the donor's ground.

BASE = '00180001'
# which part of the base lends its material, by what the new part is
LENDER = {'paint': 14, 'smooth': 14, 'mirror': 9, 'matt': 6, 'glass': 16, 'night': 8, 'glow': 22, 'shadow': 47, 'floor': 59, 'far tyres': 61}
KEPT = tuple(range(26, 33)) + tuple(range(59, 67))       # parts of the base that are still drawn, or lend a picture
FAR_TYRES, FAR_SHADOW = 61, 66
BASE_BODY = ((-0.797, -2.06), (0.797, 2.28), 1.42)       # the base's own body: sides, ends, height over the ground (far shadow fits it)
MIRRORS = {'paint': 0x88, 'glass': 0x88, 'mirror': 0xD0}  # how strongly a surface mirrors (255 would be: not at all)
GLOW = {'taillight': (110, 10, 12, 0x70), 'brakelight': (230, 30, 34, 0xC0)}
LAMPS = ('headlight', 'taillight', 'brakelight')


class Texture:
    """A picture in the game's form, its levels one by one, so that a smaller one is this without its first levels."""
    def __init__(self, w, h, form, levels):
        self.w, self.h, self.form, self.levels = w, h, form, levels      # form: 0x86 DXT1, 0x88 DXT5, 0x85 plain

    def cut(self, top):
        k, w, h = 0, self.w, self.h
        while max(w, h) > top and k + 1 < len(self.levels):
            k, w, h = k + 1, max(w // 2, 1), max(h // 2, 1)
        return Texture(w, h, self.form, self.levels[k:])


def plain_picture(w, h, colour):
    return w, h, bytes((colour[2], colour[1], colour[0], colour[3])) * (w * h)


def ramp_bytes(colour):
    """The 64 x 4 picture that colours the paint: row 1, a little darker where the surface turns away; the other rows are white."""
    out = bytearray(b'\xff\xff\xff\0' * 256)
    for x in range(64):
        f = 0.74 + 0.26 * x / 63
        at = (x >> 2) * 16 + ((x & 1) | (x & 2) << 1)          # the console's own order: 4 x 4 squares, bits of x and y in turn
        out[(at + 2) * 4:(at + 2) * 4 + 3] = bytes(int(c * f + 0.5) for c in colour)
    return bytes(out)


def paint_only(ramp):
    """A car's own colour picture with row 1, the paint, kept and the others white: many cars colour their seats or their roof with those."""
    out = bytearray(b'\xff\xff\xff\0' * 256)
    for x in range(64):
        at = ((x >> 2) * 16 + ((x & 1) | (x & 2) << 1) + 2) * 4
        out[at:at + 4] = ramp[at:at + 4]
    return bytes(out)


class Part:
    """One new part: which material, corners and three numbers a triangle."""
    def __init__(self, kind, group, points, step, second=True):
        self.kind, self.group, self.step = kind, group, step
        index, body, at, idx = {}, bytearray(), 0, []
        for t in points:
            for q in t:
                k = index.get(q)
                if k is None:
                    k = index[q] = at
                    body += q
                    at += 1
                idx.append(k)
        self.corners, self.count = at, len(idx)
        self.vertices = New(body, 128)
        self.indices = New(struct.pack('>%dH' % len(idx), *idx), 128)


class Group:
    """Triangles that are drawn in one go: the same kind, the same picture."""
    def __init__(self, kind, material=None):
        self.kind, self.material = kind, material        # material: only when it has a picture; else its colour comes from the palette
        self.triangles, self.cells, self.repeat = [], {}, (1, 1)

    def cell(self, m):
        mirror = MIRRORS.get(self.kind, int(255 * (0.10 + 0.5 * (1 - m.rough))))
        solid = m.colour[3] if m.colour[3] < 0.995 else 0.85
        colour = tuple(to_screen(c) for c in m.colour[:3]) if self.kind != 'paint' else (235, 235, 235)
        return self.cells.setdefault((colour, mirror, int(255 * min(max(solid, 0.2), 1.0))), len(self.cells))


def pack_normal(n):
    return ((int(round(n[2] * 511)) & 0x3FF) << 22 | (int(round(n[1] * 1023)) & 0x7FF) << 11 | (int(round(n[0] * 1023)) & 0x7FF))


def group_body(mats, down):
    """The model's materials sorted into what is drawn in one go; places moved down to where the donor's ground is."""
    groups = {}
    for m in mats:
        g = groups.setdefault((m.kind, m.picture, m.colour if m.picture is not None else None, m.rough if m.picture is not None else None),
                              Group(m.kind, m if m.picture is not None else None))
        if m.picture is None:
            g.triangles.append((m, g.cell(m), m.points))
        else:
            g.triangles.append((m, None, m.points))
    out = []
    for g in groups.values():
        if g.material is None:
            side = 8 if len(g.cells) <= 64 else 16
            if len(g.cells) > 256:
                raise Bad('The model has more than 256 different colours. Use fewer materials.')
            g.side = side
        else:
            g.repeat = tuple(repeats(g, k) for k in (0, 1))
        out.append(g)
    out.sort(key=lambda g: KINDS.index(g.kind))
    return out


def shift_of(t, k, r):
    """The whole number that brings the three places of a triangle between -1 and 1, or None when they are too far apart."""
    v = [q[2][k] / r for q in t]
    lo, hi = min(v), max(v)
    n = -int(-(hi - 1.0) // 1) if hi > 1.0 or lo < -1.0 else 0         # rounded up
    return n if lo - n >= -1.0001 and hi - n <= 1.0001 else None


def repeats(g, k):
    for r in (1, 2, 4, 8, 16):
        if all(shift_of(t, k, r) is not None for _, _, pts in g.triangles for t in pts):
            return r
    raise Bad('The picture of the material "%s" repeats more than 16 times on one triangle.' % g.material.shown())


def corners(g, down, lo, hi, step, out_by=0.0):
    """The triangles of a group as the bytes of their corners."""
    ru, rv = g.repeat
    long, high = max(hi[2] - lo[2], 0.1), max(hi[1] - lo[1], 0.1)
    five, two = struct.Struct('>3fI2h').pack, struct.Struct('>2h').pack
    done = []
    for m, cell, pts in g.triangles:
        for t in pts:
            if cell is None:
                nu, nv = shift_of(t, 0, ru), shift_of(t, 1, rv)
            tri = []
            for (x, y, z), n, (u, v) in t:
                if cell is None:
                    u, v = u / ru - nu, v / rv - nv
                else:
                    u, v = (cell % g.side + 0.5) / g.side, (cell // g.side + 0.5) / g.side
                if out_by:
                    x, y, z = x + n[0] * out_by, y + n[1] * out_by, z + n[2] * out_by
                b = five(x, y + down, z, pack_normal(n), int(round(max(-1.0, min(1.0, u)) * 32767)), int(round(max(-1.0, min(1.0, v)) * 32767)))
                if step == 0x18:
                    b += two(int((z - lo[2]) / long * 32000), int((hi[1] - y) / high * 32000))
                tri.append(b)
            done.append(tri)
    return done


def pieces_of(tris):
    """No more than 65,000 corners a part."""
    for i in range(0, len(tris), 21600):
        yield tris[i:i + 21600]


def power(n, most):
    k = 4
    while k * 1.5 < n and k < most:
        k *= 2
    return min(k, most)


def textures_of(g, pictures, cache):
    """What the materials of a group need: colour with mirroring, the selection picture of paint and glass, the glowing one of headlights."""
    kind = 'smooth' if g.kind in LAMPS else g.kind
    out = {}
    if g.material is None:
        n, cell = g.side, 8
        def field(f):
            line = [f(*c) for c in g.cells] + [(0, 0, 0, 255)] * (n * n - len(g.cells))
            rows = [b''.join(bytes((c[2], c[1], c[0], c[3])) * cell for c in line[y * n:y * n + n]) * cell for y in range(n)]
            return b''.join(rows)
        side = n * cell
        rgb = field(lambda c, mirror, solid: c + (mirror,))
        out['colour'] = Texture(side, side, 0x86, [dxt(side, side, rgb)]) if kind == 'matt' else Texture(side, side, 0x88, [dxt(side, side, rgb, -1)])
        if kind == 'glass':
            out['select'] = Texture(side, side, 0x88, [dxt(side, side, field(lambda c, mirror, solid: (0, 255, 0, solid)), -1)])
        if g.kind == 'headlight':
            out['glow'] = Texture(side, side, 0x86, [dxt(side, side, rgb)])
    else:
        m, (ru, rv) = g.material, g.repeat
        p = pictures[m.picture]
        W, H = max(power(p.size[0] * ru, LIMITS['texture']), 4 * ru), max(power(p.size[1] * rv, LIMITS['texture']), 4 * rv)
        key = (m.picture, W // ru, H // rv)
        if key not in cache:
            cache[key] = p.levels(W // ru, H // rv)
        colour = (1.0, 1.0, 1.0) if g.kind == 'paint' else m.colour[:3]
        mirror = MIRRORS.get(kind, int(255 * (0.10 + 0.5 * (1 - m.rough))))
        levels, k, w, h = [], 0, W, H
        while True:                                 # the picture beside itself as often as it repeats
            tw, th, px = cache[key][min(k, len(cache[key]) - 1)]
            px = tinted(px, colour)
            if (tw, th) != (w, h):
                px = b''.join((px[y % th * tw * 4:(y % th + 1) * tw * 4] * (w // tw + 1))[:w * 4] for y in range(h))
            levels.append((w, h, px))
            if (w, h) == (1, 1):
                break
            k, w, h = k + 1, max(w // 2, 1), max(h // 2, 1)
        out['colour'] = Texture(W, H, 0x86, [dxt(*q) for q in levels]) if kind == 'matt' else Texture(W, H, 0x88, [dxt(*q, alpha=mirror) for q in levels])
        if kind == 'glass':
            solid = max(m.colour[3] if m.colour[3] < 0.995 else 1.0, 0.2)
            table = bytes(int(max(v * solid, 40) + 0.5) for v in range(256))
            veil = []
            for w, h, px in levels:
                q = bytearray(bytes((0, 255, 0, 0)) * (w * h))
                q[3::4] = px[3::4].translate(table)
                veil.append(dxt(w, h, bytes(q), -1))
            out['select'] = Texture(W, H, 0x88, veil)
        if g.kind == 'headlight':
            out['glow'] = Texture(W, H, 0x86, [dxt(*q) for q in levels])
    if kind == 'paint':
        out['select'] = Texture(16, 16, 0x86, [dxt(*plain_picture(16, 16, (0, 0, 0, 255)))])
    elif kind == 'smooth':
        out['select'] = Texture(16, 16, 0x86, [dxt(*plain_picture(16, 16, (0, 255, 0, 255)))])
    return out


def draws(parts, how):
    return b''.join(bytes((0x3B, p, how)) if p < 256 else struct.pack('>BHH', 0x3C, p, how) for p in parts)


def switch(what, cases):
    """A piece of a draw script: one of several ways, by a number of the car; as the game's own files write it."""
    if not any(cases):
        return b''
    end, code, at = 4 + 2 * len(cases) + 2 + sum(len(c) + 2 for c in cases), b'', []
    pos = 4 + 2 * len(cases) + 2
    for c in cases:
        at.append(pos)
        pos += len(c) + 2
        code += c + bytes((0x09, end - pos))
    if end > 255:
        raise ValueError('switch')
    head = struct.pack('>BHB', 5, what, len(cases)) + b''.join(struct.pack('>h', a - (4 + 2 * i + 2)) for i, a in enumerate(at))
    return head + bytes((0x09, end - (4 + 2 * len(cases) + 2))) + code


def drawn_by(script):
    """The numbers of the parts a draw script names, whichever way its switches go."""
    size = {0x00: 1, 0x06: 2, 0x09: 2, 0x0E: 1, 0x0F: 1, 0x3B: 3, 0x3C: 5}
    parts, a = [], 0
    while a < len(script):
        o = script[a]
        if o == 0x3B:
            parts.append(script[a + 1])
        elif o == 0x3C:
            parts.append(script[a + 1] << 8 | script[a + 2])
        if o != 0x05 and o not in size:
            raise ValueError('draw script: %02x at %d' % (o, a))
        a += 4 + 2 * script[a + 3] if o == 0x05 else size[o]
    return parts


def box_points(lo, hi):
    return b''.join(struct.pack('>3f', x, y, z) for x in (hi[0], lo[0]) for y, z in ((lo[1], hi[2]), (lo[1], lo[2]), (hi[1], lo[2]), (hi[1], hi[2])))


class Donor:
    """What an own car takes from its donor's race file: ground, far tyres, the paint colours in the donor's order."""
    def __init__(self, m, base):
        a, q = m.u32(0x38), m.u32(0x40)
        names = {}
        for i in range(m.u16(0x16)):
            p, k = m.u32(m.u32(0x3C) + 8 * i, 2)
            names.setdefault(k, m.text(p))
        far = [k for k, n in names.items() if 'GT_SS_AUTOTIRE' in n and k < m.u16(0x14)]
        self.tyres, self.ground, self.radius = None, None, None
        for k in far:
            r = a + 0x30 * k
            v, n, i, c = m.u32(r + 0xC), m.u32(r + 8), m.u32(r + 0x18), m.u32(r + 0x14)
            f = q + 0x78 * (m.u32(r) & 0xFFFF)
            if v and i and n and m.d[f + 0x19] == 0x14 and not m.u32(r) >> 20 & 0x40:
                y = [m.floats(v + 0x14 * j, 3) for j in range(n)]
                self.ground = min(p[1] for p in y)
                self.spots = [(min(p[2] for p in y if (p[2] < 0) == s), max(p[2] for p in y if (p[2] < 0) == s)) for s in (True, False)]
                self.tyres = (n, c, bytes(m.d[v:v + 0x14 * n]), bytes(m.d[i:i + 2 * c]))
        if self.ground is None:
            raise Bad('The donor car has no wheels this converter can read. Take another donor.')
        h = m.u32(0x44)
        many, self.variants = m.u16(h), max(m.d[h + 4], 1)
        rec, sam, tex = m.u32(h + 8), m.u32(h + 0x14), m.u32(m.u32(0x48) + 0x1C)
        self.colours = [None] * self.variants
        self.own_paint = False                      # is the last one for the paint of the player's own choice?
        per = many // self.variants
        for v in range(self.variants):
            for r in range(rec + 0x34 * v * per, rec + 0x34 * (v + 1) * per, 0x34):
                for i in range(m.u16(r + 0xA)):
                    p, s = m.u32(m.u32(r + 0xC) + 8 * i, 2)
                    if m.text(p) != 'reflectColorShiftMapSampler':
                        continue
                    if s & 0x8000:                  # a picture the game gives while it runs: the paint chosen by the player
                        self.own_paint = v == self.variants - 1
                    elif s < m.u16(h + 6):
                        t = tex + 0x20 * m.u16(sam + 0x44 * s + 0x3A)
                        if m.d[t + 9] == 0x85 and m.u32(t + 4) == 1024 and self.colours[v] is None:
                            self.colours[v] = paint_only(m.d[m.u32(t):m.u32(t) + 1024])


    def wheels(self):
        """The far tyres, one by one: {(right, rear): (numbers of its corners, lowest corner, highest corner)}"""
        n, _, v, _ = self.tyres
        P = [struct.unpack_from('>3f', v, 0x14 * k) for k in range(n)]
        out = {}
        for w in ((False, False), (True, False), (False, True), (True, True)):
            some = [k for k, p in enumerate(P) if (p[0] > 0, p[2] > 0) == w]
            if some:
                out[w] = (some,) + box_of([P[k] for k in some])
        return out

    def stand(self, place):
        """Put them where the car's wheels are: distance between the axles, front track, rear track in metres; None: as the donor has it."""
        n, c, v, x = self.tyres
        v = bytearray(v)
        for (right, rear), (some, lo, hi) in self.wheels().items():
            for a, to in ((2, place[0]), (0, place[2 if rear else 1])):
                if to:
                    by = (to / 2 if (rear if a == 2 else right) else -to / 2) - (lo[a] + hi[a]) / 2
                    for k in some:
                        struct.pack_into('>f', v, 0x14 * k + 4 * a, struct.unpack_from('>f', v, 0x14 * k + 4 * a)[0] + by)
        self.tyres = (n, c, bytes(v), x)
        now = self.wheels().items()
        self.spots = [(min(lo[2] for (_, r), (_, lo, _) in now if r == rear), max(hi[2] for (_, r), (_, _, hi) in now if r == rear)) for rear in (False, True)]


def places(stand, given=None):
    """(distance between the axles, front track, rear track): car.txt's where it has them, else the model's own wheels', else None for the donor's."""
    return tuple(g or s for g, s in zip(given or (None,) * 3, stand['place'] if stand else (None,) * 3))


def given_of(text):
    """"2.500,1.420,-" from the command line, metres; -: not given."""
    out = []
    for t in text.split(','):
        try:
            out.append(None if t == '-' else float(t))
        except ValueError:
            out.append(0.0)
    if len(out) != 3 or any(v is not None and not 0.5 <= v <= 6 for v in out):
        raise Bad('The places of the wheels have to look like 2.500,1.420,1.410.')
    return tuple(out)


def build_file(base, donor, body, code):
    """One finished file. body: what prepare() made."""
    b, d = base, bytearray(base.d)
    u16, u32 = b.u16, b.u32
    put16 = lambda a, v: struct.pack_into('>H', d, a, v)
    put32 = lambda a, v: struct.pack_into('>I', d, a, v)
    new, moved, gone, tables = [], {}, [], []

    def add(data=b'', align=16, graphics=False):
        p = New(data, align, graphics)
        new.append(p)
        return p

    def table(start, size):
        """An old list as a new piece that can grow; whoever pointed into the old one points into the new one."""
        p = add(d[start:start + size], 16)
        p.ptrs = {a - start: v for a, v in b.ptrs.items() if start <= a < start + size}
        tables.append((start, start + size, p))
        gone.append((start, start + size))
        return p

    def grow(p, data, ptrs=None):
        at = len(p.data)
        p.data += data
        for o, v in (ptrs or {}).items():
            p.ptrs[at + o] = v
        return at

    # materials: which ones of the base are still needed, and their pictures
    head = u32(0x44)
    many, was = u16(head), d[head + 4]
    per = many // was
    records, samplers = u32(head + 8), u32(head + 0x14)
    parts_at, formats_at = u32(0x38), u32(0x40)
    material_of = lambda p: u16(parts_at + 0x30 * p + 4)
    txs = u32(0x48)
    entries = u32(txs + 0x1C)
    kept, dirt = set(), None
    for s in range(u16(head + 6)):
        n, t = b.text(u32(samplers + 0x44 * s + 0x40)), u16(samplers + 0x44 * s + 0x3A)
        if n == 'DIRT' or n.startswith('Ext'):
            kept.add(t)
            dirt = t if n == 'DIRT' else dirt
    for v in range(was):
        for p in KEPT:
            r = records + 0x34 * (v * per + material_of(p))
            for i in range(u16(r + 0xA)):
                s = u32(u32(r + 0xC) + 8 * i + 4)
                if s < u16(head + 6):
                    kept.add(u16(samplers + 0x44 * s + 0x3A))
    for t in range(u16(txs + 0x16)):
        if t not in kept:
            e = entries + 0x20 * t
            gone.append((u32(e), u32(e) + u32(e + 4)))
            d[e:e + 0x20] = b.d[entries + 0x20 * dirt:entries + 0x20 * dirt + 0x20]
            moved[e] = u32(entries + 0x20 * dirt)

    tex_table = table(entries, 0x20 * u16(txs + 0x16))
    sam_table = table(samplers, 0x44 * u16(head + 6))
    for s in range(u16(head + 6)):
        # The dirt on the car is a picture the game gives while it runs, by this number: 0 in every car of the game but the base. With the
        # base's 1 it is the picture of the maker's badge, and the car is black.
        if b.text(u32(samplers + 0x44 * s + 0x40)) == 'DIRT':
            struct.pack_into('>H', sam_table.data, 0x44 * s + 0x38, 0)
    bind_table = table(u32(0x90), 8 * u16(0x8E))
    fmt_table = table(formats_at, 0x78 * u16(0x18))
    part_table = table(parts_at, 0x30 * u16(0x14))
    mat_table = add(b'', 16)
    gone.append((records, records + 0x34 * many))
    tables.append((records, records + 0x34 * many, mat_table))
    for o, v in list(tex_table.ptrs.items()):
        tex_table.ptrs[o] = moved.pop(entries + o, v)

    names = add(b'', 4)
    count = [0]

    def text(s):
        return names, grow(names, s.encode('ascii') + b'\0')

    def texture(t):
        """A new picture in the graphics part -> its number."""
        data = add(b''.join(t.levels), 128, True)
        at = grow(tex_table, struct.pack('>IIBBBBHHI12x', 0, len(data.data), 0, t.form, len(t.levels), 1, t.w, t.h, 0x10000), {0: (data, 0)})
        return at // 0x20

    def sampler(like, tex, t, name=None):
        """How a program reads a picture: as sampler `like` of the base does."""
        s = bytearray(b.d[samplers + 0x44 * like:samplers + 0x44 * like + 0x44])
        struct.pack_into('>I', s, 8, len(t.levels) << 16 | t.form << 8 | 0x29)
        struct.pack_into('>I', s, 0x1C, t.w << 16 | t.h)
        struct.pack_into('>H', s, 0x3A, tex)
        if name is None:
            count[0] += 1
            name = text('own/%s/%d' % (code, count[0]))
        return grow(sam_table, s, {0x40: name}) // 0x44

    def like_of(r, what):
        for i in range(u16(r + 0xA)):
            p, s = u32(u32(r + 0xC) + 8 * i, 2)
            if b.text(p) == what:
                return s
        raise ValueError(what)

    # the colours: one set of materials each, the last one for the player's own paint
    variants, ramps = body['variants'], []
    plain_ramp = Texture(64, 4, 0x85, [b''])
    last = records + 0x34 * ((was - 1) * per + material_of(LENDER['paint']))
    first = records + 0x34 * material_of(LENDER['paint'])
    ramp_like = like_of(first, 'reflectColorShiftMapSampler')
    seen = {}
    for v, c in enumerate(variants):
        if c is None:
            ramps.append(like_of(last, 'reflectColorShiftMapSampler'))
            continue
        if c not in seen:
            t = Texture(64, 4, 0x85, [c])
            seen[c] = sampler(ramp_like, texture(t), t, u32(samplers + 0x44 * ramp_like + 0x40))
        ramps.append(seen[c])

    # what is new: [kind of material, its pictures], in the order of the materials
    kinds, groups = [], body['groups']

    def material(kind, pics):
        kinds.append((kind, pics))
        return per + len(kinds) - 1

    formats = {}

    def form(kind, step):
        """The corners' layout: as the lender's, without the packed form."""
        if (kind, step) not in formats:
            f = u32(parts_at + 0x30 * LENDER[kind]) & 0xFFFF
            a = formats_at + 0x78 * f
            q = bytearray(b.d[a:a + 0x78])
            q[0x14:0x18] = bytes(4)
            q[0x19] = step
            note = u32(a + 0x74)
            ptrs = {o - a: v for o, v in b.ptrs.items() if a <= o < a + 0x78 and o - a not in (0x14, 0x74)}
            # lists of its own: the game's loader works through them once for each layout, a shared one would be moved twice
            ptrs[0x74] = (add(b.d[note:note + 0x10], 16), 0)
            list_at, size = u32(a + 8), 8 * b.d[a + 0x18]
            own = add(b.d[list_at:list_at + size], 8)
            own.ptrs = {o - list_at: v for o, v in b.ptrs.items() if list_at <= o < list_at + size}
            ptrs[8] = (own, 0)
            formats[(kind, step)] = grow(fmt_table, q, ptrs) // 0x78
        return formats[(kind, step)]

    def part(flags, kind, mat, p, lo, hi):
        box = add(box_points(lo, hi), 16)
        r = struct.pack('>IHHIIIIIIII', flags << 16 | form(kind, p.step), mat, 8, p.corners, 0, 0, p.count, 0, 0, 0xFFFF, p.count // 3)
        if p.vertices not in new:
            new.extend((p.vertices, p.indices))
        return grow(part_table, r + bytes(8), {0xC: (p.vertices, 0), 0x18: (p.indices, 0), 0x28: (box, 0)}) // 0x30

    pics = {}
    for i, g in enumerate(groups):
        pics[i] = {k: (texture(t), t) for k, t in ((k, t.cut(body['top'])) for k, t in g['textures'].items())}
    lo, hi = body['lo'], body['hi']
    solid, night, day, tail, brake, clear, shade = [], [], [], [], [], [], []
    shadow_mat = material_of(LENDER['shadow'])
    for i, g in enumerate(groups):
        kind = 'smooth' if g['kind'] in LAMPS else g['kind']
        mat = material(kind, pics[i])
        glow = material('night', pics[i]) if g['kind'] == 'headlight' else None
        for p in g['parts']:
            n = part({'glass': 0x3015, 'matt': 0x1005}.get(kind, 0x1015), kind, mat, p, lo, hi)
            if kind == 'glass':
                clear.append(n)
                continue
            shade.append(part(0x1805, 'shadow', shadow_mat, p, lo, hi))
            if glow is None:
                solid.append(n)
            else:
                day.append(n)
                night.append(part(0x1015, 'night', glow, p, lo, hi))
        for name, to in (('taillight', tail), ('brakelight', brake)):
            if g['glow'].get(name):
                t = Texture(16, 16, 0x88, [dxt(*plain_picture(16, 16, GLOW[name]), alpha=-1)])
                mat = material('glow', {'colour': (texture(t), t)})
                to.extend(part(0x3005, 'glow', mat, p, lo, hi) for p in g['glow'][name])

    # tyres seen from far, at the donor's places; the flat shadow under the car
    n, c, v, x = donor.tyres
    far = Part.__new__(Part)
    far.step, far.corners, far.count, far.vertices, far.indices = 0x14, n, c, New(v, 128), New(x, 128)
    y = [struct.unpack_from('>3f', v, 0x14 * k) for k in range(n)]
    far = part(0x0005, 'far tyres', material_of(FAR_TYRES), far, [min(q[k] for q in y) for k in range(3)], [max(q[k] for q in y) for k in range(3)])
    floor = Part.__new__(Part)
    side, ends = max(-lo[0], hi[0]) + 0.08, (lo[2] - 0.20, hi[2] + 0.22)
    # its picture shows both axles (the rear one at 0.254, the front one at 0.788 of its length): they go where the donor's are
    front, rear = ((a + z) / 2 for a, z in donor.spots)
    rows = [(ends[0], 255), (front, 201), (rear, 65), (ends[1], 0)]
    floor.step, floor.corners, floor.count = 0x0E, 8, 18
    floor.vertices = New(b''.join(struct.pack('>3f2B', x, 0, z, u, w) for z, w in rows for x, u in ((-side, 0), (side, 255))), 128)
    floor.indices = New(struct.pack('>18H', *[k + i for i in (0, 2, 4) for k in (0, 2, 3, 0, 3, 1)]), 128)
    floor = part(0x2005, 'floor', material_of(LENDER['floor']), floor, (-side, 0, ends[0]), (side, 0, ends[1]))

    # the far shadow: the base's simple shape, stretched to this body
    r = parts_at + 0x30 * FAR_SHADOW
    v, n, x = u32(r + 0xC), u32(r + 8), u32(r + 0x28)
    (_, bz0), (bx, bz1), by = BASE_BODY
    high = hi[1] - donor.ground
    for a in [v + d[formats_at + 0x78 * (u32(r) & 0xFFFF) + 0x19] * k for k in range(n)] + [x + 12 * k for k in range(8)]:
        px, py, pz = b.floats(a, 3)
        struct.pack_into('>3f', d, a, px * max(-lo[0], hi[0]) / bx, py * high / by, lo[2] + (pz - bz0) * (hi[2] - lo[2]) / (bz1 - bz0))

    # materials: the base's own ones for each colour, then the new ones
    for v in range(len(variants)):
        from_v = was - 1 if variants[v] is None else min(v, was - 2 if was > 1 else 0)
        a = records + 0x34 * from_v * per
        grow(mat_table, b.d[a:a + 0x34 * per], {o - a: t for o, t in b.ptrs.items() if a <= o < a + 0x34 * per})
        for kind, pic in kinds:
            r = last if kind in ('paint', 'smooth') else records + 0x34 * material_of(LENDER[kind])
            q, ptrs = b.d[r:r + 0x34], {o - r: t for o, t in b.ptrs.items() if r <= o < r + 0x34}
            own = pic.setdefault('bindings', {})
            key = (kind, ramps[v] if kind in ('paint', 'smooth') else None)
            if key not in own:
                at = None
                for i in range(u16(r + 0xA)):
                    name, s = u32(u32(r + 0xC) + 8 * i, 2)
                    what = b.text(name)
                    if what == 'reflectColorShiftMapSampler':
                        s = ramps[v]
                    elif what != 'dirtLayerMapSampler':
                        which = 'colour'
                        if what == 'materialSelectMapSampler' or (kind == 'glass' and what == 'alphaMapSampler'):
                            which = 'select'
                        elif kind == 'night':
                            which = 'glow'
                        t = pic[which]
                        made = pic.setdefault('samplers', {})
                        if (which, kind) not in made:
                            made[(which, kind)] = sampler(s, *t)
                        s = made[(which, kind)]
                    o = grow(bind_table, struct.pack('>II', 0, s), {0: name})
                    at = o if at is None else at
                own[key] = at
            ptrs[0xC] = (bind_table, own[key])
            grow(mat_table, q, ptrs)

    # the draw scripts
    models = u32(0x30)
    old = lambda i: b.d[u32(models + 0x30 * i + 0x18):u32(models + 0x30 * i + 0x18) + u32(models + 0x30 * i + 0x1C)]

    def body_script(how, wheels):
        try:
            glow = switch(7, [switch(0, [b'', draws(brake, how)]), switch(0, [draws(tail, how), draws(brake, how)]), b'']) if tail or brake else b''
            lamps = switch(7, [draws(day, how), draws(night, how), draws(day, how)]) if day else b''
        except ValueError:                             # a choice holds 255 bytes: about 27 headlights, 40 rear lamps
            raise Bad('The body has too many lamps with a material of their own. Let them share a few.')
        return draws(solid, how) + lamps + wheels + glow + draws(clear, how) + b'\0'
    near, away, cast = old(0), old(5), old(1)
    check_script(near, 0x83, 0xF5)
    check_script(away, 0x86, 0xF8)
    check_script(cast, 0x86, len(cast))
    ground, uses = [lo[0], donor.ground, lo[2]], {}
    for i, script, a, z in (
            (0, body_script(0x00, near[0x83:0xF5]), lo, hi),
            (1, draws(shade, 0x11) + cast[0x86:], ground, hi),
            (2, draws([floor], 0x16) + b'\0', None, None),
            (5, draws([far], 0x19) + body_script(0x19, away[0x86:0xF8]), ground, hi)):
        m = models + 0x30 * i
        moved[m + 0x18] = (add(script, 16), 0)     # the game draws nothing by a script that begins anywhere else
        put32(m + 0x1C, len(script))
        uses[i] = sorted({struct.unpack_from('>H', part_table.data, 0x30 * p + 4)[0] for p in drawn_by(script)})
        if a is None:
            a, z = (-side, 0.0, ends[0]), (side, 0.0, ends[1])
        middle = [(p + q) / 2 for p, q in zip(a, z)]
        struct.pack_into('>4f', d, m, sum((q - p) ** 2 for p, q in zip(a, z)) ** 0.5 / 2, *middle)
        d[u32(m + 0x14):u32(m + 0x14) + 96] = box_points(a, z)

    # The materials each model needs: the game gets them ready from here, and it wants the lists of all models back to back. The three numbers
    # beside a list count packed parts; ours are all plain.
    block, first = add(b'', 16), u32(0xB0)
    for i in range(u16(0x10)):
        q = first + 0x40 * i
        n, at = u16(q + 0x30), u32(q)
        if i in uses:
            put16(q + 0x30, len(uses[i]))
            d[q + 0x28:q + 0x2E] = bytes(6)
        now_used = uses.get(i, struct.unpack_from('>%dH' % n, b.d, at) if at else ())
        if at:
            moved[q] = (block, len(block.data))
            block.data += struct.pack('>%dH' % len(now_used), *now_used)

    put16(0x14, len(part_table.data) // 0x30)
    put16(0x18, len(fmt_table.data) // 0x78)
    put16(0x8E, len(bind_table.data) // 8)
    put16(txs + 0x16, len(tex_table.data) // 0x20)
    put16(head, len(mat_table.data) // 0x34)
    d[head + 4] = len(variants)
    put16(head + 6, len(sam_table.data) // 0x44)

    def now(v):
        """Where an old address points now, when its list has moved."""
        if isinstance(v, int):
            for a, z, p in tables:
                if a <= v < z:
                    return p, v - a
        return v
    for a, v in b.ptrs.items():
        if a not in moved and now(v) is not v:
            moved[a] = now(v)
    for p in new:
        p.ptrs = {o: now(v) for o, v in p.ptrs.items()}

    gone.sort()
    keep, at = [], 0
    for a, z in gone:
        if a > at:
            keep.append((at, a))
        at = max(at, z)
    if at < b.n:
        keep.append((at, b.n))
    keep = [q for a, z in keep for q in ([(a, b.split), (b.split, z)] if a < b.split < z else [(a, z)])]
    old_d, b.d = b.d, bytes(d)
    try:
        return join(b, keep, new, moved)
    finally:
        b.d = old_d


def check_script(s, a, z):
    """The wheels' piece of a draw script of the base starts and ends where it should (another file would be a surprise)."""
    if s[a:a + 1] != b'\x0e' or z > len(s) or (z < len(s) and s[z:z + 1] not in (b'\x3b', b'\x00')):
        raise Bad('The base car of this disc is another one than the converter knows (%s).' % BASE)


def prepare(data, donor, colours=None, given=None):
    """body.glb as the pieces both files are built from. given: axles and tracks as car.txt has them (places)."""
    mats, pictures, total, wheels, stand = read_body(data)
    check_size(mats)
    donor.stand(places(stand, given))
    pictures = {k: Picture(v, 'no. %d of body.glb' % (k + 1)) for k, v in pictures.items()}
    down = donor.ground
    P = [q[0] for m in mats for t in m.points for q in t]
    lo, hi = [min(p[i] for p in P) for i in range(3)], [max(p[i] for p in P) for i in range(3)]
    across = [p[0] for p in P if p[1] < 0.6 * hi[1]] or [lo[0], hi[0]]          # below the windows: the mirrors don't count
    size = hi[2] - lo[2], max(across) - min(across), hi[1]
    lo[1] += down
    hi[1] += down
    groups, cache = [], {}
    for g in group_body(mats, down):
        step = 0x14 if g.kind == 'matt' else 0x18
        out = {'kind': g.kind, 'textures': textures_of(g, pictures, cache), 'glow': {}}
        out['parts'] = [Part(g.kind, g, t, step) for t in pieces_of(corners(g, down, lo, hi, step))]
        lit = {'taillight': ['taillight'], 'brakelight': ['brakelight']}.get(g.kind, [])
        if g.kind == 'taillight' and not any(m.kind == 'brakelight' for m in mats):
            lit.append('brakelight')                       # no lamps of their own for the brakes: these get brighter
        for name in lit:
            out['glow'][name] = [Part('glow', g, t, 0x14) for t in pieces_of(corners(g, down, lo, hi, 0x14, 0.003))]
        groups.append(out)
    paint = next((m for m in mats if m.kind == 'paint'), None)
    own = ramp_bytes([to_screen(c) for c in paint.colour[:3]] if paint else (200, 200, 200))
    if colours:
        variants = [ramp_bytes(c) for c in colours] + [None]
    else:
        variants = [None if donor.own_paint and v == donor.variants - 1 else c or own for v, c in enumerate(donor.colours)]
    return {'groups': groups, 'variants': variants, 'lo': lo, 'hi': hi, 'triangles': total, 'wheels': wheels, 'stand': stand, 'size': size, 'kinds': sorted({m.kind for m in mats}, key=KINDS.index)}


def model_of(folder, kind, code):
    path = os.path.join(folder, 'car', kind, code)
    try:
        with open(path, 'rb') as f:
            return Model(f.read(), 'car/%s/%s' % (kind, code))
    except OSError:
        raise Bad('The game has not written its file car/%s/%s yet.' % (kind, code))


def too_big(data, kind):
    """Is a finished file more than the game has room for? -> None, or (does it help to make the pictures smaller, the line for the player)"""
    split = struct.unpack_from('>I', data, 0x6C)[0]
    if kind == 'race':
        main, graphics = LIMITS['race']
        if split > main:
            return False, 'The model has too much detail for a race: %s KB, and %s KB is the most. Use fewer triangles.' % (format(-(-split // 1024), ','), format(main // 1024, ','))
        if len(data) - split > graphics:
            return True, 'The pictures are too big for a race: %s KB, and %s KB is the most. Use fewer or smaller pictures.' % (
                format(-(-(len(data) - split) // 1024), ','), format(graphics // 1024, ','))
    elif len(data) > LIMITS[kind]:
        return True, 'The finished model is %.1f MB. The most is %.1f MB: use fewer triangles or pictures.' % (len(data) / 1e6, LIMITS[kind] / 1e6)
    return None


def build(mod, code, donor, out, files='mods_dump', colours=None, facts=None, given=None):
    path = os.path.join(mod, 'body.glb')
    try:
        if os.path.getsize(path) > LIMITS['file']:
            raise Bad('body.glb is %d MB. The most is %d MB.' % (os.path.getsize(path) >> 20, LIMITS['file'] >> 20))
        with open(path, 'rb') as f:
            data = f.read()
    except OSError:
        raise Bad('There is no body.glb in the mod\'s folder.')
    if not (len(code) == 8 and code.isdigit()):
        raise Bad('"%s" is not a model code (eight digits).' % code)
    if not (len(donor) == 8 and donor.isdigit()):
        donor = code_of(donor, facts or os.path.join(os.path.dirname(os.path.abspath(files)), 'mods', 'car_facts.txt'))
    bases = {k: model_of(files, k, BASE) for k in ('race', 'hq')}
    d = Donor(bases['race'] if donor == BASE else model_of(files, 'race', donor), bases['race'])
    body = prepare(data, d, colours, given)
    done = {}
    for kind in ('race', 'hq'):
        for top in (1024, 512, 256, 128):
            body['top'] = top
            done[kind] = build_file(bases[kind], d, body, code)
            wrong = too_big(done[kind], kind)
            if not wrong or not wrong[0]:
                break
        if wrong:
            raise Bad(wrong[1])
        check_pieces(Model(done[kind], 'the finished file'))     # it must read again
    for kind, data in done.items():
        os.makedirs(os.path.join(out, 'car', kind), exist_ok=True)
        path = os.path.join(out, 'car', kind, code)
        with open(path + '.new', 'wb') as f:
            f.write(data)
        os.replace(path + '.new', path)
    # what the game's list of cars has to say about this body (gt5_owncar.h, body_figures), in mm
    text = list(zip(('length', 'width', 'height'), body['size']))
    text += zip(('wheelbase', 'track_front', 'track_rear'), body['stand']['place'] if body['stand'] else ())
    path = os.path.join(out, 'body.txt')
    with open(path + '.new', 'w', encoding='utf-8', newline='\n') as f:
        f.write(''.join('%s = %d\n' % (k, round(v * 1000)) for k, v in text))
    os.replace(path + '.new', path)
    return body, done


def code_of(label, facts):
    """A car's model code by its label, from the list the game writes for the launcher (mods\\car_facts.txt)."""
    try:
        with open(facts, encoding='utf-8') as f:
            for line in f:
                v = line.rstrip('\r\n').split('\t')
                if v[0] == label and len(v[-1]) == 8 and v[-1].isdigit():
                    return v[-1]
    except OSError:
        raise Bad('The list of the game\'s cars is not there yet (mods\\car_facts.txt).')
    raise Bad('There is no car "%s" in the game.' % label)


def main(argv):
    opts, rest = {}, []
    it = iter(argv)
    for a in it:
        if a.startswith('--'):
            opts[a[2:]] = next(it, '')
        else:
            rest.append(a)
    if len(rest) == 2 and rest[0] == 'build' and {'code', 'donor', 'out'} <= set(opts):
        colours = None
        if opts.get('colours'):
            try:
                colours = [tuple(bytes.fromhex(c.strip().lstrip('#'))) for c in opts['colours'].split(',')]
                if any(len(c) != 3 for c in colours) or len(colours) > 60:
                    raise ValueError
            except ValueError:
                raise Bad('The colours have to look like 1F3A93,C0C0C0.')
        body, done = build(rest[1], opts['code'], opts['donor'], opts['out'], opts.get('files') or 'mods_dump', colours, opts.get('facts'),
                           given_of(opts['wheels']) if opts.get('wheels') else None)
        print('%s triangles, %s; race %.1f MB, garage %.1f MB' % (format(body['triangles'], ','), ', '.join(body['kinds']), len(done['race']) / 1e6, len(done['hq']) / 1e6))
        return 0
    if len(rest) == 2 and rest[0] == 'check':
        with open(rest[1], 'rb') as f:
            data = f.read()
        m = Model(data, os.path.basename(rest[1]))
        same = join(m, [(0, m.split), (m.split, m.n)]) == data
        print('%d parts, %d addresses, written again: %s' % (m.u16(0x14), len(m.ptrs), 'the same' if same else 'DIFFERENT'))
        return 0 if same else 1
    if len(rest) == 2 and rest[0] == 'info':
        with open(rest[1], 'rb') as f:
            mats, pictures, total, wheels, stand = read_body(f.read())
        lo, hi = check_size(mats)
        print('%s triangles, %.2f m long, %.2f m wide, %.2f m high%s' % (format(total, ','), hi[2] - lo[2], hi[0] - lo[0], hi[1] - lo[1], '; wheels left out' if wheels else ''))
        if stand:
            print('  its wheels: %.3f m between the axles, tracks %.3f and %.3f m' % stand['place'])
        for m in mats:
            print('  %-24s %-10s %6d triangles%s' % (m.shown()[:24], m.kind, len(m.points), ', with a picture' if m.picture is not None else ''))
        return 0
    print(__doc__)
    return 2


LATER = 75      # nothing is wrong with the files: tried again at the next start (gt5_convert.h, kLater)


def run(argv, what=None, sentence='The model could not be converted.'):
    """main(), and whatever goes wrong ends in one plain line: the last one, the only one the player sees. The kind of an error stands before it."""
    try:
        return (what or main)(argv)
    except Bad as e:
        print(e)
    except (MemoryError, OSError) as e:
        print(type(e).__name__, getattr(e, 'errno', None) or '')
        print('There was not enough memory.' if isinstance(e, MemoryError) else 'There is no room left on the drive.' if e.errno == errno.ENOSPC else 'A file could not be read or written.')
        return LATER
    except Exception as e:
        t = e.__traceback__
        while t and t.tb_next:
            t = t.tb_next
        print('%s, line %d' % (type(e).__name__, t.tb_lineno if t else 0))
        print(sentence)
    return 1


if __name__ == '__main__':
    sys.exit(run(sys.argv[1:]))
