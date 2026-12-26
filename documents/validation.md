# What was tried

On the PC, 25th December 2026, unless it says otherwise. Nobody has listened to it.

## The firmware's own tests

All six of the Neo6502's own tests of BASIC and its files pass (`development/tests.md`).

## Its examples

All 51 of the BASIC programs in the Neo6502's `examples` and its emulator's storage were run, and each one's picture was looked at.

| | |
| --- | --- |
| Asteroids, Atic Atac, Breakout, Frogger, Galaxians, Invaders, Number Grab | They start. They weren't played |
| The balls, cube, tiles, sprites, blitter and graphics demonstrations | Right |
| `clockspeed` | 6.23MHz |
| `clock`, `i2cblock`, `nunchuck` | "Hardware Error" on a PC, as there is no I2C |
| `mixedassembler` | A syntax error at the same place as on the Neo6502's own emulator |
| `assembler` | Stops, as it needs graphics that it doesn't load |

The three assembly examples run too. `melody` was measured : each pitch is what the Pico's arithmetic gives, about 4% low.

## The rest

| | |
| --- | --- |
| The 65C02 | Klaus Dormann's functional and extended tests |
| Keys | Typing, SHIFT, backspace, Escape, and a British keyboard's quotes |
| The mouse and a gamepad | With programs that show them |
| The menu, debugger, restarting | All work |

## Windows

With Wine, the tiles demonstration leaves exactly the same picture as on Linux.

## On the board

At full speed, 60 frames a second.

| | Core 0 |
| --- | --- |
| BASIC, waiting for a key | 18% |
| Frogger | 22% |
| Atic Atac, and the balls | 21% |
| Galaxians | 20% |
| Turbo | 31MHz, five times as fast |

## The UEXT connector

26th December 2026.

- **The serial port**, on the PC (`python3 source/tests/serial.py`) : right. The firmware's link takes 3000 bytes as `nxmit` sends them, refuses a damaged packet, and saves a file. Then BASIC sends, and receives.
- **On the board, with nothing connected to it** : pins 7 to 10 go high and low as outputs, the I2C lines are held high as inputs, pin 8 gives an analogue level, a search finds no I2C devices and takes a third of a second, and SPI sends and receives 200 bytes. No real device, nor `nxmit` itself, has been tried.
