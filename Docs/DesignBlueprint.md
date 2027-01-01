# Skyburn Protocol design blueprint

Copied from the web prototype `DESIGN_BLUEPRINT.md`.
Gameplay numbers were checked against tag `version-3-stable` (`src/game/config.js`, casino payouts, death-bag timer, and starter caches). Version 4 art is unfinished and is not imported.


This web build is the design reference for the Unreal Engine 5 port. Numbers below are the values the current code uses. Where a menu label and the runtime value disagree, the runtime value is the one to port.

The latest stable rollback is `version-3-stable`. The version 4 graphics and feel pass is committed, but it is not tagged stable. Ships, buildings, and character clothing still need a real art pass.

## Identity

- Title: Skyburn Protocol
- Genre: single-player space extraction shooter
- Currency: scrip
- Save key: `skyburnprotocol-save-v1`
- Worlds: Haven (safe hub), Homestead (unsafe home), Ashwake (raid)
- Original names, ships, UI, and rules only. Do not copy other games' art or silhouettes.

## Worlds and loop

1. Fresh save starts on Haven with 0 scrip, 100 health, no armor, no gun, and a Loan Skiff rental.
2. Haven offers only gambling, cosmetics, and NPC quests. No loot sales, stash, or ship upgrades.
3. Homestead is where plots, stash, sales, research, ship purchases, upgrades, and businesses live. Homes can be raided.
4. Ashwake is the raid. Each trip is a new instance with fresh loot and enemy placement.
5. Leave a world by flying out of the atmosphere in any direction. Edge haze plus a Leaving atmosphere bar, no percentage, 2.8 s hold past the edge. Margin past the zone is 36. Atmosphere ceiling is 78. Zone radius is 132.
6. On Ashwake, leaving alive in the ship extracts and keeps loot. Existing extraction still works. Chase ships can follow.
7. Cargo banks when landing on Haven (stash) or depositing at Homestead (storage).
8. Death on a raid drops a death bag, locks the player out of that instance, and respawns them. Homestead death still drops a bag, and a home respawn is allowed.

Raid clock: 360 s.

## Controls

Pointer lock during play. Cursor only in menus. Right click does not open a context menu.

### Ship

- Mouse: aim
- Arrows: aim
- W / S: thrust and reverse
- A / D: strafe
- Space: rise
- Ctrl or C: dive
- Shift: boost
- Left click: fire, except the rental has no guns
- Hold right click: precision aim
- G: landing gear
- F, or hold throttle: start cold engines
- Hold E 0.35 s: exit when parked
- Hold E 0.55 s: bail at any speed inside the atmosphere
- Tab: ship tablet
- H: open the landed ship hold
- F while landed: stow cargo
- Esc: pause

### On foot

- Mouse: look
- Arrows: look
- W A S D: move
- Shift: sprint
- C or Ctrl: crouch
- Space: jump. Coyote time 0.12 s. Jump buffer 0.12 s.
- Left click: fire, or punch if unarmed
- R: reload, 1.15 s
- Hold right click: aim. Default third person. V toggles first person. The toggle key can be rebound.
- X: swap shoulder
- E: interact
- Hold E: crack a vault
- Shift into low cover: vault
- 1–6 or scroll: hotbar
- Tab: inventory. Drag to hotbar. Raid keeps running.
- M: surface map for the world you are on
- Esc: pause
- F3: FPS overlay

### Maps

- Star chart: click selects. Hover only highlights and names. Esc or empty click deselects.
- Clicking a planet zooms the same 3D chart. No cut to black.
- Zoomed globe shows area availability only. Detailed hex map opens with M only while on that planet.
- Same click-to-select for quests, research, and shop items.

## Camera and feel

- Default field of view: 103. Pause slider range 70–110.
- Head bob: None, Low, or Full. Default Low.
- Third-person follow is medium distance, roughly centered, framing from the thighs up. Aim pulls in over the shoulder.
- Movement is snappy. Ground accel factor 78, air 18. Walk 6.0, sprint 9.2, aim 3.45, crouch 3.15, air 4.2.
- Carry slowdown is slight: speed multiplier `max(0.92, 1 - load * 0.012)`.
- Jump velocity 7.4. Gravity 22. In combat, a landing impact above 16 deals `round((impact - 14) * 6)` damage. An impact above 26 is lethal.
- Hit stop: about 0.045 s on a hit, 0.08 s on a kill.
- Camera shake scales with weapon damage and incoming damage.
- Animation states crossfade.

## Pilot

- Height 1.78. Radius 0.42. Same height and hitboxes for every body, outfit, backpack, and helmet.
- Health is fixed at 100. Healing cannot raise the cap. Upgrades do not raise health.
- No vest means no shield bars.
- A vest of tier N arrives fully plated: Common 1, Uncommon 2, Epic 3, Legendary 4. Each plate is 25. Vests come from raid loot, the Haven gear shop, and Homestead armor research.
- Damage is scaled by hit zone, then plates absorb first, draining right to left. A broken plate leaves an empty outline while the vest is worn. Overflow goes to health.
- Plates do not regenerate. An armor plate item repairs one damaged slot over 1.5 s. Hold H, or use a plate from the hotbar. Sprinting or firing cancels the repair. Medkit restores 40 health, capped at 100.
- Hit zones: head 2.0, torso 1.0, limbs 0.6. A helmet item scales headshot damage by 0.85. Visual helmets do not change the head hitbox.
- Hitboxes: head sphere at height-0.16 radius 0.16. Torso capsule from y 0.92 to 1.4 radius 0.25. Arms and legs are limb capsules.
- Health and shield bars show no numbers or percentages.
- Other players' gear tier is hidden. No tier badges, tier colors, or enemy shield-bar counts. Loot rarity shows only after open or inspect. Secret finds are announced only to the finder.

## Guns

Unarmed punch: 8 damage, 0.45 s cooldown, reach about 2.2.

| Gun | Damage | Magazine |
| --- | --- | --- |
| Scrap pistol | 14 | 8 |
| Drift rifle | 18 | 12 |
| Pulse carbine | 24 | 14 |
| Coil lance | 30 | 16 |
| Relic sidearm | 38 | 18 |

Gun research adds 2 foot damage per rank. Foot and ship fire delay both use `max(0.09, 0.18 - shipWeaponResearch * 0.018)`. Ammo pack adds 16 reserve. Reload takes 1.15 s.

Ship guns are strong against ships, drones, and structures, and weak against people on foot. A ship bolt that hits a person on foot deals `max(3, damage * 0.22)` before zone scaling, or `max(2, damage * 0.35)` if flagged as a ship weapon against the pilot.

## Ships

| Ship | Role | Price | Hull | Shield | Thrust | Speed | Boost thrust | Boost | Cargo | Startup | Handling | Bolt |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Loan Skiff | Rental | 0 | 100 | 70 | 38 | 52 | 78 | 100 | 6 | 4.8 s | 1.00 | none |
| Needlewake | Light fighter | 180 | 82 | 58 | 48 | 68 | 96 | 118 | 4 | 3.6 s | 1.25 | 16 |
| Keelrunner | All-rounder | 240 | 100 | 70 | 38 | 52 | 78 | 100 | 6 | 4.4 s | 1.00 | 14 |
| Holdfast | Armed hauler | 340 | 140 | 96 | 30 | 42 | 58 | 84 | 10 | 5.4 s | 0.82 | 15 |

- Rental stats ignore research. Owned ships add research: shield +22 and regen +2.5 per shield rank, thrust +6, speed +7, boost thrust +8, boost max +12 per engine rank, bolt +6 per weapon rank, cargo +2 per cargo rank.
- Ship shield regen base is 8 + shield rank * 2.5, after a 2.4 s delay.
- Startup: rental stays 4.8 s. Owned ship tier is the highest of weapons, shields, engines, and cargo research. Startup is `max(0.9, ship.startup - (tier-1)*0.55)`, then subtract engine rank * 0.28, minimum 0.7 s. A ship that stopped within 10 s restarts at 0.38 of that time.
- Boarding a parked ship starts engines cold. Takeoff waits for startup. Bail does not.
- Landing needs gear down, altitude at most 2.2, speed at most 12, and slope at most 34 degrees. Ship clearance is 1.72. Takeoff grace is used after leaving the ground. Takeoff must work from slopes and rooftops.
- Landed hold capacity is 4.
- Ship skins are cosmetic: Ion free, Ember 45, Bloom 45, Moss 60, Frost 60, Nightwake 90.

## Progression and loot

Progression tiers: Common, Uncommon, Epic, Legendary.

Loot rarities: Common, Uncommon, Rare, Epic, Legendary, Secret.

Loot roll, normal / rich:

- Secret 0.002 / 0.0035
- Legendary 0.018 / 0.028
- Epic 0.06 / 0.08
- Rare 0.12 / 0.15
- Uncommon 0.26 / 0.28
- Gear chance 0.34 / 0.22

| Item | Value | Rarity |
| --- | --- | --- |
| Scrap alloy | 18 | 1 |
| Hull plating | 28 | 1 |
| Coolant cells | 36 | 2 |
| Nav wafers | 52 | 2 |
| Azure crystal | 68 | 3 |
| Signal glyph | 74 | 3 |
| Pulse coil | 96 | 4 |
| Drift cipher | 110 | 4 |
| Drift relic | 190 | 5 |
| Voidheart | 480 | 6 secret |
| Prism seed | 520 | 6 secret |
| Echo mask | 500 | 6 secret |
| Ammo pack | 12 | 1 |
| Medkit | 22 | 1 |
| Shield cell | 26 | 2 |

Gun loot values: 30, 55, 80, 120, 210. Armor kits: Common 34, Uncommon 62, Rare 88, Epic 140, Legendary 230. Rare armor still grants Uncommon shield tier.

Ashwake starter caches, jittered by up to 3.5 on each axis: scrap pistol at (-5, 50), common armor at (5, 48), ammo at (0, 44), medkit at (-9, 46), plus a scrap pistol at (-28, -10) and common armor at (36, 20).

Death bag lasts 330 s. Own bag is not shown on the HUD or minimap. Only people still in that raid can loot it.

## Respawn

- Base wait 15 s. Each later death adds 10 s.
- Choice is available during the countdown. Respawn enables at zero.
- No home: Haven only. Home owned: Haven or the house.
- If the home is being raided, show that the home is under attack.
- Penalty resets on a kill, after 300 s without dying, or after a successful raid extraction.
- Death loses carried raid gear. The rental remains available, so the player is never stuck.

## Homestead

Plots, bought on site with E and a confirm dialog. No claim timer and no deed required.

| Plot | Size | Price | Risk | Business |
| --- | --- | --- | --- | --- |
| Amber Meadow | Medium | 90 | Low | yes |
| Glass Shore | Small | 75 | Medium | no |
| Wind Ridge | Large | 125 | High | no |
| Crosswind Flat | Medium | 110 | Medium | yes |
| Quiet Cove | Small | 80 | Low | no |

Home tier costs: 90, 170, 280, 420. Tier 3 and 4 add an orbital station.

Defenses. A defense level cannot be built above the defense research rank.

- Walls max 3, cost `40 + level * 30`
- Locks max 3, cost `35 + level * 30`
- Turrets max 2, cost `70 + level * 30`
- Turret damage `8 + defense research * 3.5`

Businesses, build cost and income per second by rank 1–4:

- Shipping: build 60, income 0.28, 0.48, 0.74, 1.10
- Refinery: build 70, income 0.10, 0.18, 0.28, 0.42
- Yard shop: build 65, income 0.18, 0.32, 0.50, 0.76

Pending income caps at 180. Offline catch-up caps at 600 s.

Refine recipes:

- 2 scrap -> refined alloy, value 58
- plating + coolant -> sealed plate, value 96
- pulse coil -> pulse core, value 150

## Research

Each node costs scrip plus materials. Ranks must be bought in order.

- Guns: 35 + 1 scrap, 80 + 1 coolant, 150 + 1 azure, 260 + 1 relic
- Armor: 35 + 1 scrap, 85 + 2 plating, 155 + 1 glyph, 270 + 1 relic
- Ship weapons: 50 + 2 scrap, 110 + 2 plating, 190 + 1 azure, 310 + 1 relic
- Shields: 50 + 1 coolant, 115 + 2 coolant, 195 + 1 glyph, 320 + 1 relic
- Engines: 45 + 2 scrap, 105 + 1 coolant, 185 + 1 azure, 300 + 1 relic
- Cargo: 40 + 1 scrap, 95 + 1 plating, 170 + 1 glyph, 280 + 1 relic
- Defenses: 40 + 2 scrap, 100 + 2 plating, 180 + 1 coil, 290 + 1 relic
- Business: 45 + 1 scrap, 110 + 1 wafer, 190 + 1 cipher, 300 + 1 relic

Research menu flavor text for gun damage does not match the gun table. Port the gun table plus 2 damage per guns rank.

## Quests

- Arm up: weapon and armor kit from Ashwake, 40
- Two nav wafers: extract 2, 70
- Clear four Skyburns: 4 kills, 85
- Three hull plates: extract 3 plating, 65
- Claim a plot, 55
- A drift relic: extract 1, 120
- Hold the homestead: own a plot and drive off a raid, 95
- Buy a real ship, 40

Mira Quill gives the first five. Orrin Bell gives the last three.

## Haven

- Safe. Weapons holstered. No damage.
- Neon Wake casino, scrip only: roulette, slots, blackjack, drift dice.
- Roulette bets 10 or 25. Red or black pays 2x. Green pays 14x.
- Slots cost 10 or 25. Three of a kind pays 8x, or 16x for relics. Two matching pays 1.5x.
- Blackjack costs 10 or 25. Dealer stands on 17. Win pays 2x. Natural 21 pays 2.5x. Push returns the bet.
- Dice cost 10, or 25 on seven. Low is 6 or less, high is 8 or more, both pay 2x. Seven pays 4x.
- Cosmetics: male or female frame free, stock helmet free, dusk helmet 45, suits 40 / 40 / 55 / 70, scarves 35, visors 50. Secret cosmetics unlock from secret loot and cost 0.
- Hangar pad, pad lights, and a cleared-to-land cue.

## Raid rules

- Crouch behind low cover to break line of sight.
- Skyburns have vision, hearing, last-known search, cover, and flanking.
- Human Skyburns can be downed and crawl. A finishing shot is required before the bag drops.
- Vault crack takes 3.4 s. Starting it trips an alarm. Alarm response is 8 s, then a dropship can add Skyburns.
- Display cases and lockers can be smashed.
- Patrol craft use searchlights.
- Inventory, loot, and the ship hold leave the player exposed.
- Event banners are top-center, with no percentages.

## HUD

- Compass strip top center, about 600 px wide at 1080p, anchored to the screen center. The tape scrolls with camera yaw and shows N, NE, E, SE, S, SW, W, NW, degree numbers every 15 degrees, ticks every 5 degrees, a center notch, and the numeric heading. Edges fade. North is world +Y, matching the planet layouts. The same strip stays up in the ship and follows ship yaw.
- Minimap top right, a circle about 270 px across at 1080p with a 24 px margin, thin rim, player arrow fixed at the center, no letter labels inside the circle, and the map rotating with yaw so up is where the player faces. Planet or zone name sits under it. `bCircularMinimap` can switch the shape back to a square. It stays clear of the top-center compass.
- M opens a simple flat map of the current planet only: cream land, teal water, a few grey building footprints, and colored POI badges. Haven badges are hangar, casino, shop, vendor, and quests. Ashwake badges are security, med bay, vault, armory, extraction, ship pad, and neutral loot buildings. Zoomed out, only faint district names show. Zooming in sharpens those names, then shows grid or homestead hex ids, then POI names. The header shows the district under the map center when zoomed in. Click a badge to set a waypoint. Middle mouse drops a pin. Persistent markers show meters only. M or Esc closes it. The star map stays separate. In the ship, M does nothing.
- Shield pips sit directly above the health bar, bottom left, no numbers. With no vest, only the health bar shows. A worn vest shows one outline slot per plate. Health stays in the same place. Health is about 12 px tall and 340 px wide at 1080p, shield segments about 8 px tall.
- Hotbar is a horizontal row of square slots at the bottom right, on the same baseline as the health bar. Slot 1 is the primary weapon, slot 2 the secondary, and slots 3–6 unlock from the equipped rig.
- Own and teammate ship markers, squad names, objective chevrons
- White body hit markers. Red headshot and kill markers.

## Presentation target

The Unreal port should aim for a grounded third-person shooter: real human proportions, worn retro-futurist materials, PBR maps, HDRI lighting, soft shadows, ambient occlusion, tone mapping, restrained bloom, color grade, and a large moon or planet in the sky. The current web pass started that direction with licensed glTF assets, but the ships and buildings are not finished art. Quality presets are Low, Medium, and High.

## Audio

Web Audio synth. World sounds use a positional panner, small pitch and gain variations, and stronger reverb inside the casino, hangar, house, and garage.

## Known web limits

- Version 4 is a partial graphics and feel pass on top of `version-3-stable`.
- Character meshes are realistic base bodies with simple added gear, not finished outfits.
- Ship hulls are modified CC0 meshes and can read poorly in the current placement.
- Buildings mix leftover primitives with modular kit pieces.
- This build is single-player. Session, raid instance, and world state are shaped so a server can own them later.
