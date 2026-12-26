# What it doesn't do

## What it hasn't got

- **The firmware's serial link**, which `nxmit` sends programs to. `control.py` puts files on it, and does more. A program can still use the serial port.
- **The pins** are only on the board. On a PC a program that uses I2C or SPI is told that it failed, which BASIC calls "Hardware Error", and inputs are 0.
- Of the pins that can be analogue inputs on a Neo6502, only 8 can be on the board. The others read 0.
- **The 65C02's bus**. It is a program here, so nothing can be connected to it.

## What differs

- **The API takes no time.** On a real one, the 65C02 waits while a big picture is drawn or a file is read. Here the clock stops until it is done. On the board a very big one can still make a frame late.
- The 65C02 is at exactly 6.25MHz. A real one is about that.
- The colours have 24 bits. A real one has 16.
- Files are in a directory of the SD card, not on a USB key.
- A gamepad's A, B, X and Y are where they are on a Super Nintendo's. On a real Neo6502 it depends on the kind of pad.
