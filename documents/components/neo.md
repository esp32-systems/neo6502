# The machine : `components/neo`

| | |
| --- | --- |
| `neo_firmware.cpp` | What the firmware needs from the hardware, and is asked to do |
| `neo_machine.c` | The 65C02, its time, and running a frame |
| `neo_run.c` | Frames at the right speed, turbo's share, and pausing |
| `neo_video.c` | The picture. On the board this is on core 1 |
| `neo_sound.c` | The firmware's samples, made into 48000 a second |
| `neo_keyboard.c` | Keys, the mouse, gamepads, and typing by itself |

**The API** is a write to `$FF00`, which calls the firmware's `DSPHandler()` there and then. The 65C02 waits, and no time goes by for it.

**Two languages** : the firmware is C++, and the rest is C. Some functions have the same name in both, such as `SNDInitialise()`, but they aren't the same function. Only `neo_firmware.cpp` includes the firmware's headers, and only `FW...()` functions are used from outside it.

**Time** is the 65C02's cycles, for everything that the firmware does by its clock. If it waits for something in the middle of the API, such as the serial port, `NEOWait()` lets a millisecond go by.

**The picture** is the firmware's own memory, 320 x 240, drawn at the end of each frame. Each pixel is three by three, so it fills the display from top to bottom. A line that is the same isn't drawn again.

**The sound** : the firmware thinks that the Pico plays 31623 samples a second, but it plays 30762. Both are kept, so the pitches are those of a real one.

**Files** : `_Absolute()` works out each name, and none can be outside the Neo's directory.
