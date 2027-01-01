# Apply Skyburn Protocol planet Post Process Volume presets in the open maps.
# World owns lighting volumes. This script writes Art look numbers onto an unbound volume
# tagged SkyburnProtocolArtLook so the grade is present even before World places volumes.

from __future__ import annotations

import unreal

PLANETS = {
    "L_Haven": "Haven",
    "L_Homestead": "Homestead",
    "L_Ashwake": "Ashwake",
}

LOOKS = {
    "Haven": {
        "lut": "/Game/Art/LUTs/T_LUT_Haven",
        "bloom_intensity": 0.28,
        "bloom_threshold": 1.25,
        "auto_exposure_bias": 0.04,
        "auto_exposure_min_brightness": -2.0,
        "auto_exposure_max_brightness": 14.0,
        "auto_exposure_low_percent": 75.0,
        "auto_exposure_high_percent": 88.0,
        "color_saturation": (1.02, 1.00, 0.97, 1.0),
        "color_contrast": (1.02, 1.02, 1.01, 1.0),
        "color_gamma": (1.0, 1.0, 1.0, 1.0),
        "color_gain": (1.03, 1.01, 0.98, 1.0),
        "white_temp": 6650.0,
        "white_tint": 0.0,
        "film_slope": 0.90,
        "film_toe": 0.48,
        "film_shoulder": 0.24,
        "film_black_clip": 0.0,
        "film_white_clip": 0.06,
        "vignette_intensity": 0.20,
        "film_grain_intensity": 0.045,
        "ambient_occlusion_intensity": 0.48,
        "ambient_occlusion_radius": 120.0,
        "scene_fringe_intensity": 0.07,
        "color_grading_intensity": 0.78,
    },
    "Homestead": {
        "lut": "/Game/Art/LUTs/T_LUT_Homestead",
        "bloom_intensity": 0.30,
        "bloom_threshold": 1.20,
        "auto_exposure_bias": 0.08,
        "auto_exposure_min_brightness": -2.0,
        "auto_exposure_max_brightness": 14.0,
        "auto_exposure_low_percent": 74.0,
        "auto_exposure_high_percent": 90.0,
        "color_saturation": (0.94, 1.04, 0.90, 1.0),
        "color_contrast": (1.03, 1.04, 1.02, 1.0),
        "color_gamma": (1.0, 1.01, 0.99, 1.0),
        "color_gain": (0.98, 1.04, 0.94, 1.0),
        "white_temp": 6400.0,
        "white_tint": -0.02,
        "film_slope": 0.90,
        "film_toe": 0.50,
        "film_shoulder": 0.26,
        "film_black_clip": 0.0,
        "film_white_clip": 0.04,
        "vignette_intensity": 0.18,
        "film_grain_intensity": 0.055,
        "ambient_occlusion_intensity": 0.50,
        "ambient_occlusion_radius": 130.0,
        "scene_fringe_intensity": 0.06,
        "color_grading_intensity": 0.80,
    },
    "Ashwake": {
        "lut": "/Game/Art/LUTs/T_LUT_Ashwake",
        "bloom_intensity": 0.36,
        "bloom_threshold": 1.05,
        "auto_exposure_bias": -0.18,
        "auto_exposure_min_brightness": -3.0,
        "auto_exposure_max_brightness": 12.0,
        "auto_exposure_low_percent": 70.0,
        "auto_exposure_high_percent": 86.0,
        "color_saturation": (0.82, 0.80, 0.74, 1.0),
        "color_contrast": (1.10, 1.08, 1.05, 1.0),
        "color_gamma": (1.02, 0.99, 0.96, 1.0),
        "color_gain": (1.06, 0.94, 0.84, 1.0),
        "white_temp": 5100.0,
        "white_tint": 0.05,
        "film_slope": 0.84,
        "film_toe": 0.58,
        "film_shoulder": 0.30,
        "film_black_clip": 0.01,
        "film_white_clip": 0.04,
        "vignette_intensity": 0.32,
        "film_grain_intensity": 0.11,
        "ambient_occlusion_intensity": 0.68,
        "ambient_occlusion_radius": 95.0,
        "scene_fringe_intensity": 0.10,
        "color_grading_intensity": 0.92,
    },
}


def log(msg):
    unreal.log("[Skyburn Protocol Art] " + msg)


def _put(settings, name, value):
    settings.set_editor_property("override_" + name, True)
    settings.set_editor_property(name, value)


def apply_look_to_settings(settings, look, enable_fringe=True):
    _put(settings, "tone_curve_amount", 1.0)
    _put(settings, "film_slope", look["film_slope"])
    _put(settings, "film_toe", look["film_toe"])
    _put(settings, "film_shoulder", look["film_shoulder"])
    _put(settings, "film_black_clip", look["film_black_clip"])
    _put(settings, "film_white_clip", look["film_white_clip"])
    _put(settings, "expand_gamut", 0.7)
    _put(settings, "blue_correction", 0.55)
    _put(settings, "bloom_intensity", look["bloom_intensity"])
    _put(settings, "bloom_threshold", look["bloom_threshold"])
    _put(settings, "vignette_intensity", look["vignette_intensity"])
    _put(settings, "film_grain_intensity", look["film_grain_intensity"])
    _put(settings, "ambient_occlusion_intensity", look["ambient_occlusion_intensity"])
    _put(settings, "ambient_occlusion_radius", look["ambient_occlusion_radius"])
    _put(settings, "ambient_occlusion_quality", 70.0)
    _put(settings, "auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM)
    _put(settings, "auto_exposure_bias", look["auto_exposure_bias"])
    _put(settings, "auto_exposure_min_brightness", look["auto_exposure_min_brightness"])
    _put(settings, "auto_exposure_max_brightness", look["auto_exposure_max_brightness"])
    _put(settings, "auto_exposure_low_percent", look["auto_exposure_low_percent"])
    _put(settings, "auto_exposure_high_percent", look["auto_exposure_high_percent"])
    sat = look["color_saturation"]
    con = look["color_contrast"]
    gam = look["color_gamma"]
    gain = look["color_gain"]
    _put(settings, "color_saturation", unreal.Vector4(sat[0], sat[1], sat[2], sat[3]))
    _put(settings, "color_contrast", unreal.Vector4(con[0], con[1], con[2], con[3]))
    _put(settings, "color_gamma", unreal.Vector4(gam[0], gam[1], gam[2], gam[3]))
    _put(settings, "color_gain", unreal.Vector4(gain[0], gain[1], gain[2], gain[3]))
    _put(settings, "white_temp", look["white_temp"])
    _put(settings, "white_tint", look["white_tint"])
    fringe = look["scene_fringe_intensity"] if enable_fringe else 0.0
    _put(settings, "scene_fringe_intensity", fringe)
    lut_path = look["lut"]
    if unreal.EditorAssetLibrary.does_asset_exist(lut_path):
        lut = unreal.EditorAssetLibrary.load_asset(lut_path)
        _put(settings, "color_grading_lut", lut)
        _put(settings, "color_grading_intensity", look["color_grading_intensity"])
    return settings


def _find_art_volume(actor_sub):
    for actor in actor_sub.get_all_level_actors():
        if isinstance(actor, unreal.PostProcessVolume):
            try:
                tags = [str(t) for t in actor.tags]
            except Exception:
                tags = []
            if "SkyburnProtocolArtLook" in tags:
                return actor
    return None


def apply_to_open_level(planet_name, enable_fringe=True):
    look = LOOKS[planet_name]
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    volume = _find_art_volume(actor_sub)
    if volume is None:
        for actor in actor_sub.get_all_level_actors():
            if isinstance(actor, unreal.PostProcessVolume):
                volume = actor
                break
    if volume is None:
        volume = actor_sub.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
        volume.set_actor_label("PPV_SkyburnProtocolArt_" + planet_name)
        try:
            volume.tags = ["SkyburnProtocolArtLook"]
        except Exception:
            pass
    volume.set_editor_property("unbound", True)
    volume.set_editor_property("priority", 10.0)
    volume.set_editor_property("blend_weight", 1.0)
    settings = volume.get_editor_property("settings")
    apply_look_to_settings(settings, look, enable_fringe)
    volume.set_editor_property("settings", settings)
    log("Applied %s post process preset" % planet_name)
    return volume


def apply_all_maps(enable_fringe=True):
    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    for map_name, planet in PLANETS.items():
        asset = "/Game/Maps/" + map_name
        if not unreal.EditorAssetLibrary.does_asset_exist(asset):
            log(map_name + " is missing. Run Content/Python/skyburnprotocol_bootstrap.py first.")
            continue
        level_editor.load_level(asset)
        apply_to_open_level(planet, enable_fringe)
        level_editor.save_current_level()
        log("Saved look on " + map_name)


if __name__ == "__main__":
    apply_all_maps()
