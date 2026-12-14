# Oregon Trail II · 0.2.0

An unofficial Apple Silicon and Windows x64 port for the 1995 MECC Oregon Trail II version 1.2 hybrid CD. Adapted from the [Yukon Trail runtime](https://github.com/vanseters/YukonTrail). Both builds execute the original OTII16 program and SNDLIB16 library in a local Win16 interpreter. The releases contain no CD files. No Windows installation or Wine is needed on Mac.

## Updating from 0.1.0

Quit the old app and open the new one. Keep your original CD image handy for a one-time import of the movies (about 86 MiB). If prompted, choose the CUE again. The upgrade keeps your saves, registration and speed setting and enables video. Choose **Load Game** to continue an existing trip.

## Movies

River crossings play inside the journal. For animated travel-map insets, choose **Game → Simulation Speed → Slow**. The game can use still pictures at higher speeds. The built-in decoder handles Cinepak, Microsoft RLE8 and the movies’ PCM audio. No external media player or codec pack is required.

The CD defaults to the brief startup clip 100. To see the optional two-minute demo, quit the game and set `intromovieID=101` in the `[game]` section of `OREGONII.INI`. Restore `intromovieID=100` for normal startup. To turn off movies, set `vfw=off`.

## First trip

1. Open **Oregon Trail II.app** on Apple Silicon or **Oregon Trail II.exe** on Windows 10/11 x64. The Mac application is ad hoc signed. The Windows executable is unsigned.
2. Keep **OREGON2.CUE** and **OREGON2.BIN** together. If the app doesn't find the disc, choose the CUE in the first-run window. An uncompressed ISO of the same data track also works. Allow about 350 MiB of free space. Only use a trusted copy of the original disc.
3. At the game's original registration prompt enter a name and organization. A nickname and Home work. The game stores these locally. Wait through the MECC logo, then select **New Game**.
4. Give the party leader a name, choose the other journal entries and select **Travel the Trail!** In town, remember to buy draft animals at the livery as well as supplies. Once you join a wagon train, use **File → Save Game**.

Use the mouse to play. In long drop-down lists click the arrow rows to page through the choices. Press F11 or Alt+Enter to toggle fullscreen.

## Files and saves

| Platform | Data folder |
| --- | --- |
| macOS | `~/Library/Application Support/MECC/Oregon Trail II/` |
| Windows | `%APPDATA%\MECC\Oregon Trail II\` |

Inside that folder, look in `C/MECC/OTII/` for **.OT2** saves and **OREGONII.INI**. Copy your saves before reinstalling or resetting data. The diagnostic log is `otii.log`. Original disc files remain unchanged.

## Tested and outstanding

The Apple Silicon build was tested with the 1.2 disc, including registration, creating a party, buying supplies and oxen, joining a wagon train, saving, reloading and reaching Blue River. Headless testing captured non-silent 22,050 Hz audio. The live Mac window reached the title screen. Windows was cross-compiled and inspected, but has not been played on Windows.

The decoder produced the same pixel values as FFmpeg for all 8,701 frames across the 104 movies on the test disc. Tests covered a Blue River crossing, map insets at Slow speed, the startup demo and reloading a pre-upgrade save. Movie audio was tested with a simulated output device.

This is an early build. The separate CD audio tracks are not imported. Some Win16 behavior is approximate, including cursor and keyboard handling, popup menus, clipboard and text rendering. The whole route, minigames, help and every event have not been verified. Save regularly in separate slots.

## Build from source

Requires CMake, Git and a C++17 toolchain. CMake downloads SDL 2.30.9 and FreeType 2.13.3. With CMake 4 use the policy setting shown below.

### Mac

```sh
cmake -S . -B out -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build out --config Release --parallel
```

### Windows with Visual Studio 2022

```powershell
cmake -S . -B out -G "Visual Studio 17 2022" -A x64 -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build out --config Release --parallel
```

The 0.2.0 Windows build used Zig 0.13 targeting x86_64-windows-gnu with the SDL MinGW static libraries. The Visual Studio recipe is an alternative build path.

## Testing

The timed input scripts in `tests/` use the original 640×480 coordinates. Run the following from the source directory after building on a Mac. Use a new test folder and leave normal player data separate. Timings may need adjustment on slower machines.

```sh
game=out/OregonTrailII.app/Contents/MacOS/OregonTrailII
mkdir -p out/check/frames
"$game" --headless --data out/check/data --import "../Oregon Trail II/OREGON2.CUE" --script tests/register.txt --max-ms 3000
"$game" --headless --data out/check/data --timescale 8 --script tests/trip.txt --max-ms 125000 --frames out/check/frames --frame-every 3000
"$game" --headless --data out/check/data --timescale 8 --script tests/load.txt --max-ms 32000 --frames out/check/frames
```

Look for `TESTTRIP.OT2` inside the test data and a final PPM frame showing Blue River at five miles. No game resources or saves are included with the source.

For a river crossing, use `tests/river.txt` in place of `tests/load.txt` with `--max-ms 54000`. Look for the AVI filename and frame count in the log. The party’s outcome depends on game conditions.

To exercise every video packet independently after the test import, run

```sh
c++ -O2 -std=c++17 src/avi.cpp tests/avi_test.cpp -o out/avi_test
out/avi_test out/check/data/C/MECC/OTII/AVI
```

## Credits

The runtime derives from the GPLv3 YukonTrail project. See LICENSE for the runtime, fonts/LICENSE-OFL.txt for the bundled fonts and notices/ for SDL and FreeType. Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved. Oregon Trail II and its game content belong to their respective owners.
