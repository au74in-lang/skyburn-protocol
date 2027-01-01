# Skyburns Gameplay

On-foot character, combat, input, camera, HUD, Haven services UI, homestead menus, and Skyburn brain hooks.

## What Play already does from C++

- WASD, Shift sprint, C or Ctrl crouch, Space jump, coyote 0.12 s, jump buffer 0.12 s
- Shift into low cover vaults. Jump still vaults when a ledge is in front
- Right mouse ADS in third person, V first person, X shoulder swap
- R reload (1.15 s), 1–6 and mouse wheel hotbar, Tab inventory, M planet map, Esc pause, F3 debug
- FOV default 103, pause menu FOV step 5, head bob default Low
- Top-center compass strip follows camera yaw on foot and ship yaw in the cockpit. North is world +Y.
- Minimap sits top right as a circle about 270 px across at 1080p. `bCircularMinimap` switches it back to a square.
- M opens the current planet map on foot. M or Esc closes it. In the ship, M does nothing. The star map stays separate.
- Cursor stays hidden in the world and appears only while a menu is open
- Hitscan guns and a projectile coil lance, recoil, spread, magazines
- Health locked at 100. A vest shows one plate slot per tier, fully plated when equipped. Plates do not regenerate. H uses an armor plate to repair one slot. HUD shows plates above the slim health bar, bottom left, and nothing when no vest is worn.
- Head 2.0, chest 1.0, limbs 0.6. Helmet scales headshots by 0.85
- Hotbar sits bottom right. Keys 1–2 select weapons. A rig unlocks gear slots 3–6.
- M opens an opaque planet map. Click a POI to set a waypoint. Middle mouse drops a pin. Persistent markers show meters only.
- World events announce on every planet. Live fights start on Ashwake and Homestead, never on Haven unless SkyburnStartEvent is used for a test.
- White body hitmarkers. Red headshot and kill markers
- Hit stop, camera shake, rumble
- Male and female frames share capsule and hitboxes
- Haven: casino tables open a scrip UI, Mira Quill, Orrin Bell, cosmetics vendor
- Homestead: E on a plot, confirm lose/gain, instant claim. Owned plot opens home tiers 1–4 and research
- Ashwake: Skyburns Gameplay attaches a Skyburn brain for patrol, hearing, search, cover, flank, downed crawl, alarm listen
- Other players never see enemy shield bars, tiers, rarity, or backpack contents

## Editor steps Austin still clicks

1. Add Third Person mannequins so `/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple` and `SKM_Quinn_Simple` exist. Female frame loads Quinn. Missing meshes stay as the default capsule.
2. Create `ABP_SkyburnProtocol` from `USkyburnProtocolAnimInstance` and the state machine listed in `ROADMAP.md`.
3. Optional input assets under `/Game/Input/`. If they are missing, C++ builds the mapping contexts at runtime, including R, Esc, mouse wheel, and arrow look.
4. Optional tables:
   - `/Game/Data/DT_Weapons` using `SkyburnProtocolItemRow` for damage and magazine overrides
   - `/Game/Data/DT_CasinoPayouts` using `FSkyburnProtocolCasinoPayoutRow` (`GameId`, payouts). Missing tables use the version-3-stable defaults in C++
5. MetaSounds: add `MS_Reload_T0_V1` through `V3` if reload audio should play. Missing sounds stay silent.
6. Niagara muzzle path is unchanged: `/Game/FX/NS_Muzzle`.

## Contracts Skyburns Gameplay calls and does not rewrite

- Skyburns Loot and Economy: inventory, casino actors, homestead plots
- Skyburns Respawn and Raids: Skyburn pawns, vault terminals, respawn, death bags
- Skyburns Vehicles: ship enter
- Skyburns World: greybox, destructible props
- Skyburns Art: `USkyburnProtocolFXLibrary::SpawnFX`
- Shared: `ISkyburnProtocolInteractable`, `SkyburnProtocolConstants`, catalog

## Skyburn ownership

Skyburns Respawn and Raids still owns `ARaiderCharacter` and `ARaiderAIController`. Skyburns Gameplay attaches `USkyburnProtocolRaiderBrainComponent` at runtime on Ashwake and reports gunshot noise. A finishing shot on a downed Skyburn hides the pawn. If Skyburns Respawn and Raids later authors its own brain, remove the runtime attach in `ASkyburnProtocolGameMode::AttachRaiderBrains`.
