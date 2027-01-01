# Skyburn Protocol Art bootstrap. Run after Content/Python/skyburnprotocol_bootstrap.py.
# Tools > Execute Python Script > Content/Art/Python/skyburnprotocol_art.py
# Or Output Log: py "Content/Art/Python/skyburnprotocol_art.py"

from __future__ import annotations

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import unreal
import skyburnprotocol_luts
import skyburnprotocol_materials
import skyburnprotocol_niagara
import skyburnprotocol_postprocess
import skyburnprotocol_rendering


def log(msg):
    unreal.log("[Skyburn Protocol Art] " + msg)


def run():
    log("Art bootstrap start")
    for folder in ("/Game/Art", "/Game/Art/LUTs", "/Game/Materials", "/Game/VFX"):
        if not unreal.EditorAssetLibrary.does_directory_exist(folder):
            unreal.EditorAssetLibrary.make_directory(folder)

    skyburnprotocol_luts.generate_pngs()
    skyburnprotocol_luts.import_into_unreal()
    skyburnprotocol_materials.build_all()
    skyburnprotocol_materials.build_station_surfaces()
    skyburnprotocol_niagara.scaffold_all()
    skyburnprotocol_postprocess.apply_all_maps(enable_fringe=True)
    skyburnprotocol_rendering.apply_epic_session()
    try:
        unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    except Exception as exc:
        unreal.log_warning("[Skyburn Protocol Art] Save before exit failed: " + str(exc))
    try:
        unreal.SystemLibrary.collect_garbage()
    except Exception:
        pass
    log("Art bootstrap done. Finish Niagara emitter graphs using Docs/VisualReference/NiagaraSpecs.md.")
    log("Manual steps: Docs/Teams/Art.md")


run()
