# Ashwake

Raid planet. Each trip is a new instance. Leaving alive in a ship counts as extracting.

## Target world

Ashwake is a large World Partition landscape, not a flat greybox pad.

- Height variation: ridges, basins, and a raised industrial shelf. Walkable slopes stay under the character walkable floor angle. Cover sits on the shelves.
- River: one readable watercourse from the high ground through the raid bowl to the docks. Use the Water plugin. Keep banks vaultable in a few places and blocking elsewhere.
- Foliage: PCG graphs for scrub, wreck-side weeds, and sparse trees. Do not hand-place every plant.
- Industrial docks: ship-scale pads, cranes, crates, glass, and breakable cover. This is the main extract approach.
- Dense alleys: multi-level cover, searchlight lanes, vault terminals, and short sightlines.

## Streaming and budget

- Create `L_Ashwake` as a World Partition map.
- Keep Player Start, lighting, and the raid game mode always loaded.
- Landscape, foliage, and far docks stream.
- Frame budget is 16.67 ms. Check it with F3, `stat unit`, `stat gpu`, and Unreal Insights.

## Greybox stand-in

Until the landscape exists, Play mode spawns a floor, a flat river slab, dock blocks, alley walls, cover, raiders, loot, a vault, and a searchlight.

## Layout drops

Put drawings in `Docs/MapLayouts/Ashwake/`.
