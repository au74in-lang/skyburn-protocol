# Contributing agents

Skyburn Protocol is split so seven teams can work in parallel. Stay inside your folders. Talk to other teams through the contracts below. Keep the project compiling.

## The seven teams

| Team | Owns |
| --- | --- |
| **Skyburns World** | Terrain, maps, World Partition, lighting volumes, greybox, destructible world props, planet layout |
| **Skyburns Gameplay** | On-foot character, combat, input, camera, animation hooks, game feel, base framework, HUD |
| **Skyburns Vehicles** | Ships, ship data, ship input handling on the pawn, cargo hold on the ship |
| **Skyburns Art** | Materials, lookdev, post process, VFX assets and the VFX spawn library, visual reference |
| **Skyburns Models** | Blender source, mesh export, LOD naming, pivots, collision, imported static and skeletal meshes |
| **Skyburns Loot and Economy** | Items, rarity, inventory, loot containers, Haven casino, Homestead plots and currency sinks |
| **Skyburns Respawn and Raids** | Ashwake raid loop, Skyburns, vaults, searchlights, death bags, respawn, star map, atmosphere extract |

## Owned folders

### Skyburns World
- `Source/SkyburnProtocol/World/`
- `Source/SkyburnProtocol/Planets/`
- `Content/Maps/`
- `Content/Planets/`
- `Content/World/`
- `Docs/MapLayouts/`
- `Docs/Planets/`
- `Content/Python/skyburnprotocol_world.py`

### Skyburns Gameplay
- `Source/SkyburnProtocol/Characters/`
- `Source/SkyburnProtocol/Combat/`
- `Source/SkyburnProtocol/Input/`
- `Source/SkyburnProtocol/UI/`
- `Source/SkyburnProtocol/Audio/`
- `Source/SkyburnProtocol/Framework/` except files listed under shared contracts
- `Content/Characters/`
- `Content/Input/`
- `Content/UI/`
- `Content/Audio/`
- `Content/Animation/`

### Skyburns Vehicles
- `Source/SkyburnProtocol/Ships/`
- `Content/Ships/`

### Skyburns Art
- `Source/SkyburnProtocol/VFX/`
- `Content/Art/`
- `Content/Materials/`
- `Content/VFX/`
- `Docs/VisualReference/`

### Skyburns Models
- `Tools/Blender/`
- `Content/Models/`
- `SourceArt/`
- `Docs/BlenderToUnrealPBR.md`

### Skyburns Loot and Economy
- `Source/SkyburnProtocol/Loot/`
- `Content/Loot/`
- `Content/Data/`

### Skyburns Respawn and Raids
- `Source/SkyburnProtocol/Raids/`
- `Content/Raids/`
- `Content/StarMap/`

## Shared contracts

These files are the handshake between teams. Change them only in a contract PR that names every team affected.

- `Source/SkyburnProtocol/Core/` — types, tags, catalog, interactable interface
- `Source/SkyburnProtocol/SkyburnProtocol.h`
- `Source/SkyburnProtocol/SkyburnProtocol.cpp`
- `Source/SkyburnProtocol/SkyburnProtocol.Build.cs`
- `Source/SkyburnProtocol.Target.cs`
- `Source/SkyburnProtocolEditor.Target.cs`
- `Source/SkyburnProtocolServer.Target.cs`
- `SkyburnProtocol.uproject`
- `Config/`
- `Content/Python/skyburnprotocol_bootstrap.py`
- `CONTRIBUTING-AGENTS.md`

### Data contracts

Keep these names and meanings stable.

- Health is always 100 and never increases. `SkyburnProtocolConstants::MaxHealth`.
- Shield bars are 0–4 and match the worn vest. Plates do not regenerate. Other players never see enemy shield bars.
- Raid rarity has six tiers. Progression gear, bases, and ships have four tiers.
- Other players can see worn and held items. They cannot see rarity, backpack contents, or tiers.
- Crates, bags, and drops look neutral until opened.
- Male and female characters share height and hitboxes. Capsule radius 42, half-height 96.
- Planets: Haven (safe), Homestead (homes, can be raided), Ashwake (raid instance).
- Maps: `/Game/Maps/L_Haven`, `/Game/Maps/L_Homestead`, `/Game/Maps/L_Ashwake`.
- Interact through `ISkyburnProtocolInteractable`.
- Inventory lives on `ASkyburnProtocolPlayerState`. Pawns read it through `GetInventory()`.
- Ships expose `TryEnter`, `RequestExit`, cargo, and engine startup. Loan Skiff has no weapons.
- Audio events play through `USkyburnProtocolAudioLibrary::PlayEvent`. Missing MetaSounds stay silent.
- VFX spawn through `USkyburnProtocolFXLibrary::SpawnFX`. Missing Niagara systems stay silent.
- Mesh import contract: centimeters, +X forward after Unreal import, pivot at the bottom center for props, `SM_Name_LOD0` / `LOD1` / `LOD2`, PBR maps `T_Name_BC`, `T_Name_N`, `T_Name_ORM`.

### Interfaces teams call, and do not rewrite

- Skyburns Gameplay calls loot, ships, raids, and world props. It does not edit those folders.
- Skyburns Vehicles call raids only through extract and atmosphere APIs already on the ship and star map.
- Skyburns Loot and Economy places casino tables and homestead plots. Skyburns World places the districts those actors sit in.
- Skyburns Respawn and Raids spawns raid population on Ashwake. Skyburns World owns the landscape those actors stand on.
- Skyburns Art and Skyburns Models deliver assets into Content folders. Skyburns Gameplay and Skyburns World consume them by path.
- World Partition streaming, PCG foliage, and Water rivers belong to Skyburns World. Do not add a second streaming system.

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
