# Blender to Unreal pipeline

Models team owns this folder.

## Generate original meshes

Blender 4.x or 5.x, from the repo root:

```bat
blender --background --python Tools/Blender/generate_all.py
```

Individual generators:

- `generate_ships.py` — Loan Skiff, Needlewake, Keelrunner, Holdfast
- `generate_props.py` — crates, vault, lockers, cover, doors, casino, station modules
- `generate_weapons.py` — pistol, SMG, rifle, shotgun
- `generate_characters.py` — MakeHuman CC0 pilots on a Manny-compatible skeleton

Output lands in `SourceArt/` (`.blend`) and `Content/Models/` (FBX, GLB, textures, previews).

## Export a hand-edited blend

1. Model in meters. A standing human is about 1.8 m tall. Unreal will store that as 180 cm.
2. Put the high mesh, LOD1, and LOD2 in the same file if you have them. Name them `SM_Crate_LOD0`, `SM_Crate_LOD1`, `SM_Crate_LOD2`.
3. Name Principled texture nodes or images so they contain `BaseColor`/`Albedo`, `Normal`, and `ORM` or `Roughness`.
4. Name sockets `SOCKET_Muzzle`, `SOCKET_Sight`, `SOCKET_Thruster_L`, and so on.
5. From a terminal:

```bat
blender --background SourceArt/Crate.blend --python Tools/Blender/export_to_unreal.py -- --out Tools/Blender/export
```

Weapons and ships keep their authored pivots with `--keep-pivot`. Props use bottom-center pivots.

6. Import the FBX and PNG files into `Content/Models/` using the steps printed by the script, or run `Tools/Blender/unreal_import_models.py` in the editor.

## Scale check

After import, drop the mesh next to the UE5 mannequin. If the crate is 100 times too small or too large, the FBX unit scale was skipped. Re-export with this script rather than scaling the actor in the level.

## Collision

The script adds a `UCX_` child when none exists. Replace that box with a tighter hull before the art pass ships.

## Animation

`unreal_setup_animbp.py` creates the AnimBP shell and empty blend spaces. The state machine, IK, Control Rig, vault montage, and hit reacts still need the editor clicks in `Docs/Teams/Models.md`.
