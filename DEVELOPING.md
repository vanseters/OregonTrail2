# Building and testing Oregon Trail II

[Back to the player guide](README.md)

The runtime adapts the [Yukon Trail interpreter](https://github.com/vanseters/YukonTrail) to run the disc’s OTII16 program and SNDLIB16 library locally. The movie decoder handles Cinepak, Microsoft RLE8 and PCM audio.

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

The timed input scripts in `tests/` use the original 640×480 coordinates. Run the following from the source directory after building on a Mac. Replace the example CUE path with the path to your disc image. Use a new test folder and leave normal player data separate. Timings may need adjustment on slower machines.

```sh
game=out/OregonTrailII.app/Contents/MacOS/OregonTrailII
mkdir -p out/check/frames out/check/data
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

