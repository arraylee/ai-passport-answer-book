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

The microphone is sampled at 16 kHz. A question is accepted only when the button
is held for at least 2.0 seconds and speech is detected for at least 300 ms above
`-42 dBFS`; this is a practical digital microphone threshold, not an acoustic SPL
measurement. It can be tuned after the first hardware listening test.

The listening screen uses the measured level to animate the microphone body and
purple-gold halos; it intentionally has no progress bar. After 60 seconds without
button activity, the backlight turns off. The next button press only wakes the
screen, so a wake-up tap cannot accidentally create a too-short question.

## Release package

After a successful build, create a checksummed package without opening a serial
port or writing hardware:

```bash
python3 scripts/release.py --no-build
```

The package contains the bootloader, partition table, application image, manifest,
and [hardware smoke-test checklist](docs/hardware-smoke-test.md). The flash layout
ends well before the protected `cardid` region.

## Answer corpus

Development answers live in `assets/source/answers.txt`. Replace that UTF-8 file
with the final licensed or user-provided corpus and rebuild; duplicate, empty, or
overlong lines fail generation instead of reaching the device.
