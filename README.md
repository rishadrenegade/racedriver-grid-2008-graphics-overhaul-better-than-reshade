# Racedriver - GRID (2008) Graphics Overhaul (Better than Reshade)

**Final 22 · Windows PC · Direct3D 9 · 1920 × 1080 · Offline racing**

[**Download Final 22**](https://raw.githubusercontent.com/rishadrenegade/racedriver-grid-2008-graphics-overhaul-better-than-reshade/main/packages/GRID_Final_22.zip) · [Optional cleanup](https://raw.githubusercontent.com/rishadrenegade/racedriver-grid-2008-graphics-overhaul-better-than-reshade/main/packages/GRID_Cleanup_22.zip) · [Install and restore](docs/INSTALL.md) · [Screenshots](docs/GALLERY.md) · [Changelog](CHANGELOG.md) · [Performance](performance/README.md)

![A sunny city straight during the Light 09 development period](media/sunny-straight.webp)

*Development capture from the first Direct3D 9 color pass. [See the exact Soft preset selected for Final 22](media/soft-preset.png).*

This is a graphics mod for the original **Race Driver GRID (2008)**. **GRID 2** was the strongest visual influence. The aim was to keep the road legible at speed, give sunlit paint a warm edge, and let the light settle as you come out from under a bridge. At night, small light sources get a bright core and a narrow streak.

The renderer runs through a local `d3d9.dll`. It recognizes specific GRID shader draws and can use depth and material information from the game. There is no ReShade setup, shader-pack download, or live tuning panel. “Better than Reshade” is the project's title and the author's visual preference. No head-to-head performance advantage has been measured.

## Start a race

1. Run the game once and save its graphics options. Exit GRID and its launcher.
2. Extract [GRID_Final_22.zip](packages/GRID_Final_22.zip) outside the game folder. Open `GRID_Final_22.exe`.
3. Select the folder containing `Grid.exe`, `cars` and `tracks`. Choose **Back up & install** and then **Verify**.
4. Launch GRID normally. Keep the `GRIDFinal22_Backup` directory. The same installer has **Restore**.

Start with a working copy of the game or a supported earlier renderer. The installer has no dependency on earlier releases. The release preserves any asset or track edits already installed, so a fresh game may look different from the development screenshots.

> **Already using another d3d9.dll?** The installer stops on an unknown wrapper. Use the other mod's own restore process before installing. Leave Windows system files alone.

## What to look for

| Place to try | What Final 22 does |
| --- | --- |
| A sunny straight out of shadow | The exposure flash rises over 280 ms, then decays. Direct light has a warm shoulder and a pale center. |
| A street circuit with glass and paint | Recognized materials steer the spread and strength of screen-space reflections. The native reflection remains underneath. |
| Shibuya after dark | Emissive lamps and sparks receive localized glow. GRID handles the actual headlight beams. |
| Smoke crossing a car | A particle mask helps suppress screen-space effects through smoke when the necessary draws are present. |
| A crowded start | Original nameplates and race text remain. The optional panel eraser and live editor are gone. |

## From the archive

| Earlier city lighting | First wrapper color pass |
| --- | --- |
| ![Early city race with a Honda](media/early-straight.webp) | ![The warmer street and brighter grandstand in a later race](media/sunny-straight.webp) |

These are two different races. The comparison shows the project's direction, with different cars, light and camera positions. No matched stock-versus-Final-22 capture has been supplied. [Open the gallery](docs/GALLERY.md) for the night tests, discarded experiments and the accepted preset. An [interactive viewer](index.html) runs locally after downloading this repository.

## What ships

| Package | Purpose |
| --- | --- |
| [GRID_Final_22.zip](packages/GRID_Final_22.zip) | Self-contained installer, Soft renderer, display profile update, backup, verification, restore and source |
| [GRID_Cleanup_22.zip](packages/GRID_Cleanup_22.zip) | Optional utility to move recognized old versions into a reversible archive beside the game |
| [SHA256SUMS.txt](packages/SHA256SUMS.txt) | SHA-256 checksums of both release downloads |

Final 22 sets game gamma to **0.9** once and requests **8× MSAA** at **1080p**. GRID can rewrite these options. The mod does not force every internal texture, reflection or depth buffer to full resolution. The additional AO and contact-shadow darkening passes are off. Native shadows and native AO remain game settings.

**Scope.** This release contains the graphics renderer and display installer. Historical car conversions, damage tuning, 4K asset experiments, track replacements, modified databases and the optional neural-rendering bridge are excluded. No engine port, frame generation or game assets are bundled.

## Verification and support

- [Performance evidence and paired-run analyzer](performance/README.md) covers the RTX 3050 Laptop development machine. Final 22 has no verified FPS delta yet.
- [Technical guide and exact preset](docs/RENDERER.md) explains the rendering path and fallbacks.
- [Build and tests](docs/BUILD.md) covers the native renderer, installer and cleaner.
- [Release notes](RELEASE.md) and [40-entry history](CHANGELOG.md) distinguish shipped features from retired trials.
- [Report an issue](https://github.com/rishadrenegade/racedriver-grid-2008-graphics-overhaul-better-than-reshade/issues/new/choose) with the track, camera, game build and the latest `GRIDLight17.log`. Crop out personal information before uploading captures.

Unofficial community project by **rishadrenegade**. You need your own copy of the game. See [credits and distribution](NOTICE.md).
