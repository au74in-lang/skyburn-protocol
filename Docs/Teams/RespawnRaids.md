# Skyburns Respawn and Raids

Team folder ownership is listed in `CONTRIBUTING-AGENTS.md`. This page records the raid loop that C++ now runs and the editor clicks Austin still has to do.

## What this team owns

- Ashwake instance loop, Skyburns, vaults, searchlights, death bags
- Respawn timer and destination choice
- Star map travel, atmosphere extract, extraction pads
- Raid event banners, supply drops, dropship reinforcements
- Homestead raid start/defense contract
- Haven safe-zone damage restore
- Local SaveGame persistence with a backend interface

## Raid loop

1. Each trip to Ashwake starts a new instance with a new loot seed. Crates, Skyburn count, vault placement, and starter-cache jitter roll from that seed.
2. Every player enters equal: Loan Skiff, empty inventory, no armor, no gun, 100 HP.
3. Death dumps carried items into a loot bag that despawns after 330 s. Only living players still in that instance can open it.
4. Dying on Ashwake locks the player out of that instance. The next Ashwake trip is a new instance.
5. Respawn wait is 15 s plus 10 s per death. Choice is available during the countdown. Respawn enables at zero.
6. Non-owners go to Haven. Homeowners choose Haven or Home. If Homestead is under attack, the respawn menu says so.
7. The death penalty resets on a kill, after 300 s without dying, or after a successful extract.
8. Leaving the atmosphere alive in a ship extracts and keeps loot. Ground extraction pads still work.
9. Raid clock is 360 s.

## Atmosphere extract contract with Skyburns Vehicles

Skyburns Vehicles already call two raid APIs. Do not add a second extract path on the ship.

- `AAshwakeGameMode::NotifyPlayerExtracted` — Skyburns Vehicles call this while a piloted ship is above the atmosphere. Skyburns Respawn and Raids treat that as extract-ready only. The ship currently reports altitude every tick, so this call is idempotent and does not travel.
- `ASkyburnProtocolPlayerController::ServerRequestAtmosphereExit` — Skyburns Vehicles call this after the 2.8 s Leaving atmosphere hold. Skyburns Respawn and Raids complete the extract if the player is alive in a ship on Ashwake, bank the carried loot, then open the star map.

Keep those two names and meanings stable.

## Vaults, supply drops, banners

- Vault crack takes 3.4 s. The hold bar has no percentage.
- Starting the hack trips `Vault alarm triggered` and starts an 8 s countdown.
- After 8 s a dropship unloads reinforcements.
- Supply drops broadcast `Supply drop inbound`, fall, and become a neutral crate.
- Banners are top-center.

Skyburns Gameplay still owns the interact key. Hold-E for vaults needs a held interact bind in `ASkyburnProtocolCharacter`. Until then, one E press starts the 3.4 s crack and the hack cancels if the player walks farther than 280 cm.

## Homestead raids

Homestead combat stays on. A raid beacon on Homestead starts or ends a home raid.

Defense contract for Skyburns Loot and Economy:

- Walls max 3, locks max 3, turrets max 2
- A defense level cannot exceed the defense research rank
- Turret damage is `8 + defense research * 3.5`
- Higher defense lowers the Skyburn count
- Call `UHomeRaidSubsystem::SetDefenseLevel` when plot defenses change

Death on Homestead still drops a bag. Home respawn is allowed.

## Haven

Haven is the only safe zone. `AHavenGameMode` already sets `bCombatEnabled = false` and `bSafeZone = true`. `UHavenSafeZoneSubsystem` restores health if anything still applies damage.

Skyburns Gameplay/Combat should also early-out `USkyburnProtocolCombatLibrary::ApplyZonedDamage` when `bSafeZone` is true. That header is a shared contract and was not changed here.

## Session, travel, save

Flow: star map click, loading/transition screen, then the planet.

- Listen or dedicated servers use `ServerTravel`
- Standalone uses `OpenLevel`
- Travel URLs pass `?game=` so Ashwake, Homestead, and Haven load their own game modes

Persistence uses slot `skyburnprotocol-save-v1` for currency, owned ship, home tier, plot, and banked extracted items. `USkyburnProtocolPersistenceBackend` is the swap point for a later online backend. Call `UPersistenceSubsystem::SetBackend`.

## Editor steps Austin still does

1. Run `Content/Python/skyburnprotocol_bootstrap.py` so `L_Haven`, `L_Homestead`, and `L_Ashwake` exist.
2. Open each map and set **World Settings → GameMode Override**:
   - `L_Haven` → `HavenGameMode`
   - `L_Homestead` → `HomesteadGameMode`
   - `L_Ashwake` → `AshwakeGameMode`
3. Set **Project Settings → Maps & Modes → Game Default Map** to `/Game/Maps/L_Haven`.
4. Optional: enable **Use Seamless Travel** on the game mode Blueprint/defaults after a contract change to `Config/`. C++ already uses `ServerTravel`.
5. Play on Ashwake: crack the vault, watch the alarm countdown, wait for the dropship, extract by flying out or standing on a pad.
6. Die on Ashwake and confirm you cannot stay in that instance. Homeowners should see Haven and Home.
7. On Homestead, press E on the raid beacon and confirm the under-attack banner.

## Cross-team leftovers

- Skyburns Gameplay: bind hold-E for vaults; have the HUD call `SetBanner` from `OnEventBanner` if the Skyburns Gameplay banner should match the raid banner.
- Skyburns Vehicles: keep calling `NotifyPlayerExtracted` and `ServerRequestAtmosphereExit`. Do not extract on altitude alone.
- Skyburns Loot and Economy: push wall/lock/turret levels into `UHomeRaidSubsystem::SetDefenseLevel`.
- Skyburns World: keep Homestead and Ashwake maps assigned to the raid/home game modes.
- Skyburns Gameplay Combat: honor `bSafeZone` inside `ApplyZonedDamage`.
