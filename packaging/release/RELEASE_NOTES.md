Dragon Ball - Final Bout Recompiled, for macOS (Apple Silicon), Windows x64 and Linux x64.

**No game code, no disc.** On the first start, choose your own Dragon Ball - Final Bout European disc (SLES-03735, CUE/BIN). The kit translates the game from it and builds it on your computer. Later starts go straight to the game.

[**How to install and play, in four steps**](https://github.com/BenGlut/DragonBallFinalBoutRecomp#play-in-four-steps)

## New in 0.2.0

- **HD textures in one click.** Turn on **HD Textures (from your disc)** in the launcher's **Mods** page. The pack is made from your disc, once, with a progress bar and a **Cancel** button. [More about it](https://github.com/BenGlut/DragonBallFinalBoutRecomp#hd-textures).
- **Damaged drawings are left out.** Some graphics cards return noise or stripes without an error. Every drawing that comes back from the AI pass is compared with the original, and a damaged one keeps the clean-up pass.
- **Your own packs are safe.** The pack made from your disc has its own folder. A pack that you changed, or that someone else made, is never touched, and you can still choose it in **HD Texture Packs**.
- **New name: DualPass HD.** Version 0.1.0 called the method TwinPass HD. It is the same method, and it makes the same pictures.

The game itself plays as in 0.1.0.

## If you have 0.1.0

Unzip 0.2.0 in a new folder and build the game again. Copy `build-release/saves` from the old folder to keep your memory cards, and `build-release/mods/texture-packs` to keep an HD pack that you already made: when you turn the new switch on, the pack is checked and moved to its new folder, `SLES-03735-dualpass`, in about a minute. A pack that you changed, or that someone else made, is not touched.

## What was tested, and where

| | macOS (Apple Silicon) | Windows x64 | Linux x64 |
|---|---|---|---|
| The kit is built, and its contents checked | TO CHECK | TO CHECK | TO CHECK |
| The HD tool, on made-up pictures | TO CHECK | TO CHECK | TO CHECK |
| The HD switch, with a real disc | TO CHECK | **No** | **No** |
| A fight with the HD textures | TO CHECK | **No** | **No** |

Reports from Windows and Linux are welcome in the [issues](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues).

## Known limits

- HD textures need OpenGL and an internal resolution of 4x or more. The pack takes about 610 MB.
- A save state made without the HD pack shows the original textures until the next screen loads.
- The check for damaged drawings was tried with made-up damage, not with a graphics card that really has the fault. A very small damaged spot can get through.
- A fight draws 25 new pictures per second, as on the PlayStation, and shows each twice.
- The picture is 4:3.
- Not tested yet: a whole tournament, the ending, the hidden characters and long sessions.

## What you need

- Your own European disc, as a CUE + BIN image. The Japanese and American versions are not supported.
- CMake, Ninja, a C/C++ compiler and Python 3.11 or newer (on macOS: `brew install cmake ninja python`; on Windows the setup offers to download them).
- For the second HD pass: a graphics card with Vulkan or Metal, and a download of about 50 MB, once.

The switch comes from Micro Machines V3 Recompiled. Thanks to [Gregware-p](https://github.com/Gregware-p), who found and fixed the fault that made it hang on Windows, then reported damaged pictures from a graphics card and a wrong pack folder. Both are corrected here.

This is an unofficial fan project. Keep the HD pack and the built game for yourself: they are made from your disc.
