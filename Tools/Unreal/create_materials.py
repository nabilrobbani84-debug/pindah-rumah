"""Buat /Game/PindahRumah/Materials/M_Dasar: satu parameter warna, dengan izin dipakai pada instanced mesh.

Dijalankan otomatis oleh Tools/Package.ps1. Tidak mengubah apa pun bila asetnya sudah ada.
"""
import unreal

FOLDER, NAME = "/Game/PindahRumah/Materials", "M_Dasar"


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(f"{FOLDER}/{NAME}"):
        unreal.log(f"{NAME} sudah ada")
        return
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError(f"{FOLDER}/{NAME} gagal dibuat")
    editing = unreal.MaterialEditingLibrary
    color = editing.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -400, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", unreal.LinearColor(0.5, 0.5, 0.5, 1.0))
    editing.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    roughness = editing.create_material_expression(material, unreal.MaterialExpressionConstant, -400, 220)
    roughness.set_editor_property("r", 0.8)
    editing.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    editing.set_material_usage(material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    editing.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    unreal.log(f"{FOLDER}/{NAME} dibuat")


main()
