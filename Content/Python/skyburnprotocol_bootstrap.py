# Skyburn Protocol editor bootstrap for Unreal Engine 5.9.
# In the editor: Tools > Execute Python Script, then pick this file.
# Or Output Log:
#   py "Content/Python/skyburnprotocol_bootstrap.py"

import unreal

MAPS = {
    "L_Haven": False,
    "L_Homestead": True,
    "L_Ashwake": True,
}


def log(msg):
    unreal.log("[Skyburn Protocol] " + msg)


def ensure_folder(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def create_maps():
    ensure_folder("/Game/Maps")
    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    for name, partitioned in MAPS.items():
        asset = "/Game/Maps/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(asset):
            log(name + " already exists")
            continue
        ok = level_editor.new_level(asset, partitioned)
        log(("Created " if ok else "Failed to create ") + name + (" (World Partition)" if partitioned else ""))
        if ok:
            spawn_basic_lighting()
            level_editor.save_current_level()


def spawn_basic_lighting():
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 800), unreal.Rotator(-42, 35, 0))
    actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 600))
    actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
    actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
    actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 120))
    pp = actor_sub.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    if pp:
        pp.set_editor_property("unbound", True)


def create_input_assets():
    ensure_folder("/Game/Input")
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    actions = [
        "IA_Move", "IA_Look", "IA_Jump", "IA_Sprint", "IA_Crouch", "IA_ADS",
        "IA_TogglePerspective", "IA_SwapShoulder", "IA_Interact", "IA_Inventory",
        "IA_Map", "IA_Fire", "IA_Hotbar1", "IA_Hotbar2", "IA_Hotbar3", "IA_Hotbar4",
        "IA_Hotbar5", "IA_Hotbar6", "IA_ShipMove", "IA_ShipLook", "IA_ShipLift",
        "IA_ShipBoost", "IA_ShipFire", "IA_ShipExitHold", "IA_ShipBail",
        "IA_AtmosphereExitHold", "IA_DebugOverlay",
    ]
    for name in actions:
        path = "/Game/Input/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            continue
        factory = unreal.InputAction_Factory() if hasattr(unreal, "InputAction_Factory") else None
        if factory:
            asset_tools.create_asset(name, "/Game/Input", unreal.InputAction, factory)
        else:
            log("Create Input Action by hand if the factory is missing: " + name)

    for name in ("IMC_OnFoot", "IMC_Ship", "IMC_Menu"):
        path = "/Game/Input/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            continue
        factory = unreal.InputMappingContext_Factory() if hasattr(unreal, "InputMappingContext_Factory") else None
        if factory:
            asset_tools.create_asset(name, "/Game/Input", unreal.InputMappingContext, factory)
        else:
            log("C++ will build runtime mappings if " + name + " has no keys yet.")


def create_audio_attenuation():
    ensure_folder("/Game/Audio")
    path = "/Game/Audio/ATT_World"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    factory = unreal.SoundAttenuationFactory() if hasattr(unreal, "SoundAttenuationFactory") else None
    if not factory:
        log("Create /Game/Audio/ATT_World by hand: enable spatialize, attenuate, and occlusion.")
        return
    att = asset_tools.create_asset("ATT_World", "/Game/Audio", unreal.SoundAttenuation, factory)
    if not att:
        return
    settings = att.get_editor_property("attenuation")
    settings.set_editor_property("attenuate", True)
    settings.set_editor_property("spatialize", True)
    settings.set_editor_property("enable_occlusion", True)
    settings.set_editor_property("occlusion_trace_channel", unreal.CollisionChannel.ECC_VISIBILITY)
    settings.set_editor_property("occlusion_volume_attenuation", 0.5)
    settings.set_editor_property("occlusion_low_pass_filter_frequency", 2000.0)
    settings.set_editor_property("falloff_distance", 4000.0)
    att.set_editor_property("attenuation", settings)
    unreal.EditorAssetLibrary.save_asset(path)
    log("Created ATT_World with spatial attenuation and occlusion")


def create_material_folder():
    ensure_folder("/Game/Materials")
    ensure_folder("/Game/Art")
    ensure_folder("/Game/Models")
    ensure_folder("/Game/VFX")
    ensure_folder("/Game/Characters")
    ensure_folder("/Game/Ships")
    ensure_folder("/Game/Loot")
    ensure_folder("/Game/Raids")
    ensure_folder("/Game/Data")
    log("Content folders ready. Create M_SkyburnProtocolPBR from Docs/BlenderToUnrealPBR.md if it is missing.")
    log("Data CSVs are in Content/Data. Import DT_Items, DT_Ships, and DT_Rarity if you want editor tables. C++ defaults already match version-3-stable.")


def run():
    log("Bootstrap start")
    create_material_folder()
    create_maps()
    create_input_assets()
    create_audio_attenuation()
    log("Bootstrap done. If maps exist, set Game Default Map to /Game/Maps/L_Haven.")
    log("C++ still runs a greybox if a generated map is empty.")


run()
