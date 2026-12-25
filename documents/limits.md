# What it doesn't do

## What it hasn't got

- **The pins** : GPIO, analogue inputs, I2C and SPI. A program that uses one is told that it failed, which BASIC calls "Hardware Error".
- **The 65C02's bus**. It is a program here, so nothing can be connected to it.
- On the PC, the serial port. On the board it is UEXT's, but it hasn't been tried with anything connected.

## What differs

- **The API takes no time.** On a real one, the 65C02 waits while a big picture is drawn or a file is read. Here the clock stops until it is done. On the board a very big one can still make a frame late.
- The 65C02 is at exactly 6.25MHz. A real one is about that.
- The colours have 24 bits. A real one has 16.
- Files are in a directory of the SD card, not on a USB key.
- A gamepad's A, B, X and Y are where they are on a Super Nintendo's. On a real Neo6502 it depends on the kind of pad.
