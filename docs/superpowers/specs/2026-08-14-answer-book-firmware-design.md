# Answer Book Dedicated Firmware Design

Date: 2026-08-14
Status: Approved for implementation
Target: FoloToy AI Passport hardware, ESP32-C3, 240 x 320 ST7789 display, three ADC buttons, ES8311 microphone

## 1. Product definition

This is a new, dedicated firmware whose only user-facing function is the Answer Book experience. It is not an additional tile or mode inside the existing badge firmware.

The existing `folo-ai-passport-firmware-demo` is a hardware reference only. The new firmware may reuse proven low-level patterns for the display, three ADC buttons, ES8311/I2S microphone, LVGL integration, power handling, and protected device-identity partition. It does not carry over the badge home screen, BLE configuration, profiles, tokens, image transfer, pets, music, or the old game.

The firmware works entirely offline. It does not perform speech recognition, upload audio, save questions, or need an account.

## 2. User experience

### 2.1 Idle

The device boots directly into the Answer Book screen.

The screen shows:

- title: `答案之书`
- instruction: `按住右侧任意按键`
- a closed-book line illustration
- a slow, subtle star and breathing-light animation

Any of the three physical buttons can start a question. Because the buttons share one ADC ladder, button combinations are not supported or required.

### 2.2 Listening

On button press-down, the firmware immediately:

- disables all other button actions;
- starts streaming microphone samples without storing them;
- shows a gold microphone symbol;
- shows a live circular pulse and five-level sound meter;
- shows `正在聆听……`;
- shows a subtle two-second progress arc so the user understands the minimum hold time.

The same physical button that started the session owns the session. Other button events are ignored until it is released.

### 2.3 Validation

On release, the session is valid only when both conditions pass:

1. Hold duration is at least 2,000 ms, measured with a monotonic clock from press-down to release.
2. The microphone contains sustained speech-like energy rather than only silence or one transient noise.

The initial audio settings are 16 kHz, 16-bit, mono, with 20 ms analysis frames. Each frame has its DC mean removed before RMS is calculated. The displayed value is digital full-scale level:

`dBFS = 20 * log10(rms / 32768)`

The initial experience threshold is `-42 dBFS`. A valid session requires at least 300 ms of frames above `-42 dBFS` and a session peak above `-32 dBFS`. Therefore a fully quiet session fails, while a single tap or collision is not enough to pass. These are firmware-relative dBFS values, not calibrated environmental dB SPL values.

The live meter maps `-60 dBFS` to empty and `-12 dBFS` to full. Production values must be confirmed on at least three real units in quiet-room and normal-speaking-distance tests. Thresholds are named constants so calibration does not change business logic.

If either validation condition fails, the screen shows:

`你的问题太短了`

`请按住重试`

After 1.6 seconds it returns to Idle. Pressing any button during the message immediately starts a new attempt.

If microphone initialization or reading fails, the device does not reveal an answer. It shows `麦克风没有准备好` and allows retry.

### 2.4 Page turn and answer

For a valid session, release starts a 900 ms page-turn sequence:

1. the microphone and meter fade out;
2. two cream page panels open from the center;
3. a gold page edge sweeps across the screen;
4. the chosen answer fades in only after the page is open.

The animation uses object position, width, clipping, and opacity. It does not scale or rotate an entire 240 x 320 layer, use shadows, or allocate a full-screen off-screen buffer. This keeps it safe for ESP32-C3 without PSRAM.

The answer screen shows one centered answer in two or three lines, with a small ornamental star and `按住右侧任意按键` at the bottom. Any button press-down immediately begins the next question.

## 3. Visual language

The approved visual direction is a lavish fantasy magic book rather than restrained minimalism or horror:

- background: jewel indigo and violet, grounded by near-black navy;
- primary accent: bright metallic gold and warm white highlights;
- page: luminous ivory with gold edges;
- page text: deep violet ink;
- effects: starbursts, orbiting energy rings, floating answer cards, magic-circle microphone, and glowing sound bars.

The screen uses a dimensional navy magic book, ornate gold title treatment, dense sparkling particles, luminous page edges, orbiting energy trails, and tarot-like floating cards. Complex lighting, dimensional book art, and metallic decoration are pre-rendered as flash-resident visual assets; live meter bars, progress, state copy, and answer text remain LVGL overlays. It avoids cyber UI and cartoon mascots while intentionally embracing rich gradients and glow effects.

## 4. Answer content pipeline

Answers are data, not hard-coded into UI logic.

- Source file: `assets/source/answers.txt`
- Encoding: UTF-8
- Format: one answer per non-empty line
- Build output: generated constant string table in flash
- Validation: reject blank lines, duplicates, invalid UTF-8, control characters, and answers longer than the supported three-line layout

The build tool also emits the unique Chinese glyph list needed by the answer corpus so the display font can be generated or checked before firmware compilation. Replacing the entire corpus must not require a core-code change.

The repository will not scrape or embed a third-party book corpus. A verbatim corpus supplied as a project input can be dropped into `answers.txt` and compiled without rewriting it.

## 5. Random selection

The firmware seeds selection from ESP32 hardware randomness and mixes in monotonic timing and the measured audio summary. It never derives semantic meaning from the question.

The picker keeps the most recent five answer indexes in RAM. When the corpus has more than six entries, it redraws to avoid those indexes. Rebooting clears this short history. This prevents obvious immediate repeats without adding persistent writes or biasing long-term selection.

## 6. Software architecture

The new repository keeps a small ports-and-adapters structure:

```text
components/
  core/
    include/answer_book/
      session.h          question state machine and validation result
      audio_meter.h      frame RMS, dBFS, voiced-duration calculation
      answer_picker.h    random selection and recent-answer exclusion
    src/
  ports/
    include/hal/
      display.h
      button.h           PRESS_DOWN and RELEASE events
      microphone.h       streaming PCM input
      clock.h
      random.h
  platform/
    esp32/
      display_st7789.c
      button_adc.c
      microphone_es8311.c
      clock_esp.c
      random_esp.c
  ui/
    answer_book_ui.c     LVGL objects and animations only
  app/
    app.c                creates adapters, tasks, and event wiring
assets/
  source/answers.txt
tools/
  build_answers.py
host_test/
```

`core` is pure C and has no ESP-IDF or LVGL headers. The platform adapter owns ESP-IDF, codec, I2S, ADC-button, and display dependencies. The UI owns LVGL objects. The app is the only composition root.

## 7. Runtime and concurrency

The button adapter emits immediate press-down and release events. Release is added explicitly because the reference firmware currently exposes press, click, double-click, and long-press but not release.

The app creates one persistent microphone analysis task at boot. The task blocks while Idle, wakes only for an active question, reads fixed-size frames, calculates a compact session summary, and publishes only the current meter level to the UI through an atomic value. Keeping the task persistent avoids repeated stack allocation and heap fragmentation. No question audio buffer is retained.

The LVGL task reads the meter at approximately 30 frames per second and owns all UI object changes. Button and microphone callbacks only update state or enqueue small events; they never call LVGL directly.

Memory remains bounded regardless of how long a button is held: one PCM frame, one small event queue, the answer table in flash, and lightweight LVGL objects.

## 8. Hardware and release safety

The new partition table preserves the existing protected device identity region `cardid` at `0x356000..0x359fff`. Ordinary app flashing must not touch that region. Documentation and release scripts must prominently prohibit full-chip erase.

This task may build release images but does not authorize flashing a device. Any hardware write requires a separate confirmation after a read-only backup and port/target check.

## 9. Verification

Host tests cover:

- 1,999 ms fails and 2,000 ms passes the duration boundary;
- all frames below `-42 dBFS` fail;
- a single loud transient fails sustained-energy validation;
- at least 300 ms voiced energy with a sufficient peak passes;
- DC offset is removed before level calculation;
- meter clamping at `-60` and `-12 dBFS`;
- random indexes are in range;
- the recent-five exclusion works without an infinite loop on small corpora;
- state transitions from Idle to Listening to Error/PageTurn to Answer;
- press events from all three button indexes behave identically;
- microphone errors never reveal an answer;
- content builder rejects invalid input and produces deterministic output.

Integration checks cover:

- button adapter exposes press-down and release;
- audio is never stored or transmitted;
- UI animation avoids full-screen transform layers and shadow effects;
- `cardid` partition address is unchanged;
- ESP-IDF production build succeeds with warnings treated as errors;
- release package contains hashes and a manifest but performs no flash operation.

Hardware smoke tests cover three units, quiet and normal-room conditions, 20 to 40 cm speaking distance, all three buttons, a held-silence attempt, a short spoken attempt, a valid spoken attempt, repeated rounds, and heap stability after 50 rounds.

## 10. Acceptance criteria

The feature is complete when a fresh boot enters the Answer Book directly; any button can start a question; the microphone visualization follows real sound; short and quiet attempts are rejected; a valid release plays a smooth page-turn animation and shows one random answer; repeated rounds remain stable; the firmware builds reproducibly; and no unrelated badge feature or cloud dependency exists.
