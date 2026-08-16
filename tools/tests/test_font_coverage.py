import unittest
from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
TEXT_ART = ROOT / "assets/source/text_art"


class FontCoverageTests(unittest.TestCase):
    def test_fixed_copy_is_pre_rendered_at_native_screen_resolution(self):
        for state in ("idle", "listening", "page_turn", "answer", "too_short", "mic_error"):
            with Image.open(TEXT_ART / f"{state}.png") as image:
                self.assertEqual(image.mode, "RGBA")
                self.assertEqual(image.size, (240, 320))
                alpha = image.getchannel("A")
                self.assertIsNotNone(alpha.getbbox(), f"{state} has no visible text artwork")

    def test_each_answer_has_a_nonempty_native_bitmap(self):
        answers = [
            line.strip()
            for line in (ROOT / "assets/source/answers.txt").read_text(encoding="utf-8").splitlines()
            if line.strip()
        ]
        images = sorted((TEXT_ART / "answers").glob("*.png"))
        self.assertEqual(len(images), len(answers))
        for image_path in images:
            with Image.open(image_path) as image:
                self.assertEqual(image.mode, "RGB")
                self.assertEqual(image.size, (160, 104))
                self.assertGreater(len(image.getcolors(maxcolors=160 * 104)), 8)


if __name__ == "__main__":
    unittest.main()
