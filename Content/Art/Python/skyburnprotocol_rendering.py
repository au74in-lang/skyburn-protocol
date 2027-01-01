# Apply Skyburn Protocol renderer CVars in the editor session.
# Project defaults already live in Config/DefaultEngine.ini (shared contract).
# This script confirms Lumen, hardware RT, VSM, Nanite, and contact shadows.

from __future__ import annotations

import unreal

# r.Nanite.ProjectEnabled and r.RayTracing are read-only at runtime.
# They stay in Config/DefaultEngine.ini.
EPIC_CVARS = [
    "r.DynamicGlobalIlluminationMethod 1",
    "r.ReflectionMethod 1",
    "r.Shadow.Virtual.Enable 1",
    "r.Shadow.Virtual.MaxPhysicalPages 1536",
    "r.Shadow.Virtual.MaxDistance 8000",
    "r.Lumen.HardwareRayTracing 1",
    "r.Lumen.Reflections.HardwareRayTracing 1",
    "r.Lumen.TraceMeshSDFs 0",
    "r.ContactShadows 1",
    "r.SSR.Quality 3",
    "r.DefaultFeature.MotionBlur 0",
]


def log(msg):
    unreal.log("[Skyburn Protocol Art] " + msg)


def apply_epic_session():
    world = None
    try:
        world = unreal.EditorLevelLibrary.get_editor_world()
    except Exception:
        pass
    for cmd in EPIC_CVARS:
        try:
            unreal.SystemLibrary.execute_console_command(world, cmd)
            log("CVar " + cmd)
        except Exception as exc:
            unreal.log_warning("[Skyburn Protocol Art] Could not set %s (%s)" % (cmd, exc))
    log("Epic session CVars applied. Scalability groups still live in Content/Art/Rendering/SkyburnProtocolScalability.ini.")
    log("Copy that file to Config/DefaultScalability.ini only in a named contract PR.")


if __name__ == "__main__":
    apply_epic_session()
