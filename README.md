# The Incredibles

[![Build Status]][actions] [![GC_US Progress]][treemap] [![GC_FR Progress]][treemap] [![GC_EU Progress]][treemap] [![GC_DE Progress]][treemap] [![GC_JP Progress]][treemap] [![GC_SEP13 Progress]][treemap] [![GC_SEP12 Progress]][treemap] [![GC_JUL19 Progress]][treemap] [![PS2_AUG10 Progress]][treemap] [![PS2_AUG05 Progress]][treemap] [![RenderWare Progress]][treemap] [![Dolphin Progress]][treemap] <!--[![Code Progress]][progress] [![Data Progress]][progress]--> [![Discord Badge]][discord]

[Build Status]: https://github.com/seilc/incredibles/actions/workflows/build.yml/badge.svg
[actions]: https://github.com/seilc/incredibles/actions/workflows/build.yml
[GC_US Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FGC_US.json
[GC_FR Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FGC_FR.json
[GC_EU Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FGC_EU.json
[GC_DE Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FGC_DE.json
[GC_JP Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FGC_JP.json
[GC_SEP13 Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FGC_SEP13.json
[GC_SEP12 Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FGC_SEP12.json
[GC_JUL19 Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FGC_JUL19.json
[PS2_AUG10 Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FPS2_AUG10.json
[PS2_AUG05 Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FPS2_AUG05.json
[RenderWare Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FRenderWare.json
[Dolphin Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Fincredibles%2FDolphin.json
[treemap]: https://seilc.github.io/incredibles/treemap.png
<!--
decomp.dev progress badges (hidden until the project is registered on decomp.dev)
See https://decomp.dev/api for an API overview.
-->
[Code Progress]: https://decomp.dev/seilc/incredibles.svg?mode=shield&measure=code&label=Code
[Data Progress]: https://decomp.dev/seilc/incredibles.svg?mode=shield&measure=data&label=Data
[progress]: https://decomp.dev/seilc/incredibles
[Discord Badge]: https://img.shields.io/discord/829152115322257436?color=%237289DA&logo=discord&logoColor=%23FFFFFF
[discord]: https://discord.gg/dVbGFdYU6A

A decompilation of *The Incredibles* for the GameCube and PlayStation 2. All of Heavy Iron's GameCube code is decompiled, the engine included. The PlayStation 2 code is still in progress. The repository builds 10 versions of the game, from 5 retail releases, a demo disc, and 4 prototypes. Each one matches its original executable.

The game runs on [EvilEngine](https://heavyironmodding.org/wiki/EvilEngine), Heavy Iron Studios' (unofficially named) game engine for the PlayStation 2, GameCube, and Xbox. Much of the engine code comes from the [Ratatouille prototype](https://github.com/seilc/rat) and [Rise of the Underminer](https://github.com/seilc/rotu) decompilations, since all three games share the engine. The game can also be built from [evilengine](https://github.com/seilc/evilengine), which merges the decompilations of the EvilEngine games into one source tree.

![Progress treemap][treemap]

This repository does **not** contain any game assets or assembly whatsoever. An existing copy of the game is required.

Code matched before October 23, 2026 was decompiled by hand by the contributors below. Since then, new code has been ported or decompiled with the help of an LLM, then reviewed and checked against the original binaries. Names, types, and the layout of the source may still be guesses where the binaries don't show them.

## Versions

Each version's name starts with its platform, `GC_` for the GameCube and `PS2_` for the PlayStation 2.

| Version | Disc ID | What it is |
| --- | --- | --- |
| `GC_US` | `GICE78` | Retail, USA |
| `GC_FR` | `GICF78`<br>`GICJ78` | Retail, France (*Les Indestructibles*)<br>[Prototype (Sep 20, 2004)](https://hiddenpalace.org/Disney-Pixar_The_Incredibles_(Sep_20,_2004_prototype)) |
| `GC_EU` | `GICP78` | Retail, Europe |
| `GC_DE` | `GICD78`<br>`GICH78` | Retail, Germany (*Die Unglaublichen*)<br>Retail, Netherlands |
| `GC_JP` | `GICJG9` | Retail, Japan (*Mr. Incredible*) |
| `GC_SEP13` | `GICJ78` | [Japanese demo disc, Build 302 (Sep 13, 2004)](https://hiddenpalace.org/Disney-Pixar_The_Incredibles_(Sep_13,_2004_TGS_demo)) |
| `GC_SEP12` | `GICE78` | [Prototype, USA, Build 300 (Sep 12, 2004)](https://hiddenpalace.org/Disney-Pixar_The_Incredibles_(Sep_12,_2004_prototype)) |
| `GC_JUL19` | `GICE78` | [Prototype, USA (Jul 19, 2004)](https://hiddenpalace.org/Disney-Pixar_The_Incredibles_(Jul_19,_2004_prototype)) |
| `PS2_AUG10` | `SLUS-20905` | Prototype, USA (Aug 10, 2004) |
| `PS2_AUG05` | `SLUS-20905` | Prototype, USA (Aug 5, 2004) |

## Dependencies

### Windows

On Windows, it's **highly recommended** to use native tooling. WSL or msys2 are **not** required.  
When running under WSL, [objdiff](#diffing) is unable to get filesystem notifications for automatic rebuilds.

- Install [Python](https://www.python.org/downloads/) and add it to `%PATH%`.
  - Also available from the [Windows Store](https://apps.microsoft.com/store/detail/python-311/9NRWMJP3717K).
- Download [ninja](https://github.com/ninja-build/ninja/releases) and add it to `%PATH%`.
  - Quick install via pip: `pip install ninja`

### macOS

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages):

  ```sh
  brew install ninja
  ```

- Install [wine-crossover](https://github.com/Gcenx/homebrew-wine):

  ```sh
  brew install --cask --no-quarantine gcenx/wine/wine-crossover
  ```

After OS upgrades, if macOS complains about `Wine Crossover.app` being unverified, you can unquarantine it using:

```sh
sudo xattr -rd com.apple.quarantine '/Applications/Wine Crossover.app'
```

### Linux

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages).
- For non-x86(_64) platforms: Install wine from your package manager.
  - For x86(_64), [wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

## Building

- Clone the repository:

  ```sh
  git clone https://github.com/seilc/incredibles.git
  ```

- For a GameCube version, use [Dolphin Emulator](https://dolphin-emu.org/) to extract your game to `orig/<VERSION>`, such as `orig/GC_US`.
  - To save space, the only necessary file is `sys/main.dol`. Any others can be deleted.
- For a PlayStation 2 version, copy `SLUS_209.05` from the disc to `orig/<VERSION>`, such as `orig/PS2_AUG10`.
- Configure:

  ```sh
  python configure.py              # USA
  python configure.py -v GC_JUL19  # Jul 19, 2004 prototype
  python configure.py -v PS2_AUG10 # Aug 10, 2004 PlayStation 2 prototype
  ```

  Leave out `-v` to get `GC_US`. Any version from the table above works.

- Build:

  ```sh
  ninja
  ```

  A GameCube executable is written to `build/<VERSION>/main.dol`. A PlayStation 2 build writes `build/<VERSION>/SLUS_209.05.elf` and `SLUS_209.05.rom`, the program as the console loads it. The match is checked on the `.rom` file.

## Running

To run a GameCube build, copy its executable over `sys/main.dol` in a full extracted copy of the disc, then open that file in Dolphin.

To run a PlayStation 2 build, start [PCSX2](https://pcsx2.net/) with the build and an image of the same version's disc. PCSX2 needs the build's full path:

```sh
pcsx2-qt -elf /path/to/incredibles/build/PS2_AUG10/SLUS_209.05.elf disc.iso
```

## Code style

Much of the code comes from the Ratatouille decompilation and keeps its layout, so some of it looks inconsistent on purpose.

Please don't run an auto-formatter over the C/C++ source. New code uses 4-space indents, puts function braces on their own line, and keeps control-statement braces on the same line.

## Diffing

Once the initial build succeeds, an `objdiff.json` should exist in the project root.

Download the latest release from [encounter/objdiff](https://github.com/encounter/objdiff). Under project settings, set `Project directory`. The configuration should be loaded automatically.

Select an object from the left sidebar to begin diffing. Changes to the project will rebuild automatically: changes to source files, headers, `configure.py`, `splits.txt` or `symbols.txt`.

![](assets/objdiff.png)

## Credits

**[bfbbdecomp/bfbb](https://github.com/bfbbdecomp/bfbb)** -
Code ported from it: engine code, types, and the Bink headers.

**[@seilc](https://github.com/seilc)** -
Starting the project, working on tools, decompilation.

**[@bluisblu](https://github.com/bluisblu)** -
Porting the project to decomp-toolkit.

**[@joeyballentine](https://github.com/joeyballentine)** -
Porting code from BFBB, decompilation.

**[@mattbruv](https://github.com/mattbruv)** -
The original project tracking website and inlineasm tool, decompilation.

**[@DarkRTA](https://github.com/DarkRTA)** -
Creating the formatting rules, improving the build process, decompilation.

**[@stravant](https://github.com/stravant)** -
Writing [documentation](https://github.com/bfbbdecomp/bfbb/blob/master/docs/WalkthroughAndTips.md).

**[@mkst](https://github.com/mkst)** ([conker](https://github.com/mkst/conker)) -
Continuous Integration for the original build.

**[@encounter](https://github.com/encounter)** -
Creating [decomp-toolkit](https://github.com/encounter/decomp-toolkit), [dtk-template](https://github.com/encounter/dtk-template), and [objdiff](https://github.com/encounter/objdiff).

And to [everyone else](https://github.com/seilc/incredibles/graphs/contributors) who has contributed to the project in any way.
