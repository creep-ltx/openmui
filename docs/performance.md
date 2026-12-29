# Speed and memory

All figures come from an emulator (FS-UAE, cycle-exact), not from a real Amiga.

![Headline figures](stats/headline.png)

OpenMUI 1.2, measured 2026-12-26 (details in
[docs/lean/measurements.md](lean/measurements.md)): first program 430,320
bytes, each further 186,848-186,912 (MUI-Demo, A1200, OS 3.1); library file 231,648
bytes stripped (1.1: 232,844). In the charts MUI 3.8 and MUI 5 are from
2026-11-25 and Zune68 Beta 7 from 2026-12-27 (emulated, cycle-exact FS-UAE, bars are midpoints of the range over
the instances):

![A600 (68000), OpenMUI's time as a share of MUI 3.8's](stats/speed-a600.png)

![A1200 with a 68030 at 50 MHz, OpenMUI's time as a share of MUI 3.8's](stats/speed-030.png)

## Speed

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
by page) are in [docs/lean/measurements.md](lean/measurements.md). OpenMUI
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
