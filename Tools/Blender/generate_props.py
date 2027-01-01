# Modular sci-fi props for SkyburnProtocol. Neutral loot, no rarity colors.
# blender --background --python Tools/Blender/generate_props.py

from __future__ import annotations

import math
import os
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import dw_mesh as dw


def finish(obj, stem, material, pivot="bottom"):
    dw.smart_uv(obj)
    dw.assign_material(obj, material)
    if pivot == "bottom":
        dw.set_origin_bottom_center(obj)
    lods = dw.make_lods(obj)
    lods[0].name = f"{stem}_LOD0"
    dw.add_ucx(lods[0])
    return lods[0]


def crate(name, size, loc=(0, 0, 0)):
    body = dw.box(name, size, (loc[0], loc[1], loc[2] + size[2] * 0.5))
    dw.bevel(body, 0.018, 2)
    lid = dw.box(name + "_Lid", (size[0] * 0.96, size[1] * 0.96, 0.04), (loc[0], loc[1], loc[2] + size[2] + 0.01))
    latch = dw.box(name + "_Latch", (0.12, 0.04, 0.08), (loc[0], loc[1] + size[1] * 0.5, loc[2] + size[2] * 0.62))
    handle_l = dw.box(name + "_HL", (0.04, 0.12, 0.04), (loc[0] - size[0] * 0.52, loc[1], loc[2] + size[2] * 0.55))
    handle_r = dw.box(name + "_HR", (0.04, 0.12, 0.04), (loc[0] + size[0] * 0.52, loc[1], loc[2] + size[2] * 0.55))
    obj = dw.join([body, lid, latch, handle_l, handle_r], name)
    dw.add_panel_grooves(obj, cuts=3, depth=0.01, axis="Z")
    return obj


def vault_terminal():
    base = dw.box("VaultBase", (0.72, 0.48, 1.18), (0, 0, 0.59))
    dw.bevel(base, 0.02, 2)
    screen = dw.box("VaultScreen", (0.52, 0.04, 0.34), (0, 0.25, 0.86))
    keys = dw.box("VaultKeys", (0.46, 0.08, 0.16), (0, 0.26, 0.52))
    slot = dw.box("VaultSlot", (0.28, 0.06, 0.04), (0, 0.25, 0.34))
    hood = dw.box("VaultHood", (0.62, 0.18, 0.08), (0, 0.18, 1.12))
    obj = dw.join([base, screen, keys, slot, hood], "SM_VaultTerminal")
    dw.add_empty("SOCKET_Interact", (0.0, 0.42, 0.86))
    return obj


def locker():
    body = dw.box("LockerBody", (0.55, 0.48, 1.92), (0, 0, 0.96))
    dw.bevel(body, 0.015, 2)
    door = dw.box("LockerDoor", (0.50, 0.03, 1.82), (0, 0.25, 0.96))
    handle = dw.box("LockerHandle", (0.03, 0.05, 0.16), (0.18, 0.28, 0.96))
    vent = dw.box("LockerVent", (0.28, 0.02, 0.08), (0, 0.26, 1.72))
    obj = dw.join([body, door, handle, vent], "SM_Locker")
    dw.add_empty("SOCKET_Door", (0.0, 0.25, 0.96))
    return obj


def display_case():
    base = dw.box("CaseBase", (0.9, 0.55, 0.72), (0, 0, 0.36))
    glass = dw.box("CaseGlass", (0.82, 0.48, 0.62), (0, 0, 1.05))
    frame = dw.box("CaseFrame", (0.9, 0.55, 0.06), (0, 0, 1.38))
    obj = dw.join([base, glass, frame], "SM_DisplayCase")
    dw.add_empty("SOCKET_Smash", (0.0, 0.0, 1.05))
    return obj


def cover_low():
    wall = dw.box("CoverLow", (1.8, 0.38, 1.05), (0, 0, 0.525))
    dw.bevel(wall, 0.03, 2)
    lip = dw.box("CoverLowLip", (1.86, 0.44, 0.08), (0, 0, 1.07))
    rib_l = dw.box("CoverLowRibL", (0.08, 0.42, 1.05), (-0.86, 0, 0.525))
    rib_r = dw.box("CoverLowRibR", (0.08, 0.42, 1.05), (0.86, 0, 0.525))
    return dw.join([wall, lip, rib_l, rib_r], "SM_CoverLow")


def cover_high():
    wall = dw.box("CoverHigh", (2.0, 0.32, 2.15), (0, 0, 1.075))
    dw.bevel(wall, 0.025, 2)
    slit = dw.box("CoverHighSlit", (1.2, 0.08, 0.12), (0, 0.14, 1.55))
    return dw.join([wall, slit], "SM_CoverHigh")


def cover_crate_stack():
    a = crate("StackA", (0.9, 0.7, 0.7), (0, 0, 0))
    b = crate("StackB", (0.7, 0.55, 0.5), (0.15, 0.05, 0.7))
    return dw.join([a, b], "SM_CoverCrateStack")


def door():
    frame = dw.box("DoorFrame", (1.28, 0.18, 2.32), (0, 0, 1.16))
    dw.boolean(frame, dw.box("DoorCut", (1.08, 0.28, 2.16), (0, 0, 1.10)))
    leaf = dw.box("DoorLeaf", (1.04, 0.08, 2.12), (0, 0, 1.08))
    dw.bevel(leaf, 0.012, 2)
    window = dw.box("DoorWindow", (0.42, 0.02, 0.28), (0, 0.05, 1.62))
    handle = dw.cylinder("DoorHandle", 0.025, 0.16, (0.38, 0.08, 1.05), rotation=(math.radians(90), 0, 0), verts=10)
    obj = dw.join([frame, leaf, window, handle], "SM_Door")
    dw.add_empty("SOCKET_DoorHinge", (-0.52, 0.0, 1.08))
    return obj


def slot_machine():
    body = dw.box("SlotBody", (0.78, 0.62, 1.55), (0, 0, 0.775))
    dw.bevel(body, 0.03, 2)
    screen = dw.box("SlotScreen", (0.58, 0.04, 0.42), (0, 0.32, 1.12))
    reel = dw.box("SlotReels", (0.54, 0.05, 0.22), (0, 0.32, 0.78))
    tray = dw.box("SlotTray", (0.5, 0.16, 0.08), (0, 0.34, 0.38))
    top = dw.cylinder("SlotTop", 0.18, 0.12, (0, 0, 1.60), verts=16)
    obj = dw.join([body, screen, reel, tray, top], "SM_CasinoSlots")
    dw.add_empty("SOCKET_Interact", (0.0, 0.48, 0.9))
    return obj


def casino_table(kind):
    top = dw.cylinder(kind + "Top", 1.15 if kind != "Blackjack" else 1.05, 0.08, (0, 0, 0.78), verts=28)
    felt = dw.cylinder(kind + "Felt", 1.02 if kind != "Blackjack" else 0.94, 0.02, (0, 0, 0.83), verts=28)
    apron = dw.cylinder(kind + "Apron", 1.12 if kind != "Blackjack" else 1.02, 0.16, (0, 0, 0.68), verts=28)
    leg = dw.cylinder(kind + "Leg", 0.16, 0.68, (0, 0, 0.34), verts=16)
    foot = dw.cylinder(kind + "Foot", 0.42, 0.06, (0, 0, 0.03), verts=16)
    rail = dw.cylinder(kind + "Rail", 1.18 if kind != "Blackjack" else 1.08, 0.06, (0, 0, 0.86), verts=28)
    obj = dw.join([top, felt, apron, leg, foot, rail], f"SM_Casino{kind}")
    dw.add_empty("SOCKET_Dealer", (0.0, -1.25, 0.0))
    dw.add_empty("SOCKET_Seat_1", (0.0, 1.25, 0.0))
    dw.add_empty("SOCKET_Seat_2", (1.15, 0.4, 0.0))
    dw.add_empty("SOCKET_Seat_3", (-1.15, 0.4, 0.0))
    return obj


def roulette_table():
    table = casino_table("RouletteBase")
    wheel = dw.cylinder("RouletteWheel", 0.38, 0.08, (0, 0, 0.90), verts=32)
    cone = dw.cone("RouletteCone", 0.08, 0.02, 0.12, (0, 0, 0.98), verts=16)
    return dw.join([table, wheel, cone], "SM_CasinoRoulette")


def dice_table():
    table = dw.box("DiceTable", (1.8, 1.1, 0.1), (0, 0, 0.78))
    rail = dw.box("DiceRail", (1.92, 1.22, 0.08), (0, 0, 0.86))
    dw.boolean(rail, dw.box("DiceCut", (1.7, 1.0, 0.12), (0, 0, 0.88)))
    leg = dw.box("DiceLeg", (0.18, 0.18, 0.74), (0, 0, 0.37))
    obj = dw.join([table, rail, leg], "SM_CasinoDice")
    dw.add_empty("SOCKET_Interact", (0.0, 0.7, 0.86))
    return obj


def station_floor():
    slab = dw.box("StationFloor", (4.0, 4.0, 0.16), (0, 0, 0.08))
    dw.add_panel_grooves(slab, cuts=4, depth=0.012, axis="X")
    return slab


def station_wall():
    wall = dw.box("StationWall", (4.0, 0.18, 3.2), (0, 0, 1.6))
    dw.bevel(wall, 0.02, 2)
    dw.add_panel_grooves(wall, cuts=4, depth=0.014, axis="X")
    trim = dw.box("StationWallTrim", (4.0, 0.22, 0.12), (0, 0, 3.14))
    return dw.join([wall, trim], "SM_StationWall")


def station_wall_door():
    wall = station_wall()
    cutter = dw.box("DoorwayCut", (1.28, 0.4, 2.32), (0, 0, 1.16))
    dw.boolean(wall, cutter)
    return wall


def station_ceiling():
    slab = dw.box("StationCeiling", (4.0, 4.0, 0.12), (0, 0, 0.06))
    light = dw.box("StationLight", (1.6, 0.28, 0.04), (0, 0, -0.02))
    return dw.join([slab, light], "SM_StationCeiling")


def station_corner():
    a = dw.box("CornerA", (4.0, 0.18, 3.2), (0, 1.91, 1.6))
    b = dw.box("CornerB", (0.18, 4.0, 3.2), (1.91, 0, 1.6))
    return dw.join([a, b], "SM_StationCorner")


def station_pillar():
    col = dw.box("Pillar", (0.38, 0.38, 3.2), (0, 0, 1.6))
    dw.bevel(col, 0.03, 2)
    base = dw.box("PillarBase", (0.52, 0.52, 0.12), (0, 0, 0.06))
    cap = dw.box("PillarCap", (0.52, 0.52, 0.12), (0, 0, 3.14))
    return dw.join([col, base, cap], "SM_StationPillar")


def station_doorframe():
    frame = dw.box("StationDoorFrame", (1.4, 0.22, 2.4), (0, 0, 1.2))
    dw.boolean(frame, dw.box("StationDoorCut", (1.12, 0.4, 2.2), (0, 0, 1.12)))
    return frame


PROPS = [
    ("SM_LootCrate", lambda: crate("SM_LootCrate", (0.86, 0.58, 0.48)), (0.42, 0.40, 0.36), 0.12, 0.55, False),
    ("SM_LootCrateLarge", lambda: crate("SM_LootCrateLarge", (1.20, 0.82, 0.72)), (0.40, 0.38, 0.34), 0.18, 0.58, False),
    ("SM_VaultTerminal", vault_terminal, (0.28, 0.30, 0.32), 0.45, 0.42, False),
    ("SM_Locker", locker, (0.33, 0.34, 0.30), 0.55, 0.40, False),
    ("SM_DisplayCase", display_case, (0.30, 0.32, 0.34), 0.35, 0.28, False),
    ("SM_CoverLow", cover_low, (0.36, 0.33, 0.28), 0.25, 0.62, False),
    ("SM_CoverHigh", cover_high, (0.32, 0.31, 0.29), 0.30, 0.58, False),
    ("SM_CoverCrateStack", cover_crate_stack, (0.41, 0.39, 0.35), 0.12, 0.56, False),
    ("SM_Door", door, (0.30, 0.31, 0.33), 0.50, 0.40, False),
    ("SM_CasinoSlots", slot_machine, (0.18, 0.12, 0.16), 0.35, 0.38, False),
    ("SM_CasinoRoulette", roulette_table, (0.12, 0.28, 0.16), 0.08, 0.48, False),
    ("SM_CasinoBlackjack", lambda: casino_table("Blackjack"), (0.10, 0.26, 0.14), 0.08, 0.50, False),
    ("SM_CasinoDice", dice_table, (0.14, 0.22, 0.18), 0.10, 0.50, False),
    ("SM_StationFloor", station_floor, (0.28, 0.28, 0.29), 0.22, 0.62, False),
    ("SM_StationWall", station_wall, (0.34, 0.33, 0.31), 0.28, 0.55, False),
    ("SM_StationWallDoor", station_wall_door, (0.34, 0.33, 0.31), 0.28, 0.55, False),
    ("SM_StationCeiling", station_ceiling, (0.26, 0.26, 0.27), 0.20, 0.60, False),
    ("SM_StationCorner", station_corner, (0.34, 0.33, 0.31), 0.28, 0.55, False),
    ("SM_StationPillar", station_pillar, (0.30, 0.30, 0.31), 0.40, 0.48, False),
    ("SM_StationDoorFrame", station_doorframe, (0.27, 0.28, 0.30), 0.48, 0.42, False),
]


def export_prop(stem, obj):
    extras = [o for o in bpy_objects() if o.type == "EMPTY" and o.name.startswith("SOCKET_")]
    meshes = [obj] + extras
    fbx = os.path.join(dw.CONTENT_MODELS, "Props", f"{stem}.fbx")
    glb = os.path.join(dw.CONTENT_MODELS, "Props", f"{stem}.glb")
    dw.export_fbx(fbx, meshes)
    dw.export_gltf(glb, meshes)


def bpy_objects():
    import bpy
    return list(bpy.context.scene.objects)


def build_one(stem, builder, color, metallic, roughness, yellow):
    dw.reset_scene()
    dw.ensure_dirs()
    tex = dw.generate_pbr_set(stem, color, metallic=metallic, roughness=roughness, yellow_bands=yellow, seed=sum(ord(ch) for ch in stem) % 1000)
    mat = dw.make_textured_material("M_" + stem, tex["BC"], tex["N"], tex["ORM"])
    obj = builder()
    obj.name = stem
    finish(obj, stem, mat)
    dw.save_blend(os.path.join(dw.SOURCE_ART, "Props", f"{stem}.blend"))
    export_prop(stem, bpy_mesh(stem))
    print("Built", stem)


def bpy_mesh(stem):
    import bpy
    for obj in bpy.context.scene.objects:
        if obj.type == "MESH" and obj.name.startswith(stem) and obj.name.endswith("_LOD0"):
            return obj
    raise RuntimeError("Missing LOD0 for " + stem)


def render_sheet():
    dw.reset_scene()
    dw.ensure_dirs()
    dw.setup_preview_world()
    # Simple lineup of a few representative props rebuilt quickly for the preview.
    samples = [
        (crate("PreviewCrate", (0.86, 0.58, 0.48)), (-2.4, 0, 0)),
        (vault_terminal(), (-1.2, 0, 0)),
        (cover_low(), (0.4, 0, 0)),
        (slot_machine(), (2.2, 0, 0)),
    ]
    mat = dw.make_material("PreviewProp", (0.4, 0.38, 0.34), 0.5, 0.25)
    for obj, loc in samples:
        obj.location = loc
        dw.assign_material(obj, mat)
    path = os.path.join(dw.CONTENT_MODELS, "Previews", "Props.png")
    dw.render_preview(path, (0.2, -7.5, 3.2), (0, 0, 0.8))
    return path


def main():
    dw.ensure_dirs()
    wanted = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
    for stem, builder, color, metallic, roughness, yellow in PROPS:
        if wanted and stem not in wanted:
            continue
        build_one(stem, builder, color, metallic, roughness, yellow)
    if not wanted:
        render_sheet()


if __name__ == "__main__":
    main()
