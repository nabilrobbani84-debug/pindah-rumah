"""Definisi aset dunia PINDAH RUMAH. Ukurannya mengikuti PRSimCore (CarryTuning dan ItemDef) supaya yang terlihat sama
dengan yang disimulasikan. Pivot: dasar tengah, kecuali bagian rumah yang memakai titik acuan simulasi rumah.
"""
from __future__ import annotations

import math
import random

from geometry import Asset, Part, blade, box, ellipsoid, lathe, prism, segments, tube

WOOD, WOOD_LIGHT, BAMBOO, THATCH = "M_KayuTua", "M_KayuPapan", "M_Bambu", "M_Rumbia"
CLAY, METAL, CLOTH, LEAF, BARK, STONE = "M_TanahLiat", "M_Logam", "M_Kain", "M_Daun", "M_BatangKelapa", "M_Batu"
FEATHER, DOWN, BEAK, HIDE = "M_Bulu", "M_BuluBebek", "M_Paruh", "M_KulitKerbau"

# Dari PRSim::CarryTuning
HX, HY, FLOOR_Z, GRIP_Z, POST_Z = 3.0, 2.0, -0.6, -0.8, -1.75
EAVE = FLOOR_Z + 1.85
RIDGE = EAVE + 1.85


def _bevel(detail: int, size: float) -> float:
    return size if detail >= 2 else 0.0


def planks(material: str, x0: float, x1: float, y0: float, y1: float, z: float, thick: float, count: int, detail: int) -> list[Part]:
    """Papan berjajar sepanjang Y, dengan celah kecil; LOD rendah memakai satu lembar."""
    if detail == 0:
        return [box(material, ((x0 + x1) / 2, (y0 + y1) / 2, z), (x1 - x0, y1 - y0, thick))]
    width = (x1 - x0) / count
    return [box(material, (x0 + width * (i + 0.5), (y0 + y1) / 2, z), (width - 0.012, y1 - y0, thick), _bevel(detail, 0.006)) for i in range(count)]


def wall(x0: float, x1: float, y: float, z0: float, z1: float, detail: int, along_x: bool = True) -> list[Part]:
    """Dinding papan tegak di bidang XZ (atau YZ bila along_x=False)."""
    count = max(1, round((x1 - x0) / 0.24)) if detail > 0 else 1
    width = (x1 - x0) / count
    parts = []
    for i in range(count):
        a = x0 + width * (i + 0.5)
        depth = 0.045 if i % 2 == 0 or detail == 0 else 0.032
        size = (width - (0.004 if detail else 0.0), depth, z1 - z0)
        center = (a, y, (z0 + z1) / 2)
        if not along_x:
            size, center = (size[1], size[0], size[2]), (center[1], center[0], center[2])
        parts.append(box(WOOD_LIGHT, center, size, _bevel(detail, 0.005)))
    return parts


def house_posts(detail: int) -> Asset:
    """SM_Rumah_Tiang: enam tiang, balok lantai, dan balok usungan bambu."""
    parts, hulls, sides = [], [], segments(detail)
    for x in (HX - 0.4, 0.0, -(HX - 0.4)):
        for y in (-(HY - 0.3), HY - 0.3):
            parts.append(lathe(WOOD, [(0.115, POST_Z), (0.115, POST_Z + 0.10), (0.085, POST_Z + 0.16), (0.08, EAVE + 0.1)], sides, (x, y, 0)))
            hulls.append(box("UCX", (x, y, (POST_Z + EAVE) / 2), (0.2, 0.2, EAVE - POST_Z)))
    for y in (-(HY - 0.3), 0.0, HY - 0.3):
        parts.append(box(WOOD, (0, y, FLOOR_Z - 0.13), (2 * HX, 0.11, 0.14), _bevel(detail, 0.01)))
    radius = [0.055] * 2
    for s in (-1, 1):
        parts.append(tube(BAMBOO, [(-HX - 0.45, s * (HY + 0.3), GRIP_Z), (HX + 0.45, s * (HY + 0.3), GRIP_Z)], radius, sides))
        parts.append(tube(BAMBOO, [(s * (HX + 0.3), -HY - 0.45, GRIP_Z - 0.09), (s * (HX + 0.3), HY + 0.45, GRIP_Z - 0.09)], radius, sides))
    for x in (-2.0, 0.0, 2.0):
        parts.append(tube(BAMBOO, [(x, -HY - 0.35, GRIP_Z + 0.09), (x, HY + 0.35, GRIP_Z + 0.09)], radius, sides))
    return Asset("SM_Rumah_Tiang", parts, hulls)


def house_body(detail: int) -> Asset:
    """SM_Rumah_Badan: lantai papan dan dinding dengan bukaan pintu serta jendela."""
    parts = planks(WOOD_LIGHT, -HX, HX, -HY, HY, FLOOR_Z - 0.035, 0.05, 20, detail)
    low, sill, head, top = FLOOR_Z - 0.05, FLOOR_Z + 0.64, FLOOR_Z + 1.55, EAVE
    ex, ey = HX - 0.001, HY - 0.001  # ujung dinding sedikit di dalam tepi lantai, supaya bidangnya tidak berimpit
    piers = [(-ex, -2.225), (-1.325, -0.575), (0.575, 1.325), (2.225, ex)]
    for y in (-(HY - 0.03), HY - 0.03):
        parts += wall(-ex, ex, y, low, sill, detail) + wall(-ex, ex, y, head, top, detail)
        for a, b in piers:
            parts += wall(a, b, y, sill, head, detail)
    short = top - 0.003
    parts += wall(-ey, ey, -(HX - 0.03), low + 0.003, short, detail, along_x=False)
    for a, b in ((-ey, -0.45), (0.45, ey)):
        parts += wall(a, b, HX - 0.03, low + 0.003, short, detail, along_x=False)
    parts += wall(-0.45, 0.45, HX - 0.03, head + 0.1, short, detail, along_x=False)
    hull = [box("UCX", (0, 0, FLOOR_Z - 0.035), (2 * HX, 2 * HY, 0.05))]
    hull += [box("UCX", (0, s * (HY - 0.03), (low + top) / 2), (2 * HX, 0.06, top - low)) for s in (-1, 1)]
    hull += [box("UCX", (-(HX - 0.03), 0, (low + top) / 2), (0.06, 2 * HY, top - low))]
    return Asset("SM_Rumah_Badan", parts, hull)


def house_roof(detail: int) -> Asset:
    """SM_Rumah_Atap: atap pelana rumbia dan timpalaja bersusun tiga."""
    ox, oy, slope = HX + 0.45, HY + 0.45, (RIDGE - EAVE) / (HY + 0.45)
    parts, rows = [], {0: 1, 1: 3, 2: 7, 3: 14}[min(detail, 3)]
    for s in (-1, 1):
        for i in range(rows):
            # Baris rumbia saling menindih dari bawah ke atas.
            y0, y1 = oy * (1 - i / rows), oy * (1 - (i + 1) / rows)
            z0, z1 = EAVE + (oy - y0) * slope, EAVE + (oy - y1) * slope
            lip = 0.05 if rows > 1 else 0.0
            outline = [(s * y0, z0 - 0.02), (s * y0, z0 + 0.06 + lip), (s * y1, z1 + 0.06), (s * y1, z1 - 0.02)]
            parts.append(prism(THATCH, outline if s > 0 else outline[::-1], -ox, ox))
    parts.append(tube(BAMBOO, [(-ox - 0.05, 0, RIDGE + 0.08), (ox + 0.05, 0, RIDGE + 0.08)], [0.07, 0.07], segments(detail)))
    for s in (-1, 1):
        for tier in range(3):
            z0 = EAVE + 0.58 * tier
            z1 = z0 + 0.61  # menindih susunan di atasnya, jadi tidak ada celah tembus cahaya
            half0, half1 = ((RIDGE - z) / slope * 0.94 for z in (z0, z1))
            x = s * (ox - 0.22 + 0.06 * tier)
            parts.append(prism(WOOD_LIGHT, [(-half0, z0), (half0, z0), (half1, z1), (-half1, z1)], min(x, x - s * 0.04), max(x, x - s * 0.04)))
    hull = [prism("UCX", [(-oy, EAVE), (oy, EAVE), (0.0, RIDGE + 0.1)], -ox, ox)]
    return Asset("SM_Rumah_Atap", parts, hull)


def _scroll(material: str, center: tuple, radius: float, turns: float, start: float, hand: int, thick: float, detail: int, plane: str = "yz") -> Part:
    """Sulur: batang yang menggulung ke dalam di bidang YZ (muka rumah) atau XZ (samping rumah)."""
    steps, path, radii = 9 + 4 * detail, [], []
    for i in range(steps + 1):
        t = i / steps
        a, r = start + hand * 2 * math.pi * turns * t, radius * (1 - 0.82 * t)
        u, w = r * math.cos(a), r * math.sin(a)
        path.append((center[0], center[1] + u, center[2] + w) if plane == "yz" else (center[0] + u, center[1], center[2] + w))
        radii.append(thick * (1 - 0.6 * t))
    return tube(material, path, radii, 4 if detail < 3 else 6)


def house_carving(detail: int) -> Asset:
    """SM_Rumah_Ukiran: anjong di ujung bubungan, lisplang bersulur, renda tepi atap, dan bunga di timpalaja."""
    parts, ox, oy = [], HX + 0.45, HY + 0.45
    slope = (RIDGE - EAVE) / oy
    for e in (-1, 1):
        face = e * (ox + 0.03)
        for s in (-1, 1):
            a, b = s * (oy + 0.06), s * 0.004
            za, zb = EAVE - 0.06, RIDGE - 0.004 * slope - 0.015
            outline = [(a, za - 0.1), (a, za + 0.09), (b, zb + 0.09), (b, zb - 0.1)]
            shift = 0.0 if s > 0 else 0.004
            parts.append(prism(WOOD, outline if s > 0 else outline[::-1], min(face, face + e * (0.045 - shift)), max(face, face + e * (0.045 - shift))))
            count = (0, 4, 8, 11)[min(detail, 3)]
            for i in range(count):
                t = (i + 0.6) / (count + 0.4)
                y, z = s * oy * (1 - t), EAVE - 0.06 + (RIDGE - EAVE) * t
                parts.append(_scroll(WOOD_LIGHT, (face + e * 0.055, y, z), 0.085, 1.35, math.atan2(slope, -s) + (math.pi if i % 2 else 0), s if i % 2 else -s, 0.017, detail - 1))
            # Ujung bawah lisplang menggulung ke luar.
            parts.append(_scroll(WOOD, (face + e * 0.022, s * (oy + 0.17), EAVE - 0.05), 0.15, 1.15, math.pi if s > 0 else 0.0, s, 0.034, detail))
        # Anjong: kepala naga yang disederhanakan menjadi sulur bertanduk, tanda bangsawan pada rumah Bugis.
        steps = 5 + 4 * detail
        path = [(0.0, 0.02), (0.22, 0.06), (0.42, 0.2), (0.5, 0.44), (0.42, 0.68), (0.24, 0.76), (0.12, 0.64), (0.18, 0.52), (0.27, 0.55)]
        spine, radii = [], []
        for i in range(steps + 1):
            f = i / steps * (len(path) - 1)
            k = min(int(f), len(path) - 2)
            p = [path[max(0, min(len(path) - 1, k + d))] for d in (-1, 0, 1, 2)]
            t = f - k
            u, w = (0.5 * (2 * p[1][c] + (p[2][c] - p[0][c]) * t + (2 * p[0][c] - 5 * p[1][c] + 4 * p[2][c] - p[3][c]) * t * t + (3 * p[1][c] - p[0][c] - 3 * p[2][c] + p[3][c]) * t ** 3) for c in (0, 1))
            spine.append((e * (ox - 0.12 + u), 0.0, RIDGE + 0.1 + w))
            radii.append(0.072 * (1 - 0.72 * (i / steps)))
        parts.append(tube(WOOD, spine, radii, segments(detail, 4)))
        if detail:
            for k in sorted({int((0.28 + 0.36 * i / (3 + detail)) * steps) for i in range(4 + detail)}):
                x, _, z = spine[k]
                parts.append(ellipsoid(WOOD_LIGHT, (x + e * 0.075, 0.0, z + 0.02), (0.13, 0.03, 0.05), detail - 1))
            for s in (-1, 1):
                parts.append(_scroll(WOOD_LIGHT, (e * (ox + 0.12), s * 0.05, RIDGE + 0.3), 0.13, 1.2, math.pi / 2, e, 0.022, detail, "xz"))
        # Bunga parenreng di tiap susunan timpalaja: kelopak dan sepasang sulur.
        for tier in range(3 if detail else 0):
            x, z, size = e * (ox - 0.195 + 0.06 * tier), EAVE + 0.58 * tier + (0.33 if tier < 2 else 0.27), (1.0, 0.82, 0.5)[tier]
            petals = 8 if detail > 1 else 6
            for i in range(petals):
                a = 360 * i / petals
                parts.append(ellipsoid(WOOD, (0, 0, 0.095 * size), (0.03, 0.07 * size, 0.15 * size), detail - 1).moved((x, 0, z), roll=a))
            parts.append(ellipsoid(WOOD_LIGHT, (x + e * 0.012, 0, z), (0.05, 0.085 * size, 0.085 * size), detail - 1))
            for s in (-1, 1):
                for k in range(3 - tier):
                    parts.append(_scroll(WOOD, (x, s * (0.33 + 0.36 * k) * (1 if tier == 0 else 0.92), z - 0.02), 0.15 - 0.012 * k, 1.4, math.pi if s > 0 else 0.0, s if k % 2 else -s, 0.021, detail - 1))
            half = (RIDGE - EAVE - 0.58 * tier) / slope * 0.93
            parts.append(box(WOOD, (e * (ox - 0.205 + 0.06 * tier), 0, EAVE + 0.58 * tier + 0.012), (0.05, 2 * half, 0.075), _bevel(detail, 0.01)))
    # Renda kayu di tepi atap: papan tipis dengan mata ketupat yang menggantung.
    for s in (-1, 1):
        y = s * (oy + 0.035)
        parts.append(box(WOOD, (0, y, EAVE - 0.05), (2 * ox - 0.02, 0.028, 0.085), _bevel(detail, 0.006)))
        count = (0, 13, 31, 43)[min(detail, 3)]
        for i in range(count):
            x = -ox + (i + 0.5) * 2 * ox / count
            parts.append(box(WOOD_LIGHT, (0, 0, 0), (0.098, 0.017, 0.098)).moved((x, y, EAVE - 0.13), pitch=45))
        # Mahkota kecil di atas tiap jendela.
        for x in (-1.775, 0.0, 1.775) if detail else ():
            wide = 1.3 if x == 0.0 else 1.0
            parts.append(box(WOOD, (x, s * (HY + 0.022), FLOOR_Z + 1.6), (wide, 0.05, 0.05), _bevel(detail, 0.008)))
            for k in (-1, 1):
                parts.append(_scroll(WOOD, (x + k * 0.17, s * (HY + 0.018), FLOOR_Z + 1.72), 0.1, 1.3, math.pi if k > 0 else 0.0, k, 0.017, detail - 1, "xz"))
    return Asset("SM_Rumah_Ukiran", parts, [box("UCX", (e * (ox + 0.2), 0, RIDGE + 0.45), (0.6, 0.16, 0.9)) for e in (-1, 1)])


def stairs(detail: int) -> Asset:
    parts = [box(WOOD, (0.0, s * 0.42, 0.62), (1.62, 0.06, 0.12), _bevel(detail, 0.01)).moved((0, 0, 0)) for s in (-1, 1)]
    parts = [Part(p.material, [(x, y, z + x * 0.78) for x, y, z in p.verts], p.faces) for p in parts]
    for i in range(6):
        x = -0.68 + 0.272 * i
        parts.append(box(WOOD_LIGHT, (x, 0, 0.62 + 0.78 * x), (0.22, 0.82, 0.035), _bevel(detail, 0.006)))
    return Asset("SM_Tangga", _grounded(parts), [box("UCX", (0, 0, 0.62), (1.62, 0.9, 1.24))])


def door(detail: int) -> Asset:
    parts = [box(WOOD_LIGHT, (0, -0.36 + 0.18 * i + 0.09 - 0.09, 0.8), (0.03, 0.172, 1.6), _bevel(detail, 0.004)) for i in range(5)] if detail else [box(WOOD_LIGHT, (0, 0, 0.8), (0.03, 0.9, 1.6))]
    parts += [box(WOOD, (0.03, 0, z), (0.03, 0.86, 0.09), _bevel(detail, 0.005)) for z in (0.3, 1.3)]
    return Asset("SM_Pintu", parts, [box("UCX", (0, 0, 0.8), (0.06, 0.9, 1.6))])


def window(detail: int) -> Asset:
    frame = [box(WOOD, (s * 0.425, 0, 0.455), (0.05, 0.06, 0.91), _bevel(detail, 0.005)) for s in (-1, 1)]
    frame += [box(WOOD, (0, 0, z), (0.80, 0.06, 0.05), _bevel(detail, 0.005)) for z in (0.025, 0.885)]
    count = {0: 0, 1: 3}.get(detail, 6)
    bars = [lathe(WOOD_LIGHT, [(0.014, 0.05), (0.022, 0.25), (0.014, 0.45), (0.022, 0.65), (0.014, 0.86)], segments(detail), (-0.36 + 0.72 * i / max(1, count - 1), 0, 0)) for i in range(count)]
    return Asset("SM_Jendela", frame + bars, [box("UCX", (0, 0, 0.455), (0.9, 0.06, 0.91))])


def cabinet(detail: int) -> Asset:
    parts = [box(WOOD, (0, 0, 0.9), (0.40, 1.0, 1.72), _bevel(detail, 0.012)), box(WOOD, (0, 0, 1.78), (0.44, 1.0, 0.04), _bevel(detail, 0.01)), box(WOOD, (0, 0, 0.02), (0.44, 1.0, 0.04))]
    for s in (-1, 1):
        parts.append(box(WOOD_LIGHT, (0.205, s * 0.235, 0.92), (0.022, 0.43, 1.5), _bevel(detail, 0.006)))
        if detail:
            parts.append(ellipsoid(METAL, (0.225, s * 0.05, 0.95), (0.028, 0.03, 0.03), detail - 1))
    return Asset("SM_Lemari", parts, [box("UCX", (0, 0, 0.9), (0.44, 1.0, 1.8))])


def stove(detail: int) -> Asset:
    sides = segments(detail)
    parts = [box(CLAY, (0, 0, 0.26), (0.44, 0.44, 0.52), _bevel(detail, 0.03)), box(WOOD, (0.20, 0, 0.12), (0.06, 0.2, 0.16))]
    parts.append(lathe(METAL, [(0.06, 0.52), (0.15, 0.56), (0.19, 0.64), (0.20, 0.66), (0.20, 0.68)], sides))
    return Asset("SM_Kompor", parts, [box("UCX", (0, 0, 0.34), (0.44, 0.44, 0.68))])


def table(detail: int) -> Asset:
    parts = planks(WOOD_LIGHT, -0.55, 0.55, -0.40, 0.40, 0.70, 0.04, 6, detail)
    parts += [box(WOOD, (sx * 0.49, sy * 0.34, 0.34), (0.055, 0.055, 0.68), _bevel(detail, 0.006)) for sx in (-1, 1) for sy in (-1, 1)]
    parts += [box(WOOD, (0, s * 0.34, 0.63), (0.93, 0.03, 0.09)) for s in (-1, 1)]
    return Asset("SM_Meja", parts, [box("UCX", (0, 0, 0.36), (1.1, 0.8, 0.72))])


def chair(detail: int) -> Asset:
    parts = [box(WOOD_LIGHT, (0, 0, 0.42), (0.40, 0.40, 0.035), _bevel(detail, 0.008))]
    parts += [box(WOOD, (0.17, s * 0.17, 0.20), (0.04, 0.04, 0.40), _bevel(detail, 0.004)) for s in (-1, 1)]
    parts += [box(WOOD, (-0.175, s * 0.17, 0.45), (0.045, 0.045, 0.90), _bevel(detail, 0.004)) for s in (-1, 1)]
    parts += [box(WOOD_LIGHT, (-0.175, 0, z), (0.025, 0.30, 0.07), _bevel(detail, 0.004)) for z in ((0.85,) if detail == 0 else (0.55, 0.70, 0.85))]
    return Asset("SM_Kursi", parts, [box("UCX", (0, 0, 0.22), (0.4, 0.4, 0.44)), box("UCX", (-0.175, 0, 0.67), (0.05, 0.4, 0.46))])


def utensils(detail: int) -> Asset:
    sides = segments(detail)
    parts = [lathe(METAL, [(0.17, 0.0), (0.19, 0.02), (0.20, 0.20), (0.20, 0.22)], sides), lathe(METAL, [(0.20, 0.22), (0.12, 0.27), (0.02, 0.28)], sides)]
    parts.append(ellipsoid(METAL, (0, 0, 0.30), (0.05, 0.05, 0.035), detail))
    if detail:
        parts.append(tube(WOOD, [(0.10, 0.08, 0.27), (0.14, 0.12, 0.36)], [0.010, 0.012], 6))
    return Asset("SM_AlatDapur", parts, [lathe("UCX", [(0.20, 0.0), (0.20, 0.36)], 8)])


def jar(detail: int) -> Asset:
    profile = [(0.07, 0.0), (0.11, 0.05), (0.155, 0.28), (0.15, 0.45), (0.09, 0.62), (0.075, 0.68), (0.10, 0.76)]
    return Asset("SM_Tempayan", [lathe(CLAY, profile if detail else profile[::2] , segments(detail, 8))], [lathe("UCX", [(0.10, 0.0), (0.16, 0.3), (0.10, 0.76)], 8)])


def photo(detail: int) -> Asset:
    parts = [box(WOOD, (0, 0, 0.30), (0.03, 0.50, 0.60), _bevel(detail, 0.008)), box(CLOTH, (0.016, 0, 0.30), (0.008, 0.40, 0.50))]
    parts.append(box(WOOD, (-0.10, 0, 0.16), (0.16, 0.04, 0.02)))
    return Asset("SM_FotoKeluarga", parts, [box("UCX", (0, 0, 0.3), (0.24, 0.5, 0.6))])


def palm(detail: int) -> Asset:
    rng, sides = random.Random(4), segments(detail, 5)
    steps = 3 + 3 * detail
    path = [(0.9 * (i / steps) ** 2, 0.25 * (i / steps) ** 2, 8.2 * i / steps) for i in range(steps + 1)]
    radii = [0.20 - 0.10 * (i / steps) + (0.05 if i == 0 else 0.012 * (i % 2)) for i in range(steps + 1)]
    parts, top = [tube(BARK, path, radii, sides)], path[-1]
    fronds, bend = (7, 9, 13, 18)[min(detail, 3)], 2 + 2 * detail
    for i in range(fronds):
        angle, length, lift = 2 * math.pi * i / fronds + rng.uniform(-0.15, 0.15), rng.uniform(2.6, 3.4), rng.uniform(0.3, 1.0)
        spine = [(top[0] + math.cos(angle) * length * t, top[1] + math.sin(angle) * length * t, top[2] + 0.05 + 2.2 * lift * t - 2.9 * t * t) for t in (j / bend for j in range(bend + 1))]
        widths = [0.04 + 0.34 * math.sin(math.pi * min(1.0, 0.12 + 0.88 * j / bend)) for j in range(bend + 1)]
        parts.append(blade(LEAF, spine, widths, 0.012))
    if detail:
        parts += [ellipsoid(LEAF, (top[0] + 0.2 * math.cos(a), top[1] + 0.2 * math.sin(a), top[2] - 0.18), (0.24, 0.24, 0.28), detail - 1) for a in (0.3, 1.8, 3.2, 4.6)]
    return Asset("SM_Kelapa", parts, [tube("UCX", [path[0], path[len(path) // 2]], [0.24, 0.2], 6), tube("UCX", [path[len(path) // 2], path[-1]], [0.2, 0.16], 6)])


def bamboo(detail: int) -> Asset:
    rng, parts = random.Random(9), []
    for _ in range((6, 9, 14, 20)[min(detail, 3)]):
        a, r, height = rng.uniform(0, 2 * math.pi), rng.uniform(0.1, 0.9), rng.uniform(5.5, 8.5)
        base, lean = (r * math.cos(a), r * math.sin(a)), rng.uniform(0.4, 1.4)
        steps = 1 + 2 * detail
        path = [(base[0] + math.cos(a) * lean * (i / steps) ** 2, base[1] + math.sin(a) * lean * (i / steps) ** 2, height * i / steps) for i in range(steps + 1)]
        parts.append(tube(BAMBOO, path, [0.055 - 0.03 * i / steps for i in range(steps + 1)], segments(detail, 4)))
        for _ in range(3 * detail):
            t = rng.uniform(0.5, 0.95)
            p = (base[0] + math.cos(a) * lean * t * t, base[1] + math.sin(a) * lean * t * t, height * t)
            b, size = rng.uniform(0, 2 * math.pi), rng.uniform(0.4, 0.8)
            parts.append(blade(LEAF, [p, (p[0] + math.cos(b) * size * 0.6, p[1] + math.sin(b) * size * 0.6, p[2] + 0.05), (p[0] + math.cos(b) * size, p[1] + math.sin(b) * size, p[2] - 0.15)], [0.02, 0.06, 0.008], 0.004))
    return Asset("SM_RumpunBambu", parts, [lathe("UCX", [(1.0, 0.0), (1.0, 2.5)], 8)])


def bridge(detail: int) -> Asset:
    """SM_JembatanModul: satu modul 4 m selebar LevelMap::kBridgeHalfWidth x 2."""
    half = 3.4
    parts = planks(WOOD_LIGHT, -2.0, 2.0, -half, half, -0.03, 0.06, 11, detail)
    parts += [box(WOOD, (0, y, -0.16), (4.0, 0.16, 0.2), _bevel(detail, 0.015)) for y in (-2.6, 0.0, 2.6)]
    parts += [lathe(WOOD, [(0.10, -2.2), (0.09, 0.85), (0.07, 0.9)], segments(detail), (0, s * (half + 0.05), 0)) for s in (-1, 1)]
    return Asset("SM_JembatanModul", parts, [box("UCX", (0, 0, -0.1), (4.0, 2 * half, 0.2))])


def rock(detail: int) -> Asset:
    rng = random.Random(21)
    base = ellipsoid(STONE, (0, 0, 0.42), (1.3, 1.1, 0.95), detail + 1)
    bumps = [(rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(1.5, 4.0)) for _ in range(5)]
    verts = []
    for x, y, z in base.verts:
        k = 1.0 + 0.045 * sum(math.sin(f * (a * x + b * y + c * z)) for a, b, c, f in bumps)
        verts.append((x * k, y * k, max(0.0, 0.42 + (z - 0.42) * k)))
    return Asset("SM_BatuSungai", [Part(STONE, verts, base.faces)], [lathe("UCX", [(0.5, 0.0), (0.62, 0.4), (0.3, 0.85)], 8)])


def _bird(name: str, body: str, neck: float, scale: float, detail: int, flat_bill: bool = False) -> Asset:
    parts = [ellipsoid(body, (0, 0, 0.25), (0.34, 0.20, 0.22), detail), tube(body, [(0.11, 0, 0.28), (0.17, 0, 0.32 + neck)], [0.065, 0.04], segments(detail, 5))]
    bill = box(BEAK, (0.265, 0, 0.332 + neck), (0.10, 0.065, 0.022), _bevel(detail, 0.007)) if flat_bill else tube(BEAK, [(0.22, 0, 0.345 + neck), (0.29, 0, 0.33 + neck)], [0.022, 0.006], 5)
    parts += [ellipsoid(body, (0.18, 0, 0.35 + neck), (0.12, 0.09, 0.10), detail), bill]
    parts.append(blade(body, [(-0.12, 0, 0.27), (-0.22, 0, 0.36), (-0.27, 0, 0.40)], [0.06, 0.05, 0.02], 0.02))
    for s in (-1, 1):
        parts += [tube(BEAK, [(0.0, s * 0.05, 0.17), (0.0, s * 0.05, 0.015)], [0.012, 0.010], 5), box(BEAK, (0.03, s * 0.05, 0.008), (0.09, 0.05, 0.016))]
        parts.append(ellipsoid(body, (-0.01, s * 0.095, 0.27), (0.24, 0.05, 0.14), detail))
    return Asset(name, [Part(p.material, [(x * scale, y * scale, z * scale) for x, y, z in p.verts], p.faces) for p in parts], [box("UCX", (0.02 * scale, 0, 0.22 * scale), (0.5 * scale, 0.22 * scale, 0.44 * scale))])


def chicken(detail: int) -> Asset:
    asset = _bird("SM_Ayam", FEATHER, 0.02, 1.0, detail)
    asset.parts.append(blade(CLOTH, [(0.14, 0, 0.42), (0.18, 0, 0.455), (0.23, 0, 0.42)], [0.008, 0.012, 0.006], 0.03))
    return asset


def duck(detail: int) -> Asset:
    return _bird("SM_Bebek", DOWN, 0.16, 1.0, detail, flat_bill=True)


def buffalo(detail: int) -> Asset:
    parts = [ellipsoid(HIDE, (0, 0, 1.0), (1.9, 0.85, 0.95), detail), ellipsoid(HIDE, (1.15, 0, 1.15), (0.75, 0.42, 0.45), detail), tube(HIDE, [(0.65, 0, 1.12), (1.0, 0, 1.18)], [0.32, 0.22], segments(detail))]
    parts += [tube(HIDE, [(x, y, 0.75), (x, y, 0.0)], [0.14, 0.10], segments(detail)) for x in (-0.6, 0.55) for y in (-0.24, 0.24)]
    for s in (-1, 1):
        parts.append(tube(STONE, [(1.05, s * 0.16, 1.32), (0.95, s * 0.55, 1.45), (0.70, s * 0.72, 1.58)], [0.06, 0.045, 0.012], segments(detail, 5)))
        parts.append(blade(HIDE, [(1.0, s * 0.18, 1.22), (0.95, s * 0.42, 1.16)], [0.09, 0.03], 0.02))
    parts.append(tube(HIDE, [(-0.92, 0, 1.1), (-1.02, 0, 0.55)], [0.035, 0.02], 5))
    return Asset("SM_Kerbau", parts, [box("UCX", (0, 0, 1.0), (1.9, 0.8, 0.95)), box("UCX", (1.1, 0, 1.15), (0.75, 0.45, 0.5))])


def _grounded(parts: list[Part]) -> list[Part]:
    low = min(v[2] for p in parts for v in p.verts)
    return [p.moved((0, 0, -low)) for p in parts]


ALL = [house_posts, house_body, house_roof, house_carving, stairs, door, window, cabinet, stove, table, chair, utensils, jar, photo, palm, bamboo, bridge, rock, chicken, duck, buffalo]
# Batas segitiga LOD0 (detail 2) per aset; diperiksa test_assets.py.
BUDGET = {"SM_Rumah_Tiang": 3000, "SM_Rumah_Badan": 14000, "SM_Rumah_Atap": 1500, "SM_Rumah_Ukiran": 18000, "SM_Kelapa": 4000, "SM_RumpunBambu": 9000, "SM_JembatanModul": 2500}
DEFAULT_BUDGET = 3000
