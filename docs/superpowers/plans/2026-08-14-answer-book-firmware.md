# Answer Book Dedicated Firmware Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a new offline ESP32-C3 firmware that boots directly into a lavish fantasy Answer Book, validates a held spoken question, plays a page-turn reveal, and displays a random answer.

**Architecture:** Pure-C core modules own audio measurement, session validation, and answer selection. ESP-IDF platform adapters own the ST7789/LVGL display, three-button ADC ladder, ES8311 microphone, clock, and hardware randomness. A single app composition root passes compact state snapshots to an LVGL presentation layer that combines flash-resident fantasy artwork with live text and meter overlays.

**Tech Stack:** C11, ESP-IDF 5.5.3, ESP32-C3, LVGL 9.5, esp_lvgl_port, ES8311 through esp_codec_dev, I2S, ADC oneshot, CMake/CTest, Python 3/Pillow, Unity-style host assertions.

**Spec:** `docs/superpowers/specs/2026-08-14-answer-book-firmware-design.md`

## Global Constraints

- This is a new dedicated firmware; do not include the badge home, BLE, profiles, tokens, pets, old games, image transfer, or cloud services.
- Boot directly into the Answer Book.
- Idle and answer copy is exactly `按住右侧任意按键`.
- All three ADC-ladder buttons start a question; the button that starts a session owns it until release.
- A session needs at least 2,000 ms hold time, at least 300 ms above `-42 dBFS`, and a peak above `-32 dBFS`.
- Analyze 16 kHz, 16-bit mono PCM in 20 ms frames after removing each frame's DC mean.
- Do not retain or transmit question audio.
- Preserve `cardid` at `0x356000..0x359fff`; never add an erase-flash operation.
- Use lavish fantasy artwork in flash and lightweight LVGL overlays; avoid full-screen transform layers at runtime.
- Do not flash hardware during implementation. Flashing requires a later device/port readback and separate confirmation.
- Treat warnings as errors in host and ESP-IDF builds.
- Use English commit messages.

## File map

```text
CMakeLists.txt                         ESP-IDF project and generated assets
sdkconfig.defaults                    ESP32-C3, 8 MB flash, LVGL configuration
partitions.csv                        app plus protected legacy cardid
main/main.c                           app_main entry
components/core/                      pure audio/session/picker logic
components/platform/                  ESP32 board, display, button, microphone adapters
components/ui/                        LVGL presentation and generated artwork/font sources
components/app/                       FreeRTOS composition root and event loop
assets/source/answers.txt             replaceable UTF-8 answer corpus input
tools/build_answers.py                validates corpus and generates C table/glyph list
tools/build_visual_assets.py          generates 240 x 320 fantasy RGB565 backgrounds
host_test/                            CMake host tests for all pure logic
tools/tests/                          Python asset-pipeline tests
scripts/release.py                    build-only release packaging and manifest
```

---

### Task 1: Scaffold the dedicated ESP-IDF and host-test project

**Files:**
- Create: `CMakeLists.txt`
- Create: `sdkconfig.defaults`
- Create: `partitions.csv`
- Create: `main/CMakeLists.txt`
- Create: `main/main.c`
- Create: `components/core/CMakeLists.txt`
- Create: `components/platform/CMakeLists.txt`
- Create: `components/ui/CMakeLists.txt`
- Create: `components/app/CMakeLists.txt`
- Create: `components/app/include/answer_book/app.h`
- Create: `host_test/CMakeLists.txt`
- Create: `README.md`

**Interfaces:**
- Consumes: ESP-IDF 5.5.3 from `/Users/milekong/esp/esp-idf-v5.5.3`.
- Produces: `void answer_book_app_run(void)` and a host-test build that later tasks extend.

- [ ] **Step 1: Create a scaffold test that expects the pure-core test target**

Create `host_test/test_scaffold.c`:

```c
#include <stdio.h>

int main(void)
{
    puts("answer book host scaffold ready");
    return 0;
}
```

- [ ] **Step 2: Configure before implementation and verify it fails**

Run: `cmake -S host_test -B build-host`

Expected: FAIL because `host_test/CMakeLists.txt` does not exist yet.

- [ ] **Step 3: Add the minimal project and protected partition layout**

Use this partition layout exactly:

```csv
# Name,          Type, SubType, Offset,   Size
nvs,             data, nvs,     0x9000,   0x6000
phy_init,        data, phy,      0xF000,   0x1000
factory,         app,  factory,  0x10000,  0x300000
legacy_cardid,   data, nvs,      0x356000, 0x4000
```

Set `PROJECT_VER` to `0.1.0`, define `EXTRA_COMPONENT_DIRS` for `core`, `platform`, `ui`, and `app`, and keep Bluetooth disabled in `sdkconfig.defaults`. `main.c` must only call `answer_book_app_run()`.

- [ ] **Step 4: Configure and run the scaffold test**

Run:

```bash
cmake -S host_test -B build-host
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

Expected: one passing `scaffold` test.

- [ ] **Step 5: Commit**

```bash
git add CMakeLists.txt sdkconfig.defaults partitions.csv main components host_test README.md
git commit -m "build: scaffold dedicated answer book firmware"
```

### Task 2: Implement frame audio measurement and session validation

**Files:**
- Create: `components/core/include/answer_book/audio_meter.h`
- Create: `components/core/src/audio_meter.c`
- Create: `host_test/test_audio_meter.c`
- Modify: `host_test/CMakeLists.txt`
- Modify: `components/core/CMakeLists.txt`

**Interfaces:**
- Consumes: signed 16-bit mono PCM frames and frame duration in milliseconds.
- Produces: `ab_audio_meter_reset`, `ab_audio_meter_push`, `ab_audio_meter_snapshot`, `ab_audio_level_units`, and `ab_audio_is_valid`.

- [ ] **Step 1: Write failing boundary and DC-removal tests**

Define the public types and exercise them from `host_test/test_audio_meter.c`:

```c
typedef struct {
    uint32_t voiced_ms;
    int32_t peak_centidbfs;
    int32_t current_centidbfs;
} ab_audio_summary_t;

static void test_silence_and_dc_fail(void)
{
    int16_t dc[320];
    for (size_t i = 0; i < 320; ++i) dc[i] = 1200;
    ab_audio_meter_t meter;
    ab_audio_meter_reset(&meter);
    ab_audio_meter_push(&meter, dc, 320, 20);
    assert(!ab_audio_is_valid(ab_audio_meter_snapshot(&meter)));
}

static void test_sustained_signal_passes(void)
{
    int16_t speech[320];
    for (size_t i = 0; i < 320; ++i) speech[i] = (i & 1) ? 1800 : -1800;
    ab_audio_meter_t meter;
    ab_audio_meter_reset(&meter);
    for (int frame = 0; frame < 15; ++frame) {
        ab_audio_meter_push(&meter, speech, 320, 20);
    }
    assert(ab_audio_is_valid(ab_audio_meter_snapshot(&meter)));
}
```

Also assert that one loud 20 ms frame fails and that `ab_audio_level_units()` clamps to `0..1000` for `-60..-12 dBFS`.

- [ ] **Step 2: Run the focused target and verify failure**

Run: `cmake --build build-host --target test_audio_meter`

Expected: FAIL because `audio_meter.h` and its functions do not exist.

- [ ] **Step 3: Implement fixed-threshold audio metering**

Use integer centi-dBFS values in public snapshots:

```c
#define AB_AUDIO_VOICE_THRESHOLD_CDBFS (-4200)
#define AB_AUDIO_PEAK_THRESHOLD_CDBFS  (-3200)
#define AB_AUDIO_REQUIRED_VOICED_MS     300u

bool ab_audio_is_valid(ab_audio_summary_t summary)
{
    return summary.voiced_ms >= AB_AUDIO_REQUIRED_VOICED_MS
        && summary.peak_centidbfs >= AB_AUDIO_PEAK_THRESHOLD_CDBFS;
}
```

For every frame, calculate the signed mean, subtract it, calculate RMS with 64-bit sum-of-squares, and convert with `20.0 * log10(rms / 32768.0)`. Treat zero RMS as `-9600` centi-dBFS. Link the host target with `m`.

- [ ] **Step 4: Run focused and full host tests**

Run:

```bash
cmake --build build-host --target test_audio_meter
./build-host/test_audio_meter
ctest --test-dir build-host --output-on-failure
```

Expected: all tests PASS.

- [ ] **Step 5: Commit**

```bash
git add components/core host_test
git commit -m "feat: validate held question audio"
```

### Task 3: Implement the Answer Book session state machine

**Files:**
- Create: `components/core/include/answer_book/session.h`
- Create: `components/core/src/session.c`
- Create: `host_test/test_session.c`
- Modify: `host_test/CMakeLists.txt`
- Modify: `components/core/CMakeLists.txt`

**Interfaces:**
- Consumes: button index, monotonic milliseconds, meter summaries, and microphone error signals.
- Produces: `ab_session_init`, `ab_session_press`, `ab_session_release`, `ab_session_audio_error`, `ab_session_tick`, `ab_session_view`, and `ab_session_set_answer`.

- [ ] **Step 1: Write failing state-transition tests**

Use these public states:

```c
typedef enum {
    AB_STATE_IDLE,
    AB_STATE_LISTENING,
    AB_STATE_TOO_SHORT,
    AB_STATE_MIC_ERROR,
    AB_STATE_PAGE_TURN,
    AB_STATE_ANSWER,
} ab_state_t;
```

Tests must assert:

```c
ab_session_init(&session);
assert(ab_session_press(&session, 1, 1000));
assert(!ab_session_press(&session, 2, 1100));
assert(ab_session_release(&session, 1, 2999, valid_audio)
       == AB_RELEASE_TOO_SHORT);

ab_session_init(&session);
assert(ab_session_press(&session, 0, 1000));
assert(ab_session_release(&session, 0, 3000, valid_audio)
       == AB_RELEASE_REVEAL);
assert(ab_session_view(&session).state == AB_STATE_PAGE_TURN);
ab_session_tick(&session, 3900);
assert(ab_session_view(&session).state == AB_STATE_ANSWER);
```

Also test 2,000 ms exactly, wrong-owner release, invalid audio, 1,600 ms error timeout, restart from the error state, and microphone failure.

- [ ] **Step 2: Build the focused target and verify failure**

Run: `cmake --build build-host --target test_session`

Expected: FAIL because the session API does not exist.

- [ ] **Step 3: Implement the state machine with named timings**

Use:

```c
#define AB_MIN_HOLD_MS 2000u
#define AB_ERROR_DISPLAY_MS 1600u
#define AB_PAGE_TURN_MS 900u
```

Only the owner button can release the listening session. Any button press in Idle, Too Short, Mic Error, or Answer starts a fresh listening session. `ab_session_tick()` advances timed states without blocking.

- [ ] **Step 4: Run focused and full tests**

Run:

```bash
cmake --build build-host --target test_session
./build-host/test_session
ctest --test-dir build-host --output-on-failure
```

Expected: all tests PASS.

- [ ] **Step 5: Commit**

```bash
git add components/core host_test
git commit -m "feat: add answer book session state machine"
```

### Task 4: Add replaceable answer content and unbiased recent-repeat avoidance

**Files:**
- Create: `assets/source/answers.txt`
- Create: `tools/build_answers.py`
- Create: `tools/tests/test_build_answers.py`
- Create: `components/core/include/answer_book/answer_picker.h`
- Create: `components/core/src/answer_picker.c`
- Create: `host_test/test_answer_picker.c`
- Modify: `CMakeLists.txt`
- Modify: `components/core/CMakeLists.txt`
- Modify: `host_test/CMakeLists.txt`
- Modify: `.gitignore`

**Interfaces:**
- Consumes: one UTF-8 answer per line and a caller-supplied `uint32_t` random value.
- Produces: generated `answer_book_answers.c/.h`, `AB_ANSWER_COUNT`, `AB_ANSWERS[]`, `ab_answer_picker_init`, and `ab_answer_picker_next`.

- [ ] **Step 1: Write failing Python corpus-validation tests**

Test exact behavior:

```python
def test_rejects_duplicates(tmp_path):
    source = tmp_path / "answers.txt"
    source.write_text("再等一等\n再等一等\n", encoding="utf-8")
    with pytest.raises(ValueError, match="duplicate"):
        load_answers(source)

def test_generates_utf8_c_table(tmp_path):
    source = tmp_path / "answers.txt"
    source.write_text("相信直觉\n会有转机\n", encoding="utf-8")
    answers = load_answers(source)
    header, source_c = render_c(answers)
    assert "AB_ANSWER_COUNT 2u" in header
    assert "相信直觉" in source_c
```

Also reject blank logical entries, control characters, invalid UTF-8, and answers over 36 Unicode code points.

- [ ] **Step 2: Run Python tests and verify failure**

Run: `python3 -m unittest discover -s tools/tests -v`

Expected: FAIL because `build_answers.py` does not exist.

- [ ] **Step 3: Implement corpus generation and a small development corpus**

`build_answers.py` must accept:

```text
--input assets/source/answers.txt
--header <build-dir>/generated/answer_book_answers.h
--source <build-dir>/generated/answer_book_answers.c
--glyphs <build-dir>/generated/answer_book_glyphs.txt
```

The checked-in development corpus may contain a small set of common short phrases so the firmware can build and be tested. Do not scrape a third-party book. The final verbatim corpus remains a replaceable project input.

- [ ] **Step 4: Write failing recent-five picker tests**

Test a deterministic sequence with a fake random stream. Assert returned indexes are in range, the previous five are excluded when `count > 6`, and counts `1..6` terminate without looping forever.

- [ ] **Step 5: Implement the picker with bounded redraws and fallback scan**

Use a five-entry ring. Attempt at most 16 random redraws; if all are excluded, scan from `random % count` for the first allowed index. For corpora of six or fewer entries, exclude only the immediately previous index when possible.

- [ ] **Step 6: Run all content and picker tests**

Run:

```bash
python3 -m unittest discover -s tools/tests -v
cmake --build build-host --target test_answer_picker
ctest --test-dir build-host --output-on-failure
```

Expected: all tests PASS and generated output is deterministic.

- [ ] **Step 7: Commit**

```bash
git add assets tools components/core CMakeLists.txt host_test .gitignore
git commit -m "feat: add replaceable answer corpus"
```

### Task 5: Add the AI Passport board adapters

**Files:**
- Create: `components/platform/include/answer_book/board.h`
- Create: `components/platform/include/answer_book/platform.h`
- Create: `components/platform/src/board.c`
- Create: `components/platform/src/display_st7789.c`
- Create: `components/platform/src/lvgl_setup.c`
- Create: `components/platform/src/button_adc.c`
- Create: `components/platform/src/microphone_es8311.c`
- Create: `components/platform/src/platform.c`
- Create: `components/platform/src/platform_internal.h`
- Create: `host_test/test_board.c`
- Modify: `components/platform/CMakeLists.txt`
- Modify: `host_test/CMakeLists.txt`

**Interfaces:**
- Consumes: the known AI Passport pin contract and ESP-IDF drivers.
- Produces: `ab_platform_init`, `ab_platform_poll_button`, `ab_platform_microphone_read`, `ab_platform_now_ms`, `ab_platform_random`, `ab_platform_lvgl_lock`, `ab_platform_lvgl_unlock`, and `ab_platform_set_backlight`.

- [ ] **Step 1: Write a failing host board-contract test**

Assert the production values:

```c
ab_board_t board = ab_board_default();
assert(board.lcd_w == 240 && board.lcd_h == 320);
assert(board.lcd_mosi == 9 && board.lcd_sclk == 8);
assert(board.lcd_cs == 1 && board.lcd_dc == 20 && board.lcd_bl == 21);
assert(board.btn_adc_channel == 0 && board.btn_wakeup_gpio == 0);
assert(board.i2c_sda == 10 && board.i2c_scl == 7);
assert(board.i2s_mclk == 6 && board.i2s_bclk == 5 && board.i2s_ws == 3);
assert(board.i2s_dout == 2 && board.i2s_din == 4);
```

- [ ] **Step 2: Build the board test and verify failure**

Run: `cmake --build build-host --target test_board`

Expected: FAIL because the board contract does not exist.

- [ ] **Step 3: Implement the board, display, and LVGL adapters**

Port only the proven ST7789 panel tuning, 80 MHz SPI setup, 240 x 20 DMA buffer, and backlight PWM pattern from the reference firmware. Do not port badge business logic.

- [ ] **Step 4: Implement press-down and release for all three ADC buttons**

Poll GPIO0/ADC1 channel 0 every app-loop iteration, debounce for 30 ms, and emit:

```c
typedef enum { AB_BUTTON_PRESS, AB_BUTTON_RELEASE } ab_button_action_t;
typedef struct { uint8_t index; ab_button_action_t action; } ab_button_event_t;
```

Use the proven windows `0..149`, `150..446`, and `447..1899` mV. A stable transition from no button to index emits PRESS. A stable transition from the owner index to no button emits RELEASE. A direct stable index-to-index transition emits RELEASE for the old index before PRESS for the new index through a two-event pending slot.

- [ ] **Step 5: Implement streaming ES8311 microphone input**

Use 16 kHz, 16-bit mono, ES8311 input gain 30 dB, I2S0 pins from `ab_board_t`, and `esp_codec_dev_read`. Keep DAC muted because this firmware does not play sound. `ab_platform_microphone_read(int16_t *samples, size_t count)` returns false on an incomplete or failed read.

- [ ] **Step 6: Run host tests and compile the ESP-IDF component**

Run:

```bash
cmake --build build-host --target test_board
ctest --test-dir build-host --output-on-failure
. /Users/milekong/esp/esp-idf-v5.5.3/export.sh
idf.py set-target esp32c3
idf.py build
```

Expected: host tests PASS; ESP-IDF build reaches link without missing platform symbols.

- [ ] **Step 7: Commit**

```bash
git add components/platform host_test
git commit -m "feat: add AI Passport hardware adapters"
```

### Task 6: Generate the approved lavish fantasy visual assets

**Files:**
- Create: `tools/build_visual_assets.py`
- Create: `tools/tests/test_build_visual_assets.py`
- Create: `assets/source/visual_style.json`
- Create: `components/ui/include/answer_book/ui_assets.h`
- Modify: `CMakeLists.txt`
- Modify: `.gitignore`

**Interfaces:**
- Consumes: the approved V2 palette and layout in `visual_style.json`.
- Produces: deterministic 240 x 320 RGB565 assets for Idle, Listening, Page Turn, Answer, Too Short, and Mic Error, plus C descriptors compiled into flash.

- [ ] **Step 1: Write failing visual-pipeline tests**

Assert:

```python
def test_all_screens_are_240_by_320(self):
    images = render_all(load_style(STYLE))
    self.assertEqual(set(images), {
        "idle", "listening", "page_turn", "answer", "too_short", "mic_error"
    })
    for image in images.values():
        self.assertEqual(image.size, (240, 320))

def test_rgb565_size(self):
    image = render_all(load_style(STYLE))["idle"]
    self.assertEqual(len(to_rgb565(image)), 240 * 320 * 2)
```

Also assert deterministic SHA-256 output for the same input and that no generated frame exceeds 153,600 bytes.

- [ ] **Step 2: Run the test and verify failure**

Run: `python3 -m unittest tools.tests.test_build_visual_assets -v`

Expected: FAIL because the visual asset builder does not exist.

- [ ] **Step 3: Implement the approved fantasy artwork**

Use Pillow drawing primitives to render jewel indigo/violet gradients, gold metallic borders, starbursts, orbit rings, floating tarot cards, a dimensional navy book, luminous pages, and the microphone magic circle. Do not rasterize dynamic answer text or the live meter into backgrounds.

Generate RGB565 byte arrays and `lv_image_dsc_t` descriptors in build-generated C. Keep each state to one full-screen flash-resident image. The app has no BLE stack, so six 153.6 KB images fit the 3 MB app partition while runtime RAM stays bounded.

- [ ] **Step 4: Run visual tests and inspect a contact sheet**

Run:

```bash
python3 -m unittest tools.tests.test_build_visual_assets -v
python3 tools/build_visual_assets.py --style assets/source/visual_style.json --preview build-assets/contact-sheet.png --c-out build-assets/generated
```

Expected: tests PASS; contact sheet contains all six states with the approved V2 visual language and exact right-side-button copy zones left readable.

- [ ] **Step 5: Commit**

```bash
git add tools assets/source/visual_style.json components/ui CMakeLists.txt .gitignore
git commit -m "feat: add fantasy answer book artwork"
```

### Task 7: Implement the LVGL presentation and page-turn motion

**Files:**
- Create: `components/ui/include/answer_book/ui.h`
- Create: `components/ui/include/answer_book/ui_layout.h`
- Create: `components/ui/src/ui.c`
- Create: `components/ui/src/ui_layout.c`
- Create: `components/ui/src/ui_font_zh_16.c`
- Create: `components/ui/src/ui_font_zh_24.c`
- Create: `host_test/test_ui_layout.c`
- Modify: `components/ui/CMakeLists.txt`
- Modify: `host_test/CMakeLists.txt`

**Interfaces:**
- Consumes: `ab_session_view_t`, meter units `0..1000`, selected answer UTF-8 text, and generated background assets.
- Produces: `ab_ui_init`, `ab_ui_render`, and pure `ab_ui_layout_for_state` geometry.

- [ ] **Step 1: Write failing pure layout tests**

Assert that the 240 x 320 geometry keeps the answer card, 9 meter bars, progress bar, and prompt within screen bounds. Assert Idle and Answer use the exact text `按住右侧任意按键`.

- [ ] **Step 2: Run the focused layout test and verify failure**

Run: `cmake --build build-host --target test_ui_layout`

Expected: FAIL because `ui_layout.h` does not exist.

- [ ] **Step 3: Implement the layout and LVGL object tree**

Create one root image object and persistent overlay objects: title/prompt labels, microphone, nine meter bars, progress bar, two page panels, answer label, and error label. Update objects in place rather than recreating them each frame.

Use generated Chinese fonts that include all fixed UI copy and the answer-corpus glyph list. Use 24 px for answers and 16 px for prompts/errors.

- [ ] **Step 4: Implement the 900 ms page-turn animation**

Animate only the two page-panel widths/translations, a 2 px gold sweep, and answer-label opacity. Do not transform the full root image or allocate a full-screen layer. `ab_ui_render()` is idempotent and only restarts the animation when the state revision changes.

- [ ] **Step 5: Run layout tests and ESP-IDF build**

Run:

```bash
cmake --build build-host --target test_ui_layout
ctest --test-dir build-host --output-on-failure
. /Users/milekong/esp/esp-idf-v5.5.3/export.sh
idf.py build
```

Expected: all host tests PASS and the firmware links with all LVGL assets in flash.

- [ ] **Step 6: Commit**

```bash
git add components/ui host_test
git commit -m "feat: render lavish answer book interface"
```

### Task 8: Wire the FreeRTOS app and verify a build-only release

**Files:**
- Create: `components/app/src/app.c`
- Create: `scripts/release.py`
- Create: `docs/hardware-smoke-test.md`
- Create: `host_test/test_app_policy.c`
- Create: `components/app/include/answer_book/app_policy.h`
- Create: `components/app/src/app_policy.c`
- Modify: `components/app/CMakeLists.txt`
- Modify: `host_test/CMakeLists.txt`
- Modify: `README.md`

**Interfaces:**
- Consumes: platform events/PCM, pure core APIs, generated answers, picker, and UI.
- Produces: a bootable firmware image, build-only release zip, and safe hardware test procedure.

- [ ] **Step 1: Write failing app-policy tests**

Test that microphone sampling is requested only in Listening, page-turn does not start without a selected answer, UI updates when state revision or meter bucket changes, and an audio-read failure transitions to Mic Error without selecting an answer.

- [ ] **Step 2: Run the focused test and verify failure**

Run: `cmake --build build-host --target test_app_policy`

Expected: FAIL because app policy does not exist.

- [ ] **Step 3: Implement the persistent microphone task**

Create one FreeRTOS task at boot with a 320-sample static frame. It blocks on a task notification outside Listening, reads one frame per wake cycle while Listening, pushes it into the meter, and writes only the latest summary/meter units to atomics or a small queue. Never allocate or retain a multi-frame audio buffer.

- [ ] **Step 4: Implement the non-blocking app loop**

The app loop initializes platform/UI/core, renders Idle, polls debounced button events, starts/resets the meter on PRESS, handles the owner RELEASE, selects an answer before Page Turn, ticks timed session states, and updates LVGL under the platform lock. Mix `ab_platform_random()`, current milliseconds, voiced duration, and peak level before picker selection.

- [ ] **Step 5: Add safe build and release scripts**

`scripts/release.py` may call `idf.py build`, copy bootloader/partition/app binaries, create `MANIFEST.json` with SHA-256 hashes and flash offsets, and zip them. It must reject or omit `erase-flash`, `write_flash`, serial-port access, and any full-chip command.

README and smoke-test documentation must state:

```text
Never run idf.py erase-flash. It destroys the protected cardid identity region.
Normal app flashing is allowed only after a read-only identity/port check and explicit user confirmation.
```

- [ ] **Step 6: Run the complete verification suite**

Run:

```bash
cmake -S host_test -B build-host
cmake --build build-host
ctest --test-dir build-host --output-on-failure
python3 -m unittest discover -s tools/tests -v
. /Users/milekong/esp/esp-idf-v5.5.3/export.sh
idf.py build
python3 scripts/release.py --no-build
git status --short
```

Expected: all C/Python tests PASS; ESP-IDF build PASS; release zip and manifest are produced without opening a serial port; only intentional source and ignored build artifacts appear in status.

- [ ] **Step 7: Inspect the visual output and firmware budget**

Open `build-assets/contact-sheet.png` and verify the approved V2 styling plus exact Idle/Answer copy. Record app binary size and free internal heap from the map/static budget check. Fail the release if the factory app exceeds `0x300000` bytes.

- [ ] **Step 8: Commit**

```bash
git add components/app scripts docs/hardware-smoke-test.md README.md host_test
git commit -m "feat: complete dedicated answer book firmware"
```

## Execution choice already made

The user explicitly requested direct development in the current task. Execute inline with `superpowers:executing-plans`; do not dispatch subagents. Stop before any hardware write and wait for the user to connect the device.
