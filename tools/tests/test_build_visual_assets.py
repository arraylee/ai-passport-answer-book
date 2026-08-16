import hashlib
import json
import pathlib
import sys
import unittest

from PIL import Image

TOOLS = pathlib.Path(__file__).resolve().parents[1]
ROOT = TOOLS.parent
sys.path.insert(0, str(TOOLS))

import build_visual_assets as visual  # noqa: E402
from build_answers import load_answers  # noqa: E402


TEXT_ART = ROOT / "assets/source/text_art"


class BuildVisualAssetsTests(unittest.TestCase):
    def test_all_screens_are_240_by_320(self):
        images = visual.render_all(visual.load_style(ROOT / "assets/source/visual_style.json"))
        self.assertEqual(
            set(images),
            {"idle", "listening", "page_turn", "answer", "too_short", "mic_error"},
        )
        for image in images.values():
            self.assertEqual(image.size, (240, 320))

    def test_rgb565_size_and_determinism(self):
        style = visual.load_style(ROOT / "assets/source/visual_style.json")
        first = visual.to_rgb565(visual.render_all(style)["idle"])
        second = visual.to_rgb565(visual.render_all(style)["idle"])
        self.assertEqual(len(first), 240 * 320 * 2)
        self.assertEqual(hashlib.sha256(first).digest(), hashlib.sha256(second).digest())

    def test_text_art_covers_every_screen_and_answer(self):
        fixed = {
            "idle.png",
            "listening.png",
            "page_turn.png",
            "answer.png",
            "too_short.png",
            "mic_error.png",
        }
        self.assertTrue(TEXT_ART.is_dir(), "text-art assets must be generated")
        self.assertEqual({path.name for path in TEXT_ART.glob("*.png")}, fixed)
        for name in fixed:
            with Image.open(TEXT_ART / name) as image:
                self.assertEqual(image.mode, "RGBA")
                self.assertEqual(image.size, (240, 320))

        answers = load_answers(ROOT / "assets/source/answers.txt")
        manifest = json.loads((TEXT_ART / "manifest.json").read_text(encoding="utf-8"))
        self.assertEqual(manifest["answers"], answers)
        answer_paths = sorted((TEXT_ART / "answers").glob("*.png"))
        self.assertEqual(len(answer_paths), len(answers))
        for path in answer_paths:
            with Image.open(path) as image:
                self.assertEqual(image.mode, "RGB")
                self.assertEqual(image.size, (160, 104))

    def test_fixed_text_art_restores_large_visual_hierarchy(self):
        images = visual.render_all(visual.load_style(ROOT / "assets/source/visual_style.json"))

        def gold_pixels(image, box):
            pixels = image.crop(box).get_flattened_data()
            return sum(1 for red, green, blue in pixels if red > 170 and green > 120 and blue < 190)

        self.assertGreater(gold_pixels(images["idle"], (70, 100, 170, 200)), 1200)
        self.assertGreater(gold_pixels(images["listening"], (20, 18, 220, 72)), 500)
        self.assertGreater(gold_pixels(images["page_turn"], (20, 18, 220, 72)), 500)

    def test_answer_images_pack_to_four_bit_indexed_data(self):
        self.assertTrue(hasattr(visual, "to_i4"), "visual builder must support indexed answer art")
        with Image.open(TEXT_ART / "answers/00.png") as image:
            packed = visual.to_i4(image)
        self.assertEqual(len(packed), 64 + 160 * 104 // 2)
        self.assertGreater(len(set(packed[64:])), 8)

    def test_i4_palette_uses_lvgl_blue_green_red_alpha_order(self):
        image = Image.new("RGB", (2, 1))
        image.putdata(((230, 40, 10), (15, 70, 210)))
        packed = visual.to_i4(image)
        indices = (packed[64] >> 4, packed[64] & 0x0F)
        decoded = []
        for index in indices:
            blue, green, red, alpha = packed[index * 4 : index * 4 + 4]
            decoded.append((red, green, blue, alpha))
        self.assertEqual(decoded, [(230, 40, 10, 255), (15, 70, 210, 255)])

    def test_generated_c_exposes_every_answer_image(self):
        answers = load_answers(ROOT / "assets/source/answers.txt")
        self.assertTrue(hasattr(visual, "load_answer_art"))
        answer_images = visual.load_answer_art(TEXT_ART / "answers", answers)
        images = visual.render_all(visual.load_style(ROOT / "assets/source/visual_style.json"))
        header, source = visual.render_c(images, answer_images)
        self.assertIn("#define AB_ANSWER_IMAGE_COUNT 24u", header)
        self.assertIn("ab_answer_images[AB_ANSWER_IMAGE_COUNT]", header)
        self.assertIn(".header.cf = LV_COLOR_FORMAT_I4", source)
        self.assertEqual(source.count("const lv_image_dsc_t ab_answer_image_"), 24)

    def test_answer_loader_rejects_stale_text_art(self):
        answers = load_answers(ROOT / "assets/source/answers.txt")
        stale_answers = ["这是一条已修改的答案", *answers[1:]]
        with self.assertRaisesRegex(ValueError, "does not match"):
            visual.load_answer_art(TEXT_ART / "answers", stale_answers)


if __name__ == "__main__":
    unittest.main()
