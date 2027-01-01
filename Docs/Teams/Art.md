# Skyburns Art — manual editor steps

Skyburns Art owns look, materials, post process, VFX assets, and visual reference. Unreal Engine 5.9.

Code and scripts cannot finish Niagara emitter graphs or the final material lookdev pass. Follow these clicks after the C++ build.

## 1. Build and open

1. Build **SkyburnProtocolEditor** for Win64 Development Editor.
2. Open `SkyburnProtocol.uproject`.
3. Enable **Python Editor Script Plugin** if asked.

## 2. Run the Skyburns Art bootstrap

1. Run `Content/Python/skyburnprotocol_bootstrap.py` first if maps are missing.
2. **Tools → Execute Python Script**.
3. Choose `Content/Art/Python/skyburnprotocol_art.py`.
4. Watch the Output Log for `[Skyburn Protocol Art]` lines.

The script generates LUT PNGs, imports them, builds the master materials, scaffolds Niagara systems at `/Game/VFX`, applies planet Post Process Volumes, and sets Epic session CVars.

## 3. Confirm rendering

Project Settings → Engine → Rendering should already match `Config/DefaultEngine.ini`:

- Dynamic Global Illumination: Lumen
- Reflection Method: Lumen
- Hardware Ray Tracing: on
- Shadow Map Method: Virtual Shadow Maps
- Nanite: on
- Contact shadows: on

On the RTX 5080, set viewport scalability to **Epic**. For weaker PCs use **Low**, **Medium**, or **High**.

`Content/Art/Rendering/SkyburnProtocolScalability.ini` is the Skyburns Art preset file. `Config/` is a shared contract. Copy it to `Config/DefaultScalability.ini` only in a named contract PR. Until then, Play applies quality CVars from `USkyburnProtocolLookLibrary`.

Console:

- `dw.Look.ChromaticAberration 0` turns off the subtle fringe
- `r.SSR.Quality 3` keeps screen-space reflections as a fallback

## 4. Planet grade

After the Skyburns Art bootstrap, each map should have an unbound Post Process Volume labeled `PPV_SkyburnProtocolArt_Haven`, `_Homestead`, or `_Ashwake`.

- Haven: bright and welcoming, not blown out
- Ashwake: hazy, scorched, hostile
- Homestead: green and open

If a map was created later, run `Content/Art/Python/skyburnprotocol_postprocess.py`.

Skyburns World still owns sun, sky, fog, and lighting volumes. Do not add a second streaming or lighting system.

## 5. Materials

Open each master under `/Game/Materials` and confirm it compiles:

- `M_SkyburnProtocolPBR`
- `M_SkyburnProtocolLandscape`
- `M_SkyburnProtocolGlass`
- `M_SkyburnProtocolHologram`
- `M_SkyburnProtocolShipPaint`
- `M_SkyburnProtocolLootCrate`
- `M_SkyburnProtocolDecal`

Assign Megascans or original maps to `BaseColor`, `Normal`, and `ORM` on instances. Keep loot crates on `MI_LootCrateNeutral`. No rarity color until the crate is opened.

Skyburns World assigns `M_SkyburnProtocolLandscape` to the landscape.

## 6. Niagara emitter graphs

The Python scaffold creates empty or default Niagara systems. Finish each one in the Niagara editor:

1. Open `/Game/VFX/NS_Muzzle` (repeat for every system in `Docs/VisualReference/NiagaraSpecs.md`).
2. Add a GPU emitter. Set **Sim Target** to **GPU Compute Sim**.
3. Add a Sprite Renderer. Enable **Soft Particles**. Depth fade 20–40 uu.
4. Keep lifetimes short, as listed in the spec.
5. Save.

C++ `SpawnFX` loads `/Game/VFX/NS_Muzzle`, `NS_Dust`, `NS_Sparks`, `NS_Smoke`, and `NS_EngineExhaust` first. If those are missing, it falls back to `/Game/FX`. Missing systems stay silent.

## 7. LUT import check

`/Game/Art/LUTs/T_LUT_Haven`, `T_LUT_Ashwake`, and `T_LUT_Homestead` should be 256×16, sRGB off, no mips, Color Lookup Table group.

## 8. Play check

1. Play Haven. The hub should read bright without clipped whites.
2. Travel Homestead. Grade should go green and open.
3. Travel Ashwake. Grade should go hazy and scorched.
4. Fire, land, and break a crate. FX stay silent until Niagara graphs exist, then they spawn.
5. F3, `stat unit`, `stat gpu`. Stay near 16.67 ms on the target preset.
