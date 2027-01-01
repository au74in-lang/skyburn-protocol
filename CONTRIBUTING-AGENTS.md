# Contributing agents

Driftwake is split so seven teams can work in parallel. Stay inside your folders. Talk to other teams through the contracts below. Keep the project compiling.

## The seven teams

| Team | Owns |
| --- | --- |
| **World** | Terrain, maps, World Partition, lighting volumes, greybox, destructible world props, planet layout |
| **Gameplay** | On-foot character, combat, input, camera, animation hooks, game feel, base framework, HUD |
| **Vehicles** | Ships, ship data, ship input handling on the pawn, cargo hold on the ship |
| **Art** | Materials, lookdev, post process, VFX assets and the VFX spawn library, visual reference |
| **Models** | Blender source, mesh export, LOD naming, pivots, collision, imported static and skeletal meshes |
| **Loot/Economy** | Items, rarity, inventory, loot containers, Haven casino, Homestead plots and currency sinks |
| **Respawn/Raids/Extraction** | Ashwake raid loop, raiders, vaults, searchlights, death bags, respawn, star map, atmosphere extract |

## Owned folders

### World
- `Source/Driftwake/World/`
- `Source/Driftwake/Planets/`
- `Content/Maps/`
- `Content/Planets/`
- `Content/World/`
- `Docs/MapLayouts/`
- `Docs/Planets/`
- `Content/Python/driftwake_world.py`

### Gameplay
- `Source/Driftwake/Characters/`
- `Source/Driftwake/Combat/`
- `Source/Driftwake/Input/`
- `Source/Driftwake/UI/`
- `Source/Driftwake/Audio/`
- `Source/Driftwake/Framework/` except files listed under shared contracts
- `Content/Characters/`
- `Content/Input/`
- `Content/UI/`
- `Content/Audio/`
- `Content/Animation/`

### Vehicles
- `Source/Driftwake/Ships/`
- `Content/Ships/`

### Art
- `Source/Driftwake/VFX/`
- `Content/Art/`
- `Content/Materials/`
- `Content/VFX/`
- `Docs/VisualReference/`

### Models
- `Tools/Blender/`
- `Content/Models/`
- `SourceArt/`
- `Docs/BlenderToUnrealPBR.md`

### Loot/Economy
- `Source/Driftwake/Loot/`
- `Content/Loot/`
- `Content/Data/`

### Respawn/Raids/Extraction
- `Source/Driftwake/Raids/`
- `Content/Raids/`
- `Content/StarMap/`

## Shared contracts

These files are the handshake between teams. Change them only in a contract PR that names every team affected.

- `Source/Driftwake/Core/` — types, tags, catalog, interactable interface
- `Source/Driftwake/Driftwake.h`
- `Source/Driftwake/Driftwake.cpp`
- `Source/Driftwake/Driftwake.Build.cs`
- `Source/Driftwake.Target.cs`
- `Source/DriftwakeEditor.Target.cs`
- `Source/DriftwakeServer.Target.cs`
- `Driftwake.uproject`
- `Config/`
- `Content/Python/driftwake_bootstrap.py`
- `CONTRIBUTING-AGENTS.md`

### Data contracts

Keep these names and meanings stable.

- Health is always 100 and never increases. `DriftwakeConstants::MaxHealth`.
- Shield bars are 0–4. Other players never see enemy shield bars.
- Raid rarity has six tiers. Progression gear, bases, and ships have four tiers.
- Other players can see worn and held items. They cannot see rarity, backpack contents, or tiers.
- Crates, bags, and drops look neutral until opened.
- Male and female characters share height and hitboxes. Capsule radius 42, half-height 96.
- Planets: Haven (safe), Homestead (homes, can be raided), Ashwake (raid instance).
- Maps: `/Game/Maps/L_Haven`, `/Game/Maps/L_Homestead`, `/Game/Maps/L_Ashwake`.
- Interact through `IDriftwakeInteractable`.
- Inventory lives on `ADriftwakePlayerState`. Pawns read it through `GetInventory()`.
- Ships expose `TryEnter`, `RequestExit`, cargo, and engine startup. Loan Skiff has no weapons.
- Audio events play through `UDriftwakeAudioLibrary::PlayEvent`. Missing MetaSounds stay silent.
- VFX spawn through `UDriftwakeFXLibrary::SpawnFX`. Missing Niagara systems stay silent.
- Mesh import contract: centimeters, +X forward after Unreal import, pivot at the bottom center for props, `SM_Name_LOD0` / `LOD1` / `LOD2`, PBR maps `T_Name_BC`, `T_Name_N`, `T_Name_ORM`.

### Interfaces teams call, and do not rewrite

- Gameplay calls loot, ships, raids, and world props. It does not edit those folders.
- Vehicles call raids only through extract and atmosphere APIs already on the ship and star map.
- Loot/Economy places casino tables and homestead plots. World places the districts those actors sit in.
- Respawn/Raids/Extraction spawns raid population on Ashwake. World owns the landscape those actors stand on.
- Art and Models deliver assets into Content folders. Gameplay and World consume them by path.
- World Partition streaming, PCG foliage, and Water rivers belong to World. Do not add a second streaming system.

## Merge rules

1. Open a small PR. One team, one concern, one reviewable change.
2. Do not edit another team's folders unless the PR is a named contract change.
3. The build must stay compiling. If you touch a shared header, update every caller in the same PR or do not change the header.
4. Do not rename public functions, asset paths, map names, or data row fields without a contract PR.
5. Do not commit `Binaries/`, `Intermediate/`, `Saved/`, or `DerivedDataCache/`.
6. Unreal `.uasset` and `.umap` files go through Git LFS.
7. Branch names for this foundation use `cursor/<descriptive-name>-8704`. Later team branches should still say which team owns the work.
8. If two teams need the same actor, the owning team adds a contract function. The other team calls it.

## What "done" means for a team PR

- Only owned folders changed, or the PR is labeled as a contract change.
- Existing Play flow still works: spawn, move, interact, enter ship, leave atmosphere, star map.
- No new hardcoded dependency on a missing `.uasset`. Load by path and no-op if the asset is absent.
- SETUP or ROADMAP notes added only when Austin must click something in the editor.
