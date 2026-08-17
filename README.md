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

## Visual text assets

All visible Chinese copy is rendered as native-resolution bitmap artwork instead
of a runtime device font. Fixed screen copy is composited into the six 240x320
backgrounds, while every answer has its own 160x104 indexed image. This keeps the
large gold serif treatment crisp and removes the old generic 16 px Chinese font.

The committed PNG files are sufficient for a normal firmware build. To regenerate
them after changing copy or answers, install Source Han Serif SC and Source Han
Sans SC, then run:

```bash
python3 tools/render_text_art.py \
  --answers assets/source/answers.txt \
  --output assets/source/text_art \
  --serif-heavy /path/to/SourceHanSerifSC-Heavy.otf \
  --serif-semibold /path/to/SourceHanSerifSC-SemiBold.otf \
  --sans /path/to/SourceHanSansSC-Medium.otf
```

The generated manifest binds the PNG set to the exact answer corpus. A build fails
if the text file and answer artwork no longer match.

## Release package

After a successful build, create a checksummed package without opening a serial
port or writing hardware:

```bash
python3 scripts/release.py --no-build
```

Version 0.1.3 also produces
`releases/answer-book-firmware-v0.1.3-esp32c3-web.bin`. Select this one file in
the FoloToy landing-page Web Flasher and write it at address `0x0`. It contains
the bootloader, partition table, application, and an ABRP resource seed. The
seed is stored at `0x1b0000` inside unused factory-app space and is copied on
first boot to the `answer_assets` partition at `0x360000`.
The fixed seed address deliberately leaves about 1 MB of app-growth headroom;
the release check prevents future application growth from crossing into it.

The Web image is rejected during packaging unless it ends strictly before
`0x356000`; it contains no byte from the protected identity range
`0x356000..0x359fff`. The package also retains split images for development:
bootloader at `0x0`, partition table at `0x8000`, application at `0x10000`, and
resources at `0x360000`. Never use a full-chip erase.

## Answer corpus

The 24 answers live in `assets/source/answers.txt`. After editing that UTF-8 file,
regenerate the text artwork before building. Duplicate, empty, overlong, or stale
answer sets fail generation instead of reaching the device.
