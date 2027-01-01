# Roadmap

Correctness first. Editor-only work is listed with steps Austin can follow.

## Milestone 1 — Core feel

Already in C++:

- Coyote time and jump buffering
- Fire anticipation
- Hit stop, camera shake, gamepad rumble
- Vault traces plus Motion Warping target `VaultTarget`
- AnimInstance values for idle, walk, run, crouch, jump, fall, vault, ADS, hit react

Austin still does this in the editor:

1. Add the Third Person mannequin.
2. Create `ABP_SkyburnProtocol` with parent `USkyburnProtocolAnimInstance`.
3. Add a state machine: Idle, Walk, Run, Crouch, Jump, Fall, Vault, ADS.
4. Add a locomotion blend space driven by `Speed` and `Direction`.
5. Add FBIK and foot IK using `FootIKAlpha`. Enable Control Rig from `bUseControlRig`.
6. Create a vault montage. Add a Motion Warping notify state. Set Warp Target Name to `VaultTarget`.
7. Add hit-react montages driven by `bHitReact`.

## Milestone 2 — Raid loop

- Ashwake greybox raid, Skyburns that go down before they are out, loot, vault hack, extract by ship
- Next: replace greybox with the World Partition landscape in `Docs/Planets/Ashwake.md`

## Milestone 3 — Star map

- Atmosphere hold, star map, click a planet, land
- Next: rotating planet art and availability states

## Milestone 4 — Haven

- Safe zone, casino tables, casino district blockout
- Next: staffed casino floor, cosmetics, quests

## Milestone 5 — Homestead

- Plot claim confirm menu
- Next: T1–T4 homes, research, business income, raids on homes

## Milestone 6 — Multiplayer

- Replication, listen or dedicated server target
- Next: session flow and dedicated server test

## Milestone 7 — Art pass

- Lumen hardware RT, Virtual Shadow Maps, Nanite, per-planet grade
- Next: weathered retro-futurist meshes from `Tools/Blender/export_to_unreal.py`

## Milestone 8 — Steam

- Steam Direct fee is $100
- Next: store page, depots, and a packaged Win64 build

## Editor steps that code cannot finish

### Rendering extras
1. Confirm Project Settings → Rendering: Lumen GI, hardware ray tracing, Virtual Shadow Maps.
2. SSR stays on as a fallback (`r.SSR.Quality=3`).
3. Chromatic aberration is a subtle post-process fringe. Raise `Scene Fringe Intensity` only if the shot needs it.

### Niagara
1. Finish GPU systems at `/Game/VFX/NS_Muzzle`, `NS_Dust`, `NS_Sparks`, `NS_Smoke`, `NS_EngineExhaust`. `/Game/FX` remains a fallback.
2. Use soft particles and a short lifetime.
3. C++ already spawns those paths when the assets exist.

### Audio
1. Create MetaSounds at `/Game/Audio/MS_<Event>_T<tier>_V1` through `V3`.
2. Keep `/Game/Audio/ATT_World` spatial, attenuated, and occluded.
3. Place Audio Volumes in interiors and hangars. Assign convolution reverb on those volumes.

### Destruction
1. Select a crate, glass pane, or cover mesh.
2. Fracture Mode → create a Geometry Collection.
3. Assign it on `ADestructibleProp.FractureAsset`.
4. Until then, C++ hides the mesh and spawns debris.

### World
1. Convert Homestead and Ashwake to World Partition if a map was created without it.
2. Sculpt Ashwake height, add a Water river, add PCG foliage, block docks and alleys.
3. Profile with F3, `stat unit`, `stat gpu`, `stat scenerendering`, Unreal Insights, and the GPU profiler. Stay near 16.67 ms.
