# Inside the Soft renderer

[Home](../README.md) · [Settings capture](../media/soft-preset.png) · [Source](../src/renderer/Source/)

The GRID 2 influence is strongest in the transition from shade to sunlight, the rim of light on paint and the way bright points stretch across the lens. The effect is implemented for the original 32-bit Direct3D 9 game. It does not require files from GRID 2.

## Locked controls

These correspond to the final tuning session in 21.1. The values are compiled into [exposure.h](../src/renderer/Source/exposure.h) and the native HUD exclusion in [depth.h](../src/renderer/Source/depth.h). Values without units are internal controls.

| Control | Final 22 | Effect |
| --- | ---: | --- |
| Glare resolution | Native | Requests a full-resolution glare field |
| Sun gold | 100 | Warm spectrum around the brightest core |
| Sun power | 210 | Solar effect strength before Soft scaling |
| Lens | 155 | Flare and lens response |
| Streaks | 135 | Narrow highlights around intense sources |
| Contact fade | On | Feathers edges on matched contact draws |
| Panel fade | Off | Preserves stock race panels and nameplates |
| Lamp span | 65 | Contribution of wide lamp streaks |
| SSR range | 4000 | Depth-unit limit on the reflection shader |
| Grass range | 400 | Range control for recognized grass shaders |
| Flash rise | 280 ms | Time to ramp up a triggered pulse |
| Sun warmth | 40 | Warmth on matched direct-light surfaces |
| Sky smooth | 100 | Day-sky filtering |
| Sun reach | 105 | Response near the top of the view |
| Paint trim | 40 | Limits overbright daytime body highlights |

The renderer starts in mode 5 and profile 2 (Soft). Its sun and shade response constants are 810 and 1280 ms. Vibrance is 30. The installer separately sets the game's gamma to 0.9. The renderer does not apply gamma 0.9 again.

## Frame processing

1. **Forward the game calls.** [light.c](../src/renderer/Source/light.c) and [generate.py](../src/renderer/Source/generate.py) wrap the D3D9 interface, device and swap chain. The renderer uses the system runtime by default. A previously configured local bridge can still be honored.
2. **Identify the scene.** Shader signatures identify compatible paint, windows, lamps, foliage, sky and depth sources. Some material draws are replayed into a separate mask. Shader changes in other mods can prevent a match.
3. **Resolve the frame.** A back-buffer-sized texture gives the post-processing pass a sampled scene. Native MSAA is requested through GRID. Resolving one frame does not imply every game surface uses 8× samples.
4. **Meter the light.** [Grade.hlsl](../src/renderer/Source/Grade.hlsl) samples 192 points with center weighting. Two alternating 2 × 1 floating-point textures keep exposure, flash timing and sun visibility. The history stores those scalars rather than whole previous frames. The shader keeps exposure recovery separate from the transient flare.
5. **Shape highlights.** The glare pass requests three native-size targets and can fall back to half or quarter size if allocation fails. Sun direction comes from matched scene draws. Night detection suppresses the added solar effect. Bright paint receives selective highlight protection where the mask is available.
6. **Layer material effects.** Reflections use visible depth and material weights. Confidence drops near the screen edges and range limit. The indirect-light pass samples nearby visible color and depth. Smoke opacity attenuates compatible passes. Unrecognized particles can still expose silhouettes.
7. **Finish the frame.** The wrapper restores render state and passes presentation back to the game. The removed editor has no keyboard polling. Device resets release temporary resources. Idle cleanup releases selected effect surfaces when geometry activity stops.

## Reading the legacy log

| Message | Meaning |
| --- | --- |
| `GRID 22 LOCKED` | The final wrapper reported a frame. |
| `Native glare.` | Requested glare size was available on that frame. |
| `Half depth source.` | GRID supplied a reduced depth source. Native glare can still be active. |
| `Material SSR active.` | A compatible depth and material path was selected. |
| `SSGI drawn.` | The indirect-light pass issued its draw. |
| `Smoke mask drawn.` | Recognized smoke contributed to the mask. |
| `Compact lens.` or `Compact SSR.` | A shorter shader permutation was selected. |

A status message confirms the selected code path. It cannot establish visual correctness or GPU cost. Off-screen geometry, hidden light sources and missing shader signatures limit what screen-space effects can reproduce. The extra AO and contact-shadow strengths are zero. Contact fade remains enabled independently.
