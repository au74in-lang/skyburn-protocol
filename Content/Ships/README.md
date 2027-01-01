# Ships

Vehicles owns this folder. C++ greybox ships fly before custom meshes exist.

## Expected assets

Load by path. Missing assets stay silent and the cube greybox remains.

| Path | Use |
| --- | --- |
| `/Game/Ships/SM_LoanSkiff_LOD0` | Loan Skiff hull |
| `/Game/Ships/SM_Needlewake_LOD0` | Needlewake hull |
| `/Game/Ships/SM_Keelrunner_LOD0` | Keelrunner hull |
| `/Game/Ships/SM_Holdfast_LOD0` | Holdfast hull |
| `/Game/Ships/SM_ShipGear` | Landing gear strut |
| `/Game/FX/NS_EngineExhaust` | Main engine and maneuvering jets |
| `/Game/FX/NS_Muzzle` | Ship bolt muzzle |
| `/Game/Audio/MS_ShipEngine_T<tier>_V1` | Engine loop one-shots |

Mesh contract: centimeters, +X forward after Unreal import, `SM_Name_LOD0` / `LOD1` / `LOD2`.

## Data

Stats and prices come from `/Game/Data/DT_Ships` when that table exists. Until then `USkyburnProtocolDataCatalog` uses the version-3-stable defaults.
