# Changelog

[Home](README.md) · [Release files](packages/) · [Historical checksums](docs/PACKAGE_HISTORY.csv) · [Captures](docs/GALLERY.md)

This record covers **40 archived packages**. Dates below follow the UTC archive dates, which may differ from local play sessions. Each entry describes the design or changes in that build. Archived experiments are included to document the decisions that led to 22. Only the two current downloads are distributed here.

## Current release · 21 December 2026

### Final 22 — locked Soft preset

- Baked the 15 selected settings into the 32-bit Direct3D 9 renderer. Removed the live editor, meter display, preset switching, Scroll Lock bypass and keyboard polling. Kept automatic exposure metering.
- Compared with the 21.1 defaults, lamp span went from 70 to 65, flash rise from 240 to 280 ms, sun warmth from 75 to 40, sun reach from 100 to 105 and paint trim from 15 to 40. [Full table](docs/RENDERER.md).
- Kept native HUD drawing, contact fade, native glare and GRID's headlights. No simulated headlight projectors.
- Embedded the renderer in a single Windows installer. Added game-folder detection, profile checks, numbered backups, verification and restore. The profile update sets 1920 × 1080, 8× MSAA and gamma 0.9. It leaves already-matching profiles untouched.
- Preserves installed track and asset changes. Fresh installations do not receive the old asset packs.

### Cleanup 22 — separate utility

- Added a read-only preview and a checked list for moving old files to a sibling archive. Recognizes selected releases 17 through 22 and identifies older logs, INIs, sidecars, kits and backup folders.
- Protects the current DLL, active version's backup and shared runtime log names. Checks files before transfer and verifies hashes after each move. Undo refuses destination conflicts.

### Hotfix 21.1 — Shibuya and paint

- Reversed the experimental Shibuya lighting changes for recognized installs. Restored the local lighting backup and eight matching headlight flags, with checks for earlier copied projector textures. Added a separate verified sky rollback.
- Added daylight paint trim. The default was 15. The chosen 40 setting became permanent in 22. Nighttime paint and global sunlight stayed on their own paths.

### Final 21 — return to native AA

- Retired the optional 4K trial after jagged edges were reported. Returned to 1080p and native 8× MSAA. Introduced a timed rise for the exposure flash.
- Restored default HUD drawing after player names disappeared. Made panel fading optional. Removed the simulated projector pass to protect Le Mans.
- Added optional Detroit recovery for earlier track changes. Tested reusing the game's Le Mans light resource in Shibuya. The skyline washed out and 21.1 reversed this experiment.

## Soft profile and daylight · 20 December 2026

| Build | Changes and outcome |
| --- | --- |
| **Focus 20** | Added Sun Reach, allowed glare slightly above the top of the frame and tightened the warm halo. Added an optional 3840 × 2160 resolve trial with checks for actual back-buffer size. The 4K trial was retired in 21. |
| **Sun 19** | Reduced false flare sources on open circuits when facing away from the sun. Separated direct-light warmth from sky smoothing. Added a Donington Park camera-turn test. |
| **Native 18** | Offered high and fallback profiles for reflection faces, mirrors, visibility, LOD and SSR range. Tested sky processing, a vehicle-mounted beam pattern and native Shibuya overrides using local resources. These installer edits are historical. |
| **Feeder companion** | Separate experimental bridge for a community neural-rendering host. No neural model, feeder, ReShade distribution or vendor feature is bundled with Final 22. Compatibility and speed were not established. |
| **Light 17** | Removed artificial corner dimming, tested fading dark HUD fills, and added wide horizontal streaks from recognized emissive car materials. The later nameplate regression led to the panel fade being switched off. |
| **Light 16** | Started in Soft. Introduced native-resolution glare, warmer sun falloff around a white center, contact-volume edge fading and six live controls. |
| **Light 15** | Restored the native Ultra shadow combination, including the dynamic ambient occlusion flag. Added material-dependent reflection spread, world relief, foliage shading, normal enhancement and short streaks. Also tried optional mesh refinement. |
| **Light 14 — Sunburst** | Added adjustable solar intensity, sky search, exposure diagnostics and profile switching. Disabled extra AO and contact-shadow darkening by default following ghosting reports. The fallback search was later removed. |
| **Light 13** | Returned to graphics work following vehicle replacement crashes. Used matched draw data for sunlight, lens ghosts, surface shading, lamp highlights, sparks and smoke handling. Introduced versioned optics settings. |

## Asset experiments and lighting · 19 December 2026

| Build | Changes and outcome |
| --- | --- |
| **Real Cars 01** | Separate conversion experiment with 28 community exteriors mapped to 65 slots and six mesh levels. Reported instability ended the vehicle-swap work. Models are excluded. |
| **Garage 65, build 02** | A local viewer and in-place installer explored generated exterior panels aligned to original wheel positions. Existing vehicle physics remained the base. Excluded. |
| **Light 12.1** | Suppressed daytime and unclassified simulated beams. Scaled combined night projection to 40% of 12. Added an optional six-sample mist approximation, eased sharpening and saturation, and tested larger vehicle and scenery ranges. |
| **Light 12** | Revised overlap handling for multiple projected lights. Added a separate quality profile and a reversible night-flag experiment. Surface Studio tested compressed mip detail and selected 4096-pixel texture levels with memory budgets. The visual improvement was inconclusive. |
| **Light 11.7** | Reduced glare from cars facing the rear camera. Added separate rear and traffic controls while retaining the 11.6 color and exposure behavior. |
| **Light 11.6** | Reduced default vibrance from 72 to 30. Added separate smoothing for the headlight meter and vehicle-position diagnostics. Surface Studio explored texture and geometry changes. |
| **Light 11.5** | Added time-based exposure with separate sunlight and shade recovery, temporary highlight boost and an editable exposure INI. The status log began reporting peak projection draw counts. |

## Depth and emissive light · 18 December 2026

| Build | Changes and outcome |
| --- | --- |
| **Light 11.4** | Adjusted the automatic beam logic, cooled the grade and sharpened glare. Separated the motion-blur edit and its restore from the DLL update. |
| **Light 11.3** | Removed the camera-fixed fallback, grouped matching draws into vehicle poses, and tested night beams per car. Added glass highlights, sun glints and smoke-aware shading. |
| **Light 11.2** | Introduced an independent dual-cone projector, depth-based color bounce and revised material SSR. A fallback could turn with the chase camera, prompting 11.3. |
| **Light 11.1** | Matched 44 reflective shader variants for a material mask. Added bounded screen-space reflections, colored lamp halos and a boost for available native headlight draws. |
| **Light 11** | Added quarter-size bloom extraction, localized flare, streaks, nearby light bounce and an optional asset workshop. Introduced a softer lighting alternative. |
| **Light 10.2 — Dry Roads** | Disabled the added reflection layer in the dry preset and offered a restrained alternative following persistent wet-road and ghosting reports. |
| **Light 10.1 — Color Fix** | Separated the base color draw from the sampled-depth overlay so a failed overlay could leave the color image intact. |
| **Light 10** | Introduced a depth preview, screen-space occlusion and reflection tests, softer intersections on recognized particle shaders and a separate track-detail distance pass. |

## Native edits to runtime effects · 17 December 2026

| Build | Changes and outcome |
| --- | --- |
| **Light 09.1 — Vivid Plus** | Added the stronger Vivid Plus grade and maintained the earlier Vivid option for direct comparison. |
| **Light 09** | First local x86 D3D9 color wrapper. Added lightweight, natural and vivid modes, a bypass and diagnostic logging. |
| **Track Lighting Only** | Retried lighting at 16 race locations and five Haruna overrides while leaving the global shader pack alone. |
| **Phase 8 Recovery** | Supplied rollback and recovery for the startup failure reported after Sunlight 08. The game was reported to launch again after rollback. |
| **Sunlight 08** | Tried an engine-file lighting pass with 13 compiled pixel shader changes. Retired after the startup regression. |
| **Overhaul 07** | Extended lighting to tracks, route overrides and garages. Added 512 or 1024 reflection-face options and checked paint blocks across 65 vehicle codes. Matches depended on the installed assets. |
| **Front Panels 06** | Compared swing thresholds for two vehicle damage files, retaining detachment thresholds. |
| **Roads 05** | San Francisco surface experiment. Quality added 15 higher-resolution levels. Lite requested 16× filtering on compatible textures. The development machine was reported near 60 FPS. |
| **Bodywork 04** | Tuned existing deformation on the int and teg cars, adjusted paint parameters on four models and extended detail distances. The game retained its original collision and damage systems. |

## First passes · 16 December 2026

| Build | Changes and outcome |
| --- | --- |
| **Clear 03** | Tested disabling stock post-processing and blur to remove the lingering soft grade. Added a clearer hardware profile and an optional detail effect. |
| **Native 02** | Used GRID 2 as the color and lighting reference. Tuned daylight, Shibuya and the Le Mans time-of-day curve with native lighting data. |
| **Crisp 1080p Test 01** | Established the laptop baseline and collected reference files. Tested optional ReShade detail work before the later standalone renderer. |

The [package history](docs/PACKAGE_HISTORY.csv) records the filenames, archive dates, byte counts and SHA-256 values used to reconstruct this sequence. A digest identifies a historical file. It does not establish that the build ran successfully in a race.
