# Blender to Unreal PBR

Use `Tools/Blender/export_to_unreal.py`. Models team owns the export. Art team owns the Unreal master material.

## Textures

| Blender | Unreal asset | Color space |
| --- | --- | --- |
| Base Color / Albedo | `T_Name_BC` | sRGB |
| Normal | `T_Name_N` | Normal map, linear |
| ORM (AO, Roughness, Metallic) | `T_Name_ORM` | Linear masks |

If ORM is missing, pack AO in R, Roughness in G, and Metallic in B.

## Master material

Create `/Game/Materials/M_SkyburnProtocolPBR` with:

- Vector parameter `BaseColorTint`
- Scalar `Roughness`
- Scalar `Metallic`
- Texture samples for BC, N, ORM when those maps exist

Greybox cubes already try to load this material.

## Scale

Blender meters, Unreal centimeters. A 1 m cube is 100 uu on a side.

## Generated maps

`Tools/Blender/generate_all.py` writes `T_Name_BC`, `T_Name_N`, and `T_Name_ORM` into `Content/Models/Textures/`. Import those with `Tools/Blender/unreal_import_models.py`. Art still owns `/Game/Materials/M_SkyburnProtocolPBR`.
