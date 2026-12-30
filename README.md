# OpenMUI

A free, open-source replacement for MUI on classic AmigaOS 3.x.

MUI is what many Amiga programs use to draw their windows, buttons and lists.
Install OpenMUI and those programs run without MUI, faster and with less memory.
It looks like MUI 3.8 and runs programs written for MUI 3, 4 and 5.

**Needs** AmigaOS 3.1 or newer and a 68000 or better. No FPU.

**Version 1.3b13.** This is a beta. For everyday use, take
[1.2.2](https://github.com/creep-ltx/openmui/releases/tag/v1.2.2).

![The settings program with its About window](docs/openmui-prefs.png)

## Compared with MUI

| A1200, OS 3.1, emulated | OpenMUI 1.2 | MUI 3.8 |
|---|---:|---:|
| Memory, first program | 430 KB | 460 KB |
| Memory, each further program | 187 KB | 211-219 KB |
| Open and close a window | 0.37 s | 0.52 s |
| Add 1,000 rows to a list | 0.2 s | 6.7 s |

More figures, also for MUI 5 and Zune68: [docs/performance.md](docs/performance.md).

- Each program gets the MUI version it asks for. You can change that per program.
- MUI 4 and 5 features are separate files, loaded only when a program uses them.
- NList, TextEditor, TheBar and other common add-on classes are included, and
  UP-MCC with its themes is an option.
- It imports your MUI 3.8 settings and comes in 22 languages.

## Install

1. Download the archive from [Releases](https://github.com/creep-ltx/openmui/releases).
2. Unpack it and double-click *Install*. On OS 3.1 you need Installer 43.3 from Aminet.
3. Restart the Amiga.

A MUI you already have is left alone, and you can switch back or uninstall from
`SYS:OpenMUI`. Help: [user guide](docs/user-guide.md).

## Does my program work?

Tested with more than 120 programs, among them YAM, IBrowse, AmIRC and AmFTP:
[the list](tests/lean/real-programs.md). What differs from MUI:
[differences](docs/reference/differences.md).

Something wrong? Open an [issue](https://github.com/creep-ltx/openmui/issues) with
the program's name, your AmigaOS version and your Amiga model.

## For programmers

- [Developer guide](docs/developer-guide.md) and [reference](docs/reference/README.md)
- [Changelog](CHANGELOG.md)
- Build with GCC for m68k-amigaos, GNU make, sfdc, fd2sfd, FlexCat and lha:

```sh
git submodule update --init --recursive
make -j4 all
make release   # the archive, in build/muimaster/release
```

## Credits and licence

By Tobias Karlsson. Based on Zune by The AROS Development Team, brought to
AmigaOS 3 as [Zune68](https://github.com/reinauer/zune68) by Stefan Reinauer, with
parts of [Mushin](https://github.com/amigazen/mushin) by the amigazen project.
UP-MCC and the Up Rough themes are by spotUP.

OpenMUI is not MUI and is not affiliated with MUI's authors. MUI was created by
Stefan Stuntz; MUI 4 and 5 come from the MUI team. Parts of MUI 3.8 were
disassembled to study compatibility. No MUI code was copied.

AROS Public License (`LICENSE`). The bundled classes keep their own licences
(`LEGAL`, `ACKNOWLEDGEMENTS`).
