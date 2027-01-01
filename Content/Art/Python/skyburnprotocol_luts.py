# Generate Skyburn Protocol 16^3 color-grading LUTs as 256x16 PNG strips.
# Runs outside the editor (stdlib only) and inside Unreal.

from __future__ import annotations

import os
import struct
import zlib

LUT_SIZE = 16
STRIP_W = LUT_SIZE * LUT_SIZE
STRIP_H = LUT_SIZE


def _clamp(v, lo=0.0, hi=1.0):
    return lo if v < lo else hi if v > hi else v


def _lerp(a, b, t):
    return a + (b - a) * t


def _smoothstep(edge0, edge1, x):
    t = _clamp((x - edge0) / (edge1 - edge0) if edge1 != edge0 else 0.0)
    return t * t * (3.0 - 2.0 * t)


def _luma(r, g, b):
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def _contrast(c, amount):
    return _clamp((c - 0.5) * amount + 0.5)


def _grade_haven(r, g, b):
    # Bright and welcoming, highlights held so the hub does not blow out.
    y = _luma(r, g, b)
    r = _lerp(r, r * 1.04 + 0.015, 0.55)
    g = _lerp(g, g * 1.01 + 0.01, 0.45)
    b = _lerp(b, b * 0.97 + 0.008, 0.40)
    r, g, b = _contrast(r, 1.04), _contrast(g, 1.03), _contrast(b, 1.02)
    shoulder = _smoothstep(0.72, 1.0, y)
    r = _lerp(r, r * 0.92 + 0.06, shoulder)
    g = _lerp(g, g * 0.93 + 0.055, shoulder)
    b = _lerp(b, b * 0.94 + 0.05, shoulder)
    return _clamp(r), _clamp(g), _clamp(b)


def _grade_ashwake(r, g, b):
    # Hazy, scorched, hostile. Lifted blacks, warm dirt, crushed cools.
    y = _luma(r, g, b)
    haze = 0.08
    r = _lerp(r, y, 0.18) + haze * 0.55
    g = _lerp(g, y, 0.22) + haze * 0.38
    b = _lerp(b, y, 0.28) + haze * 0.22
    r = _contrast(r, 1.12) * 1.06
    g = _contrast(g, 1.08) * 0.96
    b = _contrast(b, 1.05) * 0.86
    shadow = 1.0 - _smoothstep(0.0, 0.35, y)
    r += 0.03 * shadow
    g += 0.012 * shadow
    return _clamp(r), _clamp(g), _clamp(b)


def _grade_homestead(r, g, b):
    # Green and open. Keep sky readable, push living greens without neon.
    y = _luma(r, g, b)
    r = _lerp(r, r * 0.98, 0.4)
    g = _lerp(g, g * 1.06 + 0.01, 0.55)
    b = _lerp(b, b * 0.94, 0.35)
    r, g, b = _contrast(r, 1.03), _contrast(g, 1.05), _contrast(b, 1.02)
    open_lift = _smoothstep(0.15, 0.55, y) * (1.0 - _smoothstep(0.7, 1.0, y))
    g = _clamp(g + 0.02 * open_lift)
    return _clamp(r), _clamp(g), _clamp(b)


GRADERS = {
    "Haven": _grade_haven,
    "Ashwake": _grade_ashwake,
    "Homestead": _grade_homestead,
}


def build_strip(grader):
    pixels = bytearray(STRIP_W * STRIP_H * 3)
    i = 0
    for gy in range(LUT_SIZE):
        gv = gy / (LUT_SIZE - 1)
        for bz in range(LUT_SIZE):
            bv = bz / (LUT_SIZE - 1)
            for rx in range(LUT_SIZE):
                rv = rx / (LUT_SIZE - 1)
                r, g, b = grader(rv, gv, bv)
                pixels[i] = int(round(r * 255.0))
                pixels[i + 1] = int(round(g * 255.0))
                pixels[i + 2] = int(round(b * 255.0))
                i += 3
    return bytes(pixels)


def write_png(path, width, height, rgb):
    def chunk(tag, data):
        crc = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

    raw = b"".join(b"\x00" + rgb[y * width * 3 : (y + 1) * width * 3] for y in range(height))
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as handle:
        handle.write(png)


def lut_dir():
    here = os.path.dirname(os.path.abspath(__file__))
    return os.path.normpath(os.path.join(here, "..", "LUTs"))


def generate_pngs(out_dir=None):
    out_dir = out_dir or lut_dir()
    written = []
    for name, grader in GRADERS.items():
        path = os.path.join(out_dir, "T_LUT_%s.png" % name)
        write_png(path, STRIP_W, STRIP_H, build_strip(grader))
        written.append(path)
    return written


def _configure_lut_texture(texture):
    import unreal

    if not texture:
        return
    for prop, value in (
        ("srgb", False),
        ("never_stream", True),
        ("lod_bias", 0),
    ):
        try:
            texture.set_editor_property(prop, value)
        except Exception:
            pass
    try:
        texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    except Exception:
        pass
    try:
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP)
    except Exception:
        try:
            texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        except Exception:
            pass
    try:
        texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_COLOR_LOOKUP_TABLE)
    except Exception:
        pass
    try:
        texture.set_editor_property("filter", unreal.TextureFilter.TF_BILINEAR)
    except Exception:
        pass


def import_into_unreal():
    import unreal

    pngs = generate_pngs()
    dest = "/Game/Art/LUTs"
    if not unreal.EditorAssetLibrary.does_directory_exist(dest):
        unreal.EditorAssetLibrary.make_directory(dest)

    tasks = []
    for png in pngs:
        name = os.path.splitext(os.path.basename(png))[0]
        asset_path = dest + "/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            tex = unreal.EditorAssetLibrary.load_asset(asset_path)
            _configure_lut_texture(tex)
            unreal.EditorAssetLibrary.save_asset(asset_path)
            unreal.log("[Skyburn Protocol Art] LUT already present: " + asset_path)
            continue
        task = unreal.AssetImportTask()
        task.filename = png
        task.destination_path = dest
        task.destination_name = name
        task.automated = True
        task.save = True
        task.replace_existing = True
        tasks.append(task)

    if tasks:
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    for name in GRADERS:
        asset_path = dest + "/T_LUT_" + name
        if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            tex = unreal.EditorAssetLibrary.load_asset(asset_path)
            _configure_lut_texture(tex)
            unreal.EditorAssetLibrary.save_asset(asset_path)
            unreal.log("[Skyburn Protocol Art] Imported LUT " + asset_path)
        else:
            unreal.log_warning("[Skyburn Protocol Art] LUT import missed " + asset_path)


if __name__ == "__main__":
    for path in generate_pngs():
        print(path)
