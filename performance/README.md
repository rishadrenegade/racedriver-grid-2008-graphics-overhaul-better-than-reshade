# Performance and test evidence

[Home](../README.md) · [Observations CSV](observations.csv) · [Comparison script](../tools/framecost.py)

## In-game evidence

The development laptop used a **GeForce RTX 3050 Laptop GPU with 4 GB of VRAM, Core i5-11400H and 16 GB DDR4-3200**. The goal was 60 FPS at 1080p, with 40 FPS acceptable in heavier scenes. Those correspond to frame budgets of 16.67 and 25 ms.

| Stage | Evidence | Matched baseline | Measured performance hit |
| --- | --- | --- | --- |
| Roads 05 | Tester reported about 60 FPS | Missing | Unknown |
| Before Light 12 | Tester reported over 60 FPS | Missing | Unknown |
| Final 22 | Preset chosen visually in 21.1 | Missing | Unknown |

No recorded stock and Final 22 frame-time captures exist for the same replay. The reported rates come from different iterations. Subtracting them would not measure the renderer's cost. There is also no paired ReShade benchmark.

## Renderer status logs

| Original log | What the renderer reported |
| --- | --- |
| [Light 10](status/GRIDLight10.log) | Scroll Lock bypass was active. |
| [Light 11.3](status/GRIDLight113.log) | Four cars recognized in daylight, zero added beam draws, depth, SSGI and material SSR active. |
| [Light 11.5](status/GRIDLight115.log) | Daylight beam draws, meter active and peak counts. This preceded the stricter night gate. |
| [Light 11.6](status/GRIDLight116.log) | Metered beam counts, pose diagnostics, active SSGI, SSR and adaptation. |

These are status snapshots. They contain no frame-time column, GPU utilization or VRAM telemetry. Final 22 writes its current status to `GRIDLight17.log`. No Final 22 race log has been supplied.

## Run a paired benchmark

1. Use the same game build, assets, save, replay, camera, 1080p, 8× MSAA, gamma 0.9, native effects, power profile and GPU selection for both conditions. Record the driver and laptop wattage if known. Use identical VSync and cap settings. For uncapped cost, turn both off in each condition.
2. Capture an unmodified renderer first. On a clean game, match the display settings before installing. On a previously modified setup, explicitly record the baseline. Restoring 22 may bring back an earlier wrapper, which is not a stock baseline.
3. Warm up for one replay. Capture a 60-second section three times per condition, alternating the order of baseline and mod. Keep menus, load screens and camera cuts outside the sample. Repeat for a city straight, night Shibuya, a full-grid smoke event and an open circuit.
4. Export one comma-separated CSV per run, filtered to the game and one swap chain. Use an interval column in milliseconds, such as `MsBetweenPresents`, `FrameTime` or `frametime_ms`. Supply `--column` if yours has another name. Do not use cumulative timestamps or FPS.
5. Run the command below from the repository root with Python 3.9 or newer. Put raw files under `performance/local/`. The folder is ignored by Git. Review all reports for private data before sharing.

```sh
python tools/framecost.py --scene "Shibuya night, chase, 12 cars" --pair performance/local/base1.csv performance/local/mod1.csv --pair performance/local/base2.csv performance/local/mod2.csv --pair performance/local/base3.csv performance/local/mod3.csv > performance/local/shibuya.json
```

The script reports each run and the median of the paired deltas. Mean FPS is 1000 divided by mean frame time. The 1% low is 1000 divided by the mean of the slowest 1% of intervals, rounding the count up. P99 uses nearest rank. FPS lost is `100 × (1 − mod FPS / baseline FPS)`. A positive value indicates a loss. Added frame time is the mod mean minus the baseline mean. Inspect run duration and outliers before drawing conclusions.

## Engineering checks

- [Installer results](installer-tests.txt) and [cleanup results](cleanup-tests.txt) record 23 simulated scenarios each, including changed files and recovery.
- [Shader and preset checks](renderer-tests.txt) include a software exposure test at multiple frame intervals. The 60 FPS simulation reached peak flash at 283.3 ms with a 280 ms setting. The simulation supplies the frame rate. It does not measure one.
- Native glare uses three requested full-frame targets. At four bytes per pixel, those three targets alone would occupy roughly 23.7 MiB at 1080p, excluding alignment and other resources. Actual format and allocation can differ. Material draw replays, SSR, screen-space color gathering, native MSAA and post-processing also consume time and memory. No measured GPU memory figure is available.
