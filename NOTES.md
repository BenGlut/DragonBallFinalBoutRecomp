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
| 3 | `STEP03.BIN` | 0x28406 | 0x80056BB8 (memory card texts, in French) |
| 4 | `STEP40.BIN` | 0x6C0E4 | 0x80053774 (the largest) |
| 5 | `STEP999.BIN` | 0xCB60 | 0x8003E110 |

Main loop (0x80010EA4): step = u16 at gp+264 (0x80034F2C) >> 4; the 12-byte records at 0x8002BC98 hold {file position pointer,
sectors, function}. It loads the file at 0x8003DEF0, waits, then calls the function. Each overlay is plain MIPS code and data,
not compressed or relocated, starting with its own number (5 to 10) and a table of function pointers.

File table: 0x8002BD28, 4 bytes per file, BCD minute / second / frame, no names in the EXE.

For psxrecomp: `aot/overlays.json` (`fixed_address_files`, 6 images, `static_output`) compiles the overlays ahead of time and
checks the pointer and the six table entries; `overlay_region_floor = "0x3DEF0"`, since the overlays start 0x110 bytes before
the end of the boot EXE's last page (zero padding).
