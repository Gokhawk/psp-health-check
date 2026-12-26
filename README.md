# PSP Health Check

A small homebrew program that checks the hardware of a PlayStation Portable: useful for an old PSP from the drawer or before buying a used one.
English and Turkish, chosen on the first screen. [Türkçe açıklama](README.tr.md)

| | |
|---|---|
| ![Menu](docs/menu.png) | ![Battery](docs/battery.png) |
| ![Status report](docs/report.png) | ![What to do](docs/advice.png) |
| ![UMD drive](docs/umd.png) | ![Microphone](docs/mic.png) |
| ![CPU and memory](docs/stress.png) | ![Buttons and stick](docs/controls.png) |

*Screenshots from an emulator; battery values and errors in them are examples.*

## What it checks

| Test | What it does |
|---|---|
| **Battery** | Charge, voltage, temperature, reported full capacity against a new battery, voltage graph over time; whether it charges when the charger is plugged in |
| **CPU and memory** | One minute of integer, FPU and VFPU work at 333 MHz, checked every round, then four patterns through the free main memory and the unused part of the video memory |
| **Memory card** | Writes a 32 MB file of its own, reads it back twice, compares every word, deletes it; shows the speeds |
| **Full card capacity** | Optional, on the memory card page: fills the free space, reads it back and deletes it. Finds counterfeit cards that are smaller than they claim |
| **UMD drive** | Reads 48 places spread over a disc twice and compares them; shows errors and the speed. Nothing of the disc is saved |
| **Wi-Fi** | Counts the 2.4 GHz networks in range and shows the strength of the best one |
| **Microphone** | Records three seconds and plays them back |
| **Buttons and stick** | Every button, drift of the stick at rest, and how far it reaches |
| **Screen** | Six plain colours and a gradient, to look for dead pixels, lines and stains |
| **Sound** | An even tone on the left, the right or both sides; whether the headphone socket notices a plug |

The **status report** (triangle button) puts every result next to the value of a healthy PSP of the same model and says what to do about a problem.
The program reads the model by itself; without custom firmware it asks for it. The reference values and where they come from: [docs/REFERENCES.md](docs/REFERENCES.md).

## Privacy

Nothing is collected or sent. The Wi-Fi test only listens for networks: it joins none and reads neither their names nor any address.
The recording of the microphone test stays in memory and is wiped when the page closes. The program reads no user name, account or serial number.
The measurements go to `health.txt` in its own folder, which stays on your memory card; delete it whenever you like.

## Installing

You need a PSP that runs homebrew. Copy the folder to the memory card so that you have

    PSP/GAME/PSPHealthCheck/EBOOT.PBP

and start it from the Game menu. `EBOOT.PBP` comes from a release, or from building it yourself.

## Good to know

- **Copy your card to a PC before the full capacity test.** A counterfeit card loses data when it is written past its real size, and that can hit your games and saves. The test stops at the first loss it notices, but that may be too late. It can take hours; plug in the charger. If the PSP goes off in the middle, start the program again: it removes the leftover files.
- **Capacity is what the battery itself reports**, not a measurement, and some batteries may report wrong values. For a real picture leave the battery page open for an hour without the charger.
- The memory test covers the memory that is free for programs, not the part the system uses. The normal card test is a sample, not a scan of the whole card.
- Only the PSP-3000 and the PSP Go have a built-in microphone. The PSP Go has no UMD drive, the PSP Street no Wi-Fi: the report leaves out what a model does not have.
- The VFPU has no reference value from a PC: every round is compared with the first one, so it finds unstable hardware but not a fault that is always the same.
- "No errors" means none were found in this run. It is not a guarantee.
- The program runs in user mode, changes no settings and opens no file outside its own folder. Do not remove the card during the card tests.

## Tested on

- PSP-3000, firmware 6.61: everything except the UMD drive and the full card capacity. **These two have only run in PPSSPP so far.**

Reports from other models are welcome.

## Building

With the [PSPDEV](https://pspdev.github.io/) toolchain in the path:

    make

`tools/emulator_test.sh` runs a scripted session in PPSSPPHeadless and takes screenshots. With `-DFAULT` it plants errors to prove that the checks find them; `-DFAKE_BATTERY` fills the battery page and `-DFAKE_MODEL=n` pretends to be another model (`-DFAKE_WIFI`, `-DFAKE_MIC=2`, `-DFAKE_JACK`, `-DFAKE_CHARGER=1` or `2` and `-DFAKE_FILL` do the same for the other pages; `DISC=file.iso` puts a disc into the drive) (0: PSP-1000, 1: 2000, 2: 3000, 4: Go, 10: Street, -1: unknown). `tools/mkart.py` draws the icon and the background of the menu; `tools/mkfont.py` and `tools/expect.c` make `src/font.h` and the values in `src/expect.h`.

## Contributors

- [Gokhawk](https://github.com/Gokhawk): idea, design decisions and the tests on a real PSP
- [Claude](https://claude.com/claude-code) (Anthropic): code, drawings and documentation

This is an **AI-assisted** project: the code was written with Claude Code.

## Licence

[MIT](LICENSE). The built program also contains parts of PSPSDK (BSD), newlib and pthread-embedded (LGPL); their licences are in the release package. The letters come from the DejaVu fonts, see [docs/FONT-LICENSE.txt](docs/FONT-LICENSE.txt).

Not affiliated with or endorsed by Sony. "PSP" and "PlayStation" are trademarks of Sony Interactive Entertainment.
