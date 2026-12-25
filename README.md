<h1 align="center">Dragon Ball - Final Bout Recompiled</h1>

<p align="center">
  <b>The 1997 PlayStation 3D fighter, running as a native program on your computer.</b><br>
  High resolution, HD textures made from <i>your own</i> disc, full speed, no BIOS needed.
</p>

<p align="center">
  <a href="https://github.com/BenGlut/DragonBallFinalBoutRecomp/releases"><img src="https://img.shields.io/badge/download-in%20preparation-f28c1e?style=for-the-badge" alt="Download: in preparation"></a>
  <a href="#build-it-in-three-steps"><img src="https://img.shields.io/badge/macOS-playable-2ea44f?style=for-the-badge&logo=apple&logoColor=white" alt="macOS: playable"></a>
  <a href="https://github.com/RetroPortingToolKit/psxrecomp"><img src="https://img.shields.io/badge/made%20with-psxrecomp-2f6fd6?style=for-the-badge" alt="Made with psxrecomp"></a>
</p>

<p align="center">
  <img src="docs/screenshots/fights.gif" alt="Four fights: Pan against Boo, Trunks against Gohan, young Goku against Cell, Vegeta against Piccolo" width="720">
</p>

<p align="center"><sub>Four fights, played by the computer on both sides. Captured from this port at 1280x960, with the HD textures.</sub></p>

> [!IMPORTANT]
> **You need your own copy of the game.** No game data is stored here: no code, no artwork file and no
> sound from the disc. The game is built on your computer from your disc image.

## Contents

- [What it looks like](#what-it-looks-like)
- [What works](#what-works)
- [Releases](#releases)
- [Build it in three steps](#build-it-in-three-steps)
- [Controls](#controls)
- [HD textures](#hd-textures)
- [Troubleshooting](#troubleshooting)
- For developers: [framework](#framework), [repository layout](#repository-layout)
- [Credits](#credits), [license](#license) and [legal](#legal)

## What it looks like

### The textures: original, then HD

<p align="center">
  <img src="docs/screenshots/hd-textures.gif" alt="The same fights with the original textures on the left and the HD textures on the right" width="640">
</p>

<p align="center"><sub>The same moments of the same fights. Left of the line: the original textures. Right: the HD pack.</sub></p>

### Leave it alone and it fights by itself

<p align="center">
  <img src="docs/screenshots/demo.gif" alt="The demonstration fight that starts after the opening movie: Goku against Pan" width="640">
</p>

<p align="center"><sub>Do not touch anything after the opening movie: the game plays this fight, Goku against Pan.<br>The words "GAME OVER" belong to the original game: it shows them over every demonstration.</sub></p>

### Screens

| | | |
|:---:|:---:|:---:|
| <img src="docs/screenshots/title.jpg" alt="The title screen"> | <img src="docs/screenshots/menu.jpg" alt="The main menu"> | <img src="docs/screenshots/character-select.jpg" alt="The character select screen"> |
| <img src="docs/screenshots/pan-boo.jpg" alt="Pan powers up in front of Boo"> | <img src="docs/screenshots/trunks-gohan.jpg" alt="Trunks fires an energy beam at Gohan"> | <img src="docs/screenshots/goku-cell.jpg" alt="Young Goku and Cell exchange energy attacks"> |

## What works

| | |
|---|---|
| **Battle** | Against the computer or a second player. The ten characters of the select screen were each seen in a fight |
| **Tournament** | Eight fighters, the bracket and the first fight |
| **Build-up** | Raise your own fighter; memory-card save and load |
| **Picture** | Higher internal resolution (tested at 1280x960), OpenGL, HD textures |
| **Speed** | The original 50 pictures per second of the European disc, measured in a fight, with and without the HD textures |
| **Sound** | Music, voices and effects; no gap in a 21,000-picture test session |
| **BIOS** | None to find: the free OpenBIOS is built in |

This is an **early version, tested on macOS (Apple Silicon) only**. A whole tournament, the ending, the
hidden characters and long sessions are not tested yet. [ROADMAP.md](ROADMAP.md) lists every check and what comes next.

## Releases

There is **no download yet**. The first release is in preparation: a kit for macOS, Windows and Linux that asks for
your disc on its first start and builds the game by itself. It will appear on the
**[releases page](https://github.com/BenGlut/DragonBallFinalBoutRecomp/releases)**. To be told, click **Watch**,
then **Custom**, then **Releases** at the top of this page.

Until then, the three steps below take a few minutes.

## Build it in three steps

### 1. Have your disc image ready

You need the **European (PAL) disc, SLES-03735**, as a **CUE + BIN** image:

```
Dragon Ball - Final Bout (Europe).cue
Dragon Ball - Final Bout (Europe).bin
```

To make one from your own disc, use [redumper](https://github.com/superg/redumper) with a CD drive. Keep the two files
side by side. The disc has a single track; the MD5 of the `.bin` is `89022642b1435d3e3193484449065a93`.

### 2. Install the build tools (once)

You need a C/C++ compiler, CMake, Ninja and **Python 3.11 or newer**. On macOS, with [Homebrew](https://brew.sh):

```bash
xcode-select --install
```

```bash
brew install cmake ninja python
```

### 3. Build and play

```bash
git clone --recursive https://github.com/BenGlut/DragonBallFinalBoutRecomp.git
```

```bash
cd DragonBallFinalBoutRecomp
```

```bash
python3 psxrecomp/tools/title.py build --project-root . --mode quick --cmake-arg=-DCMAKE_BUILD_TYPE=Release --jobs 3 --disc "/path/to/Dragon Ball - Final Bout (Europe).cue"
```

```bash
build/quick/Dragon_Ball_Final_Bout
```

The build takes about 3 minutes on an Apple Silicon Mac. In the launcher, choose your `.cue` file and press **Play**.
Your saves are in the `saves` folder of the repository.

## Controls

A controller works like the original pad. On the keyboard:

| Pad | Key | In a fight |
|:---:|:---:|---|
| D-pad left / right | ← / → | Walk |
| D-pad up / down | ↑ / ↓ | Jump / crouch |
| Square | `Z` | Punch |
| Circle | `S` | Kick |
| Triangle | `A` | Energy attack |
| Cross | `X` | Confirm in the menus |
| L1, R1, L2, R2 | `Q`, `W`, `E`, `R` | |
| Start | `Enter` | Skip the movie, open the menu |

Every key can be changed in the launcher's **Controller** page.

## HD textures

[`tools/assets/dbfb_hdpack.py`](tools/assets/dbfb_hdpack.py) reads the pictures on **your** disc and makes them four
times larger, in two passes:

1. **Clean-up.** The outlines of the drawing are rounded, without adding any new colour.
2. **AI.** [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) smooths the fighters and the arenas. It is optional, and
   downloaded once (about 50 MB).

```bash
python3 tools/assets/dbfb_hdpack.py "/path/to/Dragon Ball - Final Bout (Europe).cue" --out build/quick/mods/texture-packs/SLES-03735 --ai
```

It takes about 8 minutes on an Apple Silicon Mac and uses about 610 MB. Then, in the launcher, turn on
**HD Texture Packs** in the **Mods** page, and choose OpenGL and an internal resolution of 4x or more. The pack is game
data from your disc: keep it for yourself.

> [!NOTE]
> The pictures on this page were made with a newer version of the engine. The one this repository uses today loads the pack
> too, but keeps the original textures in part of a fight. The fixes are
> [proposed to psxrecomp](https://github.com/RetroPortingToolKit/psxrecomp/pulls?q=is%3Apr+author%3ABenGlut) and will come
> with the first release.

## Troubleshooting

<details>
<summary><b>The build does not accept my disc</b></summary>

The disc is checked against the European version, SLES-03735. Choose the `.cue` file, not the `.bin`, keep both in the same
folder and use an unmodified image. The Japanese and American versions are not supported.
</details>

<details>
<summary><b>The HD textures do not show</b></summary>

Check that **HD Texture Packs** is on in the **Mods** page, that the renderer is OpenGL, and that the pictures are in
`mods/texture-packs/SLES-03735/dbfb-texture-replacements`, beside the game. A save state made without the pack shows the
original textures until the next screen loads.
</details>

<details>
<summary><b>Still stuck?</b></summary>

[Open an issue](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues) with your system, the step where it stops and
the last lines shown in the terminal.
</details>

## Framework

The game's MIPS code is translated to C ahead of time by
[psxrecomp](https://github.com/RetroPortingToolKit/psxrecomp), then compiled for your computer: the main program and its six
overlays (menus, character select, fights, memory cards). Almost nothing is left to interpret: about 44 instructions per
picture. The launcher is [recomp-ui](https://github.com/RetroPortingToolKit/recomp-ui). [NOTES.md](NOTES.md) explains how the
disc, the overlays and the textures work.

## Repository layout

| Path | Contents |
|---|---|
| `title.toml`, `game.toml` | Title configuration: disc, recompiler, runtime |
| `seeds/`, `aot/overlays.json` | Function seeds and the list of overlays compiled ahead of time |
| `tools/assets/dbfb_hdpack.py` | Makes the HD texture pack from your disc |
| `packaging/` | Release recipe |
| `docs/screenshots/` | The pictures above |
| `psxrecomp/`, `recomp-ui/` | Framework submodules |
| [`NOTES.md`](NOTES.md), [`ROADMAP.md`](ROADMAP.md) | How the game works; what was tested and what comes next |

## Credits

- **[psxrecomp and recomp-ui](https://github.com/RetroPortingToolKit)**: the recompiler, the runtime and the launcher.
- **[OpenBIOS](https://github.com/pcsx-redux/nugget/tree/main/openbios)** (PCSX-Redux): the free PlayStation BIOS.
- **[Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN)**: the model of the second HD pass.

## License

[PolyForm Noncommercial 1.0.0](LICENSE) for this repository's own files. The submodules keep their own licenses.

## Legal

This is an unofficial fan project, not affiliated with or endorsed by the owners of Dragon Ball or of the game. Names and
pictures belong to their owners. No game data is distributed here: use a disc you own.
