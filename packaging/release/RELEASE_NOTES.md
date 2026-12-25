Dragon Ball - Final Bout Recompiled: the first release, for macOS (Apple Silicon), Windows x64 and Linux x64.

**No game code, no disc.** On the first start, choose your own Dragon Ball - Final Bout European disc (SLES-03735, CUE/BIN). The kit translates the game from it and builds it on your computer. Later starts go straight to the game.

[**How to install and play, in four steps**](https://github.com/BenGlut/DragonBallFinalBoutRecomp#play-in-four-steps)

## What is in 0.1.0

- **The game**: battles against the computer or a second player, tournament, Build-up, memory cards, music and voices, at the 50 pictures per second of the European disc.
- **A sharper picture**: higher internal resolution with OpenGL.
- **HD textures from your own disc**: a tool in the kit, `tools/assets/dbfb_hdpack.py`, makes a texture pack four times larger, in two passes (TwinPass HD). No picture is included in the download. [How to use it](https://github.com/BenGlut/DragonBallFinalBoutRecomp#hd-textures).
- **No BIOS to find**: the free OpenBIOS is included.

## What is tested

- **macOS (Apple Silicon)**: this kit was installed through its setup window and played: menus, one full fight, HD textures made with the tool, 50 pictures per second. Memory-card saves were checked with a build from the source.
- **Windows and Linux: nobody has played them yet.** The kits are built and checked automatically, without the game. Reports are welcome in the [issues](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues).
- Not tested yet: a whole tournament, the ending, the hidden characters and long sessions.

## What you need

- Your own European disc, as a CUE + BIN image. The Japanese and American versions are not supported.
- CMake, Ninja, a C/C++ compiler and Python 3.11 or newer (on macOS: `brew install cmake ninja python`; on Windows the setup offers to download them).
- About 3 minutes for the first build on an Apple Silicon Mac, once.

Thanks to [Gregware-p](https://github.com/Gregware-p), whose work on HD packs in [psxrecomp#1180](https://github.com/RetroPortingToolKit/psxrecomp/pull/1180) will help this game next.

This is an unofficial fan project. Keep the HD pack and the built game for yourself: they are made from your disc.
