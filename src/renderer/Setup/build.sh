#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh Source/build.sh
sum=$(sha256sum d3d9.dll | cut -d ' ' -f1)
printf 'public static partial class Final22 { const string New="%s"; }\n' "$sum" > Setup/Payload.cs
"${CSC:-csc}" -target:winexe -platform:anycpu -out:GRID_Final_22.exe -resource:d3d9.dll,GRID22.Renderer -r:System.Drawing.dll,System.Windows.Forms.dll Setup/*.cs
