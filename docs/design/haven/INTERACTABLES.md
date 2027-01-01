# Haven interactive stations v1

Skyburn Protocol. Haven Interactables team.

Stations spawn automatically on Haven Play through `UHavenWorldSubsystem` and `AHavenStationSpawner`. Place an `AHavenStationSpawner` in `L_Haven` if you want editor buttons. The World team can reuse `Content/Data/DT_HavenStations.csv` (`IslandX/Y/Z`) on `L_Haven_Island`.

Floating prompts fade in near each station. Casino tables and machines show `[E] Play` and `[F] Exchange`. The cursor appears only while a Haven panel, exchange, or the roulette table is open. Panels never stack. **Esc** closes the open Haven panel and does not open the pause menu on top.

## Shared casino rules

All values live in `Content/Data/HavenCasino.json`.

| Rule | Value |
| --- | --- |
| Bets | Chips from the bag only. Never scrip directly. |
| Exchange | 1:1 scrip to chips and chips back to scrip. Allowed on Haven. Not a loot sale. |
| Daily wager cap | 1,000,000, reset 00:00 UTC. Applies to bets. |
| Daily loss / win caps | None |
| Roulette max | 100,000 **per spot**. Chips may stack across many spots. |
| Blackjack max | 100,000 per hand |
| Slots / drift dice max | 50,000 per spin or bet |
| Slots extra per-spin field | `slotsMaxBetPerSpin`: 0 = disabled |
| Chip colors | 1K green, 5K blue, 10K red, 25K pink, 50K gold, 100K black |
| Roulette / blackjack chips | 1,000 / 5,000 / 10,000 / 25,000 / 50,000 / 100,000 |
| Slots / dice / side-bet chips | 1,000 / 5,000 / 10,000 / 25,000 / 50,000 |

Winnings pay out as chips. A refused bet shows a clear message: not enough chips, wrong chip step, per-play or per-spot max, or daily wager cap.

## Chip exchange

Every casino table or machine has no cashier NPC. **F** opens a full-screen dark two-panel exchange:

- Left: **CHIPS** buys chips with scrip. **MONEY** cashes chips back to scrip at 1:1.
- Right: bag contents. Each denomination stack takes a bag slot.
- Bottom-left: scrip balance.

## Neon Wake casino

### Roulette (no dealer)

Automated shared table. **E** Play switches to a fixed top-down camera over the layout and shows a cursor. **Esc** leaves.

- Chip selector lists denominations the player owns.
- Left-click drops a 3D chip. Right-click removes one.
- Inside bets come from clicking numbers and intersections: straight, split, street, corner, six line.
- Outside bets: 1st / 2nd / 3rd 12, 1-18, 19-36, Even, Odd, Red, Black, and the 2:1 columns.
- Hovering a bet highlights every number it covers.
- Top-right HUD shows Total Bet.

Shared round:

1. Betting, 20 s, timer at top center
2. `ALL BETS SET`, camera cuts to the wheel, ball rolls the opposite way (~15 s)
3. Layout returns, **WINNERS** banner drops with the number, color, and payouts
4. Layout clears and the next timer starts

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

Everyone at the table shares one timer, layout, and spin. Other players' bets do not change your payout. Look: green felt, wooden rim, leather armrests, polished wood wheel. Minimal HUD.

### Slots (no dealer)

Standalone machines. A bank of four sits on the casino floor. **E** Play, **F** Exchange. The machine panel uses bag chips, the same denominations, reels, a center payline, Spin, and a drop-down result banner. Winnings pay as chips.

Three of a kind pays 8:1. Three relics pay 16:1. A pair pays 1:2. There is no slots NPC and no slots dialogue.

### Blackjack and drift dice

Each table has a dealer NPC with short branching dialogue: greeting, rules, banter, then Play. Both use `[E] Play` / `[F] Exchange`, bag chips, and the same result banner style.

| Game | Dealer | Controls |
| --- | --- | --- |
| Blackjack | Ivo Marsh | Pick a main chip, place side bets on the rail before Deal, then Hit, Stand, Double, or Split. Hands show side by side; the active hand is highlighted. Dealer stands on 17. Natural pays 3:2. A 21 after a split pays 1:1. Push returns the bet. |
| Drift dice | Pell Orin | Pick a chip, Low / High / Seven, Roll. Low or high pays even. Seven pays 4:1. |

Blackjack rules and side bets live in `HavenCasino.json`. Split and double stakes still obey the 100,000 per-hand cap and the 1,000,000 daily wager cap.

| Rule | Value |
| --- | --- |
| `maxSplitHands` | 4 |
| `doubleAfterSplit` | true |
| `resplitAces` | false |
| `hitSplitAces` | false |

Any pair can split, including two 10-value cards such as K/Q. Each split hand carries a bet equal to the original. Split aces get one card each.

Each side-bet circle is capped at 50,000, separate from the main hand, and counts toward the daily cap. Each bet has an `enabled` flag and a pay table. Side chips: 1,000 / 5,000 / 10,000 / 25,000 / 50,000. Wins pop in the status line and pay automatically.

| Side bet | When it wins | Pays |
| --- | --- | --- |
| Perfect Pairs, mixed | Same rank, different colors | 5:1 |
| Perfect Pairs, colored | Same rank, same color, different suits | 12:1 |
| Perfect Pairs, perfect | Same rank and suit | 25:1 |
| 21+3 flush | Player two cards + dealer upcard, same suit | 5:1 |
| 21+3 straight | Three-card straight | 10:1 |
| 21+3 trips | Three of a kind | 30:1 |
| 21+3 straight flush | Straight and flush | 40:1 |
| 21+3 suited trips | Three of a kind, same suit | 100:1 |
| Lucky Ladies, any 20 | First two cards total 20 | 4:1 |
| Lucky Ladies, suited 20 | Suited 20 | 10:1 |
| Lucky Ladies, matched 20 | Pair totaling 20 | 25:1 |
| Lucky Ladies, queens of hearts | Pair of Queen of hearts | 200:1 |
| Lucky Ladies, queens + dealer BJ | Queen of hearts pair and dealer blackjack | 1000:1 |
| Buster Blackjack | Dealer busts with 3 / 4 / 5 / 6 / 7 / 8+ cards | 1:1 / 2:1 / 9:1 / 50:1 / 100:1 / 250:1 |
| Royal Match, suited | First two cards suited | 5:2 |
| Royal Match, suited K-Q | Suited king-queen | 25:1 |
| Match the Dealer | Card matches dealer upcard, non-suited / suited, per match | 4:1 / 11:1 |
| Lucky Lucky | 19/20, 21, suited 21, 6-7-8 mixed/suited, 7-7-7 mixed/suited | 2 / 3 / 15 / 30 / 100 / 50 / 200 |
| Hot 3 | 19, 20, suited 20, 21, suited 21, 7-7-7 | 1 / 2 / 4 / 10 / 20 / 100 |
| Insurance | Dealer shows an Ace and has blackjack | 2:1 |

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
| `bSpawnCasino` | true | Roulette table, slot machine bank, blackjack, drift dice |
| `bSpawnDealers` | true | Blackjack and drift dice dealers only. Roulette and slots never get a dealer. |
| `bSpawnCosmetics` | true | Cosmetics kiosk |
| `bSpawnQuestTerminal` | true | Haven Relay |
| `bSpawnQuestGiver` | true | Sera Holt. Set false to remove the NPC. |
| `bSpawnMarketStalls` | true | Plaza stalls |
| `bSpawnSeats` | true | Plaza benches |

Editor buttons: **SpawnStations**, **ClearStations**. If an older Play session already spawned stations, run **ClearStations** then **SpawnStations** so the slots bank replaces the old dealer table.

Per-row `Enabled` in `DT_HavenStations.csv` can drop a single station. Set the quest-giver row to `false` to remove Sera Holt without touching the terminal.

## Test placement

Default spawn uses offsets from Player Start so the owner can walk to every station immediately. Island coordinates in the same CSV are the `L_Haven_Island` reuse table.
