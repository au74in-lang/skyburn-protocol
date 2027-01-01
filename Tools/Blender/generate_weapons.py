# Original Skyburn Protocol firearms. Grip pivot, SOCKET_Muzzle and SOCKET_Sight.
# blender --background --python Tools/Blender/generate_weapons.py

from __future__ import annotations

import math
import os
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import dw_mesh as dw


def gun_material(stem, color, seed):
    tex = dw.generate_pbr_set(stem, color, metallic=0.72, roughness=0.34, panel=True, wear=0.22, seed=seed, size=512)
    return dw.make_textured_material("M_" + stem, tex["BC"], tex["N"], tex["ORM"])


def pistol():
    slide = dw.box("Slide", (0.032, 0.20, 0.038), (0, 0.04, 0.055))
    dw.bevel(slide, 0.004, 2)
    barrel = dw.cylinder("Barrel", 0.009, 0.06, (0, 0.16, 0.055), rotation=(math.radians(90), 0, 0), verts=12)
    frame = dw.box("Frame", (0.028, 0.14, 0.03), (0, 0.01, 0.028))
    grip = dw.box("Grip", (0.03, 0.045, 0.11), (0, -0.03, -0.03))
    grip.rotation_euler = (math.radians(12), 0, 0)
    dw.apply_object(grip)
    trigger = dw.box("TriggerGuard", (0.012, 0.04, 0.03), (0, 0.01, 0.0))
    mag = dw.box("Mag", (0.022, 0.03, 0.08), (0, -0.028, -0.02))
    sight_f = dw.box("SightF", (0.006, 0.01, 0.012), (0, 0.13, 0.08))
    sight_r = dw.box("SightR", (0.018, 0.012, 0.012), (0, -0.05, 0.08))
    obj = dw.join([slide, barrel, frame, grip, trigger, mag, sight_f, sight_r], "SM_ScrapPistol")
    dw.add_empty("SOCKET_Muzzle", (0.0, 0.195, 0.055), 0.03)
    dw.add_empty("SOCKET_Sight", (0.0, -0.02, 0.09), 0.03)
    dw.add_empty("SOCKET_Grip", (0.0, -0.03, -0.02), 0.03)
    return obj


def smg():
    receiver = dw.box("Receiver", (0.042, 0.28, 0.07), (0, 0.04, 0.04))
    dw.bevel(receiver, 0.005, 2)
    barrel = dw.cylinder("SMGBarrel", 0.011, 0.16, (0, 0.24, 0.05), rotation=(math.radians(90), 0, 0), verts=12)
    shroud = dw.cylinder("Shroud", 0.02, 0.12, (0, 0.20, 0.05), rotation=(math.radians(90), 0, 0), verts=12)
    mag = dw.box("SMGMag", (0.024, 0.05, 0.16), (0, 0.02, -0.08))
    grip = dw.box("SMGGrip", (0.03, 0.04, 0.11), (0, -0.06, -0.04))
    stock = dw.box("SMGStock", (0.02, 0.16, 0.04), (0, -0.20, 0.03))
    rail = dw.box("SMGRail", (0.02, 0.16, 0.012), (0, 0.06, 0.082))
    sight = dw.box("SMGSight", (0.018, 0.04, 0.03), (0, 0.02, 0.10))
    obj = dw.join([receiver, barrel, shroud, mag, grip, stock, rail, sight], "SM_DriftSMG")
    dw.add_empty("SOCKET_Muzzle", (0.0, 0.325, 0.05), 0.03)
    dw.add_empty("SOCKET_Sight", (0.0, 0.02, 0.12), 0.03)
    dw.add_empty("SOCKET_Grip", (0.0, -0.06, -0.03), 0.03)
    return obj


def rifle():
    receiver = dw.box("RifleReceiver", (0.046, 0.34, 0.075), (0, 0.02, 0.045))
    dw.bevel(receiver, 0.005, 2)
    barrel = dw.cylinder("RifleBarrel", 0.012, 0.32, (0, 0.34, 0.055), rotation=(math.radians(90), 0, 0), verts=14)
    handguard = dw.box("Handguard", (0.05, 0.22, 0.055), (0, 0.26, 0.04))
    mag = dw.box("RifleMag", (0.026, 0.06, 0.14), (0, 0.04, -0.07))
    grip = dw.box("RifleGrip", (0.03, 0.042, 0.12), (0, -0.08, -0.04))
    stock = dw.box("RifleStock", (0.028, 0.22, 0.06), (0, -0.26, 0.03))
    pad = dw.box("StockPad", (0.032, 0.03, 0.08), (0, -0.38, 0.02))
    scope = dw.cylinder("Scope", 0.018, 0.14, (0, 0.04, 0.11), rotation=(math.radians(90), 0, 0), verts=14)
    mount = dw.box("ScopeMount", (0.016, 0.08, 0.02), (0, 0.04, 0.088))
    obj = dw.join([receiver, barrel, handguard, mag, grip, stock, pad, scope, mount], "SM_DriftRifle")
    dw.add_empty("SOCKET_Muzzle", (0.0, 0.505, 0.055), 0.03)
    dw.add_empty("SOCKET_Sight", (0.0, 0.04, 0.13), 0.03)
    dw.add_empty("SOCKET_Grip", (0.0, -0.08, -0.03), 0.03)
    return obj


def shotgun():
    receiver = dw.box("SGReceiver", (0.05, 0.26, 0.08), (0, 0.0, 0.04))
    dw.bevel(receiver, 0.006, 2)
    barrel = dw.cylinder("SGBarrel", 0.016, 0.42, (0, 0.32, 0.06), rotation=(math.radians(90), 0, 0), verts=14)
    tube = dw.cylinder("SGTube", 0.012, 0.34, (0, 0.28, 0.028), rotation=(math.radians(90), 0, 0), verts=12)
    pump = dw.box("SGPump", (0.046, 0.12, 0.04), (0, 0.20, 0.02))
    grip = dw.box("SGGrip", (0.032, 0.045, 0.12), (0, -0.08, -0.04))
    stock = dw.box("SGStock", (0.03, 0.24, 0.07), (0, -0.26, 0.025))
    bead = dw.box("SGBead", (0.008, 0.01, 0.012), (0, 0.50, 0.082))
    obj = dw.join([receiver, barrel, tube, pump, grip, stock, bead], "SM_ScatterShotgun")
    dw.add_empty("SOCKET_Muzzle", (0.0, 0.535, 0.06), 0.03)
    dw.add_empty("SOCKET_Sight", (0.0, 0.08, 0.09), 0.03)
    dw.add_empty("SOCKET_Grip", (0.0, -0.08, -0.03), 0.03)
    return obj


WEAPONS = [
    ("SM_ScrapPistol", pistol, (0.22, 0.22, 0.20), 7),
    ("SM_DriftSMG", smg, (0.18, 0.20, 0.22), 13),
    ("SM_DriftRifle", rifle, (0.16, 0.18, 0.16), 19),
    ("SM_ScatterShotgun", shotgun, (0.20, 0.17, 0.14), 29),
]


def finish_weapon(obj, stem, mat):
    dw.smart_uv(obj)
    dw.assign_material(obj, mat)
    dw.set_origin_world(obj, (0.0, -0.04, -0.02))
    lods = dw.make_lods(obj)
    lods[0].name = f"{stem}_LOD0"
    dw.add_ucx(lods[0], scale=0.95)
    return lods[0]


def export_weapon(stem, obj):
    extras = [o for o in __import__("bpy").context.scene.objects if o.type == "EMPTY"]
    meshes = [obj] + extras
    fbx = os.path.join(dw.CONTENT_MODELS, "Weapons", f"{stem}.fbx")
    glb = os.path.join(dw.CONTENT_MODELS, "Weapons", f"{stem}.glb")
    dw.export_fbx(fbx, meshes)
    dw.export_gltf(glb, meshes)


def main():
    dw.ensure_dirs()
    wanted = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
    preview_built = False
    for stem, builder, color, seed in WEAPONS:
        if wanted and stem not in wanted:
            continue
        dw.reset_scene()
        mat = gun_material(stem, color, seed)
        obj = builder()
        finish_weapon(obj, stem, mat)
        dw.save_blend(os.path.join(dw.SOURCE_ART, "Weapons", f"{stem}.blend"))
        lod0 = None
        import bpy
        for candidate in bpy.context.scene.objects:
            if candidate.type == "MESH" and candidate.name.endswith("_LOD0"):
                lod0 = candidate
                break
        export_weapon(stem, lod0)
        print("Built", stem)
        if not preview_built and not wanted:
            dw.setup_preview_world()
            path = os.path.join(dw.CONTENT_MODELS, "Previews", f"{stem}.png")
            dw.render_preview(path, (0.35, -0.55, 0.22), (0, 0.05, 0.04), (1280, 720))
            preview_built = True


if __name__ == "__main__":
    main()
