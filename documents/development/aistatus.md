# Where it has got to

**Version 1.1 is released**, and its own files were tried on Linux, Windows (Wine) and the board, where it keeps to full speed (26th December 2026).

For whoever picks this up. Read it first, then `plans.md`.

**It works** : the Neo6502's API, BASIC and all of its examples, on the PC and at full speed on the board. `../todo.md` has what is left.

- `../validation.md` has what was tried. Nobody has listened to the sound.
- The firmware that `components/firmware` is from is https://github.com/paulscottrobson/neo6502-firmware, with the examples and the tools that make `.bas` and `.neo` files. There is no copy here now.
- **Don't change `components/firmware`.** What it needs is in `components/neo/src/neo_firmware.cpp`. A newer one is copied by `source/scripts/getfirmware.py`.

## The rules

- `/aux/systems/common/reference.md` is how everything is done here.
- **The board isn't yours.** The owner has to say, each time, and `/aux/systems/board.md` says who has it.
