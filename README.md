# Answer Book Firmware

Dedicated offline firmware for FoloToy AI Passport hardware. It boots directly
into a lavish fantasy Answer Book, listens only for question duration and sound
energy, turns the page, and shows one random answer.

## Safety

> Never run `idf.py erase-flash`. It destroys the protected `cardid` device
> identity region at `0x356000..0x359fff`.

No hardware write is performed by the build or release scripts. A device must
be identified and checked read-only before a separate flash confirmation.

## Host tests

```bash
cmake -S host_test -B build-host
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

## Firmware build

```bash
. /Users/milekong/esp/esp-idf-v5.5.3/export.sh
idf.py set-target esp32c3
idf.py build
```
