import importlib.util
import pathlib
import struct
import tempfile
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location("answer_book_release", ROOT / "scripts/release.py")
release = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(release)


class WebImageTests(unittest.TestCase):
    def write(self, directory: pathlib.Path, name: str, payload: bytes) -> pathlib.Path:
        path = directory / name
        path.write_bytes(payload)
        return path

    def test_web_image_places_every_segment_at_its_absolute_offset(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = pathlib.Path(temporary)
            segments = (
                (0x0000, self.write(directory, "boot.bin", b"BOOT")),
                (0x8000, self.write(directory, "part.bin", b"PART")),
                (0x10000, self.write(directory, "app.bin", b"APP")),
                (0x1B0000, self.write(directory, "assets.bin", b"ABRP")),
            )
            image = release.build_web_image(segments)
            self.assertEqual(image[0:4], b"BOOT")
            self.assertEqual(image[0x8000:0x8004], b"PART")
            self.assertEqual(image[0x10000:0x10003], b"APP")
            self.assertEqual(image[0x1B0000:0x1B0004], b"ABRP")
            self.assertEqual(image[0x10003:0x10013], b"\xff" * 16)
            self.assertEqual(len(image), 0x1B0004)

    def test_web_image_rejects_any_byte_at_protected_start(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = pathlib.Path(temporary)
            segment = self.write(directory, "too-large.bin", b"X" * 5)
            with self.assertRaisesRegex(RuntimeError, "protected"):
                release.build_web_image(((release.PROTECTED_START - 4, segment),))

    def test_web_image_rejects_overlapping_segments(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = pathlib.Path(temporary)
            first = self.write(directory, "first.bin", b"12345")
            second = self.write(directory, "second.bin", b"abc")
            with self.assertRaisesRegex(RuntimeError, "overlap"):
                release.build_web_image(((0x100, first), (0x104, second)))

    def test_partition_validation_rejects_identity_layout_drift(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = pathlib.Path(temporary) / "partition-table.bin"
            entries = (
                (0, 0, 0x10000, 0x300000, "factory"),
                (1, 2, 0x355000, 0x4000, "legacy_cardid"),
                (1, 0x40, 0x360000, 0x160000, "answer_assets"),
            )
            payload = bytearray(b"\xff" * 0xC00)
            for index, (kind, subtype, offset, size, name) in enumerate(entries):
                struct.pack_into(
                    "<2sBBII16sI", payload, index * 32,
                    b"\xaa\x50", kind, subtype, offset, size,
                    name.encode().ljust(16, b"\x00"), 0,
                )
            path.write_bytes(payload)
            with self.assertRaisesRegex(RuntimeError, "legacy_cardid"):
                release.validate_partition_layout(path)


if __name__ == "__main__":
    unittest.main()
