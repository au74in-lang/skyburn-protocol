# Haven interactive stations v1

Skyburn Protocol. Haven Interactables team.

Stations spawn automatically on Haven Play through `UHavenWorldSubsystem` and `AHavenStationSpawner`. Place an `AHavenStationSpawner` in `L_Haven` if you want editor buttons. The World team can reuse `Content/Data/DT_HavenStations.csv` (`IslandX/Y/Z`) on `L_Haven_Island`.

Floating prompts fade in near each station (`E  Play roulette`, `E  Talk to Ryn Calder`, and so on). The cursor appears only while a Haven panel or the roulette table is open. Panels never stack. **Esc** closes the open Haven panel and does not open the pause menu on top.

## Shared casino rules

All values live in `Content/Data/HavenCasino.json`.

| Rule | Value |
| --- | --- |
| Currency | Scrip only |
| Daily wager cap | 1,000,000 scrip, reset 00:00 UTC |
| Daily loss / win caps | None |
| Roulette max | 100,000 scrip **per spot**. Chips may stack across many spots. |
| Blackjack max | 100,000 scrip per hand |
| Slots / drift dice max | 50,000 scrip per spin or bet |
| Slots extra per-spin field | `slotsMaxBetPerSpin`: 0 = disabled |
| Roulette chips | 1,000 / 5,000 / 10,000 / 25,000 / 50,000 / 100,000 |
| Blackjack chips | 1,000 / 5,000 / 10,000 / 25,000 / 50,000 / 100,000 |
| Slots / dice chips | 1,000 / 5,000 / 10,000 / 25,000 / 50,000 |

A refused bet shows a clear message: not enough scrip, wrong chip step, per-play or per-spot max, or daily wager cap.

## Neon Wake casino

### Roulette (no dealer)

Automated shared table. Walk up, press **E** (`Play roulette`). Cursor appears. Pick a chip on the slim HUD, then click a 3D spot on the layout. A 3D chip appears on that spot. Other players at the same table see the chips.

Round timer, shown above the table:

1. Betting, 20 s
2. Wheel spin, 15 s (`All bets set` / no more bets)
3. Result, 5 s
4. Payout, 3 s

European single-zero wheel, 0–36. Standard payouts:

| Bet | Pays |
| --- | --- |
| Straight | 35:1 |
| Split | 17:1 |
| Street | 11:1 |
| Corner | 8:1 |
| Six line | 5:1 |
| Dozen / column | 2:1 |
| Red/black, odd/even, high/low | 1:1 |

**Clear bets** refunds during the betting window. **Esc** leaves the table.

### Slots, blackjack, drift dice

Each table has a dealer NPC with short branching dialogue: greeting, rules, banter, then Play.

| Game | Dealer | Controls |
| --- | --- | --- |
| Slots | Ryn Calder | Pick a chip, Spin |
| Blackjack | Ivo Marsh | Pick a chip, Deal, Hit, Stand. Dealer stands on 17. Natural pays 3:2. Push returns the bet. |
| Drift dice | Pell Orin | Pick a chip, Low / High / Seven, Roll. Low or high pays even. Seven pays 4:1. |

## Cosmetics shop

Kiosk prompt: `E  Browse cosmetics`. Storefront lists outfits, ship paint, and decals with placeholder real-money prices such as `$4.99`. **Preview** shows the item. **Buy** shows `Store coming soon` and never charges. No payment code. Cosmetic only.

## Quest area

`Haven Relay` is an AI computer terminal, not a chatty NPC. The panel uses a terminal voice in text, lists story / daily / weekly quests from `Content/Data/HavenQuests.json`, and offers **Accept**, **Track**, and **Abandon**. A tracked quest shows in a small HUD tracker.

Daily slips unlock after **Arm up**. One daily and one weekly at a time.

## Plaza Market

Three cosmetic-only stalls (scarves, visors, ship paint). Browse panel links to the cosmetics storefront. No loot trading and no selling.

Two plaza benches: `E  Sit` / `E  Stand`.

## Optional quest giver

`Sera Holt` has a few lines that point players to the Relay. She does not hand out quests.

## Spawner toggles

On `AHavenStationSpawner`:

| Toggle | Default | Effect |
| --- | --- | --- |
| `bAutoSpawnOnPlay` | true | Spawn stations when Play starts |
| `bUseIslandLocations` | false | Use `IslandX/Y/Z` instead of Player Start offsets |
| `bSpawnCasino` | true | Roulette table and dealer-game tables |
| `bSpawnDealers` | true | Slots / blackjack / dice dealers. Roulette never gets a dealer. |
| `bSpawnCosmetics` | true | Cosmetics kiosk |
| `bSpawnQuestTerminal` | true | Haven Relay |
| `bSpawnQuestGiver` | true | Sera Holt. Set false to remove the NPC. |
| `bSpawnMarketStalls` | true | Plaza stalls |
| `bSpawnSeats` | true | Plaza benches |

Editor buttons: **SpawnStations**, **ClearStations**.

Per-row `Enabled` in `DT_HavenStations.csv` can drop a single station. Set the quest-giver row to `false` to remove Sera Holt without touching the terminal.

## Test placement

Default spawn uses offsets from Player Start so the owner can walk to every station immediately. Island coordinates in the same CSV are the `L_Haven_Island` reuse table.
