#!/usr/bin/env python3
"""Build and package the Answer Book firmware without touching hardware."""

from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path


PROJECT_ROOT = Path(__file__).resolve().parents[1]
BUILD_DIR = PROJECT_ROOT / "build"
RELEASE_DIR = PROJECT_ROOT / "releases"
VERSION = "0.1.0"
PROTECTED_START = 0x356000
PROTECTED_END = 0x35A000
FLASH_FILES = (
    (0x0000, BUILD_DIR / "bootloader" / "bootloader.bin"),
    (0x8000, BUILD_DIR / "partition_table" / "partition-table.bin"),
    (0x10000, BUILD_DIR / "answer_book_firmware.bin"),
)


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def validate_flash_files() -> None:
    for offset, path in FLASH_FILES:
        if not path.is_file():
            raise FileNotFoundError(f"missing build artifact: {path}")
        end = offset + path.stat().st_size
        if offset < PROTECTED_END and end > PROTECTED_START:
            raise RuntimeError(
                f"{path.name} at 0x{offset:x}..0x{end:x} overlaps protected "
                f"cardid region 0x{PROTECTED_START:x}..0x{PROTECTED_END - 1:x}"
            )


def package() -> Path:
    validate_flash_files()
    RELEASE_DIR.mkdir(parents=True, exist_ok=True)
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
            output.write(path, arcname=f"{staging.name}/{path.name}")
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
