# Skyburns Loot and Economy

Owned folders: `Source/SkyburnProtocol/Loot/`, `Content/Loot/`, `Content/Data/`.

This pass keeps every price, weight, and payout in data that matches `Docs/DesignBlueprint.md`. Shared Core headers were not changed.

## What Play does now

- Fresh characters still start at 0 scrip.
- Raid containers, lockers, display cases, vault crates, Skyburn drops, and death bags all look the same grey until opened.
- Opening a container reveals loot only to the server transfer. Other players never receive backpack contents, rarity, or tiers.
- Other players can still see the held weapon id and worn armor / backpack ids.
- Hotbar slots 1–6 are backpack slots 1–6. Tab inventory does not pause the world; that flow stays on the Skyburns Gameplay player controller.
- Homestead has a stash, loot vendor, ship shop, home upgrade, research terminal, and three raidable businesses.
- Haven has cosmetic counters using the blueprint prices, plus a gear shop that sells vests, armor plates, and rigs.
- Armor plates stack to 5. A vest found, bought, or crafted arrives fully plated.
- Each spawned ship gets a cargo hatch that stows or withdraws the backpack.

## Data tables

CSV files live in `Content/Data/`. Import steps are in `Content/Data/README.md`.

Until `.uasset` tables exist, C++ reads the CSVs, then uses matching built-in defaults.

| Rule | Value |
| --- | --- |
| Raid rarity | Common, Uncommon, Rare, Epic, Legendary, Secret |
| Normal weights | 540 / 260 / 120 / 60 / 18 / 2 |
| Rich / vault weights | 458.5 / 280 / 150 / 80 / 28 / 3.5 |
| Progression tiers | Common, Uncommon, Epic, Legendary |
| Ship shop | Needlewake 180, Keelrunner 240, Holdfast 340 |
| Home tiers | 90, 170, 280, 420 |
| Starting scrip | 0 |

## Manual editor steps Austin still needs

These cannot be finished from C++ alone.

1. Import the DataTables listed in `Content/Data/README.md` if you want the numbers visible in the editor. Play does not require the import.
2. Optional: replace greybox cubes on loot containers, stash, vendor, casino, and businesses with Skyburns Models meshes. Keep the actor classes.
3. Optional Skyburns Gameplay UI follow-up: inventory widget can call `ServerMoveToHotbar`, `ServerEquipFromGrid`, `ServerUnequip`, and `ServerTransferTo` on `UInventoryComponent`. Opening Tab already does not pause.
4. Optional Skyburns Vehicles follow-up: set the ship cargo component owner to the pilot when boarding so cargo replication can follow the owning client. The hatch transfer itself is server-authoritative today.
5. Optional Skyburns Respawn and Raids follow-up: `ADeathLootBag` and vault terminals already spawn `ALootContainer`. Death bags keep the dumped player items. Vault terminals still place their own crate; Ashwake also gets a rich vault container from the loot subsystem.

## Anti-cheat basics

- Item adds, removes, sales, casino payouts, plot claims, research, ship buys, and stash deposits run only on the server.
- Container contents are not replicated.
- Backpack, hotbar, equipment rarity, research ranks, and owned cosmetics replicate to the owning client only.
- Transfer RPCs reject bad indices, oversized quantities, and distant targets.
- Unknown item ids are refused.
- Plot claims reject pawns farther than 480 cm.

## Cross-team contracts left untouched

- Inventory still lives on `ASkyburnProtocolPlayerState` and is read through `GetInventory()`.
- Interact still goes through `ISkyburnProtocolInteractable`.
- Item, ship, and rarity row structs live in `Source/SkyburnProtocol/Core/SkyburnProtocolTypes.h`.
