# Ashwake

Raid planet. Each trip is a new instance. Leaving alive in a ship counts as extracting.

## Target world

Ashwake is a large World Partition landscape, not a flat greybox pad.

- Height variation: north ridge, raid bowl, west and east cover shelves, raised industrial dock shelf. Walkable slopes stay under the character walkable floor angle.
- River: one watercourse from the high ground through the bowl to the docks. Water plugin. A few banks stay vaultable.
- Foliage: PCG volumes `PCG_Ashwake_Scrub`, `PCG_Ashwake_Rocks`, `PCG_Ashwake_DockWeeds`.
- Industrial docks: ship-scale pads, cranes, crates, glass, breakable cover. Main extract approach. Open sky over the pads.
- Dense alleys: multi-level cover, searchlight lanes, vault terminals, short sightlines.
- Town district sits east of the river in the bowl.

Heightmap: `Content/Planets/Ashwake/HM_Ashwake.r16` (505×505). Landscape scale `400, 400, 180`.

## Layout (Unreal cm, origin at the bowl)

North is +Y. Player Start `(0, 4200, 160)` sits near the starter caches.

| Site | Location |
| --- | --- |
| Player Start | `(0, 4200, 160)` |
| Town vault | `(1400, 0, 70)` |
| Dock vault | `(-400, -8400, 100)` |
| Ridge vault | `(200, 8600, 520)` |
| Docks extract | `(0, -8200, 90)` |
| West extract pad | `(-2800, -8000, 90)` |
| East extract pad | `(2800, -8000, 90)` |
| West cover shelf | `(-6200, 800, 280)` |
| East cover shelf | `(6400, 600, 240)` |

River spline: `(0, 8600)` → `(200, 5200)` → `(400, 1800)` → `(-200, -1800)` → `(200, -5200)` → `(0, -8200)`.

Searchlight routes: `Ashwake_Searchlight_Alleys`, `Ashwake_Searchlight_Docks`, `Ashwake_Searchlight_River`.

Atmosphere shell: radius 86000 cm, ceiling 50800 cm, leave margin 23400 cm. Exit in any direction past the margin.

## Streaming and budget

- Create `L_Ashwake` as a World Partition map.
- Keep Player Start, lighting, atmosphere volume, and the raid game mode always loaded.
- Landscape, foliage, and far docks stream.
- Frame budget is 16.67 ms. Check it with F3, `stat unit`, `stat gpu`, and Unreal Insights.

## Greybox stand-in

Until the landscape exists, Play mode builds height patches, a river slab, docks, alleys, cover, vault markers, and searchlight routes. Raids still spawn Skyburns, loot, a vault, and a searchlight.

## Layout drops

Put drawings in `Docs/MapLayouts/Ashwake/`. Working ASCII layout: `Docs/MapLayouts/Ashwake/LAYOUT.md`.
