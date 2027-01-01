# Skyburn Protocol pilots from MakeHuman CC0 bodies, clothes, and skins.
# Male and female are scaled to the same 1.78 m height and share the UE5 Manny bone names.
# blender --background --python Tools/Blender/generate_characters.py

from __future__ import annotations

import math
import os
import shutil
import sys

import bpy
from mathutils import Vector

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import dw_mesh as dw

MH = os.path.join(dw.SOURCE_ART, "ThirdParty", "MakeHuman")
TARGET_HEIGHT = 1.78

MANNY_BONES = [
    ("root", None, (0.0, 0.0, 0.0), (0.0, 0.0, 0.08)),
    ("pelvis", "root", (0.0, 0.0, 0.96), (0.0, 0.0, 1.04)),
    ("spine_01", "pelvis", (0.0, 0.0, 1.04), (0.0, 0.0, 1.14)),
    ("spine_02", "spine_01", (0.0, 0.0, 1.14), (0.0, 0.0, 1.24)),
    ("spine_03", "spine_02", (0.0, 0.0, 1.24), (0.0, 0.0, 1.34)),
    ("spine_04", "spine_03", (0.0, 0.0, 1.34), (0.0, 0.0, 1.44)),
    ("spine_05", "spine_04", (0.0, 0.0, 1.44), (0.0, 0.0, 1.52)),
    ("neck_01", "spine_05", (0.0, 0.0, 1.52), (0.0, 0.0, 1.58)),
    ("neck_02", "neck_01", (0.0, 0.0, 1.58), (0.0, 0.0, 1.64)),
    ("head", "neck_02", (0.0, 0.0, 1.64), (0.0, 0.0, 1.78)),
    ("clavicle_l", "spine_05", (0.04, 0.02, 1.44), (0.16, 0.02, 1.42)),
    ("upperarm_l", "clavicle_l", (0.16, 0.02, 1.42), (0.42, 0.02, 1.28)),
    ("lowerarm_l", "upperarm_l", (0.42, 0.02, 1.28), (0.64, 0.04, 1.16)),
    ("hand_l", "lowerarm_l", (0.64, 0.04, 1.16), (0.74, 0.06, 1.10)),
    ("clavicle_r", "spine_05", (-0.04, 0.02, 1.44), (-0.16, 0.02, 1.42)),
    ("upperarm_r", "clavicle_r", (-0.16, 0.02, 1.42), (-0.42, 0.02, 1.28)),
    ("lowerarm_r", "upperarm_r", (-0.42, 0.02, 1.28), (-0.64, 0.04, 1.16)),
    ("hand_r", "lowerarm_r", (-0.64, 0.04, 1.16), (-0.74, 0.06, 1.10)),
    ("thigh_l", "pelvis", (0.10, 0.0, 0.94), (0.11, 0.02, 0.52)),
    ("calf_l", "thigh_l", (0.11, 0.02, 0.52), (0.11, 0.0, 0.10)),
    ("foot_l", "calf_l", (0.11, 0.0, 0.10), (0.11, 0.12, 0.03)),
    ("ball_l", "foot_l", (0.11, 0.12, 0.03), (0.11, 0.20, 0.02)),
    ("thigh_r", "pelvis", (-0.10, 0.0, 0.94), (-0.11, 0.02, 0.52)),
    ("calf_r", "thigh_r", (-0.11, 0.02, 0.52), (-0.11, 0.0, 0.10)),
    ("foot_r", "calf_r", (-0.11, 0.0, 0.10), (-0.11, 0.12, 0.03)),
    ("ball_r", "foot_r", (-0.11, 0.12, 0.03), (-0.11, 0.20, 0.02)),
    ("ik_foot_root", "root", (0.0, 0.0, 0.0), (0.0, 0.0, 0.08)),
    ("ik_foot_l", "ik_foot_root", (0.11, 0.0, 0.10), (0.11, 0.12, 0.03)),
    ("ik_foot_r", "ik_foot_root", (-0.11, 0.0, 0.10), (-0.11, 0.12, 0.03)),
    ("ik_hand_root", "root", (0.0, 0.0, 0.0), (0.0, 0.0, 0.08)),
    ("ik_hand_gun", "ik_hand_root", (0.20, 0.10, 1.20), (0.28, 0.16, 1.20)),
    ("ik_hand_r", "ik_hand_gun", (-0.18, 0.08, 1.18), (-0.28, 0.12, 1.16)),
    ("ik_hand_l", "ik_hand_gun", (0.18, 0.08, 1.18), (0.28, 0.12, 1.16)),
]


def import_obj(path, name):
    before = set(bpy.context.scene.objects)
    bpy.ops.wm.obj_import(filepath=path)
    imported = [o for o in bpy.context.scene.objects if o not in before and o.type == "MESH"]
    if not imported:
        raise RuntimeError("No mesh imported from " + path)
    obj = imported[0]
    obj.name = name
    if len(imported) > 1:
        obj = dw.join(imported, name)
    return obj


def world_bbox(obj):
    bpy.context.view_layer.update()
    corners = [obj.matrix_world @ Vector(c) for c in obj.bound_box]
    min_v = Vector((min(v.x for v in corners), min(v.y for v in corners), min(v.z for v in corners)))
    max_v = Vector((max(v.x for v in corners), max(v.y for v in corners), max(v.z for v in corners)))
    return min_v, max_v


def normalize_character_mesh(obj, target_height=TARGET_HEIGHT):
    min_v, max_v = world_bbox(obj)
    height = max_v.z - min_v.z
    if height <= 0.001:
        raise RuntimeError(obj.name + " has no height")
    scale = target_height / height
    obj.scale = (scale, scale, scale)
    dw.apply_object(obj)
    min_v, max_v = world_bbox(obj)
    obj.location.z -= min_v.z
    obj.location.x -= (min_v.x + max_v.x) * 0.5
    obj.location.y -= (min_v.y + max_v.y) * 0.5
    dw.apply_object(obj, loc=True, rot=True, scale=True)
    return scale


def apply_uniform_scale(obj, scale):
    obj.scale = (scale, scale, scale)
    dw.apply_object(obj)
    return obj


def fit_clothing(cloth, body, floor=False, top=False):
    bmin, bmax = world_bbox(body)
    cmin, cmax = world_bbox(cloth)
    cloth.location.x += ((bmin.x + bmax.x) - (cmin.x + cmax.x)) * 0.5
    cloth.location.y += ((bmin.y + bmax.y) - (cmin.y + cmax.y)) * 0.5
    if floor:
        cloth.location.z += bmin.z - cmin.z
    elif top:
        cloth.location.z += bmax.z - cmax.z + 0.01
    else:
        cloth.location.z += ((bmin.z + bmax.z) - (cmin.z + cmax.z)) * 0.5
    dw.apply_object(cloth, loc=True, rot=True, scale=True)
    return cloth


def inflate_mesh(obj, offset):
    import bmesh

    mesh = obj.data
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bm.normal_update()
    for vert in bm.verts:
        vert.co += vert.normal.normalized() * offset
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    return obj


def delete_verts(obj, predicate):
    import bmesh

    mesh = obj.data
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bm.verts.ensure_lookup_table()
    doomed = [vert for vert in bm.verts if predicate(obj.matrix_world @ vert.co)]
    if doomed:
        bmesh.ops.delete(bm, geom=doomed, context="VERTS")
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    return obj


def make_covering_suit(body, name):
    suit = dw.duplicate(body, name)
    inflate_mesh(suit, 0.020)
    delete_verts(
        suit,
        lambda p: p.z > 1.53 or p.z < 0.07 or (abs(p.x) > 0.48 and 0.92 < p.z < 1.30),
    )
    inflate_mesh(suit, 0.004)
    return suit


def mask_body_under_clothes(body):
    def uncovered(point):
        hand = abs(point.x) > 0.46 and 0.90 < point.z < 1.32
        head = point.z >= 1.48
        foot = point.z <= 0.10
        return not (hand or head or foot)

    delete_verts(body, uncovered)
    return body


def image_material(name, path, roughness=0.55, metallic=0.0):
    mat = dw.make_material(name, (0.7, 0.6, 0.55), roughness, metallic)
    if os.path.isfile(path):
        nodes = mat.node_tree.nodes
        links = mat.node_tree.links
        bsdf = next(n for n in nodes if n.type == "BSDF_PRINCIPLED")
        tex = nodes.new("ShaderNodeTexImage")
        tex.image = bpy.data.images.load(path, check_existing=True)
        tex.label = "BaseColor"
        links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    return mat


def build_armature(name):
    arm_data = bpy.data.armatures.new(name)
    arm_obj = bpy.data.objects.new(name, arm_data)
    dw.link(arm_obj)
    dw.activate(arm_obj)
    bpy.ops.object.mode_set(mode="EDIT")
    edit_bones = arm_data.edit_bones
    created = {}
    for bone_name, parent, head, tail in MANNY_BONES:
        bone = edit_bones.new(bone_name)
        bone.head = head
        bone.tail = tail
        created[bone_name] = bone
        if parent:
            bone.parent = created[parent]
    bpy.ops.object.mode_set(mode="OBJECT")
    return arm_obj


def bind(mesh, armature):
    dw.deselect()
    mesh.select_set(True)
    armature.select_set(True)
    bpy.context.view_layer.objects.active = armature
    bpy.ops.object.parent_set(type="ARMATURE_AUTO")


def make_helmet(name):
    shell = dw.sphere(name, 0.13, (0.0, 0.02, 1.68), segments=20, rings=12)
    visor = dw.box(name + "_Visor", (0.18, 0.04, 0.07), (0.0, 0.12, 1.66))
    helmet = dw.join([shell, visor], name)
    dw.assign_material(helmet, dw.make_material(name + "_Mat", (0.18, 0.19, 0.20), 0.35, 0.55))
    return helmet


def copy_tex(src, dest_name):
    dest = os.path.join(dw.TEX_DIR, dest_name)
    if os.path.isfile(src) and os.path.abspath(src) != os.path.abspath(dest):
        shutil.copy2(src, dest)
    elif not os.path.isfile(dest):
        print("Missing texture", src, "and", dest)
    return dest if os.path.isfile(dest) else src


def add_simple_action(armature, name, frames):
    action = bpy.data.actions.new(name)
    armature.animation_data_create()
    armature.animation_data.action = action
    bpy.context.scene.frame_start = 1
    bpy.context.scene.frame_end = frames[-1][0]
    for frame, pose in frames:
        bpy.context.scene.frame_set(frame)
        for bone_name, rot in pose.items():
            pb = armature.pose.bones.get(bone_name)
            if not pb:
                continue
            pb.rotation_mode = "XYZ"
            pb.rotation_euler = rot
            pb.keyframe_insert(data_path="rotation_euler", frame=frame)
    track = armature.animation_data.nla_tracks.new()
    track.name = name
    track.strips.new(name, 1, action)
    armature.animation_data.action = None
    return action


def locomotion_actions(armature):
    idle = [
        (1, {"spine_02": (0.02, 0.0, 0.0)}),
        (20, {"spine_02": (-0.02, 0.0, 0.0)}),
        (40, {"spine_02": (0.02, 0.0, 0.0)}),
    ]
    walk = [
        (1, {"thigh_l": (0.45, 0, 0), "thigh_r": (-0.45, 0, 0), "upperarm_l": (-0.35, 0, 0), "upperarm_r": (0.35, 0, 0)}),
        (12, {"thigh_l": (-0.45, 0, 0), "thigh_r": (0.45, 0, 0), "upperarm_l": (0.35, 0, 0), "upperarm_r": (-0.35, 0, 0)}),
        (24, {"thigh_l": (0.45, 0, 0), "thigh_r": (-0.45, 0, 0), "upperarm_l": (-0.35, 0, 0), "upperarm_r": (0.35, 0, 0)}),
    ]
    run = [
        (1, {"thigh_l": (0.7, 0, 0), "thigh_r": (-0.7, 0, 0), "upperarm_l": (-0.55, 0, 0), "upperarm_r": (0.55, 0, 0), "spine_02": (0.12, 0, 0)}),
        (8, {"thigh_l": (-0.7, 0, 0), "thigh_r": (0.7, 0, 0), "upperarm_l": (0.55, 0, 0), "upperarm_r": (-0.55, 0, 0), "spine_02": (0.12, 0, 0)}),
        (16, {"thigh_l": (0.7, 0, 0), "thigh_r": (-0.7, 0, 0), "upperarm_l": (-0.55, 0, 0), "upperarm_r": (0.55, 0, 0), "spine_02": (0.12, 0, 0)}),
    ]
    crouch = [
        (1, {"thigh_l": (0.9, 0, 0), "thigh_r": (0.9, 0, 0), "calf_l": (-1.3, 0, 0), "calf_r": (-1.3, 0, 0), "spine_02": (0.25, 0, 0)}),
        (20, {"thigh_l": (0.9, 0, 0), "thigh_r": (0.9, 0, 0), "calf_l": (-1.3, 0, 0), "calf_r": (-1.3, 0, 0), "spine_02": (0.25, 0, 0)}),
    ]
    jump = [
        (1, {"thigh_l": (0.4, 0, 0), "thigh_r": (0.4, 0, 0), "calf_l": (-0.6, 0, 0), "calf_r": (-0.6, 0, 0)}),
        (8, {"thigh_l": (-0.2, 0, 0), "thigh_r": (-0.2, 0, 0), "upperarm_l": (-0.8, 0, 0), "upperarm_r": (-0.8, 0, 0)}),
    ]
    fall = [
        (1, {"upperarm_l": (-0.5, 0, 0.4), "upperarm_r": (-0.5, 0, -0.4), "thigh_l": (0.2, 0, 0), "thigh_r": (0.15, 0, 0)}),
        (16, {"upperarm_l": (-0.55, 0, 0.45), "upperarm_r": (-0.55, 0, -0.45), "thigh_l": (0.25, 0, 0), "thigh_r": (0.1, 0, 0)}),
    ]
    vault = [
        (1, {"thigh_l": (0.6, 0, 0), "spine_02": (0.3, 0, 0), "upperarm_l": (-1.0, 0, 0), "upperarm_r": (-1.0, 0, 0)}),
        (10, {"thigh_l": (1.1, 0, 0), "thigh_r": (0.4, 0, 0), "spine_02": (0.5, 0, 0)}),
        (20, {"thigh_l": (0.2, 0, 0), "thigh_r": (0.2, 0, 0), "spine_02": (0.05, 0, 0)}),
    ]
    ads = [
        (1, {"upperarm_r": (-1.1, 0.2, -0.4), "lowerarm_r": (-0.3, 0, 0), "upperarm_l": (-0.9, -0.3, 0.5), "spine_03": (0.0, 0.0, 0.15)}),
        (12, {"upperarm_r": (-1.1, 0.2, -0.4), "lowerarm_r": (-0.3, 0, 0), "upperarm_l": (-0.9, -0.3, 0.5), "spine_03": (0.0, 0.0, 0.15)}),
    ]
    hit = [
        (1, {"spine_03": (0, 0, 0), "head": (0, 0, 0)}),
        (4, {"spine_03": (-0.25, 0.1, 0.2), "head": (-0.2, 0, 0.15)}),
        (12, {"spine_03": (0, 0, 0), "head": (0, 0, 0)}),
    ]
    add_simple_action(armature, "A_Idle", idle)
    add_simple_action(armature, "A_Walk", walk)
    add_simple_action(armature, "A_Run", run)
    add_simple_action(armature, "A_Crouch", crouch)
    add_simple_action(armature, "A_Jump", jump)
    add_simple_action(armature, "A_Fall", fall)
    add_simple_action(armature, "A_Vault", vault)
    add_simple_action(armature, "A_ADS", ads)
    add_simple_action(armature, "A_HitReact", hit)


def build_pilot(kind):
    dw.reset_scene()
    dw.ensure_dirs()
    if kind == "Male":
        body_path = os.path.join(MH, "proxymeshes/male_generic/male_generic.obj")
        suit_path = os.path.join(MH, "clothes/male_worksuit01/male_worksuit01.obj")
        skin_src = os.path.join(MH, "skins/young_caucasian_male/young_lightskinned_male_diffuse.png")
        suit_src = os.path.join(MH, "clothes/male_worksuit01/male_worksuit01_diffuse.png")
        if not os.path.isfile(skin_src):
            skin_src = os.path.join(dw.TEX_DIR, "T_PilotMale_Skin_BC.png")
        if not os.path.isfile(suit_src):
            suit_src = os.path.join(dw.TEX_DIR, "T_PilotMale_Suit_BC.png")
        mesh_name = "SKM_PilotMale"
        arm_name = "SK_PilotMale"
    else:
        body_path = os.path.join(MH, "proxymeshes/female_generic/female_generic.obj")
        suit_path = os.path.join(MH, "clothes/female_sportsuit01/female_sportsuit01.obj")
        skin_src = os.path.join(MH, "skins/young_caucasian_female/young_lightskinned_female_diffuse.png")
        suit_src = os.path.join(MH, "clothes/female_sportsuit01/female_sportsuit01_diffuse.png")
        if not os.path.isfile(skin_src):
            skin_src = os.path.join(dw.TEX_DIR, "T_PilotFemale_Skin_BC.png")
        if not os.path.isfile(suit_src):
            suit_src = os.path.join(dw.TEX_DIR, "T_PilotFemale_Suit_BC.png")
        mesh_name = "SKM_PilotFemale"
        arm_name = "SK_PilotFemale"

    body = import_obj(body_path, mesh_name + "_Body")
    raw_min, raw_max = world_bbox(body)
    unit_scale = TARGET_HEIGHT / (raw_max.z - raw_min.z)
    normalize_character_mesh(body, TARGET_HEIGHT)
    skin_tex = copy_tex(skin_src, f"T_Pilot{kind}_Skin_BC.png")
    dw.assign_material(body, image_material(f"M_Pilot{kind}Skin", skin_tex, 0.48, 0.0))
    dw.shade_smooth(body)

    if kind == "Female":
        # Sportsuit is a crop top. Build a full flight suit from the body so the torso stays covered.
        suit = make_covering_suit(body, mesh_name + "_Suit")
        dw.assign_material(suit, dw.make_material(f"M_Pilot{kind}Suit", (0.16, 0.22, 0.30), 0.62, 0.05))
        mask_body_under_clothes(body)
    else:
        suit = import_obj(suit_path, mesh_name + "_Suit")
        apply_uniform_scale(suit, unit_scale)
        fit_clothing(suit, body)
        inflate_mesh(suit, 0.006)
        suit_tex = copy_tex(suit_src, f"T_Pilot{kind}_Suit_BC.png")
        dw.assign_material(suit, image_material(f"M_Pilot{kind}Suit", suit_tex, 0.62, 0.05))
    dw.shade_smooth(suit)

    shoes = import_obj(os.path.join(MH, "clothes/shoes01/shoes01.obj"), mesh_name + "_Shoes")
    apply_uniform_scale(shoes, unit_scale)
    fit_clothing(shoes, body, floor=True)
    inflate_mesh(shoes, 0.003)
    shoe_src = os.path.join(MH, "clothes/shoes01/shoes01_diffuse.png")
    if not os.path.isfile(shoe_src):
        shoe_src = os.path.join(dw.TEX_DIR, "T_PilotShoes_BC.png")
    shoe_tex = copy_tex(shoe_src, "T_PilotShoes_BC.png")
    dw.assign_material(shoes, image_material("M_PilotShoes", shoe_tex, 0.55, 0.08))

    hair = import_obj(os.path.join(MH, "hair/short01/short01.obj"), mesh_name + "_Hair")
    apply_uniform_scale(hair, unit_scale)
    fit_clothing(hair, body, top=True)
    hair_src = os.path.join(MH, "hair/short01/short01_diffuse.png")
    if not os.path.isfile(hair_src):
        hair_src = os.path.join(dw.TEX_DIR, "T_PilotHair_BC.png")
    hair_tex = copy_tex(hair_src, "T_PilotHair_BC.png")
    dw.assign_material(hair, image_material("M_PilotHair", hair_tex, 0.7, 0.0))

    helmet = make_helmet(mesh_name + "_Helmet")
    armature = build_armature(arm_name)
    for mesh in (body, suit, shoes, hair, helmet):
        bind(mesh, armature)

    dw.add_empty("SOCKET_Weapon", (0.18, 0.08, 1.18), 0.08)
    dw.add_empty("SOCKET_Head", (0.0, 0.0, 1.68), 0.08)
    locomotion_actions(armature)

    bpy.context.scene.frame_set(1)
    if armature.animation_data:
        armature.animation_data.action = None
    bpy.ops.object.mode_set(mode="OBJECT")
    for pb in armature.pose.bones:
        pb.rotation_euler = (0.0, 0.0, 0.0)
        pb.location = (0.0, 0.0, 0.0)
    bpy.context.view_layer.update()
    min_v, max_v = world_bbox(body)
    print(f"{kind} body height {(max_v.z - min_v.z):.3f} m")

    dw.setup_preview_world()
    preview = os.path.join(dw.CONTENT_MODELS, "Previews", f"Pilot{kind}.png")
    dw.render_preview(preview, (2.4, -3.4, 1.5), (0.0, 0.0, 0.95))
    blend = os.path.join(dw.SOURCE_ART, "Characters", f"{mesh_name}.blend")
    dw.save_blend(blend)

    export_objs = [armature, body, suit, shoes, hair, helmet]
    fbx = os.path.join(dw.CONTENT_MODELS, "Characters", f"{mesh_name}.fbx")
    dw.export_fbx(fbx, export_objs, skeletal=True)
    print("Exported", fbx)
    return preview


def main():
    missing = [
        os.path.join(MH, "proxymeshes/male_generic/male_generic.obj"),
        os.path.join(MH, "proxymeshes/female_generic/female_generic.obj"),
    ]
    for path in missing:
        if not os.path.isfile(path):
            raise SystemExit("Missing CC0 MakeHuman source: " + path)
    build_pilot("Male")
    build_pilot("Female")


if __name__ == "__main__":
    main()
