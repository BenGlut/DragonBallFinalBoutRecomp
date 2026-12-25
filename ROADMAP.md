# Roadmap

## Works (checked 2026-12-25, macOS arm64, OpenGL, quick build)

- Boot with OpenBIOS, legal warning, intro movie, title screen and main menu.
- Battle > VS COM: character select, one full fight (Goku beats Frieza), then the VS screen of the next opponent.
- Walking, jumping, punches, kicks and energy attacks; about 50 frames/s, no audio underrun.
- Battle > VS MAN with two pads. The ten characters of the select screen were each seen in a fight.
- Tournament: eight entrants, bracket, start of the first fight.
- Build-up: new character, one full fight, memory-card save, load after a restart.
- Options: the screen opens and the gauge setting can be entered.
- The demonstration fight after the opening movie, and fights with the computer on both sides (see NOTES.md).
- HD textures made from the player's disc (`tools/assets/dbfb_hdpack.py`), 50 frames/s; needs engine fixes that are not in the
  pinned framework yet (see NOTES.md).
- Fresh recursive clone built with `--mode release`: starts and reaches the game (no fight played with it).

## Fails

- No fault seen in the game so far.
- psxrecomp master `fa5e969a` does not compile on macOS, so the framework is pinned one merge earlier (see NOTES.md).

## Not tested

- A whole tournament, the other three Build-up icons, Build up the Tournament, most options, the hidden characters.
- The end of the game and its credits, the second memory card, the launcher window, a real controller, long sessions.
- Windows and Linux.

## Next steps

1. List the project in the psxrecomp README (needs the owner's go-ahead).
2. Return to psxrecomp master when it takes the recomp-image-core fix.
3. Widescreen: find the fight camera and check whether it uses the GTE; keep the health bars at the edges.
4. HD textures: get the engine fixes into the framework used here, then a one-click mod in the launcher.
5. Mods: a "watch" mode (computer against computer), faster loading.
6. Setup kits without game data for macOS, Windows and Linux, then a first release.
