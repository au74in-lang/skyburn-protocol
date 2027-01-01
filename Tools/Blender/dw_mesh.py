# Shared Blender mesh helpers for Skyburn Protocol generators.
# Run only inside Blender. Units are meters, Z-up, +Y forward.

from __future__ import annotations

import math
import os

import bmesh
import bpy
import numpy as np
from mathutils import Euler, Matrix, Vector


ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SOURCE_ART = os.path.join(ROOT, "SourceArt")
CONTENT_MODELS = os.path.join(ROOT, "Content", "Models")
TEX_DIR = os.path.join(CONTENT_MODELS, "Textures")


def ensure_dirs():
    for path in (
        SOURCE_ART,
        os.path.join(SOURCE_ART, "Ships"),
        os.path.join(SOURCE_ART, "Props"),
        os.path.join(SOURCE_ART, "Weapons"),
        os.path.join(SOURCE_ART, "Characters"),
        CONTENT_MODELS,
        os.path.join(CONTENT_MODELS, "Ships"),
        os.path.join(CONTENT_MODELS, "Props"),
        os.path.join(CONTENT_MODELS, "Weapons"),
        os.path.join(CONTENT_MODELS, "Characters"),
        TEX_DIR,
        os.path.join(CONTENT_MODELS, "Previews"),
    ):
        os.makedirs(path, exist_ok=True)


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    scene.unit_settings.length_unit = "METERS"
    scene.render.engine = "BLENDER_EEVEE"
    if hasattr(scene, "eevee"):
        scene.eevee.taa_render_samples = 16


def collection(name):
    col = bpy.data.collections.get(name)
    if col is None:
        col = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(col)
    return col


def link(obj, col=None):
    target = col or bpy.context.scene.collection
    if obj.name not in target.objects:
        target.objects.link(obj)
    return obj


def deselect():
    bpy.ops.object.select_all(action="DESELECT")


def activate(obj):
    deselect()
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj


def apply_object(obj, loc=False, rot=True, scale=True):
    activate(obj)
    bpy.ops.object.transform_apply(location=loc, rotation=rot, scale=scale)


def shade_smooth(obj, angle=math.radians(40.0)):
    mesh = obj.data
    if hasattr(mesh, "use_auto_smooth"):
        mesh.use_auto_smooth = True
        mesh.auto_smooth_angle = angle
    for poly in mesh.polygons:
        poly.use_smooth = True
    try:
        activate(obj)
        bpy.ops.object.shade_smooth()
    except Exception:
        pass


def set_origin_bottom_center(obj):
    bpy.context.view_layer.update()
    bbox = [obj.matrix_world @ Vector(c) for c in obj.bound_box]
    min_z = min(v.z for v in bbox)
    cx = sum(v.x for v in bbox) / 8.0
    cy = sum(v.y for v in bbox) / 8.0
    cursor = bpy.context.scene.cursor.location.copy()
    bpy.context.scene.cursor.location = Vector((cx, cy, min_z))
    activate(obj)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    obj.location = Vector((0.0, 0.0, 0.0))
    bpy.context.scene.cursor.location = cursor


def set_origin_world(obj, location):
    cursor = bpy.context.scene.cursor.location.copy()
    bpy.context.scene.cursor.location = Vector(location)
    activate(obj)
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    bpy.context.scene.cursor.location = cursor


def new_mesh_object(name, bm, col=None):
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    link(obj, col)
    return obj


def box(name, size, location=(0, 0, 0), rotation=(0, 0, 0), col=None):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    sx, sy, sz = size
    bmesh.ops.scale(bm, vec=(sx, sy, sz), verts=bm.verts)
    obj = new_mesh_object(name, bm, col)
    obj.location = location
    obj.rotation_euler = rotation
    apply_object(obj)
    return obj


def cylinder(name, radius, depth, location=(0, 0, 0), rotation=(0, 0, 0), verts=24, col=None):
    bm = bmesh.new()
    bmesh.ops.create_cone(
        bm,
        cap_ends=True,
        cap_tris=False,
        segments=verts,
        radius1=radius,
        radius2=radius,
        depth=depth,
    )
    obj = new_mesh_object(name, bm, col)
    obj.location = location
    obj.rotation_euler = rotation
    apply_object(obj)
    return obj


def cone(name, radius1, radius2, depth, location=(0, 0, 0), rotation=(0, 0, 0), verts=24, col=None):
    bm = bmesh.new()
    bmesh.ops.create_cone(
        bm,
        cap_ends=True,
        cap_tris=False,
        segments=verts,
        radius1=radius1,
        radius2=radius2,
        depth=depth,
    )
    obj = new_mesh_object(name, bm, col)
    obj.location = location
    obj.rotation_euler = rotation
    apply_object(obj)
    return obj


def sphere(name, radius, location=(0, 0, 0), segments=16, rings=8, col=None):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=segments, v_segments=rings, radius=radius)
    obj = new_mesh_object(name, bm, col)
    obj.location = location
    apply_object(obj, rot=False, scale=False)
    return obj


def plane(name, size, location=(0, 0, 0), rotation=(0, 0, 0), col=None):
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=0.5)
    bmesh.ops.scale(bm, vec=(size[0], size[1], 1.0), verts=bm.verts)
    obj = new_mesh_object(name, bm, col)
    obj.location = location
    obj.rotation_euler = rotation
    apply_object(obj)
    return obj


def bevel(obj, width=0.02, segments=2, angle=math.radians(30.0)):
    mod = obj.modifiers.new("Bevel", "BEVEL")
    mod.width = width
    mod.segments = segments
    mod.limit_method = "ANGLE"
    mod.angle_limit = angle
    activate(obj)
    bpy.ops.object.modifier_apply(modifier=mod.name)
    return obj


def solidify(obj, thickness=0.02):
    mod = obj.modifiers.new("Solidify", "SOLIDIFY")
    mod.thickness = thickness
    activate(obj)
    bpy.ops.object.modifier_apply(modifier=mod.name)
    return obj


def boolean(target, cutter, operation="DIFFERENCE"):
    mod = target.modifiers.new("Bool", "BOOLEAN")
    mod.operation = operation
    mod.object = cutter
    if hasattr(mod, "solver"):
        try:
            mod.solver = "EXACT"
        except TypeError:
            pass
    activate(target)
    bpy.ops.object.modifier_apply(modifier=mod.name)
    bpy.data.objects.remove(cutter, do_unlink=True)
    return target


def join(objects, name):
    objects = [o for o in objects if o is not None]
    if not objects:
        raise RuntimeError("join() needs at least one object")
    deselect()
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.object.join()
    joined = bpy.context.view_layer.objects.active
    joined.name = name
    if joined.data:
        joined.data.name = name
    return joined


def duplicate(obj, name):
    copy = obj.copy()
    copy.data = obj.data.copy()
    copy.name = name
    for col in obj.users_collection:
        col.objects.link(copy)
    return copy


def add_empty(name, location, size=0.12, col=None):
    empty = bpy.data.objects.new(name, None)
    empty.empty_display_type = "ARROWS"
    empty.empty_display_size = size
    empty.location = location
    link(empty, col)
    return empty


def parent(child, parent_obj):
    child.parent = parent_obj
    child.matrix_parent_inverse = parent_obj.matrix_world.inverted()
    return child


def assign_material(obj, mat):
    if obj.data.materials:
        obj.data.materials[0] = mat
    else:
        obj.data.materials.append(mat)
    return obj


def _principled(mat):
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    links = mat.node_tree.links
    nodes.clear()
    out = nodes.new("ShaderNodeOutputMaterial")
    bsdf = nodes.new("ShaderNodeBsdfPrincipled")
    out.location = (300, 0)
    bsdf.location = (0, 0)
    links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    return bsdf, nodes, links


def make_material(name, color, roughness=0.55, metallic=0.15, emission=None, emission_strength=0.0, alpha=1.0):
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    bsdf, nodes, links = _principled(mat)
    bsdf.inputs["Base Color"].default_value = (*color, 1.0)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    if "Alpha" in bsdf.inputs:
        bsdf.inputs["Alpha"].default_value = alpha
    if emission is not None and "Emission Color" in bsdf.inputs:
        bsdf.inputs["Emission Color"].default_value = (*emission, 1.0)
        if "Emission Strength" in bsdf.inputs:
            bsdf.inputs["Emission Strength"].default_value = emission_strength
    if alpha < 1.0:
        mat.blend_method = "BLEND"
        if hasattr(mat, "shadow_method"):
            mat.shadow_method = "HASHED"
    return mat


def make_textured_material(name, bc_path, n_path, orm_path):
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    bsdf, nodes, links = _principled(mat)
    uv = nodes.new("ShaderNodeUVMap")
    uv.location = (-800, 0)

    def image_node(path, label, non_color, y):
        node = nodes.new("ShaderNodeTexImage")
        node.label = label
        node.name = label
        node.location = (-500, y)
        if os.path.isfile(path):
            node.image = bpy.data.images.load(path, check_existing=True)
            node.image.colorspace_settings.name = "Non-Color" if non_color else "sRGB"
        links.new(uv.outputs["UV"], node.inputs["Vector"])
        return node

    bc = image_node(bc_path, "BaseColor", False, 200)
    nrm = image_node(n_path, "Normal", True, 0)
    orm = image_node(orm_path, "ORM", True, -220)
    links.new(bc.outputs["Color"], bsdf.inputs["Base Color"])
    nmap = nodes.new("ShaderNodeNormalMap")
    nmap.location = (-200, 0)
    links.new(nrm.outputs["Color"], nmap.inputs["Color"])
    links.new(nmap.outputs["Normal"], bsdf.inputs["Normal"])
    sep = nodes.new("ShaderNodeSeparateColor")
    sep.location = (-200, -220)
    links.new(orm.outputs["Color"], sep.inputs["Color"])
    links.new(sep.outputs["Green"], bsdf.inputs["Roughness"])
    links.new(sep.outputs["Blue"], bsdf.inputs["Metallic"])
    return mat


def _hash_noise(x, y, seed):
    n = np.sin(x * 127.1 + y * 311.7 + seed * 74.7) * 43758.5453
    return n - np.floor(n)


def generate_pbr_set(asset_name, base_rgb, metallic=0.2, roughness=0.5, panel=True, wear=0.18, seed=1, size=512, yellow_bands=False):
    ensure_dirs()
    h = w = size
    yy, xx = np.mgrid[0:h, 0:w]
    u = xx / float(w)
    v = yy / float(h)
    n1 = _hash_noise(u * 18.0, v * 18.0, seed)
    n2 = _hash_noise(u * 47.0, v * 47.0, seed + 3)
    grain = (n1 * 0.65 + n2 * 0.35)

    bc = np.zeros((h, w, 4), dtype=np.float32)
    for i in range(3):
        bc[:, :, i] = np.clip(base_rgb[i] * (0.82 + 0.28 * grain), 0.0, 1.0)
    bc[:, :, 3] = 1.0

    height = 0.5 + 0.08 * (grain - 0.5)
    if panel:
        gx = np.abs((u * 8.0) % 1.0 - 0.5)
        gy = np.abs((v * 8.0) % 1.0 - 0.5)
        line = np.minimum(gx, gy)
        groove = np.clip((0.035 - line) / 0.035, 0.0, 1.0)
        height -= 0.22 * groove
        for i in range(3):
            bc[:, :, i] *= 1.0 - 0.28 * groove
        rivet = ((np.abs((u * 8.0) % 1.0 - 0.08) < 0.012) & (np.abs((v * 8.0) % 1.0 - 0.08) < 0.012))
        height += 0.08 * rivet
        bc[:, :, 0] = np.clip(bc[:, :, 0] + 0.05 * rivet, 0, 1)
        bc[:, :, 1] = np.clip(bc[:, :, 1] + 0.05 * rivet, 0, 1)
        bc[:, :, 2] = np.clip(bc[:, :, 2] + 0.04 * rivet, 0, 1)

    if yellow_bands:
        band = ((v > 0.42) & (v < 0.50)) | ((u > 0.08) & (u < 0.14))
        bc[:, :, 0] = np.where(band, 0.92, bc[:, :, 0])
        bc[:, :, 1] = np.where(band, 0.74, bc[:, :, 1])
        bc[:, :, 2] = np.where(band, 0.08, bc[:, :, 2])

    scratch = (_hash_noise(u * 90.0, v * 6.0, seed + 9) > 0.93).astype(np.float32) * wear
    bc[:, :, 0] = np.clip(bc[:, :, 0] + scratch * 0.25, 0, 1)
    bc[:, :, 1] = np.clip(bc[:, :, 1] + scratch * 0.22, 0, 1)
    bc[:, :, 2] = np.clip(bc[:, :, 2] + scratch * 0.18, 0, 1)
    height += scratch * 0.04

    # Tangent-space normal from height.
    dx = np.roll(height, -1, axis=1) - np.roll(height, 1, axis=1)
    dy = np.roll(height, -1, axis=0) - np.roll(height, 1, axis=0)
    nx = -dx * 4.0
    ny = -dy * 4.0
    nz = np.ones_like(height)
    inv = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz)
    nmap = np.zeros((h, w, 4), dtype=np.float32)
    nmap[:, :, 0] = nx * inv * 0.5 + 0.5
    nmap[:, :, 1] = ny * inv * 0.5 + 0.5
    nmap[:, :, 2] = nz * inv * 0.5 + 0.5
    nmap[:, :, 3] = 1.0

    ao = np.clip(0.72 + 0.28 * height, 0.35, 1.0)
    rough = np.clip(roughness + (grain - 0.5) * 0.18 + scratch * 0.2, 0.08, 0.95)
    metal = np.clip(metallic + scratch * 0.15, 0.0, 1.0)
    orm = np.zeros((h, w, 4), dtype=np.float32)
    orm[:, :, 0] = ao
    orm[:, :, 1] = rough
    orm[:, :, 2] = metal
    orm[:, :, 3] = 1.0

    stem = asset_name[3:] if asset_name.startswith("SM_") else asset_name
    paths = {
        "BC": os.path.join(TEX_DIR, f"T_{stem}_BC.png"),
        "N": os.path.join(TEX_DIR, f"T_{stem}_N.png"),
        "ORM": os.path.join(TEX_DIR, f"T_{stem}_ORM.png"),
    }
    _write_png(paths["BC"], bc, srgb=True)
    _write_png(paths["N"], nmap, srgb=False)
    _write_png(paths["ORM"], orm, srgb=False)
    return paths


def _write_png(path, rgba, srgb):
    h, w, _ = rgba.shape
    image = bpy.data.images.new(os.path.basename(path), width=w, height=h, alpha=True)
    image.colorspace_settings.name = "sRGB" if srgb else "Non-Color"
    image.pixels.foreach_set(np.asarray(rgba, dtype=np.float32).reshape(-1))
    image.update()
    image.filepath_raw = path
    image.file_format = "PNG"
    image.save()
    return path


def smart_uv(obj):
    activate(obj)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=0.02)
    bpy.ops.object.mode_set(mode="OBJECT")


def add_panel_grooves(obj, cuts=4, depth=0.012, axis="Y"):
    """Cut shallow panel grooves into a mesh with thin boolean boxes."""
    bpy.context.view_layer.update()
    bbox = [obj.matrix_world @ Vector(c) for c in obj.bound_box]
    min_v = Vector((min(v.x for v in bbox), min(v.y for v in bbox), min(v.z for v in bbox)))
    max_v = Vector((max(v.x for v in bbox), max(v.y for v in bbox), max(v.z for v in bbox)))
    size = max_v - min_v
    for i in range(1, cuts):
        t = i / float(cuts)
        if axis == "Y":
            loc = (0.0, min_v.y + size.y * t, (min_v.z + max_v.z) * 0.5)
            cutter_size = (size.x + 0.2, depth, size.z + 0.2)
        elif axis == "X":
            loc = (min_v.x + size.x * t, 0.0, (min_v.z + max_v.z) * 0.5)
            cutter_size = (depth, size.y + 0.2, size.z + 0.2)
        else:
            loc = ((min_v.x + max_v.x) * 0.5, (min_v.y + max_v.y) * 0.5, min_v.z + size.z * t)
            cutter_size = (size.x + 0.2, size.y + 0.2, depth)
        cutter = box(f"_groove_{obj.name}_{i}", cutter_size, loc)
        boolean(obj, cutter, "DIFFERENCE")
    return obj


def make_lods(obj, ratios=(1.0, 0.45, 0.18)):
    lods = []
    base = obj.name.replace("_LOD0", "").replace("_LOD1", "").replace("_LOD2", "")
    for index, ratio in enumerate(ratios):
        lod = obj if index == 0 else duplicate(obj, f"{base}_LOD{index}")
        lod.name = f"{base}_LOD{index}"
        if lod.data:
            lod.data.name = lod.name
        if index > 0:
            mod = lod.modifiers.new("Decimate", "DECIMATE")
            mod.ratio = ratio
            activate(lod)
            bpy.ops.object.modifier_apply(modifier=mod.name)
            lod.hide_render = True
            lod.hide_set(True)
        lods.append(lod)
    return lods


def add_ucx(obj, scale=1.0):
    hull = duplicate(obj, "UCX_" + obj.name)
    hull.display_type = "WIRE"
    hull.hide_render = True
    hull.hide_set(True)
    if scale != 1.0:
        hull.scale = (scale, scale, scale)
        apply_object(hull)
    parent(hull, obj)
    return hull


def text_mesh(name, body, size=0.28, extrude=0.012, location=(0, 0, 0), rotation=(0, 0, 0), col=None):
    curve = bpy.data.curves.new(name + "_curve", type="FONT")
    curve.body = body
    curve.size = size
    curve.extrude = extrude
    curve.align_x = "CENTER"
    curve.align_y = "CENTER"
    obj = bpy.data.objects.new(name, curve)
    obj.location = location
    obj.rotation_euler = rotation
    link(obj, col)
    activate(obj)
    bpy.ops.object.convert(target="MESH")
    mesh_obj = bpy.context.view_layer.objects.active
    mesh_obj.name = name
    apply_object(mesh_obj)
    return mesh_obj


def look_at(obj, target):
    direction = Vector(target) - obj.location
    obj.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()


def setup_preview_world():
    world = bpy.data.worlds.new("PreviewWorld")
    bpy.context.scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes["Background"]
    bg.inputs[0].default_value = (0.04, 0.045, 0.055, 1.0)
    bg.inputs[1].default_value = 0.6
    sun = bpy.data.lights.new("Sun", "SUN")
    sun.energy = 6.5
    sun_obj = bpy.data.objects.new("Sun", sun)
    sun_obj.rotation_euler = (math.radians(42.0), math.radians(15.0), math.radians(35.0))
    link(sun_obj)
    fill = bpy.data.lights.new("Fill", "AREA")
    fill.energy = 450.0
    fill.size = 6.0
    fill_obj = bpy.data.objects.new("Fill", fill)
    fill_obj.location = (-4.0, -3.0, 4.0)
    link(fill_obj)


def render_preview(path, camera_loc, target, resolution=(1280, 720)):
    scene = bpy.context.scene
    cam_data = bpy.data.cameras.new("PreviewCam")
    cam_data.lens = 50
    cam = bpy.data.objects.new("PreviewCam", cam_data)
    cam.location = camera_loc
    link(cam)
    look_at(cam, target)
    scene.camera = cam
    scene.render.resolution_x = resolution[0]
    scene.render.resolution_y = resolution[1]
    scene.render.filepath = path
    scene.render.image_settings.file_format = "PNG"
    scene.render.film_transparent = False
    bpy.ops.render.render(write_still=True)
    return path


def save_blend(path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=path)
    return path


def export_fbx(path, objects, skeletal=False):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    deselect()
    for obj in objects:
        obj.select_set(True)
        for child in obj.children_recursive:
            child.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    types = {"MESH", "EMPTY", "ARMATURE"} if skeletal else {"MESH", "EMPTY"}
    bpy.ops.export_scene.fbx(
        filepath=path,
        use_selection=True,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_UNITS",
        bake_space_transform=True,
        axis_forward="-Z",
        axis_up="Y",
        object_types=types,
        mesh_smooth_type="FACE",
        add_leaf_bones=False,
        bake_anim=skeletal,
        path_mode="AUTO",
        embed_textures=False,
        use_custom_props=True,
    )
    return path


def export_gltf(path, objects):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    deselect()
    for obj in objects:
        obj.select_set(True)
        for child in obj.children_recursive:
            child.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.export_scene.gltf(
        filepath=path,
        use_selection=True,
        export_format="GLB",
        export_yup=True,
        export_apply=True,
    )
    return path
