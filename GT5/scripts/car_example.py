"""The example of an own car: a small made-up coupe, drawn by this script and nothing else. It stands for no real car.

    car_example.py <where to write body.glb> [--axles 2.50] [--wheel 0.295] [--width 1.63] [--height 1.27]

The four sizes in metres fit it to another donor car: distance between the axles, radius of the wheels, width and height of the body.

It shows what a body.glb for the port looks like: axes, sizes, the names of the materials, a picture on a part. glTF axes: +Z front, +Y up, metres,
the ground at y = 0, the middle between the axles at z = 0. Its wheels (radius 0.30 m, axles 2.50 m apart) come from the game.
"""
import json, math, struct, sys, zlib

AXLE, ARCH, WHEEL_Y = 1.25, 0.355, 0.295      # half of the distance between the axles, radius of the arches, height of the wheels' middle
FRONT, REAR = 2.06, -2.02
SILL = 0.21

COLOURS = {     # name: colour (light, 0-1), see-through, metal, roughness, picture
    'Paint': ((0.05, 0.28, 0.55), 1.0, 0.0, 0.3, None),
    'Black': ((0.012, 0.012, 0.013), 1.0, 0.0, 0.9, None),
    'Window glass': ((0.02, 0.025, 0.03), 0.75, 0.0, 0.1, None),
    'Chrome': ((0.75, 0.75, 0.78), 1.0, 1.0, 0.1, None),
    'Stripe': ((0.85, 0.83, 0.76), 1.0, 0.0, 0.35, None),
    'Headlight': ((0.80, 0.80, 0.74), 1.0, 0.0, 0.15, None),
    'Taillight': ((0.45, 0.012, 0.012), 1.0, 0.0, 0.2, None),
    'Brakelight': ((0.60, 0.05, 0.02), 1.0, 0.0, 0.2, None),
    'Grille': ((1.0, 1.0, 1.0), 1.0, 0.0, 0.8, 0),
    'Number': ((1.0, 1.0, 1.0), 1.0, 0.0, 0.4, 1),
}
parts = {n: ([], [], [], []) for n in COLOURS}      # places, normals, texture places, corners of the triangles


def sub(a, b):
    return a[0] - b[0], a[1] - b[1], a[2] - b[2]


def cross(a, b):
    return a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]


def unit(v):
    s = math.sqrt(sum(x * x for x in v)) or 1.0
    return v[0] / s, v[1] / s, v[2] / s


def smooth(a, b, x):
    x = min(max((x - a) / (b - a), 0.0), 1.0)
    return x * x * (3 - 2 * x)


def line(points, x):
    """A soft line through points (x, y), sorted by x."""
    if x <= points[0][0]:
        return points[0][1]
    for (a, p), (b, q) in zip(points, points[1:]):
        if x <= b:
            return p + (q - p) * smooth(a, b, x)
    return points[-1][1]


def grid(rows, what, ring=False, out=0.0, uv=None):
    """A surface of rows x columns points, outside = towards the reader when rows go up and columns go right. what(i, j) names the material of
    a field (None: open). Normals are the soft ones of the whole surface."""
    n, m = len(rows), len(rows[0])
    normal = []
    for i in range(n):
        line_ = []
        for j in range(m):
            a, b = rows[max(i - 1, 0)][j], rows[min(i + 1, n - 1)][j]
            c = rows[i][(j - 1) % m if ring else max(j - 1, 0)]
            d = rows[i][(j + 1) % m if ring else min(j + 1, m - 1)]
            line_.append(unit(cross(sub(d, c), sub(b, a))))
        normal.append(line_)
    made = {}
    for i in range(n - 1):
        for j in range(m if ring else m - 1):
            name = what(i, j)
            if not name:
                continue
            P, N, T, I = parts[name]
            four = []
            for a, b in ((i, j), (i, (j + 1) % m), (i + 1, (j + 1) % m), (i + 1, j)):
                k = made.get((name, a, b))
                if k is None:
                    k = made[(name, a, b)] = len(P)
                    p, q = rows[a][b], normal[a][b]
                    P.append(tuple(p[c] + q[c] * out for c in range(3)))
                    N.append(q)
                    T.append(uv(a, b) if uv else (0.0, 0.0))
                four.append(k)
            I.extend((four[0], four[1], four[2], four[0], four[2], four[3]))


def flat(name, points, uv=None):
    """A flat piece with straight edges, its corners counter-clockwise seen from outside."""
    P, N, T, I = parts[name]
    k = len(P)
    n = unit(cross(sub(points[1], points[0]), sub(points[2], points[0])))
    P.extend(points)
    N.extend([n] * len(points))
    T.extend(uv or [(0.0, 0.0)] * len(points))
    for i in range(1, len(points) - 1):
        I.extend((k, k + i, k + i + 1))


# --- the lower body: slices from the front to the rear -------------------------------------------------------------------------
WIDE = [(REAR, 0.70), (-1.75, 0.785), (-1.25, 0.815), (-0.4, 0.795), (0.5, 0.795), (1.25, 0.810), (1.75, 0.765), (FRONT, 0.66)]
TOP = [(REAR, 0.735), (-1.6, 0.80), (-1.0, 0.845), (0.5, 0.835), (1.1, 0.795), (1.7, 0.725), (FRONT, 0.665)]
CROWN = [(REAR, 0.015), (-1.0, 0.03), (0.6, 0.045), (1.6, 0.04), (FRONT, 0.02)]


def low(z):
    """The lower edge of the sides: the sill, and round the wheels the arch."""
    y = line([(REAR, 0.34), (REAR + 0.30, SILL + 0.03), (REAR + 0.45, SILL), (FRONT - 0.5, SILL), (FRONT - 0.32, SILL + 0.02), (FRONT, 0.31)], z)
    d = min(abs(z - AXLE), abs(z + AXLE))
    if d < ARCH:
        y = max(y, WHEEL_Y + math.sqrt(ARCH * ARCH - d * d))
    return y


def side(z):
    """Half a slice from the lower edge up and over to the middle: (x, y) points."""
    w, t, c, b = line(WIDE, z), line(TOP, z), line(CROWN, z), low(z)
    near = min(abs(z - AXLE), abs(z + AXLE))
    lip = 0.018 * (1 - smooth(ARCH, ARCH + 0.12, near))           # the arches stand out a little
    ends = 1 - 0.10 * smooth(FRONT - 0.25, FRONT, z) - 0.08 * smooth(-REAR - 0.25, -REAR, -z)
    waist = b + (t - b) * 0.62
    k = [(w * 0.975 * ends + lip, b), (w * 0.992 * ends + lip, b + (waist - b) * 0.45), (w * ends, waist), (w * 0.985 * ends, waist + (t - waist) * 0.45),
         (w * 0.945 * ends, t - 0.028), (w * 0.90 * ends, t - 0.008), (w * 0.82 * ends, t), (w * 0.62, t + c * 0.5), (w * 0.33, t + c * 0.87), (0.0, t + c)]
    return k


def stations():
    z = set()
    for a in (AXLE, -AXLE):
        z.update(a + ARCH * math.sin(math.pi / 2 * k / 9) for k in range(-9, 10))
        z.update((a - ARCH - 0.0005, a + ARCH + 0.0005, a - ARCH - 0.06, a + ARCH + 0.06))
    z.update(-0.85 + 0.17 * k for k in range(11))
    z.update((REAR, REAR + 0.03, REAR + 0.09, REAR + 0.18, REAR + 0.30, FRONT, FRONT - 0.03, FRONT - 0.09, FRONT - 0.18, FRONT - 0.30))
    return sorted(z)


Z = stations()


def rounded(z):
    """The last centimetres before both ends turn in."""
    d = min(FRONT - z, z - REAR)
    return 0.0 if d >= 0.09 else 0.045 * (1 - math.sqrt(max(0.0, 1 - ((0.09 - d) / 0.09) ** 2)))


def lower_body():
    left = []
    for z in Z:
        s, r = side(z), rounded(z)
        mid = (s[0][1] + s[-1][1]) / 2
        left.append([(x - (r if x > 0.1 else 0), y - r * (1 if y > mid else -1), z) for x, y in s])
    rows = []
    for z, s in zip(Z, left):            # from the left lower edge over the top to the right one
        rows.append([(x, y, q) for x, y, q in s] + [(-x, y, q) for x, y, q in s[-2::-1]])
    m = len(rows[0])
    grid(rows, lambda i, j: 'Paint')
    # a stripe over bonnet, roof and boot: the same surface a hair higher
    middle = [[(x * 0.55, y, z) for x, y, z in (r[m // 2 - 1], r[m // 2], r[m // 2 + 1])] for r in rows]
    grid(middle, lambda i, j: 'Stripe' if Z[i] > 0.62 or Z[i + 1] < -1.42 else None, out=0.004)
    # front and rear: closed by a flat face
    for r, front in ((rows[-1], True), (rows[0], False)):
        c = (0.0, sum(p[1] for p in r) / len(r), r[0][2])
        ring = r if front else r[::-1]
        for a, b in zip(ring, ring[1:] + ring[:1]):
            flat('Paint', [c, a, b])
    # under the car: arches' inside, floor
    for s in (1, -1):
        for (z0, a), (z1, b) in zip(zip(Z, left), zip(Z[1:], left[1:])):
            y0, y1, x0, x1 = a[0][1], b[0][1], a[0][0], b[0][0]
            q = [(s * x0, y0, z0), (s * x1, y1, z1), (s * 0.47, y1, z1), (s * 0.47, y0, z0)]
            flat('Black', q if s > 0 else q[::-1])
            if max(y0, y1) > SILL + 0.01:
                q = [(s * 0.47, y0, z0), (s * 0.47, y1, z1), (s * 0.47, SILL + 0.02, z1), (s * 0.47, SILL + 0.02, z0)]
                flat('Black', q if s > 0 else q[::-1])
    for y0, z0, y1, z1 in ((0.36, REAR + 0.01, SILL, REAR + 0.42), (SILL, REAR + 0.42, SILL, FRONT - 0.46), (SILL, FRONT - 0.46, 0.33, FRONT - 0.01)):
        flat('Black', [(-0.47, y0, z0), (0.47, y0, z0), (0.47, y1, z1), (-0.47, y1, z1)])


# --- the cabin: rings from the belt to the roof ----------------------------------------------------------------------------------
def cabin():
    around, up = 96, 14
    rings = []
    for k in range(up + 1):
        t = k / up
        if k <= up - 4:
            f = k / (up - 4)
            y, w = 0.815 + 0.385 * f, 0.695 - 0.13 * f ** 1.2
            front, rear = 0.66 - 0.66 * f ** 1.05, -1.50 + 0.52 * f ** 1.35
            s = 1.0
        else:                                                       # the roof closes over it
            f = (k - (up - 4)) / 4
            y, w, front, rear = 1.20 + 0.055 * math.sin(math.pi / 2 * f), 0.565, 0.0, -0.98
            s = math.cos(math.pi / 2 * f) if k < up else 0.0
        ring = []
        for j in range(around):
            a = 2 * math.pi * j / around
            c, n = math.cos(a), math.sin(a)
            e = 2 / 5.5
            x = w * s * math.copysign(abs(c) ** e, c)
            z = (front + rear) / 2 + (front - rear) / 2 * s * math.copysign(abs(n) ** e, n)
            ring.append((x, y, z))
        rings.append(ring)

    def window(i, j):
        if not 1 <= i < up - 5:
            return False
        a = 2 * math.pi * (j + 0.5) / around
        c, n = math.cos(a), math.sin(a)
        x, z = math.copysign(abs(c) ** (2 / 5.5), c), math.copysign(abs(n) ** (2 / 5.5), n)
        if abs(x) > 0.93:
            return -0.80 < z < 0.86 and not 0.06 < z < 0.20
        return abs(x) < 0.90
    # the rings run from +x over +z: seen from outside to the left, so they are turned round
    turned = [r[::-1] for r in rings]
    back = lambda j: (around - 2 - j) % around
    grid(turned, lambda i, j: 'Black' if window(i, back(j)) else 'Paint', ring=True)
    grid(turned, lambda i, j: 'Window glass' if window(i, back(j)) else None, ring=True, out=0.004)
    roof = [[(x, y + 0.003 + (0.055 * (1 - ((z + 0.49) / 0.49) ** 2) ** 0.5 if abs(z + 0.49) < 0.49 else 0), z) for x in (0.135, 0.0, -0.135)]
            for y, z in [(1.20, -0.92 + 0.86 * k / 12) for k in range(13)]]
    grid(roof, lambda i, j: 'Stripe')


# --- lamps, bumpers, grille, number ---------------------------------------------------------------------------------------------
def lamp(name, x, y, z, r, front, ring='Chrome', deep=0.05):
    s = 1 if front else -1
    n = 24
    circle = [(math.cos(2 * math.pi * k / n), math.sin(2 * math.pi * k / n)) for k in range(n)]
    way = circle if front else circle[::-1]
    shell = [(r * 1.16, -deep), (r * 1.18, 0.012), (r * 1.10, 0.022), (r * 1.0, 0.012)]
    grid([[(x + q * c, y + q * d, z + s * h) for c, d in way] for q, h in shell], lambda i, j: ring, ring=True)
    dome = [(r * 1.0, 0.010), (r * 0.85, 0.024), (r * 0.6, 0.036), (r * 0.3, 0.043), (0.0005, 0.045)]
    grid([[(x + q * c, y + q * d, z + s * h) for c, d in way] for q, h in dome], lambda i, j: name, ring=True)


def bar(name, y, z, high, deep, half, front, turn=0.10):
    """A bumper: a bent bar across the car."""
    s = 1 if front else -1
    rows = []
    n = 16
    cut = [(-0.5, 0.0), (-0.5, 0.75), (-0.30, 1.0), (0.30, 1.0), (0.5, 0.75), (0.5, 0.0)]
    for k in range(n + 1):
        x = half * (2 * k / n - 1)
        zz = z - s * turn * (abs(x) / half) ** 4
        rows.append([(x, y + high * a, zz + s * deep * b) for a, b in cut])
    if front:
        rows = rows[::-1]
    grid(rows if not front else rows, lambda i, j: name)
    for r, first in ((rows[0], True), (rows[-1], False)):
        flat(name, r if first else r[::-1])


def details():
    zf, zr = FRONT + 0.0, REAR - 0.0
    for x in (0.50, -0.50):
        lamp('Headlight', x, 0.535, zf - 0.012, 0.085, True)
        lamp('Taillight', x, 0.60, zr + 0.012, 0.052, False)
        lamp('Brakelight', x * 0.70, 0.60, zr + 0.012, 0.040, False)
    bar('Chrome', 0.385, zf - 0.005, 0.07, 0.07, 0.655, True, 0.05)
    bar('Chrome', 0.44, zr + 0.005, 0.07, 0.07, 0.675, False, 0.05)
    z = zf + 0.004
    flat('Grille', [(-0.36, 0.44, z), (0.36, 0.44, z), (0.36, 0.61, z), (-0.36, 0.61, z)], [(0, 1), (1, 1), (1, 0), (0, 0)])
    # the number on both doors: a round piece of the side, a hair further out
    def door(z, y):
        q = side(z)
        for (xa, ya), (xb, yb) in zip(q, q[1:]):
            if ya <= y <= yb:
                return xa + (xb - xa) * (y - ya) / (yb - ya)
        return q[2][0]
    turns = 32
    for s in (1, -1):
        rows, places = [], []
        for r in (0.175, 0.13, 0.08, 0.03, 0.0005):
            way = [(math.cos(2 * math.pi * k / turns), math.sin(2 * math.pi * k / turns)) for k in range(turns)]
            rows.append([(s * door(-0.14 - s * r * c, 0.585 + r * d), 0.585 + r * d, -0.14 - s * r * c) for c, d in way])
            places.append([(0.5 + 0.5 * r / 0.175 * c, 0.5 - 0.5 * r / 0.175 * d) for c, d in way])
        grid(rows, lambda i, j: 'Number', ring=True, out=0.004, uv=lambda i, j: places[i][j])
    # mirrors
    for s in (1, -1):
        grid([[(s * 0.735 + s * 0.030 * a, 0.90 + 0.045 * b, 0.42 + 0.02 * c) for a, b, c in
               [(math.cos(t) * r, math.sin(t) * r, 0) for t in [2 * math.pi * k / 14 for k in range(14)][::1]]] for r in (0.02, 0.9, 1.0)], lambda i, j: 'Chrome', ring=True)


# --- another size ---------------------------------------------------------------------------------------------------------------
SIZES = {'axles': 2 * AXLE, 'wheel': WHEEL_Y, 'width': 1.63, 'height': 1.27}
BELT, MIDDLE = 0.815, AXLE - ARCH - 0.07      # above: the cabin; between: the piece of the car that gets shorter or longer


def fitted(axles, wheel, width, height):
    """Turns a place and a normal of the car above into those of a car of another size. The arches stay round."""
    k, x = wheel / WHEEL_Y, width / SIZES['width']
    mid = 1 + (axles / 2 - k * AXLE) / (k * MIDDLE)
    up = (height - k * BELT) / (SIZES['height'] - BELT) / k
    if mid < 0.3 or up < 0.3:
        sys.exit('These sizes do not go together.')

    def place(p):
        y, z = p[1], p[2]
        far = max(abs(z) - MIDDLE, 0.0)
        return p[0] * x, k * (y if y < BELT else BELT + (y - BELT) * up), math.copysign(k * ((abs(z) - far) * mid + far), z)

    def normal(p, n):
        return unit((n[0] / x, n[1] / (k * (1 if p[1] < BELT else up)), n[2] / (k * (mid if abs(p[2]) < MIDDLE else 1))))
    return place, normal


# --- pictures ------------------------------------------------------------------------------------------------------------------------
DIGITS = {'4': ('...##', '..###', '.#.##', '#..##', '#####', '...##', '...##'), '2': ('.###.', '#...#', '....#', '..##.', '.#...', '#....', '#####')}


def png(w, h, pixel):
    raw = b''.join(b'\0' + b''.join(bytes(pixel(x, y)) for x in range(w)) for y in range(h))
    part = lambda t, b: struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
    return b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + part(b'IDAT', zlib.compress(raw, 9)) + part(b'IEND', b'')


def grille(x, y):
    edge = min(x, 127 - x, y, 31 - y)
    if edge < 2:
        return 190, 190, 196
    return (120, 122, 128) if y % 6 < 2 else (14, 14, 16)


def number(x, y):
    if math.hypot(x - 63.5, y - 63.5) > 57:
        return 20, 20, 24
    for k, c in enumerate('42'):
        a, b = (x - 27 - 40 * k) // 7, (y - 36) // 8
        if 0 <= a < 5 and 0 <= b < 7 and DIGITS[c][b][a] == '#':
            return 20, 20, 24
    return 240, 236, 224


def write(path, **sizes):
    lower_body()
    cabin()
    details()
    axle, wheel, beside = AXLE, 0.295, 0.665
    if sizes:
        sizes = dict(SIZES, **sizes)
        place, normal = fitted(**sizes)
        for name, (P, N, T, I) in parts.items():
            N[:] = [normal(p, n) for p, n in zip(P, N)]
            P[:] = [place(p) for p in P]
        axle, wheel, beside = sizes['axles'] / 2, sizes['wheel'], beside * sizes['width'] / SIZES['width']
    data, views, access, prims, mats = bytearray(), [], [], [], []

    def view(b):
        data.extend(bytes(-len(data) % 4))
        views.append({'buffer': 0, 'byteOffset': len(data), 'byteLength': len(b)})
        data.extend(b)
        return len(views) - 1

    def numbers(rows, kind, code, form, limits=False):
        flat_ = [v for r in rows for v in r] if kind != 'SCALAR' else rows
        a = {'bufferView': view(struct.pack('<%d%s' % (len(flat_), form), *flat_)), 'componentType': code, 'count': len(rows), 'type': kind}
        if limits:
            a['min'], a['max'] = [min(r[i] for r in rows) for i in range(3)], [max(r[i] for r in rows) for i in range(3)]
        access.append(a)
        return len(access) - 1
    for name, (P, N, T, I) in parts.items():
        colour, clear, metal, rough, picture = COLOURS[name]
        m = {'name': name, 'pbrMetallicRoughness': {'baseColorFactor': list(colour) + [clear], 'metallicFactor': metal, 'roughnessFactor': rough}}
        if clear < 1:
            m['alphaMode'] = 'BLEND'
        att = {'POSITION': numbers([[round(v, 5) for v in p] for p in P], 'VEC3', 5126, 'f', True), 'NORMAL': numbers([[round(v, 5) for v in p] for p in N], 'VEC3', 5126, 'f')}
        if picture is not None:
            m['pbrMetallicRoughness']['baseColorTexture'] = {'index': picture}
            att['TEXCOORD_0'] = numbers(T, 'VEC2', 5126, 'f')
        prims.append({'attributes': att, 'indices': numbers(I, 'SCALAR', 5125, 'I'), 'material': len(mats)})
        mats.append(m)
    # four plain wheels to see the car whole in a 3D program: the converter leaves out whatever is called a wheel
    n, r, half = 32, wheel, 0.085
    P = [[x, r * math.sin(2 * math.pi * k / n), r * math.cos(2 * math.pi * k / n)] for x in (-half, half) for k in range(n)]
    I = [v for k in range(n) for v in (k, k + n, (k + 1) % n, (k + 1) % n, k + n, (k + 1) % n + n)]
    I += [v for k in range(1, n - 1) for v in (0, k, k + 1, n, n + k + 1, n + k)]
    mats.append({'name': 'Wheel', 'pbrMetallicRoughness': {'baseColorFactor': [0.02, 0.02, 0.02, 1.0], 'metallicFactor': 0.0, 'roughnessFactor': 0.9}})
    tyre = {'name': 'Wheel', 'primitives': [{'attributes': {'POSITION': numbers(P, 'VEC3', 5126, 'f', True)}, 'indices': numbers(I, 'SCALAR', 5125, 'I'), 'material': len(mats) - 1}]}
    nodes = [{'name': 'Body', 'mesh': 0}] + [{'name': 'Wheel ' + a + b, 'mesh': 1, 'translation': [x, wheel, z]}
                                             for a, z in (('front ', axle), ('rear ', -axle)) for b, x in (('left', beside), ('right', -beside))]
    images = [{'bufferView': view(png(128, 32, grille)), 'mimeType': 'image/png'}, {'bufferView': view(png(128, 128, number)), 'mimeType': 'image/png'}]
    data.extend(bytes(-len(data) % 4))
    j = json.dumps({'asset': {'version': '2.0', 'generator': 'car_example.py'}, 'scene': 0, 'scenes': [{'nodes': [0, 1, 2, 3, 4]}], 'nodes': nodes,
                    'meshes': [{'name': 'Body', 'primitives': prims}, tyre], 'materials': mats, 'textures': [{'source': 0}, {'source': 1}], 'images': images,
                    'accessors': access, 'bufferViews': views, 'buffers': [{'byteLength': len(data)}]}, separators=(',', ':')).encode()
    j += b' ' * (-len(j) % 4)
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(data)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(data), b'BIN\0') + data)


if __name__ == '__main__':
    a = sys.argv[1:]
    try:
        more = {a[i][2:]: float(a[i + 1]) for i in range(1, len(a), 2)}
        ok = bool(a) and not a[0].startswith('-') and set(more) <= set(SIZES) and all(0.1 < v < 9 for v in more.values())
    except (IndexError, ValueError):
        ok = False
    if not ok:
        sys.exit(__doc__)
    write(a[0], **more)
