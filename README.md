# Oregon Trail II

Play MECC’s 1995 Oregon Trail II on an Apple Silicon Mac or Windows PC. This unofficial port uses the game, pictures, sound and movies from your own CD.

**You need Oregon Trail II version 1.2.** The downloads include the player only. [Have a physical CD?](#preparing-your-cd)

| Download v0.2.0 | Requirements |
| --- | --- |
| **[Download for Mac](https://github.com/vanseters/OregonTrail2/releases/download/v0.2.0/OTII-Mac-arm64.zip)** | Apple Silicon (M-series), macOS 11 or later |
| **[Download for Windows](https://github.com/vanseters/OregonTrail2/releases/download/v0.2.0/OTII-Windows-x64.zip)** | Windows 10 or 11, x64 · **Experimental** · awaiting Windows playtesting |

Allow about 350 MiB of free space for the imported game, plus room for your disc image. Mac players don’t need Windows or Wine.

[Quick start](#quick-start) · [Troubleshooting](#troubleshooting) · [Save files](#save-files) · [Release history](CHANGELOG.md)

| Starting out in Independence | Choosing how to cross the Blue River |
| --- | --- |
| ![Independence journal with the Go into town option](docs/images/independence.png) | ![Blue River journal with options to check conditions, wait, ford or float](docs/images/river.png) |

## Quick start

1. **Unzip the download.** On Mac, double-click the ZIP and move **Oregon Trail II.app** to Applications. On Windows, right-click the ZIP, choose **Extract All**, then open the extracted folder.
2. **Launch Oregon Trail II.** On Windows, open **Oregon Trail II.exe**. If your computer shows a warning, see [First launch warnings](#first-launch-warnings).
3. **Import your game.** If you see the welcome screen, click **Choose CD image…** or drag your `OREGON2.CUE` onto the window. Keep `OREGON2.BIN` beside it. Wait for copying to finish. If the app finds your image automatically, it skips this step.
4. **Register locally.** Enter a nickname and an organization such as “Home”. The game stores these on your computer. Wait for the MECC logo to finish, then choose **New Game**.
5. **Start your trip.** Name your party leader, complete the journal and choose **Travel the Trail!** In town, buy supplies and visit the livery for draft animals before setting out. Once you join a wagon train, choose **File → Save Game**.

**Upgrading from 0.1.0?** Quit the old app and launch the new version. Choose your disc image again if prompted to import about 86 MiB of movies. Your registration, speed setting and saves carry over. Choose **Load Game** to continue.

## Preparing your CD

A disc image is a file containing a copy of the CD. If you already have a CUE/BIN pair or an uncompressed ISO of the version 1.2 data track, you can [start playing](#quick-start). A folder of files copied from the disc won’t work.

For a physical CD, use a computer with a CD drive. An external USB drive works too. You can make the image on one computer and transfer it to another.

### Windows

1. Insert the disc. In [AnyBurn](https://www.anyburn.com/tutorials/create-image-from-disc.htm), choose **Create image file from disc**.
2. Select your CD drive, choose **BIN/CUE** and save the image as `OREGON2` in a new folder.
3. Click **Create Now**. When copying finishes, keep both files together and select the small `.cue` file in Oregon Trail II. It tells the app where to find the larger `.bin`.

### Mac

If you use [Homebrew](https://brew.sh/), you can use [cdrdao](https://formulae.brew.sh/formula/cdrdao) to make a single BIN image. Insert the CD, open Terminal and run these commands in a new, empty folder.

```sh
brew install cdrdao
cdrdao scanbus
```

If the drive appears, replace `DEVICE` below with its address from the scan. [The read-cd command](https://manpages.debian.org/testing/cdrdao/cdrdao.1.en.html) reads the whole disc, so allow extra space for audio tracks.

```sh
cdrdao read-cd --device DEVICE --read-raw --datafile OREGON2.BIN OREGON2.toc
```

After a successful read, choose **OREGON2.BIN** directly in the app. Keep the TOC file with your backup. Drive support varies. If the scan finds no drive, try making the image on another computer.

## Controls and gameplay tips

- Use the mouse. In long lists, click the arrow rows to page through the choices.
- Press **F11** or **Alt+Enter** to switch between windowed and fullscreen play. On a Mac keyboard, try **Fn+F11** or **Option+Return**.
- Save in several slots, especially before river crossings. Choose **Load Game** on the title screen to resume.

## Movies and sound

River crossings play in the journal. For animated travel scenes on the map, choose **Game → Simulation Speed → Slow**. Faster settings can show still pictures. Movie sound works without a codec pack. The separate CD audio tracks aren’t imported.

<details>
<summary>Watch the optional two-minute demo or turn off movies</summary>

Quit the game and back up `OREGONII.INI` in your [save folder](#save-files). In the `[game]` section, set `intromovieID=101` for the demo or `intromovieID=100` for the short intro. Set `vfw=off` to disable movies.

</details>

## Save files

Quit the game first. Copy the full path below into the indicated window and press Return or Enter.

| Platform | How to open the save folder |
| --- | --- |
| Mac | In Finder, press **Shift+Command+G** and paste `~/Library/Application Support/MECC/Oregon Trail II/C/MECC/OTII/` |
| Windows | Press **Windows+R** and paste `%APPDATA%\MECC\Oregon Trail II\C\MECC\OTII\` |

**Back up a trip** by copying its `.OT2` file to a separate folder. Your preferences live in `OREGONII.INI`.

**Move a trip between computers** by importing your CD on the destination computer first. Quit both copies of the game, back up any existing saves, then copy the `.OT2` files into the destination save folder. Keep a separate copy of any same-named files. Reopen the game and choose **Load Game**.

## Troubleshooting

### First launch warnings

Use the [project release page](https://github.com/vanseters/OregonTrail2/releases/tag/v0.2.0) to check the download and its SHA-256 checksum. Only proceed if you trust the source. If your computer reports malware or a damaged file, stop and investigate.

- **Mac** — The app is ad hoc signed. If macOS can’t verify the developer, try opening the app once, then look in **System Settings → Privacy & Security** for **Open Anyway**. On older versions, look in **System Preferences → Security & Privacy → General**. See [Apple’s guide](https://support.apple.com/en-us/102445).
- **Windows** — The executable is unsigned, so [Microsoft Defender SmartScreen](https://learn.microsoft.com/windows/apps/package-and-deploy/smartscreen-reputation) may flag an unfamiliar app. Choose **More info** to check the filename. Only choose **Run anyway** if you’ve verified the download and trust it. Leave system protections enabled.

### Why does the app say “Could not open”?

For CUE/BIN images, check that both files are extracted into the same folder. Open the CUE in a text editor and compare the first `FILE` entry with the actual BIN filename. If you moved the image, copy both files together.

### Why does it ask for version 1.2 or report a missing file?

Check the edition of your CD and make sure the image contains the complete data track. If the drive reported a read error, make a fresh image. Other editions haven’t been verified.

### Do I need the CD every time?

No. Once the import finishes, the app uses its local copy. Keep your image for future upgrades or another computer.

### Why do I only see still pictures on the map?

Set the [simulation speed to Slow](#movies-and-sound). If upgrading, let the one-time movie import finish before loading a save.

## Known limitations

This is an early release. Mac testing covered outfitting a party, traveling, saving, reloading and a river crossing. The complete route, every event, minigames and help haven’t been verified. Some menus, keyboard shortcuts, cursor behavior, clipboard operations and text may differ from the original. The Windows build hasn’t been playtested on Windows.

## Report a bug

[Open a GitHub issue](https://github.com/vanseters/OregonTrail2/issues/new) with your operating system, port version, disc edition and image format. Describe the steps, what you expected and what happened. Include the exact error message if possible.

If you need the diagnostic log, copy `otii.log` **before reopening the game**. Each launch replaces it. Use the [save folder instructions](#save-files) with the shorter path below.

- Mac — `~/Library/Application Support/MECC/Oregon Trail II/`
- Windows — `%APPDATA%\MECC\Oregon Trail II\`

Remove personal names and paths before sharing log excerpts or screenshots. Please keep disc images, game files and saves out of public issues.

## Developers and credits

See [Building and testing](DEVELOPING.md) for build commands, test scripts and verification results.

This unofficial port derives from the [Yukon Trail runtime](https://github.com/vanseters/YukonTrail). See the [GPLv3 license](LICENSE), [font license](fonts/LICENSE-OFL.txt), [SDL notice](notices/SDL.txt) and [FreeType notice](notices/FreeType.txt). Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved. Oregon Trail II and its game content belong to their respective owners.
