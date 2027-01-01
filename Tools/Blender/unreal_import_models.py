# Unreal Editor Python: import Skyburn Protocol FBX sources from Content/Models.
# Tools > Execute Python Script, then pick this file.
# Missing files are skipped. Existing assets are left in place.

import os
import sys
import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
PYTHON_DIR = os.path.abspath(os.path.join(HERE, "..", "..", "Content", "Python"))
if PYTHON_DIR not in sys.path:
    sys.path.insert(0, PYTHON_DIR)

import skyburnprotocol_mannequin

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
MODELS = os.path.join(ROOT, "Content", "Models")

IMPORTS = [
    ("Ships", "/Game/Models/Ships", False),
    ("Props", "/Game/Models/Props", False),
    ("Weapons", "/Game/Models/Weapons", False),
    ("Characters", "/Game/Models/Characters", True),
]


def log(msg):
    unreal.log("[Skyburn Protocol Models] " + msg)


def ensure_folder(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def _character_has_locomotion(dest):
    if not unreal.EditorAssetLibrary.does_directory_exist(dest):
        return False
    for asset_path in unreal.EditorAssetLibrary.list_assets(dest, recursive=True):
        asset = unreal.EditorAssetLibrary.load_asset(asset_path)
        if isinstance(asset, unreal.AnimSequence) and ("Idle" in asset_path or "Walk" in asset_path):
            return True
    return False


def import_fbx(fbx_path, dest, skeletal):
    name = os.path.splitext(os.path.basename(fbx_path))[0]
    asset_path = dest + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path) and not skeletal:
        unreal.EditorAssetLibrary.delete_asset(asset_path)
    task = unreal.AssetImportTask()
    task.filename = fbx_path
    task.destination_path = dest
    task.destination_name = name
    task.replace_existing = True
    try:
        task.set_editor_property("replace_existing", True)
    except Exception:
        pass
    task.automated = True
    task.save = True
    options = unreal.FbxImportUI()
    options.import_mesh = True
    options.import_as_skeletal = skeletal
    options.import_animations = skeletal
    options.import_materials = False
    options.import_textures = False
    options.static_mesh_import_data.combine_meshes = False
    options.static_mesh_import_data.auto_generate_collision = True
    options.static_mesh_import_data.convert_scene = True
    options.static_mesh_import_data.force_front_x_axis = False
    options.static_mesh_import_data.convert_scene_unit = True
    task.options = options
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    if skeletal:
        _promote_locomotion_anims(dest)
    if unreal.EditorAssetLibrary.does_directory_exist(dest):
        for asset_path in unreal.EditorAssetLibrary.list_assets(dest, recursive=False):
            if name in asset_path:
                log("SHIPMESH asset " + asset_path)
    log("Imported " + name)


def _promote_locomotion_anims(dest):
    if not unreal.EditorAssetLibrary.does_directory_exist(dest):
        return
    best = {}
    for asset_path in unreal.EditorAssetLibrary.list_assets(dest, recursive=True):
        asset = unreal.EditorAssetLibrary.load_asset(asset_path)
        if not isinstance(asset, unreal.AnimSequence):
            continue
        keys = 0
        try:
            keys = int(asset.get_editor_property("number_of_sampled_keys"))
        except Exception:
            keys = 0
        for token, dest_name in (("Idle", "A_Idle"), ("Walk", "A_Walk"), ("Run", "A_Run")):
            if token not in asset_path or asset_path.endswith("/" + dest_name) or asset_path.endswith(dest_name + "." + dest_name):
                continue
            previous = best.get(dest_name)
            if previous is None or keys >= previous[0]:
                best[dest_name] = (keys, asset_path)
    for dest_name, (keys, asset_path) in best.items():
        target = dest + "/" + dest_name
        if unreal.EditorAssetLibrary.does_asset_exist(target):
            unreal.EditorAssetLibrary.delete_asset(target)
        unreal.EditorAssetLibrary.duplicate_asset(asset_path, target)
        log("ANIM promote %s from %s keys=%d" % (dest_name, asset_path, keys))
        unreal.EditorAssetLibrary.save_asset(target)
        saved = unreal.EditorAssetLibrary.load_asset(target)
        skeleton_ok = False
        try:
            skeleton_ok = saved and saved.get_editor_property("skeleton") is not None
        except Exception:
            skeleton_ok = saved is not None
        log("ANIM saved %s skeleton=%s" % (dest_name, "ok" if skeleton_ok else "missing"))


def import_textures():
    tex_dir = os.path.join(MODELS, "Textures")
    dest = "/Game/Models/Textures"
    ensure_folder(dest)
    if not os.path.isdir(tex_dir):
        return
    for filename in sorted(os.listdir(tex_dir)):
        if not filename.lower().endswith(".png"):
            continue
        name = os.path.splitext(filename)[0]
        if unreal.EditorAssetLibrary.does_asset_exist(dest + "/" + name):
            continue
        task = unreal.AssetImportTask()
        task.filename = os.path.join(tex_dir, filename)
        task.destination_path = dest
        task.destination_name = name
        task.automated = True
        task.save = True
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        asset = unreal.EditorAssetLibrary.load_asset(dest + "/" + name)
        if asset:
            if filename.endswith("_N.png"):
                asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
                asset.set_editor_property("srgb", False)
            elif filename.endswith("_ORM.png"):
                asset.set_editor_property("srgb", False)
            unreal.EditorAssetLibrary.save_asset(dest + "/" + name)
        log("Imported texture " + name)


def run():
    skyburnprotocol_mannequin.ensure_mannequins()
    import_textures()
    for folder, dest, skeletal in IMPORTS:
        ensure_folder(dest)
        src = os.path.join(MODELS, folder)
        if not os.path.isdir(src):
            continue
        for filename in sorted(os.listdir(src)):
            if filename.lower().endswith(".fbx"):
                import_fbx(os.path.join(src, filename), dest, skeletal)
    log("Import pass done. Assign M_SkyburnProtocolPBR after Art creates it.")
    log("Characters: play uses copied UE5 Mannequins. Custom pilot meshes stay on disk unused.")


run()
