#!/usr/bin/env python3
"""Bangun mesh, UV, material, tabrakan, dan LOD di Blender, lalu ekspor FBX untuk Unreal.

    blender --background --factory-startup --python Tools/Blender/build_assets.py -- [nama aset ...]
    python Tools/Blender/build_assets.py [nama aset ...]        (bila modul bpy terpasang)

Keluaran di Saved/Blender: SM_*.fbx, manifest.json, dan PindahRumah_Aset.blend (termasuk versi detail tinggi).
"""
from __future__ import annotations

import json
import math
import sys
from pathlib import Path

import bpy
import bmesh  # noqa: E402  (baru tersedia setelah bpy dimuat)

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import assets  # noqa: E402
from geometry import Asset, triangles  # noqa: E402

OUT = HERE.parents[1] / "Saved" / "Blender"
LOD_DETAIL = (2, 1, 0)  # LOD0 siap pakai; detail 3 hanya disimpan di .blend
HIGH_DETAIL = 3

# Warna dasar (sRGB), kekasaran, logam. Placeholder sampai tekstur PBR final tersedia.
MATERIALS = {
    "M_KayuTua": ((0.27, 0.16, 0.09), 0.78, 0.0),
    "M_KayuPapan": ((0.55, 0.37, 0.21), 0.72, 0.0),
    "M_Bambu": ((0.72, 0.66, 0.36), 0.50, 0.0),
    "M_Rumbia": ((0.42, 0.34, 0.24), 0.95, 0.0),
    "M_TanahLiat": ((0.62, 0.32, 0.20), 0.85, 0.0),
    "M_Logam": ((0.55, 0.56, 0.58), 0.38, 1.0),
    "M_Kain": ((0.65, 0.10, 0.12), 0.90, 0.0),
    "M_Daun": ((0.18, 0.38, 0.12), 0.60, 0.0),
    "M_BatangKelapa": ((0.42, 0.35, 0.28), 0.90, 0.0),
    "M_Batu": ((0.45, 0.45, 0.43), 0.85, 0.0),
    "M_Bulu": ((0.72, 0.42, 0.18), 0.85, 0.0),
    "M_BuluBebek": ((0.84, 0.79, 0.68), 0.85, 0.0),
    "M_Paruh": ((0.85, 0.55, 0.12), 0.55, 0.0),
    "M_KulitKerbau": ((0.20, 0.18, 0.18), 0.70, 0.0),
}


def linear(c: float) -> float:
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def material(name: str) -> bpy.types.Material:
    found = bpy.data.materials.get(name)
    if found:
        return found
    color, roughness, metallic = MATERIALS[name]
    mat = bpy.data.materials.new(name)
    if bpy.app.version < (5, 0, 0):
        mat.use_nodes = True  # selalu aktif sejak Blender 5
    shader = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    shader.inputs["Base Color"].default_value = (*map(linear, color), 1.0)
    shader.inputs["Roughness"].default_value = roughness
    shader.inputs["Metallic"].default_value = metallic
    return mat


def make_object(name: str, parts, collection: bpy.types.Collection, with_material: bool = True) -> bpy.types.Object:
    """Data aset memakai sumbu Unreal (kidal). Y dibalik untuk Blender, jadi urutan titik ikut dibalik."""
    verts, faces, slots, names = [], [], [], []
    for part in parts:
        base = len(verts)
        verts += [(x, -y, z) for x, y, z in part.verts]
        if part.material not in names:
            names.append(part.material)
        for face in part.faces:
            faces.append([base + i for i in reversed(face)])
            slots.append(names.index(part.material))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(verts, [], faces)
    if with_material:
        for n in names:
            mesh.materials.append(material(n))
        mesh.polygons.foreach_set("material_index", slots)
        mesh.polygons.foreach_set("use_smooth", [True] * len(faces))
        triangulate_ngons(mesh)
        mesh.set_sharp_from_angle(angle=math.radians(38))
        box_uv(mesh)
    mesh.update()
    if mesh.validate(verbose=False):
        raise RuntimeError(f"{name}: Blender harus memperbaiki geometri, berarti datanya rusak")
    obj = bpy.data.objects.new(name, mesh)
    collection.objects.link(obj)
    return obj


def triangulate_ngons(mesh: bpy.types.Mesh) -> None:
    """Pengekspor FBX menolak menulis tangent bila ada bidang bersisi lebih dari empat, misalnya tutup silinder."""
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
    bm.to_mesh(mesh)
    bm.free()


def box_uv(mesh: bpy.types.Mesh) -> None:
    """Proyeksi kotak berskala dunia: 1 satuan UV = 1 meter, jadi kerapatan tekstur seragam di semua aset."""
    layer = mesh.uv_layers.new(name="UVMap")
    for poly in mesh.polygons:
        n = [abs(k) for k in poly.normal]
        axis = n.index(max(n))
        u, v = ((1, 2), (0, 2), (0, 1))[axis]
        for loop in poly.loop_indices:
            co = mesh.vertices[mesh.loops[loop].vertex_index].co
            layer.data[loop].uv = (co[u], co[v])


def build(make) -> tuple[Asset, list[bpy.types.Object], list[int]]:
    """Kelompok LOD dengan mesh, tabrakan UCX, dan versi detail tinggi yang tidak diekspor."""
    asset = make(LOD_DETAIL[0])
    collection = bpy.data.collections.new(asset.name)
    bpy.context.scene.collection.children.link(collection)
    group = bpy.data.objects.new(asset.name, None)
    group["fbx_type"] = "LodGroup"
    collection.objects.link(group)
    exported, counts = [group], []
    for detail in LOD_DETAIL:
        parts = make(detail).parts
        count = sum(triangles(p) for p in parts)
        if counts and count >= counts[-1]:
            continue
        obj = make_object(f"{asset.name}_LOD{len(counts)}", parts, collection)
        obj.parent = group
        exported.append(obj)
        counts.append(count)
    for i, hull in enumerate(asset.hulls):
        exported.append(make_object(f"UCX_{asset.name}_LOD0_{i:02d}", [hull], collection, with_material=False))
    high = make_object(f"{asset.name}_DetailTinggi", make(HIGH_DETAIL).parts, collection)
    high.hide_render = True
    return asset, exported, counts


def export(asset: Asset, objects: list[bpy.types.Object]) -> None:
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    # Ekspor pada skala 1: importer Unreal sudah mengubah meter ke sentimeter.
    bpy.ops.export_scene.fbx(filepath=str(OUT / f"{asset.name}.fbx"), use_selection=True, object_types={"EMPTY", "MESH"}, global_scale=1.0,
                             apply_unit_scale=True, mesh_smooth_type="FACE", use_tspace=True, use_custom_props=True, add_leaf_bones=False, bake_anim=False)


def main() -> None:
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:] if not bpy.app.binary_path else []
    names = {make(0).name: make for make in assets.ALL}
    unknown = set(args) - set(names)
    if unknown:
        raise SystemExit(f"Aset tidak dikenal: {', '.join(sorted(unknown))}. Pilihan: {', '.join(names)}")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    OUT.mkdir(parents=True, exist_ok=True)
    manifest = {}
    for name, make in names.items():
        if args and name not in args:
            continue
        asset, objects, counts = build(make)
        export(asset, objects)
        points = [v for part in asset.parts for v in part.verts]
        manifest[name] = {
            "min_cm": [round(min(p[k] for p in points) * 100, 2) for k in range(3)],
            "max_cm": [round(max(p[k] for p in points) * 100, 2) for k in range(3)],
            "lod_triangles": counts, "hulls": len(asset.hulls), "materials": list(dict.fromkeys(p.material for p in asset.parts)),
        }
        print(f"{name}: LOD {counts}, tabrakan {len(asset.hulls)}")
    (OUT / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "PindahRumah_Aset.blend"))
    print(f"Selesai: {len(manifest)} aset di {OUT}")


if __name__ == "__main__":
    main()
