# Driftwake data tables

These CSV files hold the version-3-stable item prices, ship prices, and loot rarity weights.

C++ loads `/Game/Data/DT_Items` and `/Game/Data/DT_Ships` when those DataTables exist. Until then, `UDriftwakeDataCatalog` uses the same numbers as built-in defaults. Timers and movement constants live in `DriftwakeConstants`.

Ship speeds in the CSV are Unreal centimeters per second. The web prototype stores the same speeds in meters per second.

To import in Unreal Engine 5.5:

1. Create a Data Table with row struct `DriftwakeItemRow` named `DT_Items`.
2. Right-click the table and choose Import, then pick `DT_Items.csv`.
3. Repeat for `DT_Ships` with row struct `DriftwakeShipRow`.
4. Repeat for `DT_Rarity` with row struct `DriftwakeRarityRow`.
