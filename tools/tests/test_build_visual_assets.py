import hashlib
import pathlib
import sys
import unittest

TOOLS = pathlib.Path(__file__).resolve().parents[1]
ROOT = TOOLS.parent
sys.path.insert(0, str(TOOLS))

from build_visual_assets import load_style, render_all, to_rgb565  # noqa: E402


class BuildVisualAssetsTests(unittest.TestCase):
    def test_all_screens_are_240_by_320(self):
        images = render_all(load_style(ROOT / "assets/source/visual_style.json"))
        self.assertEqual(
            set(images),
            {"idle", "listening", "page_turn", "answer", "too_short", "mic_error"},
        )
        for image in images.values():
            self.assertEqual(image.size, (240, 320))

    def test_rgb565_size_and_determinism(self):
        style = load_style(ROOT / "assets/source/visual_style.json")
        first = to_rgb565(render_all(style)["idle"])
        second = to_rgb565(render_all(style)["idle"])
        self.assertEqual(len(first), 240 * 320 * 2)
        self.assertEqual(hashlib.sha256(first).digest(), hashlib.sha256(second).digest())


if __name__ == "__main__":
    unittest.main()

