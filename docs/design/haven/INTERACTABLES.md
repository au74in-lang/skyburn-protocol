# Haven interactive stations

Skyburn Protocol. Haven Interactables team.

Stations spawn automatically on Haven Play through `UHavenWorldSubsystem` and `AHavenStationSpawner`. Place an `AHavenStationSpawner` in `L_Haven` if you want editor buttons. The World team can reuse `Content/Data/DT_HavenStations.csv` (`IslandX/Y/Z`) on `L_Haven_Island`.

Casino games have no screen-space play menus. Approaching a table or machine shows only a vertical world prompt:

```
[E] Play
[F] Exchange
```

**E** seats the player, blends the camera to the seat or machine, and turns the cursor on. **Esc** leaves. Leaving never cancels a live hand, spin, or placed roulette bet. The cursor appears only while a Haven panel, exchange, or casino seat is open. Panels never stack. **Esc** closes the open Haven UI and does not open the pause menu on top.

Legacy `AHavenCasinoActor` tables are hidden and non-interactive on Haven so they cannot open the old casino menu.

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
| Side bets | 50,000 per circle |
| Slots extra per-spin field | `slotsMaxBetPerSpin`: 0 = disabled |
| Chip colors | 1K green, 5K blue, 10K red, 25K pink, 50K gold, 100K black |
| Roulette / blackjack chips | 1,000 / 5,000 / 10,000 / 25,000 / 50,000 / 100,000 |
| Slots / dice / side-bet chips | 1,000 / 5,000 / 10,000 / 25,000 / 50,000 |

Winnings pay out as chips.

## Chip exchange

Every casino table or machine has no cashier NPC. **F** opens the dark two-panel exchange:

- Left: **CHIPS** buys chips with scrip. **MONEY** cashes chips back to scrip at 1:1.
- Right: bag contents. Each denomination stack takes a bag slot.
- Bottom-left: scrip balance.

**Esc** closes exchange and returns to the seat if the player was already playing.

## Neon Wake casino

### Roulette (no dealer)

Automated shared table. **E** Play seats the player and switches to a fixed top-down camera over the layout. **Esc** leaves. Placed bets stay on the layout and resolve with the shared spin.

- Click a chip stack on the table to select a denomination.
- Left-click a layout spot to drop a 3D chip. Right-click removes one.
- Inside bets come from clicking numbers and intersections: straight, split, street, corner, six line.
- Outside bets: 1st / 2nd / 3rd 12, 1-18, 19-36, Even, Odd, Red, Black, and the 2:1 columns.
- Hovering a bet highlights every number it covers.

Shared round, shown on the table only for a seated player:

1. Betting, 20 s, timer on the table
2. When the timer ends, `ALL BETS SET` appears on the table, then the wheel spins
3. After the ball lands, the table shows `WINNERS` and the winning number
4. `ALL BETS SET` and `WINNERS` never show at the same time
5. Layout clears and the next timer starts

Players who are not seated do not see those table banners.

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

Everyone at the table shares one timer, layout, and spin. Other players' bets do not change your payout.

### Slots (no dealer)

Standalone machines. **E** seats the player at the machine. Bet, credit, and payout render on the machine screen. Click the on-machine buttons `Btn_BetMinus`, `Btn_BetPlus`, `Btn_Max`, and `Btn_Spin`, or pull `Btn_Lever`. Reels `ReelA`, `ReelB`, and `ReelC` spin as separate meshes. If the player leaves mid-spin, the server finishes the spin and credits the wallet.

Three of a kind pays 8:1. Three relics pay 16:1. A pair pays 1:2.

### Blackjack (no dealer)

`AHavenBlackjackTableActor` is fully automated. There is no Ivo Marsh dealer and no dialogue. An auto-shoe deals a few seconds after a main bet is placed (`blackjackAutoDealSeconds`).

- Seat 0 circles: `BetCircle_0_main` and `BetCircle_0_<BetId>` for every enabled side bet in the JSON.
- Click a chip stack to select a denomination, click a circle to place, click again to remove.
- Lit buttons: `Btn_Hit`, `Btn_Stand`, `Btn_Double`, `Btn_Split`, `Btn_Insurance`.
- Hand values, dealer upcard, bet, and chip balance render on the table.
- Split up to 4 hands, double after split, split aces get one card. A 21 after a split pays 1:1.
- Leaving mid-hand auto-stands every undecided hand, finishes the dealer, and applies the payout or loss.

If a named socket is missing, the table spawns a clickable box at a fallback offset.

### Drift dice

No dealer dialogue. **E** seats the player. Click a chip stack, then `Btn_Low`, `Btn_High`, or `Btn_Seven`. Leaving mid-roll finishes the roll and applies the result. Low or high pays even. Seven pays 4:1.

Blackjack rules and side bets live in `HavenCasino.json`.

| Rule | Value |
| --- | --- |
| `maxSplitHands` | 4 |
| `doubleAfterSplit` | true |
| `resplitAces` | false |
| `hitSplitAces` | false |
| `blackjackAutoDealSeconds` | 3 |
| `slotsSpinSeconds` | 2.2 |
| `diceRollSeconds` | 1.4 |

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

## Level and art integration

Art meshes may replace the greybox. Keep these socket names on the mesh, or leave them off and the C++ fallback boxes are used.

Blackjack (`SM_Haven_BlackjackTable` or a child Blueprint of `AHavenBlackjackTableActor`):

- `BetCircle_0_main`
- `BetCircle_0_perfectPairs`
- `BetCircle_0_twentyOnePlusThree`
- `BetCircle_0_luckyLadies`
- `BetCircle_0_busterBlackjack`
- `BetCircle_0_royalMatch`
- `BetCircle_0_matchTheDealer`
- `BetCircle_0_luckyLucky`
- `BetCircle_0_hot3`
- `Btn_Hit`, `Btn_Stand`, `Btn_Double`, `Btn_Split`, `Btn_Insurance`
- `ChipStack_1000`, `ChipStack_5000`, `ChipStack_10000`, `ChipStack_25000`, `ChipStack_50000`, `ChipStack_100000`

Slots (`SM_Haven_SlotMachine` or a child Blueprint of `AHavenSlotMachineActor`):

- `Btn_BetMinus`, `Btn_BetPlus`, `Btn_Max`, `Btn_Spin`, `Btn_Lever`
- Separate reel components `ReelA`, `ReelB`, `ReelC`
- Screen text is created by C++ if the Blueprint does not replace it

Roulette:

- Existing layout spots stay on the table actor
- `ChipStack_1000` through `ChipStack_100000`
- Wheel socket `SOCKET_WheelMount` if the art table provides it

Dice:

- `Btn_Low`, `Btn_High`, `Btn_Seven`
- `ChipStack_1000` through `ChipStack_50000`

Do not place dealer NPCs for blackjack, roulette, slots, or dice. Remove any placed `AHavenCasinoDealerActor` or Ivo Marsh / Pell Orin from the level. `bSpawnDealers` no longer spawns casino dealers.

## Cosmetics shop

Kiosk prompt: `E  Browse cosmetics`. Storefront lists outfits, ship paint, and decals with placeholder real-money prices such as `$4.99`. **Preview** shows the item. **Buy** shows `Store coming soon` and never charges. No payment code. Cosmetic only.

## Quest area

`Haven Relay` is an AI computer terminal, not a chatty NPC. The panel uses a terminal voice in text, lists story / daily / weekly quests from `Content/Data/HavenQuests.json`, and offers **Accept**, **Track**, and **Abandon**. A tracked quest shows in a small HUD tracker.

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
| `bSpawnDealers` | true | Ignored for casino dealers. Blackjack, roulette, slots, and dice spawn with no dealer. |
| `bSpawnCosmetics` | true | Cosmetics kiosk |
| `bSpawnQuestTerminal` | true | Haven Relay |
| `bSpawnQuestGiver` | true | Sera Holt. Set false to remove the NPC. |
| `bSpawnMarketStalls` | true | Plaza stalls |
| `bSpawnSeats` | true | Plaza benches |

Editor buttons: **SpawnStations**, **ClearStations**.

## Tests

`Skyburn.Haven.Casino.Limits` and `Skyburn.Haven.Casino.WalkAway` cover the daily cap, per-game maxima, blackjack walk-away stand, slots spin credit, and dice roll credit. `Tools/HavenCasinoRuleTests.cpp` runs the same pure checks with g++ when the editor is not available.
