# Skyburn Protocol Blender -> Unreal export pipeline.
# Run inside Blender 3.6+ or 4.x:
#   blender --background your_file.blend --python Tools/Blender/export_to_unreal.py -- --out Tools/Blender/export
#
# What this does:
# - Treats 1 Blender meter as 1 Unreal meter, then writes FBX in centimeters.
# - Moves each exported mesh so the pivot sits at the bottom center.
# - Names meshes SM_<Name>_LOD0 / LOD1 / LOD2 when the object name ends with those suffixes.
# - Writes PBR textures as T_<Name>_BC, T_<Name>_N, T_<Name>_ORM when those images exist.
# - Adds a simple UCX_ collision mesh when the object has no child whose name starts with UCX_.

import argparse
import os
import sys

try:
    import bpy
    from mathutils import Vector
except ImportError as exc:
    raise SystemExit("Run this script with Blender's Python, not system Python.") from exc


def parse_args():
    argv = sys.argv
    if "--" in argv:
        argv = argv[argv.index("--") + 1 :]
    else:
        argv = []
    parser = argparse.ArgumentParser(description="Export Skyburn Protocol meshes for Unreal Engine 5.9")
    parser.add_argument("--out", default=os.path.join(os.path.dirname(__file__), "export"))
    parser.add_argument("--selected", action="store_true", help="Export only selected mesh objects")
    parser.add_argument("--keep-pivot", action="store_true", help="Keep the authored pivot instead of moving it to bottom center")
    parser.add_argument("--gltf", action="store_true", help="Also write a GLB next to each FBX")
    return parser.parse_args(argv)


def ensure_metric_centimeters():
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    scene.unit_settings.length_unit = "METERS"


def mesh_objects(selected_only):
    objects = bpy.context.selected_objects if selected_only else bpy.context.scene.objects
    return [obj for obj in objects if obj.type == "MESH" and not obj.name.startswith("UCX_")]


def unreal_mesh_name(obj):
    name = obj.name
    if name.startswith("SM_") and ("_LOD0" in name or "_LOD1" in name or "_LOD2" in name):
        return name
    lod = "LOD0"
    for suffix in ("_LOD0", "_LOD1", "_LOD2", ".LOD0", ".LOD1", ".LOD2"):
        if name.endswith(suffix) or name.endswith(suffix.lower()):
            lod = suffix[-4:].upper().replace(".", "")
            name = name[: -len(suffix)]
            break
    clean = "".join(ch if ch.isalnum() else "_" for ch in name).strip("_")
    if not clean.startswith("SM_"):
        clean = "SM_" + clean
    return f"{clean}_{lod}"


def set_pivot_bottom_center(obj):
    bpy.context.view_layer.update()
    bbox = [obj.matrix_world @ Vector(corner) for corner in obj.bound_box]
    min_z = min(v.z for v in bbox)
    center_x = sum(v.x for v in bbox) / 8.0
    center_y = sum(v.y for v in bbox) / 8.0
    cursor = bpy.context.scene.cursor.location.copy()
    bpy.context.scene.cursor.location = Vector((center_x, center_y, min_z))
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")
    obj.location = Vector((0.0, 0.0, 0.0))
    bpy.context.scene.cursor.location = cursor


def ensure_collision(obj):
    for child in obj.children:
        if child.name.startswith("UCX_"):
            return
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.duplicate()
    collision = bpy.context.active_object
    collision.name = "UCX_" + unreal_mesh_name(obj)
    collision.parent = obj
    collision.display_type = "WIRE"


def find_image(mat, tokens):
    if not mat or not mat.use_nodes:
        return None
    for node in mat.node_tree.nodes:
        if node.type != "TEX_IMAGE" or not node.image:
            continue
        label = (node.label or node.name or node.image.name).lower()
        if any(token in label for token in tokens):
            return node.image
    return None


def export_pbr_textures(obj, out_dir, asset_name):
    tex_dir = os.path.join(out_dir, "Textures")
    os.makedirs(tex_dir, exist_ok=True)
    base = asset_name.replace("_LOD0", "").replace("_LOD1", "").replace("_LOD2", "")
    if base.startswith("SM_"):
        base = "T_" + base[3:]
    else:
        base = "T_" + base

    mapping = {
        "_BC": ("basecolor", "albedo", "diffuse", "bc", "color"),
        "_N": ("normal", "nor", "n_"),
        "_ORM": ("orm", "occlusionroughnessmetallic", "roughness", "metallic"),
    }
    material = obj.active_material
    written = []
    for suffix, tokens in mapping.items():
        image = find_image(material, tokens)
        if not image:
            continue
        dest = os.path.join(tex_dir, base + suffix + ".png")
        image.filepath_raw = dest
        image.file_format = "PNG"
        image.save()
        written.append(dest)
    return written


def export_fbx(obj, out_dir, asset_name):
    os.makedirs(out_dir, exist_ok=True)
    path = os.path.join(out_dir, asset_name + ".fbx")
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    for child in obj.children:
        child.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=path,
        use_selection=True,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_UNITS",
        bake_space_transform=True,
        axis_forward="-Z",
        axis_up="Y",
        object_types={"MESH", "EMPTY"},
        mesh_smooth_type="FACE",
        add_leaf_bones=False,
        path_mode="COPY",
        embed_textures=False,
    )
    return path


def main():
    args = parse_args()
    ensure_metric_centimeters()
    exported = []
    for obj in mesh_objects(args.selected):
        asset_name = unreal_mesh_name(obj)
        obj.name = asset_name
        if not args.keep_pivot:
            set_pivot_bottom_center(obj)
        ensure_collision(obj)
        textures = export_pbr_textures(obj, args.out, asset_name)
        fbx = export_fbx(obj, args.out, asset_name)
        if args.gltf:
            glb = os.path.join(args.out, asset_name + ".glb")
            bpy.ops.export_scene.gltf(filepath=glb, use_selection=True, export_format="GLB", export_apply=True)
        sockets = [child.name for child in obj.children if child.name.startswith("SOCKET_")]
        exported.append((fbx, textures))
        print(f"Exported {asset_name}" + (f" sockets={sockets}" if sockets else ""))

    if not exported:
        print("No mesh objects found.")
        return

    print("Unreal import:")
    print("  1. Content Browser -> Import the FBX files.")
    print("  2. Leave Convert Scene and Force Front XAxis at the Unreal FBX defaults used by this script.")
    print("  3. Import T_*_BC as sRGB. Import T_*_N as Normal. Import T_*_ORM as linear masks.")
    print("  4. Confirm the mesh is life-size: a 1.8 m crate side should read about 180 Unreal units.")


if __name__ == "__main__":
    main()
