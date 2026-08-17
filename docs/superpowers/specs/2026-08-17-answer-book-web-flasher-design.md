# Answer Book Web Flasher Compatibility Design

## Goal

Produce one raw `.bin` file that the FoloToy landing-page Web Flasher writes at
address `0x0`. The file contains the bootloader, partition table, application,
and a validated Answer Book resource seed, while ending before the protected
device identity region at `0x356000..0x359fff`.

The standalone Answer Book interaction, microphone thresholds, page-turn
animation, 60-second display sleep, ornate bitmap typography, and 24-answer
corpus remain unchanged.

## Constraints

- Target: ESP32-C3 with 8 MB Flash and no PSRAM.
- Landing-page input: one raw `.bin` selected at address `0x0`.
- The protected identity range is exactly `0x356000..0x359fff`; firmware,
  packaging tools, first-boot installation, and documented flashing commands
  must never erase or write any byte in that range.
- Full-chip erase is prohibited.
- The existing split binaries remain available for development and recovery.
- The application must render its production images from the installed resource
  partition, not retain a duplicate full image set in application `.rodata`.

## Flash Layout

The partition table remains compatible with the existing boot and identity
addresses and adds a dedicated resource partition after the identity region:

```text
nvs              0x009000..0x00efff   0x006000
phy_init         0x00f000..0x00ffff   0x001000
factory          0x010000..0x30ffff   0x300000
legacy_cardid    0x356000..0x359fff   0x004000   protected
answer_assets    0x360000..0x4bffff   0x160000
```

The raw Web Flasher image contains:

```text
bootloader       absolute 0x000000
partition table  absolute 0x008000
application      absolute 0x010000
ABRP seed        absolute 0x1b0000
```

The seed offset relative to the running `factory` partition is `0x1a0000`.
Consequently:

- the application binary must end at or before absolute `0x1b0000`;
- the ABRP seed must be no larger than `0x160000` and must end at or before the
  factory partition end `0x310000`;
- the Web Flasher image ends immediately after the ABRP seed, so its length is
  at most `0x310000`, which is strictly below `0x356000`.

Release generation fails instead of producing a file if any boundary is
violated. Sparse gaps inside the raw file contain `0xff`; no byte at or beyond
`0x356000` is present in the file.

## ABRP Resource Pack

The visual resources are generated from the existing deterministic source
pipeline and stored in one Answer Book Resource Pack (`ABRP`). The pack contains
30 entries:

- six 240x320 RGB565 screen backgrounds, including fixed bitmap copy;
- 24 160x104 LVGL I4 answer images, including their 16-color palettes.

The packed little-endian header contains:

- magic `ABRP`;
- format version `1`;
- entry count;
- index offset, data offset, and total size;
- CRC-32 of the index;
- CRC-32 of the data area.

Each index entry contains resource type, numeric ID, pixel format, width,
height, stride, data offset, and byte length. Background IDs map one-to-one to
the six Answer Book states; answer IDs are `0..23` and retain the order of
`assets/source/answers.txt`.

The host-side parser rejects invalid magic or version, integer-overflow or
out-of-bounds ranges, duplicate type/ID pairs, unexpected dimensions or pixel
formats, and either CRC mismatch. The builder remains deterministic and keeps
the existing text-art manifest check, so stale answer artwork cannot enter the
resource pack.

## First-Boot Resource Installation

Before UI initialization, platform code locates both the running `factory`
partition and the `answer_assets` partition. It reads and validates the ABRP
seed from factory-relative offset `0x1a0000`, then validates any installed pack.

The decision policy is:

- Valid seed and installed pack with matching total size, entry count, index
  CRC, and data CRC: use the installed pack without writing Flash.
- Valid seed with a missing, corrupt, or different installed pack: install the
  seed.
- Invalid or absent seed with a valid installed pack: keep and use the installed
  pack, preserving split-image compatibility.
- Neither pack valid: do not write Flash; initialize a minimal built-in ASCII
  `ASSET ERROR` diagnostic instead of dereferencing missing image data.

Installation erases only the sector-aligned prefix required inside the
`answer_assets` partition at `0x360000`. It copies through a fixed 4 KB internal
RAM buffer, never through a full-pack allocation. After writing, it remaps and
fully validates the installed ABRP before the UI may use it.

No installer code receives the identity partition as a destination, and all
erase/write APIs operate on the `answer_assets` partition object rather than
absolute addresses.

## Runtime UI Integration

The platform keeps the installed `answer_assets` partition memory-mapped for
the application lifetime and exposes a validated `ab_asset_pack_t` to the app.
The UI constructs LVGL image descriptors whose data pointers refer directly to
mapped pack entries:

- the current state selects one of six background descriptors;
- the answer state selects answer image `session.answer_index`;
- microphone rings and page-turn objects remain live LVGL objects.

No resource is copied into heap memory during normal rendering. The only heap
allocation in the installation path is the 4 KB copy buffer, which is released
before UI startup.

## Build and Release Outputs

Version `0.1.3` produces:

- `build/answer_book_assets.bin` containing ABRP resources;
- `releases/answer-book-firmware-v0.1.3-esp32c3-web.bin`, selected alone in the
  FoloToy landing page at address `0x0`;
- a versioned ZIP containing the Web image, bootloader, partition table,
  application, standalone resource pack, manifest, and flashing instructions;
- split-image development flashing at `0x0`, `0x8000`, `0x10000`, and
  `0x360000`, never at the protected identity address.

The release manifest records every file's address, size, and SHA-256, the ABRP
seed address, the Web image end address, and the protected identity range. ZIP
entries use fixed timestamps so repeated packaging of identical build outputs
is byte-for-byte deterministic.

## Verification

Automated verification covers:

- ABRP builder determinism, entry count, dimensions, formats, CRCs, duplicate
  rejection, corruption rejection, and bounds rejection;
- seed decisions for missing, matching, different, and corrupt packs;
- exact partition addresses and the gap around `legacy_cardid`;
- Web image placement of bootloader, partition table, app, and ABRP seed;
- rejection when the app overlaps the seed, the seed exceeds the factory
  partition, or the Web image reaches `0x356000`;
- package hashes and deterministic output;
- all existing interaction, microphone, UI layout, and power-policy tests;
- a complete ESP-IDF build and application-size check.

No device write is part of implementation or packaging. Hardware flashing still
requires a separate explicit confirmation, followed by a protected-region
readback comparison.
