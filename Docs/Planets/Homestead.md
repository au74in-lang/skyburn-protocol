# Homestead

Walk to an open plot, press E, confirm the scrip cost and gain, and take ownership instantly.

Plot prices from version-3-stable and `Content/Data/DT_HomesteadPlots.csv`:

| Plot | Id | Size | Price | Hex center (cm) |
| --- | --- | --- | --- | --- |
| Amber Meadow | `plot-local-1` | Medium | 90 | `(0, 0, 20)` |
| Glass Shore | `plot-shore` | Small | 75 | `(4200, 1800, 12)` |
| Wind Ridge | `plot-ridge` | Large | 125 | `(-4800, -2800, 420)` |
| Crosswind Flat | `plot-cross` | Medium | 110 | `(3600, -3200, 40)` |
| Quiet Cove | `plot-cove` | Small | 80 | `(-3800, 3600, 8)` |

Hex radii: Small 1100 cm, Medium 1600 cm, Large 2200 cm.

- T1 surface home, T2 bigger home and more land, T3 or T4 orbital station.
- Each plot has an `AOrbitalStationAnchor` above it (T3 at 26000 cm, Wind Ridge T4 at 32000 cm).
- Research tree and business income come later.
- Homes can be raided.

World team owns the landscape and plot pads. Loot/Economy owns claim rules and plot actors.

Heightmap: `Content/Planets/Homestead/HM_Homestead.r16` (505×505). Landscape scale `200, 200, 120`. Open green bowl, Wind Ridge rise, Glass Shore dip, Quiet Cove hollow.

Player Start `(0, -6200, 140)`. Atmosphere shell: radius 42000 cm, ceiling 24800 cm, leave margin 11400 cm.

Put drawings in `Docs/MapLayouts/Homestead/`. Working ASCII layout: `Docs/MapLayouts/Homestead/LAYOUT.md`.
