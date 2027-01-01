# The rest

- What all the emulators share (the display, USB, storage, network and so on) is a submodule, `source/shared`, from https://github.com/esp32-systems/components. Clone with `--recurse-submodules`, or the build fetches it. A part in `source/components` is used before one that is there.
- `firmware` : the Neo6502 firmware's own code, for all of the API, with BASIC and the kernel (`include/data`). **Nothing in it is changed**, except that `include/hardware.h` is this project's. `source/scripts/getfirmware.py` copies a newer one.
- `cpu65c02` : from `commander-x16`. `c02_execute.h` is included by `neo_machine.c`, after it has said how memory is read and written. Its debugger is without the 65C816.
- `display`, `keyboard`, `hid`, `usb`, `storage`, `sound`, `network`, `roms` and `common` : from `dragon-beta`. `storage` has `FSSetSize()`, which is new. `roms` isn't used. `source/runtime` is what stands in for the board on the PC, with SDL3.
- `source/neo/main.c` has the options and the main loop, `input.c` the special keys and gamepads, `menu.c` the menu, and `settings.c` what is kept.
- `control` answers `scripts/control.py`, by USB or by TCP.
- A new library part goes in both `source/components/CMakeLists.txt` and `source/runtime/CMakeLists.txt`.
