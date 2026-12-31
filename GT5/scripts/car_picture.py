#!/usr/bin/env python3
"""The small picture of an own car for the menus, drawn from its body.glb when its folder has no thumb.png.

    car_picture.py <body.glb> <where to write the PNG> [<the donor's car/race file> <the file of the car the converter builds on> [<axles,tracks>]]

192 x 108, see-through round the car, seen from the front left like the game's own. The wheels stand where the car's stand (car_model.py's
--wheels, its own, the donor's); without the two files there are none. The body is read by car_model.py. Needs nothing but Python.
"""
import math
import os
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import car_model  # noqa: E402

W, H, FINE = 192, 108, 4                # FINE x FINE points of the drawing make one of the picture
METRE, FAR, FLOOR = 31.0, 9.0, 88       # points of the picture to a metre as in the game's pictures; metres to the eye; the ground's line
TURN, DOWN = math.radians(36), math.radians(7)
LIGHT = (-0.42, 0.72, 0.55)             # right, up, to the eye
# what is not painted in the material's own colour, and how much of the light comes back in one spot
LOOK = {'glass': ((0.012, 0.016, 0.02), 0.5), 'mirror': ((0.42, 0.43, 0.45), 0.7), 'paint': (None, 0.35), 'smooth': (None, 0.2),
        'headlight': ((0.75, 0.75, 0.7), 0.5), 'taillight': ((0.45, 0.012, 0.012), 0.3), 'brakelight': ((0.45, 0.012, 0.012), 0.3), 'matt': (None, 0.0)}


def wheels_of(donor, base, place):
    """(x of the outer side, height of the middle, z, radius, width) of the four wheels, the ground at 0."""
    with open(donor, 'rb') as a, open(base, 'rb') as b:
        d = car_model.Donor(car_model.Model(a.read(), 'the donor'), car_model.Model(b.read(), 'the base'))
    d.stand(place)
    return [(hi[0] if right else lo[0], (hi[2] - lo[2]) / 2, (lo[2] + hi[2]) / 2, (hi[2] - lo[2]) / 2, max(hi[0] - lo[0], 0.1)) for (right, _), (_, lo, hi) in d.wheels().items()]


def wheel(x, y, z, r, w):
    """A tyre and its rim as (colour, spot, triangles)."""
    s, tyre, rim, n = 1 if x > 0 else -1, [], [], 28
    ring = [(math.cos(2 * math.pi * i / n), math.sin(2 * math.pi * i / n)) for i in range(n + 1)]
    at = lambda k, c, dx=0.0: (x - s * dx, y + k * r * c[1], z + k * r * c[0])
    side = (float(s), 0.0, 0.0)
    for a, b in zip(ring, ring[1:]):
        na, nb = (0.0, a[1], a[0]), (0.0, b[1], b[0])
        for q in ((at(1, a), at(1, b), at(1, b, w)), (at(1, a), at(1, b, w), at(1, a, w))):
            tyre.append(tuple((p, m, (0.0, 0.0)) for p, m in zip(q, (na, nb, nb))))
        for q in ((at(1, a), at(1, b), at(0.64, b)), (at(1, a), at(0.64, b), at(0.64, a))):
            tyre.append(tuple((p, side, (0.0, 0.0)) for p in q))
        rim.append(tuple((p, side, (0.0, 0.0)) for p in ((x - s * 0.03, y, z), at(0.64, a, 0.01), at(0.64, b, 0.01))))
    return [((0.008, 0.008, 0.009), 0.0, tyre), ((0.3, 0.3, 0.31), 0.3, rim)]


def draw(things):
    """things: (colour, spot, triangles, picture or None). The picture's bytes, R G B A."""
    w, h, sw, sd = W * FINE, H * FINE, math.sin(TURN), math.cos(TURN)
    sp, cp = math.sin(DOWN), math.cos(DOWN)
    # the picture's axes in the car's: the front is -z and looks to the left and to the eye
    right = (-sd, 0.0, sw)
    eye = (-sw * cp, sp, -sd * cp)
    up = (sw * sp, cp, sd * sp)
    dot = lambda a, b: a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
    wide = [dot(p[0], right) for t in things for q in t[2] for p in q]
    scale = min(METRE, 170 / max(max(wide) - min(wide), 0.1)) * FINE
    middle = (max(wide) + min(wide)) / 2
    ln = math.sqrt(dot(LIGHT, LIGHT))
    light = tuple(v / ln for v in LIGHT)
    half = (light[0], light[1], light[2] + 1)
    hn = math.sqrt(dot(half, half))
    half = tuple(v / hn for v in half)
    depth, shown = [-1e9] * (w * h), [None] * (w * h)
    for colour, spot, tris, tex in things:
        for tri in tris:
            c = []
            for p, n, t in tri:
                d = dot(p, eye)
                k = FAR / (FAR - d) * scale
                c.append((w / 2 + (dot(p, right) - middle) * k, FLOOR * FINE - dot(p, up) * k, d, (dot(n, right), dot(n, up), dot(n, eye)), t))
            (ax, ay, ad, an, at), (bx, by, bd, bn, bt), (cx, cy, cd, cn, ct) = c
            area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
            if abs(area) < 1e-9:
                continue
            x0, x1 = max(int(min(ax, bx, cx)), 0), min(int(max(ax, bx, cx)) + 1, w - 1)
            for y in range(max(int(min(ay, by, cy)), 0), min(int(max(ay, by, cy)) + 1, h - 1) + 1):
                py = y + 0.5
                for x in range(x0, x1 + 1):
                    px = x + 0.5
                    u = ((bx - px) * (cy - py) - (cx - px) * (by - py)) / area
                    v = ((cx - px) * (ay - py) - (ax - px) * (cy - py)) / area
                    q = 1 - u - v
                    if u < 0 or v < 0 or q < 0:
                        continue
                    z, i = u * ad + v * bd + q * cd, y * w + x
                    if z <= depth[i]:
                        continue
                    n = [u * an[k] + v * bn[k] + q * cn[k] for k in range(3)]
                    s = math.sqrt(dot(n, n)) or 1.0
                    if n[2] < 0:
                        s = -s
                    n = [k / s for k in n]
                    base = colour
                    if tex:
                        size, px4 = tex
                        o = (int((v * bt[1] + u * at[1] + q * ct[1]) % 1.0 * size) % size * size + int((u * at[0] + v * bt[0] + q * ct[0]) % 1.0 * size) % size) * 4
                        base = [m * (px4[o + 2 - k] / 255) ** 2.2 for k, m in enumerate(colour[:3])]
                    lit = 0.22 + 0.18 * (n[1] + 1) / 2 + 0.85 * max(dot(n, light), 0.0)
                    glint = spot * max(dot(n, half), 0.0) ** 40 + spot * 0.12 * (1 - n[2]) ** 3
                    depth[i], shown[i] = z, [k * lit + glint for k in base[:3]]
    out, screen = bytearray(W * H * 4), car_model.to_screen
    for y in range(H):
        for x in range(W):
            some = [p for j in range(FINE) for p in shown[(y * FINE + j) * w + x * FINE:(y * FINE + j) * w + x * FINE + FINE] if p]
            if some:
                o = (y * W + x) * 4
                for k in range(3):
                    out[o + k] = min(max(int(screen(min(sum(p[k] for p in some) / len(some), 1.0)) + 0.5), 0), 255)
                out[o + 3] = 255 * len(some) // (FINE * FINE)
    return bytes(out)


def png(px):
    part = lambda name, d: struct.pack('>I', len(d)) + name + d + struct.pack('>I', zlib.crc32(name + d))
    rows = b''.join(b'\0' + px[y * W * 4:(y + 1) * W * 4] for y in range(H))
    return b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', W, H, 8, 6, 0, 0, 0)) + part(b'IDAT', zlib.compress(rows, 9)) + part(b'IEND', b'')


def main(argv):
    if len(argv) not in (2, 4, 5):
        print(__doc__)
        return 2
    with open(argv[0], 'rb') as f:
        mats, pictures, _, _, stand = car_model.read_body(f.read())
    small = {k: (256, car_model.Picture(v, 'no. %d of body.glb' % (k + 1)).levels(256, 256)[0][2]) for k, v in pictures.items()}
    things = []
    for m in mats:
        colour, spot = LOOK[m.kind]
        things.append((colour or m.colour, spot, m.points, None if colour or m.picture is None else small[m.picture]))
    if len(argv) > 2:
        for w in wheels_of(argv[2], argv[3], car_model.places(stand, car_model.given_of(argv[4]) if len(argv) > 4 else None)):
            things += [(c, s, t, None) for c, s, t in wheel(*w)]
    data = png(draw(things))
    with open(argv[1] + '.new', 'wb') as f:
        f.write(data)
    os.replace(argv[1] + '.new', argv[1])
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except (car_model.Bad, OSError) as e:
        print(e)
        sys.exit(1)
