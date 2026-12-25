# Roadmap

## Works (checked 2026-12-25, macOS arm64, OpenGL, quick build)

- Boot with OpenBIOS, legal warning, intro movie, title screen and main menu.
- Battle > VS COM: character select, one full fight (Goku beats Frieza), then the VS screen of the next opponent.
- Walking, jumping, punches, kicks and energy attacks; about 50 frames/s, no audio underrun.

## Fails

- No fault seen in the game so far.
- psxrecomp master `fa5e969a` does not compile on macOS, so the framework is pinned one merge earlier (see NOTES.md).

## Not tested

- The other modes of the main menu, VS MAN with two pads, the other characters, the end of the game and its credits.
- Memory cards, the launcher window, long sessions, `--mode release`, a fresh clone, Windows and Linux.

## Next steps

1. Test the modes, a memory-card save and load, two players, and a fight with each character.
2. Build from a fresh `--recursive` clone, then in release mode.
3. Return to psxrecomp master when it takes the recomp-image-core fix.
4. Publish the repository, then list it in the psxrecomp README (needs the owner's go-ahead).
5. Widescreen: find the fight camera and check whether it uses the GTE; keep the health bars at the edges.
6. HD textures: decode the `Psdp` blocks (unpacker in STEP40 at 0x80042C44) to build a pack from the player's own disc.
7. Mods: options such as faster loading.
8. Setup kits without game data for macOS, Windows and Linux, then a first release.
