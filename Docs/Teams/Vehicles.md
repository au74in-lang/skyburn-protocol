# Skyburns Vehicles

Owns ships, ship flight, ship cargo, and the ship-side atmosphere / star-map transition.

## What Play does now

1. Walk to the spawned ship and press **E**. The ship implements `ISkyburnProtocolInteractable` and still exposes `TryEnter`.
2. Engines start cold. Hold **W** or **F** to spool. Startup time comes from the ship row, then gets faster with ship tier and engine research. A restart within 10 s is shorter.
3. **G** lowers or raises landing gear. Gear meshes animate in C++.
4. Fly with mouse aim, **WASD**, **Space** / **Ctrl**, **Shift** boost, left-click fire, right-click precision.
5. Land on any surface that is flat enough: gear down, low altitude, low speed, slope at most 34 degrees.
6. Takeoff lifts the hull clear of the ground and uses a short grace window so the ship does not stick.
7. Hold **E** to leave. Parked exit is short. Bail works at any speed or height. The hold bar has no percentage.
8. **Tab** opens the ship tablet and shows a cursor. **H** while landed opens the same tablet on the cargo / stash page. **F** while landed stows backpack items into cargo.
9. Leave the atmosphere in any direction. The Leaving atmosphere bar lasts 2.8 s and pauses while chased.
10. On Ashwake, a completed atmosphere exit calls `AAshwakeGameMode::NotifyPlayerExtracted`.
11. The 3D star map then opens: rotating planets, hover names only, click to zoom, availability text, Land to travel through `UStarMapSubsystem`.

## Ships

| Ship | Role | Price | Notes |
| --- | --- | --- | --- |
| Loan Skiff | Rental | 0 | Average stats, no weapons, research ignored |
| Needlewake | Fast fighter | 180 | Uncommon |
| Keelrunner | All-rounder | 240 | Epic |
| Holdfast | Armed hauler | 340 | Legendary, largest cargo |

Four progression tiers: Common, Uncommon, Epic, Legendary.

Skyburns Loot and Economy can call `ApplyResearchRanks` when research exists on the player. Until then ranks stay 0.

## Contracts used, not rewritten

- `USkyburnProtocolDataCatalog::FindShip` and `DT_Ships`
- `USkyburnProtocolAudioLibrary::PlayEvent`
- `USkyburnProtocolFXLibrary::SpawnFX`
- `ASkyburnProtocolPlayerController::ServerRequestAtmosphereExit`
- `ASkyburnProtocolPlayerController::ServerTravelToPlanet`
- `UStarMapSubsystem::TravelToPlanet`
- `AAshwakeGameMode::NotifyPlayerExtracted`
- Inventory stays on `ASkyburnProtocolPlayerState`. The ship reads the pilot inventory only to stow cargo.

Skyburns Respawn and Raids still owns `Source/SkyburnProtocol/Raids/` and `Content/StarMap/`. The existing 2D star map widget still opens through the atmosphere contract. Skyburns Vehicles adds the 3D rotating-planet view from `ASkyburnProtocolStarMapActor`.

Skyburns Gameplay owns input assets. Missing ship keys are bound on the pawn so flight still works before `IMC_Ship` is updated.

## Editor steps Austin still needs

1. Import ship meshes to the paths in `Content/Ships/README.md` if Skyburns Models has delivered them.
2. Create Niagara `NS_EngineExhaust` if Skyburns Art has not.
3. Create MetaSounds `MS_ShipEngine_T0_V1` through `T3_V3`.
4. Optional: add **Ctrl**, **C**, **G**, **Tab**, **H**, and right mouse to `/Game/Input/IMC_Ship`. C++ already binds those keys on the ship pawn.
5. After maps exist, confirm the starter ship still spawns beside Player Start.

## Manual Play checks

- Loan Skiff cannot fire.
- Needlewake, Keelrunner, and Holdfast fire on Homestead and Ashwake, never on Haven.
- Shields absorb first, then hull.
- Takeoff from the greybox floor, a cover block, and a slope under 34 degrees.
- Bail from altitude and from speed.
- Atmosphere exit by climbing or by flying sideways past the zone edge.
- Star map click zooms; empty click or Esc returns to the system view. No district hex map appears from space.
