# Map layouts

Drop hand-drawn planet layouts in this folder. World team uses them as the blueprint for terrain, districts, rivers, and landmarks.

## Where to put files

- `Docs/MapLayouts/Haven/` — spawn planet, casino district, cosmetics, quests
- `Docs/MapLayouts/Homestead/` — claimable plots, homes, research, business
- `Docs/MapLayouts/Ashwake/` — raid planet, docks, alleys, river, extracts

Use PNG, JPG, or PDF. Name files so the district is obvious, for example `Ashwake_docks_and_river.png`.

## How a layout is read

1. North is up unless the drawing marks otherwise.
2. Label districts, extracts, vaults, and no-combat zones.
3. Mark height with simple notes: ridge, basin, dock waterline.
4. If a drawing and `Docs/Planets/*.md` disagree, the newest drawing wins after World updates the planet note.

Until drawings arrive, the planet notes in `Docs/Planets/` are the working blueprint. Greybox Play mode only shows stand-in blocks.
