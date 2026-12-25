"""Impor hasil build_assets.py ke Unreal, lalu periksa ukuran, LOD, dan tabrakannya terhadap manifest.json.

Jalankan di Unreal Editor dengan plugin Python Editor Script Plugin aktif: Tools > Execute Python Script.
Aset yang sudah ada tidak ditimpa: impor ulang dari Python dapat menggandakan slot material. Untuk mengganti aset,
hapus dulu di Content Browser, lalu jalankan skrip ini lagi.
"""
import json
from pathlib import Path

import unreal

SOURCE = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir())) / "Blender"
TARGET = "/Game/PindahRumah/Meshes"
TOLERANCE_CM = 1.0


def import_mesh(name):
    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_as_skeletal = False
    options.import_materials = True
    options.import_textures = False
    options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    data = options.static_mesh_import_data
    data.combine_meshes = False
    data.auto_generate_collision = False
    data.generate_lightmap_u_vs = False  # proyek ini hanya memakai cahaya dinamis
    data.import_mesh_lo_ds = True
    data.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
    task = unreal.AssetImportTask()
    task.filename = str(SOURCE / f"{name}.fbx")
    task.destination_path = TARGET
    task.destination_name = name
    task.automated = True
    task.replace_existing = False
    task.save = True
    task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return unreal.load_asset(f"{TARGET}/{name}")


def problems(mesh, expected):
    if not isinstance(mesh, unreal.StaticMesh):
        return ["tidak terimpor sebagai Static Mesh"]
    found, box = [], mesh.get_bounding_box()
    for label, value, want in (("min", box.min, expected["min_cm"]), ("max", box.max, expected["max_cm"])):
        got = (value.x, value.y, value.z)
        if any(abs(g - w) > TOLERANCE_CM for g, w in zip(got, want)):
            found.append(f"batas {label} {tuple(round(g, 1) for g in got)}, seharusnya {tuple(want)}")
    editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if editor.get_lod_count(mesh) != len(expected["lod_triangles"]):
        found.append(f"LOD {editor.get_lod_count(mesh)}, seharusnya {len(expected['lod_triangles'])}")
    if editor.get_convex_collision_count(mesh) + editor.get_simple_collision_count(mesh) == 0:
        found.append("tidak punya tabrakan sederhana")
    return found


def main():
    manifest_path = SOURCE / "manifest.json"
    if not manifest_path.exists():
        unreal.log_error(f"{manifest_path} belum ada. Jalankan build_assets.py di Blender dulu.")
        return
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    failed = 0
    for name, expected in manifest.items():
        mesh = unreal.load_asset(f"{TARGET}/{name}") if unreal.EditorAssetLibrary.does_asset_exist(f"{TARGET}/{name}") else import_mesh(name)
        issues = problems(mesh, expected)
        failed += bool(issues)
        for issue in issues:
            unreal.log_error(f"{name}: {issue}")
    unreal.log(f"PINDAH RUMAH: {len(manifest) - failed} dari {len(manifest)} aset lolos pemeriksaan di {TARGET}")


main()
