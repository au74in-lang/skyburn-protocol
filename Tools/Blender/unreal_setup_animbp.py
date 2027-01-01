# Unreal Editor Python for the Skyburn Protocol Animation Blueprint shell.
# UE 5.9 Python can create the AnimBP, skeleton reference, and blend-space assets.
# It cannot author the state-machine graph, FBIK nodes, or Motion Warping notify.
# Those clicks are listed in Docs/Teams/Models.md.
#
# Tools > Execute Python Script, then pick this file.
# Requires a skeleton. The script looks for Manny/Quinn first, then the generated pilots.

import unreal

PARENT = "/Script/SkyburnProtocol.SkyburnProtocolAnimInstance"
SKELETON_CANDIDATES = [
    "/Game/Models/Characters/SKM_PilotMale_Skeleton",
    "/Game/Models/Characters/SK_PilotMale_Skeleton",
    "/Game/Models/Characters/SKM_PilotFemale_Skeleton",
    "/Game/Characters/Mannequins/Meshes/SK_Mannequin",
    "/Game/Characters/Mannequins/Rigs/SK_Mannequin",
]


def log(msg):
    unreal.log("[Skyburn Protocol Anim] " + msg)


def ensure_folder(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def find_skeleton():
    for path in SKELETON_CANDIDATES:
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            asset = unreal.EditorAssetLibrary.load_asset(path)
            if isinstance(asset, unreal.Skeleton):
                return asset
            if isinstance(asset, unreal.SkeletalMesh):
                return asset.skeleton
    # Last resort: any skeleton under the mannequin or models folders.
    for folder in ("/Game/Characters/Mannequins", "/Game/Models/Characters"):
        if not unreal.EditorAssetLibrary.does_directory_exist(folder):
            continue
        for asset_path in unreal.EditorAssetLibrary.list_assets(folder, recursive=True):
            asset = unreal.EditorAssetLibrary.load_asset(asset_path)
            if isinstance(asset, unreal.Skeleton):
                return asset
    return None


def create_animbp(skeleton):
    ensure_folder("/Game/Models/Animation")
    path = "/Game/Models/Animation/ABP_SkyburnProtocol"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log("ABP_SkyburnProtocol already exists")
        return unreal.EditorAssetLibrary.load_asset(path)
    factory = unreal.AnimBlueprintFactory()
    factory.set_editor_property("target_skeleton", skeleton)
    parent = unreal.load_class(None, PARENT)
    if parent:
        factory.set_editor_property("parent_class", parent)
    else:
        log("USkyburnProtocolAnimInstance class not found. Compile the C++ project first.")
        factory.set_editor_property("parent_class", unreal.AnimInstance)
    asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "ABP_SkyburnProtocol", "/Game/Models/Animation", unreal.AnimBlueprint, factory
    )
    if asset:
        unreal.EditorAssetLibrary.save_asset(path)
        log("Created " + path)
    return asset


def create_blendspace(skeleton, name, axis_x, axis_y=None):
    ensure_folder("/Game/Models/Animation")
    path = "/Game/Models/Animation/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log(name + " already exists")
        return
    try:
        factory_cls = None
        if axis_y:
            factory_cls = getattr(unreal, "BlendSpaceFactoryNew", None) or getattr(unreal, "BlendSpaceFactory", None)
        else:
            factory_cls = getattr(unreal, "BlendSpaceFactory1D", None) or getattr(unreal, "BlendSpaceFactoryNew", None)
        if not factory_cls:
            log("Blend space factory missing in this UE 5.9 Python build. Skip " + name)
            return
        factory = factory_cls()
        try:
            factory.set_editor_property("target_skeleton", skeleton)
        except Exception:
            pass
        asset_cls = unreal.BlendSpace if axis_y else getattr(unreal, "BlendSpace1D", unreal.BlendSpace)
        asset = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, "/Game/Models/Animation", asset_cls, factory
        )
        if not asset:
            log("Could not create " + name + ". Continuing without it.")
            return
        try:
            params = asset.get_editor_property("blend_parameters")
            if params and len(params) > 0:
                params[0].set_editor_property("display_name", axis_x[0])
                params[0].set_editor_property("min", axis_x[1])
                params[0].set_editor_property("max", axis_x[2])
                params[0].set_editor_property("grid_num", 4)
            if axis_y and params and len(params) > 1:
                params[1].set_editor_property("display_name", axis_y[0])
                params[1].set_editor_property("min", axis_y[1])
                params[1].set_editor_property("max", axis_y[2])
                params[1].set_editor_property("grid_num", 4)
        except Exception as exc:
            log("Created " + name + " but could not write axis ranges: " + str(exc))
        unreal.EditorAssetLibrary.save_asset(path)
        log("Created " + path + " (add animation samples in the editor)")
    except Exception as exc:
        log("Skipped " + name + " on this UE 5.9 Python API: " + str(exc))


def run():
    skeleton = find_skeleton()
    if not skeleton:
        log("No skeleton found. Run Tools/Blender/unreal_import_models.py first.")
        return
    create_animbp(skeleton)
    create_blendspace(skeleton, "BS_Locomotion", ("Direction", -180.0, 180.0), ("Speed", 0.0, 920.0))
    create_blendspace(skeleton, "BS_Crouch", ("Direction", -180.0, 180.0), ("Speed", 0.0, 315.0))
    log("Next manual steps are in Docs/Teams/Models.md:")
    log("  state machine Idle/Walk/Run/Crouch/Jump/Fall/Vault/ADS")
    log("  FBIK + foot IK from FootIKAlpha, Control Rig from bUseControlRig")
    log("  vault montage with Motion Warping notify VaultTarget")
    log("  hit-react montage from bHitReact")


run()
