# Haven island world build

Skyburns World. Greybox generator for the approved Haven island hub.

This pass creates a **new** map, `/Game/Maps/L_Haven_Island`. Existing `/Game/Maps/L_Haven` stays untouched. Gameplay, movement, and camera code are not changed.

Approved design notes live on `cursor/haven-safe-zone-design-796a` in `docs/design/haven/HAVEN_PLAN.md`. Austin's later layout call replaces Dock Row: Haven has ships, not boats. The south-east shore is **outdoor hangars**. The east district is **indoor hangars**. Hangar roofs carry extra landing pads.

Haven is multiplayer and holds **25 players** (session cap MaxPlayers=25), each possibly with a ship. The island provides **25 numbered landing spots** (5 indoor pads I-01..I-05 inside the 120 m circular hangar dome + 20 outdoor pads O-01..O-20 on the SE shore).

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

Heightmap and pad counts only, no Unreal:

```bat
python D:/Projects/Driftwake/Content/Python/build_haven_island.py --heightmap-only
python D:/Projects/Driftwake/Content/Python/build_haven_island.py --layout-only
```

Watch the Output Log for `[Haven Island]` lines. Enable **Python Editor Script Plugin**, **Editor Scripting Utilities**, **Water**, **Landmass**, and **PCG** if the editor asks.

`-AllowCommandletRendering` is required for the SceneCapture2D satellite export. If capture fails, the generator still writes a height-colored preview to `Content/Planets/HavenIsland/T_HavenIsland_Map.png`.

The script is safe to rerun. Actors labeled `HI_*` are cleared and rebuilt. `L_Haven` is never opened.

## What the generator builds

1. Heightmap `HM_HavenIsland.png` and `.r16` (505×505, 16-bit) from an island falloff plus noise. Sea level is 0. Mid grey 32768 is landscape Z 0.
2. `/Game/Maps/L_Haven_Island` with a Landscape. UE 5.9 `LandscapeEditorSubsystem.create_landscape` and `import_heightmap_from_file` are tried first, then `set_heightmap_data`, then `LandscapeProxy.landscape_import_heightmap_from_render_target`. If none of those stick, height-sampled greybox tiles keep the island walkable.
3. Water Body Ocean when the Water plugin is on. Otherwise a large sea plane.
4. Ring road, district connectors, and ship approach lanes as spline meshes when the editor allows it, otherwise segmented road slabs.
5. District blockout from engine shapes, plus project meshes when they exist (`SM_Casino*`, `SM_DisplayCase`).
6. TextRender labels for each district and every numbered pad.
7. Player Start inside hangar A, west of the Loan Skiff pad.
8. Dusk lighting: Sky Atmosphere, Directional Light, Sky Light, Exponential Height Fog. Shadows stay on but cheaper: shorter dynamic shadow distance, no contact shadows, no shadow-casting fill lights, no volumetric clouds.
9. PCG volumes if the PCG plugin is enabled, plus rock and tree scatter from basic shapes.
10. Orthographic SceneCapture2D satellite map for the in-game planet map.

`WorldLayoutActor` is placed with `bAuthoredMap` so runtime greybox does not rebuild the old inland Haven. `HavenGameMode` is set on the new map when the class is loaded.

## Island dimensions

Units are Unreal centimeters. North is **+Y**. East is **+X**. Sea level is **Z = 0**.

| Measure | Value |
| --- | --- |
| Island diameter | **800 m** (radius 40000 cm, warped coast) |
| Previous greybox diameter | 680 m. Sized for 25 ships (5 indoor circular dome pads + 20 outdoor SE shore pads) and 25-player walk space |
| Landscape coverage | **1008 m** at scale `200, 200, 100` |
| Plaza Market | radius 7200 cm (**144 m** across) |
| Ring road | radius 9800 cm, width 1400 cm |
| District paths | width 800 cm |
| Ship approach lanes | width 1800 cm |

## Landing capacity

Holdfast is the largest ship class: about **14 m long, 8 m wide**. Every pad is **20 m** across (`PAD_RADIUS_CM` 1000). Center spacing is **34 m**, so two Holdfast hulls cannot overlap. Pads are numbered.

| Group | Count | IDs | Where |
| --- | --- | --- | --- |
| Indoor fly-in bays | **20** | `I-01` … `I-20` | Four enclosed halls on the east, 5 bays each. Big doors. Ships fly in. |
| Outdoor open pads | **28** | `O-01` … `O-28` | South-east waterfront apron, 7×4 grid, open-air bays |
| Rooftop pads | **12** | `R-01` … `R-12` | Three pads on each hangar roof. Stairs and a lift per hall |
| **Total** | **25** | | 5 indoor (120 m dome, I-01..I-05) + 20 outdoor (SE shore, O-01..O-20) matching 25-player session cap |

Players choose indoor, outdoor, or rooftop. Approach lanes keep taxiing ships off the pad rows.

**Loan Skiff default spawn stays `(2400, -2200)`.** That pad is indoor bay **I-01** in hangar A, matching the current GameMode ship spawn.

## Coordinates and layout

The Loan Skiff pad stays at `(2400, -2200)` so the current GameMode ship spawn still lands in the indoor hangar. Plaza Market sits west of that hangar so the widened ring road does not swallow the pad.

| Site | Location (cm) | Notes |
| --- | --- | --- |
| Island center / landscape origin | `(0, 0)` | Ocean around the plot |
| Plaza Market | `(-16000, -2000)` | Circular deck, radius 7200. 18 cosmetic-only stalls |
| Ring road | radius 9800 around plaza | Width 1400. Every district meets this loop |
| Neon Wake | `(-25000, 10000)` | North-west. Tall round neon towers. Casino floor 42 m × 30 m |
| Casino tables | hall at Neon Wake | 3 roulette, 3 blackjack, 8 slots, 2 dice. Scrip only |
| Cosmetics | `(-28000, -2000)` | West. Six round multi-level boutiques and a wide fitting floor |
| Relay quest | `(-16000, -16000)` | South. Holo board plus 6 Relay terminals. Mira Quill and Orrin Bell stands |
| Indoor hangars | halls A–D | East. Enclosed, fly-in doors |
| Hangar A | `(2400, -2200)` | Contains Loan Skiff pad I-01 |
| Hangar B | `(14000, -2200)` | Indoor bays |
| Hangar C | `(2400, 16000)` | Indoor bays |
| Hangar D | `(14000, 16000)` | Indoor bays |
| Loan Skiff pad I-01 | `(2400, -2200)` | Inside hangar A |
| Player Start | `(1200, -2200)` | Hangar A, facing the Skiff pad |
| Outdoor hangars | `(18000, -20000)` | South-east waterfront. 28 open pads |
| Rooftop pads | on halls A–D | 12 pads. Stairs and lifts down to the hangar floor |

```
                         WATER
              ~~~~~~~~~~~~~~~~~~~~~~~~~~~
           ~~~     NEON WAKE (NW)      ~~~
         ~~     tall neon towers         ~~
        ~~                               ~~
       ~~  COSMETICS     RING ROAD        ~~
       ~~  (west)      PLAZA MARKET       ~~  INDOOR HANGARS A-D (east)
       ~~                 |               ~~  20 fly-in bays, Loan Skiff I-01
        ~~          RELAY QUEST           ~~  12 rooftop pads
         ~~           (south)             ~~
           ~~           OUTDOOR PADS      ~~
              ~~~     28 pads, SE shore ~~~
                         WATER
```

Paths and greenery link the plaza ring, indoor hangars, outdoor pads, and the shore. There is no Dock Row, no pier, and no boat.

Walk from plaza to hangar A is about 184 m.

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

Ortho width is 98000 cm so the 800 m island and a ring of ocean fit the square capture. Recapture by rerunning the script after lighting or blockout tweaks.

## What to tune

All of these live at the top of `Content/Python/build_haven_island.py`.

| Tunable | Default | Effect |
| --- | --- | --- |
| `ISLAND_RADIUS_CM` | 40000 | Island size. Current diameter 800 m |
| `PAD_RADIUS_CM` / `PAD_SPACING_CM` | 1000 / 3400 | Holdfast pad size and spacing |
| `INDOOR_BAY_COUNT` / `OUTDOOR_PAD_COUNT` / `ROOFTOP_PAD_COUNT` | 20 / 28 / 12 | Documented capacity. Layout functions own the actual lists |
| `LANDSCAPE_SCALE_XY` | 200 | Terrain coverage. 505 verts × 200 cm ≈ 1008 m |
| `LANDSCAPE_SCALE_Z` | 100 | Height range. Raise for taller cliffs |
| `PLAZA` / `PLAZA_RADIUS` / `RING_RADIUS` | `(-16000, -2000)` / 7200 / 9800 | Hub size and walk loop |
| `INDOOR_HANGAR` | `(2400, -2200)` | Loan Skiff I-01. Keep on the GameMode spawn until gameplay moves it |
| `OUTDOOR_HANGARS` | `(18000, -20000)` | South-east waterfront apron |
| `INDOOR_HEIGHT` / `DOOR_WIDTH` / `DOOR_HEIGHT` | 1800 / 2200 / 1400 | Enclosed hangar volume and fly-in doors |
| Sun pitch / yaw | -12 / 215 | Dusk angle |
| `dynamic_shadow_distance_*` | 12000 | Cheaper shadows. Lower to lighten cost |
| `CAPTURE_ORTHO_WIDTH` | 98000 | Satellite framing |

After a tune, rerun the generator. Do not hand-edit `L_Haven` for this island.

## Known follow-ups (other teams, later PRs)

These stay in gameplay / loot / UI code, which this World pass does not edit:

- `ASkyburnProtocolGameMode::SpawnHavenServices` still places Mira, Orrin, and the cosmetics vendor at the old inland Haven coordinates.
- `SpawnStarterShipFor` still spawns the Loan Skiff at `(2400, -2200, 80)`. That pad is indoor bay I-01.
- `UPlanetMapWidget` still uses the old Haven marker fallbacks until it reads the new `Haven_*` world markers or `T_HavenIsland_Map`.
- Game Default Map stays `/Game/Maps/L_Haven` until Austin switches Play to `L_Haven_Island`.
- Casino gameplay still talks to one actor per game type until loot code accepts the extra tables.

## Play check on L_Haven_Island

1. Open `/Game/Maps/L_Haven_Island`.
2. Confirm ocean around an 800 m island, wide plaza and ring road, Neon Wake north-west, Cosmetics west, Relay quest south.
3. Walk east into hangar A. Player Start is beside Loan Skiff pad I-01. Count indoor bays I-01 through I-20.
4. Take the stairs or lift to a rooftop pad R-01 through R-12.
5. Walk the shore path to the south-east outdoor pads O-01 through O-28. No piers, no boats.
6. Confirm dusk sun, readable labels, and no combat volumes.
7. Confirm `Content/Planets/HavenIsland/T_HavenIsland_Map.png` shows the island from above.
