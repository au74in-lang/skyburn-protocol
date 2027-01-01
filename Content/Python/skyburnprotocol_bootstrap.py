# Skyburn Protocol editor bootstrap for Unreal Engine 5.9.
# In the editor: Tools > Execute Python Script, then pick this file.
# Or Output Log:
#   py "Content/Python/skyburnprotocol_bootstrap.py"
#
# Creates maps, Enhanced Input assets, and DataTables. Safe to rerun.

import os
import sys

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import skyburnprotocol_playsetup
import skyburnprotocol_mannequin

MAPS = {
    "L_Haven": ("Haven", False),
    "L_Homestead": ("Homestead", True),
    "L_Ashwake": ("Ashwake", True),
}

ACTION_TYPES = {
    "IA_Move": "axis2d",
    "IA_Look": "axis2d",
    "IA_Jump": "bool",
    "IA_Sprint": "bool",
    "IA_Crouch": "bool",
    "IA_ADS": "bool",
    "IA_TogglePerspective": "bool",
    "IA_SwapShoulder": "bool",
    "IA_Interact": "bool",
    "IA_Inventory": "bool",
    "IA_Map": "bool",
    "IA_Fire": "bool",
    "IA_Reload": "bool",
    "IA_HotbarScroll": "axis1d",
    "IA_Pause": "bool",
    "IA_Hotbar1": "bool",
    "IA_Hotbar2": "bool",
    "IA_Hotbar3": "bool",
    "IA_Hotbar4": "bool",
    "IA_Hotbar5": "bool",
    "IA_Hotbar6": "bool",
    "IA_ShipMove": "axis2d",
    "IA_ShipLook": "axis2d",
    "IA_ShipLift": "axis1d",
    "IA_ShipBoost": "bool",
    "IA_ShipFire": "bool",
    "IA_ShipExitHold": "bool",
    "IA_ShipBail": "bool",
    "IA_AtmosphereExitHold": "bool",
    "IA_DebugOverlay": "bool",
    "IA_UsePlate": "bool",
    "IA_Ping": "bool",
}

DATA_TABLES = (
    ("DT_Items", "SkyburnProtocolItemRow"),
    ("DT_Ships", "SkyburnProtocolShipRow"),
    ("DT_Rarity", "SkyburnProtocolRarityRow"),
    ("DT_RarityRich", "SkyburnProtocolRichRarityRow"),
    ("DT_LootTables", "SkyburnProtocolLootTableRow"),
    ("DT_HomesteadPlots", "SkyburnProtocolPlotRow"),
    ("DT_HomeTiers", "SkyburnProtocolHomeTierCostRow"),
    ("DT_Research", "SkyburnProtocolResearchCostRow"),
    ("DT_Business", "SkyburnProtocolBusinessRow"),
    ("DT_Defenses", "SkyburnProtocolDefenseCostRow"),
    ("DT_Refine", "SkyburnProtocolRefineRow"),
    ("DT_Cosmetics", "SkyburnProtocolCosmeticRow"),
    ("DT_Casino", "SkyburnProtocolCasinoPayoutRow"),
    ("DT_ProgressionTiers", "SkyburnProtocolTierRow"),
)


def log(msg):
    unreal.log("[Skyburn Protocol] " + msg)


def warn(msg):
    unreal.log_warning("[Skyburn Protocol] " + msg)


def ensure_folder(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def asset_tools():
    return unreal.AssetToolsHelpers.get_asset_tools()


def factory_for(*names):
    for name in names:
        cls = getattr(unreal, name, None)
        if cls:
            try:
                return cls()
            except Exception:
                continue
    return None


def make_key(name):
    try:
        return unreal.Key(name)
    except Exception:
        pass
    key = unreal.Key()
    for value in (name, unreal.Name(name) if hasattr(unreal, "Name") else name):
        try:
            key.set_editor_property("key_name", value)
            return key
        except Exception:
            continue
    return key


def value_type(kind):
    enum = getattr(unreal, "InputActionValueType", None)
    if not enum:
        return None
    if kind == "axis2d":
        return getattr(enum, "AXIS2D", getattr(enum, "AXIS2_D", None))
    if kind == "axis1d":
        return getattr(enum, "AXIS1D", getattr(enum, "AXIS1_D", None))
    return getattr(enum, "BOOLEAN", getattr(enum, "BOOL", None))


def load_or_create(name, folder, asset_class, factory):
    path = folder + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.EditorAssetLibrary.load_asset(path)
    if not factory:
        warn("No factory for " + name)
        return None
    asset = asset_tools().create_asset(name, folder, asset_class, factory)
    if asset:
        log("Created " + path)
    else:
        warn("Failed to create " + path)
    return asset


def mapping_list(context):
    try:
        return list(context.get_editor_property("mappings"))
    except Exception:
        return []


def add_modifier(mapping, modifier):
    try:
        mods = list(mapping.get_editor_property("modifiers"))
    except Exception:
        mods = []
    mods.append(modifier)
    try:
        mapping.set_editor_property("modifiers", mods)
        return True
    except Exception:
        return False


def map_key(context, action, key_name, swizzle=False, negate=False):
    if not context or not action:
        return
    key = make_key(key_name)
    before = len(mapping_list(context))
    try:
        context.map_key(action, key)
    except Exception as exc:
        warn("Could not map %s: %s" % (key_name, exc))
        return
    mappings = mapping_list(context)
    if len(mappings) <= before:
        return
    mapping = mappings[-1]
    if swizzle:
        sw = unreal.InputModifierSwizzleAxis()
        order = getattr(unreal.InputAxisSwizzle, "YXZ", None)
        if order is not None:
            sw.set_editor_property("order", order)
        add_modifier(mapping, sw)
    if negate:
        add_modifier(mapping, unreal.InputModifierNegate())
    try:
        context.set_editor_property("mappings", mappings)
    except Exception:
        pass


def ensure_action(name):
    factory = factory_for("InputActionFactory", "InputAction_Factory")
    action = load_or_create(name, "/Game/Input", unreal.InputAction, factory)
    if not action:
        return None
    kind = ACTION_TYPES[name]
    vt = value_type(kind)
    if vt is not None:
        try:
            action.set_editor_property("value_type", vt)
        except Exception:
            pass
    unreal.EditorAssetLibrary.save_asset("/Game/Input/" + name)
    return action


def fill_on_foot(context, actions):
    if mapping_list(context):
        return
    map_key(context, actions["IA_Move"], "W", swizzle=True)
    map_key(context, actions["IA_Move"], "S", swizzle=True, negate=True)
    map_key(context, actions["IA_Move"], "A", negate=True)
    map_key(context, actions["IA_Move"], "D")
    map_key(context, actions["IA_Look"], "Mouse2D")
    map_key(context, actions["IA_Look"], "Up", swizzle=True)
    map_key(context, actions["IA_Look"], "Down", swizzle=True, negate=True)
    map_key(context, actions["IA_Look"], "Left", negate=True)
    map_key(context, actions["IA_Look"], "Right")
    map_key(context, actions["IA_Jump"], "SpaceBar")
    map_key(context, actions["IA_Sprint"], "LeftShift")
    map_key(context, actions["IA_Crouch"], "C")
    map_key(context, actions["IA_Crouch"], "LeftControl")
    map_key(context, actions["IA_ADS"], "RightMouseButton")
    map_key(context, actions["IA_TogglePerspective"], "V")
    map_key(context, actions["IA_SwapShoulder"], "X")
    map_key(context, actions["IA_Interact"], "E")
    map_key(context, actions["IA_Inventory"], "Tab")
    map_key(context, actions["IA_Map"], "M")
    map_key(context, actions["IA_Fire"], "LeftMouseButton")
    map_key(context, actions["IA_Reload"], "R")
    map_key(context, actions["IA_HotbarScroll"], "MouseWheelAxis")
    map_key(context, actions["IA_Pause"], "Escape")
    map_key(context, actions["IA_Hotbar1"], "One")
    map_key(context, actions["IA_Hotbar2"], "Two")
    map_key(context, actions["IA_Hotbar3"], "Three")
    map_key(context, actions["IA_Hotbar4"], "Four")
    map_key(context, actions["IA_Hotbar5"], "Five")
    map_key(context, actions["IA_Hotbar6"], "Six")
    map_key(context, actions["IA_DebugOverlay"], "F3")
    map_key(context, actions["IA_UsePlate"], "H")
    map_key(context, actions["IA_Ping"], "MiddleMouseButton")
    log("Mapped IMC_OnFoot")


def fill_ship(context, actions):
    if mapping_list(context):
        return
    map_key(context, actions["IA_ShipMove"], "W", swizzle=True)
    map_key(context, actions["IA_ShipMove"], "S", swizzle=True, negate=True)
    map_key(context, actions["IA_ShipMove"], "A", negate=True)
    map_key(context, actions["IA_ShipMove"], "D")
    map_key(context, actions["IA_ShipLook"], "Mouse2D")
    map_key(context, actions["IA_ShipLift"], "SpaceBar")
    map_key(context, actions["IA_ShipBoost"], "LeftShift")
    map_key(context, actions["IA_ShipFire"], "LeftMouseButton")
    map_key(context, actions["IA_ShipExitHold"], "E")
    map_key(context, actions["IA_ShipBail"], "F")
    map_key(context, actions["IA_AtmosphereExitHold"], "E")
    map_key(context, actions["IA_TogglePerspective"], "V")
    map_key(context, actions["IA_Map"], "M")
    map_key(context, actions["IA_Pause"], "Escape")
    map_key(context, actions["IA_DebugOverlay"], "F3")
    log("Mapped IMC_Ship")


def fill_menu(context, actions):
    if mapping_list(context):
        return
    map_key(context, actions["IA_Inventory"], "Tab")
    map_key(context, actions["IA_Map"], "M")
    map_key(context, actions["IA_Pause"], "Escape")
    map_key(context, actions["IA_DebugOverlay"], "F3")
    log("Mapped IMC_Menu")


def create_input_assets():
    ensure_folder("/Game/Input")
    actions = {}
    for name in ACTION_TYPES:
        actions[name] = ensure_action(name)
    missing = [name for name, asset in actions.items() if not asset]
    if missing:
        warn("Missing input actions: " + ", ".join(missing))
        return

    factory = factory_for("InputMappingContextFactory", "InputMappingContext_Factory")
    on_foot = load_or_create("IMC_OnFoot", "/Game/Input", unreal.InputMappingContext, factory)
    ship = load_or_create("IMC_Ship", "/Game/Input", unreal.InputMappingContext, factory)
    menu = load_or_create("IMC_Menu", "/Game/Input", unreal.InputMappingContext, factory)
    if on_foot:
        fill_on_foot(on_foot, actions)
        unreal.EditorAssetLibrary.save_asset("/Game/Input/IMC_OnFoot")
    if ship:
        fill_ship(ship, actions)
        unreal.EditorAssetLibrary.save_asset("/Game/Input/IMC_Ship")
    if menu:
        fill_menu(menu, actions)
        unreal.EditorAssetLibrary.save_asset("/Game/Input/IMC_Menu")
    log("Input assets saved under /Game/Input")


def content_dir():
    path = unreal.Paths.project_content_dir()
    try:
        return unreal.Paths.convert_relative_path_to_full(path)
    except Exception:
        return path


def row_struct(name):
    path = "/Script/SkyburnProtocol." + name
    for loader in (
        lambda: unreal.load_object(None, path),
        lambda: unreal.find_object(None, path),
        lambda: unreal.load_class(None, path),
    ):
        try:
            found = loader()
            if found:
                return found
        except Exception:
            continue
    return None


def csv_for_import(table_name):
    src = os.path.join(content_dir(), "Data", table_name + ".csv")
    if not os.path.isfile(src):
        warn("CSV missing: " + src)
        return None
    if table_name != "DT_HomesteadPlots":
        return src
    # Runtime CSV keeps PlotId as the first column. DataTable import needs a row-name column.
    dest = os.path.join(content_dir(), "Data", "DT_HomesteadPlots.import.csv")
    with open(src, "r", encoding="utf-8") as handle:
        lines = [line.rstrip("\n") for line in handle if line.strip()]
    if not lines:
        return src
    out = ["---,PlotId,DisplayName,Size,Price,RaidRisk,bBusiness"]
    for line in lines[1:]:
        plot_id = line.split(",", 1)[0]
        out.append(plot_id + "," + line)
    with open(dest, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(out) + "\n")
    return dest


def fill_table(table, csv_path):
    try:
        if unreal.DataTableFunctionLibrary.fill_data_table_from_csv_file(table, csv_path):
            return True
    except Exception as exc:
        warn("fill_data_table_from_csv_file failed: " + str(exc))
    try:
        table.fill_from_csv_file(csv_path)
        return True
    except Exception as exc:
        warn("fill_from_csv_file failed: " + str(exc))
    return False


def create_data_tables():
    ensure_folder("/Game/Data")
    factory_cls = getattr(unreal, "DataTableFactory", None)
    for table_name, struct_name in DATA_TABLES:
        struct = row_struct(struct_name)
        if not struct:
            warn("Row struct missing, compile the editor first: " + struct_name)
            continue
        csv_path = csv_for_import(table_name)
        if not csv_path:
            continue
        path = "/Game/Data/" + table_name
        table = None
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            table = unreal.EditorAssetLibrary.load_asset(path)
        else:
            if not factory_cls:
                warn("DataTableFactory missing")
                return
            factory = factory_cls()
            try:
                factory.set_editor_property("struct", struct)
            except Exception as exc:
                warn("Could not set row struct on " + table_name + ": " + str(exc))
                continue
            table = asset_tools().create_asset(table_name, "/Game/Data", unreal.DataTable, factory)
            if table:
                log("Created " + path)
        if not table:
            warn("Could not create " + path)
            continue
        if fill_table(table, csv_path):
            unreal.EditorAssetLibrary.save_asset(path)
            log("Imported " + table_name + " from CSV")
        else:
            warn("CSV import failed for " + table_name)


def create_maps():
    ensure_folder("/Game/Maps")
    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    for name, (planet, partitioned) in MAPS.items():
        asset = "/Game/Maps/" + name
        if not unreal.EditorAssetLibrary.does_asset_exist(asset):
            ok = level_editor.new_level(asset, partitioned)
            log(("Created " if ok else "Failed to create ") + name + (" (World Partition)" if partitioned else ""))
            if not ok:
                continue
        else:
            log(name + " already exists")
            if not level_editor.load_level(asset):
                warn("Could not open " + asset)
                continue
        skyburnprotocol_playsetup.ensure_playable_map(planet)
        level_editor.save_current_level()
        log("Saved playable " + name)


def create_placeholder_sounds():
    ensure_folder("/Game/Audio")
    import wave
    import struct
    wav_dir = os.path.join(content_dir(), "Audio")
    os.makedirs(wav_dir, exist_ok=True)
    for name in ("MS_Land_T0_V1", "MS_Land_T0_V2", "MS_Land_T0_V3"):
        asset = "/Game/Audio/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(asset):
            continue
        wav_path = os.path.join(wav_dir, name + ".wav")
        with wave.open(wav_path, "w") as handle:
            handle.setnchannels(1)
            handle.setsampwidth(2)
            handle.setframerate(22050)
            frames = b"".join(struct.pack("<h", 0) for _ in range(2205))
            handle.writeframes(frames)
        task = unreal.AssetImportTask()
        task.filename = wav_path
        task.destination_path = "/Game/Audio"
        task.destination_name = name
        task.automated = True
        task.save = True
        task.replace_existing = True
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        log("Created placeholder " + asset)


def create_audio_attenuation():
    ensure_folder("/Game/Audio")
    path = "/Game/Audio/ATT_World"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return
    factory = factory_for("SoundAttenuationFactory")
    if not factory:
        log("Create /Game/Audio/ATT_World by hand: enable spatialize, attenuate, and occlusion.")
        return
    att = asset_tools().create_asset("ATT_World", "/Game/Audio", unreal.SoundAttenuation, factory)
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
    for folder in (
        "/Game/Materials", "/Game/Art", "/Game/Models", "/Game/VFX", "/Game/Characters",
        "/Game/Ships", "/Game/Loot", "/Game/Raids", "/Game/Data", "/Game/Input",
    ):
        ensure_folder(folder)
    log("Content folders ready.")


def run():
    log("Bootstrap start")
    skyburnprotocol_mannequin.ensure_mannequins()
    create_material_folder()
    create_input_assets()
    create_data_tables()
    create_maps()
    create_placeholder_sounds()
    create_audio_attenuation()
    log("Bootstrap done. Game Default Map should be /Game/Maps/L_Haven.")
    log("C++ still builds runtime input and a greybox if an asset or map piece is missing.")


run()
