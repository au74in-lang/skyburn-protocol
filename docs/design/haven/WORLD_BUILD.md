# Haven island world build

Skyburns World. Greybox generator for the approved Haven island hub.

This pass creates a **new** map, `/Game/Maps/L_Haven_Island`. Existing `/Game/Maps/L_Haven` stays untouched. Gameplay, movement, and camera code are not changed.

Approved design notes live on `cursor/haven-safe-zone-design-796a` in `docs/design/haven/HAVEN_PLAN.md`. Austin's later layout call replaces Dock Row: Haven has ships, not boats. The south-east shore is **outdoor hangars**. The east district is **indoor hangars**.

Haven rules for this hub: real-money cosmetics, scrip casino, and quests. No selling. No cargo banking. No combat.

## How to run on Windows

Engine: `C:/Users/au74i/Epic Games/UE_5.9`  
Project: `D:/Projects/Driftwake/SkyburnProtocol.uproject`

Compile `SkyburnProtocolEditor` first so `HavenGameMode`, `WorldLayoutActor`, and `HavenCasinoActor` load.

Headless:

```bat
"C:/Users/au74i/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "D:/Projects/Driftwake/SkyburnProtocol.uproject" -ExecutePythonScript="D:/Projects/Driftwake/Content/Python/build_haven_island.py" -unattended -nop4 -nosplash -AllowCommandletRendering
```

Same generator, alternate path:

```bat
"C:/Users/au74i/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "D:/Projects/Driftwake/SkyburnProtocol.uproject" -ExecutePythonScript="D:/Projects/Driftwake/Scripts/World/build_haven_island.py" -unattended -nop4 -nosplash -AllowCommandletRendering
```

In the editor: **Tools → Execute Python Script** → `Content/Python/build_haven_island.py`.

Heightmap only, no Unreal:

```bat
python D:/Projects/Driftwake/Content/Python/build_haven_island.py --heightmap-only
```

Watch the Output Log for `[Haven Island]` lines. Enable **Python Editor Script Plugin**, **Editor Scripting Utilities**, **Water**, **Landmass**, and **PCG** if the editor asks.

`-AllowCommandletRendering` is required for the SceneCapture2D satellite export. If capture fails, the generator still writes a height-colored preview to `Content/Planets/HavenIsland/T_HavenIsland_Map.png`.

The script is safe to rerun. Actors labeled `HI_*` are cleared and rebuilt. `L_Haven` is never opened.

## What the generator builds

1. Heightmap `HM_HavenIsland.png` and `.r16` (505×505, 16-bit) from an island falloff plus noise. Sea level is 0. Mid grey 32768 is landscape Z 0.
2. `/Game/Maps/L_Haven_Island` with a Landscape. UE 5.9 `LandscapeEditorSubsystem.create_landscape` and `import_heightmap_from_file` are tried first, then `set_heightmap_data`, then `LandscapeProxy.landscape_import_heightmap_from_render_target`. If none of those stick, height-sampled greybox tiles keep the island walkable.
3. Water Body Ocean when the Water plugin is on. Otherwise a large sea plane.
4. Ring road and district connectors as spline meshes when the editor allows it, otherwise segmented road slabs.
5. District blockout from engine shapes, plus project meshes when they exist (`SM_Casino*`, `SM_DisplayCase`).
6. TextRender labels for each district.
7. Player Start inside the indoor hangar, west of the Loan Skiff pad.
8. Dusk lighting: Sky Atmosphere, Directional Light, Sky Light, Exponential Height Fog. Shadows stay on but cheaper: shorter dynamic shadow distance, no contact shadows, no shadow-casting fill lights, no volumetric clouds.
9. PCG volumes if the PCG plugin is enabled, plus instanced-style rock and tree scatter from basic shapes.
10. Orthographic SceneCapture2D satellite map for the in-game planet map.

`WorldLayoutActor` is placed with `bAuthoredMap` so runtime greybox does not rebuild the old inland Haven. `HavenGameMode` is set on the new map when the class is loaded.

## Coordinates and layout

Units are Unreal centimeters. North is **+Y**. East is **+X**. Sea level is **Z = 0**. Island diameter is about **680 m** (radius 34000 cm, with a warped coast). Landscape coverage is **1008 m** at scale `200, 200, 100`.

The Loan Skiff pad stays at `(2400, -2200)` so the current GameMode ship spawn still lands in the indoor hangar. Plaza Market sits west of that hangar so the ring road does not swallow the pad.

| Site | Location (cm) | Notes |
| --- | --- | --- |
| Island center / landscape origin | `(0, 0)` | Ocean around the plot |
| Plaza Market | `(-9000, -2200)` | Circular deck, radius 4200. Cosmetic-only stalls |
| Ring road | radius 6200 around plaza | Width 900. Every district meets this loop |
| Neon Wake | `(-16800, 5600)` | North-west. Tall round neon towers plus a walk-in hall and four scrip tables |
| Cosmetics | `(-18800, -1800)` | West. Round multi-level boutiques. Real-money store only |
| Quest Board | `(-8800, -12400)` | South. Large holographic board. Mira Quill and Orrin Bell stands |
| Indoor hangars | `(2400, -2200)` | East. Enclosed buildings, big doors, interior pads |
| Loan Skiff pad | `(2400, -2200)` | Inside the indoor hangar |
| Player Start | `(900, -2200)` | Indoor hangar, facing the Skiff pad |
| Indoor pad N | `(2200, -800)` | Interior landing pad |
| Indoor pad S | `(2200, -3600)` | Interior landing pad |
| Outdoor hangars | `(16800, -15600)` | South-east waterfront. Open-air pads and bays |
| Outdoor pad A | `(15000, -14200)` | Open-air |
| Outdoor pad B | `(18400, -14700)` | Open-air |
| Outdoor pad C | `(16400, -17200)` | Open-air |
| Outdoor pad D | `(19000, -17000)` | Open-air |

```
                         WATER
              ~~~~~~~~~~~~~~~~~~~~~~~~~~~
           ~~~     NEON WAKE (NW)      ~~~
         ~~     tall neon towers         ~~
        ~~                               ~~
       ~~  COSMETICS     RING ROAD        ~~
       ~~  (west)      PLAZA MARKET       ~~  INDOOR HANGARS (east)
       ~~                 |               ~~  enclosed, Loan Skiff
        ~~          QUEST BOARD           ~~
         ~~           (south)             ~~
           ~~              OUTDOOR HANGARS ~~
              ~~~     SE waterfront     ~~~
                         WATER
```

Paths and greenery link the plaza ring, indoor hangars, outdoor hangars, and the shore. Players choose whether to land on an outdoor pad or fly into an indoor hangar. There is no Dock Row, no pier, and no boat.

Walk from plaza to the indoor hangar is about 114 m, under two minutes.

## Landscape import fallback

If the log says the Landscape import did not stick:

1. Open `/Game/Maps/L_Haven_Island`.
2. Landscape Mode → Import from File.
3. Pick `Content/Planets/HavenIsland/HM_HavenIsland.r16` or the `.png`.
4. Resolution **505 × 505**, 16-bit.
5. Scale **200, 200, 100**. Location Z **0**.
6. Delete `TerrainFallback_HavenIsland_*` tiles after the landscape has collision.

If the coast is mirrored north-south, reimport with Flip Y, or set `flip_y=True` on `import_heightmap_from_file`.

## Satellite map

The generator places `HI_MapCapture` (SceneCapture2D, orthographic, looking down, north up) and writes:

- `Content/Planets/HavenIsland/T_HavenIsland_Map.png`
- `/Game/Planets/HavenIsland/T_HavenIsland_Map` when import succeeds

Ortho width is 92000 cm so the island and a ring of ocean fit the square capture. Recapture by rerunning the script after lighting or blockout tweaks.

## What to tune

All of these live at the top of `Content/Python/build_haven_island.py`.

| Tunable | Default | Effect |
| --- | --- | --- |
| `ISLAND_RADIUS_CM` | 34000 | Island size. Keep the diameter between 600 m and 800 m |
| `LANDSCAPE_SCALE_XY` | 200 | Terrain coverage. 505 verts × 200 cm ≈ 1008 m |
| `LANDSCAPE_SCALE_Z` | 100 | Height range. Raise for taller cliffs |
| `CLIFF_HEIGHT_CM` | 980 | Low cliff strength on the north-west and south-west rims |
| `PLAZA` / `RING_RADIUS` | `(-9000, -2200)` / 6200 | Hub size and walk loop |
| `INDOOR_HANGAR` | `(2400, -2200)` | Keep this on the GameMode Loan Skiff spawn until gameplay moves that spawn |
| `OUTDOOR_HANGARS` | `(16800, -15600)` | South-east waterfront apron |
| `INDOOR_HEIGHT` / `DOOR_WIDTH` / `DOOR_HEIGHT` | 1600 / 1800 / 1200 | Enclosed hangar volume and fly-in doors |
| Sun pitch / yaw | -12 / 215 | Dusk angle |
| `dynamic_shadow_distance_*` | 12000 | Cheaper shadows. Lower to lighten cost |
| `CAPTURE_ORTHO_WIDTH` | 92000 | Satellite framing |

After a tune, rerun the generator. Do not hand-edit `L_Haven` for this island.

## Known follow-ups (other teams, later PRs)

These stay in gameplay / loot / UI code, which this World pass does not edit:

- `ASkyburnProtocolGameMode::SpawnHavenServices` still places Mira, Orrin, and the cosmetics vendor at the old inland Haven coordinates.
- `SpawnStarterShipFor` still spawns the Loan Skiff at `(2400, -2200, 80)`. That pad is inside the new indoor hangar on purpose.
- `UPlanetMapWidget` still uses the old Haven marker fallbacks until it reads the new `Haven_*` world markers or `T_HavenIsland_Map`.
- Game Default Map stays `/Game/Maps/L_Haven` until Austin switches Play to `L_Haven_Island`.

## Play check on L_Haven_Island

1. Open `/Game/Maps/L_Haven_Island`.
2. Confirm ocean around a small island, plaza and ring road, Neon Wake north-west, Cosmetics west, Quest Board south.
3. Walk east into the indoor hangar. Player Start is beside the Loan Skiff pad. Big doors face the plaza and the east shore.
4. Walk the shore path to the south-east outdoor hangars. Pads and open bays sit on the waterfront. No piers, no boats.
5. Confirm dusk sun, readable labels, and no combat volumes.
6. Confirm `Content/Planets/HavenIsland/T_HavenIsland_Map.png` shows the island from above.
