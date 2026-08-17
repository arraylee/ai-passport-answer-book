#!/usr/bin/env python3
"""Build and package the Answer Book firmware without touching hardware."""

from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import struct
import subprocess
import sys
import zipfile
from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parents[1]
BUILD_DIR = PROJECT_ROOT / "build"
RELEASE_DIR = PROJECT_ROOT / "releases"
VERSION = "0.1.3"
PROTECTED_START = 0x356000
PROTECTED_END = 0x35A000
APP_OFFSET = 0x10000
SEED_OFFSET = 0x1B0000
FACTORY_END = 0x310000
ASSET_PARTITION_OFFSET = 0x360000
ASSET_PARTITION_END = 0x4C0000
FLASH_FILES = (
    (0x0000, BUILD_DIR / "bootloader" / "bootloader.bin"),
    (0x8000, BUILD_DIR / "partition_table" / "partition-table.bin"),
    (APP_OFFSET, BUILD_DIR / "answer_book_firmware.bin"),
    (ASSET_PARTITION_OFFSET, BUILD_DIR / "answer_book_assets.bin"),
)
WEB_SEGMENTS = (
    FLASH_FILES[0],
    FLASH_FILES[1],
    FLASH_FILES[2],
    (SEED_OFFSET, BUILD_DIR / "answer_book_assets.bin"),
)
EXPECTED_PARTITIONS = {
    "factory": (0, 0, APP_OFFSET, FACTORY_END - APP_OFFSET),
    "legacy_cardid": (1, 2, PROTECTED_START, PROTECTED_END - PROTECTED_START),
    "answer_assets": (
        1, 0x40, ASSET_PARTITION_OFFSET,
        ASSET_PARTITION_END - ASSET_PARTITION_OFFSET,
    ),
}


def validate_partition_layout(path: Path) -> None:
    if not path.is_file():
        raise FileNotFoundError(f"missing build artifact: {path}")
    payload = path.read_bytes()
    actual: dict[str, tuple[int, int, int, int]] = {}
    for offset in range(0, len(payload) - 31, 32):
        entry = payload[offset:offset + 32]
        if entry[:2] != b"\xaa\x50":
            break
        kind, subtype, address, size, raw_name = struct.unpack_from(
            "<BBII16s", entry, 2)
        name = raw_name.split(b"\x00", 1)[0].decode("ascii")
        actual[name] = (kind, subtype, address, size)
    for name, expected in EXPECTED_PARTITIONS.items():
        if actual.get(name) != expected:
            raise RuntimeError(
                f"partition {name} layout mismatch: {actual.get(name)!r} != {expected!r}"
            )


def build_web_image(segments: tuple[tuple[int, Path], ...]) -> bytes:
    """Merge absolute flash segments, refusing overlap or protected bytes."""
    ordered = sorted(segments, key=lambda item: item[0])
    previous_end = 0
    image = bytearray()
    for offset, path in ordered:
        if not path.is_file():
            raise FileNotFoundError(f"missing build artifact: {path}")
        payload = path.read_bytes()
        end = offset + len(payload)
        if offset < previous_end:
            raise RuntimeError(f"flash segment overlap at 0x{offset:x}")
        if end > PROTECTED_START:
            raise RuntimeError(
                f"{path.name} reaches protected cardid region at 0x{PROTECTED_START:x}"
            )
        if len(image) < offset:
            image.extend(b"\xff" * (offset - len(image)))
        image.extend(payload)
        previous_end = end
    return bytes(image)


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def validate_flash_files() -> None:
    validate_partition_layout(BUILD_DIR / "partition_table" / "partition-table.bin")
    for offset, path in FLASH_FILES:
        if not path.is_file():
            raise FileNotFoundError(f"missing build artifact: {path}")
        end = offset + path.stat().st_size
        if offset < PROTECTED_END and end > PROTECTED_START:
            raise RuntimeError(
                f"{path.name} at 0x{offset:x}..0x{end:x} overlaps protected "
                f"cardid region 0x{PROTECTED_START:x}..0x{PROTECTED_END - 1:x}"
            )
    app_end = APP_OFFSET + FLASH_FILES[2][1].stat().st_size
    seed_size = (BUILD_DIR / "answer_book_assets.bin").stat().st_size
    seed_end = SEED_OFFSET + seed_size
    if app_end > SEED_OFFSET:
        raise RuntimeError(
            f"application ends at 0x{app_end:x}, beyond seed offset 0x{SEED_OFFSET:x}"
        )
    if seed_end > FACTORY_END:
        raise RuntimeError(
            f"resource seed ends at 0x{seed_end:x}, beyond factory end 0x{FACTORY_END:x}"
        )
    if ASSET_PARTITION_OFFSET + seed_size > ASSET_PARTITION_END:
        raise RuntimeError("resource pack exceeds answer_assets partition")


def package() -> Path:
    validate_flash_files()
    RELEASE_DIR.mkdir(parents=True, exist_ok=True)
    web_path = RELEASE_DIR / f"answer-book-firmware-v{VERSION}-esp32c3-web.bin"
    web_path.write_bytes(build_web_image(WEB_SEGMENTS))
    if web_path.stat().st_size > PROTECTED_START:
        raise RuntimeError("Web image reaches protected cardid region")
    staging = RELEASE_DIR / f"answer-book-firmware-v{VERSION}"
    if staging.exists():
        shutil.rmtree(staging)
    staging.mkdir()

    manifest_files = []
    for offset, source in FLASH_FILES:
        target = staging / source.name
        shutil.copy2(source, target)
        manifest_files.append(
            {
                "offset": f"0x{offset:x}",
                "file": target.name,
                "size": target.stat().st_size,
                "sha256": sha256(target),
            }
        )

    staged_web = staging / web_path.name
    shutil.copy2(web_path, staged_web)
    manifest_files.append(
        {
            "offset": "0x0",
            "file": staged_web.name,
            "size": staged_web.stat().st_size,
            "end_exclusive": f"0x{staged_web.stat().st_size:x}",
            "sha256": sha256(staged_web),
            "usage": "FoloToy landing page single-file Web Flasher image",
        }
    )

    manifest = {
        "project": "FoloToy Answer Book Firmware",
        "version": VERSION,
        "chip": "esp32c3",
        "flash_mode": "dio",
        "flash_frequency": "80m",
        "protected_region": {
            "name": "cardid",
            "start": f"0x{PROTECTED_START:x}",
            "end_exclusive": f"0x{PROTECTED_END:x}",
        },
        "warning": "Never erase flash. Identify and back up cardid before flashing.",
        "web_image": {
            "file": staged_web.name,
            "offset": "0x0",
            "seed_offset": f"0x{SEED_OFFSET:x}",
            "end_exclusive": f"0x{staged_web.stat().st_size:x}",
        },
        "files": manifest_files,
    }
    (staging / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    shutil.copy2(PROJECT_ROOT / "docs" / "hardware-smoke-test.md", staging)

    archive = RELEASE_DIR / f"answer-book-firmware-v{VERSION}.zip"
    if archive.exists():
        archive.unlink()
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as output:
        for path in sorted(staging.iterdir()):
            info = zipfile.ZipInfo(
                f"{staging.name}/{path.name}",
                date_time=(2020, 1, 1, 0, 0, 0),
            )
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            output.writestr(info, path.read_bytes())
    return archive


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--no-build",
        action="store_true",
        help="package an existing successful build",
    )
    args = parser.parse_args()
    if not args.no_build:
        subprocess.run(["idf.py", "build"], cwd=PROJECT_ROOT, check=True)
    try:
        archive = package()
    except (FileNotFoundError, RuntimeError) as error:
        print(f"release failed: {error}", file=sys.stderr)
        return 1
    print(archive)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
