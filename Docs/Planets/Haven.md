# Haven

Spawn planet and the only safe zone. No combat.

## Districts

- Arrival pads and hangar, south of Player Start. Rental Loan Skiff still spawns beside the pawn.
- Neon Wake casino: walk-in interior, four tables reachable on foot.
- Cosmetics shop east of the plaza.
- Quest NPC spots: Mira Quill west, Orrin Bell east.
- No raid loot loop and no homestead claims.

Heightmap: `Content/Planets/Haven/HM_Haven.r16` (505×505). Landscape scale `100, 100, 80`.

## Layout (Unreal cm)

| Site | Location |
| --- | --- |
| Player Start | `(0, -2200, 220)`, facing +Y |
| Landing pad A | `(-900, -2500, 20)` |
| Landing pad B | `(900, -2500, 20)` |
| Hangar | `(0, -3000, 180)` |
| Casino floor | `(0, -700, 40)` |
| Roulette / Slots / Blackjack / Dice | `(-360, -700)` … `(360, -700)` |
| Cosmetics shop | `(1400, -1800, 120)` |
| Mira Quill | `(-1400, -2000, 90)` |
| Orrin Bell | `(1200, -2500, 90)` |

Atmosphere shell: radius 21000 cm, ceiling 12400 cm, leave margin 5700 cm.

## Casino district blockout

The greybox places a casino hall with a door gap, side walls, a roof, interior cover, and the four tables. The art pass replaces those blocks with full-size architecture. Keep the tables reachable on foot from Player Start.

## Layout drops

Put drawings in `Docs/MapLayouts/Haven/`. Working ASCII layout: `Docs/MapLayouts/Haven/LAYOUT.md`.
