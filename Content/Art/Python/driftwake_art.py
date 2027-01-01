# Driftwake Art bootstrap. Run after Content/Python/driftwake_bootstrap.py.
# Tools > Execute Python Script > Content/Art/Python/driftwake_art.py
# Or Output Log: py "Content/Art/Python/driftwake_art.py"

from __future__ import annotations

import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import unreal
import driftwake_luts
import driftwake_materials
import driftwake_niagara
import driftwake_postprocess
import driftwake_rendering


def log(msg):
    unreal.log("[Driftwake Art] " + msg)


def run():
    log("Art bootstrap start")
    for folder in ("/Game/Art", "/Game/Art/LUTs", "/Game/Materials", "/Game/VFX"):
        if not unreal.EditorAssetLibrary.does_directory_exist(folder):
            unreal.EditorAssetLibrary.make_directory(folder)

    driftwake_luts.generate_pngs()
    driftwake_luts.import_into_unreal()
    driftwake_materials.build_all()
    driftwake_niagara.scaffold_all()
    driftwake_postprocess.apply_all_maps(enable_fringe=True)
    driftwake_rendering.apply_epic_session()
    log("Art bootstrap done. Finish Niagara emitter graphs using Docs/VisualReference/NiagaraSpecs.md.")
    log("Manual steps: Docs/Teams/Art.md")


run()
