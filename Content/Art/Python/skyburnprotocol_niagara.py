# Scaffold Niagara system assets for Skyburn Protocol VFX.
# UE 5.9 Python can create the system assets. Emitter graphs still need the
# manual steps in Docs/Teams/Art.md and Docs/VisualReference/NiagaraSpecs.md.
# Missing systems stay silent at runtime.

from __future__ import annotations

import unreal

SYSTEMS = [
    {
        "name": "NS_Muzzle",
        "role": "Short GPU muzzle flash. Soft sprite core, 0.04-0.08 s, no lingering glow.",
        "sim": "GPU",
        "lifetime": "0.06",
    },
    {
        "name": "NS_Impact",
        "role": "Surface hit. Dust chip plus a few sparks. Soft particles, 0.25 s.",
        "sim": "GPU",
        "lifetime": "0.25",
    },
    {
        "name": "NS_ShieldHit",
        "role": "Hex ripple on the shield. Readable at Rob Run distance, no health-bar clutter.",
        "sim": "GPU",
        "lifetime": "0.22",
    },
    {
        "name": "NS_ShieldBreak",
        "role": "Shield collapse burst. Stronger than a hit, still short.",
        "sim": "GPU",
        "lifetime": "0.40",
    },
    {
        "name": "NS_Sparks",
        "role": "Metal sparks for glass, cover, and hull hits.",
        "sim": "GPU",
        "lifetime": "0.35",
    },
    {
        "name": "NS_Dust",
        "role": "Foot, land, vault, and crate dust. Soft particles, low opacity.",
        "sim": "GPU",
        "lifetime": "0.70",
    },
    {
        "name": "NS_Smoke",
        "role": "Slow smoke after a break or engine cough.",
        "sim": "GPU",
        "lifetime": "1.80",
    },
    {
        "name": "NS_EngineExhaust",
        "role": "Ship exhaust plume. Soft, heat-tinted, no arcade trail.",
        "sim": "GPU",
        "lifetime": "0.45",
    },
    {
        "name": "NS_HeatShimmer",
        "role": "Refraction card behind exhaust. Subtle, not a heat-haze wall.",
        "sim": "GPU",
        "lifetime": "0.30",
    },
    {
        "name": "NS_AtmosphericEntry",
        "role": "Plasma sheath on atmosphere entry. Warm, short, readable from chase cam.",
        "sim": "GPU",
        "lifetime": "0.80",
    },
    {
        "name": "NS_VaporTrail",
        "role": "Thin vapor from wingtips and hard turns.",
        "sim": "GPU",
        "lifetime": "1.10",
    },
    {
        "name": "NS_JumpStreak",
        "role": "Jump / atmosphere streak. Brief speed lines, then gone.",
        "sim": "GPU",
        "lifetime": "0.35",
    },
]


def log(msg):
    unreal.log("[Skyburn Protocol Art] " + msg)


def warn(msg):
    unreal.log_warning("[Skyburn Protocol Art] " + msg)


def ensure_folder(path):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def create_system(name, folder):
    path = folder + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log(name + " already exists at " + path)
        return unreal.EditorAssetLibrary.load_asset(path)

    factory = None
    if hasattr(unreal, "NiagaraSystemFactoryNew"):
        factory = unreal.NiagaraSystemFactoryNew()
    if factory is None:
        warn("NiagaraSystemFactoryNew missing. Create " + path + " by hand.")
        return None

    system = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, unreal.NiagaraSystem, factory
    )
    if not system:
        warn("Failed to create " + path)
        return None

    try:
        system.set_editor_property("fixed_bounds", unreal.Box(unreal.Vector(-400, -400, -400), unreal.Vector(400, 400, 400)))
    except Exception:
        pass

    unreal.EditorAssetLibrary.save_asset(path)
    log("Scaffolded " + path)
    return system


def scaffold_all():
    ensure_folder("/Game/VFX")
    created = []
    for spec in SYSTEMS:
        system = create_system(spec["name"], "/Game/VFX")
        created.append(spec["name"])
        log("%s | %s | sim %s | life %ss" % (spec["name"], spec["role"], spec["sim"], spec["lifetime"]))
    log("Niagara scaffolds: %d. Finish GPU emitters and soft particles in the Niagara editor." % len(created))
    log("Runtime loads /Game/FX first (existing contract), then /Game/VFX.")
    return created


if __name__ == "__main__":
    scaffold_all()
