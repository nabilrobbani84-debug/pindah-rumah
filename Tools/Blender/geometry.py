"""Geometri aset PINDAH RUMAH dalam Python murni: tidak butuh Blender, jadi bisa diuji di mana saja.

Satuan meter, X depan, Y kanan, Z atas (sama dengan PRSimCore dan Unreal). Setiap bentuk tertutup
dengan permukaan menghadap keluar. `detail` 0..3 menentukan jumlah segmen, dipakai untuk LOD.
"""
from __future__ import annotations

import math
from dataclasses import dataclass, field

Vec = tuple[float, float, float]


@dataclass
class Part:
    material: str
    verts: list[Vec]
    faces: list[tuple[int, ...]]

    def moved(self, offset: Vec, yaw: float = 0.0, pitch: float = 0.0, roll: float = 0.0) -> "Part":
        """Putar (derajat; roll X, pitch Y, yaw Z) lalu geser."""
        cr, sr = math.cos(math.radians(roll)), math.sin(math.radians(roll))
        cp, sp = math.cos(math.radians(pitch)), math.sin(math.radians(pitch))
        cy, sy = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        out = []
        for x, y, z in self.verts:
            y, z = y * cr - z * sr, y * sr + z * cr
            x, z = x * cp + z * sp, -x * sp + z * cp
            x, y = x * cy - y * sy, x * sy + y * cy
            out.append((x + offset[0], y + offset[1], z + offset[2]))
        return Part(self.material, out, self.faces)


@dataclass
class Asset:
    name: str
    parts: list[Part]
    hulls: list[Part] = field(default_factory=list)  # tabrakan cembung (UCX)


def segments(detail: int, base: int = 6) -> int:
    return max(4, base + 4 * detail)


def box(material: str, center: Vec, size: Vec, bevel: float = 0.0) -> Part:
    hx, hy, hz = (s / 2 for s in size)
    b = min(bevel, 0.45 * min(size))
    if b <= 0.0:
        v = [(x, y, z) for z in (-hz, hz) for y in (-hy, hy) for x in (-hx, hx)]
        f = [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)]
        return Part(material, v, f).moved(center)
    # Setiap sudut punya tiga titik, satu per sisi yang bertemu di sana.
    index: dict[tuple[int, int, int, int], int] = {}
    v = []
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                for axis in range(3):
                    p = [sx * (hx - b), sy * (hy - b), sz * (hz - b)]
                    p[axis] = (sx, sy, sz)[axis] * (hx, hy, hz)[axis]
                    index[(sx, sy, sz, axis)] = len(v)
                    v.append(tuple(p))
    f = []

    def add(*corners: tuple[int, int, int, int]) -> None:
        loop = [index[c] for c in corners]
        a, b2, c = (v[i] for i in loop[:3])
        n = _cross(_sub(b2, a), _sub(c, a))
        middle = [sum(v[i][k] for i in loop) / len(loop) for k in range(3)]
        f.append(tuple(loop if sum(n[k] * middle[k] for k in range(3)) > 0 else reversed(loop)))

    for axis in range(3):
        u, w = (axis + 1) % 3, (axis + 2) % 3
        for s in (-1, 1):
            quad = []
            for a, c in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                k = [0, 0, 0]
                k[axis], k[u], k[w] = s, a, c
                quad.append((*k, axis))
            add(*quad)
        for a in (-1, 1):  # pita di rusuk sejajar sumbu ini
            for c in (-1, 1):
                k0, k1 = [0, 0, 0], [0, 0, 0]
                k0[axis], k0[u], k0[w] = -1, a, c
                k1[axis], k1[u], k1[w] = 1, a, c
                add((*k0, u), (*k1, u), (*k1, w), (*k0, w))
    for sx in (-1, 1):
        for sy in (-1, 1):
            for sz in (-1, 1):
                add((sx, sy, sz, 0), (sx, sy, sz, 1), (sx, sy, sz, 2))
    return Part(material, v, f).moved(center)


def lathe(material: str, profile: list[tuple[float, float]], sides: int, center: Vec = (0, 0, 0)) -> Part:
    """Benda putar dari profil (jari-jari, tinggi) bawah ke atas; ujungnya ditutup."""
    v: list[Vec] = []
    for r, z in profile:
        v += [(r * math.cos(2 * math.pi * i / sides), r * math.sin(2 * math.pi * i / sides), z) for i in range(sides)]
    f = []
    for ring in range(len(profile) - 1):
        a, b = ring * sides, (ring + 1) * sides
        f += [(a + i, a + (i + 1) % sides, b + (i + 1) % sides, b + i) for i in range(sides)]
    f.append(tuple(reversed(range(sides))))
    f.append(tuple(range((len(profile) - 1) * sides, len(profile) * sides)))
    return Part(material, v, f).moved(center)


def tube(material: str, path: list[Vec], radii: list[float], sides: int) -> Part:
    """Batang sepanjang jalur, dengan jari-jari per titik."""
    v: list[Vec] = []
    side = None
    for i, p in enumerate(path):
        t = _unit(_sub(path[min(i + 1, len(path) - 1)], path[max(i - 1, 0)]))
        if side is None:
            side = _unit(_cross((0, 0, 1) if abs(t[2]) < 0.9 else (1, 0, 0), t))
        else:
            d = sum(side[k] * t[k] for k in range(3))
            side = _unit(tuple(side[k] - d * t[k] for k in range(3)))
        up = _cross(t, side)
        for s in range(sides):
            a = 2 * math.pi * s / sides
            v.append(tuple(p[k] + radii[i] * (math.cos(a) * side[k] + math.sin(a) * up[k]) for k in range(3)))
    f = []
    for ring in range(len(path) - 1):
        a, b = ring * sides, (ring + 1) * sides
        f += [(a + i, a + (i + 1) % sides, b + (i + 1) % sides, b + i) for i in range(sides)]
    f.append(tuple(reversed(range(sides))))
    f.append(tuple(range((len(path) - 1) * sides, len(path) * sides)))
    return Part(material, v, f)


def ellipsoid(material: str, center: Vec, size: Vec, detail: int) -> Part:
    sides, rings = segments(detail), max(3, 3 + detail)
    profile = [(max(0.02, math.sin(math.pi * i / rings)) / 2, -math.cos(math.pi * i / rings) / 2) for i in range(rings + 1)]
    unit = lathe(material, profile, sides)
    return Part(material, [(x * size[0] + center[0], y * size[1] + center[1], z * size[2] + center[2]) for x, y, z in unit.verts], unit.faces)


def prism(material: str, outline: list[tuple[float, float]], x0: float, x1: float) -> Part:
    """Penampang YZ (berlawanan jarum jam dilihat dari +X) yang ditarik sepanjang X."""
    n = len(outline)
    v = [(x, y, z) for x in (x0, x1) for y, z in outline]
    f = [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)]
    return Part(material, v, [tuple(reversed(range(n))), tuple(range(n, 2 * n)), *f])


def blade(material: str, spine: list[Vec], widths: list[float], thickness: float) -> Part:
    """Pelepah atau daun: pita tipis berpenampang belah ketupat, tertutup."""
    v: list[Vec] = []
    for i, p in enumerate(spine):
        t = _unit(_sub(spine[min(i + 1, len(spine) - 1)], spine[max(i - 1, 0)]))
        side = _unit(_cross((0, 0, 1), t))
        up = _cross(t, side)
        for s, u in ((widths[i], 0.0), (0.0, thickness), (-widths[i], 0.0), (0.0, -thickness)):
            v.append(tuple(p[k] + s * side[k] + u * up[k] for k in range(3)))
    f = []
    for ring in range(len(spine) - 1):
        a, b = ring * 4, (ring + 1) * 4
        f += [(a + i, a + (i + 1) % 4, b + (i + 1) % 4, b + i) for i in range(4)]
    last = (len(spine) - 1) * 4
    return Part(material, v, [*f, (3, 2, 1, 0), (last, last + 1, last + 2, last + 3)])


def triangles(part: Part) -> int:
    return sum(len(face) - 2 for face in part.faces)


def coplanar_overlaps(parts: list[Part], min_area: float = 1e-4) -> list[tuple[int, int, float]]:
    """Pasangan bagian yang bidang luarnya berimpit dan searah, yang akan berkedip (z-fighting) saat digambar."""
    planes: dict[tuple[int, ...], list] = {}
    found: dict[tuple[int, int], float] = {}
    for index, part in enumerate(parts):
        for face in part.faces:
            pts = [part.verts[i] for i in face]
            n = [0.0, 0.0, 0.0]
            for a, b in zip(pts, pts[1:] + pts[:1]):
                n = [n[k] + c for k, c in enumerate(_cross(a, b))]
            n = _unit(n)
            offset = sum(n[k] * pts[0][k] for k in range(3))
            axis = max(range(3), key=lambda k: abs(n[k]))
            flat = [tuple(p[k] for k in range(3) if k != axis) for p in pts]
            key = tuple(round(k * 200) for k in n)
            # Ember tetangga ikut diperiksa supaya pembulatan tidak menyembunyikan pasangan yang berimpit.
            slot = round(offset * 2000)
            for near in (slot - 1, slot, slot + 1):
                for other, other_flat, other_offset, scale in planes.get((*key, near), ()):
                    if other != index and abs(other_offset - offset) < 0.0004:
                        area = _overlap(flat, other_flat) / scale
                        if area > min_area:
                            pair = (other, index)
                            found[pair] = found.get(pair, 0.0) + area
            planes.setdefault((*key, slot), []).append((index, flat, offset, abs(n[axis])))
    return [(a, b, area) for (a, b), area in found.items()]


def _overlap(a: list[tuple[float, float]], b: list[tuple[float, float]]) -> float:
    """Luas irisan dua poligon cembung."""
    if _area(b) < 0:
        b = b[::-1]
    for p, q in zip(b, b[1:] + b[:1]):
        def side(v):
            return (q[0] - p[0]) * (v[1] - p[1]) - (q[1] - p[1]) * (v[0] - p[0])
        out = []
        for u, v in zip(a, a[1:] + a[:1]):
            su, sv = side(u), side(v)
            if su >= 0:
                out.append(u)
            if su * sv < 0:
                t = su / (su - sv)
                out.append((u[0] + t * (v[0] - u[0]), u[1] + t * (v[1] - u[1])))
        a = out
        if len(a) < 3:
            return 0.0
    return abs(_area(a))


def _area(p: list[tuple[float, float]]) -> float:
    return sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(p, p[1:] + p[:1])) / 2


def signed_volume(part: Part) -> float:
    total = 0.0
    for face in part.faces:
        a = part.verts[face[0]]
        for i in range(1, len(face) - 1):
            c = _cross(part.verts[face[i]], part.verts[face[i + 1]])
            total += sum(a[k] * c[k] for k in range(3)) / 6
    return total


def _sub(a, b) -> Vec:
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def _cross(a, b) -> Vec:
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def _unit(a) -> Vec:
    n = math.sqrt(sum(k * k for k in a)) or 1.0
    return (a[0] / n, a[1] / n, a[2] / n)
