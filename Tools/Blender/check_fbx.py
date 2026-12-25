#!/usr/bin/env python3
"""Baca ulang FBX hasil build_assets.py dan bandingkan dengan manifest.json.

    blender --background --factory-startup --python Tools/Blender/check_fbx.py
    python Tools/Blender/check_fbx.py                           (bila modul bpy terpasang)

Memeriksa berkas yang benar-benar akan diimpor: ukuran, LOD, tabrakan, material, UV, normal, dan tangent.
Ini tidak menggantikan impor ke Unreal; pemeriksaan itu dilakukan import_to_unreal.py.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

import bpy
from io_scene_fbx import parse_fbx

SOURCE = Path(__file__).resolve().parents[2] / "Saved" / "Blender"
TOLERANCE_CM = 0.1


def walk(element):
    yield element
    for child in element.elems:
        if child is not None:
            yield from walk(child)


def raw_problems(path: Path, lods: int) -> list[str]:
    """Struktur yang hilang setelah berkas dibuka di Blender: LodGroup, satuan, dan tangent."""
    root, _ = parse_fbx.parse(str(path))
    elements = list(walk(root))
    kinds = [e.props[2] for e in elements if e.id == b"NodeAttribute"]
    settings = {e.props[0]: e.props[-1] for e in elements if e.id == b"P"}
    found = []
    if kinds.count(b"LodGroup") != 1:
        found.append(f"LodGroup {kinds.count(b'LodGroup')}, seharusnya 1")
    if settings.get(b"UnitScaleFactor") != 1.0:
        found.append(f"satuan {settings.get(b'UnitScaleFactor')}, seharusnya 1 (sentimeter)")
    tangents = sum(e.id == b"LayerElementTangent" for e in elements)
    if tangents != lods:
        found.append(f"tangent pada {tangents} mesh, seharusnya {lods}")
    return found


def points_cm(obj) -> list[tuple[float, float, float]]:
    """Titik dunia dalam sumbu Unreal: Y Blender dibalik."""
    return [(p.x * 100, -p.y * 100, p.z * 100) for p in (obj.matrix_world @ v.co for v in obj.data.vertices)]


def volume(obj) -> float:
    mesh = obj.data
    mesh.calc_loop_triangles()
    at = [obj.matrix_world @ v.co for v in mesh.vertices]
    return sum(at[a].dot(at[b].cross(at[c])) for a, b, c in (t.vertices for t in mesh.loop_triangles)) / 6


def mesh_problems(name: str, expected: dict) -> list[str]:
    found = []
    meshes = {o.name: o for o in bpy.context.scene.objects if o.type == "MESH"}
    lods = [meshes[n] for n in sorted(meshes) if n.startswith(f"{name}_LOD")]
    hulls = [meshes[n] for n in sorted(meshes) if n.startswith(f"UCX_{name}_LOD0_")]
    if len(lods) + len(hulls) != len(meshes):
        found.append(f"objek tak dikenal: {sorted(set(meshes) - {o.name for o in lods + hulls})}")
    if len(hulls) != expected["hulls"]:
        found.append(f"tabrakan {len(hulls)}, seharusnya {expected['hulls']}")
    counts = []
    for obj in lods:
        mesh = obj.data
        mesh.calc_loop_triangles()
        counts.append(len(mesh.loop_triangles))
        if volume(obj) <= 0:
            found.append(f"{obj.name}: permukaan menghadap ke dalam")
        if min(p.area for p in mesh.polygons) < 1e-9:
            found.append(f"{obj.name}: ada bidang tanpa luas")
        flipped = sum(mesh.corner_normals[i].vector.dot(p.normal) <= 0 for p in mesh.polygons for i in p.loop_indices)
        if flipped:
            found.append(f"{obj.name}: {flipped} normal terbalik")
        if not mesh.uv_layers:
            found.append(f"{obj.name}: tanpa UV")
        elif flat := sum(uv_area(mesh, t) < 1e-10 for t in mesh.loop_triangles):
            found.append(f"{obj.name}: {flat} segitiga tanpa luas UV")
    if counts != expected["lod_triangles"]:
        found.append(f"segitiga LOD {counts}, seharusnya {expected['lod_triangles']}")
    if lods:
        points = points_cm(lods[0])
        for label, pick in (("min", min), ("max", max)):
            got = [pick(p[k] for p in points) for k in range(3)]
            if any(abs(g - w) > TOLERANCE_CM for g, w in zip(got, expected[f"{label}_cm"])):
                found.append(f"batas {label} {[round(g, 1) for g in got]}, seharusnya {expected[f'{label}_cm']}")
        names = {m.name.split(".")[0] for m in lods[0].data.materials}
        if names != set(expected["materials"]):
            found.append(f"material {sorted(names)}, seharusnya {sorted(expected['materials'])}")
    for hull in hulls:
        at = [hull.matrix_world @ v.co for v in hull.data.vertices]
        rotation = hull.matrix_world.to_3x3()
        if volume(hull) <= 0 or any((p - at[f.vertices[0]]).dot((rotation @ f.normal).normalized()) > 1e-3 for f in hull.data.polygons for p in at):
            found.append(f"{hull.name}: tidak cembung")
    return found


def uv_area(mesh, triangle) -> float:
    a, b, c = (mesh.uv_layers[0].data[i].uv for i in triangle.loops)
    return abs((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y)) / 2


def main() -> int:
    manifest = json.loads((SOURCE / "manifest.json").read_text(encoding="utf-8"))
    failed = 0
    for name, expected in manifest.items():
        path = SOURCE / f"{name}.fbx"
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.wm.fbx_import(filepath=str(path))
        bpy.context.view_layer.update()
        issues = raw_problems(path, len(expected["lod_triangles"])) + mesh_problems(name, expected)
        failed += bool(issues)
        for issue in issues:
            print(f"GAGAL {name}: {issue}")
    print(f"{len(manifest) - failed} dari {len(manifest)} FBX lolos pemeriksaan")
    return 1 if failed or not manifest else 0


if __name__ == "__main__":
    sys.exit(main())
