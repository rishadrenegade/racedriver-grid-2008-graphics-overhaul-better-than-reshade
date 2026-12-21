# Build and verification

[Home](../README.md) · [Source](../src/) · [Checksums](../packages/SHA256SUMS.txt)

## Player downloads

Use the original ZIPs in [packages](../packages/). The renderer ZIP contains the installer with its embedded DLL and matching source. The optional cleaner has a separate Windows executable. Both are unsigned. A source checkout is for developers.

## Native renderer

Run from the repository root in a Linux toolchain with Python 3.9+, GCC supporting freestanding 32-bit x86, GNU assembler and GNU ld with i386pe support.

```sh
sh src/renderer/Source/build.sh
sha256sum src/renderer/d3d9.dll
```

The generator uses methods.json to create the forwarding code and embeds the HLSL as a C string. The build constructs its import library from named system functions. The output must be a PE32 x86 DLL. The release build produced `de141a0b264b28165595c4f23e46a691d1f6b8b46875b8f0a4bac91a70b6ecc5`. Compiler and linker versions can change that digest.

## Windows tools

Use Roslyn targeting .NET Framework 4.7.2, with mscorlib, System, System.Core, System.Xml, System.Drawing and System.Windows.Forms references. [Setup/build.sh](../src/renderer/Setup/build.sh) accepts an absolute path in `CSC` to an executable compiler wrapper with framework references. It rebuilds the renderer, writes its digest to Payload.cs, then embeds the DLL as GRID22.Renderer in the executable.

```sh
CSC=/absolute/path/to/csc sh src/renderer/Setup/build.sh
```

For the cleaner, use a Visual Studio developer command prompt at the repository root.

```bat
csc /target:winexe /platform:anycpu /optimize+ /out:GRID_Cleanup.exe /r:System.dll,System.Core.dll,System.Drawing.dll,System.Windows.Forms.dll src\cleanup\*.cs
```

The cleaner uses a catalog of exact historical hashes. A newly compiled custom renderer may be unrecognized. Keep release packages immutable and update the catalog only after verifying the new build.

## Tests

```sh
python3 tests/verify.py
python3 tests/test_framecost.py
node tests/gallery.js
sh tests/run.sh
```

The first two commands use the Python standard library. Node.js runs the gallery control test with a simulated DOM. The shell suite also needs the renderer build tools, libshaderc.so.1, libEGL.so.1, libGLESv2.so.2 and Mesa software rendering. It builds in a temporary directory, tests the locked constants and material register restoration, checks translated shader variants, and exercises paint and exposure behavior on synthetic inputs. The C test programs simulate selected Direct3D calls. The shader translation uses different API bindings than the native ps_3_0 runtime.

[Archived installer](../performance/installer-tests.txt) and [cleaner](../performance/cleanup-tests.txt) results came from simulated game trees. Original game assets and earlier private fixture sets are deliberately excluded. These checks do not test Windows GUI presentation, an actual race, arbitrary drivers or the full GPU workload.

## Manual release checks

- Record game edition, driver, GPU and other graphics mods. Test a clean install and upgrade from 21.1. Verify the active DLL and game profile.
- Inspect a full-grid start, smoke, the Shibuya skyline and a camera turn at Donington. Try Detroit loading. Check Le Mans lamp projection and over-car text. Record failures, including whether the same race loads without the mod.
- Run the [performance protocol](../performance/README.md). Save race-only screenshots using the same car, track, replay timestamp, lens and displayed settings.
- Restore the test copy and compare changed files against their starting hashes. For the cleaner, test one archive and undo cycle before any renderer rollback.
