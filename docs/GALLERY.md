# Visual development gallery

[Home](../README.md) · [Interactive viewer](../index.html) · [Final preset](RENDERER.md)

These are gameplay captures from development, grouped by the change under discussion. The early and later frames can differ in time, car, location, camera and weather. **No pair is a controlled stock-versus-Final-22 comparison.** Original single-screen captures are included at 1920 × 1080. Dual-screen captures retain only the 1024 × 576 game region. No desktop, chat panels, AI-generated scenes or simulated “after” filters are included.

## 01 · City daylight

| Before the wrapper | First color pass |
| --- | --- |
| ![City race before the local wrapper](../media/early-straight.webp) | ![Stronger blue sky and sunlight during Light 09 testing](../media/sunny-straight.webp) |

Look at the sky, the grandstand and the separation between bright paint and shaded asphalt. The earlier setup already had lighting edits.

## 02 · Night lighting

| Shibuya in the Light 11 period | Later lamp and projection test |
| --- | --- |
| ![Early Shibuya lamp response](../media/shibuya-earlier.png) | ![Lamp tests and smoke on a night corner](../media/shibuya-lights.webp) |

Colored lamp response and narrow streaks survived. The added beam projectors were later retired. [Earlier Shibuya](../media/night-early.webp) · [Road illumination study](../media/night-road.png) · [Smoke coverage](../media/smoke.png)

## 03 · Depth debugging

| Light 10 depth preview | Color restored in the 10.1 period |
| --- | --- |
| ![Depth diagnostic](../media/depth-preview.png) | ![Color and glossy road artifacts](../media/depth-color.png) |

The monochrome image is a depth diagnostic. The second frame illustrates the overly glossy road that prompted the Dry Roads revision.

## 04 · Sun and paint

| Earlier highlight response | Final selected settings in 21.1 |
| --- | --- |
| ![Bright yellow paint in sunlight](../media/sunlit-paint.webp) | ![Soft settings, 280 ms flash rise and paint trim 40](../media/soft-preset.png) |

The panel in the right image records the accepted tuning session. **It is absent from the released renderer.** The final DLL has been checked against these controls. This image predates the locked binary.

[Street detail](../media/street.png) · [Direct light](../media/daylight.png) · [Circuit contact shadows](../media/circuit.png) · [Earlier tuning overlay](../media/white-paint.png)

## 05 · Retired experiments

| Excessive rear-camera glare | Washed-out Shibuya trial |
| --- | --- |
| ![Overlapping custom headlights blowing out an opponent](../media/look-back.png) | ![White skyline during the native projection experiment](../media/shibuya-lighting-trial.png) |

These two regressions explain why Final 22 leaves vehicle projection to GRID. They are historical problem reports, not screenshots of the current release.

### Help capture a matched pair

Use a fixed replay timestamp, the same car and camera, the same 1080p output, the same game gamma and the same native graphics settings. Capture the game window as a lossless PNG. State which prior asset edits are installed. Repeat with only the wrapper changed. Submit both originals and the renderer status, with any personal information removed.
