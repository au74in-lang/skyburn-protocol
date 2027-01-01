# Planet look presets

Canonical numbers live in `USkyburnProtocolLookLibrary` and `Content/Art/Python/skyburnprotocol_postprocess.py`. Runtime Play applies them through `USkyburnProtocolLookSubsystem` on an unbound volume tagged `SkyburnProtocolArtLook`, priority 10.

World owns lighting volumes and sun placement. Art owns the grade.

## Shared filmic base

- Tone curve amount 1
- Histogram auto exposure
- Standard bloom, restrained intensity
- Motion blur off
- Subtle vignette and film grain
- Chromatic aberration optional (`dw.Look.ChromaticAberration`, default on, low intensity)

## Haven

Bright and welcoming. Exposure bias stays near zero and max brightness is clamped so white hulls and sky do not blow out.

- LUT: `/Game/Art/LUTs/T_LUT_Haven`
- White temp 6650 K
- Bloom 0.28, threshold 1.25
- Grain 0.045, vignette 0.20

## Ashwake

Hazy, scorched, hostile. Lower exposure, warmer dirt grade, stronger AO and grain.

- LUT: `/Game/Art/LUTs/T_LUT_Ashwake`
- White temp 5100 K
- Bloom 0.36, threshold 1.05
- Grain 0.11, vignette 0.32

## Homestead

Green and open. Slight green gain, lighter vignette, readable sky.

- LUT: `/Game/Art/LUTs/T_LUT_Homestead`
- White temp 6400 K
- Bloom 0.30, threshold 1.20
- Grain 0.055, vignette 0.18

LUT files are 16³ strips, 256×16, stored as `Content/Art/LUTs/T_LUT_*.png`. Import them with the Art Python bootstrap. Missing LUTs skip grading and keep the vector grade.
