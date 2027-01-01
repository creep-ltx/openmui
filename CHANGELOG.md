# Changelog

What you will notice, newest first. Programmers find the details in
[the long version](docs/lean/changelog-full.md).

## Next

- New: a panel for choosing a screen mode, as in MUI 5.
- New: a graph that draws values over time, for programs that want to show load
  or speed.
- Programs can now find out why something could not be opened, for example that
  a part is missing or the memory is full.
- The settings program saves about twice as fast, and can save even if an
  add-on's settings page does not work.
- The Tab key goes through a window in the right order also after a program has
  added buttons or fields to it.
- Programs that give their colours back late when a window closes do it
  correctly now.
- Programs that keep their own files in MUI's settings drawer find that drawer.
- Hidden functions that programs by MUI's own authors use now work.

## 1.3b13 (2026-12-30, beta)

- The program RAWCon starts now. It closed at once without a message.
- The program PhotoFolio opens its window now. It hung while starting.

## 1.3b12 (2026-12-29, beta)

- Programs made for MUI 5 whose windows have tabs open now. Some of them
  could not open their window at all.
- Those tabs look much more like MUI 5's: they fill the whole row, the names are in the
  middle, and the empty strip above them is gone.
- Changing tab is about four times faster there (measured in an emulator).
- A list can no longer be scrolled past its end into an empty page.
- Scrollbars that a program makes itself for a list now move in the right steps.
- Shorter and plainer README, changelog and readmes.
- Corrected a readme that said MUI's code was never read. Parts of MUI 3.8 were
  disassembled to study compatibility. No MUI code was copied.

## 1.3b11 (2026-12-29, beta)

- Fixed a crash in some text fields.
- Fixed a program hanging when it asked two questions at once.
- Fixed a window that would not open if a picture in it was missing.
- Fixed lists that opened with the first two lines hidden.
- Lists show their lines in the same order as with MUI.
- Sorting a long list takes less work.

## 1.3b10 (2026-12-28, beta)

- Windows can have a scrollbar on both sides.
- You can choose a screen with the arrow keys and Return.
- Fixed lists that did not react to the keyboard.

## 1.3b9 (2026-12-27, beta)

- Fixed scrolling in the web browser Voyager.

## 1.3b8 (2026-12-27, beta)

- Thanks to the amigazen project, whose work is part of OpenMUI.

## 1.3b1 to 1.3b7 (2026-12-27, beta)

- The mouse wheel scrolls more things. So does holding the middle mouse button.
- Undo and redo in text fields: Amiga-Z and Shift-Amiga-Z.
- Workbench can change its screen mode while programs are running. This needs
  `screennotify.library` from Aminet.
- The buttons in the title bar match your ReFrame or VisualPrefs theme.
- iGame, AmigaGPT, YAM, SimpleMail, AmIRC and Voyager find more of what they need
  without extra downloads.
- More programs written for MUI 4 and 5 work as they should.
- Fixed new versions of YAM 2.10, which refused to start.

## 1.2.2 (2026-12-27)

- Fixed the mouse wheel on AmigaOS 3.2.

## 1.2.1 (2026-12-27)

- Fixed dragging lines in a list with the mouse.

## 1.2 (2026-12-26)

- Faster: programs start, draw and fill their lists quicker.
- A window too large for the screen opens with scrollbars. Before, it did not open.
- Fixed UP-MCC, which crashed on a 68000.
- Many fixes for crashes, hangs and low memory.

## 1.1 (2026-12-23)

- Everything in one archive with one installer.
- Fixed "Use real MUI" for those who have MUI 5.

## 1.0 (2026-11-19)

- First release.
