# The tests

| | Against | |
| --- | --- | --- |
| `python3 source/tests/basic/run_tests.py` | The firmware's own tests | BASIC, and files through it. GitHub runs it |
| `make -C source/components/cpu65c02/test` | Klaus Dormann's | The 65C02. It downloads them |

A run that ends by itself, and leaves a picture to look at :

```
build/neo -headless -speed 0 -frames 200 -type 'print 2+2\n' -screenshot out.ppm
```
