# Blender to Unreal pipeline

Models team owns this folder.

## Export

1. Model in meters. A standing human is about 1.8 m tall. Unreal will store that as 180 cm.
2. Put the high mesh, LOD1, and LOD2 in the same file if you have them. Name them `SM_Crate_LOD0`, `SM_Crate_LOD1`, `SM_Crate_LOD2`.
3. Name Principled texture nodes or images so they contain `BaseColor`/`Albedo`, `Normal`, and `ORM` or `Roughness`.
4. From a terminal:

```bat
blender --background SourceArt/Crate.blend --python Tools/Blender/export_to_unreal.py -- --out Tools/Blender/export
```

5. Import the FBX and PNG files into `Content/Models/` using the steps printed by the script.

## Scale check

After import, drop the mesh next to the UE5 mannequin. If the crate is 100 times too small or too large, the FBX unit scale was skipped. Re-export with this script rather than scaling the actor in the level.

## Collision

The script adds a `UCX_` child when none exists. Replace that box with a tighter hull before the art pass ships.
