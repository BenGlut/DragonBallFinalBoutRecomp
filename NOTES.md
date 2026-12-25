# NOTES — Dragon Ball - Final Bout (Europe) recompilation

Working log for the psxrecomp port of **Dragon Ball - Final Bout (Europe)**, SLES-03735.
Facts here were read from the user's own disc; no disc bytes are committed.

## Disc

One raw image, 162,137,472 bytes = 68,936 sectors of 2,352, every sector MODE2 with a valid sync and address.
MD5 `89022642b1435d3e3193484449065a93`, SHA-1 `0f8f7c8ce61f2b92a278fd00ccdc2899df5014bf`, CRC32 `bd23df84`.
The dump came without a `.cue`; a one-track `MODE2/2352` sheet (INDEX 01 00:00:00) is right.

**No CD audio track is missing.** Three independent facts:
- the ISO volume (`DRAGON_BALL_FB`, created 2001-11-08) declares 68,936 sectors, the exact size of the image;
- the 24 positions in the EXE's file table (below) all point at ISO files of this one track;
- no `CdlPlay` was found among the immediate commands passed to the libcd calls (Setmode, Pause, ReadS, Setfilter, SeekL, GetTN...).

Music and voices are XA ADPCM inside the `.STR` files, plus SPU samples.

### File system (by LBA)

| LBA | Size | File | Content |
|---|---|---|---|
| 24-58 | 2,624 each | `CHARSEL/CS_N00..CS_N11.TIM` | 18 TIM pictures (character names, by their file name) |
| 61, 101 | 78 KB, 75 KB | `JOCHU/JOCHU.BIN`, `MODE/MODE.BIN` | Runs of TIM pictures |
| 139-534 | 31-82 KB | `OPENBG/*.TIM`, `OPENETC/*.TIM` | Title, options and warning pictures |
| 552-1019 | 8-443 KB | `MENU/STEP00,01,02,03,40,999.BIN` | **Code overlays** (below) |
| 1046 | 9,142,272 | `TITLE/BTCHARA.DAT` | 2,650 `Psdp` blocks, other data between them |
| 5510 | 4,241,408 | `TITLE/CHARSEL.BIN` | 72 `Psdp` blocks |
| 7581 | 831,488 | `TITLE/HAIKEI.DAT` | 41 `Psdp` blocks |
| 7987, 8408 | 862,208 / 661,504 | `TITLE/OPENBG.BIN`, `OPENETC.BIN` | 18 and 16 `Psdp` blocks |
| 8731 | 1,167,360 | `TITLE/TENKAWIN.BIN` | Not identified |
| 9301 | 325,632 | `TITLE/VABDATA.BIN` | Sound data (by name; no plain VAB or SEQ header) |
| 9460 | 190,464 | `SLES_037.35` | PS-X EXE |
| 9554, 10604 | 2.1 MB, 28.5 MB | `LOGO.STR`, `TITLE/OPENING.STR` | MDEC movies 320x240 with XA stereo |
| 24510 | 2,834,432 | `BATTLE/BTWINV.DAT` | Not identified |
| 25894-44934 | 10-13 MB each | `BATTLE/DEMOXA01..03.STR`, `FINISH.STR` | XA audio, 18 or more channels in most files |
| 49958 | 38,559,744 | `CASTROLL.STR` | XA audio, 4 stereo channels |

`Psdp` = magic, u32 unpacked size, packed data; decoded by STEP40 (`0x8004211C` tests the magic, `0x80042C44` opens one
of 4 streams).

## Executable and overlays

`SLES_037.35`: load 0x80010000, size 0x2E000, entry 0x80010B98, stack 0x801FFFF0 (PsyQ libraries of December 1996).
It stays resident; its BSS ends at 0x8003DE60. The first word of the EXE is the overlay address, **0x8003DEF0**.

| Step | File | Size | Callback |
|---|---|---|---|
| 0 | `STEP00.BIN` | 0x1F1C | 0x8003DF20 |
| 1 | `STEP01.BIN` | 0x37890 | 0x80053074 |
| 2 | `STEP02.BIN` | 0x1A2CC | 0x8004AB70 |
| 3 | `STEP03.BIN` | 0x28406 | 0x80056BB8 (memory cards; texts in English, plus unused-looking French ones) |
| 4 | `STEP40.BIN` | 0x6C0E4 | 0x80053774 (the largest) |
| 5 | `STEP999.BIN` | 0xCB60 | 0x8003E110 |

Main loop (0x80010EA4): step = u16 at gp+264 (0x80034F2C) >> 4; the 12-byte records at 0x8002BC98 hold {file position pointer,
sectors, function}. It loads the file at 0x8003DEF0, waits, then calls the function. Each overlay is plain MIPS code and data,
not compressed or relocated, starting with its own number (5 to 10) and a table of function pointers.

File table: 0x8002BD28, 4 bytes per file, BCD minute / second / frame, no names in the EXE.

For psxrecomp: `aot/overlays.json` (`fixed_address_files`, 6 images, `static_output`) compiles the overlays ahead of time and
checks the pointer and the six table entries; `overlay_region_floor = "0x3DEF0"`, since the overlays start 0x110 bytes before
the end of the boot EXE's last page (zero padding).

## Build and test (2026-12-25, macOS arm64)

- Framework pinned at `24fcb8f5`, one merge before master `fa5e969a`: that merge brings recomp-image-core `54feb99`, whose
  `nintendo_disc.cpp:1267` does not compile with Apple's libc++ (file clock count is `__int128`). Fixed in recomp-image-core
  `2839aad`; move back to master once psxrecomp takes it.
- Overlays: 15,141 audited static variants from the 6 files. Peak memory of the build about 0.65 GB.
- Debug server on port **4372** (Micro Machines V3 uses 4370, Grand Theft Auto 4371).
- Pad words (active low): Cross 0xBFFF, Square 0x7FFF, Triangle 0xEFFF, Circle 0xDFFF, Start 0xFFF7, Up 0xFFEF, Right 0xFFDF,
  Down 0xFFBF, Left 0xFF7F.

Boot path: OpenBIOS, EXE entry at frame 141, legal warning, movie, intro (Start skips it), title, menu (step 1). Battle, VS COM,
character select, VS screen, then step 4 for the fight and step 2 for the next opponent.

- Speed in a fight: 49.7 frames/s (PAL). Audio: 0 underruns; the drive is idle during the fight, so its sound comes from the SPU.
- Interpreter: 553,122 instructions in about 9,100 frames (some 60 per frame), so nearly all code runs native.

### Second test round (2026-12-25)

- Menu: Battle (VS COM, VS MAN), Tournament (The Tournament, Build up the Tournament), Build-up (4 icons), Options.
- Step value during a fight: 0x40 VS COM, 0x41 VS MAN, 0x42 Tournament, 0x44 Build-up. Step 0x30 / 0x31 are the card screens before
  and after a Build-up fight.
- Build-up saves one block, `BESLES-03735-000`, title "DBF 00GOKU LV001 BP00000". Load was checked after restarting the game.
- Two test sessions, the longer one 21,027 frames: 0 audio underruns, 0 dispatch misses, about 44 interpreted instructions per frame.
- Framework save states (debug command `savestate`, op save / load) work, also across a restart.
- A fresh recursive clone builds with `--mode release` in under 3 minutes, and its executable reaches the game's entry point.

## Pictures and HD textures (2026-12-25)

- `Psdp` is an LZSS: magic, u32 unpacked size, then flag bytes read from bit 0; 1 = one literal byte, 0 = a u16 with
  distance = value >> 5 and length = (value & 31) + 3. Bytes before the start are 0.
- Every picture is a TIM: 190 different ones, 1,336 picture and palette pairs. The game uploads them unchanged, so CRC-32
  names of the disc data match the uploads.
- VRAM: fighter skin at (640,256), copied to (704,256) for the second player; stage at (640,0); effects at (512,0); fight
  display at (896,256). Palettes at (768,448), (832,448), (896,448) and (992,448).
- Models: textured polygons hold `uv0 clut uv1 page uv2 uv3 r g b code` (16 bytes). A model comes before its TIM in the
  file. Backgrounds are Sony BGD + CEL blocks (32 x 32 tiles), after their TIM.
- `tools/assets/dbfb_hdpack.py` reads which part of a picture is used with which palette from those records: pass 2 (AI) works
  only there. Parts with different palettes are kept apart in both passes, or the neighbour's colours show at tile corners.
  Background tiles are kept apart too, unless they touch in the picture and on the screen: neighbours in the picture are
  often far apart on the screen, and mixing them left specks and faint squares in the sky.
- The AI model moves flat colours by 3 to 7 levels out of 255. Pass 2 gives every 16 x 16 texel square its average colour back.
- A graphics card can return noise or stripes without an error, so each AI area is compared with the picture it was made from.
  An area keeps pass 1 when a square of 8 x 8 texels is more than 55 levels away, or a square of 4 x 4 more than 70. The good
  pictures reach 48.0 and 64.3 (05b09b41-3964a2fc.png: a small square full of sharp lines moves a lot), noise gives 64 or more.
  The large squares alone hide a small damaged patch in their average; the small ones alone cannot tell it from sharp lines.
  Micro Machines V3 uses the same rule.
- A save state keeps the list of HD pictures of its pack. After a change of that list, the original textures show until the
  next screen loads.
- Result in a fight: 94 to 97 % of the textured draws use the pack, 50 frames/s with it.
- The engine needs six fixes to show the pack fully; the pinned revision has none of them. Without them, a fight whose HD
  pictures are larger than the 64 MiB decode budget keeps most original textures. Five are proposed upstream:
  psxrecomp #1183, #1184, #1186, #1187, #1188. The sixth (draw an uploaded picture without its decoded pixels) is local.

## Fights played by the computer (2026-12-25)

- With no input after the opening movie and the title, the game runs a demonstration fight: step 0x47, Goku against Pan,
  from about picture 7,640 after power-on (two and a half minutes).
- In a VS MAN fight, bit 0 of the bytes at 0x80072638 (player 1) and 0x800726B4 (player 2) hands that fighter to the computer.
  With both set, any two fighters fight each other. The README pictures were made this way.
