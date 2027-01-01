# Changes, newest first

## 1st January 2027 : version 1.6

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.5

- **On the SD card, everything but the ROMs is in `/software/neo6502`**, which was `/neo6502`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/neo6502`.
- **The 65C02's decimal `SBC` is right for bytes that aren't decimal** (with a digit from A to F) as well : `$00 - $0F` is `$8B`, not `$9B`. No program is known to need it. Found by the published tests of each opcode, in the Foenix F256's emulator.
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- **On the board a program finds its other files**, as they are in `/software/neo6502` now.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.4

- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.
- **`control.py` can say where a system's ROMs go on the SD card**, as they are now in `/systems/roms/<project>`. This one has none, so the emulator itself hasn't changed.
- **The menu's lists start in `/neo6502`**, if it is there and nothing has been chosen yet, and not at the top of the card.
- **The lists of files show everything.** What can't be used here is grey, after the rest.

## 28th December 2026 : version 1.3

- **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift, on a board that has the launcher.
- **`control.py` is the same in every one of these emulators.** What is only for this one is in `machine.py`, beside it. All the commands are in `documents/control.md`. Some have changed : joysticks are numbered from 1, `load <file>`, for one on the storage, is `start`, `run` takes its frames in decimal. It can `try` a file from the PC, and `shot` takes PNG or PPM.
- **The debugger's keys are the same in every one of these emulators.** Up and Down move its memory, and Escape runs it. They are all in `documents/usage.md`.
- **The debugger's cycles are those since the frame began**, in decimal.
- **The debugger's names are green and its values cyan**, in columns.

## 26th December 2026 : version 1.2

- **The board's UEXT connector works as the Neo6502's does** : pins as inputs and outputs, an analogue input (pin 8), I2C and SPI. Its pins are the same ones.
- **The firmware's serial link, for `nxmit`, is taken out**, as `control.py` does what it did. A program can still use the serial port, which on a PC is TCP port 6511 (`-uart`).

## 26th December 2026 : version 1.1

- **The Neo6502's games and examples are here**, in `examples`, and in the releases.
- **The board's green LED flashes while something loads.**
- **In a list of files, a letter goes to the first name that starts with it**, and again to the next.

## 25th December 2026 : version 1.0

- **Version 1.0 is released.**

## 25th December 2026

- **The first version** : the Neo6502's API, from its firmware's own code, with BASIC, on the PC and the board.
