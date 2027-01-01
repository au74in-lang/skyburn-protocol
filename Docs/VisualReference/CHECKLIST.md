# Visual target checklist

Original look only. Do not match another game's ships, characters, logos, or HUD.

## Identity

- Realistic, grounded, weathered retro-futurist sci-fi
- Readable at Rob Run distance: silhouettes, cover, and threats stay clear
- Full-size humans, never blobs
- Worn paint, dust in cavities, edge wear, no clean plastic sci-fi
- Large moon or planet in the sky when World places it

## Rendering

- Lumen GI and Lumen reflections
- Hardware ray tracing on High and Epic (RTX 5080 target)
- Virtual Shadow Maps with contact shadows on key lights
- Nanite on production meshes
- Scalability: Low, Medium, High, Epic
- SSR stays on as a reflection fallback
- Motion blur off

## Per-planet grade

Each unbound Post Process Volume covers filmic tone mapping, color grading LUT, bloom, AO, exposure, subtle vignette, film grain, and optional chromatic aberration.

- **Haven** — bright and welcoming, highlights held so the hub does not blow out
- **Ashwake** — hazy, scorched, and hostile
- **Homestead** — green and open

## Materials

- Opaque PBR master: albedo, normal, ORM, wear mask, dirt mask, emissive, decals
- Landscape auto-material: slope and height blend of rock, sand, grass, and mud
- Glass, hologram, ship paint with decals and panel lines
- Loot crates stay neutral. Rarity shows only after the crate is opened

## VFX

Soft GPU Niagara particles:

- Muzzle flash, impacts, shield hits, shield breaks
- Sparks, dust, smoke
- Engine exhaust and heat shimmer
- Atmospheric entry plasma, vapor trails, jump streak

Missing Niagara systems stay silent.

## Reference drops

Put original photos, original paintings, and licensed Fab/Quixel shots in this folder. Do not paste copyrighted game rips.
