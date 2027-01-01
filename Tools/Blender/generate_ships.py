# Original Skyburn Protocol ship hulls. Meters, Z-up, +Y forward.
# blender --background --python Tools/Blender/generate_ships.py

from __future__ import annotations

import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import dw_mesh as dw


def rounded_ring(bm, y, half_w, z0, z1, chamfer, segs=2):
    hw = max(half_w, 0.05)
    ch = min(chamfer, hw * 0.45, max((z1 - z0) * 0.35, 0.02))
    pts = []
    corners = [
        (-hw + ch, z0, 0),
        (hw - ch, z0, 0),
        (hw, z0 + ch, 1),
        (hw, z1 - ch, 1),
        (hw - ch, z1, 2),
        (-hw + ch, z1, 2),
        (-hw, z1 - ch, 3),
        (-hw, z0 + ch, 3),
    ]
    # Build a closed chamfered rectangle in XZ at Y.
    outline = [
        (-hw + ch, z0),
        (hw - ch, z0),
        (hw, z0 + ch),
        (hw, z1 - ch),
        (hw - ch, z1),
        (-hw + ch, z1),
        (-hw, z1 - ch),
        (-hw, z0 + ch),
    ]
    verts = [bm.verts.new((x, y, z)) for x, z in outline]
    return verts


def loft_hull(name, sections, col):
    bm = bmesh.new()
    rings = []
    for y, half_w, z0, z1, chamfer in sections:
        rings.append(rounded_ring(bm, y, half_w, z0, z1, chamfer))
    bm.verts.ensure_lookup_table()
    for a, b in zip(rings, rings[1:]):
        count = len(a)
        for i in range(count):
            bm.faces.new((a[i], a[(i + 1) % count], b[(i + 1) % count], b[i]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    obj = dw.new_mesh_object(name, bm, col)
    dw.bevel(obj, width=0.025, segments=2)
    dw.shade_smooth(obj)
    return obj


def wing(name, root, tip, thickness, col):
    bm = bmesh.new()
    rx, ry, rz = root
    tx, ty, tz = tip
    hw = thickness * 0.5
    coords = [
        (rx, ry + 0.55, rz - hw),
        (rx, ry - 0.70, rz - hw),
        (tx, ty - 0.18, tz - hw * 0.4),
        (tx, ty + 0.22, tz - hw * 0.4),
        (rx, ry + 0.55, rz + hw),
        (rx, ry - 0.70, rz + hw),
        (tx, ty - 0.18, tz + hw * 0.4),
        (tx, ty + 0.22, tz + hw * 0.4),
    ]
    verts = [bm.verts.new(c) for c in coords]
    faces = [
        (0, 1, 2, 3),
        (4, 7, 6, 5),
        (0, 4, 5, 1),
        (1, 5, 6, 2),
        (2, 6, 7, 3),
        (3, 7, 4, 0),
    ]
    for f in faces:
        bm.faces.new([verts[i] for i in f])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    obj = dw.new_mesh_object(name, bm, col)
    dw.bevel(obj, 0.02, 2)
    dw.shade_smooth(obj)
    return obj


def landing_gear(prefix, feet, col, strut_h=0.85):
    parts = []
    for i, (x, y) in enumerate(feet):
        strut = dw.cylinder(f"{prefix}_Strut_{i}", 0.07, strut_h, (x, y, strut_h * 0.5), verts=12, col=col)
        pad = dw.cylinder(f"{prefix}_Pad_{i}", 0.22, 0.08, (x, y, 0.04), verts=16, col=col)
        knee = dw.box(f"{prefix}_Knee_{i}", (0.16, 0.22, 0.12), (x, y, strut_h * 0.72), col=col)
        parts.extend([strut, pad, knee])
    gear = dw.join(parts, f"{prefix}_Gear")
    dw.set_origin_world(gear, (0.0, 0.0, 0.0))
    dw.shade_smooth(gear)
    return gear


def make_canopy(name, size, location, col, tint=(0.15, 0.28, 0.38)):
    obj = dw.box(name, size, location, col=col)
    dw.bevel(obj, 0.04, 3)
    dw.shade_smooth(obj)
    mat = dw.make_material(name + "_Glass", tint, roughness=0.08, metallic=0.05, alpha=0.38)
    dw.assign_material(obj, mat)
    return obj


def engine(name, radius, length, location, col):
    body = dw.cylinder(name + "_Body", radius, length, location, rotation=(math.radians(90), 0, 0), verts=20, col=col)
    nozzle = dw.cone(
        name + "_Nozzle",
        radius * 0.92,
        radius * 0.62,
        length * 0.28,
        (location[0], location[1] - length * 0.58, location[2]),
        rotation=(math.radians(90), 0, 0),
        verts=20,
        col=col,
    )
    glow = dw.cylinder(
        name + "_Glow",
        radius * 0.5,
        0.04,
        (location[0], location[1] - length * 0.72, location[2]),
        rotation=(math.radians(90), 0, 0),
        verts=16,
        col=col,
    )
    dw.assign_material(glow, dw.make_material(name + "_Emit", (0.2, 0.55, 1.0), 0.25, 0.0, emission=(0.3, 0.7, 1.0), emission_strength=8.0))
    joined = dw.join([body, nozzle, glow], name)
    dw.shade_smooth(joined)
    return joined


def finish_part(obj, asset_stem, material, lods=True):
    dw.smart_uv(obj)
    dw.assign_material(obj, material)
    parts = dw.make_lods(obj) if lods else [obj]
    if lods:
        parts[0].name = f"{asset_stem}_LOD0"
    dw.add_ucx(parts[0])
    return parts


def build_loan_skiff():
    dw.reset_scene()
    dw.ensure_dirs()
    col = dw.collection("LoanSkiff")
    tex = dw.generate_pbr_set("SM_LoanSkiff", (0.62, 0.58, 0.42), metallic=0.35, roughness=0.48, yellow_bands=True, seed=11)
    hull_mat = dw.make_textured_material("M_LoanSkiff", tex["BC"], tex["N"], tex["ORM"])
    metal = dw.make_material("M_LoanSkiffMetal", (0.18, 0.18, 0.2), 0.38, 0.82)
    yellow = dw.make_material("M_RentalYellow", (0.92, 0.74, 0.08), 0.42, 0.05)

    hull = loft_hull(
        "SM_LoanSkiff_Hull",
        [
            (-3.6, 1.55, 0.55, 2.35, 0.12),
            (-2.2, 1.85, 0.42, 2.55, 0.14),
            (0.4, 1.90, 0.40, 2.62, 0.14),
            (2.4, 1.70, 0.48, 2.40, 0.16),
            (3.7, 1.15, 0.62, 2.05, 0.18),
        ],
        col,
    )
    stripe_l = dw.box("RentalStripeL", (0.04, 5.6, 0.28), (-1.92, -0.2, 1.55), col=col)
    stripe_r = dw.box("RentalStripeR", (0.04, 5.6, 0.28), (1.92, -0.2, 1.55), col=col)
    dw.assign_material(stripe_l, yellow)
    dw.assign_material(stripe_r, yellow)
    text_l = dw.text_mesh("RentalTextL", "RENTAL", 0.42, 0.02, (-1.98, -0.15, 1.95), (math.radians(90), 0, math.radians(-90)), col)
    text_r = dw.text_mesh("RentalTextR", "RENTAL", 0.42, 0.02, (1.98, -0.15, 1.95), (math.radians(90), 0, math.radians(90)), col)
    dw.assign_material(text_l, yellow)
    dw.assign_material(text_r, yellow)
    hull = dw.join([hull, stripe_l, stripe_r, text_l, text_r], "SM_LoanSkiff_Hull")

    canopy = make_canopy("SM_LoanSkiff_Canopy", (1.7, 1.8, 0.55), (0.0, 1.55, 2.55), col)
    gear = landing_gear("SM_LoanSkiff", [(-1.25, 2.1), (1.25, 2.1), (-1.35, -2.3), (1.35, -2.3)], col, 0.72)
    dw.assign_material(gear, metal)
    eng_l = engine("SM_LoanSkiff_EngineL", 0.38, 1.15, (-0.85, -3.85, 1.35), col)
    eng_r = engine("SM_LoanSkiff_EngineR", 0.38, 1.15, (0.85, -3.85, 1.35), col)
    dw.assign_material(eng_l, metal)
    dw.assign_material(eng_r, metal)

    sock_l = dw.add_empty("SOCKET_Thruster_L", (-0.85, -4.55, 1.35), col=col)
    sock_r = dw.add_empty("SOCKET_Thruster_R", (0.85, -4.55, 1.35), col=col)
    sock_canopy = dw.add_empty("SOCKET_Canopy", (0.0, 1.55, 2.55), col=col)
    sock_gear = dw.add_empty("SOCKET_Gear", (0.0, 0.0, 0.0), col=col)

    finish_part(hull, "SM_LoanSkiff_Hull", hull_mat)
    finish_part(canopy, "SM_LoanSkiff_Canopy", canopy.active_material, lods=True)
    finish_part(gear, "SM_LoanSkiff_Gear", metal)
    finish_part(eng_l, "SM_LoanSkiff_EngineL", metal)
    finish_part(eng_r, "SM_LoanSkiff_EngineR", metal)

    root = dw.add_empty("SK_LoanSkiff_Root", (0, 0, 0), 0.4, col)
    for obj in list(col.objects):
        if obj != root and obj.parent is None:
            dw.parent(obj, root)

    dw.setup_preview_world()
    preview = os.path.join(dw.CONTENT_MODELS, "Previews", "LoanSkiff.png")
    dw.render_preview(preview, (8.5, -9.5, 4.8), (0, 0, 1.4))
    dw.save_blend(os.path.join(dw.SOURCE_ART, "Ships", "LoanSkiff.blend"))
    export_ship("LoanSkiff", col)
    return preview


def build_needlewake():
    dw.reset_scene()
    dw.ensure_dirs()
    col = dw.collection("Needlewake")
    tex = dw.generate_pbr_set("SM_Needlewake", (0.22, 0.28, 0.34), metallic=0.55, roughness=0.32, seed=21)
    hull_mat = dw.make_textured_material("M_Needlewake", tex["BC"], tex["N"], tex["ORM"])
    metal = dw.make_material("M_NeedlewakeMetal", (0.12, 0.13, 0.15), 0.28, 0.88)
    accent = dw.make_material("M_NeedlewakeAccent", (0.15, 0.55, 0.72), 0.3, 0.4)

    hull = loft_hull(
        "SM_Needlewake_Hull",
        [
            (-5.2, 0.55, 0.85, 1.85, 0.10),
            (-3.4, 0.85, 0.70, 2.05, 0.12),
            (-0.6, 0.95, 0.62, 2.15, 0.14),
            (2.2, 0.72, 0.70, 1.95, 0.12),
            (5.4, 0.18, 0.95, 1.45, 0.08),
        ],
        col,
    )
    wing_l = wing("WingL", (-0.7, -0.4, 1.15), (-4.1, -1.8, 1.05), 0.12, col)
    wing_r = wing("WingR", (0.7, -0.4, 1.15), (4.1, -1.8, 1.05), 0.12, col)
    fin = dw.box("Fin", (0.08, 1.4, 1.15), (0.0, -4.3, 2.35), col=col)
    dw.bevel(fin, 0.02, 2)
    stripe = dw.box("Accent", (0.9, 2.4, 0.06), (0.0, 0.4, 2.16), col=col)
    dw.assign_material(stripe, accent)
    hull = dw.join([hull, wing_l, wing_r, fin, stripe], "SM_Needlewake_Hull")

    canopy = make_canopy("SM_Needlewake_Canopy", (0.85, 1.7, 0.42), (0.0, 1.35, 2.12), col, (0.08, 0.22, 0.32))
    gear = landing_gear("SM_Needlewake", [(-0.55, 1.6), (0.55, 1.6), (0.0, -2.8)], col, 0.78)
    dw.assign_material(gear, metal)
    eng_l = engine("SM_Needlewake_EngineL", 0.28, 1.35, (-0.48, -5.15, 1.28), col)
    eng_r = engine("SM_Needlewake_EngineR", 0.28, 1.35, (0.48, -5.15, 1.28), col)
    dw.assign_material(eng_l, metal)
    dw.assign_material(eng_r, metal)

    dw.add_empty("SOCKET_Thruster_L", (-0.48, -5.95, 1.28), col=col)
    dw.add_empty("SOCKET_Thruster_R", (0.48, -5.95, 1.28), col=col)
    dw.add_empty("SOCKET_Muzzle_L", (-3.6, -1.4, 1.05), col=col)
    dw.add_empty("SOCKET_Muzzle_R", (3.6, -1.4, 1.05), col=col)
    dw.add_empty("SOCKET_Canopy", (0.0, 1.35, 2.12), col=col)

    finish_part(hull, "SM_Needlewake_Hull", hull_mat)
    finish_part(canopy, "SM_Needlewake_Canopy", canopy.active_material)
    finish_part(gear, "SM_Needlewake_Gear", metal)
    finish_part(eng_l, "SM_Needlewake_EngineL", metal)
    finish_part(eng_r, "SM_Needlewake_EngineR", metal)

    dw.setup_preview_world()
    preview = os.path.join(dw.CONTENT_MODELS, "Previews", "Needlewake.png")
    dw.render_preview(preview, (9.5, -10.5, 4.2), (0, 0, 1.3))
    dw.save_blend(os.path.join(dw.SOURCE_ART, "Ships", "Needlewake.blend"))
    export_ship("Needlewake", col)
    return preview


def build_keelrunner():
    dw.reset_scene()
    dw.ensure_dirs()
    col = dw.collection("Keelrunner")
    tex = dw.generate_pbr_set("SM_Keelrunner", (0.38, 0.34, 0.28), metallic=0.42, roughness=0.44, seed=31)
    hull_mat = dw.make_textured_material("M_Keelrunner", tex["BC"], tex["N"], tex["ORM"])
    metal = dw.make_material("M_KeelrunnerMetal", (0.16, 0.16, 0.17), 0.34, 0.8)

    hull = loft_hull(
        "SM_Keelrunner_Hull",
        [
            (-4.4, 1.35, 0.62, 2.45, 0.16),
            (-2.4, 1.70, 0.48, 2.70, 0.18),
            (0.6, 1.75, 0.46, 2.75, 0.18),
            (2.8, 1.45, 0.55, 2.50, 0.16),
            (4.6, 0.70, 0.78, 2.05, 0.14),
        ],
        col,
    )
    wing_l = wing("KeelWingL", (-1.4, -0.2, 1.25), (-2.7, -1.1, 1.15), 0.16, col)
    wing_r = wing("KeelWingR", (1.4, -0.2, 1.25), (2.7, -1.1, 1.15), 0.16, col)
    intake_l = dw.box("IntakeL", (0.28, 1.3, 0.42), (-1.78, 0.6, 1.55), col=col)
    intake_r = dw.box("IntakeR", (0.28, 1.3, 0.42), (1.78, 0.6, 1.55), col=col)
    hull = dw.join([hull, wing_l, wing_r, intake_l, intake_r], "SM_Keelrunner_Hull")

    canopy = make_canopy("SM_Keelrunner_Canopy", (1.35, 1.9, 0.5), (0.0, 1.7, 2.68), col)
    gear = landing_gear("SM_Keelrunner", [(-1.15, 2.2), (1.15, 2.2), (-1.25, -2.6), (1.25, -2.6)], col, 0.8)
    dw.assign_material(gear, metal)
    eng_l = engine("SM_Keelrunner_EngineL", 0.42, 1.25, (-0.95, -4.55, 1.45), col)
    eng_r = engine("SM_Keelrunner_EngineR", 0.42, 1.25, (0.95, -4.55, 1.45), col)
    dw.assign_material(eng_l, metal)
    dw.assign_material(eng_r, metal)

    dw.add_empty("SOCKET_Thruster_L", (-0.95, -5.3, 1.45), col=col)
    dw.add_empty("SOCKET_Thruster_R", (0.95, -5.3, 1.45), col=col)
    dw.add_empty("SOCKET_Muzzle", (0.0, 4.7, 1.35), col=col)
    dw.add_empty("SOCKET_Canopy", (0.0, 1.7, 2.68), col=col)

    finish_part(hull, "SM_Keelrunner_Hull", hull_mat)
    finish_part(canopy, "SM_Keelrunner_Canopy", canopy.active_material)
    finish_part(gear, "SM_Keelrunner_Gear", metal)
    finish_part(eng_l, "SM_Keelrunner_EngineL", metal)
    finish_part(eng_r, "SM_Keelrunner_EngineR", metal)

    dw.setup_preview_world()
    preview = os.path.join(dw.CONTENT_MODELS, "Previews", "Keelrunner.png")
    dw.render_preview(preview, (9.0, -10.0, 5.0), (0, 0, 1.5))
    dw.save_blend(os.path.join(dw.SOURCE_ART, "Ships", "Keelrunner.blend"))
    export_ship("Keelrunner", col)
    return preview


def build_holdfast():
    dw.reset_scene()
    dw.ensure_dirs()
    col = dw.collection("Holdfast")
    tex = dw.generate_pbr_set("SM_Holdfast", (0.30, 0.27, 0.22), metallic=0.48, roughness=0.52, seed=41)
    hull_mat = dw.make_textured_material("M_Holdfast", tex["BC"], tex["N"], tex["ORM"])
    metal = dw.make_material("M_HoldfastMetal", (0.14, 0.14, 0.15), 0.4, 0.78)
    cargo = dw.make_material("M_HoldfastCargo", (0.36, 0.28, 0.18), 0.58, 0.25)

    hull = loft_hull(
        "SM_Holdfast_Hull",
        [
            (-6.4, 2.05, 0.85, 3.55, 0.18),
            (-3.6, 2.35, 0.70, 3.85, 0.20),
            (0.4, 2.40, 0.68, 3.90, 0.20),
            (3.8, 2.15, 0.78, 3.55, 0.18),
            (6.3, 1.35, 1.05, 2.95, 0.16),
        ],
        col,
    )
    pod_l = dw.box("CargoPodL", (1.35, 5.4, 1.7), (-3.05, -0.4, 2.05), col=col)
    pod_r = dw.box("CargoPodR", (1.35, 5.4, 1.7), (3.05, -0.4, 2.05), col=col)
    dw.bevel(pod_l, 0.06, 2)
    dw.bevel(pod_r, 0.06, 2)
    dw.assign_material(pod_l, cargo)
    dw.assign_material(pod_r, cargo)
    hull = dw.join([hull, pod_l, pod_r], "SM_Holdfast_Hull")

    canopy = make_canopy("SM_Holdfast_Canopy", (1.8, 2.1, 0.62), (0.0, 3.3, 3.55), col, (0.12, 0.2, 0.24))
    gear = landing_gear("SM_Holdfast", [(-1.7, 3.4), (1.7, 3.4), (-1.9, -4.2), (1.9, -4.2)], col, 1.05)
    dw.assign_material(gear, metal)

    engines = []
    sockets = [(-1.35, 2.55), (1.35, 2.55), (-1.35, 1.45), (1.35, 1.45)]
    for i, (x, z) in enumerate(sockets):
        eng = engine(f"SM_Holdfast_Engine{i+1}", 0.40, 1.45, (x, -6.55, z), col)
        dw.assign_material(eng, metal)
        engines.append(eng)
        dw.add_empty(f"SOCKET_Thruster_{i+1}", (x, -7.4, z), col=col)

    dw.add_empty("SOCKET_Canopy", (0.0, 3.3, 3.55), col=col)
    dw.add_empty("SOCKET_Cargo_L", (-3.15, -0.4, 2.05), col=col)
    dw.add_empty("SOCKET_Cargo_R", (3.15, -0.4, 2.05), col=col)
    dw.add_empty("SOCKET_Muzzle", (0.0, 6.4, 1.9), col=col)

    finish_part(hull, "SM_Holdfast_Hull", hull_mat)
    finish_part(canopy, "SM_Holdfast_Canopy", canopy.active_material)
    finish_part(gear, "SM_Holdfast_Gear", metal)
    for eng in engines:
        finish_part(eng, eng.name, metal)

    dw.setup_preview_world()
    preview = os.path.join(dw.CONTENT_MODELS, "Previews", "Holdfast.png")
    dw.render_preview(preview, (12.0, -13.0, 6.5), (0, 0, 2.0))
    dw.save_blend(os.path.join(dw.SOURCE_ART, "Ships", "Holdfast.blend"))
    export_ship("Holdfast", col)
    return preview


def export_ship(name, col):
    meshes = [
        o
        for o in col.objects
        if o.type in {"MESH", "EMPTY"}
        and "_LOD1" not in o.name
        and "_LOD2" not in o.name
        and not o.name.startswith("UCX_")
    ]
    fbx = os.path.join(dw.CONTENT_MODELS, "Ships", f"SM_{name}.fbx")
    glb = os.path.join(dw.CONTENT_MODELS, "Ships", f"SM_{name}.glb")
    dw.export_fbx(fbx, meshes, skeletal=False)
    dw.export_gltf(glb, meshes)
    print(f"Exported {name}: {fbx}")


def main():
    builds = {
        "LoanSkiff": build_loan_skiff,
        "Needlewake": build_needlewake,
        "Keelrunner": build_keelrunner,
        "Holdfast": build_holdfast,
    }
    wanted = sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else []
    names = wanted or list(builds)
    for name in names:
        print("Building", name)
        builds[name]()


if __name__ == "__main__":
    main()
