# Changelog

Newest first. More detail: [the long version](docs/lean/changelog-full.md).

## Next

- README, changelog and readmes made much shorter.
- Fixed: `OpenMUI.readme` still said that MUI's code was never read. Parts of MUI
  3.8 were disassembled to study compatibility. No MUI code was copied.

## 1.3b11 (2026-12-29, beta)

- Fixed a crash when a program set a text field's maximum length to 0.
- Fixed a hang with two requesters open at once.
- Fixed a window that did not open when a picture in it was missing.
- Fixed lists that opened with their first two rows out of sight.
- List entries added together, and equal ones in a sorted list, come in MUI's order.
- Programs are told when the active row moves or a menu item changes.
- Sorting a list takes about half the comparisons.

## 1.3b10 (2026-12-28, beta)

- Scrollbars in both side borders of a window.
- The screen chooser works from the keyboard.
- Fixed lists that did not get the keys.

## 1.3b9 (2026-12-27, beta)

- Fixed Voyager's pages when they are scrolled.

## 1.3b8 (2026-12-27, beta)

- The amigazen project is credited for the parts that come from Mushin.

## 1.3b1 to 1.3b7 (2026-12-27, beta)

- The mouse wheel and the middle mouse button scroll groups.
- Undo and redo in text fields: Amiga-Z and Shift-Amiga-Z.
- Workbench can reset its screen while programs run (needs `screennotify.library`).
- Title bar buttons follow ReFrame or VisualPrefs.
- New classes: Guigfx, GIFAnim, Urltext, Popplaceholder, Pophotkey, Newstring,
  LayGroup, BetterBalance, NumericString, NumericList and ColorSlider.
- More of MUI 4 and 5: context menus, double clicks, drawing without flicker.
- Themes can be set from the Shell.
- Fixed YAM 2.10's nightly builds, which refused to start.
- Files with Zune names are renamed. Settings are kept.

## 1.2.2 (2026-12-27)

- Fixed the mouse wheel on OS 3.2.

## 1.2.1 (2026-12-27)

- Fixed dragging of list entries.

## 1.2 (2026-12-26)

- Faster frames, themes, lists and program starts.
- Windows larger than the screen open with scrollbars.
- UP-MCC 5.3.0. The earlier one crashed a 68000.
- NList 0.128, TextEditor 15.56 and BetterString 11.36.
- Text input with several lines.
- Many fixes for crashes, hangs and low memory.

## 1.1 (2026-12-23)

- One archive and one installer, with UP-MCC and the themes as options.
- UP-MCC 5.1.6.
- OpenMUI's own `muiscreen.library`.
- Fixed "Use real MUI" on systems with MUI 5.

## 1.0 (2026-11-19)

- First release.
