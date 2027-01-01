# Player inventory

Skyburn Protocol inventory is a single dark, semi-transparent window. It is built in C++ UMG, the same way as the existing HUD widgets. The world keeps running. The top-right minimap stays visible.

## Layout

The window sits near screen center and is shifted left so it does not cover the minimap.

```
                         [ compass ]
                                                    ( minimap )

        +------------------------------------------------------------------+
        |  LOOT / STASH          BAG                     EQUIPMENT         |
        |  (left, optional)      pockets + pack          helmet            |
        |                        cells                   vest              |
        |  [ ][ ][ ][ ]          [ ][ ][ ][ ][ ][ ]      [plate][plate]    |
        |  [ ][ ][ ][ ]          [ ][ ][ ][ ][ ][ ]      rig               |
        |  [ ][ ][ ][ ]          ...                     backpack          |
        |                                                primary           |
        |                                                secondary         |
        |                                                melee             |
        |                                                gadget            |
        |                                                1 2 3 4 5 6       |
        |                                                                  |
        |           [ Take All ]  [ Quick Transfer ]  [ Esc Close ]        |
        +------------------------------------------------------------------+
```

A vector mockup of the same layout is in `Docs/design/inventory-layout.svg`.

### Columns

| Column | When it shows | Contents |
| --- | --- | --- |
| Left | Only while looting a crate, locker, body, death bag, or stash. On Homestead, a homeowner opening Tab also sees the stash. | Neutral cells. No rarity tint. |
| Middle | Always | Pockets, then extra cells from the worn backpack. |
| Right | Always | Helmet, vest with plate slots, rig, backpack, primary, secondary, melee, gadget, and hotbar 1-6. |

Locked hotbar slots 3-6 stay visible. A faded gray `X` runs across the slot until a rig unlocks it.

### Hidden information

Crates, bags, and drops stay neutral until opened. Item cells, borders, and labels never show rarity or tier colors. Tooltips show the item name and combat or stack stats only.

## Sizes

Defaults live in `Content/Data/InventorySizes.json`. C++ falls back to the same numbers if the file is missing.

| Hold | Common | Uncommon | Epic | Legendary |
| --- | --- | --- | --- | --- |
| Pockets | 8 | 8 | 8 | 8 |
| Backpack adds | +12 | +18 | +24 | +30 |
| Ship storage | 10 | 18 | 28 | 40 |
| Ship cargo | 2 | 4 | 6 | 8 |
| Homestead stash | 100 | 150 | 250 | 400 |

Loan Skiff uses 14 storage and 2 cargo, from its design notes.

A player with no backpack has 8 pocket cells. Equipping `pack-1` through `pack-4` adds the matching bonus.

## Controls

| Input | Action |
| --- | --- |
| Tab or I | Open or close inventory |
| Esc | If inventory is open, close it and show only the pause menu |
| Mouse drag | Move a stack between columns, bag cells, equipment, plates, and hotbar |
| Right click | Quick transfer |
| Shift + left click | Quick transfer |
| Take All | Pull every stack from the left column into the bag |
| Quick Transfer | With a left column open, send bag stacks left. While looting, this takes remaining loot. |
| Esc Close | Close the inventory window |

While the inventory is open the cursor is visible and movement input is blocked. Menus do not stack: opening inventory closes pause, map, and service menus.

## Equipment and hotbar

- Vest uses the existing armor kits. Plate slots match the vest bars. A vest arrives fully plated.
- Rig uses `rig-1` through `rig-4` and unlocks hotbar slots 3-6.
- Backpack is a separate slot from the rig.
- Helmet, melee, and gadget have dedicated slots.
- Hotbar 1-2 stay the primary and secondary guns.

Death still dumps `DumpAllItems()` into a death bag and clears the player inventory.

## Debug commands

```
SkyburnGiveItem <itemId> [qty]
SkyburnGiveBackpack <1-4>
SkyburnGiveHelmet
SkyburnGiveTestKit
SkyburnGiveVest <1-4>
SkyburnGiveRig <1-4>
SkyburnGivePlates <n>
```

`SkyburnGiveTestKit` fills a pack, helmet, rig, vest, guns, ammo, plates, medkits, and casino chips.

## Files other branches may also touch

- `Source/SkyburnProtocol/Framework/SkyburnProtocolPlayerController.cpp` — Esc hook, Tab/I, cursor, movement lock
- `Source/SkyburnProtocol/UI/SkyburnProtocolHUDWidget.cpp` — locked hotbar `X`
- `Source/SkyburnProtocol/Core/SkyburnProtocolTypes.h` — new item categories
