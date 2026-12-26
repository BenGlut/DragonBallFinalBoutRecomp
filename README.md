<h1 align="center">Dragon Ball - Final Bout Recompiled</h1>

<p align="center">
  <b>The 1997 PlayStation 3D fighter, running as a native program on your computer.</b><br>
  High resolution, HD textures made from <i>your own</i> disc, full speed, no BIOS needed.
</p>

<p align="center">
  <a href="https://github.com/BenGlut/DragonBallFinalBoutRecomp/releases/latest"><img src="https://img.shields.io/github/v/release/BenGlut/DragonBallFinalBoutRecomp?label=download&style=for-the-badge&color=2f6fd6" alt="Download the latest release"></a>
  <a href="https://github.com/BenGlut/DragonBallFinalBoutRecomp/releases"><img src="https://img.shields.io/github/downloads/BenGlut/DragonBallFinalBoutRecomp/total?style=for-the-badge&color=555" alt="Downloads"></a>
</p>

<p align="center">
  <img src="docs/screenshots/fights.gif" alt="Four fights: Pan against Boo, Trunks against Gohan, young Goku against Cell, Vegeta against Piccolo" width="480">
</p>

<p align="center"><sub>Four fights, played by the computer on both sides. Captured from this port at 1280x960, with the HD textures.</sub></p>

> [!IMPORTANT]
> **You need your own copy of the game.** No game data is stored here: no code, no artwork file and no
> sound from the disc. The game is built on your computer from your disc image.

## Contents

- [What it looks like](#what-it-looks-like)
- [What works](#what-works)
- [Play in four steps](#play-in-four-steps)
- [Controls](#controls)
- [HD textures](#hd-textures)
- [Troubleshooting](#troubleshooting)
- For developers: [build from source](#build-from-source), [framework](#framework), [repository layout](#repository-layout)
- [Credits](#credits), [license](#license) and [legal](#legal)

## What it looks like

### The textures: original, then HD

<p align="center">
  <img src="docs/screenshots/hd-textures.gif" alt="The same fights with the original textures on the left and the HD textures on the right" width="480">
</p>

<p align="center"><sub>The same moments of the same fights. Left of the line: the original textures. Right: the HD pack.</sub></p>

### Leave it alone and it fights by itself

<p align="center">
  <img src="docs/screenshots/demo.gif" alt="The demonstration fight that starts after the opening movie: Goku against Pan" width="480">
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
| **Speed** | The original speed of the European disc, measured in a fight, with and without the HD textures. As on the PlayStation, a fight draws 25 new pictures per second; turn on **60 pictures a second (fights)** in the **Mods** page for 60, at the same speed |
| **Sound** | Music, voices and effects; no gap in a 21,000-picture test session |
| **BIOS** | None to find: the free OpenBIOS is built in |

This is an **early version, tested on macOS (Apple Silicon) only**. A whole tournament, the ending, the
hidden characters and long sessions are not tested yet. [ROADMAP.md](ROADMAP.md) lists every check and what comes next.

## Play in four steps

### 1. Download the game for your system

| <img src="https://img.shields.io/badge/-macOS-000000?style=flat-square&logo=apple&logoColor=white" alt="macOS"> | <img src="https://img.shields.io/badge/-Windows-0078D6?style=flat-square&logo=windows&logoColor=white" alt="Windows"> | <img src="https://img.shields.io/badge/-Linux-FCC624?style=flat-square&logo=linux&logoColor=black" alt="Linux"> |
|:---:|:---:|:---:|
| Apple Silicon (M1 or newer), macOS 13+ | Windows 10 / 11, 64-bit | x64 |
| `…-macos-arm64.zip` | `…-windows-x64.zip` | `…-linux-x64.zip` |
| **Played** | Built and checked automatically, not yet played | Built and checked automatically, not yet played |

All three are on the **[latest release page](https://github.com/BenGlut/DragonBallFinalBoutRecomp/releases/latest)**. Unzip
yours into a folder of its own, for example `Documents/Final Bout`.

### 2. Have your disc image ready

You need the **European (PAL) disc, SLES-03735**, as a **CUE + BIN** image. Keep the two files side by side:

```
Dragon Ball - Final Bout (Europe).cue
Dragon Ball - Final Bout (Europe).bin
```

To make one from your own disc, use [redumper](https://github.com/superg/redumper) with a CD drive. The disc has a single
track; the MD5 of the `.bin` is `89022642b1435d3e3193484449065a93`.

### 3. Install the build tools (once)

The game is compiled on your computer, so it needs a C compiler and a few tools.

| System | What to do |
|---|---|
| **macOS** | Open **Terminal** and run the two lines below. The first one opens an Apple installer: click *Install*. The second needs [Homebrew](https://brew.sh). |
| **Windows** | Nothing: on the first start, the setup offers to download a portable toolchain (CMake, Clang, Python) for you. |
| **Linux** | Install `cmake`, `ninja`, `python3` (3.11 or newer) and `gcc`/`g++` (or `clang`) from your package manager. |

```bash
xcode-select --install
```

```bash
brew install cmake ninja python
```

### 4. Start the game and let it build itself

1. In the folder you unzipped, open **`Dragon_Ball_Final_Bout`** (`Dragon_Ball_Final_Bout.exe` on Windows).
2. The **First-run setup** opens:
   - **PlayStation BIOS**: leave it as it is. The free OpenBIOS is included.
   - **Disc image**: click **Browse Disc** and choose your `.cue` file.
   - Click **Generate & rebuild…**
3. Wait while the game is built: about **3 minutes** on an Apple Silicon Mac. The launcher then restarts by itself.
4. Click **Confirm BIOS and Disc**, then **▶ PLAY**. From then on, opening `Dragon_Ball_Final_Bout` goes straight to the launcher.

Your saves are the memory cards `card1.mcd` and `card2.mcd`, inside the folder you unzipped: in **`saves`**,
or in **`build-release/saves`** if you changed settings in the setup window. For a new version, unzip it into a new
folder, run the setup again with your disc, start the game once and quit. Then copy your two old card files over the
new ones, in the folder where the new version made them. Keep the old folder until you have seen your saves in the
new version.

> [!TIP]
> **macOS says the app "cannot be opened" or "is damaged"?** The download is not signed by Apple. In Terminal, run this once
> on the folder you unzipped (adjust the path), then open the game again:
> ```bash
> xattr -dr com.apple.quarantine ~/Documents/"Final Bout"
> ```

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

Turn on **HD Textures (from your disc)** in the **Mods** page. The launcher makes the pack from **your** disc right away, with
a progress bar and a **Cancel** button. It takes 6 to 8 minutes on an Apple Silicon Mac, once, and uses about 610 MB. Then
press **PLAY**. After a **Cancel**, the pack is started again when you press **PLAY** or open the launcher; turn the switch off to
play without HD textures. Choose OpenGL and an internal resolution of 4x or more.

Each picture becomes four times larger, in two passes. We call it **DualPass HD**:

1. **Clean-up.** The outlines of the drawing are rounded, without adding any new colour.
2. **AI.** [Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN) smooths the fighters and the arenas. It is optional,
   downloaded once (about 50 MB), and needs a graphics card with Vulkan or Metal. Without it, pass 1 is used alone. The tool
   checks every drawing that comes back from the graphics card: a damaged one, with noise or stripes, keeps pass 1.

The **Mods** page has two switches for HD textures. The second one, **HD Texture Packs**, is for a pack that someone else made: you
choose its folder there. This is what the game shows:

| HD Textures (from your disc) | HD Texture Packs | What you see |
|:---:|---|---|
| Off | Off | The original textures |
| **On** | Off, even with a folder still chosen | The pack made from your disc |
| **On** | On, no folder chosen or an empty one | The pack made from your disc |
| **On** | On, with a pack in its folder | The pack in that folder |
| Off | On, with a pack in its folder | The pack in that folder |

The pack made from your disc has its own folder, `mods/texture-packs/SLES-03735-dualpass`, beside the game. It stays there when you
turn the switch off, so turning it on again is immediate. A pack that you made with version 0.1.0, in the folder `SLES-03735`, is
checked, corrected and moved there in about a minute. A pack that someone else made, or that you changed, is never touched. The pack made
from your disc is game data: keep it for yourself.

<details>
<summary><b>The same with a command</b></summary>

In the folder you unzipped, once the game is built (on Windows, `python` instead of `python3`):

```bash
python3 tools/assets/dbfb_hdpack.py "/path/to/Dragon Ball - Final Bout (Europe).cue" --out build-release/mods/texture-packs/SLES-03735-dualpass --ai
```

Then turn on **HD Textures (from your disc)** in the **Mods** page.
</details>

> [!NOTE]
> The release kits have the engine fixes this pack needs. A build from the source of the `main` branch does not yet: it showed
> the HD version of only about one texture in five during a fight. psxrecomp now has the same correction
> ([pull request 1180](https://github.com/RetroPortingToolKit/psxrecomp/pull/1180) by [Gregware-p](https://github.com/Gregware-p));
> it comes to `main` with the next update of the framework.

## Troubleshooting

<details>
<summary><b>The build does not accept my disc</b></summary>

The disc is checked against the European version, SLES-03735. Choose the `.cue` file, not the `.bin`, keep both in the same
folder and use an unmodified image. The Japanese and American versions are not supported.
</details>

<details>
<summary><b>The HD textures do not show</b></summary>

Check that **HD Textures (from your disc)** is on in the **Mods** page, that the renderer is OpenGL, and that the pictures are in
`mods/texture-packs/SLES-03735-dualpass/dbfb-texture-replacements`, beside the game. If **HD Texture Packs** is on too, the
folder chosen there is used: turn it off to see the pack made from your disc. A save state made without the pack shows the
original textures until the next screen loads. The game's log says which folder is loaded, in the lines with `texture pack`.
</details>

<details>
<summary><b>Still stuck?</b></summary>

[Open an issue](https://github.com/BenGlut/DragonBallFinalBoutRecomp/issues) with your system, the step where it stops and
the last lines shown in the terminal.
</details>

## Build from source

The kit is the simple way to play. To work on the project, build the `main` branch with the tools of step 3:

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

It takes about 3 minutes on an Apple Silicon Mac. The saves are then in the `saves` folder of the repository, and an HD pack
goes to `build/quick/mods/texture-packs/SLES-03735-dualpass`.

**Release kits** are built from the [`release`](https://github.com/BenGlut/DragonBallFinalBoutRecomp/tree/release) branch,
with [BenGlut/psxrecomp, branch `dragon-ball-final-bout-kit`](https://github.com/BenGlut/psxrecomp/tree/dragon-ball-final-bout-kit).
psxrecomp itself no longer makes kits that build the game on the player's computer; its present way ships compiled game code,
which this project does not do.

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
- **[Gregware-p](https://github.com/Gregware-p)**: found and fixed the fault that made the HD step hang on Windows
  ([MicroMachinesV3Recomp#3](https://github.com/BenGlut/MicroMachinesV3Recomp/pull/3)).

## License

[PolyForm Noncommercial 1.0.0](LICENSE) for this repository's own files. The submodules keep their own licenses.

## Legal

This is an unofficial fan project, not affiliated with or endorsed by the owners of Dragon Ball or of the game. Names and
pictures belong to their owners. No game data is distributed here: use a disc you own.
