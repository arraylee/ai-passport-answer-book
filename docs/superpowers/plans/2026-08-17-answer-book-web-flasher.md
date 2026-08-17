# Answer Book Web Flasher Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Produce a single ESP32-C3 Web Flasher image at address `0x0` that installs Answer Book visual resources on first boot without touching the protected identity range.

**Architecture:** Build deterministic visual assets into a validated ABRP pack, place that pack in unused space inside the factory application partition in the merged Web image, and copy it to the dedicated `answer_assets` partition on first boot. The UI reads validated resource entries directly from the installed partition; the release tool refuses any layout that reaches `0x356000`.

**Tech Stack:** ESP-IDF 5.5.3, ESP32-C3, C11, LVGL 9, Python 3, Pillow, unittest, CMake/CTest

**Spec:** `docs/superpowers/specs/2026-08-17-answer-book-web-flasher-design.md`

## Global Constraints

- Web Flasher writes one raw `.bin` at `0x0`.
- The raw image must end strictly before `0x356000`.
- No firmware or script may erase or write `0x356000..0x359fff`.
- The resource seed starts at absolute `0x1b0000`, factory-relative `0x1a0000`.
- The installed resource partition starts at `0x360000` and has size `0x160000`.
- Full-chip erase is prohibited.
- Existing Answer Book behavior and artwork stay unchanged.

---

### Task 1: Deterministic ABRP resource pack

**Files:**
- Create: `tools/build_resource_pack.py`
- Create: `tools/tests/test_build_resource_pack.py`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Produces: `build/answer_book_assets.bin`, ABRP version 1 with 30 validated entries.
- Consumes: existing six rendered backgrounds and 24 answer bitmap images.

- [ ] Write tests for deterministic output, metadata, CRC validation, duplicates, corrupt data, and range rejection.
- [ ] Run the resource-pack tests and confirm the missing-module failure.
- [ ] Implement the ABRP builder/parser and generate the pack during firmware configuration.
- [ ] Run the resource-pack and existing visual tests.

### Task 2: Firmware resource validation and first-boot installation

**Files:**
- Create: `components/assets/CMakeLists.txt`
- Create: `components/assets/include/answer_book/assets.h`
- Create: `components/assets/include/answer_book/resource_pack.h`
- Create: `components/assets/src/resource_pack.c`
- Create: `components/assets/src/assets_idf.c`
- Create: `host_test/test_resource_pack.c`
- Modify: `host_test/CMakeLists.txt`
- Modify: `components/app/CMakeLists.txt`
- Modify: `components/app/src/app.c`
- Modify: `components/ui/CMakeLists.txt`
- Modify: `components/ui/src/ui.c`

**Interfaces:**
- Produces: `ab_assets_init()`, `ab_assets_ready()`, and `ab_assets_get(type, id, view)`.
- Consumes: ABRP seed at factory-relative `0x1a0000` and installed `answer_assets` partition.

- [ ] Write host parser tests for valid packs, header corruption, CRC errors, duplicates, and invalid geometry.
- [ ] Run CTest and confirm the new parser target fails before implementation.
- [ ] Implement bounded parsing, installed-pack comparison, sector-scoped copying, post-write validation, and flash mapping.
- [ ] Replace linked bitmap arrays with runtime LVGL descriptors backed by installed resources.
- [ ] Run all host and Python tests.

### Task 3: Protected layout and single-file release

**Files:**
- Create: `tools/tests/test_release.py`
- Modify: `partitions.csv`
- Modify: `scripts/release.py`
- Modify: `README.md`

**Interfaces:**
- Produces: `releases/answer-book-firmware-v0.1.3-esp32c3-web.bin` and a deterministic release ZIP.
- Consumes: bootloader at `0x0`, partition table at `0x8000`, app at `0x10000`, seed at `0x1b0000`.

- [ ] Write release tests that require exact placements and reject app/seed/protected-region overlaps.
- [ ] Run release tests and confirm they fail against the v0.1.2 packager.
- [ ] Implement deterministic raw merging, boundary checks, manifests, and fixed ZIP timestamps.
- [ ] Update partition documentation and landing-page instructions.
- [ ] Run release tests, all regression tests, and `git diff --check`.

### Task 4: Full firmware and artifact verification

**Files:**
- Verify: `build/answer_book_firmware.bin`
- Verify: `build/answer_book_assets.bin`
- Verify: `releases/answer-book-firmware-v0.1.3-esp32c3-web.bin`
- Verify: `releases/answer-book-firmware-v0.1.3.zip`

**Interfaces:**
- Produces: exact sizes, end addresses, and SHA-256 values for handoff.

- [ ] Build with ESP-IDF 5.5.3 and confirm the application ends before `0x1b0000`.
- [ ] Package the release and verify the merged bytes at all four offsets.
- [ ] Confirm the Web image length is less than `0x356000` and contains no protected-region bytes.
- [ ] Re-run Python tests, CTest, build, packaging, manifest verification, and `git diff --check`.
