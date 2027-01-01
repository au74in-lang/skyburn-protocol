# Copy Epic's UE5 Mannequin into the project when it is missing.
# The engine folder is resolved from Unreal paths, not a hardcoded install.

import os
import shutil

import unreal

DEST = "/Game/Characters/Mannequins"


def log(msg):
    unreal.log("[Skyburn Protocol Mannequin] " + msg)


def warn(msg):
    unreal.log_warning("[Skyburn Protocol Mannequin] " + msg)


def engine_root():
    engine_dir = unreal.Paths.convert_relative_path_to_full(unreal.Paths.engine_dir())
    return os.path.abspath(os.path.join(engine_dir, os.pardir))


def find_source():
    root = engine_root()
    candidates = [
        os.path.join(root, "Templates", "TP_ThirdPerson", "Content", "Characters", "Mannequins"),
        os.path.join(root, "Templates", "TemplateResources", "High", "Characters", "Content", "Mannequins"),
        os.path.join(root, "Templates", "TemplateResources", "Standard", "Characters", "Content", "Mannequins"),
        os.path.join(root, "FeaturePacks"),
    ]
    for path in candidates:
        if os.path.isdir(path) and path.endswith("Mannequins"):
            return path
    templates = os.path.join(root, "Templates")
    if os.path.isdir(templates):
        for dirpath, dirnames, _files in os.walk(templates):
            if os.path.basename(dirpath) == "Mannequins" and "Meshes" in dirnames:
                return dirpath
    return None


def copy_template_resources(root, dest_content):
    source = os.path.join(root, "Templates", "TemplateResources")
    if not os.path.isdir(source):
        return
    for dirpath, _dirnames, filenames in os.walk(source):
        if os.path.basename(dirpath) != "Mannequins":
            continue
        target = os.path.join(dest_content, "Characters", "Mannequins")
        for name in filenames:
            src_file = os.path.join(dirpath, name)
            rel = os.path.relpath(src_file, dirpath)
            dst_file = os.path.join(target, rel)
            if not os.path.exists(dst_file):
                os.makedirs(os.path.dirname(dst_file), exist_ok=True)
                shutil.copy2(src_file, dst_file)


def ensure_mannequins():
    project_content = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())
    dest_dir = os.path.join(project_content, "Characters", "Mannequins")
    mesh_marker = os.path.join(dest_dir, "Meshes", "SKM_Manny.uasset")
    simple_marker = os.path.join(dest_dir, "Meshes", "SKM_Manny_Simple.uasset")
    if os.path.isfile(mesh_marker) or os.path.isfile(simple_marker) or unreal.EditorAssetLibrary.does_directory_exist(DEST):
        if unreal.EditorAssetLibrary.does_directory_exist(DEST):
            log("Mannequin folder already present")
            return True

    source = find_source()
    if not source:
        warn("Could not find Templates/TP_ThirdPerson Mannequins under " + engine_root())
        return False

    os.makedirs(os.path.dirname(dest_dir), exist_ok=True)
    if os.path.isdir(dest_dir):
        shutil.rmtree(dest_dir)
    shutil.copytree(source, dest_dir)
    copy_template_resources(engine_root(), project_content)
    log("Copied mannequins from " + source)

    try:
        unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([DEST], True)
    except Exception as exc:
        warn("Asset scan failed: " + str(exc))
    return unreal.EditorAssetLibrary.does_directory_exist(DEST)
