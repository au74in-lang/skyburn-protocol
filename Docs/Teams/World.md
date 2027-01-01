# Skyburns World

Owns terrain, maps, World Partition, lighting volumes, greybox, and planet layout.

## What this pass ships

- Runtime C++ layout for Haven, Homestead, and Ashwake so Play still works on `/Engine/Maps/Entry`.
- `AAtmosphereBoundaryVolume` — leave-atmosphere shell in any direction. Query `IsPastLeaveMargin` / `GetLeaveAlpha`.
- `APlanetSkyRig` — Sky Atmosphere, Volumetric Clouds, sun, skylight, height fog.
- Homestead hex plot pads matching `DT_HomesteadPlots.csv` prices, plus T3/T4 `AOrbitalStationAnchor` points.
- Ashwake vault site markers, extract pads, multi-level cover, and `ASearchlightRoute` splines.
- 505×505 16-bit heightmaps in `Content/Planets/<Planet>/`.
- Editor script `Content/Python/skyburnprotocol_world.py`.

Canonical coordinates live in `Source/SkyburnProtocol/World/SkyburnProtocolWorldLayout.h` and `Docs/Planets/`.

## Editor steps Austin still clicks

The cloud agent cannot open Unreal Editor 5.9. After pulling this branch:

1. Generate project files and build **SkyburnProtocolEditor** (Development Editor, Win64).
2. Open `SkyburnProtocol.uproject`. Enable **Python Editor Script Plugin**, **PCG**, **Water**, and **Landmass** if asked.
3. **Tools → Execute Python Script** → `Content/Python/skyburnprotocol_bootstrap.py`.
4. **Tools → Execute Python Script** → `Content/Python/skyburnprotocol_world.py`.
5. Watch the Output Log for `[Skyburn Protocol World]` lines.

### Landscape import (if the script only spawned an empty Landscape actor)

For each planet:

1. Open `/Game/Maps/L_Haven`, `L_Homestead`, or `L_Ashwake`.
2. Switch to **Landscape Mode**.
3. **Import from File**.
4. Pick `Content/Planets/<Planet>/HM_<Planet>.r16` (or the `.png`).
5. Resolution **505 × 505**, 16-bit.
6. Scale: Haven `100, 100, 80`. Homestead `200, 200, 120`. Ashwake `400, 400, 180`.
7. Assign a landscape material when Skyburns Art delivers one. Until then the default landscape material is fine.
8. If the fallback greybox tiles (`TerrainFallback_*`) are still in the level, delete them after the landscape imports.

If heightmaps are missing, run `python3 Content/World/generate_heightmaps.py` from the repo root.

### Water river on Ashwake

1. Confirm the **Water** plugin is on.
2. If `Ashwake_River` is missing, place **Water Body River**.
3. Match the spline in `Docs/Planets/Ashwake.md`: ridge → bowl → docks.
4. Carve banks so a few crossings stay vaultable and the rest block.
5. Delete `RiverFallback_*` slabs after the Water body exists.

### PCG foliage and rocks

1. Create PCG graphs (Skyburns Art/Skyburns World lookdev):
   - `/Game/Planets/Ashwake/PCG_Scrub`
   - `/Game/Planets/Ashwake/PCG_Rocks`
   - `/Game/Planets/Ashwake/PCG_DockWeeds`
   - `/Game/Planets/Homestead/PCG_Grass`
2. Select each `PCG_*` volume and assign the matching graph.
3. Generate. Do not hand-place every plant.

### World Partition

1. `L_Ashwake` and `L_Homestead` must be World Partition maps.
2. If a map was created without WP: **Tools → Convert Level to World Partition**.
3. Keep Player Start, sky rig, atmosphere volume, and raid game mode always loaded.
4. Landscape, foliage, and far docks stream.

### Lighting and sky

1. Confirm each map has Directional Light (atmosphere sun), Sky Light (real-time capture), Sky Atmosphere, Volumetric Cloud, Exponential Height Fog.
2. Build lighting is not required (dynamic GI). Recapture the skylight after the landscape exists.

### Play check

1. Set Game Default Map to `/Game/Maps/L_Haven` after maps exist.
2. Walk Haven pads → hangar → Neon Wake interior → cosmetics → quest markers.
3. Homestead: walk each hex pad, confirm prices 90 / 75 / 125 / 110 / 80.
4. Ashwake: starter caches near Player Start, alleys, docks, vault markers, open sky over extract pads.
5. Fly the ship up **or** out past the atmosphere shell in any direction. Skyburns Vehicles still use a Z ceiling until they call the volume (see contracts).

## Contract changes other teams need

Skyburns World did **not** edit shared files. These callers should switch in their own PRs:

| Team | Change |
| --- | --- |
| **Skyburns Vehicles** | `ASkyburnProtocolShipPawn::IsAboveAtmosphere` should call `AAtmosphereBoundaryVolume::FindInWorld` and `IsPastLeaveMargin`. Current code only tests `Z >= 18000`. |
| **Skyburns Respawn and Raids** | Spawn vaults at `AWorldSiteMarker` ids `Ashwake_Vault_*`. Drive searchlights along `ASearchlightRoute`. Treat extract as leaving the atmosphere volume, including on Ashwake. |
| **Skyburns Loot and Economy** | Snap casino tables, cosmetics, and quest NPCs to Haven markers. Snap plot actors to `PlotPad_<PlotId>`. Attach T3/T4 stations to `AOrbitalStationAnchor`. Plot prices stay 90 / 75 / 125 / 110 / 80. |
| **Skyburns Gameplay** | No change required. Player Start is placed by Skyburns World. |
| **Skyburns Art** | Landscape materials, water material, PCG meshes, per-planet grade. Skyburns World loads `/Game/Materials/M_SkyburnProtocolPBR` when it exists and no-ops otherwise. |
| **Skyburns Models** | District meshes for hangar, casino interior, docks, alleys, hex pads. Pivot bottom center, `SM_Name_LOD0`. |
| **Shared / Build.cs** | Optional later: add `Landscape`, `Water`, `PCG` to `SkyburnProtocol.Build.cs` if C++ needs those APIs. This PR stays on Engine modules only. |

Design-blueprint zone numbers (`ZoneRadius` 132, `AtmosphereCeiling` 78, `LeaveMargin` 36) are web-prototype meters. Skyburns World converts to centimeters and scales each planet so the shell covers the landscape. Other teams should query the volume instead of hard-coding those meters.

## Owned folders touched

- `Source/SkyburnProtocol/World/`
- `Content/Python/skyburnprotocol_world.py`
- `Content/World/`
- `Content/Planets/`
- `Docs/Planets/`
- `Docs/MapLayouts/`
- `Docs/Teams/World.md`
