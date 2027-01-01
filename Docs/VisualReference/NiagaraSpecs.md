# Niagara VFX specs

All systems use GPU sim and soft particles. Short lifetimes. Readable at third-person distance. No arcade bloom stacks.

Scaffolds are created at `/Game/VFX/NS_*` by `Content/Art/Python/skyburnprotocol_niagara.py`. Emitter graphs still need the Niagara editor. See `Docs/Teams/Art.md`.

Runtime: `USkyburnProtocolFXLibrary::SpawnFX` loads `/Game/FX/NS_*` first (existing contract), then `/Game/VFX/NS_*`. Extra effects use `SpawnNamedFX`. Missing systems stay silent.

| System | Lifetime | Notes |
| --- | --- | --- |
| `NS_Muzzle` | 0.06 s | Warm core, no lingering glow. Soft sprite. |
| `NS_Impact` | 0.25 s | Dust chip plus a few sparks. Match surface later. |
| `NS_ShieldHit` | 0.22 s | Brief hex ripple. Other players never see shield bar counts. |
| `NS_ShieldBreak` | 0.40 s | Stronger collapse, still short. |
| `NS_Sparks` | 0.35 s | Metal, glass, hull. Gravity on, bounce light. |
| `NS_Dust` | 0.70 s | Foot, land, vault, crate. Low opacity. |
| `NS_Smoke` | 1.80 s | Slow, soft, dies before it fills the alley. |
| `NS_EngineExhaust` | 0.45 s | Heat-tinted plume. Not a neon trail. |
| `NS_HeatShimmer` | 0.30 s | Refraction card behind exhaust. Subtle. |
| `NS_AtmosphericEntry` | 0.80 s | Plasma sheath. Warm, chase-cam readable. |
| `NS_VaporTrail` | 1.10 s | Thin wingtip / hard-turn vapor. |
| `NS_JumpStreak` | 0.35 s | Brief speed streak, then gone. |

## Shared emitter rules

1. Sim Target: GPU Compute.
2. Soft Particles: fade near geometry. Depth fade about 20–40 uu.
3. Local space off for world hits. Local space on for attached exhaust if Vehicles later attach a component.
4. No collision on muzzle. Light collision on sparks and debris only.
5. Scalability: Low cuts spawn counts. Epic keeps the full burst.
6. Materials: unlit or default lit translucent. Soft edges. Original sprites only.

## Suggested modules

Spawn Burst Instantaneous or Spawn Rate, Initialize Particle, Add Velocity, Gravity Force, Drag, Scale Color, Scale Sprite Size, Solve Forces, Sprite Renderer with soft particle enabled.
