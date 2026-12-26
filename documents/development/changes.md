# Changes, newest first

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
