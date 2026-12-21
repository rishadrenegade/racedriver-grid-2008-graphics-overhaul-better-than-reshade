# Installation and recovery

[Home](../README.md) · [Renderer guide](RENDERER.md) · [Releases](../CHANGELOG.md)

## Before installing

Use a working Windows PC copy of Race Driver GRID (2008), with the original 32-bit Direct3D 9 game. The unsigned installers target .NET Framework 4.7.2 or later. The renderer expects Windows D3D9 and D3DCompiler_47. Use offline. The included installers work without downloading dependencies from a third-party server.

1. Launch the game once, save your graphics preferences, then exit the game, launcher and any external graphics host.
2. Download [the Final 22 installer](../packages/GRID_Final_22.zip). In PowerShell, `Get-FileHash .\GRID_Final_22.zip -Algorithm SHA256` prints its checksum. Compare with [the manifest](../packages/SHA256SUMS.txt).
3. Extract into a writable folder outside the game. Open `GRID_Final_22.exe`. Browse to `Grid.exe` if necessary. Check the proposed path carefully if you have multiple copies.
4. Click **Back up & install**. After the installer reports success, select **Verify**. Launch the game normally and enter a race.

A working 21.1 setup can be upgraded directly. A clean copy with a supported profile also works. The installer recognizes specific earlier builds by checksum. A third-party graphics wrapper or rebuilt DLL can be rejected.

## What changes on disk

| Location | Behavior |
| --- | --- |
| Game folder, `d3d9.dll` | Adds the local renderer or replaces a recognized build. Unknown DLLs are left alone. |
| `hardwaresettings/hardware_settings_config.xml` | Updates supported version 39 settings in the game folder and under Documents/Codemasters/GRID, wherever present. |
| `GRIDFinal22_Backup/Install-000001` and later numbered folders | Stores originals and checksums for changed files. Running again on an identical setup creates no extra restore point. |
| `GRIDLight17.log` | Last renderer status, written during play. It retains its legacy name. |
| `GRIDLight17-compiler.log` | Shader diagnostic output when available. |

Check for **GRID 22 LOCKED** in the status log during a race. Entering a menu can change the last status. **Verify** checks installed files, not pixels or frame rate.

The installer selects 1920 × 1080, 8× MSAA and gamma 0.9. When switching AA it uses the 8× scene and back-buffer values, 4× minimap and zero for the other listed reflection and mirror AA entries where present. An existing matching 8× layout is preserved. VSync, refresh rate, audio, vehicle settings, track files and shadow quality are left as found. The game can change settings after installation.

## Optional cleanup

Run [GRID_Cleanup.exe from its own archive](../packages/GRID_Cleanup_22.zip) with the game and other installers closed. **Scan** previews recognized logs, old settings, backup files and release folders. Uncheck items to keep. **Archive selected** moves the rest into a sibling directory named after the game folder with the suffix ` - Mod archive`. It keeps the original relative paths and an index. This tidies the installation without freeing disk space.

The cleaner keeps the current renderer and its backup, both legacy-named runtime logs and bridge components. On 22 it can archive `GRIDOptics17.ini`. Versions 17–21.1 still use that file. Keep the archive and restore it before downgrading.

## Restore in this order

1. Exit the game and all installers. If you used Cleanup, select **Undo last cleanup** for each batch you need to return.
2. Open `GRID_Final_22.exe`, choose the same game folder and click **Restore**. Repeat only if you made multiple installs that changed files.
3. Confirm the game loads. Restore any older mod separately using that version's own backups.

Restore preserves later edits. If GRID rewrote a profile, check the resolution, gamma and AA manually afterward. Keep both versions if the cleaner reports a file conflict.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| No visible effect | Verify the selected game path and the log header. Check for a compiler error, a missing runtime or unsupported draw signatures. Insert and Scroll Lock have no effect in 22. |
| Soft image or jagged lines | Check native 1080p and 8× MSAA again after changing game presets. If the stock blur is active, try disabling Motion Blur in GRID. |
| Missing car shadows | Try the game's Ultra Shadows setting. An earlier tester restored the under-car shadows this way. Recheck AA afterward. |
| Missing reflections or glints | Check the race log for depth, material and sky matches. Off-screen objects cannot appear in SSR. Some shader variants have no matching signature. |
| White Shibuya skyline | Check whether the experimental 21 track edits remain. Use their original backup to undo them. Final 22 does not repair a modified database or sky file. |
| Detroit fails to load | Restore the most recent track edits separately and compare with an unmodified track. The 22 installer does not install a Detroit repair. |
| Startup failure | Restore 22. If setup is unavailable, move only the identified mod DLL beside Grid.exe into a safe folder outside the game and keep the originals. Never change Windows system DLLs. |

Use a screenshot of the game window alone for support. Include the build, track, time of day, camera, other mods, and exact steps.
