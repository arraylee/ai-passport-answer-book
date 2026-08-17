#!/usr/bin/env python3
"""Build and validate deterministic Answer Book Resource Packs (ABRP)."""

from __future__ import annotations

import argparse
import dataclasses
import pathlib
import struct
import zlib

import build_visual_assets as visual
from build_answers import load_answers


MAGIC = b"ABRP"
VERSION = 1
HEADER_SIZE = 32
ENTRY_SIZE = 24
RESOURCE_BACKGROUND = 1
RESOURCE_ANSWER = 2
PIXEL_RGB565 = 1
PIXEL_I4 = 2
HEADER = struct.Struct("<4sHHIIIIII")
ENTRY = struct.Struct("<BBHHHIIII")


@dataclasses.dataclass(frozen=True)
class ResourceEntry:
    resource_type: int
    pixel_format: int
    resource_id: int
    width: int
    height: int
    stride: int
    data_offset: int
    data_length: int


@dataclasses.dataclass(frozen=True)
class ResourcePack:
    total_size: int
    index_crc: int
    data_crc: int
    entries: tuple[ResourceEntry, ...]


def _expected_geometry(entry: ResourceEntry) -> tuple[int, int, int, int]:
    if entry.resource_type == RESOURCE_BACKGROUND and 0 <= entry.resource_id < 6:
        return PIXEL_RGB565, 240, 320, 480
    if entry.resource_type == RESOURCE_ANSWER and 0 <= entry.resource_id < 24:
        return PIXEL_I4, 160, 104, 80
    raise ValueError("unexpected resource type or id")


def parse_pack(payload: bytes) -> ResourcePack:
    if len(payload) < HEADER_SIZE:
        raise ValueError("resource pack header is truncated")
    magic, version, count, index_offset, data_offset, total_size, index_crc, data_crc, reserved = HEADER.unpack_from(payload)
    if magic != MAGIC:
        raise ValueError("invalid ABRP magic")
    if version != VERSION or reserved != 0:
        raise ValueError("unsupported ABRP version")
    if count != 30:
        raise ValueError("ABRP must contain exactly 30 entries")
    if index_offset != HEADER_SIZE:
        raise ValueError("invalid ABRP index offset")
    index_end = index_offset + count * ENTRY_SIZE
    if index_end != data_offset or total_size > len(payload) or data_offset > total_size:
        raise ValueError("ABRP index or data range is outside the pack")
    if zlib.crc32(payload[index_offset:data_offset]) & 0xFFFFFFFF != index_crc:
        raise ValueError("ABRP index CRC mismatch")
    if zlib.crc32(payload[data_offset:total_size]) & 0xFFFFFFFF != data_crc:
        raise ValueError("ABRP data CRC mismatch")

    entries: list[ResourceEntry] = []
    identities: set[tuple[int, int]] = set()
    for index in range(count):
        offset = index_offset + index * ENTRY_SIZE
        resource_type, pixel_format, resource_id, width, height, stride, entry_data_offset, data_length, entry_reserved = ENTRY.unpack_from(payload, offset)
        entry = ResourceEntry(
            resource_type, pixel_format, resource_id, width, height,
            stride, entry_data_offset, data_length,
        )
        identity = (resource_type, resource_id)
        if identity in identities:
            raise ValueError("duplicate ABRP resource identity")
        identities.add(identity)
        expected_format, expected_width, expected_height, expected_stride = _expected_geometry(entry)
        if entry_reserved != 0 or (
            pixel_format, width, height, stride
        ) != (expected_format, expected_width, expected_height, expected_stride):
            raise ValueError("invalid ABRP resource geometry or format")
        expected_length = width * height * 2 if pixel_format == PIXEL_RGB565 else 64 + stride * height
        if data_length != expected_length:
            raise ValueError("invalid ABRP resource length")
        entry_end = entry_data_offset + data_length
        if entry_data_offset < data_offset or entry_end < entry_data_offset or entry_end > total_size:
            raise ValueError("ABRP resource data is outside the pack")
        entries.append(entry)
    return ResourcePack(total_size, index_crc, data_crc, tuple(entries))


def build_pack(style_path: pathlib.Path, answers_path: pathlib.Path, text_art_dir: pathlib.Path) -> bytes:
    images = visual.render_all(visual.load_style(style_path))
    answers = load_answers(answers_path)
    answer_images = visual.load_answer_art(text_art_dir / "answers", answers)
    resources: list[tuple[int, int, int, int, int, int, bytes]] = []
    for resource_id, name in enumerate(visual.STATE_NAMES):
        resources.append((
            RESOURCE_BACKGROUND, PIXEL_RGB565, resource_id, 240, 320, 480,
            visual.to_rgb565(images[name]),
        ))
    for resource_id, image in enumerate(answer_images):
        resources.append((
            RESOURCE_ANSWER, PIXEL_I4, resource_id, image.width, image.height,
            image.width // 2, visual.to_i4(image),
        ))

    index_offset = HEADER_SIZE
    data_offset = index_offset + len(resources) * ENTRY_SIZE
    index = bytearray()
    data = bytearray()
    for resource_type, pixel_format, resource_id, width, height, stride, resource_data in resources:
        absolute_data_offset = data_offset + len(data)
        index.extend(ENTRY.pack(
            resource_type, pixel_format, resource_id, width, height, stride,
            absolute_data_offset, len(resource_data), 0,
        ))
        data.extend(resource_data)
    total_size = data_offset + len(data)
    header = HEADER.pack(
        MAGIC, VERSION, len(resources), index_offset, data_offset, total_size,
        zlib.crc32(index) & 0xFFFFFFFF,
        zlib.crc32(data) & 0xFFFFFFFF,
        0,
    )
    payload = bytes(header + index + data)
    parse_pack(payload)
    return payload


def main() -> int:
    root = pathlib.Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--style", type=pathlib.Path, default=root / "assets/source/visual_style.json")
    parser.add_argument("--answers", type=pathlib.Path, default=root / "assets/source/answers.txt")
    parser.add_argument("--text-art", type=pathlib.Path, default=root / "assets/source/text_art")
    parser.add_argument("--output", type=pathlib.Path, required=True)
    args = parser.parse_args()
    payload = build_pack(args.style, args.answers, args.text_art)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(payload)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
