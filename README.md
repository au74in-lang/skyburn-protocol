# Skyburn Protocol

Original third-person space extraction shooter.

The game was formerly codenamed Driftwake.

**Engine: Unreal Engine 5.9**

Austin is the owner. This repo is the compiling C++ foundation plus editor scripts. Greybox Play works before art exists.

## What you get on first Play

- Third-person human capsule, FOV 103, head bob Low
- Haven safe zone, Homestead plots, Ashwake raid greybox
- Loan Skiff rental ship, atmosphere exit hold, star map
- Health locked at 100, shield bars, loot, vaults, respawn
- F3 overlay with FPS, frame time, and the 16.67 ms budget

## Start here

1. Read `Docs/FIRST_PLAY.md` for the clone-to-Play checklist.
2. Read `SETUP.md` if you have never built an Unreal C++ project.
3. Read `CONTRIBUTING-AGENTS.md` before any later team work.
4. Read `Docs/DesignBlueprint.md` for the version-3-stable rules, prices, timers, and tiers.
5. Drop hand-drawn planet layouts in `Docs/MapLayouts/`.

## Planets

- **Haven** — spawn and only safe zone. Casino district, cosmetics, quests.
- **Homestead** — claim a plot, grow a home, can be raided.
- **Ashwake** — raid planet. Target is a large World Partition landscape with height, a river, PCG foliage, industrial docks, and dense alleys.

## Repo layout

Team folders are listed in `CONTRIBUTING-AGENTS.md`. The build teams are Skyburns World, Skyburns Gameplay, Skyburns Vehicles, Skyburns Art, Skyburns Models, Skyburns Loot and Economy, and Skyburns Respawn and Raids. Shared rules live in `Source/SkyburnProtocol/Core/`.
