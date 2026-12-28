# OpenMUI

OpenMUI is a free, open-source replacement for MUI (the Magic User Interface)
on classic AmigaOS 3.x. It provides `muimaster.library`, the built-in classes
and a preferences program, and runs programs written for MUI 3, 4 and 5. It
needs AmigaOS 3.1 or newer, a 68000 or better and no FPU. Its look and memory
use follow MUI 3.8.

> **OpenMUI is not MUI and is not affiliated with MUI's authors.** MUI was
> created by Stefan Stuntz; MUI 4 and 5 come from the MUI team. OpenMUI is a
> separate library that is compatible with MUI's programming interface. MUI 3.8,
> 4 and 5 were studied by measuring their behaviour and reading their public
> documentation. Parts of MUI 3.8, mainly `muiscreen.library`, were also
> disassembled to study compatibility. OpenMUI's own `muiscreen.library` was
> written after that study; no MUI code was copied.

**Version 1.3b10.** All figures in this document come from
cycle-exact emulation (FS-UAE) of an A1200 and an A600, not from a real Amiga.
1.2 has also been run on a real A1200 (PiStorm32 with Emu68, OS 3.2), with 18 of
MUI's demos and 14 programs.

## Statistics

![Headline figures](docs/stats/headline.png)

OpenMUI 1.2, measured 2026-12-26 (details in
[docs/lean/measurements.md](docs/lean/measurements.md)): first program 430,320
bytes, each further 186,848-186,912 (MUI-Demo, A1200, OS 3.1); library file 231,648
bytes stripped (1.1: 232,844). In the charts MUI 3.8 and MUI 5 are from
2026-11-25 and Zune68 Beta 7 from 2026-12-27 (emulated, cycle-exact FS-UAE, bars are midpoints of the range over
the instances):

![A600 (68000), OpenMUI's time as a share of MUI 3.8's](docs/stats/speed-a600.png)

![A1200 with a 68030 at 50 MHz, OpenMUI's time as a share of MUI 3.8's](docs/stats/speed-030.png)

### Speed

Milliseconds per operation; OpenMUI 1.2 measured 2026-12-26, Zune68
2026-12-27, MUI 3.8 2026-11-23 (MUI 3.8 on the A1200 measured again with 1.2: the same): median of 9
repetitions, the same test program on every library, cycle-exact FS-UAE
emulation of an A1200 (68EC020, 14 MHz) and an A600 (68000, 7 MHz), OS 3.1 with
4 MB fast RAM, two instances of each library. Zune68 is Beta 7 (2026.12.19) as
released. Lower is better. Ranges are the spread over the two instances.

| Operation | A1200 OpenMUI | A1200 MUI 3.8 | A1200 Zune68 | A600 OpenMUI | A600 MUI 3.8 | A600 Zune68 |
|---|---:|---:|---:|---:|---:|---:|
| Application, empty | 9.3-9.4 | 92 | 16.0-16.2 | 36-37 | 356-361 | 68 |
| Application with windows, create | 168 | 236-237 | 256-262 | 687-697 | 935-937 | 1,061-1,071 |
| Window open + close | 373 | 521-522 | 580-581 | 1,289-1,295 | 1,761-1,765 | 2,130-2,141 |
| Full redraw | 134 | 151 | 148 | 446-447 | 471 | 514 |
| Relayout | 173 | 207 | 296 | 612-613 | 699 | 1,137-1,142 |
| Slider set | 2.7 | 4.0 | 2.9 | 10.2 | 15.7 | 10.5-10.6 |
| Notification chain | 5.7 | 7.8 | 5.9 | 21 | 31 | 22 |
| Cycle set | 2.0 | 2.4 | 4.5-4.7 | 7.9 | 9.3-9.4 | 19.1-19.2 |
| Radio set | 8.3 | 15.6 | 19.0 | 32 | 60-61 | 74 |
| Text set | 2.3 | 2.5 | 2.4 | 9.2 | 9.7 | 9.4 |
| List insert, one row | 7.2 | 10.3-10.4 | 34 | 29 | 32 | 125-126 |
| List insert, 100 rows | 58 | 830-831 | 103-105 | 209 | 2,745-2,746 | 414-416 |
| List insert, 1,000 rows | 210-211 | 6,651-6,654 | 637-654 | 858-861 | 23,956-23,961 | 2,714-2,741 |
| List sort, 1,000 rows | 94-95 | 659 | 109 | 382 | 2,497-2,505 | 432-433 |
| List scroll, one row | 13.2 | 14.6 | 17.9-18.3 | 37 | 40 | 55-57 |
| Button click | 15.7 | 23 | 18.0-18.1 | 63-65 | 92 | 75 |
| String, one key | 6.6 | 7.5-8.0 | 10.9 | 26 | 32 | 44-45 |
| String, backspace | 6.5 | 7.4-7.9 | 10.6 | 26 | 32 | 43 |
| Register page | 43 | 54 | 58-59 | 147 | 161-164 | 215-219 |
| Popup open + close | 95 | 120 | 140 | 339-341 | 404-408 | 466-477 |
| Uniconify | 310-311 | 446-449 | 989-991 | 1,118-1,143 | 1,543 | 3,922-4,003 |

Operations not listed (menu, iconify, window resize, list active, list scroll
by page) are in [docs/lean/measurements.md](docs/lean/measurements.md). OpenMUI
is at or below MUI 3.8's time in all 26 operations on the A1200 and on the A600
(menu open + close 0.99 on both; list insert of one row 0.88 on the A600, where
it was 1.02 in release 1.0). Zune68 Beta 7 takes less time than MUI 3.8 in 9 of
the 26 on the A1200 (empty application, list insert of 100 and 1,000 rows,
list sort, button click, list scroll by page, slider set, notification chain,
text set; full redraw and iconify are about level) and in 11 on the A600
(also menu open + close and iconify). Against OpenMUI, Zune68 takes 1.02 to
4.77 times OpenMUI's time in every operation on the A1200, and 1.02 to 4.40
times in 25 of 26 on the A600; there its menu open + close is 0.87 of
OpenMUI's. That operation stops when the program has handled the events:
Zune68 asks Intuition to wait for the program before it shows a menu
(IDCMP_MENUVERIFY, MUI 4/5 behaviour), and the menu then appears at
Intuition's next input tick, after the measurement has ended. Measured until
the menu has been shown and closed again (`menu shown+close`), the A600 takes
46.0-50.5 ms on OpenMUI, 46.5-48.7 on MUI 3.8 and 120 on Zune68 (A1200 13.0-13.1,
13.3 and 120); choosing the first item of a menu (`menu select`) takes
158 ms on OpenMUI, 156 on MUI 3.8 and 245-247 on Zune68 (A1200 46.2-46.9,
45.4-46.6 and 120).

An application's start with a full settings file (`ENV:OpenMUI/global.prefs`,
160 settings) takes 25 ms on the A1200 and 92 ms on the A600 once one program
has read the file (59 and 239 ms in release 1.0; measured 2026-11-23): the library keeps the parsed
settings for every program while the file stays the same.

Against MUI 5 (A1200, OS 3.2.1, OpenMUI and Zune68 opened as MUI 5 version
21.227, same conditions), OpenMUI is faster in all 27 operations measured (ratio
0.01 to 0.77), Zune68 in 24 of 27 (0.03 to 0.97); cycle set, radio set and list
insert of one row take 1.48 to 1.63 times MUI 5's time on Zune68. Zune68 takes
1.02 to 4.70 times OpenMUI's time in 24 of the 27; slider set and the
notification chain are 2 % faster on Zune68, and menu
open + close is level (20.0 ms on both: both ask for IDCMP_MENUVERIFY in MUI 5
behaviour):

| Operation | OpenMUI | MUI 5 | Zune68 | OpenMUI / MUI 5 | Zune68 / MUI 5 |
|---|---:|---:|---:|---:|---:|
| Application, empty | 10.7-11.0 | 303-304 | 17.4-17.7 | 0.04 | 0.06 |
| Application with windows, create | 176 | 578-579 | 266-272 | 0.30 | 0.47 |
| Window open + close | 415-420 | 1,023-1,029 | 621 | 0.41 | 0.61 |
| Full redraw | 140 | 206-207 | 153 | 0.68 | 0.74 |
| Relayout | 182 | 317 | 304-310 | 0.57 | 0.97 |
| Slider set | 3.0 | 6.8 | 3.0 | 0.45 | 0.44 |
| Notification chain | 6.3 | 12.8 | 6.2 | 0.49 | 0.48 |
| Cycle set | 2.1 | 2.7 | 4.0 | 0.77 | 1.49 |
| Radio set | 8.4 | 11.9 | 19.3 | 0.71 | 1.63 |
| Text set | 1.6 | 2.3 | 1.7 | 0.70 | 0.72 |
| List insert, one row | 7.2-7.3 | 23 | 34 | 0.32 | 1.48 |
| List insert, 100 rows | 57 | 2,036-2,040 | 104-107 | 0.03 | 0.05 |
| List insert, 1,000 rows | 210-211 | 20,244-20,302 | 652-681 | 0.01 | 0.03 |
| List sort, 1,000 rows | 138-139 | 2,308 | 151 | 0.06 | 0.07 |
| List scroll, one row | 14.6 | 21 | 16.9-17.0 | 0.69 | 0.81 |
| Button click | 15.8 | 21 | 18.1 | 0.75 | 0.86 |
| String, one key | 7.4-7.5 | 15.3-15.4 | 10.9 | 0.49 | 0.71 |
| String, backspace | 7.4 | 14.6-14.7 | 10.6 | 0.50 | 0.72 |
| Register page | 45 | 89 | 54 | 0.51 | 0.60 |
| Popup open + close | 104 | 549-557 | 140 | 0.19 | 0.25 |
| Uniconify | 344-346 | 1,223-1,235 | 1,037-1,057 | 0.28 | 0.85 |
| Text shorten set | 3.2 | 4.7 | 3.2 | 0.67 | 0.68 |
| Menu open + close | 20.0 | 26 | 20.0 | 0.77 | 0.77 |


## What it contains

- **`muimaster.library`**, built with GCC for the 68000, no FPU. The library
  file keeps MUI's name and version numbers because programs depend on them.
- **Per-program MUI identity.** Each program gets the MUI version it asks for:
  a MUI 3 program sees MUI 3.8 (19.35), a MUI 4 program MUI 4, a MUI 5
  program MUI 5 (21.227). The preferences have "Behave as" (Automatic, MUI 3.8,
  MUI 4, MUI 5) and a list of programs with a MUI of their own.
- **On-demand class files.** About 60 rarely used classes and library parts are
  separate files in `LIBS:OpenMUI`, loaded the first time a program needs one.
  A MUI 3 program pays nothing for MUI 4/5 features.
- **OpenMUI preferences** (`SYS:Prefs/OpenMUI`) with an import of MUI 3.8's
  settings.
- **Bundled MUI classes** with their preference pages: NList, NListtree,
  TextEditor, BetterString, TheBar, Busy, Listtree and others.
- **Options in the same installer**: Spot's
  [UP-MCC](https://github.com/spotUP/up-mcc) 5.3.0 (eleven flat-look classes,
  `up-mcc.library`, the Inter font, Dark and Light themes; MIT), in a build for
  the 68000 and one for the 68020 of which the installer picks yours, and the Up
  Rough Dark and Light themes for the preferences program, beside the
  bundled classes and the translations; all chosen unless you untick them.
- **Installer** that leaves a real MUI alone, keeps every file it replaces and
  provides *Use real MUI*, *Use OpenMUI* and *Uninstall* in `SYS:OpenMUI`.
- Catalogs for 22 languages, an SDK with examples, the programmer reference and the
  full source.

## Installing

Unpack the archive `OpenMUI-VERSION-DATE-amigaos3-m68k.lha` and double-click *Install* (Amiga Installer
43 or newer; on OS 3.1 use Installer 43.3 from Aminet). Details, switching to
a real MUI and uninstalling: [User guide](docs/user-guide.md). The drawers
OpenMUI uses are `LIBS:OpenMUI` (class files), `ENVARC:OpenMUI` and
`ENV:OpenMUI` (settings) and `SYS:Prefs/OpenMUI`.

## Compatibility

Tested in emulators against real MUI 3.8 and MUI 5 with 182 programs and class
demos (100 MUI 3 programs, 24 MUI 4/5 programs, 58 add-on class demos),
including YAM, AmIRC, AmFTP, IBrowse, NList, TextEditor and TheBar. 19 of
MUI's 27 demo windows are pixel-identical to MUI 3.8. Results:
[tests/lean/real-programs.md](tests/lean/real-programs.md). Known differences:
[developer guide](docs/developer-guide.md#known-differences-from-mui) and
[docs/reference/differences.md](docs/reference/differences.md).

![OpenMUI 1.2: the settings program with its About window](docs/openmui-prefs.png)

## Building

Needs m68k-amigaos-gcc (GCC 16 used), GNU make, sfdc, fd2sfd, FlexCat and lha.

```sh
git submodule update --init --recursive
make -j4 all
make check     # needs the Python bundled with the Amiga toolchain
make release   # the archive and its readme, in build/muimaster/release
```

`make check` runs the linked 68000 code with modelled OS calls. It does not
establish GUI compatibility or speed on Amiga hardware.

## Documentation

| Document | Content |
|---|---|
| [User guide](docs/user-guide.md) | Installing, switching to a real MUI, uninstalling, preferences, "Behave as", troubleshooting |
| [Developer guide](docs/developer-guide.md) | Supported interface, identity mechanism, known differences, building, tests, clean-room rule, contributing |
| [Programmer reference](docs/reference/README.md) | Library functions, every class with attributes and methods, custom and external classes, differences from MUI 3.8 and MUI 5 |
| [Changelog](CHANGELOG.md) | Release history |
| [Production gates](docs/production.md) | The checkable criteria for version 1.0, as they stood at its release |
| [docs/lean/](docs/lean/README.md) | The development log: rounds, measurements, class split, roadmap |
| [dist/Compatibility](dist/Compatibility) | Compatibility workloads and their limits |
| [tests/native/PERFORMANCE.md](tests/native/PERFORMANCE.md) | Speed measurement method |

The release archive contains the guides, the reference and the changelog as
plain text in `Docs/OpenMUI`.

## Origins

| | |
|---|---|
| **Zune** | The MUI-compatible GUI toolkit of [AROS](https://github.com/aros-development-team/AROS), by The AROS Development Team. |
| **Mushin** | Zune for classic AmigaOS 3 by the amigazen project ([amigazen/mushin](https://github.com/amigazen/mushin)). Zune68, and through it OpenMUI, contains work from it; the files are listed in `ACKNOWLEDGEMENTS`. |
| **Zune68** | Zune ported to classic AmigaOS 3 by Stefan Reinauer ([reinauer/zune68](https://github.com/reinauer/zune68)). |
| **OpenMUI** | The lean edition of Zune68: rewritten classes for 68000-class machines, with MUI 3.8's look, memory use and speed as the target and MUI 3, 4 and 5 programs as the workload. |

The AROS Public License applies to the core (`LICENSE`). The bundled classes
keep their own licences and notices (`LEGAL`, `ACKNOWLEDGEMENTS`). UP-MCC (an
installer option) is by spotUP (MIT; Lucide icons ISC; Inter font SIL OFL 1.1).

## Repository branches

- `aros-upstream` holds the filtered AROS history (component source, layout,
  authorship and dates retained; commit messages carry an `AROS-Commit`
  trailer). `main` is Zune68's work on top of it. `lean` is the OpenMUI line.
- The importer, the path list and the procedure for merging later AROS
  updates are in `tools/upstream/` (`import-aros.py`, `paths.txt`,
  `source.json`, `commit-map`). Use a complete AROS clone and a new output
  directory; never fetch the unfiltered AROS branch into `aros-upstream`.
- TheBar is a git submodule: run `git submodule update --init --recursive`
  after cloning.

GitHub Actions builds and checks every push. A tag such as `v1.2` creates a
draft pre-release with the archive and its readme.
