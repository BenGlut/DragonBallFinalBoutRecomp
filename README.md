# Dragon Ball - Final Bout Recompiled

Unofficial native port of **Dragon Ball - Final Bout (Europe)**, SLES-03735, made with the
[psxrecomp](https://github.com/RetroPortingToolKit/psxrecomp) static recompilation framework.

**Status: early development.** The intro, the menus, fights against the computer or a second
player, tournaments, Build-up mode and memory-card saves work.
See [ROADMAP.md](ROADMAP.md) for what was tested and [NOTES.md](NOTES.md) for how the game works.

No game data is included. You need your own disc image, a one-track `.bin` (MD5 `89022642b1435d3e3193484449065a93`) with
its `.cue`.

## Build (macOS arm64)

Needs Xcode command line tools, CMake, Ninja and Python 3.11 or newer. Clone with `--recursive`, then:

```sh
python3 psxrecomp/tools/title.py build --project-root . --mode quick \
  --cmake-arg=-DCMAKE_BUILD_TYPE=Release --jobs 3 --disc "/path/to/Dragon Ball - Final Bout (Europe).cue"
build/quick/Dragon_Ball_Final_Bout
```

No retail BIOS is needed: the build uses OpenBIOS. Other systems are not tested yet.

## License

[PolyForm Noncommercial 1.0.0](LICENSE) for this repository's own files. The game belongs to its owners; this project is not
affiliated with them.
