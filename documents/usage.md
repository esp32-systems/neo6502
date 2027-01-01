# Using it

It runs programs for Olimex's Neo6502, without having one. A Neo6502 is a 65C02, and a Raspberry Pi Pico that does everything else when the 65C02 asks it to (its API). This has the same API, from the same code, so its BASIC, C, Pascal and assembler programs work. What it hasn't got is the pins : see `limits.md`.

## On a PC

```
make -C source/neo emulator
build/neo -load game.neo
```

It needs a C and C++ compiler, CMake and SDL3. `build/neo --help` lists the options.

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | Start one that is on the storage |
| `-load <file>` | A program from the PC : a `.neo` file, or BASIC's |
| `-run <path>` | One on the storage |
| `-keyboard <country>` | `us`, `gb`, `ch`, `de`, `fi`, `fr`, `it` or `sw` |
| `-turbo` | The CPU as fast as it will go |
| `-speed <n>` | Times real speed, 1 to 16. 0 is flat out |
| `-type <text>` | Type it when BASIC is ready. `\n` is Enter |
| `-frames <n>` `-screenshot <file>` `-dump <file>` | Run for so long, then save the picture, or the memory |
| `-samples <file>` | Save the sound, instead of playing it |
| `-debug` | Start in the debugger |
| `-storage <dir>` `-headless` `-control [port]` | Where the "SD card" is, no window, and `control.py` |

## Its files

A Neo6502 has a USB key. Here it is the directory `/software/neo6502` on the board's SD card, or the PC's storage, which is the directory that it was started in. A program can't see or change anything outside it.

`examples` has the Neo6502's own programs, by Paul Robson and others. Copy what is in one of its directories to `/software/neo6502`, or on the PC add `-storage examples/games` and the like :

- `games` : Asteroids, Atic Atac, Breakout, Frogger, Galaxians, Invaders, Number Grab and Squash. `run "frogger.bas"`.
- `demos`, and `basic`, which shows how things are done in BASIC.
- `assembly` : sources, for `64tass`.

In BASIC, `cat` lists them, `load "name.bas"` and `run` run one, and `save "name.bas"` keeps one. The Neo6502's own documents, at http://www.neo6502.com, have the rest.

`.bsc` files are BASIC as text, and must be made into `.bas` with the Neo6502's `makebasic.zip` first.

## Keys

It is a PC's keyboard, so all of them are where they are. These are the emulator's own :

| | |
| --- | --- |
| Ctrl-F11 | The menu |
| Scroll Lock | The debugger |
| Ctrl-F12 | Turbo |
| Ctrl-Escape | Restart, as if it was turned off and on |

Escape stops a BASIC program. The number pad is the numbers. The mouse is the Neo's mouse, and up to four gamepads are its gamepads.

## The debugger

| | |
| --- | --- |
| Scroll Lock | Stop, and run again |
| F5, Escape | Run |
| F7, F8 | One instruction, or over a call |
| F9 | A breakpoint at the top line, or none |
| F2 | Back to where it is |
| F1 | Restart |
| 0-9, A-F | The code's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab, held | The picture |

## The UEXT connector

**On the board** it is wired as the Neo6502's is, at 3.3V : 1 is 3.3V, 2 ground, 3 and 4 the serial port (sends, receives), 5 and 6 I2C (clock, data), 7 to 10 SPI (in, out, clock, select). Each can be an input or output instead, by its number, as on a Neo6502. Only pin 8 can be an analogue input.

**On a PC** only the serial port is there : start it with `-uart`, and connect to port 6511 on the same computer.

## The menu

- **Run a program** restarts it with a `.neo` or `.bas` file, and makes the file's directory the current one, so that it finds the rest of its files.
- **Keyboard** is its country, from the next restart.
- **CPU** : "Turbo" gives the 65C02 all the time there is, about 31MHz on the board. The clock, the sound and the frames stay as they were.

What you choose is kept in `neo6502.cfg`, beside its files.

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts programs, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py shot   save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
