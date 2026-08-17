import pathlib
import struct
import sys
import unittest
import zlib


TOOLS = pathlib.Path(__file__).resolve().parents[1]
ROOT = TOOLS.parent
sys.path.insert(0, str(TOOLS))

import build_resource_pack as abrp  # noqa: E402


class BuildResourcePackTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.pack = abrp.build_pack(
            ROOT / "assets/source/visual_style.json",
            ROOT / "assets/source/answers.txt",
            ROOT / "assets/source/text_art",
        )

    def test_pack_is_deterministic_and_contains_all_expected_images(self):
        second = abrp.build_pack(
            ROOT / "assets/source/visual_style.json",
            ROOT / "assets/source/answers.txt",
            ROOT / "assets/source/text_art",
        )
        self.assertEqual(self.pack, second)
        parsed = abrp.parse_pack(self.pack)
        self.assertEqual(len(parsed.entries), 30)
        backgrounds = [entry for entry in parsed.entries if entry.resource_type == 1]
        answers = [entry for entry in parsed.entries if entry.resource_type == 2]
        self.assertEqual([entry.resource_id for entry in backgrounds], list(range(6)))
        self.assertEqual([entry.resource_id for entry in answers], list(range(24)))
        self.assertEqual(
            {(entry.width, entry.height, entry.pixel_format) for entry in backgrounds},
            {(240, 320, 1)},
        )
        self.assertEqual(
            {(entry.width, entry.height, entry.pixel_format) for entry in answers},
            {(160, 104, 2)},
        )

    def test_parser_rejects_corrupt_resource_data(self):
        corrupt = bytearray(self.pack)
        corrupt[-1] ^= 0x80
        with self.assertRaisesRegex(ValueError, "data CRC"):
            abrp.parse_pack(bytes(corrupt))

    def test_parser_rejects_duplicate_resource_identity(self):
        corrupt = bytearray(self.pack)
        index_offset = struct.unpack_from("<I", corrupt, 8)[0]
        first_type, first_format, first_id = struct.unpack_from("<BBH", corrupt, index_offset)
        struct.pack_into(
            "<BBH", corrupt, index_offset + abrp.ENTRY_SIZE,
            first_type, first_format, first_id,
        )
        data_offset = struct.unpack_from("<I", corrupt, 12)[0]
        struct.pack_into(
            "<I", corrupt, 20,
            zlib.crc32(corrupt[index_offset:data_offset]) & 0xFFFFFFFF,
        )
        with self.assertRaisesRegex(ValueError, "duplicate"):
            abrp.parse_pack(bytes(corrupt))

    def test_parser_rejects_entry_outside_pack(self):
        corrupt = bytearray(self.pack)
        index_offset = struct.unpack_from("<I", corrupt, 8)[0]
        total_size = struct.unpack_from("<I", corrupt, 16)[0]
        struct.pack_into("<I", corrupt, index_offset + 12, total_size - 2)
        data_offset = struct.unpack_from("<I", corrupt, 12)[0]
        struct.pack_into(
            "<I", corrupt, 20,
            zlib.crc32(corrupt[index_offset:data_offset]) & 0xFFFFFFFF,
        )
        with self.assertRaisesRegex(ValueError, "outside"):
            abrp.parse_pack(bytes(corrupt))


if __name__ == "__main__":
    unittest.main()
