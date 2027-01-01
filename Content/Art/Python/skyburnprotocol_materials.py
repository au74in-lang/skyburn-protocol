# Skyburn Protocol master material library for Unreal Engine 5.9.
# Tools > Execute Python Script > Content/Art/Python/skyburnprotocol_art.py
# Creates original masters. Does not import other games' materials.

from __future__ import annotations

import unreal

MEL = unreal.MaterialEditingLibrary


def log(msg):
    unreal.log("[Skyburn Protocol Art] " + msg)


def warn(msg):
    unreal.log_warning("[Skyburn Protocol Art] " + msg)


def ensure_folder(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def create_material(name, folder="/Game/Materials"):
    ensure_folder(folder)
    path = folder + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        mat = unreal.EditorAssetLibrary.load_asset(path)
        try:
            MEL.delete_all_material_expressions(mat)
        except Exception:
            pass
        return mat
    factory = unreal.MaterialFactoryNew()
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Material, factory)


def expr(mat, cls, x, y):
    return MEL.create_material_expression(mat, cls, x, y)


def connect(src, src_out, dst, dst_in):
    try:
        return MEL.connect_material_expressions(src, src_out, dst, dst_in)
    except Exception as exc:
        warn("Connect failed %s -> %s: %s" % (src_out, dst_in, exc))
        return False


def connect_prop(src, src_out, prop):
    try:
        return MEL.connect_material_property(src, src_out, prop)
    except Exception as exc:
        warn("Property connect failed: %s" % exc)
        return False


def scalar(mat, name, default, x, y, group=""):
    node = expr(mat, unreal.MaterialExpressionScalarParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", float(default))
    if group:
        try:
            node.set_editor_property("group", group)
        except Exception:
            pass
    return node


def vector(mat, name, color, x, y, group=""):
    node = expr(mat, unreal.MaterialExpressionVectorParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", color)
    if group:
        try:
            node.set_editor_property("group", group)
        except Exception:
            pass
    return node


def tex_param(mat, name, x, y, sampler, default_path, group=""):
    node = expr(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
    node.set_editor_property("parameter_name", name)
    try:
        node.set_editor_property("sampler_type", sampler)
    except Exception:
        pass
    if group:
        try:
            node.set_editor_property("group", group)
        except Exception:
            pass
    if default_path and unreal.EditorAssetLibrary.does_asset_exist(default_path):
        try:
            node.set_editor_property("texture", unreal.EditorAssetLibrary.load_asset(default_path))
        except Exception:
            pass
    return node


def const(mat, value, x, y):
    node = expr(mat, unreal.MaterialExpressionConstant, x, y)
    node.set_editor_property("r", float(value))
    return node


def const3(mat, r, g, b, x, y):
    node = expr(mat, unreal.MaterialExpressionConstant3Vector, x, y)
    node.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
    return node


def mul(mat, a, a_out, b, b_out, x, y):
    node = expr(mat, unreal.MaterialExpressionMultiply, x, y)
    connect(a, a_out, node, "A")
    connect(b, b_out, node, "B")
    return node


def add(mat, a, a_out, b, b_out, x, y):
    node = expr(mat, unreal.MaterialExpressionAdd, x, y)
    connect(a, a_out, node, "A")
    connect(b, b_out, node, "B")
    return node


def lerp(mat, a, a_out, b, b_out, alpha, alpha_out, x, y):
    node = expr(mat, unreal.MaterialExpressionLinearInterpolate, x, y)
    connect(a, a_out, node, "A")
    connect(b, b_out, node, "B")
    connect(alpha, alpha_out, node, "Alpha")
    return node


def one_minus(mat, src, src_out, x, y):
    node = expr(mat, unreal.MaterialExpressionOneMinus, x, y)
    connect(src, src_out, node, "")
    return node


def saturate(mat, src, src_out, x, y):
    node = expr(mat, unreal.MaterialExpressionSaturate, x, y)
    connect(src, src_out, node, "")
    return node


def mask(mat, src, src_out, r, g, b, a, x, y):
    node = expr(mat, unreal.MaterialExpressionComponentMask, x, y)
    node.set_editor_property("r", r)
    node.set_editor_property("g", g)
    node.set_editor_property("b", b)
    node.set_editor_property("a", a)
    connect(src, src_out, node, "")
    return node


def finish(mat):
    try:
        MEL.layout_material_expressions(mat)
    except Exception:
        pass
    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(mat.get_path_name())


def set_usage(mat, usage_name):
    usage = getattr(unreal.MaterialUsage, usage_name, None)
    if usage is None:
        return
    try:
        MEL.set_material_usage(mat, usage)
    except Exception:
        pass


SAMPLER_COLOR = getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_COLOR", None)
SAMPLER_LINEAR = getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_LINEAR_COLOR", None)
SAMPLER_NORMAL = getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_NORMAL", None)
SAMPLER_MASKS = getattr(unreal.MaterialSamplerType, "SAMPLERTYPE_MASKS", SAMPLER_LINEAR)

DEFAULT_COLOR = "/Engine/EngineResources/DefaultTexture"
DEFAULT_NORMAL = "/Engine/EngineMaterials/DefaultNormal"
WHITE = "/Engine/EngineResources/WhiteSquareTexture"


def build_pbr():
    mat = create_material("M_SkyburnProtocolPBR")
    if not mat:
        warn("Could not create M_SkyburnProtocolPBR")
        return None

    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    try:
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    except Exception:
        pass

    uv = expr(mat, unreal.MaterialExpressionTextureCoordinate, -1400, 0)
    bc = tex_param(mat, "BaseColor", -1100, -220, SAMPLER_COLOR, DEFAULT_COLOR, "Maps")
    nrm = tex_param(mat, "Normal", -1100, 40, SAMPLER_NORMAL, DEFAULT_NORMAL, "Maps")
    orm = tex_param(mat, "ORM", -1100, 280, SAMPLER_MASKS, WHITE, "Maps")
    wear_mask = tex_param(mat, "WearMask", -1100, 520, SAMPLER_MASKS, WHITE, "Wear")
    dirt_mask = tex_param(mat, "DirtMask", -1100, 740, SAMPLER_MASKS, WHITE, "Wear")
    emis_mask = tex_param(mat, "EmissiveMask", -1100, 960, SAMPLER_MASKS, WHITE, "Emissive")
    decal_mask = tex_param(mat, "DecalMask", -1100, 1180, SAMPLER_MASKS, WHITE, "Decal")

    for sample in (bc, nrm, orm, wear_mask, dirt_mask, emis_mask, decal_mask):
        connect(uv, "", sample, "UVs")

    tint = vector(mat, "BaseColorTint", unreal.LinearColor(1, 1, 1, 1), -820, -360, "Color")
    color_alias = vector(mat, "Color", unreal.LinearColor(1, 1, 1, 1), -820, -480, "Color")
    dirt_color = vector(mat, "DirtColor", unreal.LinearColor(0.18, 0.16, 0.13, 1), -820, 740, "Wear")
    wear_color = vector(mat, "WearColor", unreal.LinearColor(0.42, 0.40, 0.36, 1), -820, 520, "Wear")
    decal_color = vector(mat, "DecalColor", unreal.LinearColor(0.12, 0.11, 0.10, 1), -820, 1180, "Decal")
    emis_color = vector(mat, "EmissiveColor", unreal.LinearColor(0.15, 0.55, 0.85, 1), -820, 960, "Emissive")

    roughness = scalar(mat, "Roughness", 0.72, -820, 280, "Surface")
    metallic = scalar(mat, "Metallic", 0.04, -820, 360, "Surface")
    wear_amt = scalar(mat, "WearAmount", 0.35, -560, 560, "Wear")
    dirt_amt = scalar(mat, "DirtAmount", 0.28, -560, 780, "Wear")
    decal_amt = scalar(mat, "DecalAmount", 0.0, -560, 1220, "Decal")
    emis_amt = scalar(mat, "EmissiveIntensity", 0.0, -560, 1000, "Emissive")
    n_strength = scalar(mat, "NormalStrength", 1.0, -820, 80, "Surface")

    tinted = mul(mat, bc, "RGB", tint, "", -560, -240)
    tinted2 = mul(mat, tinted, "", color_alias, "", -380, -240)

    wear_a = mul(mat, wear_mask, "R", wear_amt, "", -360, 520)
    dirt_a = mul(mat, dirt_mask, "R", dirt_amt, "", -360, 740)
    decal_a = mul(mat, decal_mask, "R", decal_amt, "", -360, 1180)

    worn = lerp(mat, tinted2, "", wear_color, "", wear_a, "", -160, -80)
    dirty = lerp(mat, worn, "", dirt_color, "", dirt_a, "", 40, -40)
    painted = lerp(mat, dirty, "", decal_color, "", decal_a, "", 240, -20)
    connect_prop(painted, "", unreal.MaterialProperty.MP_BASE_COLOR)

    n_flat = const3(mat, 0.0, 0.0, 1.0, -560, 40)
    n_lerped = lerp(mat, n_flat, "", nrm, "RGB", n_strength, "", -280, 40)
    connect_prop(n_lerped, "", unreal.MaterialProperty.MP_NORMAL)

    ao = mask(mat, orm, "RGB", True, False, False, False, -560, 240)
    rough_tex = mask(mat, orm, "RGB", False, True, False, False, -560, 300)
    metal_tex = mask(mat, orm, "RGB", False, False, True, False, -560, 360)
    rough = mul(mat, rough_tex, "", roughness, "", -280, 300)
    metal = mul(mat, metal_tex, "", metallic, "", -280, 360)
    wear_rough = add(mat, rough, "", wear_a, "", -80, 320)
    wear_rough_s = saturate(mat, wear_rough, "", 80, 320)
    connect_prop(ao, "", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    connect_prop(wear_rough_s, "", unreal.MaterialProperty.MP_ROUGHNESS)
    connect_prop(metal, "", unreal.MaterialProperty.MP_METALLIC)

    emis = mul(mat, emis_color, "", emis_mask, "R", -280, 960)
    emis2 = mul(mat, emis, "", emis_amt, "", -80, 960)
    connect_prop(emis2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    set_usage(mat, "MATUSAGE_STATIC_MESH")
    set_usage(mat, "MATUSAGE_SKELETAL_MESH")
    set_usage(mat, "MATUSAGE_NANITE")
    finish(mat)
    log("Built M_SkyburnProtocolPBR")
    return mat


def _slope_mask(mat, x, y):
    n = expr(mat, unreal.MaterialExpressionVertexNormalWS, x, y)
    up = const3(mat, 0.0, 0.0, 1.0, x, y + 80)
    ndot = expr(mat, unreal.MaterialExpressionDotProduct, x + 180, y)
    connect(n, "", ndot, "A")
    connect(up, "", ndot, "B")
    slope = one_minus(mat, ndot, "", x + 360, y)
    return saturate(mat, slope, "", x + 520, y)


def _height_mask(mat, x, y):
    wp = expr(mat, unreal.MaterialExpressionWorldPosition, x, y)
    z = mask(mat, wp, "", False, False, True, False, x + 180, y)
    return z


def build_landscape():
    mat = create_material("M_SkyburnProtocolLandscape")
    if not mat:
        warn("Could not create M_SkyburnProtocolLandscape")
        return None

    try:
        mat.set_editor_property("used_with_landscape", True)
    except Exception:
        pass
    set_usage(mat, "MATUSAGE_LANDSCAPE")

    grass_c = vector(mat, "GrassColor", unreal.LinearColor(0.18, 0.28, 0.12, 1), -1200, -200, "Layers")
    sand_c = vector(mat, "SandColor", unreal.LinearColor(0.46, 0.40, 0.28, 1), -1200, -80, "Layers")
    mud_c = vector(mat, "MudColor", unreal.LinearColor(0.16, 0.13, 0.09, 1), -1200, 40, "Layers")
    rock_c = vector(mat, "RockColor", unreal.LinearColor(0.22, 0.21, 0.20, 1), -1200, 160, "Layers")

    grass_r = scalar(mat, "GrassRoughness", 0.82, -1200, 300, "Layers")
    sand_r = scalar(mat, "SandRoughness", 0.74, -1200, 380, "Layers")
    mud_r = scalar(mat, "MudRoughness", 0.90, -1200, 460, "Layers")
    rock_r = scalar(mat, "RockRoughness", 0.68, -1200, 540, "Layers")

    slope_start = scalar(mat, "RockSlopeStart", 0.28, -900, 200, "Blend")
    slope_end = scalar(mat, "RockSlopeEnd", 0.55, -900, 280, "Blend")
    mud_height = scalar(mat, "MudHeight", -200.0, -900, 360, "Blend")
    sand_height = scalar(mat, "SandHeight", 400.0, -900, 440, "Blend")
    blend_width = scalar(mat, "HeightBlendWidth", 350.0, -900, 520, "Blend")

    slope = _slope_mask(mat, -900, 40)
    height = _height_mask(mat, -900, -80)

    # Rock on steep slopes.
    slope_sub = expr(mat, unreal.MaterialExpressionSubtract, -200, 80)
    connect(slope, "", slope_sub, "A")
    connect(slope_start, "", slope_sub, "B")
    slope_div = expr(mat, unreal.MaterialExpressionDivide, -40, 80)
    slope_span = expr(mat, unreal.MaterialExpressionSubtract, -200, 160)
    connect(slope_end, "", slope_span, "A")
    connect(slope_start, "", slope_span, "B")
    connect(slope_sub, "", slope_div, "A")
    connect(slope_span, "", slope_div, "B")
    rock_w = saturate(mat, slope_div, "", 140, 80)

    # Mud in low basins.
    mud_sub = expr(mat, unreal.MaterialExpressionSubtract, -200, 280)
    connect(mud_height, "", mud_sub, "A")
    connect(height, "", mud_sub, "B")
    mud_div = expr(mat, unreal.MaterialExpressionDivide, -40, 280)
    connect(mud_sub, "", mud_div, "A")
    connect(blend_width, "", mud_div, "B")
    mud_w = saturate(mat, mud_div, "", 140, 280)

    # Sand on dry mid-high flats.
    sand_sub = expr(mat, unreal.MaterialExpressionSubtract, -200, 420)
    connect(height, "", sand_sub, "A")
    connect(sand_height, "", sand_sub, "B")
    sand_div = expr(mat, unreal.MaterialExpressionDivide, -40, 420)
    connect(sand_sub, "", sand_div, "A")
    connect(blend_width, "", sand_div, "B")
    sand_w = saturate(mat, sand_div, "", 140, 420)

    grass_sand = lerp(mat, grass_c, "", sand_c, "", sand_w, "", 340, -80)
    with_mud = lerp(mat, grass_sand, "", mud_c, "", mud_w, "", 540, -40)
    with_rock = lerp(mat, with_mud, "", rock_c, "", rock_w, "", 740, 0)
    connect_prop(with_rock, "", unreal.MaterialProperty.MP_BASE_COLOR)

    r_gs = lerp(mat, grass_r, "", sand_r, "", sand_w, "", 340, 300)
    r_mud = lerp(mat, r_gs, "", mud_r, "", mud_w, "", 540, 320)
    r_rock = lerp(mat, r_mud, "", rock_r, "", rock_w, "", 740, 340)
    connect_prop(r_rock, "", unreal.MaterialProperty.MP_ROUGHNESS)

    metal0 = const(mat, 0.0, 740, 440)
    connect_prop(metal0, "", unreal.MaterialProperty.MP_METALLIC)

    finish(mat)
    log("Built M_SkyburnProtocolLandscape")
    return mat


def build_glass():
    mat = create_material("M_SkyburnProtocolGlass")
    if not mat:
        return None
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    try:
        mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    except Exception:
        pass
    try:
        mat.set_editor_property("two_sided", True)
    except Exception:
        pass

    tint = vector(mat, "GlassTint", unreal.LinearColor(0.55, 0.62, 0.64, 1), -600, -80, "Glass")
    opacity = scalar(mat, "Opacity", 0.18, -600, 40, "Glass")
    rough = scalar(mat, "Roughness", 0.06, -600, 120, "Glass")
    metal = scalar(mat, "Metallic", 0.0, -600, 200, "Glass")
    refr = scalar(mat, "Refraction", 1.08, -600, 280, "Glass")
    dirt = scalar(mat, "DirtAmount", 0.12, -600, 360, "Glass")
    dirt_c = vector(mat, "DirtColor", unreal.LinearColor(0.22, 0.21, 0.18, 1), -600, 440, "Glass")
    color = lerp(mat, tint, "", dirt_c, "", dirt, "", -280, 40)
    connect_prop(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    connect_prop(opacity, "", unreal.MaterialProperty.MP_OPACITY)
    connect_prop(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    connect_prop(metal, "", unreal.MaterialProperty.MP_METALLIC)
    try:
        connect_prop(refr, "", unreal.MaterialProperty.MP_REFRACTION)
    except Exception:
        pass
    finish(mat)
    log("Built M_SkyburnProtocolGlass")
    return mat


def build_hologram():
    mat = create_material("M_SkyburnProtocolHologram")
    if not mat:
        return None
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    try:
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    except Exception:
        pass
    try:
        mat.set_editor_property("two_sided", True)
    except Exception:
        pass

    color = vector(mat, "HoloColor", unreal.LinearColor(0.25, 0.72, 0.78, 1), -800, -40, "Holo")
    intensity = scalar(mat, "Intensity", 1.4, -800, 80, "Holo")
    scan = scalar(mat, "ScanlineScale", 48.0, -800, 160, "Holo")
    fres_exp = scalar(mat, "FresnelExponent", 3.2, -800, 240, "Holo")

    fres = expr(mat, unreal.MaterialExpressionFresnel, -520, 200)
    connect(fres_exp, "", fres, "ExponentIn")
    wp = expr(mat, unreal.MaterialExpressionWorldPosition, -800, 340)
    z = mask(mat, wp, "", False, False, True, False, -600, 340)
    scaled = mul(mat, z, "", scan, "", -420, 340)
    sine = expr(mat, unreal.MaterialExpressionSine, -240, 340)
    connect(scaled, "", sine, "")
    scan_s = saturate(mat, sine, "", -80, 340)
    scan_bias = add(mat, scan_s, "", const(mat, 0.35, -80, 420), "", 80, 360)

    body = mul(mat, color, "", intensity, "", -280, 0)
    edged = mul(mat, body, "", fres, "", -80, 40)
    lined = mul(mat, edged, "", scan_bias, "", 140, 40)
    connect_prop(lined, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    connect_prop(fres, "", unreal.MaterialProperty.MP_OPACITY)
    finish(mat)
    log("Built M_SkyburnProtocolHologram")
    return mat


def build_ship_paint():
    mat = create_material("M_SkyburnProtocolShipPaint")
    if not mat:
        return None
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)

    uv = expr(mat, unreal.MaterialExpressionTextureCoordinate, -1400, 0)
    bc = tex_param(mat, "BaseColor", -1100, -200, SAMPLER_COLOR, DEFAULT_COLOR, "Maps")
    nrm = tex_param(mat, "Normal", -1100, 40, SAMPLER_NORMAL, DEFAULT_NORMAL, "Maps")
    orm = tex_param(mat, "ORM", -1100, 260, SAMPLER_MASKS, WHITE, "Maps")
    wear_mask = tex_param(mat, "WearMask", -1100, 480, SAMPLER_MASKS, WHITE, "Wear")
    dirt_mask = tex_param(mat, "DirtMask", -1100, 700, SAMPLER_MASKS, WHITE, "Wear")
    decal_mask = tex_param(mat, "DecalMask", -1100, 920, SAMPLER_MASKS, WHITE, "Decal")
    for sample in (bc, nrm, orm, wear_mask, dirt_mask, decal_mask):
        connect(uv, "", sample, "UVs")

    paint = vector(mat, "PaintColor", unreal.LinearColor(0.28, 0.30, 0.32, 1), -820, -320, "Paint")
    color_alias = vector(mat, "BaseColorTint", unreal.LinearColor(1, 1, 1, 1), -820, -420, "Paint")
    wear_c = vector(mat, "WearColor", unreal.LinearColor(0.45, 0.43, 0.40, 1), -820, 480, "Wear")
    dirt_c = vector(mat, "DirtColor", unreal.LinearColor(0.14, 0.12, 0.10, 1), -820, 700, "Wear")
    decal_c = vector(mat, "DecalColor", unreal.LinearColor(0.55, 0.18, 0.12, 1), -820, 920, "Decal")
    line_c = vector(mat, "PanelLineColor", unreal.LinearColor(0.06, 0.06, 0.07, 1), -820, 1100, "Panels")

    wear_amt = scalar(mat, "WearAmount", 0.4, -560, 520, "Wear")
    dirt_amt = scalar(mat, "DirtAmount", 0.3, -560, 740, "Wear")
    decal_amt = scalar(mat, "DecalAmount", 0.0, -560, 960, "Decal")
    panel_scale = scalar(mat, "PanelScale", 8.0, -560, 1100, "Panels")
    panel_width = scalar(mat, "PanelLineWidth", 0.035, -560, 1180, "Panels")
    roughness = scalar(mat, "Roughness", 0.48, -820, 260, "Surface")
    metallic = scalar(mat, "Metallic", 0.55, -820, 340, "Surface")

    painted = mul(mat, bc, "RGB", paint, "", -560, -220)
    painted = mul(mat, painted, "", color_alias, "", -380, -220)

    # Panel lines from UV grid. Original pattern, not a copied hull layout.
    uv_scaled = mul(mat, uv, "", panel_scale, "", -560, 1100)
    frac = expr(mat, unreal.MaterialExpressionFrac, -380, 1100)
    connect(uv_scaled, "", frac, "")
    uv_u = mask(mat, frac, "", True, False, False, False, -220, 1060)
    uv_v = mask(mat, frac, "", False, True, False, False, -220, 1140)
    # distance to nearest edge: min(frac, 1-frac)
    u_inv = one_minus(mat, uv_u, "", -40, 1020)
    u_min = expr(mat, unreal.MaterialExpressionMin, 120, 1040)
    connect(uv_u, "", u_min, "A")
    connect(u_inv, "", u_min, "B")
    v_inv = one_minus(mat, uv_v, "", -40, 1180)
    v_min = expr(mat, unreal.MaterialExpressionMin, 120, 1160)
    connect(uv_v, "", v_min, "A")
    connect(v_inv, "", v_min, "B")
    edge = expr(mat, unreal.MaterialExpressionMin, 280, 1100)
    connect(u_min, "", edge, "A")
    connect(v_min, "", edge, "B")
    line_sub = expr(mat, unreal.MaterialExpressionSubtract, 440, 1100)
    connect(panel_width, "", line_sub, "A")
    connect(edge, "", line_sub, "B")
    line_w = saturate(mat, line_sub, "", 600, 1100)

    wear_a = mul(mat, wear_mask, "R", wear_amt, "", -280, 500)
    dirt_a = mul(mat, dirt_mask, "R", dirt_amt, "", -280, 720)
    decal_a = mul(mat, decal_mask, "R", decal_amt, "", -280, 940)

    worn = lerp(mat, painted, "", wear_c, "", wear_a, "", -80, -40)
    dirty = lerp(mat, worn, "", dirt_c, "", dirt_a, "", 120, 0)
    decaled = lerp(mat, dirty, "", decal_c, "", decal_a, "", 320, 20)
    paneled = lerp(mat, decaled, "", line_c, "", line_w, "", 780, 20)
    connect_prop(paneled, "", unreal.MaterialProperty.MP_BASE_COLOR)
    connect_prop(nrm, "RGB", unreal.MaterialProperty.MP_NORMAL)

    ao = mask(mat, orm, "RGB", True, False, False, False, -560, 220)
    rough_tex = mask(mat, orm, "RGB", False, True, False, False, -560, 280)
    metal_tex = mask(mat, orm, "RGB", False, False, True, False, -560, 340)
    rough = mul(mat, rough_tex, "", roughness, "", -280, 280)
    metal = mul(mat, metal_tex, "", metallic, "", -280, 340)
    connect_prop(ao, "", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    connect_prop(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    connect_prop(metal, "", unreal.MaterialProperty.MP_METALLIC)

    set_usage(mat, "MATUSAGE_STATIC_MESH")
    set_usage(mat, "MATUSAGE_NANITE")
    finish(mat)
    log("Built M_SkyburnProtocolShipPaint")
    return mat


def build_loot_crate():
    mat = create_material("M_SkyburnProtocolLootCrate")
    if not mat:
        return None
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)

    # Neutral crate. No rarity tint, no emissive stripe, no colored trim.
    tint = vector(mat, "BaseColorTint", unreal.LinearColor(0.36, 0.34, 0.31, 1), -700, -80, "Crate")
    color_alias = vector(mat, "Color", unreal.LinearColor(0.36, 0.34, 0.31, 1), -700, -180, "Crate")
    wear_c = vector(mat, "WearColor", unreal.LinearColor(0.28, 0.27, 0.25, 1), -700, 80, "Crate")
    dirt_c = vector(mat, "DirtColor", unreal.LinearColor(0.18, 0.16, 0.14, 1), -700, 180, "Crate")
    wear_amt = scalar(mat, "WearAmount", 0.45, -700, 280, "Crate")
    dirt_amt = scalar(mat, "DirtAmount", 0.32, -700, 360, "Crate")
    rough = scalar(mat, "Roughness", 0.78, -700, 440, "Crate")
    metal = scalar(mat, "Metallic", 0.08, -700, 520, "Crate")

    base = mul(mat, tint, "", color_alias, "", -420, -80)
    worn = lerp(mat, base, "", wear_c, "", wear_amt, "", -200, 0)
    dirty = lerp(mat, worn, "", dirt_c, "", dirt_amt, "", 0, 20)
    connect_prop(dirty, "", unreal.MaterialProperty.MP_BASE_COLOR)
    connect_prop(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    connect_prop(metal, "", unreal.MaterialProperty.MP_METALLIC)
    emis0 = const3(mat, 0.0, 0.0, 0.0, 0, 200)
    connect_prop(emis0, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(mat)
    log("Built M_SkyburnProtocolLootCrate (neutral, no rarity color)")
    return mat


def build_decal():
    mat = create_material("M_SkyburnProtocolDecal")
    if not mat:
        return None
    try:
        mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_DEFERRED_DECAL)
    except Exception:
        pass
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)

    color = vector(mat, "DecalColor", unreal.LinearColor(0.12, 0.11, 0.10, 1), -500, -40, "Decal")
    opacity = scalar(mat, "Opacity", 0.65, -500, 80, "Decal")
    rough = scalar(mat, "Roughness", 0.7, -500, 160, "Decal")
    mask_tex = tex_param(mat, "DecalMask", -500, 260, SAMPLER_MASKS, WHITE, "Decal")
    tinted_op = mul(mat, mask_tex, "R", opacity, "", -220, 160)
    connect_prop(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    connect_prop(tinted_op, "", unreal.MaterialProperty.MP_OPACITY)
    connect_prop(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(mat)
    log("Built M_SkyburnProtocolDecal")
    return mat


def create_instance(name, parent, scalars=None, vectors=None):
    ensure_folder("/Game/Materials")
    path = "/Game/Materials/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        inst = unreal.EditorAssetLibrary.load_asset(path)
    else:
        factory = unreal.MaterialInstanceConstantFactoryNew()
        inst = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, "/Game/Materials", unreal.MaterialInstanceConstant, factory
        )
    if not inst or not parent:
        return None
    MEL.set_material_instance_parent(inst, parent)
    for key, value in (scalars or {}).items():
        MEL.set_material_instance_scalar_parameter_value(inst, key, float(value))
    for key, value in (vectors or {}).items():
        MEL.set_material_instance_vector_parameter_value(inst, key, value)
    MEL.update_material_instance(inst)
    unreal.EditorAssetLibrary.save_asset(path)
    log("Instance " + name)
    return inst


def build_station_world():
    """Station surfaces with world-aligned UVs so deck plates stay readable on scaled cubes."""
    mat = create_material("M_StationWorld")
    if not mat:
        return None
    try:
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    except Exception:
        pass
    world = expr(mat, unreal.MaterialExpressionWorldPosition, -1600, 0)
    scale = scalar(mat, "WorldScale", 0.004, -1600, 120, "Maps")
    scaled = mul(mat, world, "", scale, "", -1400, 40)
    uv = expr(mat, unreal.MaterialExpressionComponentMask, -1220, 40)
    try:
        uv.set_editor_property("r", True)
        uv.set_editor_property("g", True)
        uv.set_editor_property("b", False)
        uv.set_editor_property("a", False)
    except Exception:
        pass
    connect(scaled, "", uv, "")
    bc = tex_param(mat, "BaseColor", -1000, -220, SAMPLER_COLOR, DEFAULT_COLOR, "Maps")
    nrm = tex_param(mat, "Normal", -1000, 40, SAMPLER_NORMAL, DEFAULT_NORMAL, "Maps")
    orm = tex_param(mat, "ORM", -1000, 280, SAMPLER_MASKS, WHITE, "Maps")
    for sample in (bc, nrm, orm):
        connect(uv, "", sample, "UVs")
    tint = vector(mat, "BaseColorTint", unreal.LinearColor(1, 1, 1, 1), -720, -360, "Color")
    tinted = mul(mat, bc, "RGB", tint, "", -480, -220)
    connect_prop(tinted, "", unreal.MaterialProperty.MP_BASE_COLOR)
    connect_prop(nrm, "RGB", unreal.MaterialProperty.MP_NORMAL)
    rough_tex = mask(mat, orm, "RGB", False, True, False, False, -480, 280)
    roughness = scalar(mat, "Roughness", 0.7, -720, 280, "Surface")
    rough = mul(mat, rough_tex, "", roughness, "", -260, 280)
    connect_prop(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    metallic = scalar(mat, "Metallic", 0.2, -720, 360, "Surface")
    connect_prop(metallic, "", unreal.MaterialProperty.MP_METALLIC)
    set_usage(mat, "MATUSAGE_STATIC_MESH")
    finish(mat)
    log("Built M_StationWorld with world-aligned UVs")
    return mat


def build_station_surfaces():
    """Import the station deck and wall maps onto the shared PBR master."""
    pbr = build_station_world()
    if not pbr:
        pbr_path = "/Game/Materials/M_SkyburnProtocolPBR"
        if not unreal.EditorAssetLibrary.does_asset_exist(pbr_path):
            build_pbr()
        pbr = unreal.EditorAssetLibrary.load_asset(pbr_path)
    surfaces = (
        ("MI_StationDeck", "T_StationFloor_BC", 0.48, 0.72, unreal.LinearColor(0.16, 0.17, 0.18, 1)),
        ("MI_StationWall", "T_StationWall_BC", 0.78, 0.08, unreal.LinearColor(0.42, 0.43, 0.44, 1)),
        ("MI_StationCeiling", "T_StationCeiling_BC", 0.7, 0.12, unreal.LinearColor(0.28, 0.29, 0.30, 1)),
    )
    for name, texture_name, roughness, metallic, tint in surfaces:
        inst = create_instance(
            name,
            pbr,
            scalars={"Roughness": roughness, "Metallic": metallic, "WearAmount": 0.2, "DirtAmount": 0.12},
            vectors={"BaseColorTint": tint, "Color": unreal.LinearColor(1, 1, 1, 1)},
        )
        stem = texture_name[:-3]
        binds = (("BaseColor", texture_name), ("Normal", stem + "_N"), ("ORM", stem + "_ORM"))
        for param, tex_name in binds:
            tex_path = "/Game/Models/Textures/" + tex_name
            if inst and unreal.EditorAssetLibrary.does_asset_exist(tex_path):
                try:
                    unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(
                        inst, param, unreal.EditorAssetLibrary.load_asset(tex_path)
                    )
                    log("MAT bound %s %s" % (name, param))
                except Exception as exc:
                    warn("Could not bind %s %s: %s" % (name, param, exc))
            else:
                warn("MAT missing texture %s for %s" % (tex_path, name))
        if inst:
            unreal.EditorAssetLibrary.save_asset("/Game/Materials/" + name)
    log("Station PBR instances ready")


def build_flight_suit():
    """Fabric flight suit with panel seams, darker gloves and boots, and a chest patch."""
    mat = create_material("M_FlightSuit")
    if not mat:
        return None
    try:
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    except Exception:
        pass
    uv = expr(mat, unreal.MaterialExpressionTextureCoordinate, -1400, 0)
    fabric = vector(mat, "SuitColor", unreal.LinearColor(0.30, 0.34, 0.26, 1), -1100, -220, "Suit")
    glove = vector(mat, "GloveColor", unreal.LinearColor(0.05, 0.05, 0.055, 1), -1100, -80, "Suit")
    boot = vector(mat, "BootColor", unreal.LinearColor(0.04, 0.035, 0.03, 1), -1100, 40, "Suit")
    patch = vector(mat, "PatchColor", unreal.LinearColor(0.72, 0.62, 0.28, 1), -1100, 160, "Suit")
    seam = vector(mat, "SeamColor", unreal.LinearColor(0.08, 0.09, 0.07, 1), -1100, 280, "Suit")

    uv_scaled = mul(mat, uv, "", scalar(mat, "PanelScale", 6.0, -1400, 160, "Suit"), "", -1100, 400)
    frac = expr(mat, unreal.MaterialExpressionFrac, -900, 400)
    connect(uv_scaled, "", frac, "")
    seam_u = mask(mat, frac, "", True, False, False, False, -720, 360)
    seam_v = mask(mat, frac, "", False, True, False, False, -720, 440)
    seam_min = expr(mat, unreal.MaterialExpressionMin, -540, 400)
    connect(seam_u, "", seam_min, "A")
    connect(seam_v, "", seam_min, "B")
    seam_mask = saturate(mat, one_minus(mat, seam_min, "", -360, 400), "", -180, 400)
    paneled = lerp(mat, fabric, "", seam, "", seam_mask, "", 40, -40)

    local = None
    try:
        local = expr(mat, unreal.MaterialExpressionLocalPosition, -1400, 560)
    except Exception:
        local = None
    dressed = paneled
    if local:
        height = mask(mat, local, "", False, False, True, False, -1100, 560)
        boot_mask = saturate(mat, one_minus(mat, height, "", -700, 620), "", -480, 620)
        dressed = lerp(mat, paneled, "", boot, "", boot_mask, "", 220, 40)
        # Hands sit away from the spine in the bind pose.
        lateral = mask(mat, local, "", True, False, False, False, -1100, 760)
        glove_mask = saturate(mat, lateral, "", -700, 760)
        dressed = lerp(mat, dressed, "", glove, "", glove_mask, "", 400, 80)
        chest = mask(mat, local, "", False, False, True, False, -1100, 900)
        patch_mask = saturate(mat, chest, "", -700, 900)
        dressed = lerp(mat, dressed, "", patch, "", patch_mask, "", 580, 120)

    connect_prop(dressed, "", unreal.MaterialProperty.MP_BASE_COLOR)
    connect_prop(scalar(mat, "Roughness", 0.78, -200, 200, "Suit"), "", unreal.MaterialProperty.MP_ROUGHNESS)
    connect_prop(scalar(mat, "Metallic", 0.02, -200, 280, "Suit"), "", unreal.MaterialProperty.MP_METALLIC)
    set_usage(mat, "MATUSAGE_SKELETAL_MESH")
    finish(mat)
    log("Built M_FlightSuit")
    return mat


def build_all():
    ensure_folder("/Game/Materials")
    pbr = build_pbr()
    build_flight_suit()
    landscape = build_landscape()
    glass = build_glass()
    holo = build_hologram()
    ship = build_ship_paint()
    crate = build_loot_crate()
    decal = build_decal()

    create_instance(
        "MI_SkyburnProtocolGreybox",
        pbr,
        scalars={"Roughness": 0.72, "Metallic": 0.04, "WearAmount": 0.2, "DirtAmount": 0.15},
        vectors={"BaseColorTint": unreal.LinearColor(0.32, 0.31, 0.29, 1), "Color": unreal.LinearColor(0.32, 0.31, 0.29, 1)},
    )
    create_instance(
        "MI_LootCrateNeutral",
        crate,
        scalars={"Roughness": 0.78, "Metallic": 0.08, "WearAmount": 0.45, "DirtAmount": 0.32},
        vectors={
            "BaseColorTint": unreal.LinearColor(0.36, 0.34, 0.31, 1),
            "Color": unreal.LinearColor(0.36, 0.34, 0.31, 1),
        },
    )
    create_instance(
        "MI_ShipPaint_LoanSkiff",
        ship,
        scalars={"Roughness": 0.38, "Metallic": 0.62, "WearAmount": 0.28, "DirtAmount": 0.16, "DecalAmount": 0.0},
        vectors={"PaintColor": unreal.LinearColor(0.74, 0.76, 0.78, 1), "BaseColorTint": unreal.LinearColor(0.9, 0.91, 0.92, 1)},
    )
    loan_path = "/Game/Models/Textures/T_LoanSkiff_BC"
    if unreal.EditorAssetLibrary.does_asset_exist("/Game/Materials/MI_ShipPaint_LoanSkiff") and unreal.EditorAssetLibrary.does_asset_exist(loan_path):
        loan = unreal.EditorAssetLibrary.load_asset("/Game/Materials/MI_ShipPaint_LoanSkiff")
        try:
            unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(
                loan, "BaseColor", unreal.EditorAssetLibrary.load_asset(loan_path)
            )
            unreal.EditorAssetLibrary.save_asset("/Game/Materials/MI_ShipPaint_LoanSkiff")
            log("MAT bound MI_ShipPaint_LoanSkiff BaseColor")
        except Exception as exc:
            warn("Could not bind Loan Skiff paint: " + str(exc))
    create_instance(
        "MI_HangarMetal",
        pbr,
        scalars={"Roughness": 0.42, "Metallic": 0.78, "WearAmount": 0.18, "DirtAmount": 0.1},
        vectors={"BaseColorTint": unreal.LinearColor(0.07, 0.08, 0.09, 1), "Color": unreal.LinearColor(1, 1, 1, 1)},
    )
    create_instance(
        "MI_CasinoNeon",
        pbr,
        scalars={"Roughness": 0.25, "Metallic": 0.1, "EmissiveIntensity": 8.0},
        vectors={"BaseColorTint": unreal.LinearColor(0.15, 0.85, 1.0, 1), "EmissiveColor": unreal.LinearColor(0.2, 0.9, 1.0, 1), "Color": unreal.LinearColor(1, 1, 1, 1)},
    )
    log("Material library ready")
    return {
        "pbr": pbr,
        "landscape": landscape,
        "glass": glass,
        "hologram": holo,
        "ship": ship,
        "crate": crate,
        "decal": decal,
    }


if __name__ == "__main__":
    build_all()
