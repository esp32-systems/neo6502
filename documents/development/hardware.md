# The Neo6502, as a program sees it

From the firmware's source, and its API's document (`api-listing.md` there). **The API's document is the reference for what each function does** : it isn't repeated here.

| | |
| --- | --- |
| CPU | 65C02 at 6.25MHz, with 64K of RAM and nothing else |
| `$0800` | BASIC, copied there when it starts |
| `$FC00` | The kernel : calls to the API, and the start |
| `$FF00-$FF0B` | The API : group, function, error, status, then 8 parameters |
| `$FFFA-$FFFF` | The vectors, which are RAM |

- Writing a group that isn't 0 to `$FF00` does it. The Pico puts 0 there when it is done.
- Bit 7 of `$FF03` is on when Escape has been pressed.
- `$0820` has where a BASIC program goes, and `$0806` runs the one that is there.
- The picture is 320 x 240, at 60Hz, with a byte for each pixel. The low four bits are the background, and the high four are the sprites.
- Sprites, tiles and their pictures are in 32K of the Pico's own, which is address `$FFFF` when loading.
- The sound is four channels, square waves or noise, looked at 50 times a second. Samples are made 252MHz / 32 / 256 = 30762 times a second, but the pitches are worked out as if it was 252000 x 1024 / 32 / 255 = 31623.

A `.neo` file is `$03 "NEO"`, two bytes of version, where to start (`$FFFF` for nowhere), and then blocks. Each is a byte with bit 7 on if there is another, where it goes (`$FFFF` is graphics, `$FFFD` is a BASIC program), its size, a comment that ends with 0, and the bytes.
