# Skyburn Protocol data tables

These CSV files hold the version-3-stable item prices, ship prices, loot rarity weights, and the rest of the loot/economy numbers from `Docs/DesignBlueprint.md`.

C++ loads `/Game/Data/DT_*` DataTables when those assets exist. Until then, `USkyburnProtocolDataCatalog` and `USkyburnProtocolEconomyCatalog` read the CSV files, then fall back to built-in defaults that match the same numbers. Timers and movement constants live in `SkyburnProtocolConstants`.

Ship speeds in the CSV are Unreal centimeters per second. The web prototype stores the same speeds in meters per second.

## Tables

| CSV | Row struct | Used for |
| --- | --- | --- |
| `DT_Items.csv` | `SkyburnProtocolItemRow` | Item names, sell prices, stacks, gun damage, armor shield bars |
| `DT_Ships.csv` | `SkyburnProtocolShipRow` | Ship prices 180 / 240 / 340 and cargo slots |
| `DT_Rarity.csv` | `SkyburnProtocolRarityRow` | Normal raid rarity weights |
| `DT_RarityRich.csv` | `SkyburnProtocolRichRarityRow` | Rich / vault rarity weights |
| `DT_LootTables.csv` | `SkyburnProtocolLootTableRow` | Per-container loot rolls |
| `DT_HomesteadPlots.csv` | `SkyburnProtocolPlotRow` | Plot prices |
| `DT_HomeTiers.csv` | `SkyburnProtocolHomeTierCostRow` | Home upgrade costs 90 / 170 / 280 / 420 |
| `DT_Research.csv` | `SkyburnProtocolResearchCostRow` | Research scrip and material costs |
| `DT_Business.csv` | `SkyburnProtocolBusinessRow` | Shipping, refinery, yard shop income |
| `DT_Defenses.csv` | `SkyburnProtocolDefenseCostRow` | Wall, lock, and turret costs |
| `DT_Refine.csv` | `SkyburnProtocolRefineRow` | Refinery recipes |
| `DT_Cosmetics.csv` | `SkyburnProtocolCosmeticRow` | Haven cosmetic prices |
| `DT_Casino.csv` | `SkyburnProtocolCasinoPayoutRow` | Casino bets and payouts |
| `DT_ProgressionTiers.csv` | `SkyburnProtocolTierRow` | Four progression tiers |
| `InventorySizes.json` | runtime JSON | Pockets, backpack bonus, stash, ship storage, and ship cargo sizes |

## Import in Unreal Engine 5.9

1. Create a Data Table with the row struct named in the table above.
2. Name the asset to match the CSV without the extension, for example `DT_Items`.
3. Right-click the table and choose Import, then pick the matching CSV.
4. Repeat for each table you want as an editor asset.

Play still works before import. The economy catalog reads these CSVs at runtime in editor and development builds.
