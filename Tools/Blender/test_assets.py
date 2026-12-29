#!/usr/bin/env python3
"""Uji geometri aset tanpa Blender: python3 Tools/Blender/test_assets.py"""
import re
import unittest
from collections import Counter
from pathlib import Path

import assets
from geometry import box, coplanar_overlaps, signed_volume, triangles

ROOT = Path(__file__).resolve().parents[2]


def bounds(asset):
    points = [v for part in asset.parts for v in part.verts]
    return [(min(p[k] for p in points), max(p[k] for p in points)) for k in range(3)]


class AssetTests(unittest.TestCase):
    def each(self):
        return [(build(detail), detail) for build in assets.ALL for detail in range(4)]

    def test_parts_are_closed_and_face_outward(self):
        for asset, _ in self.each():
            for part in asset.parts + asset.hulls:
                edges = Counter((face[i], face[(i + 1) % len(face)]) for face in part.faces for i in range(len(face)))
                self.assertTrue(all(count == 1 and edges[(b, a)] == 1 for (a, b), count in edges.items()), f"{asset.name} {part.material} tidak tertutup")
                self.assertGreater(signed_volume(part), 0.0, f"{asset.name} {part.material} menghadap ke dalam")

    def test_triangle_budget_and_lods(self):
        for build in assets.ALL:
            counts = [sum(triangles(p) for p in build(d).parts) for d in range(4)]
            name = build(0).name
            with self.subTest(asset=name):
                # Aset kecil boleh punya LOD terendah yang sama; build_assets.py melewatkan LOD kembar.
                self.assertTrue(counts[0] <= counts[1] < counts[2] <= counts[3], counts)
                self.assertLessEqual(counts[2], assets.BUDGET.get(name, assets.DEFAULT_BUDGET), counts)

    def test_collision_covers_asset(self):
        for asset, detail in self.each():
            self.assertTrue(asset.hulls)
            for hull in asset.hulls:
                self.assertLessEqual(len(hull.verts), 32)

    def test_pivot_at_base(self):
        house = {"SM_Rumah_Tiang", "SM_Rumah_Badan", "SM_Rumah_Atap", "SM_Rumah_Ukiran", "SM_JembatanModul"}
        for asset, _ in self.each():
            if asset.name not in house:
                self.assertAlmostEqual(bounds(asset)[2][0], 0.0, delta=0.03)

    def test_furniture_matches_simulation(self):
        source = (ROOT / "Source/PRSimCore/Private/PRInterior.cpp").read_text(encoding="utf-8")
        sizes = {key: [float(n) * 2 for n in half.split(",")] for key, half in re.findall(r'\{"Item\.(\w+)", [\d.]+, \{([^}]+)\}', source)}
        names = {"Cabinet": assets.cabinet, "Stove": assets.stove, "Table": assets.table, "ChairA": assets.chair, "Utensils": assets.utensils, "Jar": assets.jar, "Photo": assets.photo}
        for key, build in names.items():
            box = bounds(build(2))
            for axis in range(3):
                with self.subTest(item=key, axis="XYZ"[axis]):
                    self.assertAlmostEqual(box[axis][1] - box[axis][0], sizes[key][axis], delta=0.05)

    def test_house_matches_simulation(self):
        text = (ROOT / "Source/PRSimCore/Public/PRSim/PRHouseCarrying.h").read_text(encoding="utf-8")
        for name, value in {"FloorZ": assets.FLOOR_Z, "GripZ": assets.GRIP_Z, "PostBottomZ": assets.POST_Z}.items():
            self.assertAlmostEqual(float(re.search(rf"{name} = (-?[\d.]+)", text)[1]), value)
        self.assertAlmostEqual(bounds(assets.house_posts(2))[2][0], assets.POST_Z)

    def test_house_has_no_light_gaps(self):
        for detail in range(4):
            walls = [p for p in assets.house_body(detail).parts if max(v[2] for v in p.verts) > assets.FLOOR_Z + 0.1]
            self.assertLessEqual(min(v[2] for p in walls for v in p.verts), assets.FLOOR_Z - 0.035)
            gable = [[v[2] for v in p.verts] for p in assets.house_roof(detail).parts if p.material == assets.WOOD_LIGHT]
            tiers = sorted({(min(z), max(z)) for z in gable})
            self.assertEqual(len(tiers), 3)
            for (_, top), (bottom, _) in zip(tiers, tiers[1:]):
                self.assertGreater(top, bottom)

    def test_no_flickering_surfaces(self):
        self.assertTrue(coplanar_overlaps([box("A", (0, 0, 0), (1, 1, 1)), box("B", (0.5, 0, 0), (1, 1, 1))]))
        self.assertFalse(coplanar_overlaps([box("A", (0, 0, 0), (1, 1, 1)), box("B", (1, 0, 0), (1, 1, 1))]))
        for asset, detail in self.each():
            with self.subTest(asset=asset.name, detail=detail):
                self.assertEqual(coplanar_overlaps(asset.parts), [])


if __name__ == "__main__":
    unittest.main()
