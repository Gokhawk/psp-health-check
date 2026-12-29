# PSP Health Check

A small homebrew program that checks the hardware of a PlayStation Portable: useful for an old PSP from the drawer or before buying a used one.
English and Turkish, chosen on the first screen. [Türkçe açıklama](README.tr.md)

**[Download the latest release](https://github.com/Gokhawk/psp-health-check/releases/latest)**: get the zip under "Assets" and copy its `PSP` folder to the root of the memory card.

| | |
|---|---|
| ![Menu](docs/menu.png) | ![Battery](docs/battery.png) |
| ![Status report](docs/report.png) | ![What to do](docs/advice.png) |
| ![UMD drive](docs/umd.png) | ![Microphone](docs/mic.png) |
| ![CPU and memory](docs/stress.png) | ![Buttons and stick](docs/controls.png) |
| ![Game load](docs/load.png) | ![First page](docs/start.png) |
| ![Good to know: battery](docs/info-battery.png) | ![Good to know: Wi-Fi](docs/info-wifi.png) |

*Screenshots from an emulator; battery values and errors in them are examples.*

**On a real PSP-3000** (in Turkish), taken with L + R + SELECT; the text report of that run: [docs/sample-health.txt](docs/sample-health.txt). Its 53 minutes of game load ran with an earlier, heavier scene at 20 pictures a second; the released one runs at 30

| | |
|---|---|
| ![Status report on a PSP-3000](docs/real-report.png) | ![Battery after 53 minutes of game load](docs/real-battery.png) |
| ![Memory card test on a PSP-3000](docs/real-card.png) | ![Game load on a PSP-3000](docs/real-load.png) |
| ![Full capacity test of a failing card](docs/real-fault.png) | An old 4 GB Memory Stick: the short test found nothing, the full capacity test found 366 wrong blocks of 256 KB |

## What it checks

| Test | What it does |
|---|---|
| **Battery** | Charge, voltage, temperature, reported full capacity against a new battery, voltage graph over time; whether it charges when the charger is plugged in, and whether the voltage fits the percentage (a charge can end early while the gauge says 100 %, and a battery can be nearly empty while it still says 28 %) and does not fall in jumps. Optional **game load** (△): a 3D scene, a busy CPU at 333 MHz and quiet sound show how long the battery lasts in games, and the graphics chip is checked with a picture that must always come out the same |
| **CPU and memory** | One minute of integer, FPU and VFPU work at 333 MHz, checked every round, then four patterns through the free main memory and the unused part of the video memory |
| **Memory card** | Writes a 32 MB file of its own, reads it back twice, compares every word, deletes it; shows the speeds. Then 4 KB and 64 KB pieces in a random order: how long a small read takes, as in games. There is no reference for these yet, so they are shown without a verdict |
| **Full card capacity** | Optional, on the memory card page: fills the free space, reads it back and deletes it. Finds counterfeit cards that are smaller than they claim |
| **UMD drive** | Reads 48 places spread over a disc twice and compares them; shows errors and the speed. Nothing of the disc is saved |
| **Wi-Fi** | Counts the 2.4 GHz networks in range and shows the strength of the best one |
| **Microphone** | Records three seconds and plays them back |
| **Buttons and stick** | Every button, drift of the stick at rest, and how far it reaches |
| **Screen** | Six plain colours and a gradient, to look for dead pixels, lines and stains |
| **Sound** | An even tone on the left, the right or both sides; whether the headphone socket notices a plug |

**Good to know** (square button, in the menu for the selected part and on most test pages): short background on every part except CPU and memory, for example why the battery percentage can be wrong, how counterfeit cards behave or why a PSP does not join a modern Wi-Fi network. The status report leads there too.

The **status report** (triangle button) puts every result next to the value of a healthy PSP of the same model and says what to do about a problem.
The program reads the model by itself; without custom firmware it asks for it. The reference values and where they come from: [docs/REFERENCES.md](docs/REFERENCES.md).

## Privacy

Nothing is collected or sent. The Wi-Fi test only listens for networks: it joins none and reads neither their names nor any address.
The recording of the microphone test stays in memory and is wiped when the page closes. The program reads no user name, account or serial number.
The measurements go to `health.txt` and, from the battery page and the game load, every ten seconds to `battery.csv` (for a graph on a PC). Both are in its own folder and stay on your memory card; delete them whenever you like. L + R + SELECT saves a picture of the screen there.

## Installing

You need a PSP that runs homebrew. Copy the `PSP` folder of the [release](https://github.com/Gokhawk/psp-health-check/releases/latest) to the root of the memory card so that you have

    PSP/GAME/PSPHealthCheck/EBOOT.PBP

and start it from the Game menu. You can also build it yourself.

## Battery graph on a PC

`tools/plot_battery.py` turns `battery.csv` into pictures, one for every start of the program that wrote measurements: voltage, percentage, remaining mAh, temperature and the speed of the game load. From ten minutes on it also works out the use in mAh per hour and how long a full battery would last.
It needs Python 3 and [Matplotlib](https://matplotlib.org/).

    python3 tools/plot_battery.py battery.csv

The PNG files appear next to the CSV file; `--show` after the file name opens windows instead.

![Battery graph of 53 minutes of game load](docs/plot.png)

## Good to know

- **Copy your card to a PC before the full capacity test.** A counterfeit card loses data when it is written past its real size, and that can hit your games and saves. The test stops at the first loss it notices, but that may be too late. It can take hours; plug in the charger (on the battery it needs at least 20 % and 3.55 V). If the PSP goes off in the middle, start the program again: it removes the leftover files.
- **Capacity is what the battery itself reports**, not a measurement, and some batteries may report wrong values. For a real picture leave the battery page open for an hour without the charger, or run the game load for at least 30 minutes. Games differ: the result is an estimate. The game load stops by itself at 3.50 V, when the battery is nearly empty whatever the gauge says.
- **A wrong gauge can be set right.** One PSP-3000 fell from 10 % to 0 % in 11 seconds. After running empty once and a full charge with the PSP off it went down evenly, 20 % to 0 % in 31 minutes on the battery page. This does not bring back lost capacity, and an empty battery wears faster: do it only when the percentage is wrong.
- The memory test covers the memory that is free for programs, not the part the system uses. The normal card test is a sample, not a scan of the whole card.
- Only the PSP-3000 and the PSP Go have a built-in microphone. The PSP Go has no UMD drive, the PSP Street no Wi-Fi: the report leaves out what a model does not have.
- The VFPU has no reference value from a PC: every round is compared with the first one, so it finds unstable hardware but not a fault that is always the same.
- "No errors" means none were found in this run. It is not a guarantee.
- The program runs in user mode, changes no settings and opens no file outside its own folder. Do not remove the card during the card tests.

## Tested on

- PSP-3000, firmware 6.61: everything except the UMD drive, **which has only run in PPSSPP so far.** The full capacity test found a card that really was failing.

Reports from other models are welcome.

## Building

With the [PSPDEV](https://pspdev.github.io/) toolchain in the path:

    make

`tools/emulator_test.sh` runs a scripted session in PPSSPPHeadless and takes screenshots. With `-DFAULT` it plants errors to prove that the checks find them; `-DFAKE_BATTERY` fills the battery page and `-DFAKE_MODEL=n` pretends to be another model (`-DFAKE_EMPTY` and `-DFAKE_JUMP` next to it give a wrong gauge, `-DFAKE_WIFI`, `-DFAKE_MIC=2`, `-DFAKE_JACK`, `-DFAKE_CHARGER=1` or `2` and `-DFAKE_FILL` do the same for the other pages; `DISC=file.iso` puts a disc into the drive) (0: PSP-1000, 1: 2000, 2: 3000, 4: Go, 10: Street, -1: unknown). `tools/mkart.py` draws the icon and the background of the menu; `tools/mkfont.py` and `tools/expect.c` make `src/font.h` and the values in `src/expect.h`.

## Contributors

- [Gokhawk](https://github.com/Gokhawk): project lead: idea, feature and design decisions, battery graph script, testing and bug finding on a real PSP, releases
- [Claude](https://claude.com/claude-code) (Anthropic): code of the PSP program, fixes in the graph script, drawings and documentation

This is an **AI-assisted** project: the PSP program was written with Claude Code.

## Licence

Copyright (C) 2026 Gokhawk. Licensed under the [GNU GPL, version 3 or later](LICENSE). Versions up to V1.2.1 were released under the MIT licence. The built program also contains parts of PSPSDK (BSD), newlib and pthread-embedded (LGPL); their licences are in the release package, their sources in [docs/LIBRARIES.txt](docs/LIBRARIES.txt). The letters come from the DejaVu fonts, see [docs/FONT-LICENSE.txt](docs/FONT-LICENSE.txt).

Not affiliated with or endorsed by Sony. "PSP" and "PlayStation" are trademarks of Sony Interactive Entertainment.
